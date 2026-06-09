#include <atomic>
#include <cctype>
#include <cstring>
#include <dlfcn.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <link.h>
#include <map>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <thread>
#include <unistd.h>
#include <vector>

namespace fs = std::filesystem;

namespace {

std::atomic<bool> g_running{false};

std::string log_path() {
    return "/tmp/wechat-shot-bridge-" + std::to_string(getpid()) + ".log";
}

void log_line(const std::string& line) {
    std::ofstream out(log_path(), std::ios::app);
    out << line << '\n';
}

std::string socket_path() {
    return "/tmp/wechat-shot-bridge-" + std::to_string(getuid()) + "-" + std::to_string(getpid()) + ".sock";
}

std::string trim(std::string value) {
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front()))) {
        value.erase(value.begin());
    }
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) {
        value.pop_back();
    }
    return value;
}

uintptr_t parse_u64(const std::string& value) {
    size_t consumed = 0;
    return static_cast<uintptr_t>(std::stoull(value, &consumed, 0));
}

struct ModuleInfo {
    std::string name;
    uintptr_t base = 0;
};

struct AsyncGetterFieldCall {
    uintptr_t getter = 0;
    uintptr_t init = 0;
    uintptr_t target = 0;
    uintptr_t field_offset = 0;
    int arg2 = 0;
};

int run_getter_field_call(void* data) {
    auto* call = reinterpret_cast<AsyncGetterFieldCall*>(data);
    using Getter = void* (*)();
    using Target = void (*)(void*, void*, int);

    void* owner = reinterpret_cast<Getter>(call->getter)();
    if (!owner) {
        log_line("async getter returned null");
        return 0;
    }

    if (call->init != 0) {
        using Init = void (*)(void*);
        reinterpret_cast<Init>(call->init)(owner);
    }

    void* target_this = nullptr;
    std::memcpy(&target_this, reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(owner) + call->field_offset), sizeof(target_this));
    if (!target_this) {
        log_line("async getter field was null");
        return 0;
    }

    std::ostringstream log;
    log << "async call getter=0x" << std::hex << call->getter
        << " init=0x" << call->init
        << " owner=0x" << reinterpret_cast<uintptr_t>(owner)
        << " field=0x" << call->field_offset
        << " this=0x" << reinterpret_cast<uintptr_t>(target_this)
        << " target=0x" << call->target
        << " arg2=" << std::dec << call->arg2;
    log_line(log.str());

    reinterpret_cast<Target>(call->target)(target_this, nullptr, call->arg2);
    return 0;
}

void destroy_async_call(void* data) {
    delete reinterpret_cast<AsyncGetterFieldCall*>(data);
}

int collect_module(struct dl_phdr_info* info, size_t, void* data) {
    auto* modules = reinterpret_cast<std::vector<ModuleInfo>*>(data);
    modules->push_back({info->dlpi_name ? info->dlpi_name : "", static_cast<uintptr_t>(info->dlpi_addr)});
    return 0;
}

std::vector<ModuleInfo> modules() {
    std::vector<ModuleInfo> result;
    dl_iterate_phdr(collect_module, &result);
    return result;
}

std::string module_dump() {
    std::ostringstream out;
    for (const auto& module : modules()) {
        out << "module base=0x" << std::hex << module.base << std::dec << " name=" << module.name << '\n';
    }
    return out.str();
}

struct MemoryRange {
    uintptr_t begin = 0;
    uintptr_t end = 0;
    std::string perms;
    std::string name;
};

std::vector<MemoryRange> writable_ranges() {
    std::vector<MemoryRange> ranges;
    std::ifstream maps("/proc/self/maps");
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

        ranges.push_back({
            parse_u64("0x" + addrs.substr(0, dash)),
            parse_u64("0x" + addrs.substr(dash + 1)),
            perms,
            trim(name),
        });
    }
    return ranges;
}

std::string scan_pointer_range(uintptr_t value, uintptr_t begin_addr, uintptr_t end_addr, size_t max_results = 200) {
    std::ostringstream out;
    size_t hits = 0;
    begin_addr &= ~static_cast<uintptr_t>(sizeof(uintptr_t) - 1);
    end_addr &= ~static_cast<uintptr_t>(sizeof(uintptr_t) - 1);
    const auto* begin = reinterpret_cast<const uintptr_t*>(begin_addr);
    const auto* end = reinterpret_cast<const uintptr_t*>(end_addr);
    for (const uintptr_t* p = begin; p < end; ++p) {
        uintptr_t current = 0;
        std::memcpy(&current, p, sizeof(current));
        if (current == value) {
            out << "0x" << std::hex << reinterpret_cast<uintptr_t>(p) << std::dec << "\n";
            if (++hits >= max_results) {
                out << "truncated\n";
                return out.str();
            }
        }
    }
    if (hits == 0) {
        out << "not found\n";
    }
    return out.str();
}

std::string scan_pointer(uintptr_t value, size_t max_results = 200) {
    std::ostringstream out;
    size_t hits = 0;
    for (const auto& range : writable_ranges()) {
        if (range.perms.size() >= 4 && range.perms[3] == 's') {
            continue;
        }
        const uintptr_t size = range.end - range.begin;
        if (size > 128 * 1024 * 1024) {
            continue;
        }
        if (range.name.find("[heap]") == std::string::npos &&
            range.name.find("/opt/wechat/wechat") == std::string::npos &&
            range.name.find("partition_alloc") == std::string::npos &&
            !range.name.empty()) {
            continue;
        }

        std::string partial = scan_pointer_range(value, range.begin, range.end, max_results - hits);
        if (partial != "not found\n") {
            std::istringstream lines(partial);
            std::string line;
            while (std::getline(lines, line)) {
                if (line.empty() || line == "truncated") {
                    continue;
                }
                out << line << " range=0x" << std::hex << range.begin << "-0x" << range.end
                    << std::dec << " " << range.name << "\n";
                if (++hits >= max_results) {
                    out << "truncated\n";
                    return out.str();
                }
            }
        }
    }
    if (hits == 0) {
        out << "not found\n";
    }
    return out.str();
}

std::string config_path() {
    Dl_info info{};
    if (dladdr(reinterpret_cast<void*>(&config_path), &info) != 0 && info.dli_fname && *info.dli_fname) {
        fs::path helper_path = fs::absolute(info.dli_fname);
        return (helper_path.parent_path().parent_path().parent_path() / "entry.conf").string();
    }
    return "entry.conf";
}

std::map<std::string, std::string> read_config() {
    std::map<std::string, std::string> config;
    std::ifstream input(config_path());
    if (!input) {
        return config;
    }

    std::string line;
    while (std::getline(input, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        const auto pos = line.find('=');
        if (pos == std::string::npos) {
            continue;
        }
        config[trim(line.substr(0, pos))] = trim(line.substr(pos + 1));
    }
    return config;
}

uintptr_t find_module_base(const std::string& needle) {
    for (const auto& module : modules()) {
        if (module.name.empty() && (needle.empty() || needle == "/opt/wechat/wechat" || needle == "wechat")) {
            return module.base;
        }
        if (module.name == needle || module.name.find(needle) != std::string::npos) {
            return module.base;
        }
    }
    return 0;
}

std::string call_configured_entry() {
    const auto config = read_config();
    auto enabled = config.find("enabled");
    if (enabled == config.end() || enabled->second != "1") {
        return "error: direct call is disabled; configure project entry.conf\n";
    }

    const auto module_it = config.find("module");
    const auto offset_it = config.find("offset");
    const auto signature_it = config.find("signature");
    if (module_it == config.end() || offset_it == config.end()) {
        return "error: entry.conf requires module and offset\n";
    }

    const uintptr_t base = find_module_base(module_it->second);
    if (base == 0) {
        return "error: target module not found: " + module_it->second + "\n";
    }

    const uintptr_t offset = parse_u64(offset_it->second);
    const uintptr_t address = base + offset;
    const std::string signature = signature_it == config.end() ? "void_noargs" : signature_it->second;

    std::ostringstream log;
    log << "trigger direct call module=" << module_it->second
        << " base=0x" << std::hex << base
        << " offset=0x" << offset
        << " address=0x" << address
        << " signature=" << signature;
    log_line(log.str());

    if (signature == "void_noargs") {
        using Fn = void (*)();
        reinterpret_cast<Fn>(address)();
        return "ok: called void_noargs entry\n";
    }

    if (signature == "bool_noargs") {
        using Fn = bool (*)();
        const bool value = reinterpret_cast<Fn>(address)();
        return std::string("ok: called bool_noargs entry result=") + (value ? "true\n" : "false\n");
    }

    if (signature == "void_this") {
        const auto object_it = config.find("object");
        if (object_it == config.end()) {
            return "error: void_this requires object=0x...\n";
        }
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(address)(reinterpret_cast<void*>(parse_u64(object_it->second)));
        return "ok: called void_this entry\n";
    }

    if (signature == "bool_this") {
        const auto object_it = config.find("object");
        if (object_it == config.end()) {
            return "error: bool_this requires object=0x...\n";
        }
        using Fn = bool (*)(void*);
        const bool value = reinterpret_cast<Fn>(address)(reinterpret_cast<void*>(parse_u64(object_it->second)));
        return std::string("ok: called bool_this entry result=") + (value ? "true\n" : "false\n");
    }

    if (signature == "void_this_null_i32") {
        const auto object_it = config.find("object");
        if (object_it == config.end()) {
            return "error: void_this_null_i32 requires object=0x...\n";
        }
        const auto arg2_it = config.find("arg2");
        const int arg2 = arg2_it == config.end() ? 0 : static_cast<int>(parse_u64(arg2_it->second));
        using Fn = void (*)(void*, void*, int);
        reinterpret_cast<Fn>(address)(reinterpret_cast<void*>(parse_u64(object_it->second)), nullptr, arg2);
        return "ok: called void_this_null_i32 entry\n";
    }

    if (signature == "bool_this_null_i32") {
        const auto object_it = config.find("object");
        if (object_it == config.end()) {
            return "error: bool_this_null_i32 requires object=0x...\n";
        }
        const auto arg2_it = config.find("arg2");
        const int arg2 = arg2_it == config.end() ? 0 : static_cast<int>(parse_u64(arg2_it->second));
        using Fn = bool (*)(void*, void*, int);
        const bool value = reinterpret_cast<Fn>(address)(reinterpret_cast<void*>(parse_u64(object_it->second)), nullptr, arg2);
        return std::string("ok: called bool_this_null_i32 entry result=") + (value ? "true\n" : "false\n");
    }

    if (signature == "async_glib_getter_field_null_i32") {
        const auto getter_it = config.find("getter_offset");
        const auto field_it = config.find("object_field");
        if (getter_it == config.end() || field_it == config.end()) {
            return "error: async_glib_getter_field_null_i32 requires getter_offset and object_field\n";
        }

        using IdleAddFull = unsigned int (*)(int, int (*)(void*), void*, void (*)(void*));
        auto* idle_add_full = reinterpret_cast<IdleAddFull>(dlsym(RTLD_DEFAULT, "g_idle_add_full"));
        if (!idle_add_full) {
            return "error: g_idle_add_full not found\n";
        }

        const auto arg2_it = config.find("arg2");
        const auto init_it = config.find("init_offset");
        auto* call = new AsyncGetterFieldCall{
            base + parse_u64(getter_it->second),
            init_it == config.end() ? 0 : base + parse_u64(init_it->second),
            address,
            parse_u64(field_it->second),
            arg2_it == config.end() ? 0 : static_cast<int>(parse_u64(arg2_it->second)),
        };
        const unsigned int source = idle_add_full(0, run_getter_field_call, call, destroy_async_call);
        return "ok: scheduled async_glib_getter_field_null_i32 source=" + std::to_string(source) + "\n";
    }

    return "error: unsupported signature: " + signature + "\n";
}

std::string handle_command(const std::string& raw) {
    const std::string command = trim(raw);
    if (command == "ping") {
        return "pong\n";
    }
    if (command == "status") {
        std::ostringstream out;
        out << "helper: injected\n";
        out << "pid: " << getpid() << "\n";
        out << "socket: " << socket_path() << "\n";
        out << "log: " << log_path() << "\n";
        out << "config: " << config_path() << "\n";
        return out.str();
    }
    if (command == "modules") {
        return module_dump();
    }
    if (command.rfind("scan_ptr ", 0) == 0) {
        return scan_pointer(parse_u64(trim(command.substr(9))));
    }
    if (command.rfind("scan_ptr_range ", 0) == 0) {
        std::istringstream input(command.substr(15));
        std::string value;
        std::string begin;
        std::string end;
        input >> value >> begin >> end;
        if (value.empty() || begin.empty() || end.empty()) {
            return "error: scan_ptr_range requires VALUE BEGIN END\n";
        }
        return scan_pointer_range(parse_u64(value), parse_u64(begin), parse_u64(end));
    }
    if (command == "trigger_screenshot") {
        return call_configured_entry();
    }
    return "error: unknown command\n";
}

void serve() {
    const std::string path = socket_path();
    unlink(path.c_str());

    int server = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server < 0) {
        log_line("socket() failed");
        return;
    }

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::snprintf(addr.sun_path, sizeof(addr.sun_path), "%s", path.c_str());

    if (bind(server, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        log_line("bind() failed: " + path);
        close(server);
        return;
    }

    chmod(path.c_str(), 0600);

    if (listen(server, 16) != 0) {
        log_line("listen() failed");
        close(server);
        return;
    }

    log_line("helper socket ready: " + path);

    while (g_running.load()) {
        int client = accept(server, nullptr, nullptr);
        if (client < 0) {
            continue;
        }

        char buffer[4096];
        const ssize_t n = read(client, buffer, sizeof(buffer) - 1);
        if (n > 0) {
            buffer[n] = '\0';
            std::string response;
            try {
                response = handle_command(buffer);
            } catch (const std::exception& error) {
                response = std::string("error: exception: ") + error.what() + "\n";
                log_line(response);
            } catch (...) {
                response = "error: unknown exception\n";
                log_line(response);
            }
            (void)write(client, response.data(), response.size());
        }
        close(client);
    }

    close(server);
    unlink(path.c_str());
}

__attribute__((constructor)) void on_load() {
    if (g_running.exchange(true)) {
        return;
    }
    log_line("wechat-shot-helper loaded");
    std::thread(serve).detach();
}

__attribute__((destructor)) void on_unload() {
    g_running.store(false);
    log_line("wechat-shot-helper unloaded");
}

} // namespace
