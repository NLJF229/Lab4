#ifndef MASTEVIEW_H
#define MASTEVIEW_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui {
class MasteView;
}
QT_END_NAMESPACE

class MasteView : public QWidget
{
    Q_OBJECT

public:
    explicit MasteView(QWidget *parent = nullptr);
    ~MasteView() override;

private:
    Ui::MasteView *ui;
};
#endif // MASTEVIEW_H
