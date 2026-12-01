# Lab4 - 诊疗管理系统（实验三）

按教学视频完整实现的 Qt 6 + SQLite 诊疗系统。架构与视频一致：`IDatabase` 单例共享数据模型、6 个独立页面类、`QStackedWidget` 栈式切页、`QDataWidgetMapper` 字段映射。

## 环境

- Qt 6.11.2 (MinGW 64-bit)
- SQLite 数据库：`../Lab4.db`（程序从运行目录向上自动查找）

## 构建与运行

用 Qt Creator 打开 `Lab4.pro` 直接构建运行；或命令行：

```bash
qmake Lab4.pro
mingw32-make -j4
```

数据库测试账号：`admin` / `123456`（以 `User` 表实际内容为准）。

## 架构（对齐视频）

| 类 | 对应视频 | 说明 |
|---|---|---|
| `MasteView` | 主窗口 | `QStackedWidget` 当栈：`goXXXView()` 压栈、`goPreviousView()` 弹出并 `delete`；`currentChanged` 控制返回/注销按钮显隐；无边框窗口 |
| `LoginView` | 登录页 | 登录 + 注册按钮，底部显示开发者学号/姓名，登录成功发 `loginSuccess` |
| `WelcomeView` | 欢迎页 | 科室管理 / 医生管理 / 患者管理三个按钮 |
| `DepartmentView` / `DoctorView` | 科室/医生管理 | `QSqlTableModel` 展示 Department / Doctor 表 |
| `PatientView` | 患者列表 | 绑定单例共享的 model/selectionModel，查询/添加/删除/编辑，发 `goPatientEditView(row)` |
| `PatientEditView` | 患者编辑 | `QDataWidgetMapper` 映射控件↔字段，按行号 `setCurrentIndex`，保存 submit / 取消 revert |
| `IDatabase` | 数据单例 | 集中管理 `patientTableModel` / `patientSelectionModel`，新增时自动生成 UUID 与创建时间，操作写 History |
| `DbManager` | 连接单例 | SQLite 连接、向上查找数据库路径、开启外键 |

页面切换链路：登录 → 压入欢迎页 → 压入业务页 → 压入编辑页 → 逐级 `goPreviousView()` 出栈销毁。

## 已实现功能

- 登录：空输入 / 错误凭据 / 数据库错误分别提示；登录写 History
- 栈式页面切换：登录/欢迎/科室/医生/患者列表/患者编辑，返回与注销按页面标题显隐
- 患者列表：`QSqlTableModel` + `QTableView`，按行选择、隔行配色、禁止表格内直接编辑
- 查询：姓名 / 身份证号 / 手机号包含匹配，空结果显示提示
- 新增：模型末尾插行 + 自动生成 UUID 与创建时间（`QUuid` / `QDateTime`）
- 编辑：`QDataWidgetMapper` 映射字段，必填校验，保存/取消
- 删除：二次确认，`removeRow` + `submitAll` 真正写库
- 操作记录：登录、保存/删除患者写入 History 表

开发者学号/姓名在 `appconfig.h` 的 `kStudentId` / `kStudentName` 修改（当前为占位符，登录页底部显示）。

## 自检

数据一致性自检（`tests/selftest.pro`）：覆盖登录、增、查、改、删、无结果查询、外键完整性，14 项全 PASS，明细写入 `selftest_report.txt`。

UI 栈式切换自检（`tests/uitest.pro`）：无界面触发登录与各页面信号，验证栈深度、页面标题与逐级出栈，14 项全 PASS，明细写入 `uitest_report.txt`。

```bash
cd tests
mkdir build && cd build && qmake ../selftest.pro && mingw32-make -j4 && ./release/selftest.exe
cd .. && mkdir ui_build2 && cd ui_build2 && qmake ../uitest.pro && mingw32-make -j4 && QT_QPA_PLATFORM=offscreen ./release/uitest.exe
```

## 在 Qt Creator 中提交并推送

Git 视图勾选改动 → 填写提交说明 → 提交 → Push（`Ctrl+Y`，远端 `origin` / 分支 `main`）。

## 版本更迭

- `1056de3` 初始提交
- `c10787d` 登录与主窗口 UI 初步设计
- `b63d643` 核心功能（数据库/登录/患者 CRUD）
- `74af0e4` 自检与说明
- `d2ca310` Qt Creator 推送说明
- `f8251e3` UI 联动自检
- 本次：按视频完整重构为 6 页面栈式架构 + IDatabase 单例 + QDataWidgetMapper
