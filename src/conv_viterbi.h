#pragma once
#include <vector>
#include "eigen3/Eigen/Dense"

class ViterbiK3 {
    static constexpr int K = 3; // constraint length
    static constexpr int STATES = 1 << (K - 1); // 4 states for memory 2
    // Path metrics and predecessor states
    std::vector<Eigen::VectorXf> pm;
    std::vector<std::vector<int>> path;
public:
    // Soft-decision Viterbi decode for rate 1/2 convolutional code with generators (7,5)_octal.
    // Expects llr of length 2*n where each pair is (LLR(bit0), LLR(bit1)) for an encoded symbol; LLR = log(P(bit=0)/P(bit=1)).
    // Returns recovered data bits (length n). Throws if llr length not even.
    // If force_terminal_zero=true, assumes trellis terminated in state 0 (tail bits) and forces final state selection.
    std::vector<int> decode_soft(const Eigen::VectorXf& llr, bool force_terminal_zero = false);
    // Soft-decision decode when tail bits are present: llr length corresponds to (message_bits + K - 1) symbols.
    // Returns only message_bits (discarding tail). Forces terminal zero state.
    std::vector<int> decode_soft_tail(const Eigen::VectorXf& llr, int message_bits);
    // Hard-decision Viterbi decode: input is raw encoded bits (0/1) length 2*n.
    // If force_terminal_zero=true selects ending state 0; else best metric state.
    std::vector<int> decode_hard(const std::vector<int>& code, bool force_terminal_zero = false);
    // Helper: encode data bits using (7,5) generator polynomials producing 2 bits per input.
    static std::vector<int> encode(const std::vector<int>& bits);
    // Helper: tail encode (append K-1 zeros to flush encoder to zero state at end).
    static std::vector<int> encode_tail(const std::vector<int>& bits);
};