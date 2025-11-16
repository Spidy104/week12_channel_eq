#pragma once
#include <vector>

class Hamming74 {
    static const int G[4][7];
    static const int H[3][7];
    static const int SYNDROME_TABLE[8];
public:
    static std::vector<int> encode(const std::vector<int>& data);
    static std::vector<int> decode(const std::vector<int>& code);
};