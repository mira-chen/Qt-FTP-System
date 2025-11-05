#include <ftplib.h>
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QLabel>
#include <QTime>
#include <QTimerEvent>
#include <QMessageBox>
#include <QCloseEvent>
#include <ftpconnectdlg.h>
#include <QFileDialog>
#include <QDebug>
#include <progressdialog.h>
#include <QSqlQuery>
#include <QSqlError>
#include <QFileInfo>
#include "RecordsDialog.h"


//右键主菜单初始化
void MainWindow::init_menu()
{
    QMenu* menu = new QMenu(ui->list_file);//在 QTableWidget（文件列表表格）上绑定了一个右键菜单。(返回上一级、刷新、上传、下载、删除。)
    auto cdupAction = menu->addAction("返回上一级目录");
    auto refAction = menu->addAction("刷新");
    auto putAction = menu->addAction("上传");
    auto getAction = menu->addAction("下载");
    auto delAction = menu->addAction("删除");
    ui->list_file->setContextMenuPolicy(Qt::CustomContextMenu);//启用自定义右键菜单。
    //当用户在list_file上点右键时，发出customContextMenuRequested信号。
    //pos 参数是 相对于控件内部的坐标,qDebug()打印当前被选中的行号。
    connect(ui->list_file,&QTableWidget::customContextMenuRequested,[=](const QPoint& pos){
        qDebug() << ui->list_file->currentRow();
        //真正执行右键菜单的显示。把控件里的坐标（pos）映射到全局屏幕坐标。exec() 需要知道在屏幕上的位置才能正确显示菜单。
        menu->exec(ui->list_file->viewport()->mapToGlobal(pos));
    });
    //每个动作都连接到一个槽函数，用户在文件列表右键就能触发 FTP 操作。
    connect(cdupAction, &QAction::triggered, this,&MainWindow::cdupAction);
    connect(refAction, &QAction::triggered, this,&MainWindow::refAction);
    connect(putAction, &QAction::triggered, this,&MainWindow::putAction);
    connect(getAction, &QAction::triggered, this,&MainWindow::getAction);
    connect(delAction, &QAction::triggered, this,&MainWindow::delAction);
}

//构造函数：初始化 UI 和状态栏
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    ,ui_connect_status("就绪")//状态栏的连接状态（初始值 "就绪"）
    ,ui_pwd("当前路径：/")//显示当前路径（默认 /）。
    ,ui_cur_time(cur_time())//显示时间。
{
    ui->setupUi(this);//加载 Qt Designer 生成的 UI 界面

   //强制设置字体支持中文
    QFont font("Microsoft SimSun", 10); // 微软雅黑是 Win10 自带的中文字体
    this->setFont(font);
    ui->list_file->setFont(font);
    ui->statusbar->setFont(font);

    //状态栏加了 3 个小控件：连接状态 / 当前路径 / 当前时间
    ui->statusbar->addWidget(&ui_connect_status);
    ui->statusbar->addWidget(&ui_pwd);
    ui->statusbar->addPermanentWidget(&ui_cur_time);
    //菜单栏 "退出" 按钮绑定退出逻辑
    connect(ui->action_exit,&QAction::triggered,this,[=](){
        qDebug() << "action_exit";
        if(QMessageBox::question(this,this->windowTitle(),"你确定要退出吗？") != QMessageBox::Yes) return;
        exit(0);
    });
    //菜单栏 "连接" 按钮绑定 onConnect()，即连接 FTP 服务器。
    connect(ui->action_connect,&QAction::triggered,this,&MainWindow::onConnect);
    //开启一个定时器，每 10ms 触发一次 timerEvent() → 更新时钟。
    timer1 = startTimer(10);

    //文件列表表格设置为 7 列：文件信息（类似 Linux ls -l 的输出）
    ui->list_file->setColumnCount(7);
    ui->list_file->setHorizontalHeaderLabels({"权限","链接数","属主","属组","大小","日期","文件名"});

    //绑定 双击事件 → 如果双击目录，就进入目录。
    connect(ui->list_file,&QTableWidget::cellDoubleClicked,this,&MainWindow::cellDoubleClicked);

    init_menu();
    // ===== 在主菜单栏添加 “查看 -> 操作记录” =====
    QMenu *viewMenu = menuBar()->addMenu(tr("查看"));
    QAction *viewLogsAct = new QAction(tr("操作记录"), this);
    viewMenu->addAction(viewLogsAct);
    connect(viewLogsAct, &QAction::triggered, this, [this]() {
        // 非模态显示：允许同时操作主窗口；自动在关闭时释放内存
        RecordsDialog *dlg = new RecordsDialog(this);
        dlg->setAttribute(Qt::WA_DeleteOnClose);
        dlg->show();
    });
    // ===== 结束 =====
}


MainWindow::~MainWindow()
{
    delete ui;
}

//更新时间
void MainWindow::timerEvent(QTimerEvent *e)
{
    if(e->timerId() != timer1)return;
    ui_cur_time.setText(cur_time());
}

//如果用户点击退出窗口不退出，则时间继续执行
void MainWindow::closeEvent(QCloseEvent *e)
{
    qDebug() << "closeEvent";
    if(QMessageBox::question(this,this->windowTitle(),"你确定要退出吗？") == QMessageBox::Yes)return;
    e->ignore();
}

//连接FTP
void MainWindow::onConnect()
{
    FtpConnectDlg dlg;//弹出 FtpConnectDlg（输入 IP/账号/密码）。
    if(dlg.exec() != QDialog::Accepted) return;
    FTP_DATA data = dlg.ftp_data();   // 拷贝一份
    if(!ftp.login(dlg.ftp_data())) return;//调用 ftp.login() 连接服务器。
    // 登录成功，记录用户名
    currentUser = data.user;  // 保存当前登录用户名

    ui_connect_status.setText("连接成功：" + dlg.ftp_data().host);//成功后：更新状态栏 + 获取目录列表（ftp.dir()）显示到 UI

    clear_ui_list();//清空ui文件列表
    set_pwd();//更新当前ftp工作目录
    insert_list(ftp.dir());//获取服务器目录列表，并插入到 UI 表格里显示
}

//文件列表操作
void MainWindow::cellDoubleClicked(int row, int idx)
{
    Q_UNUSED(idx);//不使用列索引
    if(row == -1)return;// 安全校验：若没有有效行（理论上双击时很少出现），直接返回。
    QString file_name = ui->list_file->item(row,6)->text();//取第 row 行第 6 列（从 0 开始计数）的“文件名”文本。你的表头第 6 列是“文件名”
    //双击行 → 如果是目录 (d) → ftp.cd() 切换目录。更新状态栏路径 → 刷新文件列表。
    // 判断该行的文件类型（第0列通常存放权限字符串，如 "drwxr-xr-x"）
    QString file_type = ui->list_file->item(row, 0)->text();
    // 目录：直接尝试进入
    if (file_type.startsWith("d")) {
        if (!ftp.cd(file_name)) {
            QMessageBox::warning(this, this->windowTitle(),
                                 QString("%1 切换失败：%2").arg(file_name, ftp.error()));
            return;
        }
    }
    // 普通文件：提示不能进入
    else if (file_type.startsWith("-")) {
        QMessageBox::warning(this, this->windowTitle(),
                             QString("切换失败：%1 是文件，不能进入").arg(file_name));
        return;
    }
    // 符号链接：先提取链接名（如果有 " -> " 格式），再尝试进入
    else if (file_type.startsWith("l")) {
        QString linkName = file_name.split(" ")[0]; // 恢复你原来的处理
        if (!ftp.cd(linkName)) {
            QMessageBox::warning(this, this->windowTitle(),
                                 QString("%1 切换失败：可能不是目录或链接已断开").arg(linkName));
            return;
        }
        file_name = linkName; // 用实际尝试的名字替换，便于后续提示
    }
    else {
        QMessageBox::warning(this, this->windowTitle(),
                             QString("切换失败：%1 类型未知").arg(file_name));
        return;
    }


    set_pwd();//更新当前ftp工作目录
    auto list = ftp.dir();// 拉取当前目录下的文件列表
    if(list.empty()){
        QMessageBox::warning(this,this->windowTitle(),QString("%1切换失败，%1可能不是目录").arg(file_name));
        return;
    }
    clear_ui_list();//清空ui文件列表
    insert_list(list);//获取服务器目录列表，并插入到 UI 表格里显示
}

//返回上一级
void MainWindow::cdupAction()
{
    //调用 ftp.cdup()（FTP 命令 CDUP）。
    if(!ftp.cdup()) return;
    set_pwd();
    clear_ui_list();
    insert_list(ftp.dir());
}

//刷新目录
void MainWindow::refAction()
{
    clear_ui_list();
    insert_list(ftp.dir());
}

//上传文件
//打开 QFileDialog → 选一个文件 → 调用 ftp.put() 上传

void MainWindow::putAction()
{
    QFileDialog file(this,"上传文件");// 创建一个文件选择对话框（父窗口是 MainWindow，标题为“上传文件”）
    file.setFileMode(QFileDialog::FileMode::ExistingFile);//设置对话框模式，只能选择已经存在的单个文件
    if(file.exec() != QDialog::Accepted)return;//打开对话框并执行，如果用户点击取消则直接返回，不执行上传
    auto files = file.selectedFiles();//获取用户选择的文件路径列表（虽然这里只允许选一个文件，但返回的是 QStringList）
    if(files.size() > 1) {//如果选择了多个文件，给出提示并返回（防止误操作）
        QMessageBox::warning(this,"选择文件过多！","最多选择一个文件");
        return;
    }
    qDebug() << files[0];//调试输出：打印选中的文件路径
    if(!ftp.put(files[0])){//调用 ftp 对象的 put() 方法上传文件,如果返回 false（上传失败），弹出警告框显示失败信息及ftp错误信息
        QMessageBox::warning(this,this->windowTitle(),"上传失败\n错误：" + ftp.error());
        return;
    }

    // 上传成功 —— 准备写数据库记录
        QFileInfo fi(files[0]);
        QString baseName = fi.fileName();
        qint64 size = fi.size();

        // 确定用户名（请确保 currentUser 是你存放用户名的成员变量）
        QString username = currentUser.isEmpty() ? QString("unknown") : currentUser;

        // 获取默认数据库连接
        QSqlDatabase db = QSqlDatabase::database();
        if (!db.isValid() || !db.isOpen()) {
            qDebug() << "Database not open or invalid. Uploaded but cannot log to DB.";
            QMessageBox::information(this, this->windowTitle(), "上传成功！\n（警告：数据库未连接，未记录日志）");
            clear_ui_list();
            insert_list(ftp.dir());
            return;
        }

        // 使用事务写入 files 和 file_logs（保证一致性）
        bool dbOk = true;
        if (!db.transaction()) {
            qDebug() << "Failed to start DB transaction:" << db.lastError().text();
            dbOk = false;
        } else {
            // 1) 插入 files 表
            QSqlQuery q1;
            q1.prepare("INSERT INTO files (filename, filesize) VALUES (:filename, :filesize)");
            q1.bindValue(":filename", baseName);
            q1.bindValue(":filesize", (qint64)size); // 如果 files.filesize 是 INT，注意可能溢出

            if (!q1.exec()) {
                qDebug() << "Insert files failed:" << q1.lastError().text();
                db.rollback();
                dbOk = false;
            } else {
                // 可取得刚插入的 file id（如果需要）
                QVariant lastId = q1.lastInsertId();
                // 2) 插入 file_logs 表
                QSqlQuery q2;
                q2.prepare("INSERT INTO file_logs (username, action, filename, filesize) "
                           "VALUES (:username, 'upload', :filename, :filesize)");
                q2.bindValue(":username", username);
                q2.bindValue(":filename", baseName);
                q2.bindValue(":filesize", (qint64)size);

                if (!q2.exec()) {
                    qDebug() << "Insert file_logs failed:" << q2.lastError().text();
                    db.rollback();
                    dbOk = false;
                } else {
                    // 都成功，提交事务
                    if (!db.commit()) {
                        qDebug() << "DB commit failed:" << db.lastError().text();
                        db.rollback();
                        dbOk = false;
                    }
                }
            }
        }

        // 提示用户
        if (dbOk) {
            QMessageBox::information(this, this->windowTitle(), "上传成功！已记录数据库。");
        } else {
            QMessageBox::information(this, this->windowTitle(), "上传成功！\n但是写入数据库记录失败，详见调试输出。");
        }

    QMessageBox::information(this,this->windowTitle(),"上传成功！");
    clear_ui_list();
    insert_list(ftp.dir());
}

//下载文件
//获取选中文件 → 选择保存路径 → 调用 ftp.get() 下载
void MainWindow::getAction()
{
    int row = ui->list_file->currentRow();// 获取当前在文件列表表格中选中的行号
    if(row == -1){
        QMessageBox::warning(this,this->windowTitle(),"没有选择下载文件");
        return;
    }
    QFileDialog file(this,"下载文件到"); // 弹出一个文件对话框，标题是“下载文件到”，用来选择保存位置
    file.setFileMode(QFileDialog::FileMode::AnyFile);// 设置对话框模式，可以保存成任意文件（即使不存在的文件也能作为目标）
    file.selectFile(ui->list_file->item(row,6)->text());// 默认选中的文件名，取 UI 表格第 row 行第 6 列（文件名列）的内容
    if(file.exec() != QDialog::Accepted)return;// 打开对话框，如果用户取消（exec() 结果不是 Accepted），就直接返回
    auto files = file.selectedFiles();// 获取用户最终选择的文件路径（QStringList）
    if(files.size() > 1) {
        QMessageBox::warning(this,"选择文件过多！","最多选择一个文件");
        return;
    }
    qDebug() << files[0];// 打印用户选择的保存路径（调试用）
    QString localPath = files[0];
    QString remoteName = ui->list_file->item(row,6)->text();
    // 调用 ftp.get() 执行下载
        // 第一个参数：本地保存路径
        // 第二个参数：远程服务器上的文件名（取 UI 表格第 row 行第 6 列）
    if(!ftp.get(files[0],ui->list_file->item(row,6)->text())){
        //如果下载失败，弹出警告框，显示 ftp 错误信息
        QMessageBox::warning(this,this->windowTitle(),"下载失败\n错误：" + ftp.error());
        return;
    }

    // ===== 下载成功 -> 写入 file_logs（最小改动 + 调试输出） =====
    QFileInfo fi(localPath);
    qint64 size = fi.exists() ? fi.size() : 0;

    QSqlDatabase db = QSqlDatabase::database();
    qDebug() << "DB valid:" << db.isValid() << "open:" << db.isOpen()
             << "connectionName:" << db.connectionName()
             << "driver:" << db.driverName();

    if (db.isValid() && db.isOpen()) {
        QSqlQuery q;
        q.prepare("INSERT INTO file_logs (username, action, filename, filesize) "
                  "VALUES (:username, 'download', :filename, :filesize)");
        q.bindValue(":username", currentUser.isEmpty() ? "unknown" : currentUser);
        q.bindValue(":filename", remoteName);
        q.bindValue(":filesize", (qlonglong)size);

        if (!q.exec()) {
            qDebug() << "Insert file_logs (download) failed:" << q.lastError().text();
            qDebug() << "Query lastQuery:" << q.lastQuery();
            QMessageBox::information(this, "提示", "下载成功，但写日志失败（查看调试输出）");
        } else {
            qDebug() << "Insert file_logs (download) succeeded, rowsAffected:" << q.numRowsAffected();
        }
    } else {
        qDebug() << "DB not open: download log not written.";
        QMessageBox::information(this, "提示", "下载成功，但数据库未连接，未写日志。");
    }
    // ===== 结束写日志 =====
    QMessageBox::information(this,this->windowTitle(),"下载成功！");
}

//删除文件
//调用 ftp.del() 删除文件。
void MainWindow::delAction()
{
    int row = ui->list_file->currentRow();// 获取当前文件列表表格中用户选中的行号
    if(row == -1){
        QMessageBox::warning(this,this->windowTitle(),"没有选择删除文件");
        return;
    }
    QString filename = get_file_name(row); // 获取要删除的文件名
    if(!ftp.del(get_file_name(row)))// 调用 ftp.del() 删除远程文件，参数是 get_file_name(row)（根据选中的行得到文件名）
    {
        QMessageBox::warning(this,this->windowTitle(),"删除失败\n错误：" + ftp.error());
        return;
    }
    // ===== 删除成功后写入 file_logs =====
    QSqlDatabase db = QSqlDatabase::database();
    if (db.isValid() && db.isOpen()) {
       QSqlQuery q;
       q.prepare("INSERT INTO file_logs (username, action, filename, filesize) "
                 "VALUES (:username, 'delete', :filename, :filesize)");
       q.bindValue(":username", currentUser.isEmpty() ? "unknown" : currentUser);
       q.bindValue(":filename", filename);
       q.bindValue(":filesize", 0); // 删除操作无法直接获文件大小，这里填0或可拓展查询

       if (!q.exec()) {
           qDebug() << "Insert file_logs (delete) failed:" << q.lastError().text();
       } else {
           qDebug() << "Delete action logged successfully for" << filename;
       }
    } else {
       qDebug() << "DB not open: delete log not written.";
    }
   // ===== 结束写日志 =====
    QMessageBox::information(this,this->windowTitle(),"删除成功！");
    clear_ui_list();
    insert_list(ftp.dir());
}

//获取当前时间
QString MainWindow::cur_time()
{
    return QTime::currentTime().toString();
}

QString MainWindow::get_file_name(int row)
{
    auto file_name = ui->list_file->item(row,6)->text();
    if(file_name.contains(" ") && ui->list_file->item(row,0)->text()[0] == 'l')
        file_name = file_name.split(" ")[0];
    return file_name;
}

//更新状态栏当前路径
void MainWindow::set_pwd()
{
    ui_pwd.setText("当前路径：" + ftp.pwd());
}

//清空文件列表
void MainWindow::clear_ui_list()
{
    while(ui->list_file->rowCount() > 0)ui->list_file->removeRow(0);
}

//遍历 ftp.dir() 的结果，逐行插入 UI。
void MainWindow::insert_list(const std::vector<FTP_FILE_INFO> &list)
{
    for(auto& info : list)
    {
        insert_row(ui->list_file->rowCount(),info);
    }
}

//把 FTP_FILE_INFO 的一行数据显示到表格
void MainWindow::insert_row(int row, const FTP_FILE_INFO &info)
{
    ui->list_file->insertRow(row);
    insert_item(row,0,info.access);
    insert_item(row,1,info.link_cnt);
    insert_item(row,2,info.ower);
    insert_item(row,3,info.group);
    insert_item(row,4,info.size);
    insert_item(row,5,info.date);
    insert_item(row,6,info.file_name);
}

//把 FTP_FILE_INFO 的一行数据显示到表格
//在第 row 行第 idx 列插入一个文本单元格，内容是 item（QString）。
void MainWindow::insert_item(int row,int idx,QString item)
{
    //创建一个新的 QTableWidgetItem（用传入的字符串构造），并把它放到表格的指定单元格。
    ui->list_file->setItem(row,idx,new QTableWidgetItem(item));
    //取得刚设置的 QTableWidgetItem，并设置它的行为标志（Qt::ItemFlags）
    //Qt::ItemIsSelectable：可以被选中（高亮）。
    //Qt::ItemIsUserCheckable：可被用户勾选（有“可选中状态”），但要显示复选框还需调用 setCheckState() 来设置初始状态（否则不会自动显示勾选框）。
    //Qt::ItemIsEnabled：项是启用状态（非灰显）。
    ui->list_file->item(row,idx)->setFlags(Qt::ItemIsSelectable | Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
}


// 记录上传/删除操作到 file_logs
void MainWindow::logFileAction(const QString &username,
                              const QString &action,       // "upload" 或 "delete"
                              const QString &filename,
                              qint64 filesize)
{
    QSqlQuery query;
    query.prepare("INSERT INTO file_logs (username, action, filename, filesize) "
                  "VALUES (:username, :action, :filename, :filesize)");
    query.bindValue(":username", username);
    query.bindValue(":action", action);
    query.bindValue(":filename", filename);
    query.bindValue(":filesize", (int)filesize);
    if (!query.exec()) {
        qDebug() << "logFileAction failed:" << query.lastError().text();
    }
}

// 可选：上传时把文件信息也写入 files 表
void MainWindow::insertFileInfo(const QString &filename, qint64 filesize)
{
    QSqlQuery query;
    query.prepare("INSERT INTO files (filename, filesize) VALUES (:filename, :filesize)");
    query.bindValue(":filename", filename);
    query.bindValue(":filesize", (int)filesize);
    if (!query.exec()) {
        qDebug() << "insertFileInfo failed:" << query.lastError().text();
    }
}


