#include "XFtpUSER.h"
#include "testUtil.h"

// 客户端发来的“登录用户名”请求。
void XFtpUSER::Parse(std::string, std::string) {
	testout("AT XFtpUSER::Parse");
	ResCMD("230 Login successsful.\r\n");
}
