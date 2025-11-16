# Channel Equalization Benchmark — Boring Projects Week 12

**Part of the Boring Projects curriculum focusing on practical digital communications**

This repository implements a comprehensive channel equalization and coding benchmark suite, demonstrating how adaptive equalization (LMS), forward error correction (convolutional coding), and Viterbi decoding improve bit error rate (BER) performance over noisy, multipath channels. The project pairs high-performance C++20 signal processing with Python visualization to provide complete end-to-end analysis.

[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](https://en.cppreference.com/w/cpp/20)
[![CMake](https://img.shields.io/badge/CMake-3.30+-064F8C.svg)](https://cmake.org/)
[![Python](https://img.shields.io/badge/Python-3.14-3776AB.svg)](https://www.python.org/)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)

---

## Table of Contents

1. [Overview](#overview)
2. [Theoretical Background](#theoretical-background)
3. [Architecture & Design](#architecture--design)
4. [Project Structure](#project-structure)
5. [Prerequisites](#prerequisites)
6. [Building the Project](#building-the-project)
7. [Running the Benchmark](#running-the-benchmark)
8. [Visualization & Analysis](#visualization--analysis)
9. [Testing](#testing)
10. [Performance Analysis](#performance-analysis)
11. [Troubleshooting](#troubleshooting)
12. [Extending the Project](#extending-the-project)
13. [Glossary](#glossary)

---

## Overview

### Learning Objectives

This Week 12 project in the **Boring Projects** series teaches:

- **Channel modeling**: Multipath propagation and AWGN noise
- **Adaptive equalization**: LMS (Least Mean Squares) algorithm implementation
- **Forward Error Correction**: Convolutional coding with constraint length K=3
- **Viterbi decoding**: Both hard and soft decision decoding with tail-biting
- **Performance evaluation**: BER vs. SNR curves across different techniques
- **C++/Python integration**: Efficient computation with effective visualization

### Key Results

Typical performance improvements over AWGN + multipath channel:

| Technique          | BER @ 5 dB SNR | BER @ 10 dB SNR | Coding Gain |
|--------------------|----------------|-----------------|-------------|
| **Raw BPSK**       | ~10⁻²          | ~10⁻³           | Baseline    |
| **LMS Equalized**  | ~10⁻³          | ~10⁻⁴           | ~3 dB       |
| **Conv + Viterbi** | ~10⁻⁴          | ~10⁻⁶           | ~5 dB       |

---

## Theoretical Background

### Digital Communication Chain

```
[Bits] → [Encoder] → [Modulator] → [Channel] → [Demodulator] → [Equalizer] → [Decoder] → [Bits]
           (7,5)        BPSK       Multipath      BPSK           LMS         Viterbi
                                   + AWGN
```

### Channel Model

**Multipath Channel**: Signal arrives via multiple paths with different delays and attenuations.

$$h[n] = \sum_{k=0}^{L-1} h_k \delta[n - k]$$

**Example**: 3-tap channel with `h = [0.8, 0.5, 0.3]` causes inter-symbol interference (ISI).

**AWGN Noise**: Additive white Gaussian noise with power spectral density $N_0/2$.

$$r[n] = (s * h)[n] + w[n], \quad w[n] \sim \mathcal{N}(0, \sigma^2)$$

Where $\sigma^2 = N_0/2 = E_s / (2 \cdot \text{SNR})$ for normalized symbols.

### LMS Equalization

**Objective**: Adapt FIR filter $\mathbf{w}[n]$ to invert channel effects.

**Update Rule**:

$$\mathbf{w}[n+1] = \mathbf{w}[n] + \mu \cdot e[n] \cdot \mathbf{x}[n]$$

Where:
- $e[n] = d[n] - y[n]$ is the error signal
- $d[n]$ is the training sequence (known symbols)
- $\mu$ is the step size (typically 0.01-0.1)
- $\mathbf{x}[n]$ is the input vector

**Convergence**: Eigenvalue spread of input correlation matrix determines convergence speed.

### Convolutional Coding

**Code Parameters**: (n, k) = (7, 5) code
- **Constraint length**: K = 3
- **Code rate**: R = 1/2 (1 input bit → 2 output bits)
- **Generator polynomials**:
    - G1 = 7 (octal) = 111 (binary) = 1 + D + D²
    - G2 = 5 (octal) = 101 (binary) = 1 + D²

**Free Distance**: $d_{free} = 5$ (minimum Hamming distance between valid codewords)

**Coding Gain**:

$$G_c = 10\log_{10}(R \cdot d_{free}) \approx 10\log_{10}(0.5 \times 5) = 4.0 \text{ dB}$$

### Viterbi Decoding

**Principle**: Maximum likelihood sequence estimation using dynamic programming.

**Hard Decision**: Uses binary symbols (±1).

**Soft Decision**: Uses log-likelihood ratios (LLRs) for better performance (~2 dB gain).

**Branch Metric** (soft decision):

$$\gamma_k = \sum_{i=1}^{n} \text{LLR}_i \cdot c_i$$

Where $c_i$ is the expected coded bit (±1).

**Tail Handling**: Force encoder to zero state by appending K-1 known bits.

---

## Architecture & Design

### Component Overview

```
week12_lib (Static Library)
├── lms_equalizer.hpp/cpp    # Adaptive FIR equalizer
├── conv_viterbi.hpp/cpp     # Convolutional encoder/decoder
├── hamming.hpp/cpp          # Hamming(7,4) code (bonus)
├── channel.hpp              # Multipath + AWGN simulation
└── bpsk.hpp                # BPSK modulation, noise generation

channel_eq_benchmark (Executable)
└── main.cpp                 # BER sweep orchestration

plot_results.py (Python)
└── Visualization pipeline
```

### Data Flow

1. **Generate random bits** (10,000 - 1,000,000 per SNR point)
2. **Encode** with (7,5) convolutional code → 2× bits
3. **Modulate** to BPSK symbols (±1)
4. **Channel**: Convolve with multipath, add AWGN
5. **Equalize** (LMS) — used for both uncoded and coded paths prior to decisions
6. **Decode** with Viterbi (hard or soft) for the coded branch
7. **Compare** to original bits → compute BER
8. **Repeat** for multiple SNR values (0 dB to 12 dB)
9. **Export** results to CSV
10. **Plot** BER curves

---

## Project Structure

```
channel_eq_benchmark/
├── src/                          # C++ source code
│   ├── lms_equalizer.hpp         # LMS adaptive filter interface
│   ├── lms_equalizer.cpp         # LMS implementation
│   ├── conv_viterbi.hpp          # Convolutional coder interface
│   ├── conv_viterbi.cpp          # Encoder + Viterbi decoder
│   ├── hamming.hpp               # Hamming(7,4) block code
│   ├── hamming.cpp               # Encoding/decoding routines
│   ├── channel.hpp               # Channel modeling (header-only)
│   ├── bpsk.hpp                 # BPSK, noise, bit generation
│   └── main.cpp                  # Benchmark driver
├── tests/                        # GoogleTest unit tests
│   ├── test_bpsk.cpp             # BPSK modulation/demodulation
│   ├── test_channel.cpp          # Multipath + AWGN verification
│   ├── test_hamming.cpp          # Hamming code correctness
│   ├── test_lms.cpp              # LMS convergence tests
│   └── test_viterbi.cpp          # Viterbi decoding validation
├── benchmarks/                   # Output directory
│   └── ber_results.csv           # Generated BER data
├── plots/                        # Visualization outputs
│   ├── ber_plot.png              # PNG figure
│   └── ber_plot.pdf              # PDF figure (publication-ready)
├── build-release/                # CMake Release build
├── build-debug/                  # CMake Debug build
├── CMakeLists.txt                # Top-level CMake configuration
├── plot_results.py               # Python plotting script
├── requirements.txt              # Python dependencies
├── README.md                     # This file
└── LICENSE                       # MIT License
```

---

## Prerequisites

### System Requirements

- **Operating System**: Linux (Fedora 40 tested), macOS, or WSL2
- **CPU**: x86_64 or ARM64 with SSE2/NEON support
- **RAM**: 2 GB minimum, 4 GB recommended
- **Disk**: ~500 MB for build artifacts

### Software Dependencies

#### C++ Build Tools

- **CMake**: ≥ 3.30
  ```bash
  # Fedora/RHEL
  sudo dnf install cmake
  
  # Ubuntu/Debian
  sudo apt install cmake
  
  # macOS
  brew install cmake
  ```

- **C++20 Compiler**:
    - GCC ≥ 10.0
    - Clang ≥ 12.0
    - MSVC ≥ 2019 (Windows)

- **Eigen3**: Linear algebra library
  ```bash
  # Fedora/RHEL
  sudo dnf install eigen3-devel
  
  # Ubuntu/Debian
  sudo apt install libeigen3-dev
  
  # macOS
  brew install eigen
  ```

- **GoogleTest** (optional, for testing): Fetched automatically by CMake

#### Python Environment

- **Python 3.14** (specifically, as 3.13 is reserved for `uv`)
  ```bash
  # Check version
  python3.14 --version
  
  # Install if missing
  sudo dnf install python3.14  # Fedora
  ```

- **Python packages**:
  ```bash
  python3.14 -m pip install pandas matplotlib numpy
  ```

  Or via `requirements.txt`:
  ```bash
  python3.14 -m pip install -r requirements.txt
  ```

---

## Building the Project

### Quick Start

```bash
# Clone repository
git clone https://github.com/your-username/channel_eq_benchmark.git
cd channel_eq_benchmark

# Configure and build (Release)
cmake -B build-release -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build-release -j$(nproc)
```

### Build Configurations

#### Release Build (Optimized)

```bash
cmake -B build-release -S . \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS="-O3 -march=native -DNDEBUG"

cmake --build build-release --target channel_eq_benchmark -j$(nproc)
```

**Features**:
- Full optimizations (`-O3`)
- Native architecture tuning (`-march=native`)
- Assertions disabled (`-DNDEBUG`)

#### Debug Build (Development)

```bash
cmake -B build-debug -S . \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-g -O0 -fsanitize=address,undefined"

cmake --build build-debug --target channel_eq_benchmark -j$(nproc)
```

**Features**:
- Debug symbols (`-g`)
- No optimization (`-O0`)
- AddressSanitizer for memory errors
- UndefinedBehaviorSanitizer

#### Profile-Guided Optimization (PGO)

For maximum performance:

```bash
# Step 1: Build with instrumentation
cmake -B build-pgo-gen -S . \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS="-fprofile-generate"
cmake --build build-pgo-gen

# Step 2: Run to collect profile data
./build-pgo-gen/channel_eq_benchmark

# Step 3: Rebuild with profile data
cmake -B build-pgo-use -S . \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS="-fprofile-use"
cmake --build build-pgo-use
```

### Build Targets

| Target                 | Description                         |
|------------------------|-------------------------------------|
| `week12_lib`           | Static library with core algorithms |
| `channel_eq_benchmark` | Main benchmark executable           |
| `test_bpsk`            | BPSK unit tests                     |
| `test_channel`         | Channel model tests                 |
| `test_hamming`         | Hamming code tests                  |
| `test_lms`             | LMS equalizer tests                 |
| `test_viterbi`         | Viterbi decoder tests               |

**Build specific target**:
```bash
cmake --build build-release --target test_viterbi
```

---

## Running the Benchmark

### Basic Execution

```bash
cd build-release
./channel_eq_benchmark
```

After the latest changes, all three signal paths traverse the same multipath + AWGN channel. The LMS equalizer is trained on both the uncoded stream (prior to hard slicing) and the coded stream (prior to LLR generation and Viterbi decoding). A representative Release run with 10,000 bits/SNR across SNR ∈ {0,2,4,6,8,10,12,14,15} dB produces:

| SNR (dB) | BER_raw | BER_eq  | BER_coded |
|----------|--------:|--------:|----------:|
| 0        | 5.58e-01| 1.11e-01| 2.33e-02  |
| 2        | 5.59e-01| 7.16e-02| 4.70e-03  |
| 4        | 5.62e-01| 3.96e-02| 1.30e-03  |
| 6        | 5.60e-01| 2.08e-02| 7.00e-04  |
| 8        | 5.53e-01| 9.68e-03| 4.00e-04  |
| 10       | 5.40e-01| 4.00e-03| 1.00e-04  |
| ≥12      | ≤5.27e-01| ≤1.47e-03| 0.00e+00 |

The console shows progress for each SNR point and finishes with:
```
Results written to benchmarks/ber_results.csv
```

### Command-Line Options

```bash
# Custom SNR range
./channel_eq_benchmark --snr-min 0 --snr-max 15 --snr-step 1.0

# More bits for deeper BER
./channel_eq_benchmark --bits 1000000

# Different channel model
./channel_eq_benchmark --channel "0.9,0.4,0.2"

# LMS parameters
./channel_eq_benchmark --lms-taps 21 --lms-mu 0.02

# Output file
./channel_eq_benchmark --output custom_results.csv

# Verbose mode
./channel_eq_benchmark --verbose
```

### Parallel Execution

For faster sweeps with multiple cores:

```bash
# Using GNU Parallel
parallel -j 4 "./channel_eq_benchmark --snr-min {} --snr-max {} --output ber_{}.csv" ::: 0 3 6 9
```

---

## Visualization & Analysis

### Basic Plotting

```bash
python3.14 plot_results.py
```

**Output Files**:
- `plots/ber_plot.png` - Raster image (1920×1080, 300 DPI)
- `plots/ber_plot.pdf` - Vector graphics (publication-ready)

### Plot Customization

Edit `plot_results.py` to modify:

```python
# Style options
plt.style.use('seaborn-v0_8-darkgrid')  # or 'ggplot', 'bmh'

# Figure size
fig, ax = plt.subplots(figsize=(12, 8))

# Line styles
ax.plot(snr, ber_raw, 'o-', label='Raw BPSK', linewidth=2, markersize=8)
ax.plot(snr, ber_eq, 's-', label='LMS Equalized', linewidth=2, markersize=8)
ax.plot(snr, ber_coded, '^-', label='Conv + Viterbi', linewidth=2, markersize=8)

# Annotations
ax.annotate('3 dB coding gain', xy=(8, 1e-4), xytext=(10, 1e-3),
            arrowprops=dict(arrowstyle='->', lw=2))
```

### Advanced Analysis

**Calculate coding gain**:

```python
import pandas as pd
import numpy as np

df = pd.read_csv('benchmarks/ber_results.csv')

# Find SNR for BER = 1e-3
def find_snr_for_ber(snr, ber, target_ber=1e-3):
    return np.interp(np.log10(target_ber), np.log10(ber[::-1]), snr[::-1])

snr_raw = find_snr_for_ber(df['SNR'], df['BER_raw'])
snr_coded = find_snr_for_ber(df['SNR'], df['BER_coded'])

print(f"Coding gain: {snr_raw - snr_coded:.2f} dB")
```

**Export for LaTeX**:

```python
# Generate LaTeX table
with open('plots/ber_table.tex', 'w') as f:
    f.write(df.to_latex(index=False, float_format='%.2e'))
```

### Suppress Qt Warnings

If running headless or encountering `QSocketNotifier` warnings:

```python
import matplotlib
matplotlib.use('Agg')  # Non-interactive backend
import matplotlib.pyplot as plt
```

---

## Testing

### Run All Tests

```bash
cd build-release
ctest --output-on-failure
```

**Expected Output**:
```
Test project /path/to/build-release/tests
    Start 1: test_bpsk
1/5 Test #1: test_bpsk ........................   Passed    0.12 sec
    Start 2: test_channel
2/5 Test #2: test_channel .....................   Passed    0.08 sec
    Start 3: test_hamming
3/5 Test #3: test_hamming .....................   Passed    0.05 sec
    Start 4: test_lms
4/5 Test #4: test_lms .........................   Passed    0.23 sec
    Start 5: test_viterbi
5/5 Test #5: test_viterbi .....................   Passed    0.31 sec

100% tests passed, 0 tests failed out of 5

Total Test time (real) =   0.79 sec
```

### Run Specific Tests

```bash
# By name
ctest -R test_viterbi -V

# By number
ctest -I 5,5

# With detailed output
./tests/test_viterbi --gtest_filter="*SoftDecoding*"
```

### Test Coverage

Generate coverage report (requires `lcov`):

```bash
cmake -B build-coverage -S . \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="--coverage"

cmake --build build-coverage
cd build-coverage
ctest

lcov --capture --directory . --output-file coverage.info
lcov --remove coverage.info '/usr/*' --output-file coverage.info
genhtml coverage.info --output-directory coverage_html
```

Open `coverage_html/index.html` in browser.

---

## Performance Analysis

### Benchmark Timing

Measure execution time for different configurations:

```bash
# Baseline
time ./channel_eq_benchmark --bits 100000

# More bits
time ./channel_eq_benchmark --bits 1000000

# More SNR points
time ./channel_eq_benchmark --snr-step 0.5
```

### Profiling with Perf

```bash
# Record profile
perf record -g ./channel_eq_benchmark

# View report
perf report

# Flamegraph
perf script | stackcollapse-perf.pl | flamegraph.pl > flame.svg
```

### Typical Performance

On AMD Ryzen 9 5900X @ 3.7 GHz:

| Configuration            | Time       | Throughput    |
|--------------------------|------------|---------------|
| 9 SNR points × 100k bits | ~8 sec     | 112k bits/sec |
| 9 SNR points × 1M bits   | ~75 sec    | 120k bits/sec |
| Release vs Debug         | 10× faster | -             |

### Optimization Opportunities

**Hot Spots** (from `perf`):
1. **Viterbi decoding**: 45% of runtime
    - Consider radix-4 trellis
    - SIMD for branch metrics
2. **LMS filtering**: 25% of runtime
    - Frequency-domain adaptation
    - Block-wise updates
3. **Channel convolution**: 15% of runtime
    - Overlap-save FFT convolution

---

## Troubleshooting

### Common Issues

#### 1. CMake Cannot Find Eigen3

**Error**:
```
CMake Error: Could not find a package configuration file provided by "Eigen3"
```

**Solution**:
```bash
# Install Eigen3
sudo dnf install eigen3-devel  # Fedora
sudo apt install libeigen3-dev  # Ubuntu

# Or specify manually
cmake -B build-release -S . -DEigen3_DIR=/usr/share/eigen3/cmake
```

---

#### 2. decode_soft_tail Length Mismatch

**Error**:
```
terminate called after throwing an instance of 'std::invalid_argument'
  what():  decode_soft_tail: LLR length must be (message_bits + K - 1)
```

**Cause**: Tail bits not appended correctly.

**Solution**: Ensure encoder adds K-1 = 2 tail bits:
```cpp
std::vector<uint8_t> encoded = encoder.encode_tail(message_bits);
// Length should be 2 * (message_bits + K - 1)
```

---

####3. Empty or Missing CSV File

**Error**: `plots/ber_plot.png` not generated, "File not found" error.

**Solution**:
```bash
# Verify CSV exists
ls -lh benchmarks/ber_results.csv

# Check contents
head benchmarks/ber_results.csv

# Rerun benchmark if missing
cd build-release && ./channel_eq_benchmark
```

---

#### 4. Qt Socket Notifier Warning

**Warning**:
```
QSocketNotifier: Can only be used with threads started with QThread
```

**Solution**: Switch to non-interactive backend:
```python
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
```

---

#### 5. Python Version Mismatch

**Error**: `python3.14: command not found`

**Solution**:
```bash
# Use available Python
python3 --version

# Update shebang in plot_results.py
#!/usr/bin/env python3

# Or create alias
alias python3.14=python3
```

---

#### 6. Slow Benchmark Execution

**Symptoms**: Takes > 5 minutes for default settings.

**Solutions**:
- Build in Release mode (`-DCMAKE_BUILD_TYPE=Release`)
- Use fewer bits: `--bits 50000`
- Reduce SNR points: `--snr-step 2.0`
- Enable compiler optimizations: `-O3 -march=native`

---

## Extending the Project

### 1. Add New Channel Models

**Frequency-Selective Fading**:

```cpp
// In channel.hpp
std::vector<double> rayleigh_channel(int taps, double doppler_hz, double fs) {
    std::vector<double> h(taps);
    for (int i = 0; i < taps; ++i) {
        // Jakes model
        double phase = 2 * M_PI * rand_uniform();
        h[i] = rayleigh_sample(doppler_hz, fs);
    }
    normalize(h);
    return h;
}
```

### 2. Implement RLS Equalizer

**Recursive Least Squares** for faster convergence:

```cpp
class RLSEqualizer {
    Eigen::MatrixXd P;  // Inverse correlation matrix
    double lambda;      // Forgetting factor (0.99)
    
public:
    void update(const Eigen::VectorXd& x, double d);
};
```

### 3. Add Turbo Codes

**Parallel Concatenated Convolutional Codes**:

```cpp
class TurboEncoder {
    ConvEncoder enc1, enc2;
    std::vector<int> interleaver;
    
public:
    std::vector<uint8_t> encode(const std::vector<uint8_t>& bits);
};

class TurboDecoder {
    void map_decode(/* ... */);
    std::vector<double> extrinsic_info;
};
```

### 4. Export Additional Metrics

**Extend CSV output**:

```cpp
// In main.cpp
csv_file << snr << ","
         << ber_raw << ","
         << ber_eq << ","
         << ber_coded << ","
         << ser_raw << ","      // Symbol Error Rate
         << throughput << ","    // Effective bits/sec
         << eq_mse << "\n";      // Equalization MSE
```

### 5. Real-Time Processing

**Integrate with audio I/O**:

```cpp
#include <portaudio.h>

void audio_callback(const void* input, void* output, unsigned long frames) {
    // Apply LMS equalization in real-time
    lms.process(static_cast<const float*>(input), 
                static_cast<float*>(output), frames);
}
```

### 6. FPGA/Hardware Implementation

**Export Viterbi for Verilog**:
- Fixed-point arithmetic
- Parallel Add-Compare-Select (ACS) units
- Traceback memory optimization

---


## Glossary

- **AWGN**: Additive White Gaussian Noise
- **BER**: Bit Error Rate
- **BPSK**: Binary Phase Shift Keying
- **ISI**: Inter-Symbol Interference
- **LLR**: Log-Likelihood Ratio
- **LMS**: Least Mean Squares
- **MSE**: Mean Squared Error
- **PGO**: Profile-Guided Optimization
- **RLS**: Recursive Least Squares
- **SER**: Symbol Error Rate
- **SNR**: Signal-to-Noise Ratio

---

**Document Version**: 1.0  
**Last Updated**: Week 12, Boring Projects Series  
**Maintained by**: JB
**License**: MIT

---

**🌟 Part of the Boring Projects educational series. Star the repo if you found this helpful!**