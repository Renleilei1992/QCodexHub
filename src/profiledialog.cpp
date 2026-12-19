#include "profiledialog.h"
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
#include <QPainter>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>
#include <algorithm>
#include <utility>

namespace {
// Native combo-box arrows can draw a square frame over the rounded field.
class DirectorySelector final : public QComboBox {
    void paintEvent(QPaintEvent *event) override {
        QComboBox::paintEvent(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(QColor("#475775"),1.6,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        painter.translate(width()-18,height()/2);
        painter.drawPolyline(QPolygonF{{-4,-2},{0,2},{4,-2}});
    }
};
}

ProfileDialog::ProfileDialog(const Settings &value, Profile initial, QWidget *parent)
    : QDialog(parent), settings(value), draft(std::move(initial)) {
    const bool adding=draft.id.isEmpty();
    setWindowTitle(adding ? "添加实例" : "配置实例");
    setMinimumWidth(460);
    auto layout=new QVBoxLayout(this);
    layout->setContentsMargins(22,20,22,20);
    layout->setSpacing(14);
    auto form=new QFormLayout;
    form->setSpacing(12);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setRowWrapPolicy(QFormLayout::DontWrapRows);
    layout->addLayout(form);

    // Only adding a profile can bind a directory. Editing never changes the key.
    QComboBox *directories=nullptr;
    if (adding) {
        directories=new DirectorySelector;
        for (char ch='B';ch<='Z';++ch) {
            const QString key=QChar::fromLatin1(ch);
            if (std::any_of(settings.profiles.cbegin(),settings.profiles.cend(),
                            [&](const Profile &p){return p.id==key;})) continue;
            Profile option{key,{},{}};
            const bool exists=QFileInfo::exists(option.base(QDir::homePath()));
            directories->addItem(key+"  ·  "+option.home("~")+(exists ? "  (已有)" : "  (新建)"),key);
        }
        form->addRow("数据目录",directories);
        draft.id=directories->currentData().toString();
        draft.alias=settings.suggestedIdentifier(draft.id);
        draft.name="Codex "+draft.identifier();
    }

    identifier=new QLineEdit(draft.identifier());
    identifier->setObjectName("identifier");
    identifier->setPlaceholderText("1–4 位英文字母或数字");
    form->addRow("实例标识",identifier);
    name=new QLineEdit(draft.name);
    name->setObjectName("displayName");
    name->setMaxLength(40);
    name->setPlaceholderText("最多 40 个字符");
    name->setClearButtonEnabled(true);
    form->addRow("显示名称",name);

    auto icons=new QHBoxLayout;
    preview=new QLabel;
    preview->setFixedSize(44,44);
    auto choose=new QPushButton("选择图标…");
    reset=new QPushButton("恢复默认");
    reset->setObjectName("link");
    icons->addWidget(preview);
    icons->addSpacing(4);
    icons->addWidget(choose);
    icons->addWidget(reset);
    icons->addStretch();
    form->addRow("图标",icons);
    tray=new QCheckBox("显示独立托盘图标");
    tray->setChecked(draft.tray);
    form->addRow("",tray);
    if (!adding) {
        auto path=new QLabel(draft.home("~"));
        path->setObjectName("caption");
        path->setTextInteractionFlags(Qt::TextSelectableByMouse);
        path->setToolTip(QDir::toNativeSeparators(draft.home(QDir::homePath())));
        form->addRow("数据目录",path);
    }
    hint=new QLabel;
    layout->addWidget(hint);
    auto buttons=new QDialogButtonBox;
    save=buttons->addButton(adding ? "添加" : "保存",QDialogButtonBox::AcceptRole);
    save->setObjectName("primary");
    save->setDefault(true);
    buttons->addButton("取消",QDialogButtonBox::RejectRole);
    layout->addWidget(buttons);
    for (auto *button : findChildren<QPushButton *>()) {
        button->setCursor(Qt::PointingHandCursor);
        button->setAutoDefault(false);
    }
    connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
    connect(buttons,&QDialogButtonBox::accepted,this,&QDialog::accept);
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
        connect(directories,&QComboBox::currentIndexChanged,this,[this,directories]{
            const bool suggested=identifier->text()==settings.suggestedIdentifier(draft.id);
            draft.id=directories->currentData().toString();
            if (suggested) identifier->setText(settings.suggestedIdentifier(draft.id));
            updateIcon();
            validate();
        });
    }
    connect(choose,&QPushButton::clicked,this,[this]{
        const auto file=QFileDialog::getOpenFileName(this,"选择实例图标",draft.icon,
                                                     "图标或图片 (*.png *.ico *.jpg *.jpeg)");
        if (file.isEmpty()) return;
        if (QIcon(file).pixmap(32,32).isNull()) {
            QMessageBox::warning(this,"图标不可用","请选择可读取的图片文件。");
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
    auto error=settings.identifierError(identifier->text().trimmed().toUpper(),draft.id);
    if (error.isEmpty() && name->text().trimmed().isEmpty()) error="请输入显示名称";
    save->setEnabled(error.isEmpty());
    const QString kind=error.isEmpty() ? "caption" : "validationError";
    if (kind!=hint->objectName()) {
        hint->setObjectName(kind);
        hint->style()->unpolish(hint);
        hint->style()->polish(hint);
    }
    hint->setText(error.isEmpty() ? "标识支持 1–4 位英文字母或数字，修改后数据目录不变。" : error);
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
    return result;
}
