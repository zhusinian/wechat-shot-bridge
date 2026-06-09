#include "injector.h"

#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <string>
#include <sys/wait.h>

namespace {

std::string shell_quote(const std::string& value) {
    std::string quoted = "'";
    for (char ch : value) {
        if (ch == '\'') {
            quoted += "'\\''";
        } else {
            quoted += ch;
        }
    }
    quoted += "'";
    return quoted;
}

} // namespace

InjectionResult inject_with_gdb(int pid, const std::string& shared_object_path) {
    InjectionResult result;

    std::ostringstream command;
    command << "gdb -q -n -batch "
            << "-p " << pid << ' '
            << "-ex " << shell_quote("set pagination off") << ' '
            << "-ex " << shell_quote("set confirm off") << ' '
            << "-ex " << shell_quote("call (void*)dlopen(\"" + shared_object_path + "\", 2)") << ' '
            << "-ex " << shell_quote("detach") << ' '
            << "-ex " << shell_quote("quit")
            << " 2>&1";

    FILE* pipe = popen(command.str().c_str(), "r");
    if (!pipe) {
        result.output = "failed to start gdb";
        return result;
    }

    char buffer[4096];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        result.output += buffer;
    }

    const int status = pclose(pipe);
    if (WIFEXITED(status)) {
        result.exit_code = WEXITSTATUS(status);
    } else {
        result.exit_code = status;
    }

    result.ok = result.exit_code == 0 &&
                result.output.find("Could not attach to process") == std::string::npos &&
                result.output.find("No symbol \"dlopen\"") == std::string::npos &&
                result.output.find("The program is not being run") == std::string::npos &&
                result.output.find("ptrace:") == std::string::npos;
    return result;
}
