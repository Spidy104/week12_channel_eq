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
    return v; // FIX: add missing return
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
        const int delay = static_cast<int>(h.size()) - 1;
        const int raw_available = static_cast<int>(rx_bits_raw.size()) - delay;
        const int raw_aligned = std::max(0, std::min(static_cast<int>(tx_bits.size()), raw_available));
        std::vector<int> tx_bits_aligned(tx_bits.begin(), tx_bits.begin() + raw_aligned);
        std::vector<int> rx_bits_raw_aligned(rx_bits_raw.begin() + delay, rx_bits_raw.begin() + delay + raw_aligned);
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
        eq_out.reserve(rx_raw.size() - training_samples);
        for (int i = training_samples; i < rx_raw.size(); ++i) {
            Eigen::VectorXd x = tap_delay_line(rx_raw, i, eq_taps);
            eq_out.push_back(eq.filter(x));
        }
        auto rx_bits_eq = bpsk_to_bits(eq_out);
        const int eq_available = static_cast<int>(rx_bits_eq.size());
        const int tx_eq_start = std::max(0, training_samples - 2);
        const int eq_aligned = std::max(0, std::min(static_cast<int>(tx_bits.size()) - tx_eq_start, eq_available));
        std::vector<int> tx_bits_eq_aligned(tx_bits.begin() + tx_eq_start, tx_bits.begin() + tx_eq_start + eq_aligned);
        std::vector<int> rx_bits_eq_aligned(rx_bits_eq.begin(), rx_bits_eq.begin() + eq_aligned);
        double ber2 = compute_ber(tx_bits_eq_aligned, rx_bits_eq_aligned);
        ber_eq.push_back(ber2);

        // ===== Scenario 3: Convolutional Coding + Viterbi =====
        const int msg_bits = static_cast<int>(tx_bits.size());
        auto coded_bits = ViterbiK3::encode_tail(tx_bits);
        auto coded_symbols_vec = bits_to_bpsk(coded_bits);
        Eigen::VectorXd coded_symbols = to_eigen(coded_symbols_vec);

        // Apply same multipath channel and AWGN as uncoded case
        Eigen::VectorXd coded_ch = multipath(coded_symbols, h);
        Eigen::VectorXd coded_rx = awgn(coded_ch, snr);

        // Train an LMS equalizer on the coded stream using the known transmitted symbols (aligned by channel delay)
        LMSEqualizer eq_c(eq_taps, mu);
        const int coded_samples = static_cast<int>(coded_rx.size());
        const int training_len_c = std::min(training_samples, coded_samples);
        const int channel_delay = static_cast<int>(h.size()) - 1;
        for (int i = eq_taps; i < training_len_c; ++i) {
            Eigen::VectorXd x = tap_delay_line(coded_rx, i, eq_taps);
            double d = (i - channel_delay >= 0 && i - channel_delay < coded_symbols.size()) ? coded_symbols(i - channel_delay) : 0.0;
            eq_c.update(x, d);
        }

        // Filter entire coded stream with the learned equalizer
        std::vector<double> coded_eq(coded_samples, 0.0);
        for (int i = eq_taps - 1; i < coded_samples; ++i) {
            Eigen::VectorXd x = tap_delay_line(coded_rx, i, eq_taps);
            coded_eq[i] = eq_c.filter(x);
        }

        const int coded_available = coded_samples - channel_delay;
        const int coded_aligned = std::max(0, std::min(static_cast<int>(coded_symbols.size()), coded_available));
        std::vector<double> coded_eq_aligned(coded_eq.begin() + channel_delay, coded_eq.begin() + channel_delay + coded_aligned);

        double snr_linear = std::pow(10.0, snr / 10.0);
        double signal_power_coded = coded_symbols.squaredNorm() / static_cast<double>(coded_symbols.size());
        if (signal_power_coded == 0.0) signal_power_coded = 1.0;
        double noise_var = signal_power_coded / (2.0 * snr_linear);

        Eigen::VectorXf llr(coded_eq_aligned.size());
        for (int i = 0; i < llr.size(); ++i) {
            llr(i) = static_cast<float>(-2.0 * coded_eq_aligned[static_cast<size_t>(i)] / noise_var);
        }

        ViterbiK3 vit;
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