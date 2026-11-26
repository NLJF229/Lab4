#include "masteview.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MasteView w;
    w.show();
    return QApplication::exec();
}
