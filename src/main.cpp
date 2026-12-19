#include "hub.h"
#include "icons.h"
#include "language.h"
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QMessageBox>
#include <QStandardPaths>
#include <QTextStream>

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QApplication::setApplicationName("QCodexHub");
    QApplication::setApplicationVersion(QCODEXHUB_VERSION);
    QApplication::setQuitOnLastWindowClosed(false);
    QApplication::setWindowIcon(appIcon());
    const auto args = app.arguments();
    const bool inspect = args.contains("--status");
    const auto dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    const auto path = dir + "/profiles.json";
    UiLanguage language(dir+"/ui.ini");
    Settings settings;
    if (!QFileInfo::exists(path)) settings=Settings::discover(QDir::homePath());
    const auto error = settings.load(path);
    if (inspect) {
        const auto program = Platform::executable();
        const auto snap = Platform::scan(program);
        QJsonArray profiles;
        bool ambiguous=false;
        if (error.isEmpty()) for (const auto &p : settings.profiles) {
            const auto id=instancePid(snap,p,QDir::homePath());
            profiles.append(QJsonObject{{"id",p.id},{"identifier",p.identifier()},{"pid",id}});
            if (id<0) ambiguous=true;
        }
        const auto bytes=QJsonDocument(QJsonObject{{"profiles",profiles},{"error",error+snap.error},
            {"profileCheck",checkClient(program)}}).toJson();
        const auto index = args.indexOf("--status");
        if (args.size() > index+1) {
            QFile out(args[index+1]);
            if (!out.open(QIODevice::WriteOnly|QIODevice::NewOnly) || out.write(bytes)!=bytes.size()) return 2;
        } else QTextStream(stdout) << bytes;
        return error.isEmpty() && snap.error.isEmpty() && !ambiguous ? 0 : 1;
    }
    if (!error.isEmpty() || !QDir().mkpath(dir)) {
        QMessageBox::critical(nullptr,"QCodexHub",
            QCoreApplication::translate("Startup","Could not load settings.\n%1\n%2").arg(error,path));
        return 1;
    }
    QLockFile lock(dir+"/manager.lock");
    lock.setStaleLockTime(0);
    if (!lock.tryLock()) {
        QMessageBox::information(nullptr,"QCodexHub",QCoreApplication::translate("Startup","QCodexHub is already running. Open it from the tray menu."));
        return 0;
    }
    Hub window(path,settings,language);
    window.present();
    return app.exec();
}
