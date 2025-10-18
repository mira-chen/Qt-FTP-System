#include "XFtpPORT.h"
#include "testUtil.h"

#include <iostream>
#include <vector>
using namespace std;


void XFtpPORT::Parse(string type, string msg) {
	// 进入 PORT 命令的解析函数，并输出调试信息。
	testout("XFtpPORT::Parse");
	// PORT 127,0,0,1,70,96\r\n
	// PORT n1,n2,n3,n4,n5,n6\r\n
	// port = n5 * 256 + n6
	
	vector<string>vals;
	string tmp = "";
	// 循环从下标 5 开始（跳过 "PORT " 前缀）
	// 遇到逗号 , 或回车 \r 时，把当前累积的数字 tmp 存进 vals
	// 最终 vals 里会有 6 个字符串，比如：["127","0","0","1","70","96"]。
	for (int i = 5; i < msg.size(); i++) {
		if (msg[i] == ',' || msg[i] == '\r') {
			vals.push_back(tmp);
			tmp = "";
			continue;
		}
		tmp += msg[i];
	}
	if (vals.size() != 6) {// 格式错误
		ResCMD("501 Syntax error in parameters or arguments.");
		return;
	}

	// 解析出ip和port，并设置在主要流程cmdTask下
	ip = vals[0] + "." + vals[1] + "." + vals[2] + "." + vals[3];
	port = atoi(vals[4].c_str()) * 256 + atoi(vals[5].c_str());
	// 解析结果 存到 cmdTask（也就是主控制连接任务）里。
	cmdTask->ip = ip;
	cmdTask->port = port;
	testout("ip: " << ip);
	testout("port: " << port);
	ResCMD("200 PORT command success.");
}
