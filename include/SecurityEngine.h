#ifndef SECURITY_ENGINE_H
#define SECURITY_ENGINE_H

#include <string>
#include <vector>
#include <map>
#include "Block.h"

using namespace std;

// Node metadata for university management
struct UniNode {
    string id;
    int issueCount;
    float trustLevel;
    int verificationCount;
    bool isActive;
    float participationScore;
};

// Global Analytics State
struct GlobalStats {
    int totalCerts;
    int totalUnis;
    int totalScans;
    int totalVerifications;
    int tamperAttempts;
    int fraudAlerts;
    int blockchainSize;
    float avgTrustScore;
    string mostActiveNode;
    int healthScore; // 0-100%
};

class SecurityEngine {
public:
    // --- TRUST SCORE SYSTEM ---
    static float calculateTrustScore(const vector<Block>& chain);
    static void saveTrustScore(float score);

    // --- BLOCKCHAIN HEALTH MONITOR ---
    static int calculateIntegrityScore(const vector<Block>& chain);

    // --- ACTIVITY & FORENSIC LOGGING ---
    static void logActivity(const string& eventType, const string& details);
    static void generateForensicReport(const vector<Block>& chain, int suspiciousBlockIndex);

    // --- ANALYTICS GENERATOR ---
    static GlobalStats generateGlobalStats(const vector<Block>& chain);
    static void saveStatsToJSON(const GlobalStats& stats);

    // --- NODE MANAGEMENT ---
    static vector<UniNode> getUniversityNodes(const vector<Block>& chain);
    static void saveNodesToJSON(const vector<UniNode>& nodes);

    // --- VISUALIZATION DATA ---
    static void exportVisualizationData(const vector<Block>& chain);

    // --- DOCUMENT FORENSICS (NEW) ---
    static string verifyDocumentIntegrity(const string& pdfPath, const vector<Block>& chain);
    static string runForensicAnalysis(const string& certID, const string& extractedJSON, const vector<Block>& chain);

    // --- EXPORTS & REPORTS ---
    static void exportFullReport(const vector<Block>& chain, const string& format); // "CSV" or "TXT"

private:
    static float calculateNodeTrust(const string& uniName, const vector<Block>& chain);
};

#endif
