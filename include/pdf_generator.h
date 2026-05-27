#ifndef PDF_GENERATOR_H
#define PDF_GENERATOR_H

#include <string>

using namespace std;

// Generates a professional, blockchain-verified certificate in HTML/CSS format
void generateCertificatePDF(string name, string degree, string university, string id, string hash, float trustScore = 98.7f, string issuingNode = "SYSTEM", string cgpa = "0.0", string year = "2026");

#endif