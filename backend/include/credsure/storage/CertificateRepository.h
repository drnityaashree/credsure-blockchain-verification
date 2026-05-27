#ifndef CREDSURE_STORAGE_CERTIFICATE_REPOSITORY_H
#define CREDSURE_STORAGE_CERTIFICATE_REPOSITORY_H

#include <string>
#include <vector>
#include <credsure/models/Certificate.h>

namespace credsure {
namespace storage {

class CertificateRepository {
private:
    std::string filePath_;

public:
    explicit CertificateRepository(
        const std::string& filePath = "storage/blockchain/certificates.ledger");

    bool save(const models::Certificate& certificate) const;
    std::vector<models::Certificate> loadAll() const;
    bool findById(const std::string& certID, models::Certificate& certificate) const;
};

} // namespace storage
} // namespace credsure

#endif
