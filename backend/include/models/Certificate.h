#ifndef CERTIFICATE_H
#define CERTIFICATE_H

#include <string>
#include <vector>

/**
 * @brief Represents a single certificate in the CredSure system.
 * 
 * This model stores the core metadata of a certificate along with the 
 * cryptographic identifiers used for forgery detection.
 */
struct Certificate {
    // Unique Identification
    std::string certID;         // Unique UUID or Serial Number
    
    // Certificate Metadata
    std::string studentName;
    std::string universityName;
    std::string degreeType;     // e.g., B.E., M.Tech, PhD
    std::string major;          // e.g., Computer Science
    std::string issueDate;      // ISO format YYYY-MM-DD
    std::string gpa;            // Stored as string to prevent floating point precision issues
    
    // Cryptographic Security
    std::string pdfHash;        // SHA-256 of the original PDF content
    std::string signature;      // Digital signature created with University's Private Key
    std::string publicKey;      // Public Key of the issuing university for verification
    
    // Forensic Status (Used during real-time verification)
    bool isTampered;
    double fraudRiskScore;

    // Helper to represent the certificate as a single string for hashing
    std::string toString() const {
        return certID + studentName + universityName + degreeType + major + issueDate + gpa + pdfHash + signature;
    }
};

#endif // CERTIFICATE_H
