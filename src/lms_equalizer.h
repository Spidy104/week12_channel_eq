#pragma once
#include "eigen3/Eigen/Dense"

class LMSEqualizer {
    Eigen::VectorXd w;
    double mu;
public:
    // Construct LMS equalizer with given number of taps and step size mu.
    // Throws if taps <= 0 or mu <= 0 or mu > 1.
    LMSEqualizer(int taps, double mu = 0.01);

    // Update weights using LMS algorithm: w(n+1) = w(n) - 2*mu*e*x where e = y - d.
    // Returns error e. Throws if x.size() != w.size().
    double update(const Eigen::VectorXd& x, double d);

    // Filter input x with current weights (returns w^T * x).
    // Throws if x.size() != w.size().
    double filter(const Eigen::VectorXd& x) const;

    // Reset weights to zero
    void reset();

    // Getters
    const Eigen::VectorXd& weights() const { return w; }
    double step_size() const { return mu; }
    int num_taps() const { return static_cast<int>(w.size()); }
};