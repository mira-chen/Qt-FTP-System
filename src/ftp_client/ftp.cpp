#include "ftp.h"
#include <QFile>//Qt 的文件读写类，用于读写本地文件
#include <QDebug>//用于调试输出（qDebug()）
#include <QFileInfo>//用于从文件路径提取文件名、检查文件存在性等。

Ftp::Ftp():
    //成员初始化列表：ftp 是 Ftp 类的一个指针成员，这里用 new ftplib() 创建了一个 ftplib 的实例并赋给它
    //（ftplib 是第三方/项目中提供的 FTP 客户端库类）。
    ftp(new ftplib())
{
    //设置连接模式为 PORT（主动模式）：客户端将使用 PORT 命令告诉服务器数据端口，由服务器主动连接客户端
    ftp->SetConnmode(ftplib::port);
    //ftp->SetConnmode(ftplib::pasv);
}

Ftp::~Ftp()
{
    delete ftp;
}

//登录函数
bool Ftp::login(const FTP_DATA &data)
{
    //把 QString 的 data.host 转成 std::string 再得到 const char*，调用 ftplib::Connect 连接到服务器主机，若连接失败返回 false。
    if(!ftp->Connect(data.host.toStdString().c_str())) return false;
    //调用 ftplib::Login 发送用户名与密码，返回 true（登录成功）或 false（失败）。
    return ftp->Login(data.user.toStdString().c_str(),data.pass.toStdString().c_str());
}


QString Ftp::pwd()
{
    //创建一个长度为 0x100（256）字节、全填 '\0' 的 QByteArray，作为缓冲区
    QByteArray arr(0x100,'\0');
    ftp->Pwd(arr.data(),arr.size());//调用 ftplib::Pwd，把当前工作目录写进上面 arr 的缓冲区（以 C 字符串形式）。
    return arr;
}





std::vector<FTP_FILE_INFO> Ftp::dir()
{
    //ftp->Dir("dir.txt",cur_path.c_str());
    //调用 ftplib::Dir 将当前目录的 LIST（类似 ls -l 输出）保存到本地文件 dir.txt。第一个参数是本地文件名，第二个参数是远程路径（这里用 pwd() 获取）。
    if(!ftp->Dir("dir.txt",pwd().toStdString().c_str())) return {};
    QFile file(R"(dir.txt)");//用 Qt 打开 dir.txt 文件

    file.open(QFile::ReadOnly);//以只读模式打开文件
    QString list = file.readAll();//把文件全部读入Qstring
    file.close();//关闭文件
    std::vector<FTP_FILE_INFO> _list;//定义返回的向量
    QStringList lines = list.split("\r\n");//把整个 LIST 文本按 CRLF（\r\n）分割成多行
    for(auto& line : lines)
    {
        auto args = line.split(" ");//按空格分割成 tokens。
        args.removeAll("");//移除由连续空格产生的空字符串，目的是把多个空格当作分隔。
        if(args.size() < 9)continue;//确保至少有 9 个字段（标准 ls -l 至少有权限/链接数/owner/group/size/月/日/时间/filename）否则跳过。
        QString date = args[5] + " " + args[6] +  " " + args[7];//将第5、6、7字段组合成日期字符串
        QString file_name = args[8];//第 8 字段开始是文件名
        //如果文件名包含空格（分割后变成多个 token），把剩余 token 拼接回去，得到完整文件名。
        for(int i{9};i < args.size();i++) file_name +=  " " + args[i];
        //把解析出来的字段封装到 FTP_FILE_INFO 并追加到返回向量。
        _list.push_back(FTP_FILE_INFO{
                            args[0], args[1], args[2], args[3], args[4], date, file_name
        });
    }
    return _list;//返回解析好的目录项列表
}


bool Ftp::cd(const QString &path)
{   //将 QString 转为 const char* 调用 ftplib::Chdir（发送 CWD path），返回 success/fail
    return ftp->Chdir(path.toStdString().c_str());
}

bool Ftp::cdup()
{   //调用 ftplib::Cdup()（发送 FTP CDUP 命令，回到上一级目录），返回 true/false
    return ftp->Cdup();
}


bool Ftp::put(const QString &local_file)
{
    // 本地文件必须存在
    if (!QFile::exists(local_file)) {
        qDebug() << "Local file not found:" << local_file;
        return false;
    }

    // 取文件名，防止把完整路径传给服务器
    std::string remote_file = QFileInfo(local_file).fileName().toStdString();

    // 使用二进制方式上传
    bool ok = ftp->Put(local_file.toStdString().c_str(),
                       remote_file.c_str(),
                       ftplib::image);//ftplib::image 表示二进制模式（不做换行转换）

    if (!ok) {
        qDebug() << "Upload failed:" << QString::fromStdString(ftp->LastResponse());
    }
    return ok;
}


/*bool Ftp::put(const QString &put_file)
{

//    return ftp->Put(put_file.toStdString().c_str(),"test.txt",ftplib::image);
    return ftp->Put(put_file.toStdString().c_str(),QFileInfo(put_file).fileName().toStdString().c_str(),ftplib::image);
}*/

bool Ftp::get(const QString &get_file,const QString& remote_file)
{
    //在客户端建立本地文件（get_file）并从远程下载 remote_file 到该本地路径，二进制模式。返回 bool。
    return ftp->Get(get_file.toStdString().c_str(),remote_file.toStdString().c_str(),ftplib::image);
}

bool Ftp::del(const QString &file)
{
    qDebug() << "Try delete:" << file;
    //先尝试 ftp->Delete(file)（删除文件，FTP DELE），如果成功返回 true
    bool ret = ftp->Delete(file.toStdString().c_str());
    qDebug() << "Delete result:" << ret << " Error:" << ftp->LastResponse();
    if(ret) return true;
    //如果删除失败（ret == false），尝试 ftp->Rmdir(file)（尝试以目录删除，FTP RMD），并把结果返回。
    ret = ftp->Rmdir(file.toStdString().c_str());
    qDebug() << "Rmdir result:" << ret << " Error:" << ftp->LastResponse();
    return ret;
}

QString Ftp::error()
{
    //返回 ftplib 的 LastResponse()（通常是服务器上一次返回的完整响应字符串），用于向 UI 报错时显示具体信息
    return ftp->LastResponse();
}
