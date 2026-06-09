#include "wechat_process.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <unistd.h>

namespace fs = std::filesystem;

namespace {

bool is_numeric(const std::string& value) {
    return !value.empty() && std::all_of(value.begin(), value.end(), [](unsigned char ch) {
        return std::isdigit(ch);
    });
}

std::string read_link(const fs::path& path) {
    std::error_code ec;
    auto target = fs::read_symlink(path, ec);
    if (ec) {
        return {};
    }
    return target.string();
}

std::string read_cmdline(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        return {};
    }

    std::string data((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    for (char& ch : data) {
        if (ch == '\0') {
            ch = ' ';
        }
    }
    while (!data.empty() && std::isspace(static_cast<unsigned char>(data.back()))) {
        data.pop_back();
    }
    return data;
}

bool looks_like_wechat(const std::string& exe, const std::string& cmdline) {
    if (exe == "/opt/wechat/wechat" || exe == "/usr/bin/wechat") {
        return true;
    }
    return cmdline.find("/opt/wechat/wechat") != std::string::npos ||
           cmdline.find("/usr/bin/wechat") != std::string::npos;
}

} // namespace

std::vector<WeChatProcess> find_wechat_processes() {
    std::vector<WeChatProcess> processes;

    for (const auto& entry : fs::directory_iterator("/proc")) {
        if (!entry.is_directory()) {
            continue;
        }

        const std::string name = entry.path().filename().string();
        if (!is_numeric(name)) {
            continue;
        }

        const int pid = std::stoi(name);
        const std::string exe = read_link(entry.path() / "exe");
        const std::string cmdline = read_cmdline(entry.path() / "cmdline");

        if (looks_like_wechat(exe, cmdline)) {
            processes.push_back({pid, exe, cmdline});
        }
    }

    std::sort(processes.begin(), processes.end(), [](const auto& a, const auto& b) {
        return a.pid < b.pid;
    });

    return processes;
}
