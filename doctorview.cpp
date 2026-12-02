#include "doctorview.h"
#include "dbmanager.h"
#include "idatabase.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QDebug>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QModelIndex>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRelation>
#include <QSqlRelationalTableModel>
#include <QTableView>
#include <QVBoxLayout>

DoctorView::DoctorView(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("医生管理"));

    QString dbError;
    if (!DbManager::instance().isOpen() && !DbManager::instance().open(&dbError)) {
        QMessageBox::critical(this, QStringLiteral("数据库错误"), dbError);
    }

    auto *layout = new QVBoxLayout(this);

    // 工具栏：查询 / 重置 / 添加 / 编辑 / 删除，与患者管理保持一致
    auto *toolbar = new QHBoxLayout();
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(QStringLiteral("姓名 / 工号 / 科室"));
    m_searchEdit->setMinimumWidth(220);
    auto *btSearch = new QPushButton(QStringLiteral("查询"), this);
    auto *btReset = new QPushButton(QStringLiteral("重置"), this);
    auto *btAdd = new QPushButton(QStringLiteral("添加"), this);
    m_editButton = new QPushButton(QStringLiteral("编辑"), this);
    m_deleteButton = new QPushButton(QStringLiteral("删除"), this);
    m_editButton->setEnabled(false);
    m_deleteButton->setEnabled(false);

    toolbar->addWidget(new QLabel(QStringLiteral("查询："), this));
    toolbar->addWidget(m_searchEdit);
    toolbar->addWidget(btSearch);
    toolbar->addWidget(btReset);
    toolbar->addStretch(1);
    toolbar->addWidget(btAdd);
    toolbar->addWidget(m_editButton);
    toolbar->addWidget(m_deleteButton);

    // 用关系模型把 DEPARTMENT_ID 显示为科室名称，但仍保留外键关系
    m_model = new QSqlRelationalTableModel(this, DbManager::instance().database());
    m_model->setTable(QStringLiteral("Doctor"));
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("医生编号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("工号"));
    m_model->setHeaderData(2, Qt::Horizontal, QStringLiteral("姓名"));
    m_model->setHeaderData(3, Qt::Horizontal, QStringLiteral("所属科室"));
    m_model->setRelation(3, QSqlRelation(QStringLiteral("Department"),
                                         QStringLiteral("ID"),
                                         QStringLiteral("NAME")));
    m_model->setSort(2, Qt::AscendingOrder);
    if (!m_model->select()) {
        qWarning() << "DoctorView select failed:" << m_model->lastError().text();
    }

    m_view = new QTableView(this);
    m_view->setModel(m_model);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setAlternatingRowColors(true);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->verticalHeader()->setVisible(false);

    m_emptyLabel = new QLabel(QStringLiteral("没有找到符合条件的医生记录"), this);
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setStyleSheet(QStringLiteral("color: #888; font-size: 16px;"));
    m_emptyLabel->hide();
    m_statusLabel = new QLabel(this);

    layout->addLayout(toolbar);
    layout->addWidget(m_view);
    layout->addWidget(m_emptyLabel);
    layout->addWidget(m_statusLabel);

    connect(btSearch, &QPushButton::clicked, this, &DoctorView::onSearch);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &DoctorView::onSearch);
    connect(btReset, &QPushButton::clicked, this, &DoctorView::onReset);
    connect(btAdd, &QPushButton::clicked, this, &DoctorView::onAdd);
    connect(m_editButton, &QPushButton::clicked, this, &DoctorView::onEdit);
    connect(m_deleteButton, &QPushButton::clicked, this, &DoctorView::onDelete);
    connect(m_view, &QTableView::doubleClicked, this, &DoctorView::onEdit);
    connect(m_view->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &DoctorView::onSelectionChanged);

    refreshStatus();
}

DoctorView::~DoctorView() = default;

void DoctorView::refreshModel()
{
    m_model->select();
    refreshStatus();
}

void DoctorView::refreshStatus()
{
    const int rows = m_model->rowCount();
    m_emptyLabel->setVisible(rows == 0);
    m_statusLabel->setText(QStringLiteral("共 %1 条记录").arg(rows));
}

void DoctorView::onSelectionChanged()
{
    const bool hasSelection = !m_view->selectionModel()->selectedRows().isEmpty();
    m_editButton->setEnabled(hasSelection);
    m_deleteButton->setEnabled(hasSelection);
}

void DoctorView::onSearch()
{
    const QString keyword = m_searchEdit->text().trimmed();
    if (keyword.isEmpty()) {
        m_model->setFilter(QString());
    } else {
        QString escaped = keyword;
        escaped.replace(QLatin1Char('\''), QLatin1String("''"));
        // 通过子查询同时匹配医生字段和关联后的科室名称
        m_model->setFilter(
            QStringLiteral("Doctor.ID IN (SELECT d.ID FROM Doctor d "
                           "LEFT JOIN Department p ON d.DEPARTMENT_ID = p.ID "
                           "WHERE instr(d.EMPLOYEENO, '%1') > 0 "
                           "OR instr(d.NAME, '%1') > 0 "
                           "OR instr(p.NAME, '%1') > 0)")
                .arg(escaped));
    }
    m_model->select();
    refreshStatus();
    m_statusLabel->setText(QStringLiteral("查询「%1」：%2 条记录")
                               .arg(keyword)
                               .arg(m_model->rowCount()));
}

void DoctorView::onReset()
{
    m_searchEdit->clear();
    m_model->setFilter(QString());
    refreshModel();
}

bool DoctorView::populateDepartmentCombo(QComboBox *combo, const QString &currentDepartmentId)
{
    combo->clear();

    QSqlQuery query(DbManager::instance().database());
    if (!query.exec(QStringLiteral("SELECT ID, NAME FROM Department ORDER BY NAME"))) {
        QMessageBox::critical(this,
                              QStringLiteral("读取科室失败"),
                              query.lastError().text());
        return false;
    }

    while (query.next()) {
        combo->addItem(query.value(1).toString(), query.value(0).toString());
    }

    if (combo->count() == 0) {
        QMessageBox::warning(this,
                             QStringLiteral("无法编辑医生"),
                             QStringLiteral("请先在科室管理中添加至少一个科室。"));
        return false;
    }

    if (!currentDepartmentId.isEmpty()) {
        const int index = combo->findData(currentDepartmentId);
        if (index >= 0)
            combo->setCurrentIndex(index);
    }
    return true;
}

QString DoctorView::departmentIdOfDoctor(const QString &doctorId)
{
    QSqlQuery query(DbManager::instance().database());
    query.prepare(QStringLiteral("SELECT DEPARTMENT_ID FROM Doctor WHERE ID = ?"));
    query.addBindValue(doctorId);
    if (!query.exec() || !query.next())
        return QString();
    return query.value(0).toString();
}

QString DoctorView::generateUniqueDoctorId()
{
    QSqlQuery query(DbManager::instance().database());

    for (int attempt = 0; attempt < 1000; ++attempt) {
        const int suffix = QRandomGenerator::global()->bounded(1000);
        const QString candidate = QStringLiteral("D%1")
                                      .arg(suffix, 3, 10, QLatin1Char('0'));

        query.prepare(QStringLiteral("SELECT COUNT(*) FROM Doctor WHERE ID = ?"));
        query.addBindValue(candidate);
        if (!query.exec())
            return QString();
        query.next();
        if (query.value(0).toInt() == 0)
            return candidate;
    }
    return QString();
}

bool DoctorView::showDoctorDialog(const QString &title,
                                  const QString &employeeNo,
                                  const QString &name,
                                  const QString &departmentId,
                                  QString *outEmployeeNo,
                                  QString *outName,
                                  QString *outDepartmentId)
{
    QDialog dialog(this);
    dialog.setWindowTitle(title);

    auto *form = new QFormLayout(&dialog);
    auto *employeeEdit = new QLineEdit(employeeNo, &dialog);
    auto *nameEdit = new QLineEdit(name, &dialog);
    auto *departmentCombo = new QComboBox(&dialog);

    if (!populateDepartmentCombo(departmentCombo, departmentId))
        return false;

    form->addRow(QStringLiteral("工号 *"), employeeEdit);
    form->addRow(QStringLiteral("姓名 *"), nameEdit);
    form->addRow(QStringLiteral("所属科室 *"), departmentCombo);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    form->addRow(buttons);

    if (dialog.exec() != QDialog::Accepted)
        return false;

    const QString trimmedEmployeeNo = employeeEdit->text().trimmed();
    const QString trimmedName = nameEdit->text().trimmed();
    if (trimmedEmployeeNo.isEmpty() || trimmedName.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("输入不完整"), QStringLiteral("请填写工号和姓名。"));
        return false;
    }

    const QString selectedDepartmentId = departmentCombo->currentData().toString();
    if (selectedDepartmentId.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("输入不完整"), QStringLiteral("请选择所属科室。"));
        return false;
    }

    *outEmployeeNo = trimmedEmployeeNo;
    *outName = trimmedName;
    *outDepartmentId = selectedDepartmentId;
    return true;
}

void DoctorView::onAdd()
{
    QString employeeNo;
    QString name;
    QString departmentId;
    if (!showDoctorDialog(QStringLiteral("新增医生"), QString(), QString(), QString(),
                          &employeeNo, &name, &departmentId))
        return;

    const QString id = generateUniqueDoctorId();
    if (id.isEmpty()) {
        QMessageBox::critical(
            this, QStringLiteral("新增失败"),
            QStringLiteral("无法生成唯一的医生编号，D000-D999 可能已经用完。"));
        return;
    }

    QSqlQuery query(DbManager::instance().database());
    query.prepare(QStringLiteral(
        "INSERT INTO Doctor (ID, EMPLOYEENO, NAME, DEPARTMENT_ID) VALUES (?, ?, ?, ?)"));
    query.addBindValue(id);
    query.addBindValue(employeeNo);
    query.addBindValue(name);
    query.addBindValue(departmentId);

    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("新增失败"), query.lastError().text());
        return;
    }

    IDatabase::getInstance().logAction(QStringLiteral("新增医生：%1").arg(name));
    refreshModel();
}

void DoctorView::onEdit()
{
    const QModelIndexList selected = m_view->selectionModel()->selectedRows();
    if (selected.isEmpty())
        return;

    const int row = selected.first().row();
    const QString id = m_model->index(row, 0).data(Qt::EditRole).toString();
    const QString oldEmployeeNo = m_model->index(row, 1).data(Qt::DisplayRole).toString();
    const QString oldName = m_model->index(row, 2).data(Qt::DisplayRole).toString();
    const QString oldDepartmentId = departmentIdOfDoctor(id);

    QString employeeNo;
    QString name;
    QString departmentId;
    if (!showDoctorDialog(QStringLiteral("编辑医生"), oldEmployeeNo, oldName, oldDepartmentId,
                          &employeeNo, &name, &departmentId))
        return;

    QSqlQuery query(DbManager::instance().database());
    query.prepare(QStringLiteral(
        "UPDATE Doctor SET EMPLOYEENO = ?, NAME = ?, DEPARTMENT_ID = ? WHERE ID = ?"));
    query.addBindValue(employeeNo);
    query.addBindValue(name);
    query.addBindValue(departmentId);
    query.addBindValue(id);

    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("保存失败"), query.lastError().text());
        return;
    }

    IDatabase::getInstance().logAction(
        QStringLiteral("编辑医生：%1 -> %2").arg(oldName, name));
    refreshModel();
}

void DoctorView::onDelete()
{
    const QModelIndexList selected = m_view->selectionModel()->selectedRows();
    if (selected.isEmpty())
        return;

    const int row = selected.first().row();
    const QString id = m_model->index(row, 0).data(Qt::EditRole).toString();
    const QString name = m_model->index(row, 2).data(Qt::DisplayRole).toString();

    const auto answer = QMessageBox::question(
        this, QStringLiteral("确认删除"),
        QStringLiteral("确定要删除医生「%1」吗？此操作不可撤销。").arg(name),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QSqlQuery query(DbManager::instance().database());
    query.prepare(QStringLiteral("DELETE FROM Doctor WHERE ID = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"), query.lastError().text());
        return;
    }

    IDatabase::getInstance().logAction(QStringLiteral("删除医生：%1").arg(name));
    refreshModel();
}
