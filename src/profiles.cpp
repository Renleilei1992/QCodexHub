#include "profiles.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <utility>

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

QString Settings::identifierError(const QString &identifier, const QString &id) const {
    static const QRegularExpression format(R"(\A[A-Z0-9]{1,4}\z)");
    if (!format.match(identifier).hasMatch()) return QCoreApplication::translate("Profiles","Enter 1–4 letters (A–Z) or digits.");
    for (const auto &other : profiles)
        if (other.id != id && other.identifier() == identifier) return QCoreApplication::translate("Profiles","Another profile already uses this identifier.");
    return {};
}

QString Settings::suggestedIdentifier(const QString &id) const {
    if (!validId(id)) return {};
    if (identifierError(id,id).isEmpty()) return id;
    // A renamed instance may already use the letter of a free directory.
    for (int i=2; i<=profiles.size()+2; ++i) {
        const auto value = id + QString::number(i);
        if (identifierError(value,id).isEmpty()) return value;
    }
    return {};
}

QString Settings::load(const QString &path) {
    QFile file(path);
    if (!file.exists()) return {};
    if (!file.open(QIODevice::ReadOnly)) return file.errorString();
    const auto root = QJsonDocument::fromJson(file.readAll()).object();
    if (root.value("version").toInt() != 1) return QCoreApplication::translate("Profiles","Invalid settings file format or version.");
    Settings loaded{{}};
    for (const auto &value : root.value("profiles").toArray()) {
        const auto obj = value.toObject();
        Profile p{obj["id"].toString(), obj["name"].toString().trimmed(),
                  obj["icon"].toString(), obj["tray"].toBool(true)};
        if (obj.contains("identifier")) {
            p.alias = obj["identifier"].toString().trimmed().toUpper();
            if (p.alias.isEmpty()) return QCoreApplication::translate("Profiles","Invalid profile identifier.");
        }
        loaded.profiles.append(p);
    }
    const auto error=loaded.validate();
    if (!error.isEmpty()) return error;
    profiles = std::move(loaded.profiles);
    return {};
}

QString Settings::validate() const {
    QSet<QString> ids;
    for (const auto &p : profiles) {
        if (!validId(p.id) || ids.contains(p.id) || p.name.trimmed().isEmpty() || p.name.size()>40)
            return QCoreApplication::translate("Profiles","Invalid profile folder or display name.");
        ids.insert(p.id);
        const auto error = identifierError(p.identifier(),p.id);
        if (!error.isEmpty()) return error;
    }
    if (!ids.contains("A")) return QCoreApplication::translate("Profiles","The default profile folder is missing.");
    return {};
}

QString Settings::save(const QString &path) const {
    const auto error=validate();
    if (!error.isEmpty()) return error;
    QJsonArray entries;
    for (const auto &p : profiles) {
        QJsonObject entry{{"id",p.id},{"name",p.name},{"icon",p.icon},{"tray",p.tray}};
        if (p.identifier()!=p.id) entry["identifier"]=p.identifier();
        entries.append(entry);
    }
    const auto bytes = QJsonDocument(QJsonObject{{"version",1},{"profiles",entries}}).toJson();
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) return QCoreApplication::translate("Profiles","Could not create the settings folder.");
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
    if (!archive.open(QIODevice::ReadOnly)) return QCoreApplication::translate("Profiles","Could not read the client's app.asar. Launch canceled.");
    const auto size=archive.size();
    const auto data=archive.map(0,size);
    if (data) {
        const QByteArrayView bytes(reinterpret_cast<const char *>(data),size);
        if (bytes.contains("CODEX_HOME") && bytes.contains("CODEX_ELECTRON_USER_DATA_PATH")) return {};
    }
    return QCoreApplication::translate("Profiles","Could not verify support for separate data folders. Launch canceled.");
}

QString prepareProfile(const Profile &p, const QString &user) {
    if (!validId(p.id) || !QDir::isAbsolutePath(user)) return QCoreApplication::translate("Profiles","Invalid profile path.");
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
            return QCoreApplication::translate("Profiles","Could not safely create the folder. Check for links or junctions.\n%1").arg(dir);
    }
    const QString path = home + "/config.toml";
    if (QFileInfo(path).isSymLink()) return QCoreApplication::translate("Profiles","The configuration file must not be a symbolic link.");
    QFile config(path);
    if (!exists) {
        const QByteArray initial = "cli_auth_credentials_store = \"file\"\n"
                                   "mcp_oauth_credentials_store = \"file\"\n";
        if (!config.open(QIODevice::WriteOnly | QIODevice::NewOnly) ||
            config.write(initial) != initial.size() || !config.flush())
            return QCoreApplication::translate("Profiles","Could not create the configuration file.\n%1").arg(path);
        config.close();
    }
    if (!config.open(QIODevice::ReadOnly))
        return QCoreApplication::translate("Profiles","This profile needs a readable config.toml.\n%1").arg(path);
    // Only inspect the two store selectors and a potential DB override. Never log contents.
    const auto content = QString::fromUtf8(config.readAll());
    // Table-local options and examples in multiline strings are not root settings.
    const QRegularExpression boundary(R"((?m)^[ \t]*\[|"""|''')");
    const auto limit = content.indexOf(boundary);
    const auto rootOptions = content.left(limit);
    for (QString key : {"cli_auth_credentials_store","mcp_oauth_credentials_store"}) {
        const QRegularExpression check("(?m)^[ \\t]*" + key + R"([ \t]*=[ \t]*(?:"file"|'file')[ \t]*(?:#.*)?\r?$)");
        if (!check.match(rootOptions).hasMatch())
            return QCoreApplication::translate("Profiles","Set %1 = \"file\" at the top of the configuration file.\n%2").arg(key,path);
    }
    if (content.contains(QRegularExpression(R"((?m)^[ \t]*["']?sqlite_home["']?[ \t]*=)")))
        return QCoreApplication::translate("Profiles","Check the database location. The configuration overrides sqlite_home.\n%1").arg(path);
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
