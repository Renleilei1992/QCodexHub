#include "connectioneditor.h"
#include "choicebox.h"
#include <QJsonObject>
#include <QTimer>
#include <QFormLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPushButton>
#include <QScrollArea>
#include <QSet>
#include <QTabWidget>
#include <QVBoxLayout>

namespace {
QLabel *note(const QString &text) {
    auto label=new QLabel(text);
    label->setObjectName("caption");
    label->setWordWrap(true);
    label->setTextFormat(Qt::PlainText);
    return label;
}
QLineEdit *secretField(const QString &name) {
    auto input=new QLineEdit;
    input->setObjectName(name);
    input->setEchoMode(QLineEdit::Password);
    input->setInputMethodHints(Qt::ImhSensitiveData|Qt::ImhNoPredictiveText|Qt::ImhHiddenText);
    input->setDragEnabled(false);
    return input;
}
}

ConnectionEditor::ConnectionEditor(QTabWidget *tabs) : QObject(tabs) {
    auto page=new QWidget;
    tabs->addTab(page,tr("Connection"));
    auto layout=new QVBoxLayout(page);
    layout->setContentsMargins(2,14,2,0);
    layout->setSpacing(10);
    form=new QFormLayout;
    form->setSpacing(10);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    method=new ChoiceBox;
    method->setObjectName("loginMode");
    method->addItems({tr("Use existing settings"),tr("Sign in with ChatGPT"),
                      tr("OpenAI API key"),tr("Custom gateway")});
    form->addRow(tr("Login method"),method);
    gateway=new QLineEdit;
    gateway->setObjectName("gatewayUrl");
    gateway->setPlaceholderText("https://gateway.example.org/v1");
    form->addRow(tr("Base URL"),gateway);
    model=new QLineEdit;
    model->setObjectName("modelId");
    form->addRow(tr("Model"),model);
    key=secretField("apiKey");
    form->addRow(tr("API key"),key);
    layout->addLayout(form);
    info=note({});
    layout->addWidget(info);
    test=new QPushButton(tr("Test connection"));
    test->setObjectName("testConnection");
    layout->addWidget(test,0,Qt::AlignLeft);
    connect(test,&QPushButton::clicked,this,&ConnectionEditor::testConnection);
    result=note({});
    result->setObjectName("connectionResult");
    layout->addWidget(result);
    layout->addStretch();
    layout->addWidget(note(tr("Changes to the provider update this profile's config.toml. Restart the client to apply them.")));

    auto environment=new QWidget;
    tabs->addTab(environment,tr("Environment"));
    auto envLayout=new QVBoxLayout(environment);
    envLayout->setContentsMargins(2,14,2,0);
    envLayout->addWidget(note(tr("Values are stored in the system credential store. Only this profile receives them at launch. Child processes may inherit them.")));
    auto scroll=new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setMinimumHeight(175);
    scroll->setFrameShape(QFrame::NoFrame);
    auto container=new QWidget;
    rows=new QVBoxLayout(container);
    rows->setContentsMargins(0,0,5,0);
    rows->setAlignment(Qt::AlignTop);
    scroll->setWidget(container);
    envLayout->addWidget(scroll);
    add=new QPushButton(tr("Add variable"));
    add->setObjectName("addVariable");
    envLayout->addWidget(add,0,Qt::AlignLeft);
    connect(add,&QPushButton::clicked,this,[this]{
        addVariable();
        variables.last().name->setFocus();
        emit changed();
    });
    connect(method,&QComboBox::currentIndexChanged,this,[this]{
        if (loading) return;
        key->clear();
        updateFields();
    });
    connect(gateway,&QLineEdit::textChanged,this,[this]{
        if (loading) return;
        key->clear();
        updateFields();
    });
    for (auto widget : {model,key})
        connect(widget,&QLineEdit::textChanged,this,[this]{if (!loading) updateFields();});
}

void ConnectionEditor::load(const Profile &profile,const QString &home) {
    loading=true;
    id=profile.id;
    previous=profile.connection;
    detected=previous.mode==LoginMode::Existing ? detectProvider(profile,home) : DetectedProvider{};
    method->setCurrentIndex(int(previous.mode));
    gateway->setText(previous.mode==LoginMode::Gateway ? previous.gateway : detected.gateway);
    model->setText(previous.mode==LoginMode::Existing ? detected.model : previous.model);
    key->clear();
    for (const auto &row : variables) delete row.widget;
    variables.clear();
    add->setEnabled(true);
    for (const auto &name : previous.variables.keys()) addVariable(name);
    loading=false;
    updateFields();
}

void ConnectionEditor::addVariable(const QString &name) {
    auto widget=new QWidget;
    auto line=new QHBoxLayout(widget);
    line->setContentsMargins(0,2,0,2);
    auto field=new QLineEdit(name);
    field->setObjectName("variableName");
    field->setPlaceholderText(tr("Variable name"));
    field->setMaxLength(96);
    field->setReadOnly(!name.isEmpty());
    auto value=secretField("variableValue");
    value->setPlaceholderText(name.isEmpty() ? tr("Value") : tr("Saved · blank keeps it"));
    auto remove=new QPushButton(tr("Remove"));
    remove->setObjectName("removeVariable");
    remove->setAutoDefault(false);
    line->addWidget(field,4);
    line->addWidget(value,5);
    line->addWidget(remove);
    rows->addWidget(widget);
    variables.append({widget,field,value});
    add->setEnabled(variables.size()<32);
    connect(field,&QLineEdit::textChanged,this,&ConnectionEditor::changed);
    connect(value,&QLineEdit::textChanged,this,&ConnectionEditor::changed);
    connect(remove,&QPushButton::clicked,this,[this,widget]{
        variables.removeIf([widget](const VariableRow &row){return row.widget==widget;});
        widget->hide();
        widget->deleteLater();
        add->setEnabled(true);
        emit changed();
    });
}

Connection ConnectionEditor::connection() const {
    Connection c;
    c.mode=LoginMode(method->currentIndex());
    if (c.mode==LoginMode::Gateway) c.gateway=gateway->text().trimmed();
    if (c.usesKey()) c.model=model->text().trimmed();
    for (const auto &row : variables)
        c.variables.insert(row.name->text().trimmed(),{});
    return c;
}

SecretChanges ConnectionEditor::changes() const {
    SecretChanges result;
    if (connection().usesKey()) result.key=key->text();
    for (const auto &row : variables)
        result.values.insert(row.name->text().trimmed(),row.value->text());
    return result;
}

bool ConnectionEditor::canKeepKey() const {
    const auto c=connection();
    return !previous.keyRef.isEmpty() && c.mode==previous.mode && c.endpoint()==previous.endpoint();
}

QString ConnectionEditor::error() const {
    const auto c=connection();
    const auto error=c.error(false);
    if (!error.isEmpty()) return error;
    if (c.usesKey() && !(key->text().isEmpty() && canKeepKey()) && !validKey(key->text()))
        return tr("Enter a valid API key. Changing the endpoint requires a new key.");
    if (c.variables.size()!=variables.size()) return tr("Each environment variable needs a unique name.");
    for (const auto &row : variables) {
        const auto value=row.value->text();
        if ((value.isEmpty() && !row.name->isReadOnly()) || value.toUtf8().size()>2500 || value.contains(QChar::Null))
            return tr("Enter a value of up to 2500 UTF-8 bytes for each new variable.");
    }
    return {};
}

void ConnectionEditor::updateFields() {
    cancelTest();
    const auto c=connection();
    form->setRowVisible(gateway,c.mode==LoginMode::Gateway);
    form->setRowVisible(model,c.usesKey());
    form->setRowVisible(key,c.usesKey());
    model->setPlaceholderText(c.mode==LoginMode::Gateway ? tr("Model ID from your gateway") : tr("Optional"));
    key->setPlaceholderText(canKeepKey() ? tr("Saved · blank keeps it") : tr("Enter a key"));
    if (c.mode==LoginMode::Existing) {
        info->setText(previous.mode!=LoginMode::Existing ?
            tr("Restore the previous provider and remove the key saved by QCodexHub.") :
            detected.custom ? tr("A custom provider was detected. Keep its current configuration or select Custom gateway to review it.") :
            tr("Keep the client's current provider and sign-in settings."));
    } else if (c.mode==LoginMode::ChatGPT) {
        info->setText(tr("Sign in inside the official client. Changing the login method may require signing in again."));
    } else {
        info->setText(tr("The key is stored in the system credential store. Test connection sends it to the selected endpoint to request the model list. No prompts are sent."));
    }
    test->setVisible(c.usesKey());
    test->setEnabled(validEndpoint(c.endpoint()) &&
                     (validKey(key->text()) || (key->text().isEmpty() && canKeepKey())));
    result->clear();
    emit changed();
}

void ConnectionEditor::cancelTest() {
    if (!request) return;
    request->disconnect(this);
    request->abort();
    request->deleteLater();
    request=nullptr;
}

void ConnectionEditor::testConnection() {
    const auto c=connection();
    if (!c.usesKey() || !validEndpoint(c.endpoint()) || request) return;
    auto token=key->text();
    if (token.isEmpty() && canKeepKey())
        systemVault().read(vaultTarget(id,previous),token);
    if (!validKey(token)) {
        result->setText(tr("Key unavailable. Re-enter it to test."));
        return;
    }
    auto base=c.endpoint();
    while (base.endsWith('/')) base.chop(1);
    QNetworkRequest check(QUrl(base+"/models"));
    check.setTransferTimeout(10000);
    check.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::ManualRedirectPolicy);
    check.setAttribute(QNetworkRequest::CookieLoadControlAttribute,QNetworkRequest::Manual);
    check.setAttribute(QNetworkRequest::CookieSaveControlAttribute,QNetworkRequest::Manual);
    check.setRawHeader("Authorization","Bearer "+token.toUtf8());
    check.setRawHeader("Accept","application/json");
    if (!network) network=new QNetworkAccessManager(this);
    request=network->get(check);
    QTimer::singleShot(10000,request,&QNetworkReply::abort);
    test->setEnabled(false);
    result->setText(tr("Checking the model list…"));
    request->setReadBufferSize(1024*1024+1);
    connect(request,&QNetworkReply::readyRead,this,[this]{
        if (request->bytesAvailable()>1024*1024) request->abort();
    });
    connect(request,&QNetworkReply::finished,this,[this,c]{
        auto reply=request;
        request=nullptr;
        reply->deleteLater();
        test->setEnabled(true);
        const int status=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status>=300 && status<400) result->setText(tr("Redirect blocked. Check the base URL."));
        else if (status>=400) result->setText(tr("Model list unavailable (HTTP %1). Check the key and endpoint.").arg(status));
        else if (reply->error()!=QNetworkReply::NoError || status!=200)
            result->setText(tr("Connection failed. Check the network, TLS certificate and endpoint."));
        else {
            const auto list=QJsonDocument::fromJson(reply->readAll()).object().value("data");
            bool match=false;
            for (const auto &item : list.toArray())
                if (item.toObject()["id"].toString()==c.model) match=true;
            if (!list.isArray()) result->setText(tr("The endpoint did not return a model list."));
            else if (!c.model.isEmpty() && !match) result->setText(tr("Connected. The selected model was not listed."));
            else result->setText(tr("Model list received. Inference was not tested."));
        }
    });
}
