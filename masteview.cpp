#include "masteview.h"
#include "ui_masteview.h"

#include "appconfig.h"
#include "dbmanager.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QTableView>
#include <QVBoxLayout>
#include <QUuid>

MasteView::MasteView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MasteView)
{
    ui->setupUi(this);

    setWindowTitle(QStringLiteral("诊疗管理系统 - 实验三"));
    resize(920, 620);

    QString dbError;
    if (!DbManager::instance().open(&dbError))
        QMessageBox::critical(this, QStringLiteral("数据库错误"), dbError);

    buildHomePage();
    buildPatientListPage();
    buildPatientEditPage();

    ui->stackedWidget->addWidget(m_homePage);
    ui->stackedWidget->addWidget(m_listPage);
    ui->stackedWidget->addWidget(m_editPage);

    connect(ui->btBack, &QPushButton::clicked, this, &MasteView::showHome);
    connect(ui->btLogout, &QPushButton::clicked, this, &MasteView::logoutRequested);

    showHome();
}

MasteView::~MasteView()
{
    delete ui;
}

void MasteView::setCurrentUser(const QString &userId, const QString &fullName)
{
    m_currentUserId = userId;
    m_currentUserName = fullName;
    if (m_userLabel)
        m_userLabel->setText(QStringLiteral("当前用户：%1（%2）").arg(fullName, userId));
}

void MasteView::setPage(int page, const QString &title)
{
    ui->stackedWidget->setCurrentIndex(page);
    ui->labelTitle->setText(title);
    ui->btBack->setVisible(page != AppConfig::HomePage);
    ui->btBack->setText(page == AppConfig::PatientEditPage ? QStringLiteral("返回列表")
                                                           : QStringLiteral("返回首页"));
}

void MasteView::buildHomePage()
{
    m_homePage = new QWidget(this);
    auto *layout = new QVBoxLayout(m_homePage);
    layout->setContentsMargins(40, 30, 40, 30);
    layout->setSpacing(16);

    auto *welcome = new QLabel(QStringLiteral("欢迎使用诊疗管理系统"), m_homePage);
    welcome->setStyleSheet(QStringLiteral("font-size: 24px; font-weight: bold;"));

    m_userLabel = new QLabel(QStringLiteral("当前用户：未登录"), m_homePage);
    auto *devLabel = new QLabel(
        QStringLiteral("开发者：%1  %2").arg(AppConfig::kStudentId, AppConfig::kStudentName), m_homePage);
    auto *dbLabel = new QLabel(
        QStringLiteral("数据库：%1").arg(DbManager::instance().databasePath()), m_homePage);
    dbLabel->setWordWrap(true);

    auto *patientButton = new QPushButton(QStringLiteral("患者管理"), m_homePage);
    patientButton->setMinimumHeight(42);
    patientButton->setMaximumWidth(260);
    connect(patientButton, &QPushButton::clicked, this, &MasteView::showPatientList);

    layout->addWidget(welcome);
    layout->addWidget(m_userLabel);
    layout->addWidget(devLabel);
    layout->addWidget(dbLabel);
    layout->addSpacing(20);
    layout->addWidget(patientButton);
    layout->addStretch(1);
}

void MasteView::buildPatientListPage()
{
    m_listPage = new QWidget(this);
    auto *layout = new QVBoxLayout(m_listPage);

    auto *toolbar = new QHBoxLayout();
    toolbar->addWidget(new QLabel(QStringLiteral("查询："), m_listPage));
    m_searchEdit = new QLineEdit(m_listPage);
    m_searchEdit->setPlaceholderText(QStringLiteral("姓名 / 身份证号 / 手机号"));
    m_searchEdit->setMinimumWidth(220);
    toolbar->addWidget(m_searchEdit);

    auto *searchButton = new QPushButton(QStringLiteral("查询"), m_listPage);
    auto *resetButton = new QPushButton(QStringLiteral("重置"), m_listPage);
    toolbar->addWidget(searchButton);
    toolbar->addWidget(resetButton);
    toolbar->addStretch(1);

    auto *addButton = new QPushButton(QStringLiteral("新增"), m_listPage);
    m_editButton = new QPushButton(QStringLiteral("编辑"), m_listPage);
    m_deleteButton = new QPushButton(QStringLiteral("删除"), m_listPage);
    m_editButton->setEnabled(false);
    m_deleteButton->setEnabled(false);
    toolbar->addWidget(addButton);
    toolbar->addWidget(m_editButton);
    toolbar->addWidget(m_deleteButton);

    m_patientModel = new QSqlTableModel(this, DbManager::instance().database());
    m_patientModel->setTable(QStringLiteral("Patient"));
    m_patientModel->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_patientModel->setHeaderData(0, Qt::Horizontal, QStringLiteral("编号"));
    m_patientModel->setHeaderData(1, Qt::Horizontal, QStringLiteral("身份证号"));
    m_patientModel->setHeaderData(2, Qt::Horizontal, QStringLiteral("姓名"));
    m_patientModel->setHeaderData(3, Qt::Horizontal, QStringLiteral("性别"));
    m_patientModel->setHeaderData(4, Qt::Horizontal, QStringLiteral("出生日期"));
    m_patientModel->setHeaderData(5, Qt::Horizontal, QStringLiteral("身高"));
    m_patientModel->setHeaderData(6, Qt::Horizontal, QStringLiteral("体重"));
    m_patientModel->setHeaderData(7, Qt::Horizontal, QStringLiteral("手机号"));
    m_patientModel->setHeaderData(8, Qt::Horizontal, QStringLiteral("年龄"));
    m_patientModel->setHeaderData(9, Qt::Horizontal, QStringLiteral("创建时间"));
    m_patientModel->select();

    m_patientView = new QTableView(m_listPage);
    m_patientView->setModel(m_patientModel);
    m_patientView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_patientView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_patientView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_patientView->setAlternatingRowColors(true);
    m_patientView->verticalHeader()->setVisible(false);
    m_patientView->horizontalHeader()->setStretchLastSection(true);
    m_patientView->setColumnHidden(0, false);

    m_emptyLabel = new QLabel(QStringLiteral("没有找到符合条件的患者记录"), m_listPage);
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setStyleSheet(QStringLiteral("color: #888; font-size: 16px;"));
    m_emptyLabel->hide();

    m_statusLabel = new QLabel(m_listPage);
    m_statusLabel->setText(QStringLiteral("共 %1 条记录").arg(m_patientModel->rowCount()));

    layout->addLayout(toolbar);
    layout->addWidget(m_patientView);
    layout->addWidget(m_emptyLabel);
    layout->addWidget(m_statusLabel);

    connect(searchButton, &QPushButton::clicked, this, &MasteView::filterPatients);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &MasteView::filterPatients);
    connect(resetButton, &QPushButton::clicked, this, [this]() {
        m_searchEdit->clear();
        m_patientModel->setFilter(QString());
        m_patientModel->select();
        updateEmptyState();
        setListStatus(QStringLiteral("共 %1 条记录").arg(m_patientModel->rowCount()));
    });
    connect(addButton, &QPushButton::clicked, this, &MasteView::prepareNewPatient);
    connect(m_editButton, &QPushButton::clicked, this, &MasteView::prepareEditPatient);
    connect(m_deleteButton, &QPushButton::clicked, this, &MasteView::deletePatient);
    connect(m_patientView->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &MasteView::onPatientSelectionChanged);
    connect(m_patientView, &QTableView::doubleClicked, this, &MasteView::prepareEditPatient);

    updateEmptyState();
}

void MasteView::buildPatientEditPage()
{
    m_editPage = new QWidget(this);
    auto *layout = new QVBoxLayout(m_editPage);
    auto *form = new QFormLayout();

    m_idEdit = new QLineEdit(m_editPage);
    m_idEdit->setReadOnly(true);
    m_nameEdit = new QLineEdit(m_editPage);
    m_idCardEdit = new QLineEdit(m_editPage);
    m_mobileEdit = new QLineEdit(m_editPage);

    m_sexCombo = new QComboBox(m_editPage);
    m_sexCombo->addItem(QStringLiteral("男"), 1);
    m_sexCombo->addItem(QStringLiteral("女"), 2);
    m_sexCombo->addItem(QStringLiteral("未填写"), 0);

    m_dobEdit = new QDateEdit(m_editPage);
    m_dobEdit->setCalendarPopup(true);
    m_dobEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_dobEdit->setMinimumDate(QDate(1900, 1, 1));
    m_dobEdit->setMaximumDate(QDate::currentDate());
    m_dobEdit->setDate(QDate(1990, 1, 1));

    m_heightSpin = new QDoubleSpinBox(m_editPage);
    m_heightSpin->setRange(0, 300);
    m_heightSpin->setDecimals(1);
    m_heightSpin->setSuffix(QStringLiteral(" cm"));
    m_weightSpin = new QDoubleSpinBox(m_editPage);
    m_weightSpin->setRange(0, 500);
    m_weightSpin->setDecimals(1);
    m_weightSpin->setSuffix(QStringLiteral(" kg"));
    m_ageSpin = new QSpinBox(m_editPage);
    m_ageSpin->setRange(0, 150);

    m_createdLabel = new QLabel(m_editPage);

    form->addRow(QStringLiteral("编号（UUID）"), m_idEdit);
    form->addRow(QStringLiteral("姓名 *"), m_nameEdit);
    form->addRow(QStringLiteral("身份证号 *"), m_idCardEdit);
    form->addRow(QStringLiteral("性别 *"), m_sexCombo);
    form->addRow(QStringLiteral("出生日期 *"), m_dobEdit);
    form->addRow(QStringLiteral("身高"), m_heightSpin);
    form->addRow(QStringLiteral("体重"), m_weightSpin);
    form->addRow(QStringLiteral("手机号"), m_mobileEdit);
    form->addRow(QStringLiteral("年龄"), m_ageSpin);
    form->addRow(QStringLiteral("创建时间"), m_createdLabel);

    auto *buttons = new QHBoxLayout();
    auto *saveButton = new QPushButton(QStringLiteral("保存"), m_editPage);
    auto *cancelButton = new QPushButton(QStringLiteral("取消"), m_editPage);
    saveButton->setDefault(true);
    buttons->addStretch(1);
    buttons->addWidget(saveButton);
    buttons->addWidget(cancelButton);

    layout->addLayout(form);
    layout->addStretch(1);
    layout->addLayout(buttons);

    connect(saveButton, &QPushButton::clicked, this, &MasteView::savePatient);
    connect(cancelButton, &QPushButton::clicked, this, &MasteView::showPatientList);
}

void MasteView::showHome()
{
    setPage(AppConfig::HomePage, QStringLiteral("首页"));
}

void MasteView::showPatientList()
{
    m_patientModel->select();
    updateEmptyState();
    if (!m_pendingStatus.isEmpty()) {
        setListStatus(m_pendingStatus);
        m_pendingStatus.clear();
    } else {
        setListStatus(QStringLiteral("共 %1 条记录").arg(m_patientModel->rowCount()));
    }
    setPage(AppConfig::PatientListPage, QStringLiteral("患者管理"));
}

void MasteView::setListStatus(const QString &message)
{
    m_statusLabel->setText(message);
}

void MasteView::updateEmptyState()
{
    m_emptyLabel->setVisible(m_patientModel->rowCount() == 0);
}

void MasteView::onPatientSelectionChanged()
{
    const bool hasSelection = !m_patientView->selectionModel()->selectedRows().isEmpty();
    m_editButton->setEnabled(hasSelection);
    m_deleteButton->setEnabled(hasSelection);
}

void MasteView::clearPatientForm()
{
    m_editingExisting = false;
    m_idEdit->clear();
    m_nameEdit->clear();
    m_idCardEdit->clear();
    m_mobileEdit->clear();
    m_sexCombo->setCurrentIndex(0);
    m_dobEdit->setDate(QDate(1990, 1, 1));
    m_heightSpin->setValue(0);
    m_weightSpin->setValue(0);
    m_ageSpin->setValue(0);
    m_createdLabel->clear();
}

void MasteView::prepareNewPatient()
{
    clearPatientForm();
    m_idEdit->setText(QUuid::createUuid().toString(QUuid::WithoutBraces));
    m_createdLabel->setText(QDateTime::currentDateTime().toString(Qt::ISODate));
    setPage(AppConfig::PatientEditPage, QStringLiteral("新增患者"));
}

void MasteView::fillPatientForm(const QSqlRecord &record)
{
    m_idEdit->setText(record.value(QStringLiteral("ID")).toString());
    m_nameEdit->setText(record.value(QStringLiteral("NAME")).toString());
    m_idCardEdit->setText(record.value(QStringLiteral("ID_CARD")).toString());
    const int sex = record.value(QStringLiteral("SEX")).toInt();
    const int sexIndex = m_sexCombo->findData(sex);
    m_sexCombo->setCurrentIndex(sexIndex >= 0 ? sexIndex : 0);
    const QDate dob = QDate::fromString(record.value(QStringLiteral("DOB")).toString(), QStringLiteral("yyyy-MM-dd"));
    m_dobEdit->setDate(dob.isValid() ? dob : QDate(1990, 1, 1));
    m_heightSpin->setValue(record.value(QStringLiteral("HEIGHT")).toDouble());
    m_weightSpin->setValue(record.value(QStringLiteral("WEIGHT")).toDouble());
    m_mobileEdit->setText(record.value(QStringLiteral("MOBILEPHONE")).toString());
    m_ageSpin->setValue(record.value(QStringLiteral("AGE")).toInt());
    m_createdLabel->setText(record.value(QStringLiteral("CREATEDTIMESTAMP")).toString());
}

void MasteView::prepareEditPatient()
{
    const QModelIndexList selected = m_patientView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择要编辑的患者。"));
        return;
    }
    fillPatientForm(m_patientModel->record(selected.first().row()));
    m_editingExisting = true;
    setPage(AppConfig::PatientEditPage, QStringLiteral("编辑患者"));
}

bool MasteView::validatePatientForm()
{
    if (m_nameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("输入不完整"), QStringLiteral("请填写患者姓名。"));
        m_nameEdit->setFocus();
        return false;
    }
    if (m_idCardEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("输入不完整"), QStringLiteral("请填写身份证号。"));
        m_idCardEdit->setFocus();
        return false;
    }
    if (m_idCardEdit->text().trimmed().length() > 18) {
        QMessageBox::warning(this, QStringLiteral("输入不合法"), QStringLiteral("身份证号不能超过 18 位。"));
        m_idCardEdit->setFocus();
        return false;
    }
    if (!m_dobEdit->date().isValid()) {
        QMessageBox::warning(this, QStringLiteral("输入不合法"), QStringLiteral("请选择有效的出生日期。"));
        return false;
    }
    return true;
}

void MasteView::savePatient()
{
    if (!validatePatientForm())
        return;
    if (!DbManager::instance().isOpen()) {
        QString dbError;
        if (!DbManager::instance().open(&dbError)) {
            QMessageBox::critical(this, QStringLiteral("数据库错误"), dbError);
            return;
        }
    }

    const QString id = m_idEdit->text().trimmed();
    const QString name = m_nameEdit->text().trimmed();
    const QString idCard = m_idCardEdit->text().trimmed();
    const int sex = m_sexCombo->currentData().toInt();
    const QString dob = m_dobEdit->date().toString(QStringLiteral("yyyy-MM-dd"));
    const double height = m_heightSpin->value();
    const double weight = m_weightSpin->value();
    const QString mobile = m_mobileEdit->text().trimmed();
    const int age = m_ageSpin->value();

    QSqlQuery query(DbManager::instance().database());
    if (m_editingExisting) {
        query.prepare(QStringLiteral("UPDATE Patient SET ID_CARD=?, NAME=?, SEX=?, DOB=?, HEIGHT=?, "
                                     "WEIGHT=?, MOBILEPHONE=?, AGE=? WHERE ID=?"));
        query.addBindValue(idCard);
        query.addBindValue(name);
        query.addBindValue(sex);
        query.addBindValue(dob);
        query.addBindValue(height);
        query.addBindValue(weight);
        query.addBindValue(mobile);
        query.addBindValue(age);
        query.addBindValue(id);
    } else {
        query.prepare(QStringLiteral("INSERT INTO Patient (ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, "
                                     "MOBILEPHONE, AGE, CREATEDTIMESTAMP) VALUES (?,?,?,?,?,?,?,?,?,?)"));
        query.addBindValue(id.isEmpty() ? QUuid::createUuid().toString(QUuid::WithoutBraces) : id);
        query.addBindValue(idCard);
        query.addBindValue(name);
        query.addBindValue(sex);
        query.addBindValue(dob);
        query.addBindValue(height);
        query.addBindValue(weight);
        query.addBindValue(mobile);
        query.addBindValue(age);
        query.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));
    }

    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("保存失败"),
                              QStringLiteral("数据库写入失败：%1").arg(query.lastError().text()));
        return;
    }

    m_pendingStatus = QStringLiteral("已%1患者：%2（%3）").arg(
        m_editingExisting ? QStringLiteral("更新") : QStringLiteral("新增"), name, idCard);
    m_patientModel->select();
    showPatientList();
}

void MasteView::filterPatients()
{
    const QString keyword = m_searchEdit->text().trimmed();
    if (keyword.isEmpty()) {
        m_patientModel->setFilter(QString());
    } else {
        // 用 instr 做包含匹配，避免 % _ 被当成 LIKE 通配符；单引号转义防止 SQL 注入。
        QString escaped = keyword;
        escaped.replace(QLatin1Char('\''), QLatin1String("''"));
        m_patientModel->setFilter(
            QStringLiteral("instr(NAME, '%1') > 0 OR instr(ID_CARD, '%1') > 0 OR instr(MOBILEPHONE, '%1') > 0")
                .arg(escaped));
    }
    m_patientModel->select();
    updateEmptyState();
    setListStatus(QStringLiteral("查询「%1」：%2 条记录").arg(keyword).arg(m_patientModel->rowCount()));
}

void MasteView::deletePatient()
{
    const QModelIndexList selected = m_patientView->selectionModel()->selectedRows();
    if (selected.isEmpty())
        return;

    const QSqlRecord record = m_patientModel->record(selected.first().row());
    const QString id = record.value(QStringLiteral("ID")).toString();
    const QString name = record.value(QStringLiteral("NAME")).toString();

    const auto answer = QMessageBox::question(
        this, QStringLiteral("确认删除"),
        QStringLiteral("确定要删除患者「%1」吗？此操作不可撤销。").arg(name),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    if (!DbManager::instance().isOpen()) {
        QString dbError;
        if (!DbManager::instance().open(&dbError)) {
            QMessageBox::critical(this, QStringLiteral("数据库错误"), dbError);
            return;
        }
    }

    QSqlQuery query(DbManager::instance().database());
    query.prepare(QStringLiteral("DELETE FROM Patient WHERE ID = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"),
                              QStringLiteral("数据库删除失败：%1").arg(query.lastError().text()));
        return;
    }

    m_patientModel->select();
    updateEmptyState();
    setListStatus(QStringLiteral("已删除患者：%1，当前共 %2 条记录")
                      .arg(name).arg(m_patientModel->rowCount()));
}
