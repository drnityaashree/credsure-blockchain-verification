#include <credsure/qr/QRPayload.h>

#include <direct.h>
#include <fstream>

namespace credsure {
namespace qr {

std::string QRPayload::create(const models::Certificate& certificate) {
    return "CREDSURE|CERT_ID=" + certificate.certID +
           "|HASH=" + certificate.pdfHash +
           "|SIGNATURE=" + certificate.signature;
}

bool QRPayload::writePayloadFile(
    const models::Certificate& certificate,
    const std::string& directory) {
    _mkdir("storage");
    _mkdir(directory.c_str());

    const std::string path = directory + "/" + certificate.certID + ".qrpayload";
    std::ofstream out(path);
    if (!out.is_open()) {
        return false;
    }

    out << create(certificate) << "\n";
    return true;
}

} // namespace qr
} // namespace credsure
