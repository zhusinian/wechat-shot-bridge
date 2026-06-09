#include "injector.h"
#include "wechat_process.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/uio.h>
#include <thread>
#include <unistd.h>
#include <vector>

namespace fs = std::filesystem;

namespace {

std::string socket_path_for(int pid) {
    return "/tmp/wechat-shot-bridge-" + std::to_string(getuid()) + "-" + std::to_string(pid) + ".sock";
}

std::string executable_path() {
    std::array<char, 4096> buffer{};
    const ssize_t size = readlink("/proc/self/exe", buffer.data(), buffer.size() - 1);
    if (size < 0) {
        throw std::runtime_error("failed to read /proc/self/exe");
    }
    buffer[static_cast<size_t>(size)] = '\0';
    return buffer.data();
}

std::string default_helper_path() {
    const fs::path exe = executable_path();
    const fs::path candidate = exe.parent_path().parent_path() / "lib" / "libwechat_shot_helper.so";
    return candidate.string();
}

std::string send_command(int pid, const std::string& command) {
    const std::string path = socket_path_for(pid);

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
        return "socket() failed";
    }

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    if (path.size() >= sizeof(addr.sun_path)) {
        close(fd);
        return "socket path too long";
    }
    std::snprintf(addr.sun_path, sizeof(addr.sun_path), "%s", path.c_str());

    if (connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        close(fd);
        return {};
    }

    const std::string payload = command + "\n";
    (void)write(fd, payload.data(), payload.size());

    std::string response;
    char buffer[4096];
    ssize_t n = 0;
    while ((n = read(fd, buffer, sizeof(buffer))) > 0) {
        response.append(buffer, static_cast<size_t>(n));
    }
    close(fd);
    return response;
}

bool wait_for_helper(int pid) {
    for (int i = 0; i < 30; ++i) {
        const std::string response = send_command(pid, "ping");
        if (response.find("pong") != std::string::npos) {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    return false;
}

uintptr_t parse_hex_or_dec(const std::string& value) {
    size_t consumed = 0;
    return static_cast<uintptr_t>(std::stoull(value, &consumed, 0));
}

struct RemoteRange {
    uintptr_t begin = 0;
    uintptr_t end = 0;
    std::string perms;
    std::string name;
};

std::vector<RemoteRange> remote_writable_ranges(int pid) {
    std::vector<RemoteRange> ranges;
    std::ifstream maps("/proc/" + std::to_string(pid) + "/maps");
    std::string line;
    while (std::getline(maps, line)) {
        std::istringstream input(line);
        std::string addrs;
        std::string perms;
        std::string offset;
        std::string dev;
        std::string inode;
        input >> addrs >> perms >> offset >> dev >> inode;
        std::string name;
        std::getline(input, name);
        const auto dash = addrs.find('-');
        if (dash == std::string::npos || perms.size() < 2 || perms[0] != 'r' || perms[1] != 'w') {
            continue;
        }
        if (perms.size() >= 4 && perms[3] == 's') {
            continue;
        }
        const uintptr_t begin = parse_hex_or_dec("0x" + addrs.substr(0, dash));
        const uintptr_t end = parse_hex_or_dec("0x" + addrs.substr(dash + 1));
        ranges.push_back({begin, end, perms, name});
    }
    return ranges;
}

int scan_remote_pointer(int pid, uintptr_t value) {
    constexpr size_t chunk_size = 1024 * 1024;
    std::vector<unsigned char> buffer(chunk_size);
    size_t hits = 0;

    for (const auto& range : remote_writable_ranges(pid)) {
        for (uintptr_t addr = range.begin; addr < range.end; addr += chunk_size) {
            const size_t want = static_cast<size_t>(std::min<uintptr_t>(chunk_size, range.end - addr));
            iovec local{buffer.data(), want};
            iovec remote{reinterpret_cast<void*>(addr), want};
            const ssize_t nread = process_vm_readv(pid, &local, 1, &remote, 1, 0);
            if (nread <= 0) {
                continue;
            }
            const size_t usable = static_cast<size_t>(nread) & ~static_cast<size_t>(sizeof(uintptr_t) - 1);
            for (size_t offset = 0; offset < usable; offset += sizeof(uintptr_t)) {
                uintptr_t current = 0;
                std::memcpy(&current, buffer.data() + offset, sizeof(current));
                if (current == value) {
                    std::cout << "0x" << std::hex << (addr + offset) << std::dec << " range=0x"
                              << std::hex << range.begin << "-0x" << range.end << std::dec
                              << range.name << "\n";
                    ++hits;
                }
            }
        }
    }

    if (hits == 0) {
        std::cout << "not found\n";
    }
    return 0;
}

void print_usage() {
    std::cout << "Usage: wechat-shot-bridge [trigger|inject|status|modules|pid|scan-ptr HEX|scan-remote-ptr HEX|scan-ptr-range HEX BEGIN END] [--helper /path/to/libwechat_shot_helper.so]\n";
}

} // namespace

int main(int argc, char** argv) {
    std::string action = "trigger";
    std::string helper = default_helper_path();
    std::string scan_ptr_value;
    std::string scan_begin;
    std::string scan_end;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--helper" && i + 1 < argc) {
            helper = argv[++i];
        } else if (arg == "scan-ptr" && i + 1 < argc) {
            action = arg;
            scan_ptr_value = argv[++i];
        } else if (arg == "scan-remote-ptr" && i + 1 < argc) {
            action = arg;
            scan_ptr_value = argv[++i];
        } else if (arg == "scan-ptr-range" && i + 3 < argc) {
            action = arg;
            scan_ptr_value = argv[++i];
            scan_begin = argv[++i];
            scan_end = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            print_usage();
            return 0;
        } else {
            action = arg;
        }
    }

    const auto processes = find_wechat_processes();
    if (processes.empty()) {
        std::cerr << "wechat is not running\n";
        return 2;
    }

    const auto target = processes.front();

    if (action == "pid") {
        std::cout << target.pid << '\n';
        return 0;
    }

    if (action == "scan-remote-ptr") {
        return scan_remote_pointer(target.pid, parse_hex_or_dec(scan_ptr_value));
    }

    if (action == "status") {
        std::cout << "pid: " << target.pid << "\n";
        std::cout << "exe: " << target.exe << "\n";
        const std::string response = send_command(target.pid, "status");
        if (response.empty()) {
            std::cout << "helper: not injected\n";
        } else {
            std::cout << response;
        }
        return 0;
    }

    const bool already_injected = wait_for_helper(target.pid);
    if (!already_injected) {
        if (!fs::exists(helper)) {
            std::cerr << "helper not found: " << helper << "\n";
            return 3;
        }

        const auto injected = inject_with_gdb(target.pid, helper);
        if (!injected.ok) {
            std::cerr << "failed to inject helper into wechat pid " << target.pid << "\n";
            std::cerr << injected.output << "\n";
            std::cerr << "If ptrace is blocked, temporarily run:\n";
            std::cerr << "  sudo sysctl kernel.yama.ptrace_scope=0\n";
            return 4;
        }

        if (!wait_for_helper(target.pid)) {
            std::cerr << "helper injected but socket did not become ready\n";
            return 5;
        }
    }

    if (action == "inject") {
        std::cout << "helper injected for pid " << target.pid << "\n";
        return 0;
    }

    if (action == "modules") {
        const std::string response = send_command(target.pid, "modules");
        std::cout << response;
        return response.empty() ? 7 : 0;
    }

    if (action == "scan-ptr") {
        const std::string response = send_command(target.pid, "scan_ptr " + scan_ptr_value);
        std::cout << response;
        return response.empty() ? 8 : 0;
    }

    if (action == "scan-ptr-range") {
        const std::string response = send_command(target.pid, "scan_ptr_range " + scan_ptr_value + " " + scan_begin + " " + scan_end);
        std::cout << response;
        return response.empty() ? 9 : 0;
    }

    if (action == "trigger") {
        const std::string response = send_command(target.pid, "trigger_screenshot");
        std::cout << response;
        return response.find("ok") != std::string::npos ? 0 : 6;
    }

    print_usage();
    return 1;
}
