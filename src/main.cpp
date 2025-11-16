#include "bpsk.hpp"
#include "channel.hpp"
#include "conv_viterbi.h"
#include "lms_equalizer.h"
#include <fstream>
#include <iostream>
#include <algorithm>
#include "matplotlibcpp.h"

namespace plt = matplotlibcpp;

// Helper: convert std::vector<double> to Eigen::VectorXd
inline Eigen::VectorXd to_eigen(const std::vector<double>& v) {
    Eigen::VectorXd ev(v.size());
    for (size_t i = 0; i < v.size(); ++i) ev(i) = v[i];
    return ev;
}

// Helper: convert Eigen::VectorXd to std::vector<double>
inline std::vector<double> from_eigen(const Eigen::VectorXd& ev) {
    std::vector<double> v(ev.size());
    for (Eigen::Index i = 0; i < ev.size(); ++i) v[i] = ev(i);
    return v;
}

// Helper: compute BER between two bit vectors
inline double compute_ber(const std::vector<int>& tx_bits, const std::vector<int>& rx_bits) {
    size_t n = std::min(tx_bits.size(), rx_bits.size());
    int errors = 0;
    for (size_t i = 0; i < n; ++i) {
        if (tx_bits[i] != rx_bits[i]) errors++;
    }
    return (n > 0) ? static_cast<double>(errors) / n : 0.0;
}

// Helper: extract tap-delay line from signal
inline Eigen::VectorXd tap_delay_line(const Eigen::VectorXd& signal, int idx, int taps) {
    Eigen::VectorXd x = Eigen::VectorXd::Zero(taps);
    for (int i = 0; i < taps; ++i) {
        int pos = idx - i;
        if (pos >= 0 && pos < signal.size()) x(i) = signal(pos);
    }
    return x;
}

int main() {
    std::array<double, 9> snr_db {0, 2, 4, 6, 8, 10, 12, 14, 15};
    std::vector<double> ber_raw, ber_eq, ber_coded;
    std::vector<double> snr_vec(snr_db.begin(), snr_db.end());

    std::ofstream csv("benchmarks/ber_results.csv");
    csv << "SNR,BER_raw,BER_eq,BER_coded\n";

    for (double snr : snr_db) {
        constexpr int training_samples = 500;
        constexpr double mu = 0.005;
        constexpr int eq_taps = 7;
        constexpr int num_bits = 10000;
        std::cout << "Processing SNR = " << snr << " dB..." << std::endl;

        // Generate random bits
        auto tx_bits = generate_random_bits(num_bits, 12345);
        auto tx_symbols_vec = bits_to_bpsk(tx_bits);
        Eigen::VectorXd tx_symbols = to_eigen(tx_symbols_vec);

        // Multipath channel
        std::vector h{0.8, 0.4, -0.2};
        Eigen::VectorXd ch_out = multipath(tx_symbols, h);

        // Add AWGN noise
        Eigen::VectorXd rx_raw = awgn(ch_out, snr);

        // ===== Scenario 1: Raw (no equalization) =====
        auto rx_raw_vec = from_eigen(rx_raw);
        auto rx_bits_raw = bpsk_to_bits(rx_raw_vec);
        // Align sizes (channel adds delay)
        int delay = h.size() - 1;
        std::vector tx_bits_aligned(tx_bits.begin(), tx_bits.begin() + std::min((int)tx_bits.size(), (int)rx_bits_raw.size() - delay));
        std::vector rx_bits_raw_aligned(rx_bits_raw.begin() + delay, rx_bits_raw.begin() + delay + tx_bits_aligned.size());
        double ber1 = compute_ber(tx_bits_aligned, rx_bits_raw_aligned);
        ber_raw.push_back(ber1);

        // ===== Scenario 2: LMS Equalization =====
        LMSEqualizer eq(eq_taps, mu);
        // Training phase
        for (int i = eq_taps; i < training_samples && i < rx_raw.size(); ++i) {
            Eigen::VectorXd x = tap_delay_line(rx_raw, i, eq_taps);
            double d = (i - 2 >= 0 && i - 2 < tx_symbols.size()) ? tx_symbols(i - 2) : 0.0;
            eq.update(x, d);
        }
        // Decision phase
        std::vector<double> eq_out;
        for (int i = training_samples; i < rx_raw.size(); ++i) {
            Eigen::VectorXd x = tap_delay_line(rx_raw, i, eq_taps);
            eq_out.push_back(eq.filter(x));
        }
        auto rx_bits_eq = bpsk_to_bits(eq_out);
        std::vector<int> tx_bits_eq_aligned(tx_bits.begin() + training_samples - 2,
                                            tx_bits.begin() + training_samples - 2 + std::min((int)tx_bits.size() - training_samples + 2, (int)rx_bits_eq.size()));
        std::vector<int> rx_bits_eq_aligned(rx_bits_eq.begin(), rx_bits_eq.begin() + tx_bits_eq_aligned.size());
        double ber2 = compute_ber(tx_bits_eq_aligned, rx_bits_eq_aligned);
        ber_eq.push_back(ber2);

        // ===== Scenario 3: Convolutional Coding + Viterbi =====
        auto coded_bits = ViterbiK3::encode_tail(tx_bits);
        auto coded_symbols_vec = bits_to_bpsk(coded_bits);
        Eigen::VectorXd coded_symbols = to_eigen(coded_symbols_vec);
        Eigen::VectorXd coded_ch = multipath(coded_symbols, h);
        Eigen::VectorXd coded_rx = awgn(coded_ch, snr);

        // Simple reception without equalization for coded case (Viterbi handles soft decisions)
        // Account for multipath delay: take only the first coded_bits.size() symbols
        int coded_len = coded_bits.size();
        Eigen::VectorXd coded_rx_trimmed = coded_rx.head(std::min((int)coded_rx.size(), coded_len));

        // Convert to LLR (approximate: for BPSK with noise)
        double noise_var = std::pow(10.0, -snr / 10.0);
        Eigen::VectorXf llr(coded_rx_trimmed.size());
        for (int i = 0; i < coded_rx_trimmed.size(); ++i) {
            llr(i) = 2.0f * coded_rx_trimmed(i) / noise_var; // soft LLR
        }

        ViterbiK3 vit;
        int msg_bits = tx_bits.size();
        auto decoded_bits = vit.decode_soft_tail(llr, msg_bits);
        double ber3 = compute_ber(tx_bits, decoded_bits);
        ber_coded.push_back(ber3);

        // Write to CSV
        csv << snr << "," << ber1 << "," << ber2 << "," << ber3 << "\n";
        std::cout << "  BER_raw: " << ber1 << ", BER_eq: " << ber2 << ", BER_coded: " << ber3 << std::endl;
    }

    csv.close();
    std::cout << "Results written to benchmarks/ber_results.csv" << std::endl;

    return 0;
}