#include "departmentview.h"
#include "dbmanager.h"

#include <QHeaderView>
#include <QLabel>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>

DepartmentView::DepartmentView(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("科室管理"));

    auto *layout = new QVBoxLayout(this);
    auto *hint = new QLabel(QStringLiteral("科室列表（Department）"), this);
    hint->setStyleSheet(QStringLiteral("font-size: 16px; font-weight: bold;"));

    m_model = new QSqlTableModel(this, DbManager::instance().database());
    m_model->setTable(QStringLiteral("Department"));
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("编号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("科室名称"));
    m_model->select();

    m_view = new QTableView(this);
    m_view->setModel(m_model);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setAlternatingRowColors(true);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->verticalHeader()->setVisible(false);

    layout->addWidget(hint);
    layout->addWidget(m_view);
}

DepartmentView::~DepartmentView() = default;
