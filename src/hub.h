#pragma once
#include "profiles.h"
#include <QWidget>
#include <QDir>
#include <QSystemTrayIcon>
#include <QFutureWatcher>
#include <QElapsedTimer>
#include <QTimer>
#include <QHash>

class QLabel;
class QMenu;
class QPushButton;
class QVBoxLayout;
class UiLanguage;
class Hub : public QWidget {
    Q_OBJECT
public:
    Hub(const QString &settingsPath, Settings settings, UiLanguage &language,
        const QString &home=QDir::homePath());
    void present();
    void refresh();
protected:
    void closeEvent(QCloseEvent *e) override;
private:
    struct Row {
        QLabel *status;
        QPushButton *open;
        QSystemTrayIcon *tray;
        QLabel *location;
        QPushButton *configure;
        QPushButton *more;
    };
    struct Request { qint64 pid; Operation operation; bool restart; };
    struct Pending { qint64 pid; bool restart; qint64 deadline; };
    QString path, program;
    const QString home;
    QString confirmedClient;
    Settings settings;
    UiLanguage &language;
    QPushButton *languageButton;
    QPushButton *add;
    QPushButton *refreshBtn;
    QPushButton *folder;
    QPushButton *quit;
    QHash<QString,Row> rows;
    QHash<QString,Request> queued, verifying;
    QHash<QString,Pending> pending;
    QVBoxLayout *list;
    QLabel *summary;
    QLabel *notice;
    QWidget *cards = nullptr;
    Snapshot snapshot;
    QFutureWatcher<Snapshot> watcher;
    QTimer timer;
    QElapsedTimer clock;
    bool quitting = false;
    bool scanning = false;
    void rebuild();
    void retranslate();
    void translateRow(const Profile &profile, const Row &row);
    void render();
    void receive();
    void edit(const Profile &profile);
    void populate(QMenu *menu, const Profile &p, bool tray);
    void request(const Profile &p, Operation op, bool restart=false);
    bool busy(const Profile &p) const;
    void execute(const Profile &p, const Request &action);
    void start(const Profile &p);
    QString checkLaunch(const Profile &p) const;
    bool confirm(const QString &title, const QString &message);
    void report(const QString &message);
    bool persist(Settings next,const QString &id,const SecretChanges &changes={});
    bool hasTray() const;
    void exitHub();
    qint64 pid(const Profile &p) const;
};
