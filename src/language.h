#pragma once
#include <QSettings>
#include <QTranslator>

class UiLanguage {
public:
    explicit UiLanguage(const QString &settingsPath);
    ~UiLanguage();
    QString preference() const { return selected; }
    QString current() const { return chinese ? "zh_CN" : "en"; }
    bool select(const QString &preference);
    static QString resolve(const QString &preference, const QStringList &systemLanguages);

private:
    QSettings settings;
    QTranslator translation;
    QString selected;
    bool chinese = false;
    void apply(const QString &preference);
};
