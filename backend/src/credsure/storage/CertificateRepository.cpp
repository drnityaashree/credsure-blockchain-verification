#include <credsure/storage/CertificateRepository.h>

#include <direct.h>
#include <fstream>

namespace credsure {
namespace storage {

CertificateRepository::CertificateRepository(const std::string& filePath)
    : filePath_(filePath) {}

bool CertificateRepository::save(const models::Certificate& certificate) const {
    _mkdir("storage");
    _mkdir("storage/blockchain");

    auto certificates = loadAll();
    std::vector<models::Certificate> updated;
    for (const auto& existing : certificates) {
        if (existing.certID != certificate.certID) {
            updated.push_back(existing);
        }
    }
    updated.push_back(certificate);

    std::ofstream out(filePath_, std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }

    for (const auto& item : updated) {
        out << item.serialize() << "\n";
    }
    return true;
}

std::vector<models::Certificate> CertificateRepository::loadAll() const {
    std::vector<models::Certificate> certificates;
    std::ifstream in(filePath_);
    std::string line;

    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }

        try {
            certificates.push_back(models::Certificate::deserialize(line));
        } catch (...) {
            // Ignore malformed records so one damaged line does not stop verification.
        }
    }

    return certificates;
}

bool CertificateRepository::findById(
    const std::string& certID,
    models::Certificate& certificate) const {
    const auto certificates = loadAll();
    for (auto it = certificates.rbegin(); it != certificates.rend(); ++it) {
        const auto& candidate = *it;
        if (candidate.certID == certID) {
            certificate = candidate;
            return true;
        }
    }
    return false;
}

} // namespace storage
} // namespace credsure
