#pragma once
#include "profileconfig.h"
#include "connection.h"
#include <QList>
#include <QProcessEnvironment>
#include <QStringList>

struct Profile {
    // Stable directory key. Changing the visible identifier never rebinds a profile.
    QString id;
    QString name;
    QString icon;
    bool tray = true;
    QString alias;
    Connection connection;

    QString identifier() const { return alias.isEmpty() ? id : alias; }
    bool primary() const { return id == "A"; }
    QString base(const QString &user) const;
    QString home(const QString &user) const;
    QString desktop(const QString &user) const;
};

struct Settings {
    QList<Profile> profiles{{"A", "Codex A", {}}};
    static Settings discover(const QString &user);
    QString identifierError(const QString &identifier, const QString &id) const;
    QString suggestedIdentifier(const QString &id) const;
    QString load(const QString &path);
    QString save(const QString &path) const;
private:
    QString validate() const;
};

struct Launch {
    QString program;
    QStringList args;
    QProcessEnvironment env;
};

struct DetectedProvider {
    bool custom=false;
    QString gateway,model;
};

DetectedProvider detectProvider(const Profile &p,const QString &user);
QString configureLaunch(const Settings &settings,const Profile &p,const QString &user,
                        Vault &vault,Launch &spec);
QString saveConnections(const QString &path,const QString &user,const Settings &old,Settings &next,
                        const QString &id,const SecretChanges &changes,Vault &vault,QString &warning);

struct Instance {
    qint64 pid;
    QStringList args;
};
struct Snapshot {
    QList<Instance> instances;
    QString error;
};

enum class Operation { Show, Hide, Quit };
enum class FolderState { New, Existing, Unavailable };

FolderState folderState(const Profile &p,const QString &user);
QString createProfile(const Profile &p,const QString &user,const ProfileSeed &seed={});
QString prepareProfile(const Profile &p, const QString &user);
QString checkClient(const QString &program, QString *stamp = nullptr);
Launch launchSpec(const Profile &p, const QString &user, const QString &program,
                  QProcessEnvironment env = QProcessEnvironment::systemEnvironment());
bool matches(const Profile &profile, const QString &user, const QStringList &args);
qint64 instancePid(const Snapshot &snap, const Profile &p, const QString &user);

namespace Platform {
QString executable();
Snapshot scan(const QString &program);
QString launch(const Launch &spec);
QString control(const QString &program, qint64 pid, Operation operation);
}
