#pragma once

#include <unistd.h>

#include <climits>
#include <string>



// a module sits next to the test program in the build tree and in ../modules once installed
inline std::string module_path(std::string const & name)
{
    char exe[PATH_MAX];
    ssize_t const len = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
    std::string dir = len > 0 ? std::string(exe, len) : std::string("./x");
    dir.erase(dir.rfind('/') + 1);
    if (access((dir + name).c_str(), R_OK) == 0)
        return dir + name;
    return dir + "../modules/" + name;
}
