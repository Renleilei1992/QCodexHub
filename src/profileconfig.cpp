#include <toml.hpp>
#include "profileconfig.h"
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QMap>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QUrl>
#include <optional>
#include <sstream>

namespace {
std::optional<toml::table> readConfig(const QString &path) {
    const QFileInfo info(path);
    QFile file(path);
    if (!info.isFile() || info.isSymLink() || info.size()>4*1024*1024 ||
        !file.open(QIODevice::ReadOnly)) return {};
    const auto data=file.readAll();
    if (file.error()!=QFileDevice::NoError) return {};
    try {
        return toml::parse(std::string_view(data.constData(),size_t(data.size())));
    } catch (const toml::parse_error &) {
        // A parse diagnostic can contain sensitive values.
        return {};
    }
}
}

QString validateProfileConfig(const QString &path) {
    const auto config=readConfig(path);
    if (!config)
        return QCoreApplication::translate("Profiles","This profile needs a readable config.toml.\n%1").arg(path);
    for (auto key : {"cli_auth_credentials_store","mcp_oauth_credentials_store"})
        if ((*config)[key].value_or(std::string{})!="file")
            return QCoreApplication::translate("Profiles","Set %1 = \"file\" at the top of the configuration file.\n%2").arg(key,path);
    if (config->contains("sqlite_home"))
        return QCoreApplication::translate("Profiles","Check the database location. The configuration overrides sqlite_home.\n%1").arg(path);
    return {};
}

namespace {
bool safeNetworkValue(const QString &key, const QString &value) {
    if (value.isEmpty() || value.size()>4096) return false;
    if (key=="NO_PROXY") {
        static const QRegularExpression list(R"(\A[A-Za-z0-9_.*:\[\]/,-]+(?: *, *[A-Za-z0-9_.*:\[\]/,-]+)*\z)");
        return list.match(value).hasMatch() && !value.contains("//");
    }
    if (key!="HTTP_PROXY" && key!="HTTPS_PROXY" && key!="ALL_PROXY") return false;
    // Reject userinfo, embedded tokens, queries, fragments and variable expansion.
    static const QRegularExpression proxy(
        R"(\A(?:(?:https?|socks[45]h?)://)?(?:[A-Za-z0-9._-]+|\[[0-9a-fA-F:]+\])(?::[0-9]{1,5})?/?\z)",
        QRegularExpression::CaseInsensitiveOption);
    if (!proxy.match(value).hasMatch()) return false;
    const QUrl url(value.contains("://") ? value : "http://"+value,QUrl::StrictMode);
    return url.isValid() && !url.host().isEmpty() && url.port(1)>0;
}

QMap<QString,QString> readNetwork(const QString &dir) {
    const QFileInfo info(dir+"/.env");
    QFile file(info.filePath());
    if (!info.isFile() || info.isSymLink() || info.size()>256*1024 || !file.open(QIODevice::ReadOnly))
        return {};
    QMap<QString,QString> result;
    QSet<QString> seen;
    static const QRegularExpression assignment(R"(\A(?:export\s+)?([A-Za-z_]+)\s*=\s*(.*)\z)");
    const auto lines=QString::fromUtf8(file.readAll()).split('\n');
    for (const auto &line : lines) {
        const auto match=assignment.match(line.trimmed());
        if (!match.hasMatch()) continue;
        const auto key=match.captured(1).toUpper();
        auto value=match.captured(2);
        if (value.size()>=2 && (value.front()=='"' || value.front()=='\'') && value.back()==value.front())
            value=value.mid(1,value.size()-2);
        if (seen.contains(key)) { result.remove(key); continue; }
        seen.insert(key);
        if (safeNetworkValue(key,value)) result.insert(key,value);
    }
    return result;
}

QByteArray toToml(const toml::table &table) {
    if (table.empty()) return {};
    std::ostringstream text;
    text << table << '\n';
    return QByteArray::fromStdString(text.str());
}

template<typename Node>
QString stringValue(const Node &node) {
    return QString::fromStdString(node.value_or(std::string{}));
}

toml::table serverTemplate(const toml::table &server) {
    toml::table result;
    const auto command=stringValue(server["command"]);
    if (!command.isEmpty()) {
        // Check for a local executable only. Never invoke it, its package manager or a shell.
        const auto path=QDir::fromNativeSeparators(command);
        if (path.startsWith("//")) return {};
        const auto absolute=QDir::isAbsolutePath(path);
        if (!absolute && path.contains('/')) return {};
        const QFileInfo binary(absolute ? path : QStandardPaths::findExecutable(command));
        if (!binary.isFile() || !binary.isExecutable()) return {};
        result.insert("command",command.toStdString());
        // Only retain a single package reference for recognized package runners.
        const auto runner=binary.completeBaseName().toLower();
        const auto args=server["args"].as_array();
        if (args && !args->empty() && (runner=="npx" || runner=="uvx")) {
            const auto package=stringValue((*args)[args->size()-1]);
            static const QRegularExpression name(R"(\A(?:@[a-z0-9_-]+/)?[a-z0-9][a-z0-9_.-]*(?:@[0-9.]+|@latest)?\z)");
            const bool yes=runner=="npx" && args->size()==2 && stringValue((*args)[0])=="-y";
            if ((args->size()==1 || yes) && !package.startsWith("sk-") && name.match(package).hasMatch()) {
                toml::array selected;
                if (yes) selected.push_back("-y");
                selected.push_back(package.toStdString());
                result.insert("args",std::move(selected));
            }
        }
    } else {
        const auto endpoint=stringValue(server["url"]);
        static const QRegularExpression url(R"(\Ahttps://[A-Za-z0-9.-]+(?::[0-9]+)?(?:/mcp)?/?\z)");
        if (!url.match(endpoint).hasMatch() || !QUrl(endpoint,QUrl::StrictMode).isValid()) return {};
        result.insert("url",endpoint.toStdString());
    }
    result.insert("enabled",false);
    return result;
}
}

ProfileSeed inspectDefaults(const QString &home) {
    ProfileSeed result;
    const QFileInfo root(home);
    if (!root.isDir() || root.isSymLink() || root.isJunction()) return result;
    const auto network=readNetwork(home);
    for (auto it=network.cbegin();it!=network.cend();++it)
        result.network+=(it.key()+"="+it.value()+"\n").toUtf8();
    const auto config=readConfig(home+"/config.toml");
    if (!config) return result;
    toml::table preferences;
    const auto model=stringValue((*config)["model"]);
    static const QRegularExpression modelName(R"(\A(?:gpt-|o[0-9]|codex-)[a-zA-Z0-9._-]{0,63}\z)");
    if (modelName.match(model).hasMatch()) preferences.insert("model",model.toStdString());
    const auto preference=[&](const char *key,const QStringList &options) {
        const auto value=stringValue((*config)[key]);
        if (options.contains(value)) preferences.insert(key,value.toStdString());
    };
    preference("model_reasoning_effort",{"none","minimal","low","medium","high","xhigh"});
    preference("model_verbosity",{"low","medium","high"});
    preference("personality",{"none","friendly","pragmatic"});
    result.preferences=toToml(preferences);
    if (const auto servers=(*config)["mcp_servers"].as_table()) {
        toml::table selected;
        for (const auto &[key,node] : *servers) {
            ++result.totalServers;
            if (!node.is_table()) continue;
            auto entry=serverTemplate(*node.as_table());
            if (!entry.empty()) selected.insert(key.str(),std::move(entry));
        }
        result.importableServers=int(selected.size());
        if (!selected.empty()) result.servers=toToml(toml::table{{"mcp_servers",std::move(selected)}});
    }
    return result;
}

void applyNetwork(const QString &home,QProcessEnvironment &env) {
    const auto values=readNetwork(home);
    for (auto it=values.cbegin();it!=values.cend();++it) {
        env.insert(it.key(),it.value());
#ifndef Q_OS_WIN
        env.insert(it.key().toLower(),it.value());
#endif
    }
}
