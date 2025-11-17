// hamming74.cpp
#include "hamming.hpp"

std::vector<int> Hamming74::encode(const std::vector<int>& data) {
    std::vector<int> code;
    for (size_t i = 0; i < data.size(); i += 4) {
        int d[4] = {0,0,0,0};
        for (int j = 0; j < 4 && i + j < data.size(); ++j) d[j] = data[i + j] & 1;
        // parity bits for positions 1,2,4 (1-based). Layout: [p1,p2,d1,p3,d2,d3,d4]
        const int p1 = d[0] ^ d[1] ^ d[3];
        const int p2 = d[0] ^ d[2] ^ d[3];
        const int p3 = d[1] ^ d[2] ^ d[3];
        int c[7] = {p1, p2, d[0], p3, d[1], d[2], d[3]};
        for (int k = 0; k < 7; ++k) code.push_back(c[k]);
    }
    return code;
}

std::vector<int> Hamming74::decode(const std::vector<int>& code) {
    std::vector<int> data;
    for (size_t i = 0; i < code.size(); i += 7) {
        int r[7] = {0,0,0,0,0,0,0};
        for (int j = 0; j < 7 && i + j < code.size(); ++j) r[j] = code[i + j] & 1;
        // syndrome bits
        int s1 = r[0] ^ r[2] ^ r[4] ^ r[6];
        int s2 = r[1] ^ r[2] ^ r[5] ^ r[6];
        int s3 = r[3] ^ r[4] ^ r[5] ^ r[6];
        int s = s1 + (s2 << 1) + (s3 << 2); // 1-based error position
        if (s != 0 && s >= 1 && s <= 7) r[s - 1] ^= 1; // correct single-bit error
        // extract data bits d1,d2,d3,d4 from positions 3,5,6,7
        data.push_back(r[2]); data.push_back(r[4]); data.push_back(r[5]); data.push_back(r[6]);
    }
    return data;
}