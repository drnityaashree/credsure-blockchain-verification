#include "../include/TamperLocalizer.h"
#include <sstream>
#include <iomanip>

using namespace std;

vector<TamperResult> TamperLocalizer::localize(const Certificate& original, const Certificate& suspect) {
    vector<TamperResult> results;

    auto checkField = [&](string name, string orig, string susp, float impact) {
        if (orig != susp) {
            results.push_back({name, orig, susp, true, impact});
        } else {
            results.push_back({name, orig, susp, false, 0.0f});
        }
    };

    // Run Forensic Comparison on all critical fields
    // We assign higher 'Risk Impact' to CGPA and Name as they are the most common fraud targets
    checkField("Student Name", original.studentName, suspect.studentName, 0.9f);
    checkField("Degree/Branch", original.degree, suspect.degree, 0.8f);
    checkField("University", original.university, suspect.university, 1.0f);
    checkField("CGPA/Marks", original.cgpa, suspect.cgpa, 0.95f);
    checkField("Year of Pass", original.year, suspect.year, 0.7f);
    checkField("Certificate ID", original.uniqueID, suspect.uniqueID, 1.0f);

    return results;
}

string TamperLocalizer::generateForensicSummary(const vector<TamperResult>& results) {
    stringstream ss;
    bool foundAny = false;
    
    ss << "\n--- FORENSIC ANALYSIS REPORT ---\n";
    for (const auto& r : results) {
        if (r.isTampered) {
            foundAny = true;
            ss << "[!] FRAUD DETECTED: " << r.fieldName << "\n";
            ss << "    Expected: " << r.originalValue << "\n";
            ss << "    Modified: " << r.modifiedValue << "\n";
            ss << "    Severity: " << (r.riskImpact > 0.8 ? "CRITICAL" : "HIGH") << "\n\n";
        }
    }
    
    if (!foundAny) {
        ss << "[+] DOCUMENT INTEGRITY VERIFIED: No modifications found.\n";
    }
    
    return ss.str();
}

float TamperLocalizer::calculateRiskScore(const vector<TamperResult>& results) {
    float totalRisk = 0.0f;
    int tamperedCount = 0;
    
    for (const auto& r : results) {
        if (r.isTampered) {
            totalRisk += r.riskImpact;
            tamperedCount++;
        }
    }
    
    if (tamperedCount == 0) return 0.0f;
    
    // Normalize to 0-100%
    float score = (totalRisk / tamperedCount) * 100.0f;
    if (tamperedCount > 2) score = 100.0f; // Multi-field tampering is 100% fraud
    
    return score;
}
