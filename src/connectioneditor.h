#pragma once
#include "profiles.h"
#include <QObject>

class QComboBox;
class QLabel;
class QFormLayout;
class QLineEdit;
class QPushButton;
class QTabWidget;
class QVBoxLayout;
class QNetworkAccessManager;
class QNetworkReply;

class ConnectionEditor final : public QObject {
    Q_OBJECT
public:
    explicit ConnectionEditor(QTabWidget *tabs);
    void load(const Profile &profile,const QString &home);
    Connection connection() const;
    SecretChanges changes() const;
    QString error() const;
signals:
    void changed();
private:
    struct VariableRow {
        QWidget *widget;
        QLineEdit *name;
        QLineEdit *value;
    };
    QString id;
    Connection previous;
    DetectedProvider detected;
    QFormLayout *form;
    QComboBox *method;
    QLabel *info;
    QLineEdit *gateway;
    QLineEdit *model;
    QLineEdit *key;
    QPushButton *test;
    QLabel *result;
    QPushButton *add;
    QVBoxLayout *rows;
    QList<VariableRow> variables;
    QNetworkAccessManager *network=nullptr;
    QNetworkReply *request=nullptr;
    bool loading=false;
    void addVariable(const QString &name={});
    void updateFields();
    void cancelTest();
    void testConnection();
    bool canKeepKey() const;
};
