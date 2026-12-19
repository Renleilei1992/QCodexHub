#pragma once
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>

// Minimal launcher metadata for preflight tests. Never run this file.
struct TestClient {
    QTemporaryDir dir;
#ifdef Q_OS_MACOS
    QString path=dir.filePath("Codex.app");
    QString binary=path+"/Contents/MacOS/Codex";
#else
    QString path=dir.filePath("ChatGPT.exe");
    QString binary=path;
#endif
    bool create() {
        if (!dir.isValid()) return false;
#ifdef Q_OS_MACOS
        if (!QDir().mkpath(path+"/Contents/MacOS")) return false;
        QSettings info(path+"/Contents/Info.plist",QSettings::NativeFormat);
        info.setValue("CFBundleExecutable","Codex");
        info.sync();
#endif
        if (!change()) return false;
#ifdef Q_OS_MACOS
        return QFile::setPermissions(binary,QFile::ReadOwner|QFile::WriteOwner|QFile::ExeOwner);
#else
        return true;
#endif
    }
    bool change() {
        QFile file(binary);
        return file.open(QIODevice::Append) && file.write("test")==4;
    }
};
