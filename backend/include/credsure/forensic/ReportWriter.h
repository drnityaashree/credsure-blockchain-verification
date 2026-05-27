#ifndef CREDSURE_FORENSIC_REPORT_WRITER_H
#define CREDSURE_FORENSIC_REPORT_WRITER_H

#include <string>
#include <credsure/verification/VerificationEngine.h>

namespace credsure {
namespace forensic {

class ReportWriter {
public:
    static std::string writeTextReport(
        const verification::VerificationResult& result,
        const std::string& certID,
        const std::string& directory = "forensic/reports");
};

} // namespace forensic
} // namespace credsure

#endif
