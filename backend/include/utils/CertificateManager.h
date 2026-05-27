#ifndef CERTIFICATE_MANAGER_H
#define CERTIFICATE_MANAGER_H

#include <string>
#include <vector>
#include "../models/Certificate.h"

/**
 * @brief Manages the Physical Storage of Certificates.
 * 
 * Handles saving original PDFs, generating unique IDs, 
 * and retrieving file paths for forensic analysis.
 */
class CertificateManager {
private:
    std::string baseStoragePath;

public:
    /**
     * @brief Constructor sets up the vault paths.
     * @param path The root storage directory.
     */
    CertificateManager(const std::string& path = "storage/certificates/");

    /**
     * @brief Prepares a new certificate record from an uploaded file.
     * @param fileName The name of the uploaded PDF.
     * @param studentName Name of the student.
     * @return A Certificate object ready for signing and blockchain entry.
     */
    Certificate prepareCertificate(const std::string& fileName, const std::string& studentName);

    /**
     * @brief Saves a file to the original certificate vault.
     * @param sourcePath Path to the temporary uploaded file.
     * @param certID The unique ID generated for this certificate.
     * @return true if saved successfully.
     */
    bool saveToOriginalVault(const std::string& sourcePath, const std::string& certID);

    /**
     * @brief Gets the absolute path of a certificate in the vault.
     * @param certID The certificate ID.
     * @param signedVersion If true, returns path to the signed/QR version.
     */
    std::string getCertificatePath(const std::string& certID, bool signedVersion = false);
};

#endif // CERTIFICATE_MANAGER_H
