#ifndef CREDSURE_SECURITY_HASH_ENGINE_H
#define CREDSURE_SECURITY_HASH_ENGINE_H

#include <string>

namespace credsure {
namespace security {

class HashEngine {
public:
    static std::string SHA256(const std::string& input);
    static std::string SHA256File(const std::string& filePath);
};

} // namespace security
} // namespace credsure

#endif
