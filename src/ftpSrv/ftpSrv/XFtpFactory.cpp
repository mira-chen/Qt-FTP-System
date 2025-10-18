#include "XFtpFactory.h"
#include "XFtpServerCMD.h"
#include "XFtpUSER.h"
#include "XFtpLIST.h"
#include "XFtpPORT.h"
#include "XFtpRETR.h"
#include "XFtpSTOR.h"
#include "testUtil.h"
#include "XFtpDELE.h"
 
// 每当有一个新的客户端连接（控制连接）时，就调用它来创建一个新的任务对象
// 返回的是 XTask*，但实际上是 FTP 控制连接任务（XFtpServerCMD）。
XTask *XFtpFactory::CreateTask() {
	testout("At XFtpFactory::CreateTask");
	// 创建一个 FTP 控制连接任务对象 XFtpServerCMD
	// 这是一个专门用来处理 FTP 命令（USER、LIST、PORT 等）的类
	// 它本身是 XFtpTask 的子类
	XFtpServerCMD *x = new XFtpServerCMD();

	// 注册命令 "USER" 的处理器（XFtpUSER 对象）
	// 以后客户端发 USER xxx 命令时，XFtpServerCMD 就会调用这个处理器
	x->Reg("USER", new XFtpUSER());

	// 注册命令 "PORT" 的处理器（XFtpPORT 对象）
	// PORT 命令用于告诉服务器“请连接我客户端的某个端口来传输数据”
	x->Reg("PORT", new XFtpPORT());

	// 创建一个 XFtpLIST 对象，并把多个相关命令都绑定到它
	// 
	XFtpTask *list = new XFtpLIST();
	// PWD → 显示当前目录 LIST → 列出目录内容 
	// CWD → 切换目录 CDUP → 返回上一级目录
	x->Reg("PWD", list);
	x->Reg("LIST", list);
	x->Reg("CWD", list);
	x->Reg("CDUP", list);

	// 注册 "RETR"（下载文件）命令的处理器。
	x->Reg("RETR", new XFtpRETR());

	// 注册 "STOR"（上传文件）命令的处理器
	x->Reg("STOR", new XFtpSTOR());

	// 注册 "DELE" （删除文件）命令的处理器
	x->Reg("DELE", new XFtpDELE());
	
	// 返回配置好命令处理器的 XFtpServerCMD 对象
	return x;
}

XFtpFactory::XFtpFactory() {

}