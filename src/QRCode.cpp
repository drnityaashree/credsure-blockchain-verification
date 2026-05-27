// =============================================================================
// QRCode.cpp — QR Code Generation Implementation
// =============================================================================
// This file implements QR code generation using PURE C++ — no external libs!
//
// HOW IT WORKS:
// 1. Certificate data (ID, hash, name, etc.) is combined into a single string
// 2. This string is converted into a 2D grid of black/white cells
// 3. The grid is written as a BMP (bitmap) image file
// 4. A separate .qr text file stores the raw data (for verification simulation)
//
// BMP FORMAT:
// - BMP is one of the simplest image formats
// - It stores pixels directly without compression
// - Every pixel is stored as 3 bytes: Blue, Green, Red (BGR order)
// - Has a 54-byte header containing image metadata
// =============================================================================

#include "../include/QRCode.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <cstdint>
#include <sys/stat.h>   // For creating directories

using namespace std;

// =============================================================================
// generateGrid: Convert a string into a 2D black/white pattern
// =============================================================================
// WHAT: Takes the certificate data string and creates a size×size grid
// HOW:  Each character's ASCII value determines which cells are black (true)
//       or white (false). We use modular arithmetic to spread the pattern.
// WHY:  This creates a unique visual fingerprint for each certificate
// =============================================================================
vector<vector<bool>> QRCode::generateGrid(const string& data, int size) {
    // Create a size×size grid, all initially white (false)
    vector<vector<bool>> grid(size, vector<bool>(size, false));

    // -------------------------------------------------------------------------
    // BORDER: Draw a black border around the QR code (like real QR codes)
    // This makes it look professional and helps scanners detect the code
    // -------------------------------------------------------------------------
    for (int i = 0; i < size; i++) {
        grid[0][i] = true;          // Top border
        grid[size-1][i] = true;     // Bottom border
        grid[i][0] = true;          // Left border
        grid[i][size-1] = true;     // Right border
    }

    // -------------------------------------------------------------------------
    // FINDER PATTERNS: Three squares in corners (signature QR feature)
    // Real QR codes have these to help scanners determine orientation
    // -------------------------------------------------------------------------
    // Top-left finder pattern (7×7 block)
    for (int i = 1; i < 8 && i < size-1; i++) {
        for (int j = 1; j < 8 && j < size-1; j++) {
            // Concentric squares pattern
            if (i == 1 || i == 7 || j == 1 || j == 7)
                grid[i][j] = true;                          // Outer ring
            else if (i >= 3 && i <= 5 && j >= 3 && j <= 5)
                grid[i][j] = true;                          // Inner solid block
            else
                grid[i][j] = false;                         // Gap between rings
        }
    }

    // Top-right finder pattern
    for (int i = 1; i < 8 && i < size-1; i++) {
        for (int j = size-8; j < size-1 && j >= 1; j++) {
            int localJ = j - (size-8);
            if (i == 1 || i == 7 || localJ == 0 || localJ == 6)
                grid[i][j] = true;
            else if (i >= 3 && i <= 5 && localJ >= 2 && localJ <= 4)
                grid[i][j] = true;
            else
                grid[i][j] = false;
        }
    }

    // Bottom-left finder pattern
    for (int i = size-8; i < size-1 && i >= 1; i++) {
        int localI = i - (size-8);
        for (int j = 1; j < 8 && j < size-1; j++) {
            if (localI == 0 || localI == 6 || j == 1 || j == 7)
                grid[i][j] = true;
            else if (localI >= 2 && localI <= 4 && j >= 3 && j <= 5)
                grid[i][j] = true;
            else
                grid[i][j] = false;
        }
    }

    // -------------------------------------------------------------------------
    // DATA ENCODING: Fill the remaining cells based on the certificate data
    // Each character of the data string affects multiple cells
    // -------------------------------------------------------------------------
    int dataIndex = 0;
    for (int i = 9; i < size-9; i++) {
        for (int j = 9; j < size-9; j++) {
            // Use the ASCII value of the character to decide black/white
            // Wrap around the string to fill the whole block
            char c = data[dataIndex % data.length()];
            int val = (int)c;

            // Use XOR of position and character value for pseudo-randomness
            // This creates a unique pattern that looks like a real QR code
            grid[i][j] = ((val + i * 7 + j * 13) % 3 != 0);

            dataIndex++;
        }
    }

    return grid;
}

// =============================================================================
// writeBMP: Save the grid as a BMP image file
// =============================================================================
// WHAT: Converts the 2D boolean grid into a BMP image
// HOW:  BMP format stores raw pixel data with a 54-byte header
//       Each cell in our grid becomes a cellSize×cellSize block of pixels
//       true = black pixel (0,0,0), false = white pixel (255,255,255)
// WHY:  BMP requires NO external libraries — it's pure byte manipulation!
//
// BMP FILE STRUCTURE:
//   Bytes  0-1:  "BM" (file type identifier)
//   Bytes  2-5:  Total file size
//   Bytes 10-13: Offset to pixel data (always 54 for 24-bit BMP)
//   Bytes 14-17: Header size (40 bytes)
//   Bytes 18-21: Image width in pixels
//   Bytes 22-25: Image height in pixels
//   Bytes 26-27: Color planes (always 1)
//   Bytes 28-29: Bits per pixel (24 for RGB)
//   Bytes 54+:   Pixel data (BGR format, bottom-to-top)
// =============================================================================
void QRCode::writeBMP(const string& filename,
                       const vector<vector<bool>>& grid, int cellSize) {
    int gridSize = grid.size();
    int imgSize = gridSize * cellSize;  // Total image size in pixels

    // BMP rows must be padded to multiples of 4 bytes
    int rowSize = imgSize * 3;                              // 3 bytes per pixel (BGR)
    int padding = (4 - (rowSize % 4)) % 4;                 // Padding bytes needed
    int paddedRowSize = rowSize + padding;

    int fileSize = 54 + paddedRowSize * imgSize;            // Header + pixel data

    // Open file in binary mode (CRITICAL for BMP)
    ofstream file(filename, ios::binary);
    if (!file) {
        cerr << "Error: Could not create QR image file: " << filename << endl;
        return;
    }

    // -------------------------------------------------------------------------
    // Write BMP Header (14 bytes) — File-level information
    // -------------------------------------------------------------------------
    file.put('B'); file.put('M');                           // Magic number "BM"

    // File size (4 bytes, little-endian)
    file.put(fileSize & 0xFF);
    file.put((fileSize >> 8) & 0xFF);
    file.put((fileSize >> 16) & 0xFF);
    file.put((fileSize >> 24) & 0xFF);

    // Reserved fields (4 bytes, must be 0)
    file.put(0); file.put(0); file.put(0); file.put(0);

    // Pixel data offset (4 bytes) — always 54 for 24-bit BMP
    file.put(54); file.put(0); file.put(0); file.put(0);

    // -------------------------------------------------------------------------
    // Write DIB Header (40 bytes) — Image-level information
    // -------------------------------------------------------------------------
    // Header size (40 bytes)
    file.put(40); file.put(0); file.put(0); file.put(0);

    // Image width (4 bytes, little-endian)
    file.put(imgSize & 0xFF);
    file.put((imgSize >> 8) & 0xFF);
    file.put((imgSize >> 16) & 0xFF);
    file.put((imgSize >> 24) & 0xFF);

    // Image height (4 bytes, little-endian)
    file.put(imgSize & 0xFF);
    file.put((imgSize >> 8) & 0xFF);
    file.put((imgSize >> 16) & 0xFF);
    file.put((imgSize >> 24) & 0xFF);

    // Color planes (2 bytes, always 1)
    file.put(1); file.put(0);

    // Bits per pixel (2 bytes, 24 for RGB)
    file.put(24); file.put(0);

    // Compression (4 bytes, 0 = no compression)
    file.put(0); file.put(0); file.put(0); file.put(0);

    // Image data size (4 bytes, can be 0 for uncompressed)
    file.put(0); file.put(0); file.put(0); file.put(0);

    // Horizontal resolution (4 bytes, 2835 pixels/meter ≈ 72 DPI)
    file.put(0x13); file.put(0x0B); file.put(0); file.put(0);

    // Vertical resolution
    file.put(0x13); file.put(0x0B); file.put(0); file.put(0);

    // Colors in palette (0 = default)
    file.put(0); file.put(0); file.put(0); file.put(0);

    // Important colors (0 = all)
    file.put(0); file.put(0); file.put(0); file.put(0);

    // -------------------------------------------------------------------------
    // Write Pixel Data (bottom-to-top, BGR format)
    // BMP stores rows from bottom to top (that's just how the format works!)
    // -------------------------------------------------------------------------
    for (int y = imgSize - 1; y >= 0; y--) {
        for (int x = 0; x < imgSize; x++) {
            // Map pixel position back to grid cell
            int gridRow = y / cellSize;
            int gridCol = x / cellSize;

            if (gridRow < gridSize && gridCol < gridSize && grid[gridRow][gridCol]) {
                // BLACK pixel: B=0, G=0, R=0
                file.put(0); file.put(0); file.put(0);
            } else {
                // WHITE pixel: B=255, G=255, R=255
                file.put((char)255); file.put((char)255); file.put((char)255);
            }
        }
        // Write padding bytes at end of each row
        for (int p = 0; p < padding; p++) {
            file.put(0);
        }
    }

    file.close();
}

// =============================================================================
// generateQR: Main function to generate a QR code image
// =============================================================================
// WHAT: Creates both a BMP image and a text data file for a certificate
// HOW:  1. Combines all certificate info into a data string
//       2. Generates a grid pattern from the data
//       3. Saves as BMP image in data/qr/ directory
//       4. Also saves text file for verification simulation
// =============================================================================
string QRCode::generateQR(string certID, string hash, string name,
                            string degree, string uni) {
    // Create the data/qr/ directory if it doesn't exist
    // mkdir works on both Windows and Linux
#ifdef _WIN32
    system("mkdir data\\qr 2> nul");
#else
    system("mkdir -p data/qr");
#endif

    // Combine all certificate data into one string
    // This is what gets "encoded" into the QR pattern
    string qrData = "CREDSURE|ID:" + certID + "|HASH:" + hash +
                     "|NAME:" + name + "|DEG:" + degree + "|UNI:" + uni;

    // Generate the 2D grid pattern (33×33 like QR Version 4)
    int gridSize = 33;
    vector<vector<bool>> grid = generateGrid(qrData, gridSize);

    // Save as BMP image (each grid cell = 8×8 pixels = 264×264 pixel image)
    string imagePath = "data/qr/qr_" + certID + ".bmp";
    writeBMP(imagePath, grid, 8);

    // Also generate the text data file (for verification simulation)
    generateQRDataFile(certID, hash, name, degree, uni);

    cout << "\n>>> QR Code Generated: " << imagePath << endl;
    return imagePath;
}

// =============================================================================
// generateQRDataFile: Save the QR content as a readable text file
// =============================================================================
// WHAT: Creates a .qr text file containing the certificate data
// WHY:  Simulates what a QR scanner would extract when scanning the image
//       Used by verifyUsingQR() function for verification
// FORMAT:
//   Line 1: CREDSURE_QR_V1     (version identifier)
//   Line 2: ID:123             (certificate ID)
//   Line 3: HASH:45678         (blockchain hash)
//   Line 4: NAME:John          (student name)
//   Line 5: DEGREE:BE          (degree)
//   Line 6: UNIVERSITY:BNMIT   (university)
// =============================================================================
string QRCode::generateQRDataFile(string certID, string hash, string name,
                                    string degree, string uni) {
#ifdef _WIN32
    system("mkdir data\\qr 2> nul");
#else
    system("mkdir -p data/qr");
#endif

    string dataPath = "data/qr/qr_" + certID + ".qr";
    ofstream file(dataPath);

    if (!file) {
        cerr << "Error: Could not create QR data file!" << endl;
        return "";
    }

    // Write structured data that can be parsed for verification
    file << "CREDSURE_QR_V1" << endl;       // Version header
    file << "ID:" << certID << endl;         // Certificate ID
    file << "HASH:" << hash << endl;         // Blockchain hash
    file << "NAME:" << name << endl;         // Student name
    file << "DEGREE:" << degree << endl;     // Degree
    file << "UNIVERSITY:" << uni << endl;    // University

    file.close();

    cout << ">>> QR Data File: " << dataPath << endl;
    return dataPath;
}
