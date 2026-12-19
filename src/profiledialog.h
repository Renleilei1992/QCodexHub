#pragma once
#include "profiles.h"
#include <QDialog>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;

class ProfileDialog : public QDialog {
    Q_OBJECT
public:
    ProfileDialog(const Settings &settings, Profile initial, const QString &home, QWidget *parent);
    Profile profile() const;
    FolderState selectedFolder() const { return state; }

private:
    const Settings &settings;
    Profile draft;
    FolderState state=FolderState::Existing;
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
