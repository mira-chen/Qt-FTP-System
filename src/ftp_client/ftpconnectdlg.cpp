#include "ftpconnectdlg.h"
#include "ui_ftpconnectdlg.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

//FtpConnectDlg 继承自 QDialog，构造时把 parent 传给基类。

//ui 指针初始化成一个新的 Ui::FtpConnectDlg 对象，用来管理界面控件。
FtpConnectDlg::FtpConnectDlg(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::FtpConnectDlg)
{
    ui->setupUi(this);
    ui->edit_host->setText("192.168.213.130");//192.168.217.214//设置1默认的主机地址
    ui->edit_user->setText("cmx");//默认的用户名和密码
    ui->edit_pass->setText("cmx");
    connect(ui->btn_connect,&QPushButton::clicked,this,&FtpConnectDlg::onConnect);
}

FtpConnectDlg::~FtpConnectDlg()
{
    delete ui;
}

FTP_DATA FtpConnectDlg::ftp_data()
{
    return FTP_DATA{
                    ui->edit_host->text(),
                    ui->edit_user->text(),
                    ui->edit_pass->text()
    };
}

// 插入用户信息到数据库
bool FtpConnectDlg::insertUserToDatabase(const QString &host, const QString &user, const QString &pass)
{
    QSqlQuery query;
    query.prepare(R"(
            INSERT INTO users (host, user, pass, created_at)
            VALUES (:host, :user, :pass, NOW())
            ON DUPLICATE KEY UPDATE created_at = NOW()
        )");

    query.bindValue(":host", host);
    query.bindValue(":user", user);
    query.bindValue(":pass", pass);

    if (!query.exec()) {
        qDebug() << "Failed to insert user:" << query.lastError().text();
        return false;
    }

    qDebug() << "User inserted successfully!";
    return true;
}

//调用 accept()，相当于关闭对话框，并返回 QDialog::Accepted 状态。
//外部的 MainWindow 或调用者就能拿到 ftp_data() 的信息并继续连接 FTP。
void FtpConnectDlg::onConnect()
{
   // 获取用户输入的 FTP 连接信息
    QString host = ui->edit_host->text();
    QString user = ui->edit_user->text();
    QString pass = ui->edit_pass->text();

    // 调用插入用户信息到数据库的函数
    if (insertUserToDatabase(host, user, pass)) {
        qDebug() << "User information added to database.";
    } else {
        qDebug() << "Failed to add user information.";
    }

    //连接成功后，关闭对话框
    QDialog::accept();
}
