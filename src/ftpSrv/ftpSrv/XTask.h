#pragma once
class XTask
{
public:
	// 一客户端一个base
	struct event_base *base = 0;//每个任务都有一个指向 libevent 事件循环上下文 的指针

	// 连接的sock
	int sock = 0;//任务对应的 socket，例如客户端连接的 socket.当任务是网络请求处理时，sock 用来读写数据

	// 线程池id
	int thread_id = 0;//表示这个任务所属的线程 ID

	// 初始化任务
	//派生类必须实现 Init() 方法，用来初始化任务
	virtual bool Init() = 0;//纯虚函数，意味着 XTask 是 抽象基类，不能直接实例化
};

