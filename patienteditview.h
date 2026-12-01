#ifndef PATIENTEDITVIEW_H
#define PATIENTEDITVIEW_H

#include <QWidget>

class QDataWidgetMapper;
class QLineEdit;
class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QSpinBox;
class QLabel;

// 患者编辑页（视频 PatientEditView）：
// 用 QDataWidgetMapper 把控件映射到共享模型的字段，构造时按传入行号 setCurrentIndex。
// 保存 -> submit；取消 -> revert；两者都发 goPreviousView() 由 MasteView 出栈返回。
class PatientEditView : public QWidget
{
    Q_OBJECT

public:
    explicit PatientEditView(int rowNumber, QWidget *parent = nullptr);
    ~PatientEditView() override;

signals:
    void goPreviousView();

private slots:
    void onSave();
    void onCancel();

private:
    bool validateForm();

    int m_rowNumber;
    QDataWidgetMapper *m_mapper = nullptr;

    QLineEdit *m_idEdit = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QLineEdit *m_idCardEdit = nullptr;
    QComboBox *m_sexCombo = nullptr;
    QDateEdit *m_dobEdit = nullptr;
    QDoubleSpinBox *m_heightSpin = nullptr;
    QDoubleSpinBox *m_weightSpin = nullptr;
    QLineEdit *m_mobileEdit = nullptr;
    QSpinBox *m_ageSpin = nullptr;
    QLabel *m_createdLabel = nullptr;
};

#endif // PATIENTEDITVIEW_H
