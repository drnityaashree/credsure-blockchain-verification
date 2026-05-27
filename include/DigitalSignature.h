#ifndef DIGITAL_SIGNATURE_H
#define DIGITAL_SIGNATURE_H

#include <string>
#include <map>

using namespace std;

class DigitalSignature {
public:
    static map<string, string> nodeKeys;

    static void registerNode(string nodeName, string privateKey);
    static string signCertificate(string nodeName, string certData);
    static bool verifySignature(string nodeName, string certData, string signature);
    static void listNodes();
    
    // PUBLIC SHA-256 ACCESS
    static string sha256(const string& input);

private:
    static string computeHash(const string& input);
};

#endif
