#include "masteview.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // 视频架构：只有一个主窗口 MasteView，登录/欢迎等页面都在它的栈里切换。
    MasteView mainWindow;
    mainWindow.show();
    return app.exec();
}
