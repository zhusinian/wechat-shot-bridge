#pragma once

#include <string>
#include <vector>

struct WeChatProcess {
    int pid = -1;
    std::string exe;
    std::string cmdline;
};

std::vector<WeChatProcess> find_wechat_processes();
