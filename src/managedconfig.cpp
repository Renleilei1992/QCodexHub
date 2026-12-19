#include <toml.hpp>
#include "profiles.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSet>
#include <QUrl>
#include <optional>

namespace {
QString configError() {
    return QCoreApplication::translate("Connection","Check config.toml. The file is invalid, linked, changed externally or conflicts with the selected login method. No automatic overwrite.");
}

std::optional<toml::table> parse(const QByteArray &text) {
    try {
        return toml::parse(std::string_view(text.constData(),size_t(text.size())));
    } catch (const toml::parse_error &) {
        return {};
    }
}

bool readFile(const QString &path,QByteArray &bytes) {
    const QFileInfo fi(path);
    if (fi.isSymLink() || fi.isJunction()) return false;
    if (!fi.exists()) { bytes.clear(); return true; }
    QFile file(path);
    if (!fi.isFile() || fi.size()>4*1024*1024 || !file.open(QIODevice::ReadOnly)) return false;
    bytes=file.readAll();
    return file.error()==QFile::NoError;
}

bool safeHome(const Profile &p,const QString &user) {
    if (!QDir::isAbsolutePath(user)) return false;
    for (const auto &path : {p.base(user),p.home(user)}) {
        const QFileInfo fi(path);
        if (fi.isSymLink() || fi.isJunction() || (fi.exists() && !fi.isDir())) return false;
    }
    return true;
}

const QByteArray saved="# QCodexHub saved | ";
const QByteArray marker="# QCodexHub connection";
const QByteArray provider="qcodexhub-managed";

// Only insert or remove our own lines. Never reserialize user TOML or store a
// second copy of the entire file (which could contain unrelated credentials).
bool render(QByteArray &bytes,const QString &id,const Connection &c,bool restore) {
    if (c.mode==LoginMode::Existing) return true;
    const auto bom=bytes.startsWith("\xef\xbb\xbf") ? bytes.left(3) : QByteArray{};
    bytes.remove(0,bom.size());
    const QByteArray nl=bytes.contains("\r\n") ? "\r\n" : "\n";
    QByteArray top=marker+nl;
    QByteArray tail;
    if (c.usesKey()) {
        top+="model_provider = \""+provider+"\""+nl;
        if (!c.model.isEmpty()) top+="model = \""+c.model.toUtf8()+"\""+nl;
        tail=nl+"[model_providers."+provider+"]"+nl+
            "name = \"QCodexHub\""+nl+
            "base_url = \""+c.endpoint().toUtf8()+"\""+nl+
            "wire_api = \"responses\""+nl+
            "env_key = \""+providerVariable(id).toUtf8()+"\""+nl+
            "requires_openai_auth = false"+nl;
    } else {
        top+="model_provider = \"openai\""+nl+"forced_login_method = \"chatgpt\""+nl;
    }
    top+="# End QCodexHub connection"+nl;
    if (restore) {
        if (!bytes.startsWith(top)) return false;
        const auto active=parse(bytes);
        if (!active) return false;
        bytes.remove(0,top.size());
        if (!tail.isEmpty()) {
            if (bytes.count(tail)!=1) return false;
            bytes.remove(bytes.indexOf(tail),tail.size());
        }
        auto lines=bytes.split('\n');
        for (auto &line : lines)
            if (line.startsWith(saved)) line.remove(0,saved.size());
        bytes=bom+lines.join('\n');
        // The client can append new tables, e.g. trusted projects. Moving our
        // own block to the end must preserve the effective configuration.
        auto check=bytes;
        if (!render(check,id,c,false)) return false;
        const auto reapplied=parse(check);
        return reapplied && *active==*reapplied;
    }

    const auto table=parse(bytes);
    if (!table || bytes.contains(marker) || bytes.contains(saved) ||
        (*table)["model_providers"]["qcodexhub-managed"]) return false;
    const auto forced=(*table)["forced_login_method"].value_or(std::string{});
    if (!forced.empty() && forced!=(c.usesKey() ? "api" : "chatgpt")) return false;
    if (c.mode==LoginMode::ChatGPT && table->contains("chatgpt_base_url")) return false;

    auto lines=bytes.split('\n');
    QStringList overrides{"model_provider","openai_base_url"};
    if (c.mode==LoginMode::ChatGPT) overrides << "forced_login_method";
    if (!c.model.isEmpty() || (*table)["model_provider"].value_or(std::string("openai"))!="openai")
        overrides << "model";
    for (const auto &key : overrides) {
        const auto node=table->get(key.toStdString());
        if (!node) continue;
        const auto &pos=node->source();
        const auto line=qsizetype(pos.begin.line)-1;
        if (!node->is_string() || pos.end.line!=pos.begin.line || line<0 || line>=lines.size()) return false;
        lines[line].prepend(saved);
    }
    bytes=bom+top+lines.join('\n')+tail;
    return parse(bytes).has_value();
}

bool replace(const QString &path,const QByteArray &expected,const QByteArray &updated) {
    QByteArray current;
    if (!readFile(path,current) || current!=expected) return false;
    if (current==updated) return true;
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) return false;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return false;
#ifndef Q_OS_WIN
    if (!file.setPermissions(QFile::ReadOwner|QFile::WriteOwner)) return false;
#endif
    return file.write(updated)==updated.size() && file.commit();
}

bool sameProvider(const Connection &a,const Connection &b) {
    return a.mode==b.mode && a.model==b.model && a.gateway==b.gateway;
}
}

DetectedProvider detectProvider(const Profile &p,const QString &user) {
    QByteArray data;
    if (!safeHome(p,user) || !readFile(p.home(user)+"/config.toml",data)) return {};
    const auto table=parse(data);
    if (!table) return {};
    const auto id=(*table)["model_provider"].value_or(std::string("openai"));
    const auto base=id=="openai" ? (*table)["openai_base_url"] : (*table)["model_providers"][id]["base_url"];
    const auto url=QString::fromStdString(base.value_or(std::string{}));
    if (id=="openai" && url.isEmpty()) return {};
    const auto model=QString::fromStdString((*table)["model"].value_or(std::string{}));
    const auto gateway=validEndpoint(url) ? url : QString{};
    Connection check{LoginMode::Gateway,gateway,model};
    return {true,gateway,check.error(false).isEmpty() ? model : QString{}};
}

QString configureLaunch(const Settings &settings,const Profile &p,const QString &user,
                        Vault &vault,Launch &spec) {
    const auto &c=p.connection;
    if (c.mode!=LoginMode::Existing) {
        QByteArray bytes;
        if (!safeHome(p,user) || !readFile(p.home(user)+"/config.toml",bytes)) return configError();
        if (!render(bytes,p.id,c,true)) return configError();
    }
    // A manager started from a client's terminal must not pass that client's
    // managed variables on to any other profile.
    QSet<QString> names;
    for (const auto &other : settings.profiles)
        for (const auto &name : other.connection.variables.keys()) names.insert(name.toUpper());
    if (!names.isEmpty()) {
        for (const auto &name : spec.env.keys())
            if (names.contains(name.toUpper())) spec.env.remove(name);
        if (!p.primary()) applyNetwork(p.home(user),spec.env);
    }
    return injectSecrets(vault,p.id,c,spec.env);
}

QString saveConnections(const QString &path,const QString &user,const Settings &old,Settings &next,
                        const QString &id,const SecretChanges &changes,Vault &vault,QString &warning) {
    warning.clear();
    Profile profile{id,{},{}};
    Connection previous,removed;
    Connection *updated=&removed;
    for (const auto &p : old.profiles) if (p.id==id) previous=p.connection;
    for (auto &p : next.profiles) if (p.id==id) updated=&p.connection;
    auto &connection=*updated;
    const auto file=profile.home(user)+"/config.toml";
    const bool edit=!sameProvider(previous,connection);
    QByteArray before,after;
    if (edit) {
        if (!safeHome(profile,user) || !readFile(file,before)) return configError();
        after=before;
        if (!render(after,id,previous,true) || !render(after,id,connection,false))
            return configError();
    }
    auto error=stageSecrets(vault,id,previous,connection,changes);
    if (!error.isEmpty()) return error;
    if (edit && !replace(file,before,after)) error=configError();
    else {
        error=next.save(path);
        if (!error.isEmpty() && edit && !replace(file,after,before))
            error=QCoreApplication::translate("Connection","Settings could not be saved. Review config.toml before restarting.");
    }
    if (!error.isEmpty()) {
        retireSecrets(vault,id,connection,previous);
        return error;
    }
    if (!retireSecrets(vault,id,previous,connection))
        warning=QCoreApplication::translate("Connection","Settings saved. An old credential could not be removed. Check the system credential store.");
    return {};
}
