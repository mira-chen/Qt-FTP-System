# Qt-FTP-System

基于 **C++ / Qt / libevent** 的 FTP 文件传输系统，支持高并发服务端与图形化客户端。  

---

## 💡 功能特点

### 客户端
- Qt GUI 界面，支持用户登录、文件上传、下载、删除、目录浏览  
- 使用 `ftplib` 封装库，支持主动模式文件传输  
- 文件列表使用 `QTableWidget` 显示  
- 状态栏显示当前连接状态、当前路径、当前时间（定时器更新）  
- 支持右键操作：刷新 (LIST)、返回上一级 (CDUP)、上传 (STOR)、下载 (RETR)、删除 (DELE)  
- 菜单栏支持连接 (USER/PASS)、退出功能  

### 服务端
- 基于 **libevent** 构建事件驱动模型，命令通道与数据通道分离  
- 使用线程池实现多任务并发处理  
- 命令工厂 + 任务模型（XFtpTask 继承体系），注册命令：USER、PORT、PWD、LIST、CWD、CDUP、RETR、STOR  
- 多线程 + 锁机制保证传输稳定  
- 模块化设计便于功能扩展  

---

## 🛠 技术栈

- C++11/14  
- Qt 框架（UI 开发 + 信号槽机制）  
- libevent（高并发事件驱动服务端）  
- 多线程编程（`std::thread`, `std::mutex`, `std::condition_variable`）  
- 线程池、工厂模式、单例模式  
- 网络协议：FTP（主动模式）  

---

## 📂 项目结构

```
Qt-FTP-System/
├── src/
│ ├── ftp_client/ # 基于Qt的FTP客户端
│ └── ftpSrv/ # 基于libevent的FTP服务端
├── README.md # 项目说明文档
├── .gitignore
```

