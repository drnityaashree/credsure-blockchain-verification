#include "../../include/utils/QRGenerator.h"
#include <iostream>
#include <cstdlib>

bool QRGenerator::generate(const std::string& certID, const std::string& txHash) {
    // Construct the data to be embedded in the QR
    // format: ID|HASH
    std::string qrData = certID + "|" + txHash;
    
    // Path where the QR image will be saved
    std::string outputPath = "storage/qr_codes/" + certID + "_qr.png";
    
    // Construct the system command to call Python
    // We use 'python' or 'python3' depending on the environment
    std::string command = "python scripts/qr_engine.py gen \"" + qrData + "\" " + outputPath;
    
    std::cout << "[BRIDGE] Triggering QR Generation for " << certID << "..." << std::endl;
    
    int result = std::system(command.c_str());
    
    return (result == 0);
}
