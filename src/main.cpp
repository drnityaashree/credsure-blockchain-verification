#include "../include/Blockchain.h"
#include "../include/QRCode.h"
#include "../include/DigitalSignature.h"
#include "../include/FraudDetector.h"
#include "../include/pdf_generator.h"
#include "../include/SecurityEngine.h"
#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <ctime>
#include <iomanip>

using namespace std;

/**
 * @brief CredSure - Production Forensic Ledger System
 * CORE C++ ENGINE (UPGRADED)
 */

void logActivity(string msg) {
    ofstream file("data/activity_log.txt", ios::app);
    if (file.is_open()) {
        time_t now = time(0);
        string dt = ctime(&now);
        dt = dt.substr(0, dt.length()-1);
        file << "[" << dt << "] " << msg << endl;
        file.close();
    }
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    system("mkdir data 2> nul");
    system("mkdir certs 2> nul");
    system("mkdir data\\uploads 2> nul");
#else
    system("mkdir -p data certs data/uploads");
#endif

    Blockchain bc;
    bc.loadFromFile();

    // REGISTER AUTHENTIC UNIVERSITY NODES
    DigitalSignature::registerNode("BNMIT_RESEARCH", "bnmit_v6_secure_2026");
    DigitalSignature::registerNode("IIT_BOMBAY", "iitb_master_node_01");
    DigitalSignature::registerNode("VTU_OFFICIAL", "vtu_distributed_key");
    DigitalSignature::registerNode("SYSTEM", "credsure_root_node");

    // =========================================================================
    // PRODUCTION API FLAGS (Called by server.py)
    // =========================================================================
    if (argc > 1) {
        string cmd = argv[1];
        
        // 1. Forensic PDF Verification (REAL-WORLD SCAN)
        if (cmd == "--verify-pdf" && argc >= 3) {
            string pdfPath = argv[2];
            string report = SecurityEngine::verifyDocumentIntegrity(pdfPath, bc.chain);
            cout << report << endl;
            return 0;
        }

        // 2. Refresh Network Analytics
        if (cmd == "--analytics") {
            GlobalStats stats = SecurityEngine::generateGlobalStats(bc.chain);
            SecurityEngine::saveStatsToJSON(stats);
            return 0;
        }

        // 3. Add Certificate (Extended Fields)
        if (cmd == "--add" && argc >= 8) {
            string name = argv[2];
            string degree = argv[3];
            string uni = argv[4];
            string id = argv[5];
            string year = argv[6];
            string cgpa = argv[7];
            string node = (argc > 8) ? argv[8] : "SYSTEM";
            
            // Generate Field-Level Crypto Records
            Certificate cert(name, degree, uni, id, year, cgpa, node);
            string sig = DigitalSignature::signCertificate(node, cert.toString());
            cert.signature = sig;

            string prevHash = bc.chain.empty() ? "0" : bc.getLastBlock().currentHash;
            Block newBlock(cert, prevHash);
            bc.addBlock(newBlock);
            bc.saveToFile();
            
            QRCode::generateQR(id, bc.getLastBlock().currentHash, name, degree, uni);
            generateCertificatePDF(name, degree, uni, id, bc.getLastBlock().currentHash, 98.7f, node, cgpa, year);
            
            logActivity("OFFICIAL ISSUANCE: " + name + " | ID: " + id + " | NODE: " + node);
            cout << "SUCCESS: Immutable record established." << endl;
            return 0;
        }

        if (cmd == "--verify" || cmd == "--api") {
            FraudDetector::generateJSONReport(bc.chain);
            return 0;
        }
    }

    // =========================================================================
    // INTERACTIVE RESEARCH MENU
    // =========================================================================
    int choice;
    while (true) {
        cout << "\n\n" << string(60, '=') << endl;
        cout << "   CREDSURE PROFESSIONAL | GLOBAL FORENSIC LEDGER" << endl;
        cout << string(60, '=') << endl;
        cout << "   1. ISSUE NEW CERTIFICATE (University Node)\n"
             << "   2. UPLOAD & SCAN PDF (Forensic Investigation)\n"
             << "   3. VIEW GLOBAL BLOCKCHAIN LEDGER\n"
             << "   4. RUN NETWORK INTEGRITY AUDIT\n"
             << "   5. START API GATEWAY (Server)\n"
             << "   6. EXIT SYSTEM" << endl;
        cout << string(60, '-') << endl;
        cout << "   Choice: ";
        if (!(cin >> choice)) break;

        if (choice == 1) {
            string name, degree, uni, id, yr, cgpa, node;
            cin.ignore();
            cout << "   - Student Full Name: "; getline(cin, name);
            cout << "   - Degree/Branch    : "; getline(cin, degree);
            cout << "   - University       : "; getline(cin, uni);
            cout << "   - Certificate ID   : "; getline(cin, id);
            cout << "   - Year of Pass     : "; getline(cin, yr);
            cout << "   - Final CGPA       : "; getline(cin, cgpa);
            cout << "   - Issuing Node     : "; getline(cin, node);

            Certificate cert(name, degree, uni, id, yr, cgpa, node);
            string sig = DigitalSignature::signCertificate(node, cert.toString());
            cert.signature = sig;

            bc.addBlock(Block(cert, bc.chain.empty() ? "0" : bc.getLastBlock().currentHash));
            bc.saveToFile();
            QRCode::generateQR(id, bc.getLastBlock().currentHash, name, degree, uni);
            generateCertificatePDF(name, degree, uni, id, bc.getLastBlock().currentHash, 98.7f, node, cgpa, yr);
            logActivity("ISSUANCE: " + name + " ID: " + id);
            cout << "\n   >>> Record Secured on Blockchain!" << endl;
        }
        else if (choice == 2) {
            string path; cin.ignore();
            cout << "   - Path to PDF: "; getline(cin, path);
            cout << SecurityEngine::verifyDocumentIntegrity(path, bc.chain) << endl;
        }
        else if (choice == 3) {
            for (auto& b : bc.chain) {
                cout << "\n   [BLOCK #" << b.data.uniqueID << "] Hash: " << b.currentHash.substr(0,16) << "..." << endl;
                cout << b.data.toDetailedString();
            }
        }
        else if (choice == 4) { bc.verifyChain(); }
        else if (choice == 5) { system("start python server.py"); }
        else if (choice == 6) break;
    }
    return 0;
}