#ifndef TAMPER_LOCALIZER_H
#define TAMPER_LOCALIZER_H

#include "Certificate.h"
#include <vector>
#include <string>

using namespace std;

/**
 * @struct TamperResult
 * @brief Represents a specific point of fraud detected in a document.
 */
struct TamperResult {
    string fieldName;     // e.g., "studentName"
    string originalValue; // e.g., "John Doe"
    string modifiedValue; // e.g., "Jane Smith"
    bool isTampered;      // True if mismatch found
    float riskImpact;     // 0.0 to 1.0 (Critical fields like CGPA have higher impact)
};

/**
 * @class TamperLocalizer
 * @brief The forensic engine that pinpoints modifications in forged documents.
 * 
 * WHY: This is the core innovation. It doesn't just say "Invalid", it explains
 * WHAT was changed, allowing universities to see exactly how a student cheated.
 */
class TamperLocalizer {
public:
    /**
     * Compare an uploaded certificate data against the blockchain master record.
     * @param original The verified record from the blockchain.
     * @param suspect The data extracted from the uploaded PDF/Scan.
     * @return A list of all tampered fields found.
     */
    static vector<TamperResult> localize(const Certificate& original, const Certificate& suspect);

    /**
     * Generates a human-readable forensic report for the user.
     */
    static string generateForensicSummary(const vector<TamperResult>& results);
    
    /**
     * Calculates an overall risk score (0-100%).
     */
    static float calculateRiskScore(const vector<TamperResult>& results);
};

#endif
