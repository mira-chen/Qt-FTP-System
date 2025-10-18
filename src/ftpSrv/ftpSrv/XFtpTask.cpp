#include "XFtpTask.h"
#include "testUtil.h"

#include <event2/bufferevent.h>
#include <event2/event.h>

#include <string.h>
#include <iostream>
using namespace std;

// 建立 FTP 数据端口连接（PORT 模式）
void XFtpTask::ConnectoPORT() {
	// 打印调试信息，表示进入 ConnectoPORT 函数
	testout("At XFtpTask::ConnectoPORT");
	// 检查 IP/端口/cmdTask->base 是否有效。检查连接条件
	if (cmdTask->ip.empty() || cmdTask->port <= 0 || !cmdTask->base) {
		cout << "ConnectPORT failed" << endl;
		return;
	}
	// 如果之前存在 bev，释放旧的连接，或者初始化
	if (bev) {
		bufferevent_free(bev);
		bev = 0;
	}
	// 创建新的 bufferevent
	// 绑定到命令任务的 event_base → 保证事件在同一个线程循环里触发。
	// -1 表示自动创建 socket ;BEV_OPT_CLOSE_ON_FREE → 释放 bufferevent 时自动关闭底层 socket
	bev = bufferevent_socket_new(cmdTask->base, -1, BEV_OPT_CLOSE_ON_FREE);
    
	// 填写 sockaddr_in，设置目标 IP 和端口
	sockaddr_in sin;
    memset(&sin, 0, sizeof(sin));
    sin.sin_family = AF_INET;// 设置为ipv4
    sin.sin_port = htons(cmdTask->port);// 转换为网络字节序
    evutil_inet_pton(AF_INET, cmdTask->ip.c_str(), &sin.sin_addr.s_addr);// 将字符串形式的ip转换为二进制网络地址

	// 注册回调 Setcb(bev)（Read/Write/Event）。
	Setcb(bev);

	// 设置超时：读超时 60 秒，写无超时。防止连接长时间阻塞或无限等待数据
	timeval t = {60, 0};
	bufferevent_set_timeouts(bev, &t, 0);

	// 调用 bufferevent_socket_connect() 连接服务器
	// 服务器主动连接客户端提供的数据端口
	bufferevent_socket_connect(bev, (sockaddr*)&sin, sizeof(sin));
}

// 释放 bev 和文件指针，关闭连接和清理资源。
void XFtpTask::ClosePORT() {
	if (bev) {
		bufferevent_free(bev);
		bev = 0;
	}
	if (fp) {
		fclose(fp);
		fp = 0;
	}
}

// 设置 bufferevent 回调.Setcb() 就是 把 XFtpTask 对象和 bufferevent 绑定起来，让事件循环可以通知它
void XFtpTask::Setcb(bufferevent *bev) {
	// bufferevent_setcb 是 libevent 提供的 API，用来注册回调
	// bev → 要注册回调的 bufferevent 对象
	// ReadCB → 数据可读时调用（例如客户端发送数据到服务器)
	// WriteCB → 数据可写时调用（发送缓冲区可用，可以继续发送数据）
	// EventCB → 出现错误、超时或连接关闭时调用
	// this → 回调函数的用户参数（void*），指向当前 XFtpTask 对象
	//ReadCB 读取事件; WriteCB 写事件；EventCB 错误/关闭事件
	bufferevent_setcb(bev, ReadCB, WriteCB, EventCB, this);
	// 开启读写事件 EV_READ → 监听可读事件 EV_WRITE → 监听可写事件
	// 如果不调用这个函数，即使注册了回调，也不会触发事件
	bufferevent_enable(bev, EV_READ | EV_WRITE);

}

// 用于发送 FTP 数据或命令
//字符串版本 把 string 转成 c-style 数据，统一处理发送逻辑
void XFtpTask::Send(const string &data) {
	testout("At XFtpTask::Send");
	// 调用第二个 Send（字符指针版本）
	// data.c_str() → 获取字符串的原始字符指针
	Send(data.c_str(), data.size());
}
// 字符指针版本
void XFtpTask::Send(const char *data, size_t datasize) {
	testout("At XFtpTask::Send");
	cout << data;
	cout << datasize << endl;
	if (datasize == 0) return;
	if (bev) {
		// 通过 bufferevent_write 将数据写入 bufferevent 的输出缓冲区
		// libevent 会在 socket 可写时，把缓冲区的数据异步发送到对端
		bufferevent_write(bev, data, datasize);
	}
}

// 给 FTP 命令连接发送响应
// 适用于 FTP 控制连接返回状态码/消息
// 把 FTP 命令执行后的响应（状态码或消息）发送到客户端的 控制连接
void XFtpTask::ResCMD(string msg) {
	testout("At XFtpTask::ResCMD");
	if (!cmdTask || !cmdTask->bev) return;
	cout << "ResCMD: " << msg << endl << flush;
	// 如果最后没有换行，自动添加 \r\n
	// FTP 协议要求命令响应以 CRLF (\r\n) 结尾
	if (msg[msg.size() - 1] != '\n') {
		msg += "\r\n";
	}
	// 把响应消息写入命令连接的 bufferevent 输出缓冲区  客户端会在 socket 可读时接收到这个响应
	bufferevent_write(cmdTask->bev, msg.c_str(), msg.size());
}


// libevent 是 C 风格回调，需要 void* arg
// 回调里通过 XFtpTask *t = (XFtpTask*)arg 转回对象
void XFtpTask::EventCB(bufferevent *bev, short events, void *arg) {
	XFtpTask *t = (XFtpTask*)arg;
	// Event()处理异常或连接关闭
	t->Event(bev, events);
}

//
void XFtpTask::ReadCB(bufferevent *bev, void *arg) {
	XFtpTask *t = (XFtpTask*)arg;
	// Read() 处理可读数据
	t->Read(bev);
}
void XFtpTask::WriteCB(bufferevent *bev, void *arg) {
	XFtpTask *t = (XFtpTask*)arg;
	//Write() 处理可写事件
	t->Write(bev);
}

// 自动清理资源，释放 bufferevent 和文件
XFtpTask::~XFtpTask() {
	ClosePORT();
}
