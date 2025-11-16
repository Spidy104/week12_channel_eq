#pragma once

#include <vector>
#include <stdexcept>
#include <cassert>
#include <cmath>
#include <random>

// Map a vector of bits (0 or 1) to BPSK symbols: 0 -> -1.0, 1 -> +1.0.
// Optionally, set strict=true to throw on values other than 0 or 1.
inline std::vector<double> bits_to_bpsk(const std::vector<int>& bits, bool strict = false) {
    std::vector<double> s(bits.size());
    for (size_t i = 0; i < bits.size(); ++i) {
        int bit = bits[i];
        if (strict) {
            if (bit != 0 && bit != 1) throw std::invalid_argument("bits_to_bpsk: bit must be 0 or 1");
        }
        // explicit check for equality to 1 makes mapping deterministic for non-0 values
        s[i] = (bit == 1) ? 1.0 : -1.0;
    }
    return s;
}

// Demap BPSK symbols (real values) back to bits using a decision threshold.
// Default threshold=0 maps positive/zero values to 1 and negative to 0.
inline std::vector<int> bpsk_to_bits(const std::vector<double>& r, double threshold = 0.0) {
    std::vector<int> b(r.size());
    for (size_t i = 0; i < r.size(); ++i) {
        // Treat NaNs or infinities in r as errors -- optional protection in debug builds
#ifndef NDEBUG
        assert(!std::isnan(r[i]) && "bpsk_to_bits: input contains NaN");
#endif
        b[i] = (r[i] >= threshold) ? 1 : 0;
    }
    return b;
}

// Generate a vector of random bits (0 or 1) with uniform probability.
// Uses the given seed for reproducibility. If seed=0, uses std::random_device.
inline std::vector<int> generate_random_bits(size_t n, uint64_t seed = 0) {
    std::vector<int> bits(n);
    if (seed == 0) {
        std::random_device rd;
        seed = rd();
    }
    std::mt19937_64 gen(seed);
    std::uniform_int_distribution<int> dist(0, 1);

    for (size_t i = 0; i < n; ++i) {
        bits[i] = dist(gen);
    }
    return bits;
}
