#pragma once
#include <QString>
#include <QProcessEnvironment>

struct ProfileSeed {
    QByteArray network;
    QByteArray preferences;
    QByteArray servers;
    int totalServers=0;
    int importableServers=0;
};

QString validateProfileConfig(const QString &path);
ProfileSeed inspectDefaults(const QString &home);
void applyNetwork(const QString &home,QProcessEnvironment &env);
