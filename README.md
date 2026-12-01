# Lab4 - 诊疗管理系统（实验三）

基于 Qt 6 + SQLite 的简单诊疗系统：登录校验、患者列表（Model/View）、查询、新增、编辑、删除与数据一致性处理。

## 环境

- Qt 6.11.2 (MinGW 64-bit)
- SQLite 数据库：`../Lab4.db`（程序会从运行目录向上自动查找）

## 构建与运行

用 Qt Creator 打开 `Lab4.pro` 直接构建运行；或命令行：

```bash
qmake Lab4.pro
mingw32-make -j4
```

当前数据库中的测试账号：`admin` / `123456`（如需修改，请直接改 `User` 表）。

## 已实现功能

- 登录：空输入提示、错误凭据提示、数据库连接失败提示
- 单窗口页面切换：`QStackedWidget` + 代码化创建的首页/患者列表/患者编辑页
- 患者列表：`QSqlTableModel` + `QTableView`，按行选择、禁止表格内直接编辑
- 查询：姓名 / 身份证号 / 手机号包含匹配；无结果时显示空状态提示
- 新增：自动生成 UUID 与创建时间，必填字段校验
- 编辑：保留原 UUID 与创建时间，修改后列表自动刷新
- 删除：二次确认，删除后刷新列表并显示剩余记录数

开发者学号/姓名在 `appconfig.h` 的 `kStudentId` / `kStudentName` 常量中修改（当前为占位符）。

## 自检

`tests/selftest.pro` 是与界面共用同一套 SQL 的数据一致性自检程序，覆盖登录、增、查、改、删、无结果查询和外键完整性：

```bash
cd tests && mkdir build && cd build
qmake ../selftest.pro
mingw32-make -j4
./release/selftest.exe
```

结果为 0 表示全部通过，明细写入 `selftest_report.txt`。

`tests/uitest.pro` 是无界面的 UI 联动检查（触发登录槽、验证 `loginSuccess` 信号、主窗口与三页 `QStackedWidget`），运行后生成 `uitest_report.txt`。

## 在 Qt Creator 中提交并推送

1. 打开 `Lab4.pro`，切换到 **Git** 视图（左侧/底部）。
2. 在 **提交** 栏勾选改动文件，填写提交说明后点“提交”。
3. 点 **推送**（Push，快捷键 `Ctrl+Y`），远端选 `origin`，分支 `main`。
4. 也可在 Qt Creator 内置终端执行 `git push origin main`。

## 版本更迭

- `1056de3` 初始提交
- `c10787d` 保留登录与主窗口 UI 初步设计（已有进度）
- 后续提交按“数据库与登录 → 患者 CRUD → 自检与异常闭环 → 文档”逐步迭代，可用 `git log --oneline` 查看
