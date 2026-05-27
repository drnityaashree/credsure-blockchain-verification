// =============================================================================
// FraudDetector.h — Advanced Fraud Detection System
// =============================================================================
// WHAT: Detects various types of certificate fraud in the blockchain
// WHY:  A blockchain system must be able to detect:
//       1. Duplicate certificate IDs (same ID used twice)
//       2. Duplicate student+degree combinations (same person, same degree)
//       3. Tampered blocks (someone modified data after mining)
//       4. Broken chain links (blocks don't connect properly)
// HOW:  Scans the entire blockchain and runs multiple detection algorithms
//
// REAL-WORLD IMPORTANCE:
//   Fake degrees are a billion-dollar problem globally.
//   This system catches fraudsters who try to:
//   - Clone someone else's certificate
//   - Issue the same degree twice
//   - Modify certificate details after issuance
// =============================================================================

#ifndef FRAUD_DETECTOR_H
#define FRAUD_DETECTOR_H

#include <string>
#include <vector>
#include "Block.h"

using namespace std;

// Structure to hold fraud report details
struct FraudReport {
    string type;        // Type of fraud detected
    string details;     // Detailed description
    int blockIndex;     // Which block is suspicious
    string severity;    // "HIGH", "MEDIUM", "LOW"
};

class FraudDetector {
public:
    // -------------------------------------------------------------------------
    // runFullScan: Perform comprehensive fraud analysis on the blockchain
    // Runs ALL detection algorithms and returns a list of fraud reports
    // -------------------------------------------------------------------------
    static vector<FraudReport> runFullScan(vector<Block>& chain);

    // -------------------------------------------------------------------------
    // detectDuplicateIDs: Find certificates with the same unique ID
    // This is the most basic fraud — two certificates claiming the same ID
    // -------------------------------------------------------------------------
    static vector<FraudReport> detectDuplicateIDs(vector<Block>& chain);

    // -------------------------------------------------------------------------
    // detectDuplicateStudentDegree: Find same student with same degree
    // Catches: "John already has a BE from BNMIT, why is there another?"
    // -------------------------------------------------------------------------
    static vector<FraudReport> detectDuplicateStudentDegree(vector<Block>& chain);

    // -------------------------------------------------------------------------
    // detectTampering: Check if any block's data has been modified
    // Recomputes hash and compares — any change means tampering!
    // -------------------------------------------------------------------------
    static vector<FraudReport> detectTampering(vector<Block>& chain);

    // -------------------------------------------------------------------------
    // detectChainBreaks: Check if the chain links are intact
    // Each block's prevHash must match the previous block's currentHash
    // -------------------------------------------------------------------------
    static vector<FraudReport> detectChainBreaks(vector<Block>& chain);

    // -------------------------------------------------------------------------
    // detectTamperingDetailed: Check exactly WHICH field was modified
    // Compares current chain with a snapshot to identify specific changes
    // -------------------------------------------------------------------------
    static vector<FraudReport> detectTamperingDetailed(vector<Block>& currentChain);

    // -------------------------------------------------------------------------
    // writeAuditLog: Record security events to data/audit_log.txt
    // -------------------------------------------------------------------------
    static void writeAuditLog(const string& eventType, int blockIndex, const string& details);

    // -------------------------------------------------------------------------
    // printFraudReport: Display all fraud findings in a formatted report
    // -------------------------------------------------------------------------
    static void printFraudReport(vector<FraudReport>& reports);

    // -------------------------------------------------------------------------
    // generateJSONReport: Output findings in JSON format for web integration
    // -------------------------------------------------------------------------
    static void generateJSONReport(vector<Block>& chain);

    // -------------------------------------------------------------------------
    // getHealthScore: Calculate blockchain integrity percentage
    // -------------------------------------------------------------------------
    static int calculateHealthScore(vector<Block>& chain, vector<FraudReport>& reports);
};

#endif
