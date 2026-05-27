#ifndef CREDSURE_ISSUER_TRUSTED_ISSUER_H
#define CREDSURE_ISSUER_TRUSTED_ISSUER_H

#include <string>
#include <vector>

namespace credsure {
namespace issuer {

struct TrustedIssuer {
    std::string issuerID;
    std::string issuerName;
    std::string issuerType;
    bool trusted{false};
    std::string publicKey;
    std::string privateKey;
    int issuedCount{0};
};

class IssuerRegistry {
public:
    static std::vector<TrustedIssuer> trustedIssuers();
    static bool findById(const std::string& issuerID, TrustedIssuer& issuer);
    static bool findByName(const std::string& issuerName, TrustedIssuer& issuer);
    static bool isTrusted(const std::string& issuerID);
};

} // namespace issuer
} // namespace credsure

#endif
