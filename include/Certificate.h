#ifndef CERTIFICATE_H
#define CERTIFICATE_H

#include <iostream>
#include <string>
#include <map>

using namespace std;

/**
 * @class Certificate
 * @brief Represents a high-fidelity certificate record with field-level integrity.
 * 
 * WHY: To detect specific tampering (e.g., name change vs. CGPA change), 
 * we must treat each field as a separate verifiable unit.
 */
class Certificate {
public:
    // Core Data Fields
    string studentName;
    string degree;
    string university;
    string uniqueID;
    string year;
    string cgpa;
    string issuingNode; // Which university node issued this?
    
    // Cryptographic Fields
    string signature;   // Digital signature from the issuer
    string totalHash;   // Hash of the entire data set
    
    // Forensic Map: Stores individual hashes of every field
    // key: "studentName", value: SHA256 hash of that name
    map<string, string> fieldHashes;

    // Constructors
    Certificate();
    Certificate(string name, string deg, string uni, string id, string yr, string marks, string node);

    // Core Functions
    string generateTotalHash();      // Generates overall document fingerprint
    void computeFieldHashes();       // Hashes each field individually
    string toString();               // Serialization for hashing
    string toDetailedString();       // Human-readable format
};

#endif
