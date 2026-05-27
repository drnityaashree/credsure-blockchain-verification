#include <credsure/security/HashEngine.h>
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <vector>

namespace credsure {
namespace security {

namespace {
    constexpr uint32_t K[64] = {
        0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
        0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
        0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
        0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
        0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
        0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
        0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
        0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
        0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
        0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
        0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
        0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
        0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
        0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
        0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
        0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
    };

    constexpr uint32_t H0[8] = {
        0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
        0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u
    };

    inline uint32_t rotr(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }
    inline uint32_t ch(uint32_t x, uint32_t y, uint32_t z) { return (x & y) ^ (~x & z); }
    inline uint32_t maj(uint32_t x, uint32_t y, uint32_t z) { return (x & y) ^ (x & z) ^ (y & z); }
    inline uint32_t sigma0(uint32_t x) { return rotr(x, 2) ^ rotr(x, 13) ^ rotr(x, 22); }
    inline uint32_t sigma1(uint32_t x) { return rotr(x, 6) ^ rotr(x, 11) ^ rotr(x, 25); }
    inline uint32_t gamma0(uint32_t x) { return rotr(x, 7) ^ rotr(x, 18) ^ (x >> 3); }
    inline uint32_t gamma1(uint32_t x) { return rotr(x, 17) ^ rotr(x, 19) ^ (x >> 10); }

    void prepareMessageSchedule(const uint8_t* chunk, uint32_t* W) {
        for (int i = 0; i < 16; ++i) {
            W[i] = (static_cast<uint32_t>(chunk[i*4]) << 24) |
                   (static_cast<uint32_t>(chunk[i*4+1]) << 16) |
                   (static_cast<uint32_t>(chunk[i*4+2]) << 8) |
                   (static_cast<uint32_t>(chunk[i*4+3]));
        }
        for (int i = 16; i < 64; ++i) {
            W[i] = gamma1(W[i-2]) + W[i-7] + gamma0(W[i-15]) + W[i-16];
        }
    }

    void compressChunk(const uint32_t* W, uint32_t& h0, uint32_t& h1, uint32_t& h2,
                       uint32_t& h3, uint32_t& h4, uint32_t& h5, uint32_t& h6, uint32_t& h7) {
        uint32_t a = h0, b = h1, c = h2, d = h3;
        uint32_t e = h4, f = h5, g = h6, h = h7;
        for (int i = 0; i < 64; ++i) {
            uint32_t T1 = h + sigma1(e) + ch(e, f, g) + K[i] + W[i];
            uint32_t T2 = sigma0(a) + maj(a, b, c);
            h = g; g = f; f = e; e = d + T1;
            d = c; c = b; b = a; a = T1 + T2;
        }
        h0 += a; h1 += b; h2 += c; h3 += d;
        h4 += e; h5 += f; h6 += g; h7 += h;
    }

    std::vector<uint8_t> padMessage(const std::string& input) {
        std::vector<uint8_t> bytes(input.begin(), input.end());
        uint64_t originalBitLen = static_cast<uint64_t>(bytes.size()) * 8;
        bytes.push_back(0x80);
        size_t paddingLen = (56 - (bytes.size() % 64)) % 64;
        bytes.insert(bytes.end(), paddingLen, 0x00);
        for (int i = 7; i >= 0; --i) {
            bytes.push_back(static_cast<uint8_t>((originalBitLen >> (i*8)) & 0xFF));
        }
        return bytes;
    }
} // anonymous namespace

std::string HashEngine::SHA256(const std::string& input) {
    auto data = padMessage(input);
    uint32_t h0 = H0[0], h1 = H0[1], h2 = H0[2], h3 = H0[3];
    uint32_t h4 = H0[4], h5 = H0[5], h6 = H0[6], h7 = H0[7];
    for (size_t offset = 0; offset < data.size(); offset += 64) {
        uint32_t W[64];
        prepareMessageSchedule(&data[offset], W);
        compressChunk(W, h0, h1, h2, h3, h4, h5, h6, h7);
    }
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (uint32_t h : {h0, h1, h2, h3, h4, h5, h6, h7}) {
        oss << std::setw(8) << h;
    }
    return oss.str();
}

std::string HashEngine::SHA256File(const std::string& filePath) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) return "";
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return SHA256(buffer.str());
}

} // namespace security
} // namespace credsure
