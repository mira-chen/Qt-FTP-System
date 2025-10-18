#include "XFtpDELE.h"
#include "testUtil.h"
#include <iostream>
#include <string>
#include <cstdio>   // remove()
using namespace std;

void XFtpDELE::Parse(std::string type, std::string msg) {
    testout("At XFtpDELE::Parse");

    // 取出文件名（命令格式：DELE filename\r\n）
    int pos = msg.rfind(" ") + 1;
    string filename = msg.substr(pos, msg.size() - pos - 2);

    // 拼接完整路径
    string path = cmdTask->rootDir + cmdTask->curDir + filename;
    testout("delete filepath:[" << path << "]");

    // 尝试删除文件
    if (remove(path.c_str()) == 0) {
        ResCMD("250 Delete operation successful.\r\n");
    }
    else {
        ResCMD("450 File delete failed.\r\n");
    }
}
