#include "hub.h"
#include "icons.h"
#include "language.h"
#include "profiledialog.h"
#include <QApplication>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>

namespace {
bool needsClientCheck(const Profile &p) {
    return !p.primary() || p.connection.usesKey() || !p.connection.variables.isEmpty();
}

QPushButton *button(const QString &text, const QString &kind = {}) {
    auto b = new QPushButton(text);
    b->setObjectName(kind);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}
QLabel *label(const QString &text, const QString &kind) {
    auto w = new QLabel(text);
    w->setTextFormat(Qt::PlainText);
    w->setObjectName(kind);
    return w;
}
const char hubStyle[] = R"(
QWidget { color:#202941; font-size:14px; }
QWidget#hub, QDialog { background:#f5f7fb; }
QWidget#canvas, QScrollArea, QScrollArea > QWidget > QWidget { background:transparent; border:0; }
QFrame#card { background:white; border:1px solid #dfe4ef; border-radius:15px; }
QLabel { background:transparent; }
QLabel#heading { font-size:24px; font-weight:700; }
QLabel#name { font-size:16px; font-weight:600; }
QLabel#caption { color:#616c83; font-size:13px; }
QLabel#validationError { color:#b33535; font-size:13px; }
QLabel#notice { color:#914912; background:#fff2da; padding:9px; border-radius:6px; }
QPushButton, QLineEdit, QComboBox {
 border:1px solid #dce1ee; padding:8px 14px; background:white; border-radius:8px;
}
QPushButton:hover { background:#f0f4ff; border-color:#aebbe7; }
QPushButton:pressed { background:#e1e7fc; }
QPushButton#primary { background:#4154ce; color:white; border-color:#4154ce; font-weight:600; }
QPushButton#primary:hover { background:#303fa9; }
QPushButton#link { background:transparent; border-color:transparent; color:#4154bf; padding:6px 8px; }
QPushButton#link:hover { background:#e7ebfa; }
QPushButton#language { color:#4154bf; border:0; background:transparent; padding:7px 19px 7px 8px; }
QPushButton#language:hover, QPushButton#language:pressed { background:#e7ebfa; }
QPushButton#language::menu-indicator { subcontrol-position:right center; right:5px; }
QPushButton:disabled, QPushButton#primary:disabled, QPushButton#link:disabled {
 color:#8993aa; background:#f0f2f8; border-color:#e2e6ef;
}
QComboBox { padding-right:32px; }
QTabWidget::pane { border:0; border-top:1px solid #d8deef; }
QTabBar::tab { padding:9px 16px; color:#596582; border-bottom:2px solid transparent; }
QTabBar::tab:selected { border-bottom-color:#4656d1; color:#3647c1; font-weight:600; }
QTabBar::tab:hover { background:#e9edff; }
QComboBox::drop-down { border:0; width:0; }
QComboBox QAbstractItemView { color:#202941; background:white; selection-background-color:#e9edff; selection-color:#202941; }
QMenu { background:white; padding:5px; border:1px solid #dfe4ef; }
QMenu::item { padding:7px 25px 7px 12px; border-radius:5px; }
QMenu#languages::item { padding-left:28px; }
QMenu::item:selected { background:#e9edff; }
QMenu::item:disabled { color:#8790a2; }
QMenu::separator { height:1px; margin:5px; background:#e8eaf1; }
QLineEdit:focus, QComboBox:focus { border-color:#5363d4; }
)";
}

Hub::Hub(const QString &settingsPath, Settings value, UiLanguage &uiLanguage, const QString &userHome)
    : path(settingsPath),program(Platform::executable()),home(userHome),settings(std::move(value)),language(uiLanguage) {
    setObjectName("hub");
    setStyleSheet(hubStyle);
    setWindowTitle("QCodexHub");
    setMinimumSize(640,360);
    resize(710,settings.profiles.size()>2 ? 515 : 405);
    clock.start();
    auto main = new QVBoxLayout(this);
    main->setContentsMargins(26,24,26,16);
    main->setSpacing(14);
    auto bar = new QHBoxLayout;
    auto mark = new QLabel;
    mark->setPixmap(appIcon().pixmap(40,40));
    bar->addWidget(mark);
    bar->addSpacing(6);
    auto titles = new QVBoxLayout;
    titles->setSpacing(3);
    titles->addWidget(label("QCodexHub","heading"));
    summary = label({},"caption");
    summary->setWordWrap(true);
    titles->addWidget(summary);
    bar->addLayout(titles,1);
    languageButton=button({},"language");
    languageButton->setIcon(languageIcon());
    languageButton->setIconSize(QSize(18,18));
    auto languages=new QMenu(languageButton);
    languages->setObjectName("languages");
    for (const auto &code : {"system","zh_CN","en"}) {
        auto entry=languages->addAction(QString::fromLatin1(code));
        entry->setCheckable(true);
        entry->setData(QString::fromLatin1(code));
    }
    connect(languages,&QMenu::triggered,this,[this](QAction *entry){
        if (language.select(entry->data().toString())) {
            notice->hide();
            if (!snapshot.error.isEmpty()) {
                snapshot.error=tr("Checking profiles…");
                refresh();
            }
        } else report(tr("Could not save the language preference."));
        retranslate();
    });
    languageButton->setMenu(languages);
    bar->addWidget(languageButton);
    bar->addSpacing(4);
    add = button({},"primary");
    connect(add,&QPushButton::clicked,this,[this]{edit({});});
    bar->addWidget(add);
    main->addLayout(bar);
    notice = label({},"notice");
    notice->setWordWrap(true);
    notice->hide();
    main->addWidget(notice);
    auto scroll = new QScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto canvas = new QWidget;
    canvas->setObjectName("canvas");
    list = new QVBoxLayout(canvas);
    list->setContentsMargins(0,2,3,0);
    scroll->setWidget(canvas);
    main->addWidget(scroll,1);
    auto footer = new QHBoxLayout;
    refreshBtn = button({},"link");
    connect(refreshBtn,&QPushButton::clicked,this,[this]{notice->hide(); refresh();});
    footer->addWidget(refreshBtn);
    folder = button({},"link");
    connect(folder,&QPushButton::clicked,this,[this]{
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
    });
    footer->addWidget(folder);
    footer->addStretch();
    quit = button({});
    connect(quit,&QPushButton::clicked,this,&Hub::exitHub);
    footer->addWidget(quit);
    main->addLayout(footer);
    snapshot.error=tr("Checking profiles…");
    retranslate();
    rebuild();
    connect(&watcher,&QFutureWatcher<Snapshot>::finished,this,&Hub::receive);
    connect(&timer,&QTimer::timeout,this,&Hub::refresh);
    timer.start(4500);
    refresh();
}

void Hub::retranslate() {
    const auto languageName=[](const QString &code) -> QString {
        return code=="zh_CN" ? QStringLiteral("简体中文") : QStringLiteral("English");
    };
    languageButton->setText(languageName(language.current()));
    languageButton->setAccessibleName(tr("Language"));
    languageButton->setToolTip(tr("Language"));
    for (auto *entry : languageButton->menu()->actions()) {
        const auto code=entry->data().toString();
        entry->setText(code=="system" ? tr("System default") : languageName(code));
        entry->setChecked(code==language.preference());
    }
    add->setText(tr("＋  Add profile"));
    refreshBtn->setText(tr("Refresh"));
    folder->setText(tr("Settings folder"));
    quit->setText(tr("Quit manager"));
    quit->setToolTip(tr("Leave all Codex clients running"));
    if (!cards) return;
    for (const auto &p : settings.profiles) translateRow(p,rows.value(p.id));
    render();
}

void Hub::translateRow(const Profile &p, const Row &row) {
    row.location->setText(p.primary() ? tr("%1  ·  Default").arg(p.home("~")) : p.home("~"));
    // Keep the action column aligned for both running and stopped profiles.
    row.open->setMinimumWidth(qMax(98,row.open->fontMetrics().horizontalAdvance(tr("Show window"))+32));
    row.open->setAccessibleName(tr("Launch or show %1").arg(p.name));
    row.configure->setText(tr("Edit"));
    row.configure->setAccessibleName(tr("Edit %1").arg(p.name));
    row.more->setAccessibleName(tr("More actions for %1").arg(p.name));
}

void Hub::present() {
    showNormal();
    raise();
    activateWindow();
}
bool Hub::hasTray() const {
    for (const auto &r : rows) if (r.tray && r.tray->isVisible()) return true;
    return false;
}
void Hub::closeEvent(QCloseEvent *e) {
    if (!quitting && hasTray()) { hide(); e->ignore(); }
    else { e->accept(); qApp->quit(); }
}
void Hub::exitHub() {
    quitting = true;
    qApp->quit();
}
void Hub::report(const QString &message) {
    notice->setText(message);
    notice->show();
    if (!isVisible()) present();
}

qint64 Hub::pid(const Profile &p) const {
    return instancePid(snapshot,p,home);
}
void Hub::refresh() {
    if (scanning) return;
    scanning=true;
    // A click must be checked against a scan that began after the click.
    verifying.swap(queued);
    if (!QFileInfo::exists(program)) program=Platform::executable();
    watcher.setFuture(QtConcurrent::run([app=program]{return Platform::scan(app);}));
}
void Hub::receive() {
    snapshot=watcher.result();
    for (const auto &p : settings.profiles) {
        if (verifying.contains(p.id)) {
            execute(p,verifying.take(p.id));
            continue;
        }
        if (!pending.contains(p.id)) continue;
        const auto action=pending.value(p.id);
        const auto current=pid(p);
        if (action.pid==0 && current>0) pending.remove(p.id);
        else if (clock.elapsed()>=action.deadline || (action.pid>0 && current>0 && current!=action.pid)) {
            pending.remove(p.id);
            report(tr("Could not confirm the status of %1. Check the client.").arg(p.name));
        } else if (action.pid>0 && current==0) {
            pending.remove(p.id);
            if (action.restart) start(p);
        }
    }
    scanning=false;
    const int interval=pending.isEmpty() ? 4500 : 900;
    if (timer.interval()!=interval) timer.setInterval(interval);
    render();
    if (!queued.isEmpty()) refresh();
}
void Hub::render() {
    int count=0;
    for (const auto &p : settings.profiles) {
        const auto row=rows.value(p.id);
        const auto id=pid(p);
        if (id>0) ++count;
        const auto wait=busy(p);
        QString state;
        if (pending.contains(p.id)) state=pending[p.id].pid ? tr("Waiting for exit…") : tr("Starting…");
        else if (wait) state=tr("Checking process…");
        else if (id<0) state=snapshot.error.isEmpty() ? tr("Multiple matches") : tr("Unknown");
        else if (id>0) state=tr("Running  ·  PID %1").arg(id);
        else state=tr("Not running");
        row.status->setText("●  "+state);
        row.status->setStyleSheet(QString("font-size:13px;color:%1;").arg(
            wait ? "#445ac8" : id>0 ? "#11825e" : "#68748b"));
        row.open->setText(id>0 ? tr("Show window") : tr("Launch"));
        row.open->setEnabled(!wait && id>=0);
        if (row.tray) row.tray->setToolTip(p.identifier()+" · "+p.name+" · "+state);
    }
    summary->setText(snapshot.error.isEmpty() ?
        tr("%1 of %2 running").arg(count).arg(settings.profiles.size()) : snapshot.error);
}

void Hub::rebuild() {
    if (cards) {
        for (const auto &r : rows) if (r.tray) r.tray->hide();
        list->removeWidget(cards);
        cards->hide();
        cards->deleteLater();
    }
    rows.clear();
    cards = new QWidget;
    auto stack=new QVBoxLayout(cards);
    stack->setContentsMargins(0,0,0,0);
    stack->setSpacing(12);
    for (const auto &p : settings.profiles) {
        auto frame=new QFrame;
        frame->setObjectName("card");
        auto line=new QHBoxLayout(frame);
        line->setContentsMargins(18,17,16,17);
        line->setSpacing(10);
        const auto icon=badge(p);
        auto image=new QLabel;
        image->setPixmap(icon.pixmap(48,48));
        line->addWidget(image);
        line->addSpacing(4);
        auto info=new QVBoxLayout;
        info->setSpacing(5);
        auto name=label(p.name,"name");
        name->setMinimumWidth(85);
        name->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
        name->setToolTip(p.identifier()+" · "+p.name);
        info->addWidget(name);
        auto status=label({},"caption");
        info->addWidget(status);
        auto location=label({},"caption");
        location->setToolTip(QDir::toNativeSeparators(p.home(home)));
        info->addWidget(location);
        line->addLayout(info,1);
        auto open=button({});
        connect(open,&QPushButton::clicked,this,[this,p]{request(p,Operation::Show);});
        line->addWidget(open);
        auto configure=button({},"link");
        connect(configure,&QPushButton::clicked,this,[this,p]{edit(p);});
        line->addWidget(configure);
        auto more=button("•••");
        connect(more,&QPushButton::clicked,this,[this,p,more]{
            QMenu menu(this);
            populate(&menu,p,false);
            menu.exec(more->mapToGlobal(QPoint(0,more->height())));
        });
        line->addWidget(more);
        stack->addWidget(frame);
        QSystemTrayIcon *tray=nullptr;
        if (p.tray && QSystemTrayIcon::isSystemTrayAvailable()) {
            tray=new QSystemTrayIcon(icon,cards);
            auto context=new QMenu(cards);
            connect(context,&QMenu::aboutToShow,this,[this,context,p]{
                context->clear();
                populate(context,p,true);
            });
            tray->setContextMenu(context);
#ifndef Q_OS_MACOS
            connect(tray,&QSystemTrayIcon::activated,this,[this,p](auto reason){
                if (reason==QSystemTrayIcon::Trigger) request(p,Operation::Show);
            });
#endif
            tray->show();
        }
        Row row{status,open,tray,location,configure,more};
        translateRow(p,row);
        rows.insert(p.id,row);
    }
    stack->addStretch(1);
    list->addWidget(cards);
    render();
}

bool Hub::busy(const Profile &p) const {
    return pending.contains(p.id) || verifying.contains(p.id) || queued.contains(p.id);
}

bool Hub::confirm(const QString &title, const QString &message) {
    QMessageBox box(QMessageBox::Question,title,message,QMessageBox::Yes|QMessageBox::Cancel,this);
    box.setTextFormat(Qt::PlainText);
    box.button(QMessageBox::Yes)->setText(title);
    box.button(QMessageBox::Cancel)->setText(tr("Cancel"));
    box.setDefaultButton(QMessageBox::Cancel);
    return box.exec()==QMessageBox::Yes;
}

void Hub::request(const Profile &p, Operation op, bool restart) {
    if (busy(p) || !rows.contains(p.id)) return;
    const auto id=pid(p);
    if (id<0 || (!id && op!=Operation::Show)) {
        report(tr("Could not verify the process for %1. Refresh and try again.").arg(p.name));
        refresh();
        return;
    }
    if (op==Operation::Quit) {
        const auto title=restart ? tr("Restart profile") : tr("Quit profile");
        const auto prompt=restart ? tr("Restart %1 (profile %2, PID %3)?\nThis may interrupt active tasks.")
                                  : tr("Quit %1 (profile %2, PID %3)?\nThis may interrupt active tasks.");
        if (!confirm(title,prompt.arg(p.name,p.identifier(),QString::number(id)))) return;
    }
    if (needsClientCheck(p) && (!id || restart)) {
        QString stamp;
        const auto error=checkClient(program,&stamp);
        if (!error.isEmpty()) { report(error); return; }
        if (stamp!=confirmedClient) {
            const auto message=tr("Check the client path before sharing any saved keys or environment variables. Verify the account and workspace in each window. The client may ignore separate data folders.\n\nContinue with this client for this session?\n%1");
            if (!confirm(tr("Continue"),message.arg(QDir::toNativeSeparators(program)))) return;
            confirmedClient=stamp;
        }
    }
    notice->hide();
    queued.insert(p.id,{id,op,restart});
    refresh();
    render();
}

void Hub::execute(const Profile &p, const Request &action) {
    if (pid(p)!=action.pid) {
        report(tr("Action canceled. The process for %1 changed or could not be verified.").arg(p.name));
        return;
    }
    if (!action.pid) {
        start(p);
        return;
    }
    if (action.restart) {
        auto error=checkLaunch(p);
        if (error.isEmpty()) {
            auto spec=launchSpec(p,home,program);
            error=configureLaunch(settings,p,home,systemVault(),spec);
        }
        if (!error.isEmpty()) {
            report(tr("Could not restart %1. %2").arg(p.name,error));
            return;
        }
    }
    const auto error=Platform::control(program,action.pid,action.operation);
    if (!error.isEmpty()) report(p.name+" · "+error);
    else if (action.operation==Operation::Quit)
        pending.insert(p.id,{action.pid,action.restart,clock.elapsed()+20000});
}

QString Hub::checkLaunch(const Profile &p) const {
    if (needsClientCheck(p)) {
        QString stamp;
        const auto error=checkClient(program,&stamp);
        if (!error.isEmpty()) return error;
        if (stamp!=confirmedClient) return tr("The desktop app changed. Check the installation and try again.");
    }
    return prepareProfile(p,home);
}

void Hub::start(const Profile &p) {
    auto error=checkLaunch(p);
    if (error.isEmpty()) {
        auto spec=launchSpec(p,home,program);
        error=configureLaunch(settings,p,home,systemVault(),spec);
        if (error.isEmpty()) error=Platform::launch(spec);
    }
    if (error.isEmpty()) pending.insert(p.id,{0,false,clock.elapsed()+20000});
    else report(tr("Could not launch %1. %2").arg(p.name,error));
}

void Hub::populate(QMenu *menu, const Profile &p, bool tray) {
    const auto id=pid(p);
    const bool ready=!busy(p) && id>=0;
    const bool running=ready && id>0;
    if (tray) {
        menu->addAction(p.identifier()+" · "+p.name+" · "+rows.value(p.id).status->text())->setEnabled(false);
        menu->addSeparator();
    }
    menu->addAction(id>0 ? tr("Show window") : tr("Launch profile"),this,[this,p]{request(p,Operation::Show);})->setEnabled(ready);
    menu->addAction(tr("Hide window"),this,[this,p]{request(p,Operation::Hide);})->setEnabled(running);
    menu->addAction(tr("Restart profile…"),this,[this,p]{request(p,Operation::Quit,true);})->setEnabled(running);
    menu->addAction(tr("Quit profile…"),this,[this,p]{request(p,Operation::Quit);})->setEnabled(running);
    menu->addSeparator();
    const auto open=[this,menu](const QString &title,const QString &file) {
        auto action=menu->addAction(title,this,[this,file]{
            if (!QDesktopServices::openUrl(QUrl::fromLocalFile(file)))
                report(tr("Could not open %1").arg(QDir::toNativeSeparators(file)));
        });
        action->setEnabled(QFileInfo::exists(file));
    };
    open(tr("Open data folder"),p.home(home));
    open(tr("Open configuration file"),p.home(home)+"/config.toml");
    if (tray) {
        menu->addAction(tr("Edit profile…"),this,[this,p]{present(); edit(p);});
        menu->addSeparator();
        menu->addAction(tr("Open manager"),this,&Hub::present);
        menu->addAction(tr("Quit manager"),this,&Hub::exitHub);
    } else if (!p.primary()) {
        menu->addSeparator();
        menu->addAction(tr("Remove from list…"),this,[this,p]{
            const auto prompt=tr("Remove %1 (profile %2) from the list?\nYour data and running client will be kept. Select folder %3 when adding the profile again.");
            auto message=prompt.arg(p.name,p.identifier(),p.id);
            if (!p.connection.empty())
                message+=tr("\nThe manager will restore the previous provider and delete its stored credentials for this profile.");
            if (!confirm(tr("Remove profile"),message) || busy(p)) return;
            auto next=settings;
            next.profiles.removeIf([&](const Profile &item){return item.id==p.id;});
            persist(next,p.id);
        })->setEnabled(!busy(p));
    }
}

bool Hub::persist(Settings next,const QString &id,const SecretChanges &changes) {
    QString warning;
    const auto error=saveConnections(path,home,settings,next,id,changes,systemVault(),warning);
    if (!error.isEmpty()) {
        report(tr("Could not save manager settings. %1").arg(error));
        return false;
    }
    settings=std::move(next);
    rebuild();
    if (!warning.isEmpty()) report(warning);
    if (!hasTray() && !isVisible()) present();
    return true;
}

void Hub::edit(const Profile &profile) {
    const bool adding=profile.id.isEmpty();
    if (adding && rows.size()>=26) {
        report(tr("All 26 profile folders are in use."));
        return;
    }
    ProfileDialog dialog(settings,profile,home,this);
    if (dialog.exec()!=QDialog::Accepted) return;
    const auto p=dialog.profile();
    auto next=settings;
    if (adding) {
        if (dialog.selectedFolder()!=folderState(p,home)) {
            report(tr("The data folder changed. Reopen Add profile and check your selection."));
            return;
        }
        if (dialog.selectedFolder()==FolderState::New) {
            const auto error=createProfile(p,home,dialog.selectedDefaults());
            if (!error.isEmpty()) { report(error); return; }
        }
        next.profiles.append(p);
        std::sort(next.profiles.begin(),next.profiles.end(),[](const auto &a,const auto &b){return a.id<b.id;});
    } else {
        for (auto &entry : next.profiles) if (entry.id==p.id) entry=p;
    }
    persist(next,p.id,dialog.changes());
}
