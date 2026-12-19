#pragma once
#include "profiles.h"
#include <QWidget>
#include <QSystemTrayIcon>
#include <QFutureWatcher>
#include <QElapsedTimer>
#include <QTimer>
#include <QHash>

class QLabel;
class QMenu;
class QPushButton;
class QVBoxLayout;
class Hub : public QWidget {
public:
    explicit Hub(const QString &settingsPath, Settings settings);
    void present();
    void refresh();
protected:
    void closeEvent(QCloseEvent *e) override;
private:
    struct Row {
        QLabel *status;
        QPushButton *open;
        QSystemTrayIcon *tray;
    };
    struct Request { qint64 pid; Operation operation; bool restart; };
    struct Pending { qint64 pid; bool restart; qint64 deadline; };
    QString path, program;
    Settings settings;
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
    void render();
    void receive();
    void edit(const Profile &profile);
    void populate(QMenu *menu, const Profile &p, bool tray);
    void request(const Profile &p, Operation op, bool restart=false);
    bool busy(const Profile &p) const;
    void execute(const Profile &p, const Request &action);
    void start(const Profile &p);
    void report(const QString &message);
    bool persist(Settings next);
    bool hasTray() const;
    void exitHub();
    qint64 pid(const Profile &p) const;
};
