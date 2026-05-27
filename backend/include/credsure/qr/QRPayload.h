#ifndef CREDSURE_QR_PAYLOAD_H
#define CREDSURE_QR_PAYLOAD_H

#include <string>
#include <credsure/models/Certificate.h>

namespace credsure {
namespace qr {

class QRPayload {
public:
    static std::string create(const models::Certificate& certificate);
    static bool writePayloadFile(
        const models::Certificate& certificate,
        const std::string& directory = "storage/qr_codes");
};

} // namespace qr
} // namespace credsure

#endif
