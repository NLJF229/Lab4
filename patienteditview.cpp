#include "patienteditview.h"
#include "idatabase.h"

#include <QComboBox>
#include <QDataWidgetMapper>
#include <QDateEdit>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QSqlTableModel>
#include <QVBoxLayout>

PatientEditView::PatientEditView(int rowNumber, QWidget *parent)
    : QWidget(parent)
    , m_rowNumber(rowNumber)
{
    setWindowTitle(QStringLiteral("编辑患者信息"));

    IDatabase &db = IDatabase::getInstance();
    db.initPatientModel();

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    m_idEdit = new QLineEdit(this);
    m_idEdit->setReadOnly(true); // 视频坑：不能 setEnabled(false)，否则映射不回写
    m_nameEdit = new QLineEdit(this);
    m_idCardEdit = new QLineEdit(this);
    m_mobileEdit = new QLineEdit(this);

    m_sexCombo = new QComboBox(this);
    // 让 item 顺序与数据库 SEX 值一致：0=未填写 1=男 2=女，便于 mapper 映射 currentIndex
    m_sexCombo->addItem(QStringLiteral("未填写"), 0);
    m_sexCombo->addItem(QStringLiteral("男"), 1);
    m_sexCombo->addItem(QStringLiteral("女"), 2);

    m_dobEdit = new QDateEdit(this);
    m_dobEdit->setCalendarPopup(true);
    m_dobEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_dobEdit->setMinimumDate(QDate(1900, 1, 1));
    m_dobEdit->setMaximumDate(QDate::currentDate());

    m_heightSpin = new QDoubleSpinBox(this);
    m_heightSpin->setRange(0, 300);
    m_heightSpin->setDecimals(1);
    m_weightSpin = new QDoubleSpinBox(this);
    m_weightSpin->setRange(0, 500);
    m_weightSpin->setDecimals(1);
    m_ageSpin = new QSpinBox(this);
    m_ageSpin->setRange(0, 150);

    m_createdLabel = new QLabel(this);

    form->addRow(QStringLiteral("编号（UUID）"), m_idEdit);
    form->addRow(QStringLiteral("姓名 *"), m_nameEdit);
    form->addRow(QStringLiteral("身份证号 *"), m_idCardEdit);
    form->addRow(QStringLiteral("性别"), m_sexCombo);
    form->addRow(QStringLiteral("出生日期"), m_dobEdit);
    form->addRow(QStringLiteral("身高(cm)"), m_heightSpin);
    form->addRow(QStringLiteral("体重(kg)"), m_weightSpin);
    form->addRow(QStringLiteral("手机号"), m_mobileEdit);
    form->addRow(QStringLiteral("年龄"), m_ageSpin);
    form->addRow(QStringLiteral("创建时间"), m_createdLabel);

    auto *buttons = new QHBoxLayout();
    auto *btSave = new QPushButton(QStringLiteral("保存"), this);
    auto *btCancel = new QPushButton(QStringLiteral("取消"), this);
    btSave->setDefault(true);
    buttons->addStretch(1);
    buttons->addWidget(btSave);
    buttons->addWidget(btCancel);

    layout->addLayout(form);
    layout->addStretch(1);
    layout->addLayout(buttons);

    // 视频 core：QDataWidgetMapper 映射控件 ↔ 模型字段
    m_mapper = new QDataWidgetMapper(this);
    m_mapper->setModel(db.patientTableModel);
    m_mapper->setSubmitPolicy(QDataWidgetMapper::ManualSubmit); // 保存时统一 submit，配合必填校验
    // 列号以数据库 Patient 表实际顺序为准：
    // 0 ID, 1 ID_CARD, 2 NAME, 3 SEX, 4 DOB, 5 HEIGHT, 6 WEIGHT, 7 MOBILEPHONE, 8 AGE, 9 CREATEDTIMESTAMP
    m_mapper->addMapping(m_idEdit, 0);
    m_mapper->addMapping(m_idCardEdit, 1);
    m_mapper->addMapping(m_nameEdit, 2);
    m_mapper->addMapping(m_sexCombo, 3, "currentIndex");
    m_mapper->addMapping(m_dobEdit, 4, "date");
    m_mapper->addMapping(m_heightSpin, 5, "value");
    m_mapper->addMapping(m_weightSpin, 6, "value");
    m_mapper->addMapping(m_mobileEdit, 7);
    m_mapper->addMapping(m_ageSpin, 8, "value");
    // CREATEDTIMESTAMP 用只读 QLabel 显示，不走 mapper（避免回写覆盖自动生成的时间）
    m_mapper->setCurrentIndex(m_rowNumber); // ★ 行号在这里真正生效
    m_createdLabel->setText(db.patientTableModel->index(m_rowNumber, 9).data().toString());

    connect(btSave, &QPushButton::clicked, this, &PatientEditView::onSave);
    connect(btCancel, &QPushButton::clicked, this, &PatientEditView::onCancel);
}

PatientEditView::~PatientEditView() = default;

bool PatientEditView::validateForm()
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
    return true;
}

void PatientEditView::onSave()
{
    if (!validateForm())
        return;
    // 把控件内容写回模型，再 submit 到数据库
    m_mapper->submit();
    IDatabase::getInstance().submitPatientEdit();
    IDatabase::getInstance().logAction(
        QStringLiteral("保存患者：%1").arg(m_nameEdit->text().trimmed()));
    emit goPreviousView();
}

void PatientEditView::onCancel()
{
    // 视频：取消用 revert 撤销模型里未提交的改动
    IDatabase::getInstance().revertPatientEdit();
    emit goPreviousView();
}
