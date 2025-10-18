#include "XFtpLIST.h"
#include "event2/bufferevent.h"
#include "event2/event.h"
#include "testUtil.h"
#include <string>
#include <sys/stat.h>
using namespace std;

 

// 当数据传输完成时触发。
// 给客户端返回 226 Transfer complete，表示目录列表传输完毕
// 然后关闭数据连接（PORT 通道）。 对应 FTP 协议里 LIST 的结束响应
void XFtpLIST::Write(bufferevent *bev) {
	testout("XFtpLIST::Write");
	ResCMD("226 Transfer comlete");
	ClosePORT();
}

// 监听数据连接的事件。数据通道的状态回调
// 如果遇到错误、超时或连接关闭 → 关闭 PORT
// 连接成功，打印提示
void XFtpLIST::Event(bufferevent *bev, short events) {
	testout("At XFtpLIST::Event");
	if (events & (BEV_EVENT_EOF | BEV_EVENT_ERROR | BEV_EVENT_TIMEOUT)) {
		ClosePORT();
	}
	else if (events & BEV_EVENT_CONNECTED)
		cout << "XFtpLIST BEV_EVENT_CONNECTED" << endl;
}

// 解析命令。返回当前工作目录
// FTP 协议中 PWD 响应 257 "/path" is current directorys
// 命令类型（type）解析整行命令文本（msg），并对控制通道回复状态码，必要时通过数据通道传输目录数据。
void XFtpLIST::Parse(std::string type, std::string msg) {
	// 记录日志；准备一个临时字符串 resmsg 用来拼响应
	testout("At XFtpLIST::Parse");
	string resmsg = "";

	//返回当前工作目录
	if (type == "PWD") {
		// 257 "/" is current directory.
		resmsg = "257 \"";
		resmsg += cmdTask->curDir;
		resmsg += "\" is current dir.";
		ResCMD(resmsg);// 会发送到控制连接；如果结尾没有换行，它内部会补 \r\n。
	}
	// 列出目录
	else if (type == "LIST") {
		// 1 拼接路径（根目录 + 当前目录）
		// 2 GetListData(path) 调用系统 ls -l 获取目录信息
		// 3 建立数据连接 ConnectoPORT()
		// 4 回复客户端 150（数据即将发送）
		// 5 通过数据通道 Send() 把目录信息传给客户端
		// 6 Write() → 返回 226
		//  "-rwxrwxrwx 1 root root      418 Mar 21 16:10 XFtpFactory.cpp";
		string path = cmdTask->rootDir + cmdTask->curDir;
		testout("listpath: " << path);
	    // 取目录文本
		string listdata = GetListData(path);
		ConnectoPORT();// 建立数据连接
		ResCMD("150 Here coms the directory listing.");
		Send(listdata);// 发送目录内容
	}
	else if (type == "CWD") //切换目录
	{
		// 解析目标路径
		// 判断是绝对路径还是相对路径
		// 拼接到当前目录
		// 调用 stat() 判断是否存在并且是目录
		// 如果是目录 → 更新 curDir 并返回 250 成功
		// 否则返回501失败
		//CWD test\r\n
		int pos = msg.rfind(" ") + 1;// 找到参数起始（最后一个空格之后）
		//去掉末尾的“\r\n”
		string path = msg.substr(pos, msg.size() - pos - 2);
		string curDir = cmdTask->curDir;
		if (path[0] == '/') //绝对路径：直接替换
		{
			curDir = path;
		}
		else// 相对路径：拼到当前目录后面
		{
			if (curDir[curDir.size() - 1] != '/')
				curDir += "/";
			curDir += path + "/";
		}
		if (curDir[curDir.size() - 1] != '/')//统一保证以'/'结尾
			curDir += "/";
		struct stat s_buf;
		stat(curDir.c_str(),&s_buf);// 查询文件类型
		if(S_ISDIR(s_buf.st_mode))// 确认是目录
		{
			cmdTask->curDir = curDir;// 更新会话当前目录
			ResCMD("250 Directory succes chanaged.\r\n");
		}
		else
		{
			ResCMD("501 Directory not chanaged.\r\n");
		}
		//cmdTask->curDir = curDir;
		//  /test/
		//ResCMD("250 Directory succes chanaged.\r\n");

		//cmdTask->curDir += 
	}
	else if (type == "CDUP") //返回上一级目录
	{
		cout << "msg:" << msg << endl;
		cout << "cmdTask->curDir:" << cmdTask->curDir << endl;
		// if (msg[4] == '\r') {
		// 	cmdTask->curDir = "/";
		// }
		// else {
		// 	//  /Debug/test_ser.A3C61E95.tlog /Debug   /Debug/
		// 	string path = cmdTask->curDir;
		// 	//ͳһȥ����β�� /
		// 	////  /Debug/test_ser.A3C61E95.tlog /Debug  
			
		// 	if (path[path.size() - 1] == '/')
		// 	{
		// 		path = path.substr(0, path.size() - 1);
		// 	}
		// 	int pos = path.rfind("/");
		// 	path = path.substr(0, pos);
		// 	cmdTask->curDir = path;
		// 	if (cmdTask->curDir[cmdTask->curDir.size() - 1] != '/')
		// 		cmdTask->curDir += "/";
		// }
		//  /Debug/test_ser.A3C61E95.tlog /Debug   /Debug/
			string path = cmdTask->curDir;
			//ͳһȥ����β�� /
			////  /Debug/test_ser.A3C61E95.tlog /Debug  
		
		// 去掉最后一个 '/'
		// 找到上一级目录
		if (path[path.size() - 1] == '/') //去掉末尾的'/'
		{
			path = path.substr(0, path.size() - 1);
		}
		int pos = path.rfind("/");// 找到上一级的分隔符
		path = path.substr(0, pos);// 取父目录
		// 更新 curDir
		cmdTask->curDir = path;
		if (cmdTask->curDir[cmdTask->curDir.size() - 1] != '/')
			cmdTask->curDir += "/";// 统一以‘/’结尾
		cout << "cmdTask->curDir:" << cmdTask->curDir << endl;
		ResCMD("250 Directory succes chanaged.\r\n");
	}
}

// 获取指定目录 path 的详细目录列表，返回一个字符串。
string XFtpLIST::GetListData(string path) {
	// -rwxrwxrwx 1 root root 418 Mar 21 16:10 XFtpFactory.cpp

	string data = "";
	string cmd = "ls -l ";// 用 Linux 系统命令 ls -l 获取目录内容
	cmd += path;
	cout << cmd << endl;
	// popen：启动一个子进程执行命令，并返回一个管道 FILE*
	// "r" 表示从子进程的标准输出中读取
	// 
	FILE *f = popen(cmd.c_str(), "r");//执行系统命令,并以只读方式打开它的输出
	// 如果打开失败（f == NULL），直接返回空字符串
	if (!f) return data;
	char buf[1024] = {0};
	// 循环读取 ls -l 的输出，每次读最多 1023 个字节。
	while (1) {
		int len = fread(buf, 1, sizeof(buf) - 1, f);
		if (len <= 0)break;// 读完退出 len <= 0 → 说明没数据了，退出循环
		buf[len] = '\0'; // 确保是合法字符串
		data += buf;// 把结果读到 data 字符串里 把每次读到的结果追加到 data 里
	}
	pclose(f);// // 关闭子进程，释放资源
 
	return data;// 返回目录列表文本。作为 LIST 命令的数据通道输出
}
