// =============================================================================
// QRCode.h — QR Code Generator for CredSure
// =============================================================================
// WHAT: Generates QR codes as BMP image files (no external libraries needed!)
// WHY:  QR codes allow instant verification — scan and check if a certificate
//       is authentic by matching the embedded hash with the blockchain.
// HOW:  We implement a simplified QR-like barcode as a 2D bitmap grid.
//       The data is encoded into a visual pattern saved as a .bmp image file.
//       We also generate a text-based QR data file for verification simulation.
// =============================================================================

#ifndef QRCODE_H
#define QRCODE_H

#include <string>
#include <vector>

using namespace std;

class QRCode {
public:
    // -------------------------------------------------------------------------
    // generateQR: Creates a QR code image file for a certificate
    // Parameters:
    //   certID   - The unique certificate ID (e.g., "116")
    //   hash     - The blockchain hash of the block containing this certificate
    //   name     - Student name
    //   degree   - Degree earned
    //   uni      - University name
    // Returns: The file path where the QR image was saved
    // -------------------------------------------------------------------------
    static string generateQR(string certID, string hash, string name,
                              string degree, string uni);

    // -------------------------------------------------------------------------
    // generateQRDataFile: Saves QR-encoded text data to a file
    // This simulates what a QR scanner would read when scanning the image.
    // The file can be used for verification via verifyUsingQR().
    // -------------------------------------------------------------------------
    static string generateQRDataFile(string certID, string hash, string name,
                                      string degree, string uni);

    // -------------------------------------------------------------------------
    // verifyUsingQR: Reads QR data (from file) and verifies against blockchain
    // Parameters:
    //   qrDataFilePath - Path to the .qr text file
    //   blockchain     - Reference to blockchain for verification
    // This simulates "scanning" a QR code and checking its authenticity.
    // -------------------------------------------------------------------------
    // Note: Verification is implemented in Blockchain class to avoid circular
    // dependency. This class focuses on generation.

private:
    // -------------------------------------------------------------------------
    // Helper: Generate a simple hash-based 2D grid pattern
    // Each bit of the hash data maps to a black/white cell in the grid
    // -------------------------------------------------------------------------
    static vector<vector<bool>> generateGrid(const string& data, int size);

    // -------------------------------------------------------------------------
    // Helper: Write a BMP (bitmap) image file from the grid
    // BMP format is chosen because it requires NO external libraries
    // -------------------------------------------------------------------------
    static void writeBMP(const string& filename,
                         const vector<vector<bool>>& grid, int cellSize);
};

#endif
