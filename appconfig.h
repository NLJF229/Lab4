#ifndef APPCONFIG_H
#define APPCONFIG_H

#include <QString>

// 实验要求界面上要显示开发者信息；把下面两个常量改成自己的学号和姓名即可。
namespace AppConfig {
inline const QString kStudentId = QStringLiteral("2024414290225");
inline const QString kStudentName = QStringLiteral("卢境锋");

enum PageIndex {
    HomePage = 0,
    PatientListPage = 1,
    PatientEditPage = 2
};
} // namespace AppConfig

#endif // APPCONFIG_H
