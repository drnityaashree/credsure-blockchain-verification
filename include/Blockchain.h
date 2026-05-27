// =============================================================================
// Blockchain.h — Blockchain Core (UPGRADED)
// =============================================================================
// WHAT: The central blockchain data structure managing the entire chain
//
// UPGRADES:
//   - QR code verification (verifyUsingQR)
//   - Search by name, university, year (filter features)
//   - JSON-like structured data export
//   - CSV data export
//   - Adjustable mining difficulty
//   - Improved save/load with robust error handling
//   - Display statistics
// =============================================================================

#ifndef BLOCKCHAIN_H
#define BLOCKCHAIN_H

#include <vector>
#include "Block.h"

using namespace std;

class Blockchain {
public:
    vector<Block> chain;        // The actual blockchain (array of blocks)
    int difficulty;             // Mining difficulty (adjustable)

    // -------------------------------------------------------------------------
    // Constructor: Creates blockchain with genesis block
    // -------------------------------------------------------------------------
    Blockchain();

    // -------------------------------------------------------------------------
    // ORIGINAL METHODS (unchanged interface)
    // -------------------------------------------------------------------------
    void addBlock(Block newBlock);
    Block getLastBlock();
    bool isChainValid();
    void saveToFile();
    void loadFromFile();
    void searchByID(string id);
    void verifyChain();

    // -------------------------------------------------------------------------
    // NEW: QR Code Verification
    // Reads a .qr data file and verifies the certificate against blockchain
    // -------------------------------------------------------------------------
    void verifyUsingQR(string qrDataFilePath);

    // -------------------------------------------------------------------------
    // NEW: Search & Filter Functions
    // -------------------------------------------------------------------------
    void searchByName(string name);
    void searchByUniversity(string uni);
    void searchByYear(string year);

    // -------------------------------------------------------------------------
    // NEW: Data Export (Better Storage)
    // -------------------------------------------------------------------------
    void saveToCSV();           // Export as CSV file
    void saveToJSON();          // Export as JSON-like structured file

    // -------------------------------------------------------------------------
    // NEW: Blockchain Statistics
    // -------------------------------------------------------------------------
    void displayStats();

    // -------------------------------------------------------------------------
    // NEW: Set mining difficulty
    // -------------------------------------------------------------------------
    void setDifficulty(int diff);
};

#endif