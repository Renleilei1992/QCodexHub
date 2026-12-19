#include "hub.h"
#include "icons.h"
#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>

namespace {
const auto user = [] { return QDir::homePath(); };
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
QPushButton:disabled { color:#96a0b4; background:#f6f7fa; border-color:#e7eaf0; }
QMenu { background:white; padding:5px; border:1px solid #dfe4ef; }
QMenu::item { padding:7px 25px 7px 12px; border-radius:5px; }
QMenu::item:selected { background:#e9edff; }
QMenu::item:disabled { color:#8790a2; }
QMenu::separator { height:1px; margin:5px; background:#e8eaf1; }
QLineEdit:focus { border-color:#5363d4; }
)";
}

Hub::Hub(const QString &settingsPath, Settings value)
    : path(settingsPath),program(Platform::executable()),settings(std::move(value)) {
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
    summary = label("正在查找实例…","caption");
    summary->setWordWrap(true);
    titles->addWidget(summary);
    bar->addLayout(titles);
    bar->addStretch();
    auto add = button("＋  添加实例","primary");
    connect(add,&QPushButton::clicked,this,[this]{edit({},true);});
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
    auto refreshBtn = button("刷新","link");
    connect(refreshBtn,&QPushButton::clicked,this,[this]{notice->hide(); refresh();});
    footer->addWidget(refreshBtn);
    auto folder = button("管理器配置目录","link");
    connect(folder,&QPushButton::clicked,this,[this]{
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
    });
    footer->addWidget(folder);
    footer->addStretch();
    auto quit = button("退出管理器");
    quit->setToolTip("保持所有 Codex 实例运行");
    connect(quit,&QPushButton::clicked,this,&Hub::exitHub);
    footer->addWidget(quit);
    main->addLayout(footer);
    snapshot.error="正在查找实例…";
    rebuild();
    connect(&watcher,&QFutureWatcher<Snapshot>::finished,this,&Hub::receive);
    connect(&timer,&QTimer::timeout,this,&Hub::refresh);
    timer.start(4500);
    refresh();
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
    return instancePid(snapshot,p,user());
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
            report(p.name+" 的状态变化未确认，请检查客户端。");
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
        if (pending.contains(p.id)) state=pending[p.id].pid ? "等待退出…" : "启动中…";
        else if (wait) state="正在核对进程…";
        else if (id<0) state=snapshot.error.isEmpty() ? "匹配到多个进程" : "未确认";
        else if (id>0) state=QString("运行中  ·  PID %1").arg(id);
        else state="未运行";
        row.status->setText("●  "+state);
        row.status->setStyleSheet(QString("font-size:13px;color:%1;").arg(
            wait ? "#445ac8" : id>0 ? "#11825e" : "#68748b"));
        row.open->setText(id>0 ? "显示窗口" : "启动");
        row.open->setEnabled(!wait && id>=0);
        if (row.tray) row.tray->setToolTip(p.name+" · "+state);
    }
    summary->setText(snapshot.error.isEmpty() ?
        QString("%1 个实例   /   %2 个运行中").arg(settings.profiles.size()).arg(count) : snapshot.error);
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
        name->setToolTip(p.name);
        info->addWidget(name);
        auto status=label({},"caption");
        info->addWidget(status);
        auto location=label(p.primary() ? "~/.codex  ·  默认" : "~/.codex-profile-"+p.id.toLower()+"/home","caption");
        location->setToolTip(QDir::toNativeSeparators(p.home(user())));
        info->addWidget(location);
        line->addLayout(info,1);
        auto open=button("启动");
        open->setAccessibleName(p.name+" 启动或显示");
        open->setMinimumWidth(98);
        connect(open,&QPushButton::clicked,this,[this,p]{request(p,Operation::Show);});
        line->addWidget(open);
        auto configure=button("配置","link");
        configure->setAccessibleName(p.name+" 配置");
        connect(configure,&QPushButton::clicked,this,[this,p]{edit(p,false);});
        line->addWidget(configure);
        auto more=button("•••");
        more->setAccessibleName(p.name+" 更多操作");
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
        rows.insert(p.id,{status,open,tray});
    }
    stack->addStretch(1);
    list->addWidget(cards);
    render();
}

bool Hub::busy(const Profile &p) const {
    return pending.contains(p.id) || verifying.contains(p.id) || queued.contains(p.id);
}

void Hub::request(const Profile &p, Operation op, bool restart) {
    if (busy(p) || !rows.contains(p.id)) return;
    const auto id=pid(p);
    if (id<0 || (!id && op!=Operation::Show)) {
        report(p.name+" 的进程未确认，请刷新后重试。");
        refresh();
        return;
    }
    if (op==Operation::Quit) {
        const QString action=restart ? "重启" : "退出";
        const auto prompt=QString("确定要%1 %2（实例 %3，PID %4）吗？\n正在执行的任务可能会中断。")
                          .arg(action,p.name,p.id).arg(id);
        if (QMessageBox::question(this,action+"实例",prompt,
                                  QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes) return;
    }
    notice->hide();
    queued.insert(p.id,{id,op,restart});
    refresh();
    render();
}

void Hub::execute(const Profile &p, const Request &action) {
    if (pid(p)!=action.pid) {
        report(p.name+" 的进程状态已变化或无法确认，已取消操作。");
        return;
    }
    if (!action.pid) {
        start(p);
        return;
    }
    if (action.restart && !p.primary()) {
        auto error=checkClient(program);
        if (error.isEmpty()) error=prepareProfile(p,user());
        if (!error.isEmpty()) {
            report(p.name+" 无法重启 · "+error);
            return;
        }
    }
    const auto error=Platform::control(program,action.pid,action.operation);
    if (!error.isEmpty()) report(p.name+" · "+error);
    else if (action.operation==Operation::Quit)
        pending.insert(p.id,{action.pid,action.restart,clock.elapsed()+20000});
}

void Hub::start(const Profile &p) {
    auto error=p.primary() ? QString{} : checkClient(program);
    if (error.isEmpty()) error=prepareProfile(p,user());
    if (error.isEmpty()) error=Platform::launch(launchSpec(p,user(),program));
    if (error.isEmpty()) pending.insert(p.id,{0,false,clock.elapsed()+20000});
    else report(p.name+" 启动失败 · "+error);
}

void Hub::populate(QMenu *menu, const Profile &p, bool tray) {
    const auto id=pid(p);
    const bool ready=!busy(p) && id>=0;
    const bool running=ready && id>0;
    if (tray) {
        menu->addAction(p.name+" · "+rows.value(p.id).status->text())->setEnabled(false);
        menu->addSeparator();
    }
    menu->addAction(id>0 ? "显示窗口" : "启动实例",this,[this,p]{request(p,Operation::Show);})->setEnabled(ready);
    menu->addAction("隐藏窗口",this,[this,p]{request(p,Operation::Hide);})->setEnabled(running);
    menu->addAction("重启实例…",this,[this,p]{request(p,Operation::Quit,true);})->setEnabled(running);
    menu->addAction("退出实例…",this,[this,p]{request(p,Operation::Quit);})->setEnabled(running);
    menu->addSeparator();
    const auto open=[this,menu](const QString &title,const QString &file) {
        auto action=menu->addAction(title,this,[this,file]{
            if (!QDesktopServices::openUrl(QUrl::fromLocalFile(file)))
                report("无法打开 "+QDir::toNativeSeparators(file));
        });
        action->setEnabled(QFileInfo::exists(file));
    };
    open("打开数据目录",p.home(user()));
    open("打开配置文件",p.home(user())+"/config.toml");
    if (tray) {
        menu->addAction("配置实例…",this,[this,p]{present(); edit(p,false);});
        menu->addSeparator();
        menu->addAction("打开管理器",this,&Hub::present);
        menu->addAction("退出管理器",this,&Hub::exitHub);
    } else if (!p.primary()) {
        menu->addSeparator();
        menu->addAction("从列表移除…",this,[this,p]{
            if (QMessageBox::question(this,"移除实例",
                QString("从列表中移除 %1（实例 %2）？\n保留所有数据和运行中的客户端。重新添加同一字母即可恢复关联。").arg(p.name,p.id),
                QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes || busy(p)) return;
            auto next=settings;
            next.profiles.removeIf([&](const Profile &item){return item.id==p.id;});
            persist(next);
        })->setEnabled(!busy(p));
    }
}

bool Hub::persist(Settings next) {
    const auto error=next.save(path);
    if (!error.isEmpty()) {
        report("无法保存管理器设置 · "+error);
        return false;
    }
    settings=std::move(next);
    rebuild();
    if (!hasTray() && !isVisible()) present();
    return true;
}

void Hub::edit(Profile p, bool add) {
    QDialog dialog(this);
    dialog.setWindowTitle(add ? "添加实例" : "配置实例 "+p.id);
    dialog.setMinimumWidth(440);
    auto layout=new QVBoxLayout(&dialog);
    layout->setContentsMargins(22,20,22,20);
    layout->setSpacing(15);
    auto form=new QFormLayout;
    form->setSpacing(12);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    auto ids=new QComboBox(&dialog);
    if (add) {
        for (char id='B';id<='Z';++id) {
            const QString key=QChar::fromLatin1(id);
            if (!rows.contains(key)) ids->addItem(key);
        }
        if (!ids->count()) { report("已使用全部 26 个实例标识。"); return; }
    } else {
        ids->addItem(p.id);
        ids->setEnabled(false);
    }
    form->addRow("实例标识",ids);
    auto name=new QLineEdit(p.name);
    name->setMaxLength(40);
    name->setClearButtonEnabled(true);
    form->addRow("显示名称",name);
    auto icons=new QHBoxLayout;
    auto preview=new QLabel;
    auto choose=button("选择图标…");
    auto reset=button("恢复默认","link");
    icons->addWidget(preview);
    icons->addSpacing(6);
    icons->addWidget(choose);
    icons->addWidget(reset);
    icons->addStretch();
    form->addRow("图标",icons);
    auto tray=new QCheckBox("显示独立托盘图标");
    tray->setChecked(p.tray);
    form->addRow("",tray);
    layout->addLayout(form);
    auto location=label({},"caption");
    location->setWordWrap(true);
    location->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(location);
    auto buttons=new QDialogButtonBox;
    auto cancel=button("取消");
    auto save=button(add ? "添加" : "保存","primary");
    buttons->addButton(cancel,QDialogButtonBox::RejectRole);
    buttons->addButton(save,QDialogButtonBox::AcceptRole);
    save->setDefault(true);
    layout->addWidget(buttons);
    const auto updateIcon=[&] {
        preview->setPixmap(badge(p).pixmap(42,42));
        preview->setToolTip(QDir::toNativeSeparators(p.icon));
        reset->setEnabled(!p.icon.isEmpty());
    };
    const auto updateId=[&] {
        p.id=ids->currentText();
        if (add && !name->isModified()) name->setText("Codex "+p.id);
        const bool reuse=QFileInfo::exists(p.base(user()));
        location->setText((reuse ? "沿用现有数据目录" : "首次启动时创建数据目录")
                          +QString("\n")+QDir::toNativeSeparators(p.home(user())));
        updateIcon();
    };
    connect(ids,&QComboBox::currentTextChanged,&dialog,updateId);
    connect(choose,&QPushButton::clicked,&dialog,[&]{
        const auto file=QFileDialog::getOpenFileName(&dialog,"选择实例图标",p.icon,
                                                     "图标或图片 (*.png *.ico *.jpg *.jpeg)");
        if (file.isEmpty()) return;
        if (QIcon(file).pixmap(32,32).isNull()) {
            QMessageBox::warning(&dialog,"图标不可用","请选择可读取的图片文件。");
            return;
        }
        p.icon=file;
        updateIcon();
    });
    connect(reset,&QPushButton::clicked,&dialog,[&]{p.icon.clear(); updateIcon();});
    connect(name,&QLineEdit::textChanged,&dialog,[&]{save->setEnabled(!name->text().trimmed().isEmpty());});
    connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
    updateId();
    name->setFocus();
    name->selectAll();
    if (dialog.exec()!=QDialog::Accepted) return;
    p.name=name->text().trimmed();
    p.tray=tray->isChecked();
    auto next=settings;
    if (add) {
        next.profiles.append(p);
        std::sort(next.profiles.begin(),next.profiles.end(),[](const auto &a,const auto &b){return a.id<b.id;});
    } else {
        for (auto &entry : next.profiles) if (entry.id==p.id) entry=p;
    }
    persist(next);
}
