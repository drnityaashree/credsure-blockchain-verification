#include <credsure/issuer/TrustedIssuer.h>

#include <algorithm>

namespace credsure {
namespace issuer {

namespace {

std::string normalized(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    value.erase(std::remove_if(value.begin(), value.end(), [](unsigned char ch) {
        return ch == ' ' || ch == '.' || ch == '-' || ch == '_';
    }), value.end());
    return value;
}

TrustedIssuer makeIssuer(const std::string& id,
                         const std::string& name,
                         const std::string& type) {
    const std::string key = "ISSUER_KEY_" + id;
    return {id, name, type, true, key, key, 0};
}

} // namespace

std::vector<TrustedIssuer> IssuerRegistry::trustedIssuers() {
    return {
        makeIssuer("BNMIT", "BNMIT", "UNIVERSITY"),
        makeIssuer("NPTEL", "NPTEL", "ONLINE_PLATFORM"),
        makeIssuer("COURSERA", "Coursera", "ONLINE_PLATFORM"),
        makeIssuer("UDEMY", "Udemy", "ONLINE_PLATFORM"),
        makeIssuer("EDX", "edX", "ONLINE_PLATFORM"),
        makeIssuer("INFOSYS", "Infosys", "ONLINE_PLATFORM"),
        makeIssuer("SPRINGBOARD", "Infosys Springboard", "ONLINE_PLATFORM")
    };
}

bool IssuerRegistry::findById(const std::string& issuerID, TrustedIssuer& issuer) {
    const auto target = normalized(issuerID);
    for (const auto& candidate : trustedIssuers()) {
        if (normalized(candidate.issuerID) == target) {
            issuer = candidate;
            return true;
        }
    }
    return false;
}

bool IssuerRegistry::findByName(const std::string& issuerName, TrustedIssuer& issuer) {
    const auto target = normalized(issuerName);
    for (const auto& candidate : trustedIssuers()) {
        if (target.find(normalized(candidate.issuerName)) != std::string::npos ||
            normalized(candidate.issuerName).find(target) != std::string::npos) {
            issuer = candidate;
            return true;
        }
    }
    return false;
}

bool IssuerRegistry::isTrusted(const std::string& issuerID) {
    TrustedIssuer issuer;
    return findById(issuerID, issuer) && issuer.trusted;
}

} // namespace issuer
} // namespace credsure
