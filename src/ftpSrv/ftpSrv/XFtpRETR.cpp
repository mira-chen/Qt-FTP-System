#include "XFtpRETR.h"
#include "testUtil.h"
#include <event2/bufferevent.h>
#include <event2/event.h>
#include <iostream>
#include <string>
using namespace std;

void XFtpRETR::Parse(string type, string msg) {
	testout("At XFtpRETR::Parse");
	int pos = msg.rfind(" ") + 1;// 找到最后一个空格的位置
	string filename = msg.substr(pos, msg.size() - pos - 2);//  提取“test.txt”
	string path = cmdTask->rootDir + cmdTask->curDir + filename;// 得到完整路径
	testout("filepath:[" << path << "]");
	fp = fopen(path.c_str(), "rb");// 打开文件
	if (fp) {// 如果打开成功
		ConnectoPORT();// 建立数据连接
		ResCMD("150 File OK");// 回复客户端 "150 File OK"（表示文件准备好，可以开始传输了）
		// 手动触发一次 写事件 (bufferevent_trigger)，让 Write() 开始往客户端发数据
		bufferevent_trigger(bev, EV_WRITE, 0);
	}
	else {
		ResCMD("450 file open failed!");
	}
}

// 向客户端传文件
void XFtpRETR::Write(bufferevent *bev) {
	testout("At XFtpRETR::Write");
	if (!fp) return;
	// 从文件里读取一块数据到 buf。
	int len = fread(buf, 1, sizeof(buf), fp);
	// 如果读不到数据了（说明文件传输完成）：
	// 回复客户端 "226 Transfer complete"
	// 关闭数据通道 ClosePORT()
	if (len <= 0) {
		ResCMD("226 Transfer complete");
		ClosePORT();
		return;
	}
	// 把读取的内容通过 Send() 发给客户端。
	cout << buf;
	Send(buf, sizeof(buf));
}

void XFtpRETR::Event(bufferevent *bev, short events) {
	testout("At XFtpRETR::Event");
	// 如果连接断开/出错/超时 → 关闭数据连接。
	if (events & (BEV_EVENT_EOF | BEV_EVENT_ERROR | BEV_EVENT_TIMEOUT)) {
		ClosePORT();
	}
	// 如果刚建立连接 → 打印调试信息（确认数据通道建立成功)
	else if (events & BEV_EVENT_CONNECTED) {
		cout << "TXFtpRETR BEV_EVENT_CONNECTED" << endl;
	}
}




