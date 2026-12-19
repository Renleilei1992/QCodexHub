#pragma once
#include "profiles.h"
#include <QDialog>

class QCheckBox;
class ConnectionEditor;
class QTabWidget;
class QLabel;
class QLineEdit;
class QPushButton;

class ProfileDialog : public QDialog {
    Q_OBJECT
public:
    ProfileDialog(const Settings &settings, Profile initial, const QString &home, QWidget *parent);
    Profile profile() const;
    SecretChanges changes() const;
    FolderState selectedFolder() const { return state; }
    ProfileSeed selectedDefaults() const;

private:
    const Settings &settings;
    Profile draft;
    QTabWidget *tabs;
    ConnectionEditor *connectionEditor;
    FolderState state=FolderState::Existing;
    ProfileSeed defaults;
    QWidget *copyOptions=nullptr;
    QCheckBox *copyNetwork=nullptr;
    QCheckBox *copyPreferences=nullptr;
    QCheckBox *copyMcp=nullptr;
    QLineEdit *identifier;
    QLineEdit *name;
    QCheckBox *tray;
    QLabel *hint;
    QLabel *preview;
    QPushButton *save;
    QPushButton *reset;
    bool autoName;

    void validate();
    void updateIcon();
};
