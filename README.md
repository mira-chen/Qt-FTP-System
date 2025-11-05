🚀 FTP 文件传输系统（C++ / Qt / libevent / MySQL）
📖 项目简介

本项目实现了一个支持多用户并发传输的 FTP 文件传输系统。
服务器端基于 libevent 构建事件驱动模型，客户端使用 Qt 实现图形化界面，
并集成 MySQL 数据库，用于记录用户登录与文件操作日志。

⚙️ 系统架构

客户端（Qt）：提供文件浏览、上传、下载、删除功能，具备图形化操作界面；

服务器端（C++ & libevent）：采用事件驱动 + 线程池模型，支持多命令并发执行；

数据库（MySQL）：存储用户信息及文件操作记录；

日志查看模块（QSqlTableModel + QTableView）：在客户端可视化展示操作记录，可筛选、刷新、导出。

💡 主要功能
模块	功能
用户管理	登录信息自动写入数据库，记录登录时间
文件传输	支持多用户并发上传 / 下载 / 删除
日志记录	所有文件操作自动写入 file_logs 表
可视化日志	Qt 客户端提供日志查看界面，可筛选用户名、操作类型并导出 CSV
系统性能	稳定支持 50+ 并发用户，单文件传输 ≤ 8GB，平均响应延迟约 100ms

🧩 技术栈

语言：C++17

GUI 框架：Qt 5.14

网络库：libevent

数据库：MySQL 8.0

并发模型：任务工厂 + 线程池

构建工具：qmake + MSVC2017_64bit
📊 数据表设计（示例）

users 表

字段	类型	说明
id	INT	主键
host	VARCHAR(64)	客户端 IP
user	VARCHAR(64)	用户名
pass	VARCHAR(64)	密码
created_at	DATETIME	登录时间

file_logs 表

字段	类型	说明
id	INT	主键
username	VARCHAR(64)	用户名
action	ENUM('upload','download','delete')	操作类型
filename	VARCHAR(128)	文件名
filesize	BIGINT	文件大小
log_time	DATETIME	操作时间

📂 项目结构
src/
├── ftp_server/         # 服务器端（libevent）
├── ftp_client/         # 客户端（Qt GUI）
│   ├── mainwindow.cpp  # 主窗口逻辑
│   ├── ftp.cpp/.h      # FTP 客户端核心逻辑
│   ├── ftpconnectdlg.* # 登录窗口
│   ├── RecordsDialog.* # 日志查看窗口（新）
│   ├── progressdialog.*# 上传进度条对话框（可扩展）
│   └── ...
└── README.md
🧪 项目成果

稳定传输 单文件 ≤ 8GB；

集成 MySQL 实现登录与操作日志管理；

Qt 客户端支持日志筛选与导出；

