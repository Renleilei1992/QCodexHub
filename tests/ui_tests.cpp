#include "hub.h"
#include "client_fixture.h"
#include "testvault.h"
#include "icons.h"
#include "language.h"
#include "profiledialog.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>

namespace {
const Profile b{"B","Codex B",{}};
const Settings pairSettings{{{"A","Codex A",{}},b}};
QMutex guard;
Snapshot processes;
QList<QPair<qint64,Operation>> controls;
int starts;
QString clientPath;

void setProcesses(qint64 a, qint64 second,const QString &user=QDir::homePath()) {
    QMutexLocker lock(&guard);
    processes={};
    if (a) processes.instances.append(Instance{a,{}});
    if (second) processes.instances.append(Instance{second,{"--user-data-dir="+b.desktop(user)}});
}
QPushButton *findButton(QWidget &parent,const QString &text) {
    for (auto *button : parent.findChildren<QPushButton *>())
        if (button->text()==text || button->accessibleName()==text) return button;
    return nullptr;
}
void chooseMenu(QWidget &parent, const QString &name, const QString &action,
                const QString &expectedButton, bool confirm) {
    auto *more=findButton(parent,Hub::tr("More actions for %1").arg(name));
    QVERIFY(more);
    QTimer::singleShot(0,[action,expectedButton,confirm]{
        auto *menu=qobject_cast<QMenu *>(QApplication::activePopupWidget());
        QVERIFY(menu);
        menu->close();
        for (auto *item : menu->actions()) {
            if (item->text()!=action) continue;
            QVERIFY(item->isEnabled());
            QTimer::singleShot(0,[expectedButton,confirm]{
                auto *box=qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
                QVERIFY(box);
                // macOS ignores QMessageBox window titles. Check the actual action.
                const auto label=box->button(QMessageBox::Yes)->text();
                const auto cancel=box->button(QMessageBox::Cancel)->text();
                box->button(confirm ? QMessageBox::Yes : QMessageBox::Cancel)->click();
                QCOMPARE(label,expectedButton);
                QCOMPARE(cancel,Hub::tr("Cancel"));
            });
            item->trigger();
            return;
        }
        QFAIL("Missing menu entry");
    });
    more->click();
}
void preview(QWidget &widget,const QString &name) {
    const auto dir=qEnvironmentVariable("QCODEXHUB_TEST_PREVIEW");
    if (!dir.isEmpty()) QVERIFY(widget.grab().save(dir+"/"+name+".png"));
}
}

TestVault testStore;
Vault &systemVault() { return testStore; }
QString Platform::executable() { return clientPath; }
Snapshot Platform::scan(const QString &) {
    QMutexLocker lock(&guard);
    return processes;
}
QString Platform::launch(const Launch &spec) {
    if (!spec.args.isEmpty()) return "Unexpected profile";
    ++starts;
    return {};
}
QString Platform::control(const QString &,qint64 pid,Operation op) {
    controls.append({pid,op});
    return {};
}

class UiTests : public QObject {
    Q_OBJECT
    QTemporaryDir preferences;
    UiLanguage language{preferences.filePath("ui.ini")};
private slots:
    void init() {
        QVERIFY(language.select("zh_CN"));
        starts=0;
        clientPath.clear();
        controls.clear();
        setProcesses(101,202);
    }
    void profiles() {
        QTemporaryDir temp;
        const auto path=temp.filePath("profiles.json");
        setProcesses(101,202,temp.path());
        Hub hub(path,pairSettings,language,temp.path());
        hub.show();
        QTRY_VERIFY(findButton(hub,"显示窗口"));
        preview(hub,"overview");
        auto *add=findButton(hub,"＋  添加实例");
        QVERIFY(add);
        QTimer::singleShot(0,[]{
            auto *dialog=qobject_cast<QDialog *>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            auto *ids=dialog->findChild<QComboBox *>("dataFolder");
            auto *name=dialog->findChild<QLineEdit *>("displayName");
            auto *tray=dialog->findChild<QCheckBox *>();
            auto *save=findButton(*dialog,"添加");
            QVERIFY(ids && name && save && tray);
            QCOMPARE(ids->currentData().toString(),"C");
            QCOMPARE(name->text(),"Codex C");
            preview(*dialog,"editor");
            ids->setCurrentIndex(1);
            QCOMPARE(name->text(),"Codex D");
            name->setText("  ");
            QVERIFY(!save->isEnabled());
            name->setText("工作");
            tray->setChecked(false);
            save->click();
        });
        add->click();
        Settings saved;
        QVERIFY(saved.load(path).isEmpty());
        QCOMPARE(saved.profiles.size(),3);
        QCOMPARE(saved.profiles.last().id,"D");
        QCOMPARE(folderState(saved.profiles.last(),temp.path()),FolderState::Existing);
        QCOMPARE(saved.profiles.last().name,"工作");
        QVERIFY(!saved.profiles.last().tray);
        QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
        chooseMenu(hub,"工作","从列表移除…","移除实例",true);
        QVERIFY(saved.load(path).isEmpty());
        QCOMPARE(saved.profiles.size(),2);
        QCOMPARE(starts,0);
        QVERIFY(controls.isEmpty());
    }
    void chooseImport() {
        QTemporaryDir temp;
        const auto home=temp.path();
        const Settings defaults;
        const auto primary=defaults.profiles.first().home(home);
        QVERIFY(QDir().mkpath(primary));
        QFile env(primary+"/.env");
        QVERIFY(env.open(QIODevice::WriteOnly));
        env.write("HTTP_PROXY=http://localhost:8080\n");
        env.close();
        QFile config(primary+"/config.toml");
        QVERIFY(config.open(QIODevice::WriteOnly));
        config.write("model='gpt-example'\n[mcp_servers.demo]\nurl='https://example.org/mcp'\n");
        config.close();
        QVERIFY(createProfile(b,home).isEmpty());
        QVERIFY(QDir().mkpath(Profile{"C",{}, {}}.base(home)));
        ProfileDialog dialog(defaults,{},home,nullptr);
        dialog.show();
        auto *folders=dialog.findChild<QComboBox *>("dataFolder");
        auto *proxy=dialog.findChild<QCheckBox *>("copyNetwork");
        auto *model=dialog.findChild<QCheckBox *>("copyPreferences");
        auto *mcp=dialog.findChild<QCheckBox *>("copyMcp");
        auto *save=findButton(dialog,"添加");
        QVERIFY(folders && proxy && model && mcp && save);
        QCOMPARE(dialog.profile().id,"D");
        QVERIFY(proxy->isChecked() && !model->isChecked() && !mcp->isChecked());
        QVERIFY(dialog.selectedDefaults().servers.isEmpty());
        mcp->setChecked(true);
        QVERIFY(!dialog.selectedDefaults().servers.isEmpty());
        folders->setCurrentIndex(folders->findData("C"));
        QVERIFY(!save->isEnabled());
        folders->setCurrentIndex(folders->findData("B"));
        QVERIFY(save->isEnabled() && !proxy->isVisible());
        QVERIFY(dialog.selectedDefaults().network.isEmpty());
        QVERIFY(dialog.selectedDefaults().servers.isEmpty());
        folders->setCurrentIndex(folders->findData("D"));
        QVERIFY(proxy->isVisible());
        proxy->setChecked(false);
        QVERIFY(dialog.selectedDefaults().network.isEmpty());
        dialog.reject();
        QVERIFY(!QFileInfo::exists(dialog.profile().base(home)));
    }
    void connectionSettings() {
        QTemporaryDir temp;
        QVERIFY(createProfile(b,temp.path()).isEmpty());
        Hub hub(temp.filePath("profiles.json"),pairSettings,language,temp.path());
        ProfileDialog dialog(pairSettings,b,temp.path(),&hub);
        dialog.show();
        auto *tabs=dialog.findChild<QTabWidget *>();
        auto *mode=dialog.findChild<QComboBox *>("loginMode");
        auto *gateway=dialog.findChild<QLineEdit *>("gatewayUrl");
        auto *key=dialog.findChild<QLineEdit *>("apiKey");
        auto *model=dialog.findChild<QLineEdit *>("modelId");
        auto *save=findButton(dialog,"保存");
        QVERIFY(tabs && mode && gateway && key && model && save);
        tabs->setCurrentIndex(1);
        QCOMPARE(mode->count(),4);
        QCOMPARE(mode->currentText(),"沿用现有配置");
        mode->setCurrentIndex(int(LoginMode::ChatGPT));
        QVERIFY(save->isEnabled() && !key->isVisible());
        mode->setCurrentIndex(int(LoginMode::ApiKey));
        QVERIFY(!save->isEnabled() && key->isVisible() && !gateway->isVisible());
        key->setText("test-only");
        QVERIFY(save->isEnabled());
        mode->setCurrentIndex(int(LoginMode::Gateway));
        QVERIFY(key->text().isEmpty());
        gateway->setText("https://gateway.example.org/v1");
        model->setText("demo-model");
        QCOMPARE(key->echoMode(),QLineEdit::Password);
        key->setText("test-only");
        QVERIFY(save->isEnabled());
        QCoreApplication::processEvents();
        preview(dialog,"gateway");
        tabs->setCurrentIndex(2);
        dialog.findChild<QPushButton *>("addVariable")->click();
        auto *name=dialog.findChild<QLineEdit *>("variableName");
        auto *value=dialog.findChild<QLineEdit *>("variableValue");
        QCOMPARE(value->echoMode(),QLineEdit::Password);
        name->setText("CODEX_HOME");
        value->setText("demo-value");
        QVERIFY(!save->isEnabled());
        name->setText("HTTPS_PROXY");
        QVERIFY(save->isEnabled());
        auto next=pairSettings;
        next.profiles.last()=dialog.profile();
        QString warning;
        QVERIFY(saveConnections(temp.filePath("profiles.json"),temp.path(),pairSettings,next,"B",
                                dialog.changes(),testStore,warning).isEmpty());
        const auto updated=next.profiles.last();
        QCOMPARE(testStore.items.size(),2);
        ProfileDialog again(next,updated,temp.path(),&hub);
        again.show();
        again.findChild<QTabWidget *>()->setCurrentIndex(2);
        QVERIFY(again.findChild<QLineEdit *>("variableValue")->text().isEmpty());
        QVERIFY(again.findChild<QLineEdit *>("apiKey")->text().isEmpty());
        QVERIFY(findButton(again,"保存")->isEnabled());
        QCoreApplication::processEvents();
        preview(again,"environment");
        again.findChild<QLineEdit *>("gatewayUrl")->setText("https://other.example.org/v1");
        QVERIFY(!findButton(again,"保存")->isEnabled());
        QVERIFY(!again.findChild<QPushButton *>("testConnection")->isEnabled());
        again.reject();
        QCOMPARE(testStore.items.size(),2);
        testStore.items.clear();
    }
    void modelListOnly() {
        QTemporaryDir temp;
        QVERIFY(language.select("en"));
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost,0));
        const auto url=QString("http://127.0.0.1:%1/v1").arg(server.serverPort());
        ProfileDialog dialog(pairSettings,b,temp.path(),nullptr);
        dialog.show();
        dialog.findChild<QTabWidget *>()->setCurrentIndex(1);
        dialog.findChild<QComboBox *>("loginMode")->setCurrentIndex(int(LoginMode::Gateway));
        dialog.findChild<QLineEdit *>("gatewayUrl")->setText(url);
        dialog.findChild<QLineEdit *>("modelId")->setText("demo");
        dialog.findChild<QLineEdit *>("apiKey")->setText("test-only");
        auto *test=dialog.findChild<QPushButton *>("testConnection");
        auto *result=dialog.findChild<QLabel *>("connectionResult");
        for (int status : {200,302,401}) {
            test->click();
            QTRY_VERIFY(server.hasPendingConnections());
            auto peer=server.nextPendingConnection();
            QTRY_VERIFY(peer->peek(4096).contains("\r\n\r\n"));
            const auto header=peer->readAll();
            QVERIFY(header.startsWith("GET /v1/models HTTP/1.1\r\n"));
            QVERIFY(header.toLower().contains("authorization: bearer test-only\r\n"));
            QByteArray body=status==200 ? R"({"data":[{"id":"demo"}]})" : "test-only";
            QByteArray response="HTTP/1.1 "+QByteArray::number(status)+" Test\r\nConnection: close\r\n";
            if (status==302) response+="Location: /other\r\n";
            peer->write(response+"Content-Type: application/json\r\nContent-Length: "+
                        QByteArray::number(body.size())+"\r\n\r\n"+body);
            peer->disconnectFromHost();
            QTRY_VERIFY(test->isEnabled());
            QVERIFY(!result->text().contains("test-only"));
            QVERIFY(result->text().contains(status==200 ? "Inference was not tested" :
                                            status==302 ? "Redirect blocked" : "HTTP 401"));
            QVERIFY(!server.hasPendingConnections());
        }
    }
    void editProfile() {
        QTemporaryDir temp;
        const auto path=temp.filePath("profiles.json");
        setProcesses(101,202,temp.path());
        Hub hub(path,pairSettings,language,temp.path());
        hub.show();
        QTRY_VERIFY(findButton(hub,"显示窗口"));
        auto *configure=findButton(hub,"Codex B 配置");
        QVERIFY(configure);
        QTimer::singleShot(0,[]{
            auto *dialog=qobject_cast<QDialog *>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            auto *code=dialog->findChild<QLineEdit *>("identifier");
            auto *name=dialog->findChild<QLineEdit *>("displayName");
            auto *save=findButton(*dialog,"保存");
            QVERIFY(code && name && save);
            QVERIFY(!dialog->findChild<QComboBox *>("dataFolder"));
            QCOMPARE(code->text(),"B");
            code->setText("a");
            QVERIFY(!save->isEnabled());
            code->setText("../B");
            QVERIFY(!save->isEnabled());
            code->setText("team1");
            QVERIFY(!save->isEnabled());
            code->setText("w1");
            QCOMPARE(name->text(),"Codex W1");
            name->setFocus();
            name->selectAll();
            QTest::keyClicks(name,"Work");
            code->setText("DEV");
            QCOMPARE(name->text(),"Work");
            code->setText("W1");
            name->setText("工作账号");
            QVERIFY(save->isEnabled());
            preview(*dialog,"rename");
            save->click();
        });
        configure->click();
        Settings saved;
        QVERIFY(saved.load(path).isEmpty());
        QCOMPARE(saved.profiles.size(),2);
        auto edited=saved.profiles.last();
        QCOMPARE(edited.identifier(),"W1");
        QCOMPARE(edited.name,"工作账号");
        QCOMPARE(edited.home(QDir::homePath()),b.home(QDir::homePath()));
        auto *show=findButton(hub,"工作账号 启动或显示");
        QVERIFY(show);
        show->click();
        QTRY_COMPARE(controls.size(),1);
        QCOMPARE(controls.first().first,202);
        QCOMPARE(starts,0);
    }
    void icons() {
        QTemporaryDir dir;
        auto p=b;
        const auto fallback=badge(p).pixmap(32,32).toImage();
        QVERIFY(!fallback.isNull());
        auto file=dir.filePath("图标.png");
        QPixmap icon(32,32);
        icon.fill(Qt::red);
        QVERIFY(icon.save(file));
        p.icon=file;
        QCOMPARE(badge(p).pixmap(32,32).toImage().pixelColor(16,16),QColor(Qt::red));
        p.icon=dir.filePath("missing.png");
        QCOMPARE(badge(p).pixmap(32,32).toImage(),fallback);
    }
    void verifyTarget() {
        QTemporaryDir temp;
        Hub hub(temp.filePath("settings.json"),pairSettings,language);
        hub.show();
        auto *show=findButton(hub,"Codex B 启动或显示");
        QVERIFY(show);
        QTRY_VERIFY(show->isEnabled());
        show->click();
        QTRY_COMPARE(controls.size(),1);
        QCOMPARE(controls.first().first,202);
        QCOMPARE(controls.first().second,Operation::Show);
        setProcesses(101,303);
        show->click();
        QTRY_VERIFY(hub.findChild<QLabel *>("notice")->isVisible());
        QCOMPARE(controls.size(),1);
        QCOMPARE(starts,0);
    }
    void secondaryPreflight() {
        TestClient client;
        QVERIFY(client.create());
        clientPath=client.path;
        setProcesses(101,0);
        Hub hub(client.dir.filePath("settings.json"),pairSettings,language,client.dir.path());
        hub.show();
        auto *open=findButton(hub,"Codex B 启动或显示");
        QVERIFY(open);
        QTRY_VERIFY(open->isEnabled());
        for (bool accept : {false,true}) {
            QTimer::singleShot(0,[&client,accept]{
                auto *box=qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
                QVERIFY(box);
                const auto label=box->button(QMessageBox::Yes)->text();
                const auto safeDefault=box->defaultButton()==box->button(QMessageBox::Cancel);
                const auto changed=!accept || client.change();
                box->button(accept ? QMessageBox::Yes : QMessageBox::Cancel)->click();
                QCOMPARE(label,"继续");
                QVERIFY(safeDefault);
                QVERIFY(changed);
            });
            open->click();
            if (!accept) QVERIFY(open->isEnabled());
        }
        QTRY_VERIFY(hub.findChild<QLabel *>("notice")->text().contains("已变更"));
        QVERIFY(!QFileInfo::exists(b.base(client.dir.path())));
        QCOMPARE(starts,0);
        QVERIFY(controls.isEmpty());
    }
    void restart() {
        QTemporaryDir temp;
        Hub hub(temp.filePath("settings.json"),pairSettings,language);
        hub.show();
        QTRY_VERIFY(findButton(hub,"显示窗口"));
        chooseMenu(hub,"Codex A","退出实例…","退出实例",false);
        QVERIFY(controls.isEmpty());
        chooseMenu(hub,"Codex A","重启实例…","重启实例",true);
        QTRY_COMPARE(controls.size(),1);
        QCOMPARE(controls.first().first,101);
        QCOMPARE(controls.first().second,Operation::Quit);
        QCOMPARE(starts,0);
        setProcesses(0,202);
        hub.refresh();
        QTRY_COMPARE(starts,1);
        setProcesses(303,202);
        hub.refresh();
        QTRY_VERIFY(findButton(hub,"Codex A 启动或显示")->isEnabled());
        QCOMPARE(starts,1);
    }
    void localeFallback() {
        QCOMPARE(UiLanguage::resolve("system",{"zh-Hans-CN"}),"zh_CN");
        QCOMPARE(UiLanguage::resolve("system",{"en-US","zh-CN"}),"en");
        QCOMPARE(UiLanguage::resolve("system",{"fr-FR"}),"en");
        QCOMPARE(UiLanguage::resolve("zh_CN",{"en-US"}),"zh_CN");
        QCOMPARE(UiLanguage::resolve("en",{"zh-CN"}),"en");
        QVERIFY(!language.select("invalid"));
        QCOMPARE(language.preference(),"zh_CN");
    }
    void changeLanguage() {
        QTemporaryDir temp;
        auto path=temp.filePath("profiles.json");
        setProcesses(101,202,temp.path());
        Hub hub(path,pairSettings,language,temp.path());
        hub.show();
        QTRY_VERIFY(findButton(hub,"显示窗口"));
        auto *selector=hub.findChild<QPushButton *>("language");
        QVERIFY(selector && selector->menu());
        auto option=[selector](const QString &code) -> QAction * {
            for (auto *entry : selector->menu()->actions())
                if (entry->data().toString()==code) return entry;
            return nullptr;
        };
        QVERIFY(option("zh_CN") && option("en") && option("system"));
        QVERIFY(option("zh_CN")->isChecked());
        option("en")->trigger();
        QCOMPARE(language.current(),"en");
        QVERIFY(option("en")->isChecked());
        QCOMPARE(option("system")->text(),"System default");
        QVERIFY(findButton(hub,"Show window"));
        QVERIFY(findButton(hub,"Quit manager"));
        QVERIFY(findButton(hub,"＋  Add profile"));
        QCoreApplication::processEvents();
        preview(hub,"overview-en");
        auto *edit=findButton(hub,"Edit Codex B");
        QVERIFY(edit);
        QTimer::singleShot(0,[]{
            auto *dialog=qobject_cast<QDialog *>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            QCOMPARE(dialog->windowTitle(),"Edit profile");
            auto *identifier=dialog->findChild<QLineEdit *>("identifier");
            auto *name=dialog->findChild<QLineEdit *>("displayName");
            auto *save=findButton(*dialog,"Save");
            QVERIFY(identifier && name && save && findButton(*dialog,"Cancel"));
            identifier->setText("A");
            QVERIFY(!save->isEnabled());
            auto *error=dialog->findChild<QLabel *>("validationError");
            QVERIFY(error && error->text().contains("already uses"));
            identifier->setText("W1");
            name->setText("Work");
            preview(*dialog,"profile-en");
            dialog->findChild<QTabWidget *>()->setCurrentIndex(1);
            dialog->findChild<QComboBox *>("loginMode")->setCurrentIndex(int(LoginMode::Gateway));
            dialog->findChild<QLineEdit *>("gatewayUrl")->setText("https://gateway.example.org/v1");
            dialog->findChild<QLineEdit *>("modelId")->setText("demo-model");
            dialog->findChild<QLineEdit *>("apiKey")->setText("test-only");
            QCoreApplication::processEvents();
            preview(*dialog,"gateway-en");
            dialog->reject();
        });
        edit->click();
        auto *more=findButton(hub,"More actions for Codex B");
        QVERIFY(more);
        QTimer::singleShot(0,[]{
            auto *menu=qobject_cast<QMenu *>(QApplication::activePopupWidget());
            QVERIFY(menu);
            menu->close();
            QStringList entries;
            for (auto *action : menu->actions()) entries.append(action->text());
            QVERIFY(entries.contains("Restart profile…"));
            QVERIFY(entries.contains("Open data folder"));
            QVERIFY(entries.contains("Remove from list…"));
        });
        more->click();
        chooseMenu(hub,"Codex B","Quit profile…","Quit profile",false);
        UiLanguage restored(preferences.filePath("ui.ini"));
        QCOMPARE(restored.preference(),"en");
        option("zh_CN")->trigger();
        QVERIFY(findButton(hub,"显示窗口"));
        QVERIFY(findButton(hub,"Codex B 配置"));
        QCOMPARE(option("system")->text(),"跟随系统");
        option("system")->trigger();
        QCOMPARE(language.preference(),"system");
        QVERIFY(!QFileInfo::exists(path));
        QVERIFY(controls.isEmpty());
        QCOMPARE(starts,0);
    }
};
QTEST_MAIN(UiTests)
#include "ui_tests.moc"
