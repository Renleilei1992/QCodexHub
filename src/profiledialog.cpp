#include "profiledialog.h"
#include "choicebox.h"
#include "connectioneditor.h"
#include "icons.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QTabWidget>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>
#include <algorithm>
#include <utility>

ProfileDialog::ProfileDialog(const Settings &value, Profile initial, const QString &home, QWidget *parent)
    : QDialog(parent), settings(value), draft(std::move(initial)) {
    const bool adding=draft.id.isEmpty();
    setWindowTitle(adding ? tr("Add profile") : tr("Edit profile"));
    setMinimumWidth(510);
    auto layout=new QVBoxLayout(this);
    layout->setContentsMargins(22,20,22,20);
    layout->setSpacing(14);
    tabs=new QTabWidget;
    auto general=new QWidget;
    auto details=new QVBoxLayout(general);
    details->setContentsMargins(2,14,2,0);
    details->setSpacing(12);
    tabs->addTab(general,tr("Profile"));
    layout->addWidget(tabs);
    auto form=new QFormLayout;
    form->setSpacing(12);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setRowWrapPolicy(QFormLayout::DontWrapRows);
    details->addLayout(form);

    // Only adding a profile can bind a directory. Editing never changes the key.
    QComboBox *directories=nullptr;
    if (adding) {
        directories=new ChoiceBox;
        directories->setObjectName("dataFolder");
        int firstNew=-1;
        int firstExisting=-1;
        for (char ch='B';ch<='Z';++ch) {
            const QString key=QChar::fromLatin1(ch);
            if (std::any_of(settings.profiles.cbegin(),settings.profiles.cend(),
                            [&](const Profile &p){return p.id==key;})) continue;
            Profile option{key,{},{}};
            const auto kind=folderState(option,home);
            const auto text=kind==FolderState::New ? tr("New") :
                            kind==FolderState::Existing ? tr("Existing") : tr("Unavailable");
            const auto index=directories->count();
            if (kind==FolderState::New && firstNew<0) firstNew=index;
            if (kind==FolderState::Existing && firstExisting<0) firstExisting=index;
            directories->addItem(key+"  ·  "+option.home("~")+"  ("+text+")",key);
            directories->setItemData(index,int(kind),Qt::UserRole+1);
        }
        directories->setCurrentIndex(firstNew>=0 ? firstNew : qMax(firstExisting,0));
        state=FolderState(directories->currentData(Qt::UserRole+1).toInt());
        form->addRow(tr("Data folder"),directories);
        draft.id=directories->currentData().toString();
        draft.alias=settings.suggestedIdentifier(draft.id);
        draft.name="Codex "+draft.identifier();
    }

    identifier=new QLineEdit(draft.identifier());
    identifier->setObjectName("identifier");
    identifier->setPlaceholderText(tr("1–4 letters or digits"));
    form->addRow(tr("Identifier"),identifier);
    name=new QLineEdit(draft.name);
    name->setObjectName("displayName");
    name->setMaxLength(40);
    name->setPlaceholderText(tr("Up to 40 characters"));
    name->setClearButtonEnabled(true);
    form->addRow(tr("Display name"),name);

    auto icons=new QHBoxLayout;
    preview=new QLabel;
    preview->setFixedSize(44,44);
    auto choose=new QPushButton(tr("Choose icon…"));
    reset=new QPushButton(tr("Reset icon"));
    reset->setObjectName("link");
    icons->addWidget(preview);
    icons->addSpacing(4);
    icons->addWidget(choose);
    icons->addWidget(reset);
    icons->addStretch();
    form->addRow(tr("Icon"),icons);
    tray=new QCheckBox(tr("Show a separate tray icon"));
    tray->setChecked(draft.tray);
    form->addRow("",tray);
    if (adding) {
        defaults=inspectDefaults(Profile{"A",{}, {}}.home(home));
        copyOptions=new QWidget;
        auto options=new QVBoxLayout(copyOptions);
        options->setContentsMargins(0,0,0,0);
        options->setSpacing(7);
        options->addWidget(new QLabel(tr("Copy from the default profile")));
        copyNetwork=new QCheckBox(tr("Network proxies from .env (%1)").arg(defaults.network.count('\n')));
        copyNetwork->setObjectName("copyNetwork");
        copyNetwork->setEnabled(!defaults.network.isEmpty());
        copyNetwork->setChecked(copyNetwork->isEnabled());
        copyPreferences=new QCheckBox(tr("Model, reasoning, verbosity and personality"));
        copyPreferences->setObjectName("copyPreferences");
        copyPreferences->setEnabled(!defaults.preferences.isEmpty());
        copyMcp=new QCheckBox(tr("Disabled MCP templates (%1 of %2)").arg(defaults.importableServers).arg(defaults.totalServers));
        copyMcp->setObjectName("copyMcp");
        copyMcp->setEnabled(!defaults.servers.isEmpty());
        options->addWidget(copyNetwork);
        options->addWidget(copyPreferences);
        options->addWidget(copyMcp);
        auto note=new QLabel(tr("Sign in separately. Review MCP commands and add missing arguments and credentials before enabling. No dependencies are installed."));
        note->setObjectName("caption");
        note->setWordWrap(true);
        options->addWidget(note);
        details->addWidget(copyOptions);
    }
    if (!adding) {
        auto path=new QLabel(draft.home("~"));
        path->setObjectName("caption");
        path->setTextInteractionFlags(Qt::TextSelectableByMouse);
        path->setToolTip(QDir::toNativeSeparators(draft.home(home)));
        form->addRow(tr("Data folder"),path);
    }
    details->addStretch();
    connectionEditor=new ConnectionEditor(tabs);
    connectionEditor->load(draft,home);
    hint=new QLabel;
    hint->setWordWrap(true);
    layout->addWidget(hint);
    auto buttons=new QDialogButtonBox;
    save=buttons->addButton(adding ? tr("Add") : tr("Save"),QDialogButtonBox::AcceptRole);
    save->setObjectName("primary");
    save->setDefault(true);
    buttons->addButton(tr("Cancel"),QDialogButtonBox::RejectRole);
    layout->addWidget(buttons);
    for (auto *button : findChildren<QPushButton *>()) {
        button->setCursor(Qt::PointingHandCursor);
        button->setAutoDefault(false);
    }
    connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
    connect(buttons,&QDialogButtonBox::accepted,this,&QDialog::accept);
    connect(connectionEditor,&ConnectionEditor::changed,this,&ProfileDialog::validate);
    connect(tabs,&QTabWidget::currentChanged,this,&ProfileDialog::validate);
    autoName=draft.name=="Codex "+draft.identifier();
    connect(name,&QLineEdit::textEdited,this,[this]{autoName=false;});
    connect(name,&QLineEdit::textChanged,this,&ProfileDialog::validate);
    connect(identifier,&QLineEdit::textChanged,this,[this]{
        const auto code=identifier->text().trimmed().toUpper();
        if (settings.identifierError(code,draft.id).isEmpty()) {
            draft.alias=code;
            if (autoName) name->setText("Codex "+code);
            updateIcon();
        }
        validate();
    });
    connect(identifier,&QLineEdit::editingFinished,this,[this]{
        const auto code=identifier->text().trimmed().toUpper();
        if (code!=identifier->text()) identifier->setText(code);
    });
    if (directories) {
        connect(directories,&QComboBox::currentIndexChanged,this,[this,directories,home]{
            const bool suggested=identifier->text()==settings.suggestedIdentifier(draft.id);
            draft.id=directories->currentData().toString();
            state=FolderState(directories->currentData(Qt::UserRole+1).toInt());
            if (suggested) identifier->setText(settings.suggestedIdentifier(draft.id));
            connectionEditor->load(draft,home);
            updateIcon();
            validate();
        });
    }
    connect(choose,&QPushButton::clicked,this,[this]{
        const auto file=QFileDialog::getOpenFileName(this,tr("Choose a profile icon"),draft.icon,
                                                     tr("Images (*.png *.ico *.jpg *.jpeg)"));
        if (file.isEmpty()) return;
        if (QIcon(file).pixmap(32,32).isNull()) {
            QMessageBox::warning(this,tr("Invalid icon"),tr("Choose a readable image file."));
            return;
        }
        draft.icon=file;
        updateIcon();
    });
    connect(reset,&QPushButton::clicked,this,[this]{draft.icon.clear(); updateIcon();});
    updateIcon();
    validate();
    name->setFocus();
    name->selectAll();
}

void ProfileDialog::validate() {
    if (copyOptions) copyOptions->setVisible(state==FolderState::New);
    auto error=settings.identifierError(identifier->text().trimmed().toUpper(),draft.id);
    if (state==FolderState::Unavailable) error=tr("This folder is incomplete, linked or has invalid settings. Choose another folder.");
    if (error.isEmpty() && name->text().trimmed().isEmpty()) error=tr("Enter a display name.");
    if (error.isEmpty()) error=connectionEditor->error();
    save->setEnabled(error.isEmpty());
    const QString kind=error.isEmpty() ? "caption" : "validationError";
    if (kind!=hint->objectName()) {
        hint->setObjectName(kind);
        hint->style()->unpolish(hint);
        hint->style()->polish(hint);
    }
    const auto guidance=copyOptions && state==FolderState::Existing ?
        tr("Use existing settings to keep this folder's current provider.") :
        tr("Use 1–4 letters or digits. Renaming keeps the same data folder.");
    hint->setText(error.isEmpty() ? (tabs->currentIndex()==0 ? guidance : QString{}) : error);
}

ProfileSeed ProfileDialog::selectedDefaults() const {
    ProfileSeed result;
    if (state==FolderState::New && copyOptions) {
        if (copyNetwork->isChecked()) result.network=defaults.network;
        if (copyPreferences->isChecked()) result.preferences=defaults.preferences;
        if (copyMcp->isChecked()) result.servers=defaults.servers;
    }
    return result;
}

void ProfileDialog::updateIcon() {
    preview->setPixmap(badge(draft).pixmap(44,44));
    preview->setToolTip(QDir::toNativeSeparators(draft.icon));
    reset->setEnabled(!draft.icon.isEmpty());
}

Profile ProfileDialog::profile() const {
    auto result=draft;
    if (result.alias==result.id) result.alias.clear();
    result.name=name->text().trimmed();
    result.tray=tray->isChecked();
    result.connection=connectionEditor->connection();
    return result;
}

SecretChanges ProfileDialog::changes() const {
    return connectionEditor->changes();
}
