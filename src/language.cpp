#include "language.h"
#include <QCoreApplication>
#include <QLocale>

namespace {
bool supported(const QString &code) {
    return code=="system" || code=="en" || code=="zh_CN";
}
}

UiLanguage::UiLanguage(const QString &settingsPath)
    : settings(settingsPath,QSettings::IniFormat) {
    const auto stored=settings.value("language").toString();
    if (!translation.load(":/i18n/qcodexhub_zh_CN.qm"))
        qWarning("QCodexHub: could not load the Simplified Chinese translation");
    apply(supported(stored) ? stored : "system");
}

UiLanguage::~UiLanguage() {
    if (chinese) QCoreApplication::removeTranslator(&translation);
}

QString UiLanguage::resolve(const QString &preference, const QStringList &systemLanguages) {
    if (preference=="zh_CN" || preference=="en") return preference;
    for (const auto &tag : systemLanguages) {
        const auto language=QLocale(tag).language();
        if (language==QLocale::Chinese) return "zh_CN";
        if (language==QLocale::English) return "en";
    }
    return "en";
}

void UiLanguage::apply(const QString &preference) {
    selected=preference;
    const bool useChinese=resolve(selected,QLocale::system().uiLanguages())=="zh_CN";
    if (useChinese==chinese) return;
    if (useChinese) chinese=QCoreApplication::installTranslator(&translation);
    else {
        QCoreApplication::removeTranslator(&translation);
        chinese=false;
    }
}

bool UiLanguage::select(const QString &preference) {
    if (!supported(preference)) return false;
    if (resolve(preference,QLocale::system().uiLanguages())=="zh_CN" && translation.isEmpty())
        return false;
    settings.setValue("language",preference);
    settings.sync();
    if (settings.status()!=QSettings::NoError) return false;
    apply(preference);
    return true;
}
