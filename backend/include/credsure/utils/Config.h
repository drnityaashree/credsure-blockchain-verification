#ifndef CREDSURE_UTILS_CONFIG_H
#define CREDSURE_UTILS_CONFIG_H

#include <string>
#include <memory>

namespace credsure {
namespace utils {

class Config {
private:
    struct Impl;
    std::unique_ptr<Impl> pImpl_;
    Config();
public:
    ~Config();
    static Config& getInstance();
    bool load(const std::string& filePath = "config/settings.json");
    int getBlockchainDifficulty() const;
    std::string getCertificatesStoragePath() const;
};

} // namespace utils
} // namespace credsure

#endif
