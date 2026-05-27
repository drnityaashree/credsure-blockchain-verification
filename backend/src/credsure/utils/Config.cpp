#include <credsure/utils/Config.h>

namespace credsure {
namespace utils {

struct Config::Impl {
    int blockchainDifficulty{3};
    std::string certificatesStoragePath{"storage/certificates/originals"};
};

Config::Config() : pImpl_(new Impl()) {}
Config::~Config() = default;

Config& Config::getInstance() {
    static Config instance;
    return instance;
}

bool Config::load(const std::string&) {
    return true;
}

int Config::getBlockchainDifficulty() const {
    return pImpl_->blockchainDifficulty;
}

std::string Config::getCertificatesStoragePath() const {
    return pImpl_->certificatesStoragePath;
}

} // namespace utils
} // namespace credsure
