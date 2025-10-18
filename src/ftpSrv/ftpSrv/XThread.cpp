#include <thread>
#include <iostream>
using namespace std;
 
#include <unistd.h>//POSIX 的 <unistd.h>（用到 pipe、read、write 等）
 
#include <event2/event.h>//event2/event.h 是 libevent 的基本头

#include "testUtil.h"
#include "XThread.h"
#include "XTask.h"



/*
 *  线程监听主线程对自己的通知
 */
//静态回调 这个函数放在类里面，会有一个隐形的this指针，不符合libevent函数的C回调，所以要定义为静态函数
//libevent 在 fds[0]（读端）上可读时会调用它，把 this（线程对象指针）当 arg 传入
//桥接 C 回调和 C++ 成员函数，最终调用线程对象的 Notify()
// which 事件类型的标志位
static void Notify_cb(evutil_socket_t fd, short which, void *arg) {
	XThread *t = (XThread*)arg;// 把传进来的 void* 转换成你的线程对象
	t->Notify(fd, which);// 调用该对象的成员函数
}

//— 当管道可读时线程会执行
//Notify 在 工作线程上下文 中被调用（因为 event 回调由线程自己的 event_base_dispatch 驱动）。
void XThread::Notify(evutil_socket_t fd, short which) {
	testout(id << " thread At Notify()");//哪个线程进入了 Notify 回调。
	char buf[2] = { 0 };//定义一个 2 字节数组，初始化为 0,准备接收从 管道 / socketpair 写端发来的 1 个字节
 
	//它从读端 fd 读取 1 字节（写端由主/调度线程写入唤醒信号）。buf[2] 初始化为 0，读后可直接打印。
	int re = read(fd, buf, 1);
	if (re < 0)
		return;//如果读取失败，直接返回，不做处理
	cout << id << " thread recv" << buf << endl;
}


/*
 *  启动线程
 */
void XThread::Start() {
	testout(id << " thread At Start()");//哪个线程调用了 Start()
	Setup();//做线程所需资源初始化
	//用 std::thread 启动一个新线程.新线程的入口函数是 XThread::Main.this 作为参数传进去，让新线程知道是哪个对象在运行
	thread th(&XThread::Main, this);
	//detach() 的含义：主线程不负责 join()，线程结束后资源自动回收（要小心生命周期管理）。
	th.detach();
}

/*
 *  线程流持续处理任务的地方
 */
//线程主循环
//一般情况下线程会一直在 event_base_dispatch 内循环，除非外部调用停止事件循环
void XThread::Main() {
	cout << id << " thread::Main() begin" << endl;//打印开始日志
	event_base_dispatch(base);//调用 event_base_dispatch(base) 进入 libevent 事件循环，阻塞并等待事件（例如管道可读）。
	event_base_free(base);//循环结束后释放 event_base（event_base_free）并打印结束日志
	cout << id << " thread::Main() end" << endl;
}

/*
 *  安装线程
 */
bool XThread::Setup() {
	testout(id << " thread At Setup");
	//创建一对管道 fds[0]（读端）/fds[1]（写端）。用于主线程向此线程发送“唤醒”信号
	int fds[2];

	if (pipe(fds)) {
		cerr << "pipe failed" << endl;
		return false;
	}

	// 用于主线程通知子线程处理任务，windows用配对socket，linux用管道
	// 把写端保存到 notify_send_fd（用于 Activate() 写入唤醒符号）。读端会被注册到事件循环中
	notify_send_fd = fds[1];

	// 创建lievent上下文
	// 用 event_config 创建 event_base
	// 设置 EVENT_BASE_FLAG_NOLOCK 表示 该 event_base 不做内部锁，适合每个线程独占一个 event_base 的场景
	event_config *ev_conf = event_config_new();
	event_config_set_flag(ev_conf, EVENT_BASE_FLAG_NOLOCK);
	//event_base_new_with_config 返回线程专用的 base。如果失败返回 false
	this->base = event_base_new_with_config(ev_conf);
	event_config_free(ev_conf);
	if (!base) {
		cout << "event_base_new_with_config error!" << endl;
		return false;
	}

	// 添加管道监听事件，用于线程池激活自己执行任务, 将this传入
	//在该 base 上为 fds[0]（读端）注册一个持久读事件 (EV_READ | EV_PERSIST)，回调是 Notify_cb，arg 传 this。
	event *ev = event_new(base, fds[0], EV_READ | EV_PERSIST, Notify_cb, this);
	//event_add 将事件加入到 event_base 的监控列表。
	event_add(ev, 0);
	//最终返回 true 表示 setup 成功
	return true;
}

/*
 *  激活线程
 */
void XThread::Activate() {
	testout(id << " thread At Activate()");

	//使 fds[0] 可读，从而触发工作线程的 Notify_cb / Notify。
	int re = write(notify_send_fd, "c", 1);

	if (re <= 0) {
		cerr << "XThread::Activate() fail" << endl;
	}
	// 获取任务，并初始化
	//调用线程（通常是主线程） 取出任务队列的任务并调用 t->Init()
	XTask *t = NULL;
	// tasks 是线程的任务队列
	tasks_mutex.lock();// 加锁确保线程安全
	if (tasks.empty()) {// 如果队列为空，直接返回
		tasks_mutex.unlock();
		return;
	}
	t = tasks.front();//否则取出队首任务 t
	tasks.pop_front();// 队列删除
	tasks_mutex.unlock();// 解锁
	//t->Init() 在这里是 在调用者线程（即非工作线程）执行的，而不是工作线程中执行。
	t->Init();//调用者线程执行（通常是主线程）
}

/*
 *  添加任务
 */
void XThread::AddTack(XTask *t) {
	if (!t) return;

	// 任务继承线程的libevent上下文，命令处理任务在这个上下文注册事件，使线程处理任务添加的事件
	// 把任务对象的 base 指向线程自己的 event_base（任务内部后续会在 base 上注册事件）。
	// 是为了保证任务事件只在它所属的线程里执行，确保线程安全和任务独占性。
	t->base = this->base;//把任务对象的 base 指向线程的 event_base，方便任务在后续注册自己的事件

	tasks_mutex.lock();
	tasks.push_back(t);
	tasks_mutex.unlock();
}

XThread::XThread() {

}
XThread::~XThread() {

}
