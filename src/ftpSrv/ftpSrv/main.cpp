#include <iostream>
//标准输入输出库，方便打印日志、错误信息。
//flush 用于立即刷新输出缓冲区
using std::cout;
using std::cin;
using std::endl;
using std::cerr;
using std::flush;
//引入 libevent 库，提供事件驱动的网络处理：
#include <event2/event.h>//事件基础
#include <stdlib.h>
 
#include <signal.h>//信号处理
 
//简化错误打印+退出程序
#define errmsg(msg) do{cout<< msg << endl;exit(1);}while(0)
/**************basic include***************/
#include <string.h>
#include <string>
using std::string;
#include <fstream>

#include <event2/listener.h>//监听socket
#include <event2/bufferevent.h>//缓冲区事件，用于收发数据
#include <event2/http.h>//http相关
#include <event2/keyvalq_struct.h>
#include <event2/buffer.h>//缓冲区操作
#include <event2/util.h>//一些工具函数

//自定义
#include "testUtil.h"//测试/调试输出
#include "XThreadPool.h"//线程池
#include "XThread.h"
#include "XTask.h"//任务对象
#include "XFtpFactory.h"//任务工厂，根据连接创建任务

//宏定义
#define SPORT 21//监听端口21
#define BUFS 1024//缓冲区大小1024

#define XThreadPoolGet XThreadPool::Get()//单例获取线程池实例

/*
 *  接待连接的回调函数
 */

// 监听器对象  struct evconnlistener *ev
// 已连接的 socket（客户端和服务器之间的通信通道） evutil_socket_t s
// 客户端的地址信息  struct sockaddr *addr
// 地址结构体长度    int socklen
// 回调时传入的用户参数 void *arg 
// 这是 libevent 的标准监听回调函数签名。只要有客户端连上来，这个函数就会被调用一次。
void listen_cb(struct evconnlistener *ev, evutil_socket_t s, struct sockaddr *addr, int socklen, void *arg) {
	testout("main thread At listen_cb");//打印日志，说明当前在主线程的监听回调里
	sockaddr_in *sin = (sockaddr_in*)addr;//把客户端地址转换为 sockaddr_in（IPv4 地址结构），以后可以用它查看 客户端的 IP 和端口。
	/*
     *  创建任务
     */
	// 创建一个任务对象（XTask）,XFtpFactory 是一个工厂类，用来根据需求生成合适的任务对象
	XTask *task = XFtpFactory::Get()->CreateTask();
	task->sock = s;//任务里保存了当前客户端的 socket，后续就能通过它和客户端通信。
	/*
     *  分配任务
     */
	//把任务交给线程池处理。线程池的某个工作线程会接手这个 task，负责和客户端进行后续的数据交互（比如 FTP 命令解析、数据传输等）
	XThreadPoolGet->Dispatch(task);
}

int main() {

 
	//忽略 SIGPIPE，防止客户端断开时服务器异常退出。
	//在 Unix/Linux 系统里，如果一个进程往一个 已经被对方关闭的 socket 里写数据，内核会给这个进程发送一个 SIGPIPE 信号。
	//默认情况下，收到 SIGPIPE 的进程会 直接退出。把 SIGPIPE 信号的处理方式设为 忽略 (SIG_IGN)。
	//这样以后如果写 socket 出错，系统不会杀掉进程，而是让写操作返回一个错误码（通常是 EPIPE。
	if (signal(SIGPIPE, SIG_IGN) == SIG_ERR)//把 SIGPIPE 信号忽略掉，如果失败（返回值是 SIG_ERR），就调用 errmsg() 打印错误并退出程序。
        errmsg("signal(SIGPIPE, SIG_IGN) error!");
 

    /*
     *  初始化线程池
     */
	XThreadPoolGet->Init(10);//初始化线程池，10 个线程


	/*
	 *  创建libevent上下文
	 */
	//创建 libevent 上下文，用于事件分发
	//event_base 是 libevent 的上下文对象，
	//负责：保存所有你注册的事件,监听这些事件什么时候发生。当事件发生时，调用你指定的回调函数
	event_base *base = event_base_new();//创建一个新的事件循环上下文
	if (!base)
		errmsg("main thread event_base_new error");


	/*
	 *  创建监听地址。IPv4 地址族，绑定端口 21，监听所有网卡
	 */
	sockaddr_in sin;//是 IPv4 的 套接字地址结构体，专门用来保存 IP 地址和端口。
	memset(&sin, 0, sizeof(sin));//把结构体全部置零，避免里面有随机值。
	sin.sin_family = AF_INET;//地址族（IPv4、IPv6）表示使用 IPv4 地址族（AF_INET = Address Family INET）。如果是 IPv6，会用 AF_INET6 和 sockaddr_in6。
	sin.sin_port = htons(SPORT);//端口号.htons = host to network short：把主机字节序转换为网络字节序（大端）.因为 TCP/IP 协议规定：网络上传输的多字节整数必须是大端字节序。
	//INADDR_ANY 表示 0.0.0.0，即“监听所有本机网卡的地址”。
	//htonl = host to network long，同样是做字节序转换。
	sin.sin_addr.s_addr = htonl(INADDR_ANY);//IP 地址


    /*
     *  创建监听事件
     */
	//使用 libevent 的 evconnlistener 监听客户端连接.创建一个 监听事件对象，用来接收客户端连接。
	//启动服务器监听客户端的入口，把监听 socket 和事件循环关联起来，并指定回调函数处理新连接。
	evconnlistener *ev = evconnlistener_new_bind(
		base,											// libevent的上下文
		listen_cb,										//接收到连接的回调函数
		base,											//回调函数获取的参数 arg
		LEV_OPT_REUSEABLE|LEV_OPT_CLOSE_ON_FREE,		//地址重用，evconnlistener关闭同时关闭socket
		10,												//连接队列大小，对应listen函数
		(sockaddr*)&sin,								//绑定的地址和端口
		sizeof(sin));
	
	cout << "ev:" << ev << endl;//输出它可以检查 监听器是否创建成功
	cout << "err:" << errno << endl;//打印错误码，便于定位问题。

	//event_base_dispatch 进入事件循环，等待连接/数据事件
	if (base) {
		cout << "begin to listen..." << endl;//打印日志，表示 服务器开始监听客户端连接。
		cout << getpid() << endl;// 打印当前进程 ID（PID）
		cout << event_base_dispatch(base) << endl;//启动 事件循环;不断等待和分发事件;只要没有退出条件，它会 阻塞在这里，不停监听事件;返回值通常是 0，表示事件循环正常结束
	}
	cout << "event_base_dispatch end..." << endl;//当 event_base_dispatch 返回后（事件循环结束），打印日志

	//释放监听器和事件上下文。
	if (ev)
		evconnlistener_free(ev);
	if (base)
		event_base_free(base);
	testout("server end");
	return 0;
}

