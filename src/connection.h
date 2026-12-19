#pragma once
#include <QJsonObject>
#include <QMap>
#include <QProcessEnvironment>

enum class LoginMode { Existing, ChatGPT, ApiKey, Gateway };

// Entries are opaque vault references. No values are serialized.
struct Connection {
    LoginMode mode = LoginMode::Existing;
    QString gateway, model, keyRef;
    QMap<QString,QString> variables;
    bool usesKey() const { return mode==LoginMode::Gateway || mode==LoginMode::ApiKey; }
    bool empty() const { return mode==LoginMode::Existing && variables.isEmpty(); }
    QString endpoint() const;
    QString error(bool requireRefs=true) const;
    QJsonObject json() const;
    static bool decode(const QJsonObject &object,Connection &out);
};

// Only populated by the editor. Empty fields keep a reference to an existing value.
struct SecretChanges {
    QString key;
    QMap<QString,QString> values;
};

class Vault {
public:
    virtual ~Vault()=default;
    virtual bool read(const QString &target,QString &value)=0;
    virtual bool write(const QString &target,const QString &value)=0;
    virtual bool erase(const QString &target)=0;
};
Vault &systemVault();

QString providerVariable(const QString &id);
QString vaultTarget(const QString &id,const Connection &c,const QString &name={});
QString stageSecrets(Vault &vault,const QString &id,const Connection &previous,
                     Connection &next,const SecretChanges &changes);
bool retireSecrets(Vault &vault,const QString &id,const Connection &previous,const Connection &keep);
QString injectSecrets(Vault &vault,const QString &id,const Connection &c,QProcessEnvironment &env);
bool validKey(const QString &key);
bool validEndpoint(const QString &url);
