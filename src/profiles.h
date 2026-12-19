#pragma once
#include <QList>
#include <QProcessEnvironment>
#include <QStringList>

struct Profile {
    QString id;
    QString name;
    QString icon;
    bool tray = true;

    bool primary() const { return id == "A"; }
    QString base(const QString &user) const;
    QString home(const QString &user) const;
    QString desktop(const QString &user) const;
};

struct Settings {
    QList<Profile> profiles{{"A", "Codex A", {}}, {"B", "Codex B", {}}};
    QString load(const QString &path);
    QString save(const QString &path) const;
};

struct Launch {
    QString program;
    QStringList args;
    QProcessEnvironment env;
};

struct Instance {
    qint64 pid;
    QStringList args;
};
struct Snapshot {
    QList<Instance> instances;
    QString error;
};

enum class Operation { Show, Hide, Quit };

QString prepareProfile(const Profile &p, const QString &user);
QString checkClient(const QString &program);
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
