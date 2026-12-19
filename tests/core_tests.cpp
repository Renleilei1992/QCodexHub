#include "profiles.h"
#include "client_fixture.h"
#include "testvault.h"
#include <QtTest>
#include <QTemporaryDir>

class CoreTests : public QObject {
    Q_OBJECT
    const Profile a{"A","First",{}}, b{"B","Second",{}}, c{"C","Third",{}};
private slots:
    void credentials() {
        TestVault vault;
        Connection cfg{LoginMode::Gateway,"https://gateway.example.org/v1","sample-model"};
        cfg.variables.insert("WORK_TOKEN",{});
        SecretChanges changes{"TEST_ONLY_KEY",{{"WORK_TOKEN","TEST_ONLY_VALUE"}}};
        QVERIFY(stageSecrets(vault,"B",{},cfg,changes).isEmpty());
        QCOMPARE(vault.items.size(),2);
        QTemporaryDir temp;
        const auto file=temp.filePath("profiles.json");
        Settings settings;
        auto worker=b;
        worker.connection=cfg;
        settings.profiles.append(worker);
        QVERIFY(settings.save(file).isEmpty());
        QFile json(file);
        QVERIFY(json.open(QIODevice::ReadOnly));
        QVERIFY(!json.readAll().contains("TEST_ONLY"));
        Settings restored;
        QVERIFY(restored.load(file).isEmpty());
        QCOMPARE(restored.profiles.last().connection.json(),cfg.json());
        QProcessEnvironment env;
        QVERIFY(!injectSecrets(vault,"C",cfg,env).isEmpty());
        QVERIFY(env.isEmpty());
        QVERIFY(injectSecrets(vault,"B",cfg,env).isEmpty());
        QCOMPARE(env.value(providerVariable("B")),changes.key);
        QCOMPARE(env.value("WORK_TOKEN"),"TEST_ONLY_VALUE");
        auto wrong=cfg;
        wrong.gateway="https://other.example.org/v1";
        QVERIFY(!injectSecrets(vault,"B",wrong,env).isEmpty());
        QVERIFY(!stageSecrets(vault,"B",cfg,wrong,{}).isEmpty());
        auto replacement=cfg;
        vault.writesLeft=1;
        QVERIFY(!stageSecrets(vault,"B",cfg,replacement,changes).isEmpty());
        QCOMPARE(vault.items.size(),2);
        QVERIFY(injectSecrets(vault,"B",cfg,env).isEmpty());
        QVERIFY(retireSecrets(vault,"B",cfg,{}));
        QVERIFY(vault.items.isEmpty());
    }
    void managedConfig() {
        QTemporaryDir dir;
        const auto user=dir.path();
        TestVault vault;
        QVERIFY(createProfile(b,user).isEmpty());
        const auto path=dir.filePath("settings.json");
        const auto config=b.home(user)+"/config.toml";
        QFile file(config);
        QVERIFY(file.open(QIODevice::Append));
        file.write("# Keep this comment\r\nmodel_provider = 'old'\r\nmodel = 'old-model' # note\r\n"
                   "[model_providers.old]\r\nbase_url='https://old.example.org/v1'\r\n"
                   "[mcp_servers.demo]\r\nenabled=false\r\n");
        file.close();
        const auto bytes=[&]{
            if (!file.open(QIODevice::ReadOnly)) return QByteArray{};
            const auto result=file.readAll();
            file.close();
            return result;
        };
        const auto original=bytes();
        QCOMPARE(detectProvider(b,user).gateway,"https://old.example.org/v1");
        Settings start{{a,b}},next=start;
        QString warning;
        auto &c=next.profiles.last().connection;
        c={LoginMode::Gateway,"https://gateway.example.org/v1","gateway-model"};
        c.variables.insert("TEAM_VALUE",{});
        const SecretChanges edits{"TEST_ONLY_KEY",{{"TEAM_VALUE","TEST_ONLY_VALUE"}}};
        QVERIFY(saveConnections(path,user,start,next,"B",edits,vault,warning).isEmpty());
        QVERIFY(bytes().contains("QCODEXHUB_INFERENCE_KEY_B"));
        QVERIFY(!bytes().contains("TEST_ONLY"));
        QVERIFY(bytes().contains("[mcp_servers.demo]"));
        QVERIFY(validateProfileConfig(config).isEmpty());
        auto work=launchSpec(next.profiles.last(),user,"app",{});
        QVERIFY(configureLaunch(next,next.profiles.last(),user,vault,work).isEmpty());
        QCOMPARE(work.env.value("TEAM_VALUE"),"TEST_ONLY_VALUE");
        QVERIFY(work.args.join(" ").indexOf("TEST_ONLY")<0);
        auto personal=launchSpec(a,user,"app",work.env);
        QVERIFY(configureLaunch(next,a,user,vault,personal).isEmpty());
        QVERIFY(!personal.env.contains("TEAM_VALUE"));
        QVERIFY(!personal.env.contains(providerVariable("B")));
        const auto gateway=bytes();
        auto api=next;
        api.profiles.last().connection={LoginMode::ApiKey};
        QVERIFY(!saveConnections(user,user,next,api,"B",edits,vault,warning).isEmpty());
        QCOMPARE(bytes(),gateway);
        QCOMPARE(vault.items.size(),2);
        QVERIFY(saveConnections(path,user,next,api,"B",edits,vault,warning).isEmpty());
        QVERIFY(bytes().contains("https://api.openai.com/v1"));
        Settings official=api;
        official.profiles.last().connection={LoginMode::ChatGPT};
        QVERIFY(saveConnections(path,user,api,official,"B",{},vault,warning).isEmpty());
        QVERIFY(bytes().contains("forced_login_method = \"chatgpt\""));
        QVERIFY(!bytes().contains("QCODEXHUB_INFERENCE_KEY"));
        QVERIFY(vault.items.isEmpty());
        QVERIFY(saveConnections(path,user,official,start,"B",{},vault,warning).isEmpty());
        QCOMPARE(bytes(),original);
        QVERIFY(saveConnections(path,user,start,next,"B",edits,vault,warning).isEmpty());
        QVERIFY(file.open(QIODevice::Append));
        file.write("\n[projects.example]\ntrust_level='trusted'\n");
        file.close();
        QVERIFY(configureLaunch(next,next.profiles.last(),user,vault,work).isEmpty());
        QVERIFY(file.open(QIODevice::WriteOnly|QIODevice::Truncate));
        file.write(QByteArray(gateway).replace("gateway.example.org","other.example.org"));
        file.close();
        auto changed=launchSpec(b,user,"app",{});
        QVERIFY(!configureLaunch(next,next.profiles.last(),user,vault,changed).isEmpty());
        QVERIFY(!changed.env.contains(providerVariable("B")));
    }
    void connectionValidation() {
        QVERIFY(validEndpoint("https://example.org:8443/v1"));
        QVERIFY(validEndpoint("http://127.0.0.1:8080/v1"));
        QVERIFY(!validEndpoint("http://gateway.example.org/v1"));
        QVERIFY(!validEndpoint("https://user:pass@example.org/v1"));
        QVERIFY(!validEndpoint("https://example.org/v1?key=example"));
        QVERIFY(!validKey("invalid\r\nheader"));
        Connection c;
        for (auto name : {"CODEX_HOME","appdata","PATH","ELECTRON_RUN_AS_NODE","NODE_OPTIONS",
                          "QCODEXHUB_INFERENCE_KEY_A","invalid-name"}) {
            c.variables={{name,{}}};
            QVERIFY(!c.error(false).isEmpty());
        }
        c.variables={{"HTTP_PROXY",{}},{"http_proxy",{}}};
        QVERIFY(!c.error(false).isEmpty());
    }
    void discover() {
        QTemporaryDir temp;
        const auto user=temp.path();
        auto fresh=Settings::discover(user);
        QCOMPARE(fresh.profiles.size(),1);
        QVERIFY(fresh.profiles.first().primary());
        QVERIFY(!QFileInfo::exists(a.home(user)));
        QCOMPARE(folderState(b,user),FolderState::New);
        QVERIFY(QDir().mkpath(b.base(user)));
        QCOMPARE(folderState(b,user),FolderState::Unavailable);
        QVERIFY(!createProfile(b,user).isEmpty());
        QVERIFY(!QFileInfo::exists(b.home(user)));
        QVERIFY(createProfile(c,user).isEmpty());
        QCOMPARE(folderState(c,user),FolderState::Existing);
        QVERIFY(!createProfile(c,user).isEmpty());
        auto found=Settings::discover(user);
        QCOMPARE(found.profiles.size(),2);
        QCOMPARE(found.profiles.last().id,"C");
        QVERIFY(fresh.save(temp.filePath("profiles.json")).isEmpty());
        QVERIFY(found.load(temp.filePath("profiles.json")).isEmpty());
        QCOMPARE(found.profiles.size(),1);
    }
    void settings() {
        QTemporaryDir dir;
        auto file = dir.filePath("nested/settings.json");
        Settings cfg;
        cfg.profiles.append(b);
        cfg.profiles.append({"C","工作","/icons/3.png",false});
        QVERIFY(cfg.save(file).isEmpty());
        Settings copy;
        QVERIFY(copy.load(file).isEmpty());
        QCOMPARE(copy.profiles.size(),3);
        QCOMPARE(copy.profiles.last().name,"工作");
        QCOMPARE(copy.profiles.last().icon,"/icons/3.png");
        QVERIFY(!copy.profiles.last().tray);
        cfg.profiles.append(b);
        QVERIFY(!cfg.save(file).isEmpty());
        QVERIFY(copy.load(file).isEmpty());
        QCOMPARE(copy.profiles.size(),3);
        cfg.profiles.last().id="../";
        QVERIFY(!cfg.save(file).isEmpty());
    }
    void rename() {
        QTemporaryDir dir;
        const auto path=dir.filePath("profiles.json");
        Settings original;
        original.profiles.append(b);
        QVERIFY(original.save(path).isEmpty());
        Settings renamed;
        QVERIFY(renamed.load(path).isEmpty());
        QCOMPARE(renamed.profiles.last().identifier(),"B");
        renamed.profiles.first().alias="HOME";
        renamed.profiles.last().alias="C";
        QCOMPARE(renamed.suggestedIdentifier("C"),"C2");
        QVERIFY(renamed.save(path).isEmpty());
        Settings loaded;
        QVERIFY(loaded.load(path).isEmpty());
        const auto first=loaded.profiles.first(), second=loaded.profiles.last();
        QCOMPARE(first.identifier(),"HOME");
        QVERIFY(first.primary());
        QCOMPARE(first.home(dir.path()),a.home(dir.path()));
        QCOMPARE(second.identifier(),"C");
        QCOMPARE(second.desktop(dir.path()),b.desktop(dir.path()));
        QCOMPARE(launchSpec(second,dir.path(),"app").args,launchSpec(b,dir.path(),"app").args);
        renamed.profiles.first().alias="C";
        QVERIFY(!renamed.save(path).isEmpty());
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly|QIODevice::Truncate));
        file.write(R"({"version":1,"profiles":[{"id":"A","name":"One"},{"id":"B","name":"Two","identifier":"a"}]})");
        file.close();
        QVERIFY(!loaded.load(path).isEmpty());
        QCOMPARE(loaded.profiles.first().identifier(),"HOME");
    }
    void isolation() {
        QTemporaryDir dir;
        auto user=dir.filePath("目录 with spaces");
        QProcessEnvironment env;
        env.insert("CODEX_HOME","other");
        env.insert("OPENAI_API_KEY","fake");
        env.insert("CODEX_ELECTRON_USER_DATA_PATH","other");
        env.insert("ELECTRON_RUN_AS_NODE","1");
        env.insert("CHROME_USER_DATA_DIR","other");
        env.insert("CHATGPT_HOME","other");
#ifdef Q_OS_WIN
        env.insert("APPDATA",QDir::toNativeSeparators(b.base(user)+"/Roaming"));
        env.insert("LOCALAPPDATA",QDir::toNativeSeparators(b.base(user)+"/Local"));
        env.insert("TEMP",QDir::toNativeSeparators(b.base(user)+"/Local/Temp"));
#endif
        env.insert("PATH","original");
        const auto first=launchSpec(a,user,"app",env);
        const auto second=launchSpec(b,user,"app",env);
        QVERIFY(first.args.isEmpty());
        QVERIFY(!first.env.contains("CODEX_HOME"));
        QVERIFY(!first.env.contains("CODEX_ELECTRON_USER_DATA_PATH"));
        QVERIFY(!first.env.contains("CHATGPT_HOME"));
        QVERIFY(!second.env.contains("OPENAI_API_KEY"));
        QVERIFY(!second.env.contains("ELECTRON_RUN_AS_NODE"));
        QVERIFY(!second.env.contains("CHROME_USER_DATA_DIR"));
#ifdef Q_OS_WIN
        for (const auto &key : {"APPDATA","LOCALAPPDATA","TEMP"})
            QVERIFY(!first.env.value(key).contains(".codex-profile-b"));
        auto third=launchSpec(c,user,"app",env);
        QCOMPARE(QDir::fromNativeSeparators(third.env.value("APPDATA")),c.base(user)+"/Roaming");
        QCOMPARE(QDir::fromNativeSeparators(third.env.value("LOCALAPPDATA")),c.base(user)+"/Local");
        env.insert("APPDATA",QDir::toNativeSeparators(dir.filePath("Redirected/Roaming")));
        QCOMPARE(launchSpec(a,user,"app",env).env.value("APPDATA"),env.value("APPDATA"));
#endif
        QCOMPARE(second.env.value("PATH"),"original");
        QCOMPARE(QDir::fromNativeSeparators(second.env.value("CODEX_HOME")),user+"/.codex-profile-b/home");
        QCOMPARE(second.env.value("CODEX_SQLITE_HOME"),second.env.value("CODEX_HOME"));
        QCOMPARE(second.args.size(),1);
        QVERIFY(matches(b,user,second.args));
        QVERIFY(!matches(a,user,second.args));
        QVERIFY(!matches(c,user,second.args));
        QCOMPARE(env.value("CODEX_HOME"),"other");
    }
    void recognition() {
        QTemporaryDir temp;
        const auto user=temp.path();
        const auto args=launchSpec(b,user,"app").args;
        QVERIFY(!matches(a,user,{"--type=renderer"}));
        QVERIFY(!matches(a,user,{"--user-data-dir="}));
        QVERIFY(!matches(a,user,{"--open-skydive"}));
        QVERIFY(!matches(b,user,args+args));
        QVERIFY(matches(b,user,{"--user-data-dir",b.desktop(user)}));
        Snapshot snap{{{10,{}},{11,args},{12,args+QStringList{"--type=gpu-process"}}},{}};
        QCOMPARE(instancePid(snap,a,user),10);
        QCOMPARE(instancePid(snap,b,user),11);
        QCOMPARE(instancePid(snap,c,user),0);
        snap.instances.append(Instance{22,args});
        QCOMPARE(instancePid(snap,b,user),-1);
        snap.error="no access";
        QCOMPARE(instancePid(snap,a,user),-1);
    }
    void preserveData() {
        QTemporaryDir dir;
        const auto user=dir.path();
        QVERIFY(prepareProfile(a,user).isEmpty());
        QVERIFY(!QFileInfo::exists(a.home(user)));
        QVERIFY(prepareProfile(b,user).isEmpty());
        QFile config(b.home(user)+"/config.toml");
        QVERIFY(config.open(QIODevice::Append));
        config.write("# keep\n");
        config.close();
        QVERIFY(prepareProfile(b,user).isEmpty());
        QVERIFY(config.open(QIODevice::ReadOnly));
        QVERIFY(config.readAll().endsWith("# keep\n"));
        config.close();
        QVERIFY(config.open(QIODevice::Append));
        config.write("sqlite_home = 'shared'\n");
        config.close();
        QVERIFY(!prepareProfile(b,user).isEmpty());
        QVERIFY(QDir().mkpath(c.base(user)));
        QVERIFY(!prepareProfile(c,user).isEmpty());
        QVERIFY(!QFileInfo::exists(c.home(user)+"/config.toml"));
    }
    void rootSettings() {
        QTemporaryDir dir;
        const auto user=dir.path();
        QVERIFY(prepareProfile(b,user).isEmpty());
        QFile config(b.home(user)+"/config.toml");
        const QByteArray keys="cli_auth_credentials_store = 'file' # local\r\n"
                              "mcp_oauth_credentials_store = \"file\"\r\n";
        auto check=[&](const QByteArray &content,bool ok){
            QVERIFY(config.open(QIODevice::WriteOnly|QIODevice::Truncate));
            QCOMPARE(config.write(content),content.size());
            config.close();
            QCOMPARE(prepareProfile(b,user).isEmpty(),ok);
        };
        check(keys+"[projects]\n",true);
        check("[projects]\n"+keys,false);
        check("note = '''\n"+keys+"'''\n",false);
        check(keys+"\"sqlite_home\" = 'shared'\n",false);
        check(keys+"cli_auth_credentials_store = 'keyring'\n",false);
        check(keys+"[invalid\n",false);
        check(keys+"[projects]\nsqlite_home = 'example'\n",true);
    }
    void copyDefaults() {
        QTemporaryDir dir;
        TestClient dependency;
        QVERIFY(dependency.create());
        const auto user=dir.path();
        const auto source=a.home(user);
        QVERIFY(QDir().mkpath(source));
        QFile env(source+"/.env");
        QVERIFY(env.open(QIODevice::WriteOnly));
        env.write("export http_proxy='http://localhost:8080'\n"
                  "HTTPS_PROXY=http://user:DO_NOT_IMPORT_TEST_VALUE@localhost:8080\n"
                  "NO_PROXY=localhost,127.0.0.1,*.example.org\n"
                  "ALL_PROXY=https://example.org?key=DO_NOT_IMPORT_TEST_VALUE\n"
                  "OPENAI_API_KEY=DO_NOT_IMPORT_TEST_VALUE\nCODEX_HOME=DO_NOT_IMPORT_TEST_VALUE\n");
        env.close();
        QFile config(source+"/config.toml");
        QVERIFY(config.open(QIODevice::WriteOnly));
        config.write("model='gpt-example'\nmodel_reasoning_effort='high'\npersonality='friendly'\n"
                     "approval_policy='never'\nsandbox_mode='DO_NOT_IMPORT_TEST_VALUE'\n"
                     "[mcp_servers.example]\nurl='https://example.org/mcp'\n"
                     "http_headers={Authorization='DO_NOT_IMPORT_TEST_VALUE'}\n"
                     "[mcp_servers.unsafe]\nurl='https://example.org/mcp?auth=DO_NOT_IMPORT_TEST_VALUE'\n"
                     "[mcp_servers.missing]\ncommand='missing-test-tool-112233'\n"
                     "[mcp_servers.local]\ncommand='");
        config.write(dependency.binary.toUtf8());
        config.write("'\nargs=['--token','DO_NOT_IMPORT_TEST_VALUE']\nenv={TOKEN='DO_NOT_IMPORT_TEST_VALUE'}\n");
        config.close();
        const auto seed=inspectDefaults(source);
        QCOMPARE(seed.network.count('\n'),2);
        QCOMPARE(seed.totalServers,4);
        QCOMPARE(seed.importableServers,2);
        QCOMPARE(seed.servers.count("enabled = false"),2);
        QVERIFY(seed.preferences.contains("gpt-example"));
        QVERIFY(!seed.preferences.contains("approval_policy"));
        QVERIFY(!seed.servers.contains("args"));
        QVERIFY(!(seed.network+seed.preferences+seed.servers).contains("DO_NOT_IMPORT_TEST_VALUE"));
        QVERIFY(createProfile(b,user,seed).isEmpty());
        QVERIFY(prepareProfile(b,user).isEmpty());
        QFile local(b.home(user)+"/.env");
        QVERIFY(local.open(QIODevice::ReadOnly));
        QCOMPARE(local.readAll(),seed.network);
        const auto launch=launchSpec(b,user,"client",QProcessEnvironment{});
        QCOMPARE(launch.env.value("HTTP_PROXY"),"http://localhost:8080");
        QVERIFY(!launch.env.contains("OPENAI_API_KEY"));
        QVERIFY(!launch.env.contains("HTTPS_PROXY"));
        QVERIFY(!createProfile(b,user).isEmpty());
        QVERIFY(createProfile(c,user).isEmpty());
        QVERIFY(!QFileInfo::exists(c.home(user)+"/.env"));
        QVERIFY(env.open(QIODevice::WriteOnly|QIODevice::Truncate));
        env.write("HTTP_PROXY=http://localhost:8080\nhttp_proxy=http://localhost:8081\n");
        env.close();
        QVERIFY(inspectDefaults(source).network.isEmpty());
    }
    void clientSupport() {
        TestClient client;
        QString stamp="previous";
        QVERIFY(!checkClient(client.path,&stamp).isEmpty());
        QVERIFY(stamp.isEmpty());
        QVERIFY(!checkClient("Codex.exe").isEmpty());
        QVERIFY(client.create());
        QVERIFY(checkClient(client.path,&stamp).isEmpty());
        QVERIFY(!stamp.isEmpty());
        const auto before=stamp;
        QVERIFY(client.change());
        QVERIFY(checkClient(client.path,&stamp).isEmpty());
        QVERIFY(before!=stamp);
        QVERIFY(QFile::remove(client.binary));
        QVERIFY(!checkClient(client.path,&stamp).isEmpty());
        QVERIFY(stamp.isEmpty());
    }
};
QTEST_GUILESS_MAIN(CoreTests)
#include "core_tests.moc"
