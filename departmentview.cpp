#include "departmentview.h"
#include "dbmanager.h"
#include "idatabase.h"

#include <QAbstractItemView>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QModelIndex>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlTableModel>
#include <QTableView>
#include <QUuid>
#include <QVBoxLayout>

DepartmentView::DepartmentView(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("科室管理"));

    QString dbError;
    if (!DbManager::instance().isOpen() && !DbManager::instance().open(&dbError)) {
        QMessageBox::critical(this, QStringLiteral("数据库错误"), dbError);
    }

    auto *layout = new QVBoxLayout(this);

    // 工具栏：查询 / 重置 / 添加 / 编辑 / 删除，与患者管理保持一致
    auto *toolbar = new QHBoxLayout();
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(QStringLiteral("科室名称 / 科室编号"));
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

    m_model = new QSqlTableModel(this, DbManager::instance().database());
    m_model->setTable(QStringLiteral("Department"));
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("科室编号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("科室名称"));
    m_model->setSort(1, Qt::AscendingOrder);
    m_model->select();

    m_view = new QTableView(this);
    m_view->setModel(m_model);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setAlternatingRowColors(true);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->verticalHeader()->setVisible(false);

    m_emptyLabel = new QLabel(QStringLiteral("没有找到符合条件的科室记录"), this);
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setStyleSheet(QStringLiteral("color: #888; font-size: 16px;"));
    m_emptyLabel->hide();
    m_statusLabel = new QLabel(this);

    layout->addLayout(toolbar);
    layout->addWidget(m_view);
    layout->addWidget(m_emptyLabel);
    layout->addWidget(m_statusLabel);

    connect(btSearch, &QPushButton::clicked, this, &DepartmentView::onSearch);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &DepartmentView::onSearch);
    connect(btReset, &QPushButton::clicked, this, &DepartmentView::onReset);
    connect(btAdd, &QPushButton::clicked, this, &DepartmentView::onAdd);
    connect(m_editButton, &QPushButton::clicked, this, &DepartmentView::onEdit);
    connect(m_deleteButton, &QPushButton::clicked, this, &DepartmentView::onDelete);
    connect(m_view, &QTableView::doubleClicked, this, &DepartmentView::onEdit);
    connect(m_view->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &DepartmentView::onSelectionChanged);

    refreshStatus();
}

DepartmentView::~DepartmentView() = default;

void DepartmentView::refreshModel()
{
    m_model->select();
    refreshStatus();
}

void DepartmentView::refreshStatus()
{
    const int rows = m_model->rowCount();
    m_emptyLabel->setVisible(rows == 0);
    m_statusLabel->setText(QStringLiteral("共 %1 条记录").arg(rows));
}

void DepartmentView::onSelectionChanged()
{
    const bool hasSelection = !m_view->selectionModel()->selectedRows().isEmpty();
    m_editButton->setEnabled(hasSelection);
    m_deleteButton->setEnabled(hasSelection);
}

void DepartmentView::onSearch()
{
    const QString keyword = m_searchEdit->text().trimmed();
    if (keyword.isEmpty()) {
        m_model->setFilter(QString());
    } else {
        QString escaped = keyword;
        escaped.replace(QLatin1Char('\''), QLatin1String("''"));
        m_model->setFilter(QStringLiteral("instr(ID, '%1') > 0 OR instr(NAME, '%1') > 0")
                               .arg(escaped));
    }
    m_model->select();
    refreshStatus();
    m_statusLabel->setText(QStringLiteral("查询「%1」：%2 条记录")
                               .arg(keyword)
                               .arg(m_model->rowCount()));
}

void DepartmentView::onReset()
{
    m_searchEdit->clear();
    m_model->setFilter(QString());
    refreshModel();
}

void DepartmentView::onAdd()
{
    bool ok = false;
    const QString name = QInputDialog::getText(
        this, QStringLiteral("新增科室"), QStringLiteral("科室名称："),
        QLineEdit::Normal, QString(), &ok);
    if (!ok)
        return;

    const QString trimmedName = name.trimmed();
    if (trimmedName.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("输入不完整"), QStringLiteral("请填写科室名称。"));
        return;
    }

    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    QSqlQuery query(DbManager::instance().database());
    query.prepare(QStringLiteral("INSERT INTO Department (ID, NAME) VALUES (?, ?)"));
    query.addBindValue(id);
    query.addBindValue(trimmedName);

    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("新增失败"), query.lastError().text());
        return;
    }

    IDatabase::getInstance().logAction(QStringLiteral("新增科室：%1").arg(trimmedName));
    refreshModel();
}

void DepartmentView::onEdit()
{
    const QModelIndexList selected = m_view->selectionModel()->selectedRows();
    if (selected.isEmpty())
        return;

    const int row = selected.first().row();
    const QString id = m_model->index(row, 0).data(Qt::EditRole).toString();
    const QString oldName = m_model->index(row, 1).data(Qt::DisplayRole).toString();

    bool ok = false;
    const QString name = QInputDialog::getText(
        this, QStringLiteral("编辑科室"), QStringLiteral("科室名称："),
        QLineEdit::Normal, oldName, &ok);
    if (!ok)
        return;

    const QString trimmedName = name.trimmed();
    if (trimmedName.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("输入不完整"), QStringLiteral("请填写科室名称。"));
        return;
    }

    QSqlQuery query(DbManager::instance().database());
    query.prepare(QStringLiteral("UPDATE Department SET NAME = ? WHERE ID = ?"));
    query.addBindValue(trimmedName);
    query.addBindValue(id);

    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("保存失败"), query.lastError().text());
        return;
    }

    IDatabase::getInstance().logAction(
        QStringLiteral("编辑科室：%1 -> %2").arg(oldName, trimmedName));
    refreshModel();
}

int DepartmentView::doctorCountOfDepartment(const QString &departmentId) const
{
    QSqlQuery query(DbManager::instance().database());
    query.prepare(QStringLiteral("SELECT COUNT(*) FROM Doctor WHERE DEPARTMENT_ID = ?"));
    query.addBindValue(departmentId);
    if (!query.exec() || !query.next())
        return -1;
    return query.value(0).toInt();
}

void DepartmentView::onDelete()
{
    const QModelIndexList selected = m_view->selectionModel()->selectedRows();
    if (selected.isEmpty())
        return;

    const int row = selected.first().row();
    const QString id = m_model->index(row, 0).data(Qt::EditRole).toString();
    const QString name = m_model->index(row, 1).data(Qt::DisplayRole).toString();

    const int doctorCount = doctorCountOfDepartment(id);
    if (doctorCount > 0) {
        QMessageBox::warning(
            this, QStringLiteral("无法删除"),
            QStringLiteral("科室「%1」下仍有 %2 名医生，请先修改医生的所属科室。")
                .arg(name)
                .arg(doctorCount));
        return;
    }
    if (doctorCount < 0) {
        QMessageBox::critical(this, QStringLiteral("删除失败"), QStringLiteral("无法检查科室引用情况。"));
        return;
    }

    const auto answer = QMessageBox::question(
        this, QStringLiteral("确认删除"),
        QStringLiteral("确定要删除科室「%1」吗？此操作不可撤销。").arg(name),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QSqlQuery query(DbManager::instance().database());
    query.prepare(QStringLiteral("DELETE FROM Department WHERE ID = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"), query.lastError().text());
        return;
    }

    IDatabase::getInstance().logAction(QStringLiteral("删除科室：%1").arg(name));
    refreshModel();
}
