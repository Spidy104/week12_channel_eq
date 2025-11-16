#include "conv_viterbi.h"
#include <limits>
#include <stdexcept>

// Encode with generator polynomials g0=0b111 (7 octal) and g1=0b101 (5 octal)
std::vector<int> ViterbiK3::encode(const std::vector<int>& bits) {
    std::vector<int> out;
    int s = 0; // holds last K-1 bits: (u_{t-1} << 1) | u_{t-2}
    for (int b : bits) {
        b &= 1;
        const int u_t = b;
        const int u_t_1 = (s >> 1) & 1; // previous bit
        const int u_t_2 = s & 1;        // bit before that
        int out0 = u_t ^ u_t_1 ^ u_t_2; // g0 = 111
        int out1 = u_t ^ u_t_2;         // g1 = 101
        out.push_back(out0);
        out.push_back(out1);
        // update state: new memory bits become u_t (most recent) and u_t_1 (second most recent)
        s = u_t << 1 | u_t_1;
    }
    return out;
}

std::vector<int> ViterbiK3::encode_tail(const std::vector<int>& bits) {
    std::vector<int> out = encode(bits);
    // append K-1 zeros
    std::vector tail(K - 1, 0);
    auto tail_enc = encode(tail); // encoder continues from existing internal state; need to re-run from scratch with combined bits
    // To correctly handle state continuity, re-encode concatenated bits:
    std::vector<int> all(bits);
    all.insert(all.end(), tail.begin(), tail.end());
    return encode(all);
}

std::vector<int> ViterbiK3::decode_soft(const Eigen::VectorXf& llr, bool force_terminal_zero) {
    if (llr.size() % 2 != 0) throw std::invalid_argument("decode_soft: llr length must be even (pairs of two)");
    const int n = llr.size() / 2;
    pm.assign(n + 1, Eigen::VectorXf::Constant(STATES, -std::numeric_limits<float>::infinity()));
    path.assign(n + 1, std::vector<int>(STATES, -1));
    pm[0](0) = 0.0f; // only state 0 valid at start

    for (int t = 0; t < n; ++t) {
        const float llr0 = llr(2 * t);
        const float llr1 = llr(2 * t + 1);
        for (int s = 0; s < STATES; ++s) {
            const float prev_metric = pm[t](s);
            if (prev_metric == -std::numeric_limits<float>::infinity()) continue; // unreachable
            for (int input = 0; input < 2; ++input) {
                const int u_t = input;
                int u_t_1 = (s >> 1) & 1; // previous bit
                int u_t_2 = s & 1;        // bit before that
                int out0 = u_t ^ u_t_1 ^ u_t_2; // g0
                int out1 = u_t ^ u_t_2;         // g1
                // branch contribution: if predicted bit is 0 add +LLR else -LLR
                float branch = (out0 == 0 ? llr0 : -llr0) + (out1 == 0 ? llr1 : -llr1);
                int next_s = (u_t << 1) | u_t_1; // update memory
                float new_metric = prev_metric + branch;
                if (new_metric > pm[t + 1](next_s)) {
                    pm[t + 1](next_s) = new_metric;
                    path[t + 1][next_s] = s;
                }
            }
        }
    }

    int best_state = 0;
    if (force_terminal_zero) {
        best_state = 0; // require termination in zero state
    } else {
        for (int s = 1; s < STATES; ++s) if (pm[n](s) > pm[n](best_state)) best_state = s;
    }

    std::vector<int> decoded_bits(n);
    for (int t = n; t > 0; --t) {
        const int prev_state = path[t][best_state];
        decoded_bits[t - 1] = (best_state >> 1) & 1; // input bit recovered
        best_state = prev_state;
    }
    return decoded_bits;
}

std::vector<int> ViterbiK3::decode_soft_tail(const Eigen::VectorXf& llr, const int message_bits) {
    if (llr.size() % 2 != 0) throw std::invalid_argument("decode_soft_tail: llr length must be even");
    int total_bits = llr.size() / 2; // includes tail
    if (message_bits + K - 1 != total_bits) throw std::invalid_argument("decode_soft_tail: length mismatch with tail bits");
    auto full = decode_soft(llr, true);
    if (static_cast<int>(full.size()) != total_bits) throw std::runtime_error("decode_soft_tail: internal size error");
    return std::vector(full.begin(), full.begin() + message_bits);
}

std::vector<int> ViterbiK3::decode_hard(const std::vector<int>& code, const bool force_terminal_zero) {
    if (code.size() % 2 != 0) throw std::invalid_argument("decode_hard: code length must be even");
    int n = 2;
    Eigen::VectorXf llr(code.size());
    // map hard bits to strong LLR values
    for (size_t i = 0; i < code.size(); ++i) llr(i) = code[i] == 0 ? 12.0f : -12.0f;
    return decode_soft(llr, force_terminal_zero);
}
