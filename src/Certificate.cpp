#include "../include/Certificate.h"
#include "../include/DigitalSignature.h"
#include <sstream>

using namespace std;

Certificate::Certificate() : studentName(""), degree(""), university(""), uniqueID(""), year(""), cgpa(""), issuingNode("") {}

Certificate::Certificate(string name, string deg, string uni, string id, string yr, string marks, string node) {
    studentName = name;
    degree = deg;
    university = uni;
    uniqueID = id;
    year = yr;
    cgpa = marks;
    issuingNode = node;
    
    // Automatically compute individual field fingerprints on creation
    computeFieldHashes();
    totalHash = generateTotalHash();
}

/**
 * WHY: This is the secret to Tamper Localization.
 * By hashing each field separately, we can tell if ONLY the name was changed
 * while the CGPA remains valid.
 */
void Certificate::computeFieldHashes() {
    fieldHashes["studentName"] = DigitalSignature::sha256(studentName);
    fieldHashes["degree"] = DigitalSignature::sha256(degree);
    fieldHashes["university"] = DigitalSignature::sha256(university);
    fieldHashes["uniqueID"] = DigitalSignature::sha256(uniqueID);
    fieldHashes["year"] = DigitalSignature::sha256(year);
    fieldHashes["cgpa"] = DigitalSignature::sha256(cgpa);
}

string Certificate::generateTotalHash() {
    return DigitalSignature::sha256(toString());
}

string Certificate::toString() {
    return studentName + degree + university + uniqueID + year + cgpa + issuingNode;
}

string Certificate::toDetailedString() {
    stringstream ss;
    ss << "  [STUDENT]   : " << studentName << "\n";
    ss << "  [DEGREE]    : " << degree << "\n";
    ss << "  [UNIVERSITY]: " << university << "\n";
    ss << "  [CGPA]      : " << cgpa << "\n";
    ss << "  [YEAR]      : " << year << "\n";
    ss << "  [NODE]      : " << issuingNode << "\n";
    ss << "  [ID]        : " << uniqueID << "\n";
    return ss.str();
}