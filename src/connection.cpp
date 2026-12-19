#include "connection.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QRegularExpression>
#include <QSet>
#include <QUrl>
#include <QUuid>

namespace {
const QStringList modes{"existing","chatgpt","api","gateway"};
QString vaultError() {
    return QCoreApplication::translate("Connection","Could not access the system credential store. Check permissions or re-enter the affected values.");
}
bool validRef(const QString &ref) {
    return !QUuid(ref).isNull() && QUuid(ref).toString(QUuid::WithoutBraces)==ref;
}
bool validVariable(const QString &name,LoginMode mode) {
    static const QRegularExpression syntax(R"(\A[A-Za-z_][A-Za-z0-9_]{0,95}\z)");
    static const QSet<QString> reserved{
        "HOME","USERPROFILE","APPDATA","LOCALAPPDATA","PATH","PATHEXT","SYSTEMROOT",
        "WINDIR","TEMP","TMP","TMPDIR","COMSPEC","SHELL","BASH_ENV","ENV","HOMEDRIVE",
        "HOMEPATH","CHROME_USER_DATA_DIR","NODE_OPTIONS","NODE_PATH","NODE_TLS_REJECT_UNAUTHORIZED",
        "PYTHONHOME","PYTHONPATH","SSH_ASKPASS","GIT_ASKPASS","GIT_SSH_COMMAND"};
    const auto upper=name.toUpper();
    if (!syntax.match(name).hasMatch() || reserved.contains(upper)) return false;
    for (const auto prefix : {"QCODEXHUB_","ELECTRON_","CHATGPT_","QT_","DYLD_","LD_","__XPC_"})
        if (upper.startsWith(prefix)) return false;
    if (upper.startsWith("CODEX_"))
        return mode==LoginMode::Existing && upper=="CODEX_GATEWAY_API_KEY";
    if (upper.startsWith("OPENAI_"))
        return mode==LoginMode::Existing && upper=="OPENAI_API_KEY";
    return true;
}
bool validValue(const QString &value) {
    return !value.isEmpty() && !value.contains(QChar::Null) &&
           !value.contains('\r') && !value.contains('\n') && value.toUtf8().size()<=2500;
}
}

bool validKey(const QString &key) {
    static const QRegularExpression ascii(R"(\A[!-~]{1,2500}\z)");
    return ascii.match(key).hasMatch();
}

bool validEndpoint(const QString &url) {
    // Only a base URL belongs in the public provider configuration.
    const QUrl parsed(url,QUrl::StrictMode);
    const auto host=parsed.host();
    const bool local=host=="127.0.0.1" || host=="::1" || host=="localhost";
    static const QRegularExpression path(R"(\A[/A-Za-z0-9._~-]*\z)");
    return url.size()<=1024 && parsed.isValid() && !host.isEmpty() && parsed.port(1)>0 &&
           (parsed.scheme()=="https" || (local && parsed.scheme()=="http")) &&
           !url.contains('@') && !url.contains('%') && !url.contains('\\') &&
           !parsed.hasFragment() && !parsed.hasQuery() && !parsed.path().contains("..") &&
           !parsed.path().contains("sk-",Qt::CaseInsensitive) && path.match(parsed.path()).hasMatch();
}

QString Connection::endpoint() const {
    return mode==LoginMode::ApiKey ? QStringLiteral("https://api.openai.com/v1") : gateway;
}

QString Connection::error(bool requireRefs) const {
    if (mode==LoginMode::Gateway ? !validEndpoint(gateway) : !gateway.isEmpty())
        return QCoreApplication::translate("Connection","Use an HTTPS base URL without credentials, query or fragment. HTTP is allowed only on localhost.");
    static const QRegularExpression modelName(R"(\A[A-Za-z0-9][A-Za-z0-9:/_.@-]{0,127}\z)");
    if ((mode==LoginMode::Gateway && model.isEmpty()) ||
        (!model.isEmpty() && (!usesKey() || !modelName.match(model).hasMatch() ||
                              model.startsWith("sk-",Qt::CaseInsensitive))))
        return QCoreApplication::translate("Connection","Enter a valid model ID. A gateway requires a model.");
    if (usesKey() ? (requireRefs && !validRef(keyRef)) : !keyRef.isEmpty())
        return QCoreApplication::translate("Connection","Enter an API key for this provider.");
    QSet<QString> names;
    for (auto it=variables.cbegin();it!=variables.cend();++it) {
        const auto name=it.key().toUpper();
        if (variables.size()>32 || names.contains(name) || !validVariable(it.key(),mode))
            return QCoreApplication::translate("Connection","Use up to 32 unique variable names. System paths, launch controls and managed authentication variables are reserved.");
        if (requireRefs && !validRef(it.value())) return vaultError();
        names.insert(name);
    }
    return {};
}

QJsonObject Connection::json() const {
    QJsonObject refs;
    for (auto it=variables.cbegin();it!=variables.cend();++it) refs.insert(it.key(),it.value());
    return {{"mode",modes.at(int(mode))},{"gateway",gateway},{"model",model},
            {"keyRef",keyRef},{"variables",refs}};
}

bool Connection::decode(const QJsonObject &object,Connection &out) {
    const auto index=modes.indexOf(object["mode"].toString());
    if (index<0 || !object["variables"].isObject()) return false;
    Connection c;
    c.mode=LoginMode(index);
    c.gateway=object["gateway"].toString();
    c.model=object["model"].toString();
    c.keyRef=object["keyRef"].toString();
    const auto refs=object["variables"].toObject();
    for (auto it=refs.begin();it!=refs.end();++it) c.variables.insert(it.key(),it.value().toString());
    if (!c.error().isEmpty()) return false;
    out=c;
    return true;
}

QString providerVariable(const QString &id) {
    return "QCODEXHUB_INFERENCE_KEY_"+id;
}

QString vaultTarget(const QString &id,const Connection &c,const QString &name) {
    // Bind a reference to its profile, purpose and endpoint, including during connection tests.
    const auto purpose=name.isEmpty() ? "provider/"+c.endpoint() : "env/"+name;
    const auto digest=QCryptographicHash::hash(purpose.toUtf8(),QCryptographicHash::Sha256).toHex();
    return "QCodexHub/"+id+"/"+(name.isEmpty() ? c.keyRef : c.variables.value(name))+"/"+QString::fromLatin1(digest);
}

bool retireSecrets(Vault &vault,const QString &id,const Connection &previous,const Connection &keep) {
    bool ok=true;
    if (!previous.keyRef.isEmpty() && previous.keyRef!=keep.keyRef)
        ok=vault.erase(vaultTarget(id,previous));
    for (auto it=previous.variables.cbegin();it!=previous.variables.cend();++it)
        if (!it.value().isEmpty() && keep.variables.value(it.key())!=it.value())
            ok=vault.erase(vaultTarget(id,previous,it.key())) && ok;
    return ok;
}

QString stageSecrets(Vault &vault,const QString &id,const Connection &previous,
                     Connection &next,const SecretChanges &changes) {
    auto error=next.error(false);
    if (!error.isEmpty()) return error;
    Connection staged=next;
    staged.keyRef.clear();
    for (auto &ref : staged.variables) ref.clear();
    const auto put=[&](const QString &name,const QString &value,QString &ref,const QString &existing) {
        if (value.isEmpty()) {
            ref=existing;
            return validRef(ref);
        }
        if (!validValue(value) || (name.isEmpty() && !validKey(value))) return false;
        ref=QUuid::createUuid().toString(QUuid::WithoutBraces);
        return vault.write(vaultTarget(id,staged,name),value);
    };
    if (staged.usesKey() && !put({},changes.key,staged.keyRef,
            previous.mode==staged.mode && previous.endpoint()==staged.endpoint() ? previous.keyRef : QString{}))
        error=vaultError();
    for (auto it=staged.variables.begin();error.isEmpty() && it!=staged.variables.end();++it)
        if (!put(it.key(),changes.values.value(it.key()),it.value(),previous.variables.value(it.key())))
            error=vaultError();
    if (!error.isEmpty()) {
        retireSecrets(vault,id,staged,previous);
        return error;
    }
    next=staged;
    return {};
}

QString injectSecrets(Vault &vault,const QString &id,const Connection &c,QProcessEnvironment &env) {
    const auto error=c.error();
    if (!error.isEmpty()) return error;
    auto prepared=env;
    QString value;
    if (c.usesKey()) {
        if (!vault.read(vaultTarget(id,c),value) || !validKey(value)) return vaultError();
        prepared.insert(providerVariable(id),value);
    }
    for (auto it=c.variables.cbegin();it!=c.variables.cend();++it) {
        if (!vault.read(vaultTarget(id,c,it.key()),value) || !validValue(value)) return vaultError();
        prepared.insert(it.key(),value);
#ifndef Q_OS_WIN
        // Proxy libraries disagree about case. Override both spellings from .env.
        const auto upper=it.key().toUpper();
        if (upper=="HTTP_PROXY" || upper=="HTTPS_PROXY" || upper=="ALL_PROXY" || upper=="NO_PROXY") {
            prepared.insert(upper,value);
            prepared.insert(upper.toLower(),value);
        }
#endif
    }
    env=prepared;
    return {};
}
