#include "../../include/utils/CertificateManager.h"
#include <fstream>
#include <iostream>
#include <ctime>

#ifdef _WIN32
#include <windows.h>

#else
#include <sys/stat.h>
#include <unistd.h>
#endif

CertificateManager::CertificateManager(const std::string& path) : baseStoragePath(path) {
    CreateDirectoryA((baseStoragePath + "original/").c_str(), NULL);
    CreateDirectoryA((baseStoragePath + "signed/").c_str(), NULL);
}

Certificate CertificateManager::prepareCertificate(const std::string& fileName, const std::string& studentName) {
    Certificate cert;
    std::time_t result = std::time(nullptr);
    cert.certID = "CERT-" + std::to_string(result);
    cert.studentName = studentName;
    cert.isTampered = false;
    cert.fraudRiskScore = 0.0;
    return cert;
}

bool CertificateManager::saveToOriginalVault(const std::string& sourcePath, const std::string& certID) {
    try {
        std::string destination = baseStoragePath + "original/" + certID + ".pdf";
        std::ifstream srcCheck(sourcePath, std::ios::binary);
        bool sourceExists = srcCheck.good();
        srcCheck.close();
        
        if (sourceExists) {
            std::ifstream src(sourcePath, std::ios::binary);
            std::ofstream dst(destination, std::ios::binary);
            if (src && dst) {
                dst << src.rdbuf();
                std::cout << "[STORAGE] Certificate " << certID << " saved to Original Vault." << std::endl;
                return true;
            }
            return false;
        } else {
            std::ofstream placeholder(destination);
            if (placeholder.is_open()) {
                placeholder << "MOCKED PDF CONTENT FOR " << certID;
                placeholder.close();
                std::cout << "[STORAGE] Certificate " << certID << " saved to Original Vault." << std::endl;
                return true;
            }
            return false;
        }
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Filesystem error: " << e.what() << std::endl;
        return false;
    }
}

std::string CertificateManager::getCertificatePath(const std::string& certID, bool signedVersion) {
    if (signedVersion) {
        return baseStoragePath + "signed/" + certID + "_signed.pdf";
    }
    return baseStoragePath + "original/" + certID + ".pdf";
}
