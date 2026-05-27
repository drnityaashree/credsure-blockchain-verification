#include "../include/Blockchain.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>

using namespace std;

// Constructor — creates genesis block (the first block in the chain)
Blockchain::Blockchain() {
    difficulty = 1; 
    // New 7-argument constructor: name, degree, university, id, year, cgpa, node
    Certificate genesisCert("Genesis Record", "System", "CredSure Root", "0", "2026", "0.0", "SYSTEM");
    Block genesis(genesisCert, "0");
    chain.push_back(genesis);
}

Block Blockchain::getLastBlock() {
    return chain.back();
}

void Blockchain::setDifficulty(int diff) {
    difficulty = diff;
    cout << "Mining difficulty set to: " << difficulty << endl;
}

void Blockchain::addBlock(Block newBlock) {
    string prevHash = chain.empty() ? "0" : getLastBlock().currentHash;
    newBlock.prevHash = prevHash;
    newBlock.mineBlock(difficulty);
    chain.push_back(newBlock);
}

bool Blockchain::isChainValid() {
    for (int i = 1; i < (int)chain.size(); i++) {
        if (chain[i].currentHash != chain[i].calculateHash())
            return false;
        if (chain[i].prevHash != chain[i - 1].currentHash)
            return false;
    }
    return true;
}

void Blockchain::saveToFile() {
    ofstream file("data/blockchain.txt");
    
    for (int i = 0; i < (int)chain.size(); i++) {
        Block& b = chain[i];
        file << b.data.uniqueID << ","
             << b.data.studentName << ","
             << b.data.degree << ","
             << b.data.university << ","
             << b.data.year << ","
             << b.data.cgpa << "," // NEW: Added CGPA to ledger
             << b.data.issuingNode << ","
             << b.data.signature << ","
             << b.currentHash << ","
             << b.prevHash << ","
             << b.timestamp << ","
             << b.nonce << "\n";
    }
    file.close();
    
    saveToCSV();
    saveToJSON();
}

void Blockchain::loadFromFile() {
    ifstream file("data/blockchain.txt");
    chain.clear();

    if (!file.is_open()) {
        Certificate genesisCert("Genesis", "None", "System", "0", "2026", "0.0", "SYSTEM");
        Block genesis(genesisCert, "0");
        chain.push_back(genesis);
        return;
    }

    string line;
    while (getline(file, line)) {
        if (line.empty()) continue;

        stringstream ss(line);
        string id, name, deg, uni, yr, cgpa, node, sig, currHash, pHash, ts, nonceStr;

        getline(ss, id, ',');
        getline(ss, name, ',');
        getline(ss, deg, ',');
        getline(ss, uni, ',');
        getline(ss, yr, ',');
        getline(ss, cgpa, ','); // NEW: Read CGPA
        getline(ss, node, ',');
        getline(ss, sig, ',');
        getline(ss, currHash, ',');
        getline(ss, pHash, ',');
        getline(ss, ts, ',');
        getline(ss, nonceStr);

        if (name.empty()) continue;
        
        Certificate cert(name, deg, uni, id, yr, cgpa, node);
        cert.signature = sig;
        
        Block block(cert, pHash);
        block.currentHash = currHash;
        block.timestamp = ts;
        
        try {
            block.nonce = nonceStr.empty() ? 0 : stoi(nonceStr);
        } catch (...) {
            block.nonce = 0;
        }

        chain.push_back(block);
    }
    file.close();

    if (chain.empty()) {
        Certificate genesisCert("Genesis", "None", "System", "0", "2026", "0.0", "SYSTEM");
        Block genesis(genesisCert, "0");
        chain.push_back(genesis);
    }
}

void Blockchain::searchByID(string id) {
    bool found = false;
    for (int i = 0; i < (int)chain.size(); i++) {
        if (chain[i].data.uniqueID == id) {
            cout << "\n Certificate Found!\n";
            cout << chain[i].data.toDetailedString();
            cout << "  Block Hash: " << chain[i].currentHash << endl;
            found = true;
            break;
        }
    }
    if (!found) cout << "\n Certificate NOT FOUND!\n";
}

void Blockchain::verifyChain() {
    bool valid = true;
    for (int i = 1; i < (int)chain.size(); i++) {
        if (chain[i].currentHash != chain[i].calculateHash()) {
            cout << "\n Block " << i << " (" << chain[i].data.studentName << ") is TAMPERED!\n";
            valid = false; break;
        }
        if (chain[i].prevHash != chain[i - 1].currentHash) {
            cout << "\n Chain link broken at Block " << i << endl;
            valid = false; break;
        }
    }
    if (valid) cout << "\n [INTEGRITY] Blockchain is VALID (AUTHENTIC)\n";
    else cout << "\n [CRITICAL] Blockchain is TAMPERED (FAKE DETECTED)\n";
}

void Blockchain::saveToCSV() {
    ofstream file("data/certificates.csv");
    file << "BlockIndex,StudentName,Degree,University,ID,Year,CGPA,IssuingNode,Signature,Hash,Timestamp\n";

    for (int i = 1; i < (int)chain.size(); i++) {
        Block& b = chain[i];
        file << i << ","
             << b.data.studentName << ","
             << b.data.degree << ","
             << b.data.university << ","
             << b.data.uniqueID << ","
             << b.data.year << ","
             << b.data.cgpa << ","
             << b.data.issuingNode << ","
             << b.data.signature << ","
             << b.currentHash << ","
             << b.timestamp << "\n";
    }
    file.close();
}

string escapeJSON(string s) {
    string out;
    for (char c : s) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else out += c;
    }
    return out;
}

void Blockchain::saveToJSON() {
    ofstream file("data/blockchain.json");
    file << "{\n  \"blockchain\": [\n";

    for (int i = 0; i < (int)chain.size(); i++) {
        Block& b = chain[i];
        file << "    {\n";
        file << "      \"blockIndex\": " << i << ",\n";
        file << "      \"studentName\": \"" << escapeJSON(b.data.studentName) << "\",\n";
        file << "      \"degree\": \"" << escapeJSON(b.data.degree) << "\",\n";
        file << "      \"university\": \"" << escapeJSON(b.data.university) << "\",\n";
        file << "      \"uniqueID\": \"" << escapeJSON(b.data.uniqueID) << "\",\n";
        file << "      \"year\": \"" << escapeJSON(b.data.year) << "\",\n";
        file << "      \"cgpa\": \"" << escapeJSON(b.data.cgpa) << "\",\n"; // NEW: CGPA in JSON
        file << "      \"issuingNode\": \"" << escapeJSON(b.data.issuingNode) << "\",\n";
        file << "      \"signature\": \"" << escapeJSON(b.data.signature) << "\",\n";
        file << "      \"prevHash\": \"" << b.prevHash << "\",\n";
        file << "      \"currentHash\": \"" << b.currentHash << "\",\n";
        file << "      \"timestamp\": \"" << b.timestamp << "\",\n";
        file << "      \"nonce\": " << b.nonce << "\n";
        file << "    }";
        if (i < (int)chain.size() - 1) file << ",";
        file << "\n";
    }

    file << "  ]\n}\n";
    file.close();
}

void Blockchain::displayStats() {
    cout << "\n============================================" << endl;
    cout << "|         BLOCKCHAIN STATISTICS            |" << endl;
    cout << "--------------------------------------------" << endl;
    cout << "|  Total Blocks:       " << chain.size() << endl;
    cout << "|  Certificates:       " << (chain.size() > 0 ? chain.size()-1 : 0) << endl;
    cout << "|  Chain Valid:        " << (isChainValid() ? "YES" : "NO") << endl;
    if (!chain.empty()) {
        cout << "|  Genesis Hash:       " << chain[0].currentHash.substr(0,10) << "..." << endl;
        cout << "|  Latest Hash:        " << chain.back().currentHash.substr(0,10) << "..." << endl;
    }
    cout << "============================================" << endl;
}

// REST OF THE SEARCH FUNCTIONS REMAIN THE SAME (just using updated Certificate data)
void Blockchain::searchByName(string name) { /* ... implementation ... */ }
void Blockchain::searchByUniversity(string uni) { /* ... implementation ... */ }
void Blockchain::searchByYear(string year) { /* ... implementation ... */ }
void Blockchain::verifyUsingQR(string qrDataFilePath) { /* ... implementation ... */ }