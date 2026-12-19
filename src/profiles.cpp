#include "profiles.h"
#include "profileconfig.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QSettings>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QTemporaryDir>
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
    const auto version=root.value("version").toInt();
    if (version!=1 && version!=2) return QCoreApplication::translate("Profiles","Invalid settings file format or version.");
    Settings loaded{{}};
    for (const auto &value : root.value("profiles").toArray()) {
        const auto obj = value.toObject();
        Profile p{obj["id"].toString(), obj["name"].toString().trimmed(),
                  obj["icon"].toString(), obj["tray"].toBool(true)};
        if (obj.contains("identifier")) {
            p.alias = obj["identifier"].toString().trimmed().toUpper();
            if (p.alias.isEmpty()) return QCoreApplication::translate("Profiles","Invalid profile identifier.");
        }
        if (obj.contains("connection") && !Connection::decode(obj["connection"].toObject(),p.connection))
            return QCoreApplication::translate("Profiles","Invalid connection settings. Check the profile configuration.");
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
        const auto connectionError=p.connection.error();
        if (!connectionError.isEmpty()) return connectionError;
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
    int version=1;
    for (const auto &p : profiles) {
        QJsonObject entry{{"id",p.id},{"name",p.name},{"icon",p.icon},{"tray",p.tray}};
        if (p.identifier()!=p.id) entry["identifier"]=p.identifier();
        if (!p.connection.empty()) {
            version=2;
            entry["connection"]=p.connection.json();
        }
        entries.append(entry);
    }
    const auto bytes = QJsonDocument(QJsonObject{{"version",version},{"profiles",entries}}).toJson();
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) return QCoreApplication::translate("Profiles","Could not create the settings folder.");
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
        return file.errorString();
    return {};
}

QString checkClient(const QString &program, QString *stamp) {
    // Only check the launch target. No static check proves profile separation.
    if (stamp) stamp->clear();
    const auto invalid=QCoreApplication::translate("Profiles","Check the desktop app installation or QCODEXHUB_APP. Launch canceled.");
    if (!QDir::isAbsolutePath(program)) return invalid;
#ifdef Q_OS_MACOS
    if (!program.endsWith(".app") || !QFileInfo(program).isDir()) return invalid;
    const auto plist=program+"/Contents/Info.plist";
    if (!QFileInfo(plist).isFile()) return invalid;
    const QSettings info(plist,QSettings::NativeFormat);
    const auto name=info.value("CFBundleExecutable").toString();
    if (name.isEmpty() || name.contains('/') || name=="." || name=="..") return invalid;
    const QFileInfo binary(program+"/Contents/MacOS/"+name);
#else
    const QFileInfo binary(program);
    const auto name=binary.fileName().toLower();
    if (name!="codex.exe" && name!="chatgpt.exe") return invalid;
#endif
    const auto path=binary.canonicalFilePath();
    const auto modified=binary.lastModified();
    if (path.isEmpty() || !binary.isFile() || !binary.isExecutable() ||
        binary.size()<=0 || !modified.isValid()) return invalid;
    // Session-local change detection. Never save or export this value.
    if (stamp) *stamp=path+'|'+QString::number(binary.size())+'|'+QString::number(modified.toMSecsSinceEpoch());
    return {};
}

namespace {
QStringList subfolders() {
    QStringList folders{"home","desktop"};
#ifdef Q_OS_WIN
    folders << "Local" << "Roaming";
#endif
    return folders;
}

QString inspectFolder(const Profile &p,const QString &user) {
    const auto root=p.base(user);
    auto folders=subfolders();
    folders.prepend("");
    for (const auto &name : folders) {
        const QFileInfo fi(name.isEmpty() ? root : root+"/"+name);
        if (fi.isSymLink() || fi.isJunction() || (fi.exists() && !fi.isDir()))
            return QCoreApplication::translate("Profiles","Could not safely create the folder. Check for links or junctions.\n%1").arg(fi.filePath());
    }
    return validateProfileConfig(p.home(user)+"/config.toml");
}
}

FolderState folderState(const Profile &p,const QString &user) {
    if (!validId(p.id) || p.primary() || !QDir::isAbsolutePath(user)) return FolderState::Unavailable;
    const QFileInfo root(p.base(user));
    if (!root.exists() && !root.isSymLink() && !root.isJunction()) return FolderState::New;
    return inspectFolder(p,user).isEmpty() ? FolderState::Existing : FolderState::Unavailable;
}

Settings Settings::discover(const QString &user) {
    Settings result;
    for (char ch='B';ch<='Z';++ch) {
        const QString key=QChar::fromLatin1(ch);
        Profile p{key,"Codex "+key,{}};
        if (folderState(p,user)==FolderState::Existing) result.profiles.append(p);
    }
    return result;
}

QString createProfile(const Profile &p,const QString &user,const ProfileSeed &seed) {
    if (folderState(p,user)!=FolderState::New)
        return QCoreApplication::translate("Profiles","The data folder changed. Reopen Add profile and check your selection.");
    const auto failure=QCoreApplication::translate("Profiles","Could not create the configuration file.\n%1").arg(p.home(user)+"/config.toml");
    QTemporaryDir staging(user+"/.qcodexhub-XXXXXX");
    if (!staging.isValid()) return failure;
    for (const auto &name : subfolders())
        if (!QDir().mkdir(staging.filePath(name))) return failure;
    const auto write=[&](const QString &name,const QByteArray &bytes) {
        QFile file(staging.filePath("home/"+name));
        return file.open(QIODevice::WriteOnly|QIODevice::NewOnly) &&
               file.write(bytes)==bytes.size() && file.flush();
    };
    const QByteArray initial="cli_auth_credentials_store = \"file\"\n"
                             "mcp_oauth_credentials_store = \"file\"\n";
    if (!write("config.toml",initial+seed.preferences+seed.servers) ||
        !validateProfileConfig(staging.filePath("home/config.toml")).isEmpty() ||
        (!seed.network.isEmpty() && !write(".env",seed.network))) return failure;
    if (!QDir().rename(staging.path(),p.base(user))) return failure;
    staging.setAutoRemove(false);
    return {};
}

QString prepareProfile(const Profile &p, const QString &user) {
    if (!validId(p.id) || !QDir::isAbsolutePath(user)) return QCoreApplication::translate("Profiles","Invalid profile path.");
    if (p.primary()) return {};
    if (!QFileInfo::exists(p.base(user))) return createProfile(p,user);
    const auto error=inspectFolder(p,user);
    if (!error.isEmpty()) return error;
    for (const auto &name : subfolders()) {
        const auto dir=p.base(user)+"/"+name;
        if (!QDir().mkpath(dir))
            return QCoreApplication::translate("Profiles","Could not safely create the folder. Check for links or junctions.\n%1").arg(dir);
    }
    return {};
}

Launch launchSpec(const Profile &p, const QString &user, const QString &program, QProcessEnvironment env) {
    for (const auto &key : env.keys()) {
        const auto upper = key.toUpper();
        if (upper.startsWith("CODEX_") || upper.startsWith("OPENAI_") ||
            upper.startsWith("CHATGPT_") || upper.startsWith("ELECTRON_") ||
            upper == "CHROME_USER_DATA_DIR" || upper.startsWith("QCODEXHUB_"))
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
    applyNetwork(p.home(user),spec.env);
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
