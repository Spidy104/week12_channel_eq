#include "lms_equalizer.h"
#include "lms_equalizer.h"
#include <cmath>


LMSEqualizer::LMSEqualizer(const int taps, const double mu)
    : w(), mu(mu) {
    if (taps <= 0) throw std::invalid_argument("LMSEqualizer: taps must be > 0");
    if (mu <= 0.0 || mu > 1.0) throw std::invalid_argument("LMSEqualizer: mu must be in (0, 1]");
    if (!std::isfinite(mu)) throw std::invalid_argument("LMSEqualizer: mu must be finite");

    w = Eigen::VectorXd::Zero(taps);
}

double LMSEqualizer::update(const Eigen::VectorXd& x, double d) {
    if (x.size() != w.size()) {
        throw std::invalid_argument("LMSEqualizer::update: x size mismatch");
    }
    if (!std::isfinite(d)) {
        throw std::invalid_argument("LMSEqualizer::update: d must be finite");
    }

    double y = w.dot(x);
    double e = d - y;  // error = desired - output
    w += 2.0 * mu * e * x;  // gradient descent: minimize E[e^2]
    return e;
}

double LMSEqualizer::filter(const Eigen::VectorXd& x) const {
    if (x.size() != w.size()) {
        throw std::invalid_argument("LMSEqualizer::filter: x size mismatch");
    }
    return w.dot(x);
}

void LMSEqualizer::reset() {
    w.setZero();
}
