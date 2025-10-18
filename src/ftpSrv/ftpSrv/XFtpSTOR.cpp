#include "XFtpSTOR.h"
#include "testUtil.h"
#include <event2/bufferevent.h>
#include <event2/event.h>
#include <iostream>
#include <string>
using namespace std;

// 接收客户端发来的数据
// 每当客户端有数据发过来，Libevent 会触发 Read 回调：
//从 bev 数据通道读数据。
//写入到 fp 指向的本地文件。
//直到读不到数据（len <= 0）。
//这样客户端上传的文件内容就逐块写到服务器磁盘了。
void XFtpSTOR::Read(bufferevent *bev) {
	testout("At XFtpSTOR::Read");
	if (!fp) return;
	while (1) {
		int len = bufferevent_read(bev, buf, sizeof(buf));
		if (len <= 0) {
			return;// 没数据就退出循环
		}
		fwrite(buf, 1, len, fp);// 写到文件里
	}
}

void XFtpSTOR::Event(bufferevent *bev, short events) {
	testout("At XFtpSTOR::Event");
	if (events & (BEV_EVENT_EOF | BEV_EVENT_ERROR | BEV_EVENT_TIMEOUT)) {
		ClosePORT();
		ResCMD("226 Transfer complete");
	}
	else if (events & BEV_EVENT_CONNECTED)
		cout << "XFtpSTOR BEV_EVENT_CONNECTED" << endl;
}

// 客户端上传文件到服务器
void XFtpSTOR::Parse(std::string type, std::string msg) {
	testout("At XFtpSTOR::Parse");
	int pos = msg.rfind(" ") + 1;
	// 从 STOR filename 命令里解析出要上传的文件名
	string filename = msg.substr(pos, msg.size() - pos - 2);
	// 在服务器本地拼接路径 rootDir + curDir + filename。
	string path = cmdTask->rootDir + cmdTask->curDir + filename;
	testout("filepath:[" << path << "]");
	fp = fopen(path.c_str(), "wb");// 以写模式新建文件
	if (fp) {
		ConnectoPORT();// 建立数据连接（PORT模式）
		ResCMD("125 File OK");// 回复客户端：可以开始上传了
		bufferevent_trigger(bev, EV_READ, 0);// 触发读事件，等客户端发数据
	}
	else {
		ResCMD("450 file open failed!");// 文件无法创建
	}

}

