#include "patientview.h"
#include "idatabase.h"

#include <QAbstractItemView>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>

PatientView::PatientView(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("患者管理"));

    IDatabase &db = IDatabase::getInstance();
    db.initPatientModel();

    auto *layout = new QVBoxLayout(this);

    // 工具栏：查询 / 重置 / 添加 / 编辑 / 删除
    auto *toolbar = new QHBoxLayout();
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(QStringLiteral("姓名 / 身份证号 / 手机号"));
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

    // 视频：把单例里的模型 / 选择模型绑定到视图
    m_view = new QTableView(this);
    m_view->setModel(db.patientTableModel);
    m_view->setSelectionModel(db.patientSelectionModel);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setAlternatingRowColors(true);
    m_view->verticalHeader()->setVisible(false);
    m_view->horizontalHeader()->setStretchLastSection(true);

    m_emptyLabel = new QLabel(QStringLiteral("没有找到符合条件的患者记录"), this);
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setStyleSheet(QStringLiteral("color: #888; font-size: 16px;"));
    m_emptyLabel->hide();
    m_statusLabel = new QLabel(this);

    layout->addLayout(toolbar);
    layout->addWidget(m_view);
    layout->addWidget(m_emptyLabel);
    layout->addWidget(m_statusLabel);

    connect(btSearch, &QPushButton::clicked, this, &PatientView::onSearch);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &PatientView::onSearch);
    connect(btReset, &QPushButton::clicked, this, &PatientView::onReset);
    connect(btAdd, &QPushButton::clicked, this, &PatientView::onAdd);
    connect(m_editButton, &QPushButton::clicked, this, &PatientView::onEdit);
    connect(m_deleteButton, &QPushButton::clicked, this, &PatientView::onDelete);
    connect(m_view, &QTableView::doubleClicked, this, &PatientView::onEdit);
    connect(db.patientSelectionModel, &QItemSelectionModel::selectionChanged,
            this, &PatientView::onSelectionChanged);

    refreshStatus();
}

PatientView::~PatientView() = default;

void PatientView::refreshStatus()
{
    const int rows = IDatabase::getInstance().patientTableModel->rowCount();
    m_emptyLabel->setVisible(rows == 0);
    m_statusLabel->setText(QStringLiteral("共 %1 条记录").arg(rows));
}

void PatientView::onSelectionChanged()
{
    const bool has = !m_view->selectionModel()->selectedRows().isEmpty();
    m_editButton->setEnabled(has);
    m_deleteButton->setEnabled(has);
}

void PatientView::onSearch()
{
    const QString keyword = m_searchEdit->text().trimmed();
    if (keyword.isEmpty()) {
        IDatabase::getInstance().clearPatientFilter();
    } else {
        // 用 instr 做包含匹配，避免 LIKE 通配符；转义单引号防止注入
        QString escaped = keyword;
        escaped.replace(QLatin1Char('\''), QLatin1String("''"));
        IDatabase::getInstance().searchPatient(
            QStringLiteral("instr(NAME, '%1') > 0 OR instr(ID_CARD, '%1') > 0 OR instr(MOBILEPHONE, '%1') > 0")
                .arg(escaped));
    }
    refreshStatus();
    m_statusLabel->setText(QStringLiteral("查询「%1」：%2 条记录")
                               .arg(keyword)
                               .arg(IDatabase::getInstance().patientTableModel->rowCount()));
}

void PatientView::onReset()
{
    m_searchEdit->clear();
    IDatabase::getInstance().clearPatientFilter();
    refreshStatus();
}

void PatientView::onAdd()
{
    // 视频：先 addNewPatient 追加记录并生成 UUID/创建时间，再发信号带行号跳编辑页
    int row = IDatabase::getInstance().addNewPatient();
    if (row < 0) {
        QMessageBox::critical(this, QStringLiteral("错误"), QStringLiteral("无法新增患者记录。"));
        return;
    }
    emit goPatientEditView(row);
}

void PatientView::onEdit()
{
    const QModelIndexList selected = m_view->selectionModel()->selectedRows();
    if (selected.isEmpty())
        return;
    emit goPatientEditView(selected.first().row());
}

void PatientView::onDelete()
{
    const QModelIndexList selected = m_view->selectionModel()->selectedRows();
    if (selected.isEmpty())
        return;

    IDatabase &db = IDatabase::getInstance();
    const QSqlRecord rec = db.patientTableModel->record(selected.first().row());
    const QString name = rec.value(QStringLiteral("NAME")).toString();

    const auto answer = QMessageBox::question(
        this, QStringLiteral("确认删除"),
        QStringLiteral("确定要删除患者「%1」吗？此操作不可撤销。").arg(name),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    db.deleteCurrentPatient(selected.first());
    db.logAction(QStringLiteral("删除患者：%1").arg(name));
    refreshStatus();
}
