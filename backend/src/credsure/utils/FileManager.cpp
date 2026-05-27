#include <credsure/utils/FileManager.h>

#include <cstdio>
#include <direct.h>
#include <fstream>
#include <sys/stat.h>

namespace credsure {
namespace utils {

bool FileManager::createDirectory(const std::string& path) {
    return _mkdir(path.c_str()) == 0 || fileExists(path);
}

bool FileManager::fileExists(const std::string& path) {
    struct stat buffer {};
    return stat(path.c_str(), &buffer) == 0;
}

bool FileManager::copyFile(const std::string& src, const std::string& dst) {
    std::ifstream in(src, std::ios::binary);
    std::ofstream out(dst, std::ios::binary);
    if (!in.is_open() || !out.is_open()) {
        return false;
    }
    out << in.rdbuf();
    return true;
}

std::vector<char> FileManager::readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return std::vector<char>(
        std::istreambuf_iterator<char>(in),
        std::istreambuf_iterator<char>());
}

bool FileManager::writeFile(const std::string& path, const std::vector<char>& data) {
    std::ofstream out(path, std::ios::binary);
    if (!out.is_open()) {
        return false;
    }
    out.write(data.data(), static_cast<std::streamsize>(data.size()));
    return true;
}

} // namespace utils
} // namespace credsure
