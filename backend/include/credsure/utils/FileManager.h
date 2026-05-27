#ifndef CREDSURE_UTILS_FILE_MANAGER_H
#define CREDSURE_UTILS_FILE_MANAGER_H

#include <string>
#include <vector>

namespace credsure {
namespace utils {

class FileManager {
public:
    static bool createDirectory(const std::string& path);
    static bool fileExists(const std::string& path);
    static bool copyFile(const std::string& src, const std::string& dst);
    static std::vector<char> readFile(const std::string& path);
    static bool writeFile(const std::string& path, const std::vector<char>& data);
};

} // namespace utils
} // namespace credsure

#endif
