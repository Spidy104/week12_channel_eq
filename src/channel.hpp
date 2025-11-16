#pragma once
#include <vector>
#include <random>
#include <stdexcept>
#include <cmath>
#include "eigen3/Eigen/Dense"

inline Eigen::VectorXd multipath(const Eigen::VectorXd& x, const std::vector<double>& h) {
    // Convolve x with impulse response h (linear convolution). Returns a vector
    // of length x.size() + h.size() - 1. Throws if `h` is empty or if any
    // input contains NaN/Inf.
    if (h.empty()) throw std::invalid_argument("multipath: impulse response h must not be empty");

    const Eigen::Index nx = x.size();
    const auto nh = static_cast<Eigen::Index>(h.size());

    // validate inputs for NaN/Inf
    for (Eigen::Index i = 0; i < nx; ++i) {
        if (!std::isfinite(x(i))) throw std::invalid_argument("multipath: x contains NaN or Inf");
    }
    for (Eigen::Index k = 0; k < nh; ++k) {
        if (!std::isfinite(h[static_cast<std::size_t>(k)])) throw std::invalid_argument("multipath: h contains NaN or Inf");
    }

    Eigen::VectorXd y = Eigen::VectorXd::Zero(nx + nh - 1);
    for (Eigen::Index n = 0; n < nx; ++n) {
        for (Eigen::Index k = 0; k < nh; ++k) {
            y(n + k) += x(n) * h[static_cast<std::size_t>(k)];
        }
    }
    return y;
}

inline Eigen::VectorXd awgn(const Eigen::VectorXd& x, double snr_db, uint64_t seed = 42) {
    // Additive white gaussian noise. The noise standard deviation is computed
    // from the requested SNR (dB) relative to the *average* symbol power of x.
    // If x has zero power, we fall back to unit power so noise is still added.
    const Eigen::Index nx = x.size();
    if (nx == 0) return {};

    // validate inputs for NaN/Inf
    for (Eigen::Index i = 0; i < nx; ++i) {
        if (!std::isfinite(x(i))) throw std::invalid_argument("awgn: x contains NaN or Inf");
    }

    const double snr = std::pow(10.0, snr_db / 10.0);
    double signal_power = x.squaredNorm() / static_cast<double>(nx);
    if (signal_power == 0.0) signal_power = 1.0; // assume unit power when x==0
    const double sigma = std::sqrt(signal_power / (2.0 * snr));

    // use 64-bit mt engine to consume the full seed width
    std::mt19937_64 gen(seed);
    std::normal_distribution<double> noise(0.0, sigma);
    Eigen::VectorXd y = x;
    for (Eigen::Index i = 0; i < y.size(); ++i) y(i) += noise(gen);
    return y;
}