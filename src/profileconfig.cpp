#include <toml.hpp>
#include "profileconfig.h"
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <optional>

namespace {
std::optional<toml::table> readConfig(const QString &path) {
    const QFileInfo info(path);
    QFile file(path);
    if (!info.isFile() || info.isSymLink() || info.size()>4*1024*1024 ||
        !file.open(QIODevice::ReadOnly)) return {};
    const auto data=file.readAll();
    if (file.error()!=QFileDevice::NoError) return {};
    try {
        return toml::parse(std::string_view(data.constData(),size_t(data.size())));
    } catch (const toml::parse_error &) {
        // A parse diagnostic can contain sensitive values.
        return {};
    }
}
}

QString validateProfileConfig(const QString &path) {
    const auto config=readConfig(path);
    if (!config)
        return QCoreApplication::translate("Profiles","This profile needs a readable config.toml.\n%1").arg(path);
    for (auto key : {"cli_auth_credentials_store","mcp_oauth_credentials_store"})
        if ((*config)[key].value_or(std::string{})!="file")
            return QCoreApplication::translate("Profiles","Set %1 = \"file\" at the top of the configuration file.\n%2").arg(key,path);
    if (config->contains("sqlite_home"))
        return QCoreApplication::translate("Profiles","Check the database location. The configuration overrides sqlite_home.\n%1").arg(path);
    return {};
}
