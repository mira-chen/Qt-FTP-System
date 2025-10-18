#include "XThreadPool.h"
#include "XThread.h"
#include "XTask.h"
#include <thread>
#include <iostream>
using namespace std;

#include "testUtil.h"

/*
 *  分配任务到线程池
 */
void XThreadPool::Dispatch(XTask *task) {
	//打一条调试日志，说明进入了分发函数
	testout("main thread At XThreadPoll::dispatch()");
	
	if (!task) return;//空任务直接丢弃，避免后面解引用崩溃
	//lastThread 是上一次用过的线程下标；加 1 再取模，实现平均轮转。
	int tid = (lastThread + 1) % threadCount;
	lastThread = tid;//记录这次用的是哪一个，供下次轮转
	XThread *t = threads[tid];//从线程数组/向量里取到对应的工作线程指针
	
	// 添加任务
	t->AddTack(task);//把任务压进该线程的任务队列
	// 激活线程
	t->Activate();//唤醒被阻塞等待的工作线程处理队列
}

/*
 *  初始化线程池
 */
void XThreadPool::Init(int threadCount) {

	//输出 “初始化线程池” 的调试信息
	testout("main thread At XThreadPoll::Init()");
	
	//记录线程总数，并把 lastThread 设为 -1
	this->threadCount = threadCount;
	this->lastThread = -1;

	//逐个创建工作线程，并打印 “Create threadX”
	for (int i = 0; i < threadCount; i++) {
		cout << "Create thread" << i << endl;
		//动态创建 XThread 实例，给它一个编号
		XThread *t = new XThread();
		t->id = i;
		t->Start();//启动工作线程
		threads.push_back(t);//把线程指针存到线程池容器里

		//让新线程有时间启动并进入等待状态，避免“还没等它阻塞等待，你就丢任务过去了”的窄窗问题
		this_thread::sleep_for(chrono::milliseconds(10));//每创建一个线程后 小睡 10ms
	}

}
