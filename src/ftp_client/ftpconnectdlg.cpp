#include "ftpconnectdlg.h"
#include "ui_ftpconnectdlg.h"

//FtpConnectDlg 继承自 QDialog，构造时把 parent 传给基类。

//ui 指针初始化成一个新的 Ui::FtpConnectDlg 对象，用来管理界面控件。
FtpConnectDlg::FtpConnectDlg(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::FtpConnectDlg)
{
    ui->setupUi(this);
//    ui->edit_host->setText("192.168.213.130");//192.168.217.214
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

//调用 accept()，相当于关闭对话框，并返回 QDialog::Accepted 状态。
//外部的 MainWindow 或调用者就能拿到 ftp_data() 的信息并继续连接 FTP。
void FtpConnectDlg::onConnect()
{
    QDialog::accept();
}
