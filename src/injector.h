#pragma once

#include <string>

struct InjectionResult {
    bool ok = false;
    int exit_code = -1;
    std::string output;
};

InjectionResult inject_with_gdb(int pid, const std::string& shared_object_path);
