#include <string.h>
#include <event2/bufferevent.h>
#include <event2/event.h>
#include <event2/util.h>

#include <string>
using namespace std;

#include "XFtpServerCMD.h"
#include "testUtil.h"

#define BUFS 4096

// 注册命令处理器
// 把某个命令字符串（比如 "USER"）和对应的命令处理任务对象（比如 XFtpUSER）绑定起来
void XFtpServerCMD::Reg(std::string cmd, XFtpTask *call) {
	testout("At XFtpServerCMD::Reg");
	if (!call) {
		cout << "XFtpServerCMD::Reg call is null " << endl;
		return;
	}
	if (cmd.empty()) {
		cout << "XFtpServerCMD::Reg cmd is null " << endl;
		return;
	}
	// 已经注册的是否覆盖，不覆盖，提示错误
	if (calls.find(cmd) != calls.end()) {
		cout << cmd << " is alredy register" << endl;
		return;
	}
	testout(cmd << " Reg success");
	call->base = base;// 每个命令处理对象共享同一个 event_base
	call->cmdTask = this;// 每个命令对象知道它属于哪个控制连接
	calls[cmd] = call;// 存到 map：命令字符串 → 命令对象
	calls_del[call] = 0;// 用来析构时释放内存
}

// 处理 bufferevent 的事件
// libevent 在调用回调时传进来的标志位，代表发生了什么事件
void XFtpServerCMD::Event(bufferevent *bev, short events) {
	testout("At XFtpServerCMD::Event");
	// 如果控制连接出问题（断开/出错/超时），就销毁这个对象。
	if (events & (BEV_EVENT_EOF | BEV_EVENT_ERROR | BEV_EVENT_TIMEOUT)) {
		delete this;//delete this 会触发析构函数，把注册的命令对象都释放。
	}
}

void XFtpServerCMD::Read(bufferevent *bev) {
	cout << endl;
	testout("At XFtpServerCMD::Read");
	char buf[BUFS] = { 0 };
	// 循环从客户端读取命令，比如 "USER anonymous\r\n"。
	while (1) {
		int len = bufferevent_read(bev, buf, BUFS);
		if (len <= 0) break;// 没数据了，退出
		cout << "Recv CMD(" << len << "):" << buf;
		// 分发到处理对象
		// 分析出类型
		// 提取命令类型（以空格或\r结束）
		// 提取命令关键字（这里就是 "USER"）。
		string type = "";
		for (int i = 0; i < len; i++) {
			if (buf[i] == ' ' || buf[i] == '\r')
				break;
			type += buf[i];
		}

		// 解析命令类型并调用命令对象进行解析
		cout << "type is [" << type << "]" << endl;
		// 在注册表 calls 里查找对应的处理器
		if (calls.find(type) != calls.end()) {
			testout("begin to parse");
			XFtpTask *t = calls[type];
			// 找到的话，调用 t->Parse(type, buf)，进入子任务解析逻辑。
			t->Parse(type, buf);
			testout("curDir: [" << curDir << "]");
		}
		else {
			cout << "parse object not found" << endl;
			// 找不到的话，返回一个默认回应 "200 OK"。
			ResCMD("200 OK\r\n");
		}
	}
}

// 初始化连接控制
bool XFtpServerCMD::Init() {
	testout("At XFtpServerCMD::Init");

	// 在线程的base里添加一个缓冲区对sock的缓冲事件，这就是命令通道
	// 为 控制通道 socket 创建 bufferevent，并挂到当前线程的 event_base 上。
	//  创建 bufferevent
	// 绑定客户端传进来的 socket (this->sock) 挂载到当前线程的 event_base 上（this->base）
	bufferevent *bev = bufferevent_socket_new(base, sock, BEV_OPT_CLOSE_ON_FREE);
	if (!bev) {
		delete this;// 创建失败，释放对象
		return false;
	}

	// 添加超时
	timeval t = {300, 0};
	bufferevent_set_timeouts(bev, &t, 0);

	// 连接建立后先发欢迎消息
	string msg = "220 Welcome to XFtpServer\r\n";
	bufferevent_write(bev, msg.c_str(), msg.size());

	// 初始化自身状态
	this->cmdTask = this;// 控制通道的任务指针就是自己
	this->bev = bev;//  保存 bufferevent 以便后续读写
	// 注册本对象实现的回调函数
	Setcb(bev);// 以后只要控制通道上有数据/错误/关闭，都会回调到 XFtpServerCMD::Read/Event

	return true;
}

XFtpServerCMD::XFtpServerCMD() {
}

XFtpServerCMD::~XFtpServerCMD() {
	ClosePORT();// 关闭数据连接
	for (auto i : calls_del) {// 释放命令处理器对象
		delete i.first;
	}
}
