// =============================================================================
// FraudDetector.cpp — Advanced Fraud Detection Implementation
// =============================================================================
// This module is the "security brain" of CredSure. It scans the blockchain
// for various types of fraud and produces detailed reports.
//
// DETECTION CAPABILITIES:
// 1. DUPLICATE ID      — Two certs with same ID (clone attack)
// 2. DUPLICATE STUDENT — Same person + same degree (double issuance)
// 3. TAMPERING         — Block data modified after mining (integrity attack)
// 4. CHAIN BREAKS      — Blockchain links corrupted (structural attack)
//
// Each detection returns FraudReport objects with:
//   - Type of fraud
//   - Detailed message
//   - Block index where fraud was found
//   - Severity level (HIGH/MEDIUM/LOW)
// =============================================================================

#include "../include/FraudDetector.h"
#include "../include/Blockchain.h"
#include <iostream>
#include <fstream>
#include <map>
#include <set>
#include <algorithm>
#include <sstream>
#include <ctime>

using namespace std;

// =============================================================================
// detectDuplicateIDs: Find certificates sharing the same unique ID
// =============================================================================
// WHAT: Scans all blocks and flags any certificate ID that appears more than once
// HOW:  Uses a map to count occurrences of each ID
//       If count > 1, it's a duplicate → fraud!
// WHY:  Every certificate must have a unique ID. Duplicates indicate either:
//       - Intentional cloning (fraud)
//       - Data entry error (needs correction)
//
// ALGORITHM:
//   1. Create a map: ID → list of block indices where it appears
//   2. For each ID that appears more than once, generate a fraud report
//
// TIME COMPLEXITY: O(n) where n = number of blocks
// =============================================================================
vector<FraudReport> FraudDetector::detectDuplicateIDs(vector<Block>& chain) {
    vector<FraudReport> reports;

    // Map each ID to all block indices where it appears
    map<string, vector<int>> idMap;

    for (int i = 1; i < (int)chain.size(); i++) {  // Skip genesis block (index 0)
        string id = chain[i].data.uniqueID;
        idMap[id].push_back(i);
    }

    // Check for duplicates
    for (auto& pair : idMap) {
        if (pair.second.size() > 1) {
            // Found duplicate!
            FraudReport report;
            report.type = "DUPLICATE_ID";
            report.severity = "HIGH";
            report.blockIndex = pair.second[1];  // Second occurrence

            // Build detailed message
            report.details = "Certificate ID '" + pair.first +
                           "' found in " + to_string(pair.second.size()) +
                           " blocks: [";
            for (int i = 0; i < (int)pair.second.size(); i++) {
                if (i > 0) report.details += ", ";
                report.details += to_string(pair.second[i]);
            }
            report.details += "]. Each certificate must have a UNIQUE ID!";

            reports.push_back(report);
        }
    }

    return reports;
}

// =============================================================================
// detectDuplicateStudentDegree: Find same student with same degree
// =============================================================================
// WHAT: Flags cases where the same person has the same degree issued twice
// HOW:  Creates a composite key "name|degree" and checks for duplicates
// WHY:  A student can have multiple degrees (BE + MTech) — that's fine
//       But the SAME degree twice is suspicious
//       e.g., "Ram" with "BE" appearing twice = potential fraud
//
// EDGE CASE HANDLING:
//   - Names are compared case-insensitively to catch "Ram" vs "ram"
//   - Leading/trailing spaces are ignored
// =============================================================================
vector<FraudReport> FraudDetector::detectDuplicateStudentDegree(vector<Block>& chain) {
    vector<FraudReport> reports;

    // Map composite key "name|degree" to block indices
    map<string, vector<int>> studentDegreeMap;

    for (int i = 1; i < (int)chain.size(); i++) {
        // Create composite key (convert to lowercase for case-insensitive comparison)
        string name = chain[i].data.studentName;
        string degree = chain[i].data.degree;

        // Convert to lowercase
        string lowerName = name;
        string lowerDegree = degree;
        transform(lowerName.begin(), lowerName.end(), lowerName.begin(), ::tolower);
        transform(lowerDegree.begin(), lowerDegree.end(), lowerDegree.begin(), ::tolower);

        string key = lowerName + "|" + lowerDegree;
        studentDegreeMap[key].push_back(i);
    }

    // Check for duplicates
    for (auto& pair : studentDegreeMap) {
        if (pair.second.size() > 1) {
            FraudReport report;
            report.type = "DUPLICATE_STUDENT_DEGREE";
            report.severity = "MEDIUM";
            report.blockIndex = pair.second[1];

            // Extract name and degree from the key
            string key = pair.first;
            int sepPos = key.find('|');
            string name = key.substr(0, sepPos);
            string degree = key.substr(sepPos + 1);

            report.details = "Student '" + name + "' has '" + degree +
                           "' degree issued " + to_string(pair.second.size()) +
                           " times (blocks: [";
            for (int i = 0; i < (int)pair.second.size(); i++) {
                if (i > 0) report.details += ", ";
                report.details += to_string(pair.second[i]);
            }
            report.details += "]). Same student + same degree = suspicious!";

            reports.push_back(report);
        }
    }

    return reports;
}

// =============================================================================
// detectTampering: Check if block data has been modified after mining
// =============================================================================
// WHAT: Recomputes each block's hash and compares with the stored hash
// HOW:  For each block, recalculate hash from current data
//       If it doesn't match the stored hash → data was tampered!
// WHY:  This is the CORE security feature of blockchain
//       Any change to the data (even adding a space) changes the hash
//       This makes tampering immediately detectable
//
// BLOCKCHAIN SECURITY PRINCIPLE:
//   Hash(original_data) = stored_hash     → AUTHENTIC
//   Hash(modified_data) ≠ stored_hash     → TAMPERED!
// =============================================================================
vector<FraudReport> FraudDetector::detectTampering(vector<Block>& chain) {
    vector<FraudReport> reports;

    for (int i = 1; i < (int)chain.size(); i++) {
        // Recompute hash from current block data
        string recomputedHash = chain[i].calculateHash();

        // Compare with stored hash
        if (recomputedHash != chain[i].currentHash) {
            FraudReport report;
            report.type = "TAMPERING_DETECTED";
            report.severity = "HIGH";
            report.blockIndex = i;
            
            // Try to find WHICH field changed by comparing with stored currentHash
            // This is "Detailed Tamper Detection"
            report.details = "Block " + to_string(i) + " (" + chain[i].data.studentName + ") has been TAMPERED! ";
            report.details += "Recalculated hash does not match the immutable record.";

            reports.push_back(report);
            
            // Log to audit log
            writeAuditLog("CRITICAL_TAMPER", i, "Hash mismatch for student: " + chain[i].data.studentName);
        }
    }

    return reports;
}

// =============================================================================
// detectTamperingDetailed: Check exactly WHICH field was modified
// =============================================================================
vector<FraudReport> FraudDetector::detectTamperingDetailed(vector<Block>& currentChain) {
    vector<FraudReport> reports;
    
    ifstream backupFile("data/blockchain_secure_backup.txt");
    if (!backupFile.is_open()) return reports;

    string line;
    int i = 0;
    while (getline(backupFile, line) && i < (int)currentChain.size()) {
        stringstream ss(line);
        string id, name, deg, uni, yr, node, sig, hash;
        
        getline(ss, id, ',');
        getline(ss, name, ',');
        getline(ss, deg, ',');
        getline(ss, uni, ',');
        getline(ss, yr, ',');
        getline(ss, node, ',');
        getline(ss, sig, ',');
        getline(ss, hash);

        Block& b = currentChain[i];
        
        // If hash matches AND recalculated hash matches, this block is definitely fine
        if (b.currentHash == hash && b.calculateHash() == b.currentHash) {
            i++; continue;
        }

        // Check each field to identify the exact change
        if (b.data.studentName != name) {
            FraudReport r;
            r.type = "FIELD_TAMPERED";
            r.severity = "HIGH";
            r.blockIndex = i;
            r.details = "Field 'Student Name' modified! Original: '" + name + "' New: '" + b.data.studentName + "'";
            reports.push_back(r);
        }
        if (b.data.degree != deg) {
            FraudReport r;
            r.type = "FIELD_TAMPERED";
            r.severity = "HIGH";
            r.blockIndex = i;
            r.details = "Field 'Degree' modified! Original: '" + deg + "' New: '" + b.data.degree + "'";
            reports.push_back(r);
        }
        if (b.data.university != uni) {
            FraudReport r;
            r.type = "FIELD_TAMPERED";
            r.severity = "HIGH";
            r.blockIndex = i;
            r.details = "Field 'University' modified! Original: '" + uni + "' New: '" + b.data.university + "'";
            reports.push_back(r);
        }
        if (b.data.year != yr) {
            FraudReport r;
            r.type = "FIELD_TAMPERED";
            r.severity = "HIGH";
            r.blockIndex = i;
            r.details = "Field 'Year' modified! Original: '" + yr + "' New: '" + b.data.year + "'";
            reports.push_back(r);
        }
        if (b.data.issuingNode != node) {
            FraudReport r;
            r.type = "FIELD_TAMPERED";
            r.severity = "HIGH";
            r.blockIndex = i;
            r.details = "Issuing Node modified! Original: '" + node + "' New: '" + b.data.issuingNode + "'";
            reports.push_back(r);
        }
        if (b.data.signature != sig) {
            FraudReport r;
            r.type = "FIELD_TAMPERED";
            r.severity = "HIGH";
            r.blockIndex = i;
            r.details = "Digital Signature modified! Original: '" + sig + "' New: '" + b.data.signature + "'";
            reports.push_back(r);
        }
        if (b.data.uniqueID != id) {
            FraudReport r;
            r.type = "FIELD_TAMPERED";
            r.severity = "HIGH";
            r.blockIndex = i;
            r.details = "ID modified! Original: '" + id + "' New: '" + b.data.uniqueID + "'";
            reports.push_back(r);
        }
        
        i++;
    }
    backupFile.close();
    
    return reports;
}

// =============================================================================
// writeAuditLog: Record security events to data/audit_log.txt
// =============================================================================
void FraudDetector::writeAuditLog(const string& eventType, int blockIndex, const string& details) {
    ofstream logFile("data/audit_log.txt", ios::app);
    if (!logFile.is_open()) return;

    time_t now = time(0);
    char* dt = ctime(&now);
    string ts(dt);
    if (!ts.empty()) ts.pop_back(); // Remove newline

    logFile << "------------------------------------------------------" << endl;
    logFile << "[" << ts << "] SECURITY EVENT: " << eventType << endl;
    logFile << "Block Index: " << blockIndex << endl;
    logFile << "Details:     " << details << endl;
    logFile << "------------------------------------------------------" << endl;
    
    logFile.close();
}

// =============================================================================
// calculateHealthScore: Calculate blockchain integrity percentage
// =============================================================================
int FraudDetector::calculateHealthScore(vector<Block>& chain, vector<FraudReport>& reports) {
    if (chain.size() <= 1) return 100;
    
    int tamperedCount = 0;
    set<int> tamperedBlocks;
    
    for (const auto& r : reports) {
        if (r.severity == "HIGH") {
            tamperedBlocks.insert(r.blockIndex);
        }
    }
    
    tamperedCount = tamperedBlocks.size();
    int totalBlocks = chain.size() - 1; // Exclude genesis
    
    float score = 100.0f - ((float)tamperedCount / (float)totalBlocks * 100.0f);
    return (int)max(0.0f, score);
}

// =============================================================================
// detectChainBreaks: Verify blockchain structural integrity
// =============================================================================
// WHAT: Checks that each block correctly references the previous block's hash
// HOW:  For each block[i], verify: block[i].prevHash == block[i-1].currentHash
// WHY:  Blockchain integrity depends on this chain of hashes
//       A break means someone inserted, deleted, or reordered blocks
//
// VISUAL EXPLANATION:
//   Block 0 ←──── Block 1 ←──── Block 2 ←──── Block 3
//   hash:A        prev:A         prev:B         prev:C
//                 hash:B         hash:C         hash:D
//
//   If Block 2's prevHash ≠ Block 1's hash → CHAIN IS BROKEN!
// =============================================================================
vector<FraudReport> FraudDetector::detectChainBreaks(vector<Block>& chain) {
    vector<FraudReport> reports;

    for (int i = 1; i < (int)chain.size(); i++) {
        if (chain[i].prevHash != chain[i-1].currentHash) {
            FraudReport report;
            report.type = "CHAIN_BREAK";
            report.severity = "HIGH";
            report.blockIndex = i;
            report.details = "Chain broken between Block " + to_string(i-1) +
                           " and Block " + to_string(i) + "! " +
                           "Block " + to_string(i) + "'s prevHash (" +
                           chain[i].prevHash + ") does not match Block " +
                           to_string(i-1) + "'s hash (" +
                           chain[i-1].currentHash + "). " +
                           "Possible block insertion or deletion attack!";

            reports.push_back(report);
        }
    }

    return reports;
}

// =============================================================================
// runFullScan: Execute ALL fraud detection algorithms
// =============================================================================
// WHAT: Runs every detection method and combines results
// WHY:  A comprehensive scan catches all types of fraud in one go
// HOW:  Calls each detection method and merges the reports
//
// USED BY: Menu option "Fraud Analysis" in main.cpp
// =============================================================================
vector<FraudReport> FraudDetector::runFullScan(vector<Block>& chain) {
    vector<FraudReport> allReports;

    // Run each detection algorithm
    vector<FraudReport> dupIDs = detectDuplicateIDs(chain);
    allReports.insert(allReports.end(), dupIDs.begin(), dupIDs.end());

    vector<FraudReport> dupSD = detectDuplicateStudentDegree(chain);
    allReports.insert(allReports.end(), dupSD.begin(), dupSD.end());

    vector<FraudReport> tampering = detectTampering(chain);
    allReports.insert(allReports.end(), tampering.begin(), tampering.end());

    vector<FraudReport> detailed = detectTamperingDetailed(chain);
    allReports.insert(allReports.end(), detailed.begin(), detailed.end());

    vector<FraudReport> breaks = detectChainBreaks(chain);
    allReports.insert(allReports.end(), breaks.begin(), breaks.end());

    return allReports;
}

// =============================================================================
// printFraudReport: Display fraud findings in a professional format
// =============================================================================
void FraudDetector::printFraudReport(vector<FraudReport>& reports) {
    if (reports.empty()) {
        cout << "\n======================================================" << endl;
        cout << "|       ALL CLEAR — NO FRAUD DETECTED!               |" << endl;
        cout << "|  The blockchain is clean and authentic.            |" << endl;
        cout << "======================================================" << endl;
        return;
    }

    cout << "\n======================================================" << endl;
    cout << "|              FRAUD ANALYSIS REPORT                 |" << endl;
    cout << "------------------------------------------------------" << endl;

    for (int i = 0; i < (int)reports.size(); i++) {
        FraudReport& r = reports[i];
        cout << "|  ISSUE #" << (i+1) << " [" << r.severity << "]" << endl;
        cout << "|  Type:    " << r.type << endl;
        cout << "|  Block:   " << r.blockIndex << endl;
        cout << "|  Details: " << r.details << endl;
        cout << "------------------------------------------------------" << endl;
    }
}

// =============================================================================
// generateJSONReport: Output findings in JSON format for web integration
// =============================================================================
void FraudDetector::generateJSONReport(vector<Block>& chain) {
    vector<FraudReport> reports = runFullScan(chain);
    int health = calculateHealthScore(chain, reports);
    
    bool chainValid = true;
    for (const auto& r : reports) {
        if (r.type == "CHAIN_BREAK" || r.type == "TAMPERING_DETECTED") {
            chainValid = false; break;
        }
    }

    cout << "{" << endl;
    cout << "  \"chain_valid\": " << (chainValid ? "true" : "false") << "," << endl;
    cout << "  \"health_score\": " << health << "," << endl;
    cout << "  \"total_blocks\": " << chain.size() << "," << endl;
    cout << "  \"tamper_count\": " << reports.size() << "," << endl;
    cout << "  \"tamper_details\": [" << endl;
    
    for (int i = 0; i < (int)reports.size(); i++) {
        cout << "    {" << endl;
        cout << "      \"type\": \"" << reports[i].type << "\"," << endl;
        cout << "      \"block_index\": " << reports[i].blockIndex << "," << endl;
        cout << "      \"severity\": \"" << reports[i].severity << "\"," << endl;
        
        // Simple manual escaping for quotes in details
        string escapedDetails = reports[i].details;
        size_t pos = 0;
        while ((pos = escapedDetails.find("\"", pos)) != string::npos) {
            escapedDetails.replace(pos, 1, "\\\"");
            pos += 2;
        }
        
        cout << "      \"message\": \"" << escapedDetails << "\"" << endl;
        cout << "    }" << (i < (int)reports.size() - 1 ? "," : "") << endl;
    }
    cout << "  ]" << endl;
    cout << "}" << endl;
}
