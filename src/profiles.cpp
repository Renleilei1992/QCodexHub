#include "profiles.h"
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>

QString Profile::base(const QString &user) const {
    return user + (primary() ? "/.codex" : "/.codex-profile-" + id.toLower());
}
QString Profile::home(const QString &user) const {
    return base(user) + (primary() ? "" : "/home");
}
QString Profile::desktop(const QString &user) const {
    return primary() ? QString{} : base(user) + "/desktop";
}

static bool validId(const QString &id) {
    return id.size() == 1 && id.front() >= 'A' && id.front() <= 'Z';
}

QString Settings::load(const QString &path) {
    QFile file(path);
    if (!file.exists()) return {};
    if (!file.open(QIODevice::ReadOnly)) return file.errorString();
    const auto root = QJsonDocument::fromJson(file.readAll()).object();
    if (root.value("version").toInt() != 1) return "设置文件格式或版本无效";
    QList<Profile> loaded;
    QSet<QString> ids;
    for (const auto &value : root.value("profiles").toArray()) {
        const auto obj = value.toObject();
        Profile p{obj["id"].toString(), obj["name"].toString().trimmed(),
                  obj["icon"].toString(), obj["tray"].toBool(true)};
        if (!validId(p.id) || ids.contains(p.id) || p.name.isEmpty() || p.name.size() > 40)
            return "实例标识或名称无效";
        ids.insert(p.id);
        loaded.append(p);
    }
    if (!ids.contains("A")) return "缺少默认实例 A";
    profiles = loaded;
    return {};
}

QString Settings::save(const QString &path) const {
    QJsonArray entries;
    for (const auto &p : profiles)
        entries.append(QJsonObject{{"id",p.id},{"name",p.name},{"icon",p.icon},{"tray",p.tray}});
    const auto bytes = QJsonDocument(QJsonObject{{"version",1},{"profiles",entries}}).toJson();
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) return "无法创建设置目录";
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
        return file.errorString();
    return {};
}

QString checkClient(const QString &program) {
    // Keep the existing launcher's compatibility check for secondary profiles.
    // Presence of both names is a prerequisite, not proof of client behavior.
#ifdef Q_OS_MACOS
    QFile archive(program+"/Contents/Resources/app.asar");
#else
    QFile archive(QFileInfo(program).absolutePath()+"/resources/app.asar");
#endif
    if (!archive.open(QIODevice::ReadOnly)) return "无法读取客户端的 app.asar，已取消多实例启动。";
    const auto size=archive.size();
    const auto data=archive.map(0,size);
    if (data) {
        const QByteArrayView bytes(reinterpret_cast<const char *>(data),size);
        if (bytes.contains("CODEX_HOME") && bytes.contains("CODEX_ELECTRON_USER_DATA_PATH")) return {};
    }
    return "无法确认客户端支持独立数据目录，已取消多实例启动。";
}

QString prepareProfile(const Profile &p, const QString &user) {
    if (!validId(p.id) || !QDir::isAbsolutePath(user)) return "实例路径无效";
    if (p.primary()) return {};
    const auto root = p.base(user);
    const auto home = p.home(user);
    QStringList dirs{root,home,p.desktop(user)};
#ifdef Q_OS_WIN
    dirs << root + "/Local" << root + "/Roaming";
#endif
    const bool exists = QFileInfo::exists(root);
    for (const auto &dir : dirs) {
        const QFileInfo fi(dir);
        if (fi.isSymLink() || fi.isJunction() || !QDir().mkpath(dir))
            return "无法安全创建目录或目录为链接\n" + dir;
    }
    const QString path = home + "/config.toml";
    if (QFileInfo(path).isSymLink()) return "不使用链接的配置文件";
    QFile config(path);
    if (!exists) {
        const QByteArray initial = "cli_auth_credentials_store = \"file\"\n"
                                   "mcp_oauth_credentials_store = \"file\"\n";
        if (!config.open(QIODevice::WriteOnly | QIODevice::NewOnly) ||
            config.write(initial) != initial.size() || !config.flush())
            return "无法创建配置文件\n" + path;
        config.close();
    }
    if (!config.open(QIODevice::ReadOnly)) return "已有实例缺少可读的 config.toml\n" + path;
    // Only inspect the two store selectors and a potential DB override. Never log contents.
    const auto content = QString::fromUtf8(config.readAll());
    // Table-local options and examples in multiline strings are not root settings.
    const QRegularExpression boundary(R"((?m)^[ \t]*\[|"""|''')");
    const auto limit = content.indexOf(boundary);
    const auto rootOptions = content.left(limit);
    for (QString key : {"cli_auth_credentials_store","mcp_oauth_credentials_store"}) {
        const QRegularExpression check("(?m)^[ \\t]*" + key + R"([ \t]*=[ \t]*(?:"file"|'file')[ \t]*(?:#.*)?\r?$)");
        if (!check.match(rootOptions).hasMatch())
            return "请在配置文件开头设置 " + key + " = \"file\"\n" + path;
    }
    if (content.contains(QRegularExpression(R"((?m)^[ \t]*["']?sqlite_home["']?[ \t]*=)")))
        return "配置包含 sqlite_home 覆盖，请先核对数据库位置\n" + path;
    return {};
}

Launch launchSpec(const Profile &p, const QString &user, const QString &program, QProcessEnvironment env) {
    for (const auto &key : env.keys()) {
        const auto upper = key.toUpper();
        if (upper.startsWith("CODEX_") || upper.startsWith("OPENAI_") ||
            upper.startsWith("CHATGPT_") || upper.startsWith("ELECTRON_") ||
            upper == "CHROME_USER_DATA_DIR" || upper == "QCODEXHUB_APP")
            env.remove(key);
    }
#ifdef Q_OS_WIN
    // A manager opened from a secondary client's terminal inherits its AppData.
    // Leave system and redirected paths alone unless they belong to our profiles.
    const auto prefix = user + "/.codex-profile-";
    auto managed = [&](const QString &key) {
        return QDir::fromNativeSeparators(env.value(key)).startsWith(prefix,Qt::CaseInsensitive);
    };
    if (p.primary()) {
        if (managed("APPDATA")) env.insert("APPDATA",QDir::toNativeSeparators(user+"/AppData/Roaming"));
        if (managed("LOCALAPPDATA")) env.insert("LOCALAPPDATA",QDir::toNativeSeparators(user+"/AppData/Local"));
    }
    for (const auto &key : {"TEMP","TMP"})
        if (managed(key)) env.insert(key,QDir::toNativeSeparators(user+"/AppData/Local/Temp"));
#endif
    Launch spec{program,{},env};
    if (p.primary()) return spec;
    const auto home = QDir::toNativeSeparators(p.home(user));
    const auto data = QDir::toNativeSeparators(p.desktop(user));
    spec.env.insert("CODEX_HOME",home);
    spec.env.insert("CODEX_SQLITE_HOME",home);
    spec.env.insert("CODEX_ELECTRON_USER_DATA_PATH",data);
#ifdef Q_OS_WIN
    spec.env.insert("APPDATA",QDir::toNativeSeparators(p.base(user) + "/Roaming"));
    spec.env.insert("LOCALAPPDATA",QDir::toNativeSeparators(p.base(user) + "/Local"));
#endif
    spec.args << "--user-data-dir=" + data;
    return spec;
}

bool matches(const Profile &p, const QString &user, const QStringList &args) {
    QString dir;
    bool seen = false;
    for (int i = 0; i < args.size(); ++i) {
        const auto &arg = args[i];
        if (arg.startsWith("--type=") || arg == "--type" || arg == "--open-skydive") return false;
        if (arg.startsWith("--user-data-dir=") || arg == "--user-data-dir") {
            if (seen) return false;
            seen = true;
            if (arg == "--user-data-dir") {
                if (++i == args.size()) return false;
                dir = args[i];
            } else dir = arg.mid(16);
        }
    }
    if (p.primary()) return !seen;
    if (!seen || !QDir::isAbsolutePath(dir)) return false;
    const auto clean = QDir::cleanPath(QDir::fromNativeSeparators(dir));
#ifdef Q_OS_WIN
    return clean.compare(p.desktop(user),Qt::CaseInsensitive) == 0;
#else
    return clean == p.desktop(user);
#endif
}

qint64 instancePid(const Snapshot &snap, const Profile &p, const QString &user) {
    if (!snap.error.isEmpty()) return -1;
    qint64 found = 0;
    for (const auto &proc : snap.instances) {
        if (!matches(p,user,proc.args)) continue;
        if (found) return -1;
        found = proc.pid;
    }
    return found;
}
