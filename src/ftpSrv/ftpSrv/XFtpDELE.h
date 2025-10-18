#pragma once
#include "XFtpTask.h"

// FTP DELE ÃüÁî£ºÉ¾³ıÎÄ¼ş
class XFtpDELE : public XFtpTask {
public:
    // ½âÎö DELE ÃüÁî
    virtual void Parse(std::string type, std::string msg);
};

