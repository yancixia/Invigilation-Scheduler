自动监考安排系统（InvigilationScheduler）
一个面向高校教务/系部的自动监考排考桌面工具：导入教师名单与考试安排后，自动为每场考试分配监考教师，支持结果校验、导出、统计分析，并可通过邮件或企业微信群机器人一键通知老师。
项目简介
本项目由两部分组成：

桌面端（Qt / C++）：InvigilationScheduler/，核心排考逻辑与图形界面。
通知脚本（Python）：EmailInvigilationSender/ 与 WeComInvigilationSender/，读取桌面端导出的统计文件，自动向老师发送监考通知。
功能特性
排考核心
自动分配监考教师：按考试人数自动决定监考人数（>50 人配 3 名，其余配 2 名），优先安排任课教师，其余名额按"监考次数最少者优先"贪心分配。
冲突检测：同一教师同一时段不会重复安排（基于 ExamTime 的时间冲突判断）。
异常兜底：时间格式错误、监考人数不足时生成警告清单，供人工复核。
结果校验：Validator 对排考结果做完整性/冲突校验。
数据管理
导入教师名单 CSV、考试安排 CSV（兼容 UTF-8 / GBK / GB18030 编码）。
支持考试记录的新增、批量导入、修改、删除。
排考结果自动保存（saved_invigilation_records.csv），重启后可恢复。
按教师姓名、按考试日期查询并导出查询结果。
统计与展示
生成每位教师的监考统计（总监考次数、非任课监考次数、监考明细）。
内置 柱状图（BarChartWidget）直观展示监考量分布。
一键导出 统计.csv，供通知脚本使用。
消息通知
邮件通知：通过 QQ 邮箱 SMTP 向每位老师发送个人监考明细。
企业微信通知：通过群机器人向群内发送通知，并可按 UserID @ 指定老师。
两个脚本均支持预览模式（REALLY_SEND = False），确认无误后再正式发送。
项目结构
InvigilationScheduler/
├── InvigilationScheduler/          # Qt 桌面端主程序
│   ├── main.cpp                    # 入口（默认中文区域）
│   ├── MainWindow.h/.cpp           # 主窗口与全部交互逻辑
│   ├── Scheduler.h/.cpp            # 排考算法
│   ├── Validator.h/.cpp            # 排考校验
│   ├── Statistics.h/.cpp           # 监考统计生成
│   ├── Exporter.h/.cpp             # CSV 导出与查询
│   ├── DataLoader.h/.cpp           # 教师/考试数据加载
│   ├── CsvUtils.h/.cpp             # CSV 读写（多编码兼容）
│   ├── ExamRecord.h/.cpp           # 考试记录模型
│   ├── Teacher.h/.cpp              # 教师模型（可用性/占用）
│   ├── ExamTime.h/.cpp             # 考试时间解析与冲突判断
│   ├── BarChartWidget.h/.cpp       # 统计柱状图控件
│   └── CMakeLists.txt
├── EmailInvigilationSender/        # 邮件通知脚本（Python）
│   └── send_invigilation_email.py
├── WeComInvigilationSender/        # 企业微信通知脚本（Python）
│   └── send_invigilation_wecom.py
├── .gitignore                      # 忽略构建产物与隐私数据
└── .gitattributes

环境要求
桌面端
依赖	版本
CMake	≥ 3.16
Qt	Qt 6（Widgets 模块；Qt 5 亦可）
编译器	支持 C++17（MSVC / MinGW 均可）
通知脚本
Python 3（仅标准库，无需第三方包）
邮件脚本：可用的 SMTP 邮箱（QQ / 163 等）及授权码
企业微信脚本：企业微信群机器人 Webhook 地址
构建与运行
桌面端（Qt）
# 在项目根目录下
cd InvigilationScheduler
cmake -B build -DCMAKE_PREFIX_PATH=<Qt安装路径>
cmake --build build
./build/InvigilationScheduler.exe    # Windows

也可直接用 Qt Creator 打开 InvigilationScheduler/CMakeLists.txt 构建运行。

通知脚本（Python）
python EmailInvigilationSender/send_invigilation_email.py
python WeComInvigilationSender/send_invigilation_wecom.py

使用流程
1. 导入数据
点击导入教师名单，选择教师 CSV（含教师姓名）。
点击导入考试安排，选择考试 CSV（课程/时间/地点/人数/任课教师等）。
也可导入已导出的排考表继续编辑。
2. 生成排考
点击生成排考，系统自动为每场考试分配监考教师；警告信息会显示在日志区。

3. 导出结果
点击导出排考表，生成 计算机系_examinations.csv 等结果文件。

4. 生成统计
点击生成统计文件，导出 统计.csv（姓名 / 总监考次数 / 非任课监考次数 / 监考明细）。

5. 发送通知
把 统计.csv 复制到对应脚本目录。
填写映射表（邮箱或企业微信 UserID）。
先以预览模式运行，确认无误后将 REALLY_SEND 改为 True 正式发送。
通知脚本配置
邮件通知（send_invigilation_email.py）
配置项	说明
SENDER_EMAIL	发件邮箱地址
SENDER_PASSWORD	邮箱授权码（非登录密码，需在邮箱设置中开启 SMTP 后生成）
SMTP_SERVER / SMTP_PORT	QQ 邮箱默认 smtp.qq.com:465
REALLY_SEND	False 预览 / True 正式发送
ONLY_TEACHER	只测试某位老师时填写姓名，否则留空
配套文件：teacher_email_mapping.csv（列：teacher_name, email）。

企业微信通知（send_invigilation_wecom.py）
配置项	说明
WEBHOOK_URL	群机器人 Webhook（群设置 → 群机器人 → 添加 → 复制）
REALLY_SEND	False 预览 / True 正式发送
ONLY_TEACHER	同上
配套文件：teacher_wecom_mapping.csv（列：teacher_name, wecom_userid，用于 @ 老师，可留空）。

数据文件格式
教师名单 CSV
列	说明
姓名	教师姓名（需与考试表中的任课教师一致）
考试安排 CSV（关键列）
列	说明
课程	课程名称
任课教师	任课教师（可多人，用分隔符隔开）
考试时间	日期 + 起止时间
考试地点 / 教室	考场
学生人数	决定监考人数（>50 配 3 人）
开课学院 / 教学班	院系与班级信息
具体列名以系统导入时提示为准；导入时可参考源码 DataLoader 与 CsvUtils 的表头匹配逻辑。
