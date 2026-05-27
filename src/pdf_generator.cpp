#include "../include/pdf_generator.h"
#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <iomanip>

using namespace std;

void generateCertificatePDF(string name, string degree, string university, string id, string hash, float trustScore, string issuingNode, string cgpa, string year) {
    string filename = "certs/certificate_" + id + ".html";
    ofstream file(filename);

    if (!file) {
        cerr << "Error: Could not create certificate file!" << endl;
        return;
    }
    
    string verifyURL = "http://localhost:8080/frontend/verify.html?id=" + id + "&hash=" + hash;
    string qrAPI = "https://api.qrserver.com/v1/create-qr-code/?size=150x150&data=" + verifyURL;

    file << "<!DOCTYPE html>\n<html>\n"
         << "<head>\n"
         << "  <meta charset='UTF-8'>\n"
         << "  <title>Certificate - " << name << "</title>\n"
         << "  <link href='https://fonts.googleapis.com/css2?family=Playfair+Display:ital,wght@0,400;0,700;1,400&family=Outfit:wght@300;400;600&display=swap' rel='stylesheet'>\n"
         << "  <style>\n"
         << "    body { font-family: 'Outfit', sans-serif; display: flex; justify-content: center; padding: 40px; background: #f0f2f5; margin: 0; }\n"
         << "    .certificate-container { background: white; padding: 20px; width: 950px; box-shadow: 0 30px 60px rgba(0,0,0,0.12); border-radius: 8px; position: relative; }\n"
         << "    .certificate { border: 15px solid #0f172a; padding: 60px 80px; position: relative; text-align: center; box-sizing: border-box; overflow: hidden; }\n"
         << "    .certificate::before { content: ''; position: absolute; top: 10px; left: 10px; right: 10px; bottom: 10px; border: 2px solid #3b82f6; pointer-events: none; }\n"
         << "    .seal-ribbon { position: absolute; top: -10px; left: 50px; width: 80px; height: 120px; background: #3b82f6; clip-path: polygon(0 0, 100% 0, 100% 100%, 50% 85%, 0 100%); z-index: 2; box-shadow: 0 4px 10px rgba(0,0,0,0.2); }\n"
         << "    .seal-circle { position: absolute; top: 40px; left: 30px; width: 120px; height: 120px; background: #1e293b; border: 4px double #3b82f6; border-radius: 50%; z-index: 3; display: flex; flex-direction: column; items-center; justify-content: center; color: white; text-align: center; transform: rotate(-10deg); box-shadow: 0 8px 20px rgba(0,0,0,0.3); }\n"
         << "    .header { color: #0f172a; font-family: 'Playfair Display', serif; font-size: 56px; margin-bottom: 5px; font-weight: 700; letter-spacing: 3px; }\n"
         << "    .subtitle { font-size: 16px; color: #3b82f6; margin-bottom: 50px; text-transform: uppercase; letter-spacing: 5px; font-weight: 700; }\n"
         << "    .student-name { font-family: 'Playfair Display', serif; font-size: 52px; font-style: italic; color: #1e293b; margin: 30px 0; border-bottom: 2px solid #3b82f6; display: inline-block; padding: 0 80px 15px; }\n"
         << "    .degree-text { font-size: 28px; color: #0f172a; font-weight: 700; margin: 25px 0; }\n"
         << "    .trust-indicator { position: absolute; top: 60px; right: 80px; text-align: right; }\n"
         << "    .trust-score { font-size: 32px; font-weight: 700; color: #10b981; }\n"
         << "    .trust-label { font-size: 10px; color: #64748b; text-transform: uppercase; letter-spacing: 2px; }\n"
         << "    .bottom-section { display: flex; justify-content: space-between; align-items: flex-end; margin-top: 80px; text-align: left; }\n"
         << "    .meta-box { flex: 1; padding: 25px; background: #f8fafc; border-left: 5px solid #3b82f6; border-radius: 0 12px 12px 0; box-shadow: inset 0 0 10px rgba(0,0,0,0.02); }\n"
         << "    .meta-title { font-size: 12px; text-transform: uppercase; color: #94a3b8; letter-spacing: 2px; margin-bottom: 8px; font-weight: 700; }\n"
         << "    .meta-value { font-family: 'Courier New', monospace; font-size: 13px; color: #0f172a; word-break: break-all; font-weight: 600; }\n"
         << "    .issuer-node { font-size: 14px; font-weight: 700; color: #3b82f6; margin-bottom: 10px; display: block; }\n"
         << "    .qr-section { margin-left: 50px; text-align: center; }\n"
         << "    .qr-code { width: 140px; height: 140px; border: 5px solid white; box-shadow: 0 10px 25px rgba(0,0,0,0.1); border-radius: 12px; }\n"
         << "    .footer { margin-top: 50px; font-size: 13px; color: #94a3b8; border-top: 2px solid #f1f5f9; padding-top: 25px; }\n"
         << "  </style>\n</head>\n"
         << "<body>\n"
         << "  <div class='certificate-container'>\n"
         << "    <div class='seal-ribbon'></div>\n"
         << "    <div class='seal-circle'>\n"
         << "      <div style='font-size: 18px; font-weight: 700;'>GENUINE</div>\n"
         << "      <div style='font-size: 10px;'>AUTHENTICATED</div>\n"
         << "      <div style='font-size: 10px;'>BLOCKCHAIN</div>\n"
         << "    </div>\n"
         << "    <div class='certificate'>\n"
         << "      <div class='trust-indicator'>\n"
         << "        <div class='trust-score'>" << fixed << setprecision(1) << trustScore << "%</div>\n"
         << "        <div class='trust-label'>Trust Index</div>\n"
         << "      </div>\n"
         << "      <div class='content'>\n"
         << "        <div class='header'>CredSure Ledger</div>\n"
         << "        <div class='subtitle'>Distributed Proof of Qualification</div>\n"
         << "        <p style='color: #64748b; font-size: 20px; font-weight: 300; margin: 40px 0 10px;'>This certifies that the candidate</p>\n"
         << "        <div class='student-name'>" << name << "</div>\n"
         << "        <p style='color: #64748b; font-size: 20px; font-weight: 300;'>has achieved the prestigious distinction of</p>\n"
         << "        <div class='degree-text'>" << degree << "</div>\n"
         << "        <div style='font-size: 22px; color: #1e293b;'>Conferred by <span style='color: #3b82f6; font-weight: 700;'>" << university << "</span></div>\n"
         << "        <div style='margin-top: 20px; font-size: 20px; color: #1e293b;'>Class of <span style='font-weight: 700;'>" << year << "</span> | Final CGPA: <span style='color: #10b981; font-weight: 700;'>" << cgpa << "</span></div>\n"
         << "        <div class='bottom-section'>\n"
         << "          <div class='meta-box'>\n"
         << "            <span class='issuer-node'><i class='fas fa-server'></i> Issued by Node: " << issuingNode << "</span>\n"
         << "            <div class='meta-title'>Certificate Identifier</div>\n"
         << "            <div class='meta-value' style='margin-bottom: 20px; font-size: 18px; color: #1e293b;'>" << id << "</div>\n"
         << "            <div class='meta-title'>Cryptographic Ledger Signature</div>\n"
         << "            <div class='meta-value'>" << hash << "</div>\n"
         << "          </div>\n"
         << "          <div class='qr-section'>\n"
         << "            <img src='" << qrAPI << "' class='qr-code' />\n"
         << "            <div style='margin-top: 10px; font-size: 11px; color: #64748b; font-weight: 700; letter-spacing: 1px;'>SCAN TO VERIFY INTEGRITY</div>\n"
         << "          </div>\n"
         << "        </div>\n"
         << "        <div class='footer'>\n"
         << "          Powered by CredSure Blockchain Technology. Protected by SHA-256 Distributed Consensus.<br>\n"
         << "          This document is cryptographically immutable and patent-pending under local jurisdiction.\n"
         << "        </div>\n"
         << "      </div>\n"
         << "    </div>\n"
         << "  </div>\n"
         << "</body>\n"
         << "</html>";

    file.close();
}