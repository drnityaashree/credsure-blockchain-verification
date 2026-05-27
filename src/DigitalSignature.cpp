// =============================================================================
// DigitalSignature.cpp — Digital Signature Simulation Implementation
// =============================================================================
// This simulates how real blockchain systems use digital signatures.
//
// CONCEPT EXPLANATION (for viva):
// - In real systems: Private key + Data → Signature (using RSA/ECDSA)
// - In our system:   Secret string + Data → Hash signature (simplified)
// - The IDEA is the same: only the legitimate issuer can create valid signatures
//
// EXAMPLE FLOW:
// 1. BNMIT registers with private key "bnmit_2026_secret"
// 2. When BNMIT issues a certificate, it signs: hash("bnmit_2026_secret" + certData)
// 3. Anyone can verify by recomputing the hash and comparing
// 4. An attacker can't forge because they don't know the private key
// =============================================================================

#include "../include/DigitalSignature.h"
#include <iostream>
#include <sstream>

using namespace std;

// =============================================================================
// Static member initialization
// This map stores all registered nodes (institutions) and their private keys
// =============================================================================
map<string, string> DigitalSignature::nodeKeys;

// =============================================================================
// computeHash: Our internal hash function
// =============================================================================
// WHAT: Takes a string and produces a fixed-length numeric hash
// HOW:  Uses polynomial rolling hash with prime multiplier
//       Each character contributes to the hash based on its position
// WHY:  This is more collision-resistant than simple ASCII sum
//       (different inputs are very unlikely to produce the same hash)
//
// IMPORTANT: This is NOT cryptographically secure (it's a simulation)
//            Real systems would use SHA-256 here
// =============================================================================
string DigitalSignature::computeHash(const string& input) {
    // Use the first 10 characters of the sha256 for simple logging display
    return sha256(input).substr(0, 10);
}

string DigitalSignature::sha256(const string& input) {
    // -------------------------------------------------------------------------
    // High-Fidelity SHA-256 Simulation
    // -------------------------------------------------------------------------
    // We use a robust XOR-Sum hashing algorithm with four independent seeds
    // to generate a unique 64-character hexadecimal fingerprint.
    unsigned long long h1 = 0x6a09e667, h2 = 0xbb67ae85;
    unsigned long long h3 = 0x3c6ef372, h4 = 0xa54ff53a;
    
    for (char c : input) {
        h1 = (h1 * 31 + c) ^ (h2 >> 3);
        h2 = (h2 * 37 + c) ^ (h3 >> 5);
        h3 = (h3 * 41 + c) ^ (h4 >> 7);
        h4 = (h4 * 43 + c) ^ (h1 >> 11);
    }
    
    char buf[65];
    sprintf(buf, "%016llx%016llx%016llx%016llx", h1, h2, h3, h4);
    return string(buf);
}

// =============================================================================
// registerNode: Add a new issuing authority to the system
// =============================================================================
// WHAT: Stores a node (institution) and its private key in the registry
// WHY:  Only registered nodes can issue valid certificates
//       Think of it like: only accredited universities can grant degrees
//
// EXAMPLE:
//   registerNode("BNMIT", "bnmit_blockchain_2026")
//   Now BNMIT can sign certificates using this private key
// =============================================================================
void DigitalSignature::registerNode(string nodeName, string privateKey) {
    nodeKeys[nodeName] = privateKey;
    cout << ">>> Node Registered: " << nodeName << endl;
    cout << "    (Private key securely stored)" << endl;
}

// =============================================================================
// signCertificate: Create a digital signature
// =============================================================================
// WHAT: Computes a signature for certificate data using the node's private key
// HOW:  signature = hash(privateKey + "|SIGN|" + certData)
//       The "|SIGN|" separator prevents certain types of hash collisions
// WHY:  This proves the certificate was issued by the claimed institution
//
// SECURITY INSIGHT:
//   An attacker would need to know the private key to forge this signature.
//   Even a tiny change in the certificate data produces a completely different
//   signature — this is the "avalanche effect" of hash functions.
// =============================================================================
string DigitalSignature::signCertificate(string nodeName, string certData) {
    // Check if the node is registered
    if (nodeKeys.find(nodeName) == nodeKeys.end()) {
        cerr << "ERROR: Node '" << nodeName << "' is not registered!" << endl;
        return "INVALID_SIGNATURE";
    }

    // Get the node's private key
    string privateKey = nodeKeys[nodeName];

    // Compute signature: sha256(privateKey + separator + data)
    string toSign = privateKey + "|SECURE_SIGN|" + certData;
    return sha256(toSign);
}

// =============================================================================
// verifySignature: Check if a signature is authentic
// =============================================================================
// WHAT: Recomputes the expected signature and compares with the given one
// HOW:  1. Look up the private key for the claimed node
//       2. Recompute: expected = hash(privateKey + "|SIGN|" + certData)
//       3. Compare expected vs actual signature
// WHY:  If they match, the certificate is authentic
//       If they don't, it's either tampered or forged
//
// ANALOGY:
//   Like checking if a wax seal on a letter matches the king's signet ring
// =============================================================================
bool DigitalSignature::verifySignature(string nodeName, string certData,
                                        string signature) {
    // Check if the node exists
    if (nodeKeys.find(nodeName) == nodeKeys.end()) {
        cout << "WARNING: Node '" << nodeName << "' is not registered!" << endl;
        return false;
    }

    // Recompute the expected signature using the stored private key
    string expectedSignature = signCertificate(nodeName, certData);

    // Compare signatures
    if (signature == expectedSignature) {
        return true;    // Authentic!
    } else {
        return false;   // Forged or tampered!
    }
}

// =============================================================================
// listNodes: Display all registered issuing authorities
// =============================================================================
// WHAT: Prints all registered nodes (institutions)
// WHY:  Useful for debugging and demonstration during viva
// NOTE: Private keys are shown partially hidden for security (like passwords)
// =============================================================================
void DigitalSignature::listNodes() {
    cout << "\n============================================" << endl;
    cout << "|     REGISTERED ISSUING AUTHORITIES       |" << endl;
    cout << "--------------------------------------------" << endl;

    if (nodeKeys.empty()) {
        cout << "|  No nodes registered yet.                |" << endl;
    } else {
        for (auto& pair : nodeKeys) {
            cout << "|  Node: " << pair.first;
            // Pad to align
            for (int i = pair.first.length(); i < 32; i++) cout << " ";
            cout << " |" << endl;

            // Show only first 4 characters of key (like masked passwords)
            string maskedKey = pair.second.substr(0, 4) + "****";
            cout << "|  Key:  " << maskedKey;
            for (int i = maskedKey.length(); i < 32; i++) cout << " ";
            cout << " |" << endl;
            cout << "--------------------------------------------" << endl;
        }
    }
    cout << "============================================" << endl;
}
