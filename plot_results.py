#!/usr/bin/env python3
"""
Generate BER performance plots from the CSV results file.
Usage: python3 plot_results.py
"""

import pandas as pd
import matplotlib.pyplot as plt
import sys
import os
import matplotlib
matplotlib.use('Agg')
# Read the CSV file
csv_file = 'benchmarks/ber_results.csv'
if not os.path.exists(csv_file):
    print(f"Error: {csv_file} not found!")
    print("Please run the channel_eq_benchmark executable first.")
    sys.exit(1)

# Load data
df = pd.read_csv(csv_file)

# Create the plot
plt.figure(figsize=(10, 6))
plt.semilogy(df['SNR'], df['BER_raw'], 'ro-', label='Raw (No EQ)', linewidth=2, markersize=8)
plt.semilogy(df['SNR'], df['BER_eq'], 'bs-', label='LMS Equalized', linewidth=2, markersize=8)
plt.semilogy(df['SNR'], df['BER_coded'], 'g^-', label='Conv. Coded + Viterbi', linewidth=2, markersize=8)

plt.xlabel('SNR (dB)', fontsize=12)
plt.ylabel('Bit Error Rate (BER)', fontsize=12)
plt.title('BER Performance Comparison: Channel Equalization Methods', fontsize=14, fontweight='bold')
plt.legend(fontsize=10)
plt.grid(True, which='both', alpha=0.3)
plt.tight_layout()

# Save the plot
output_file = 'plots/ber_plot.png'
plt.savefig(output_file, dpi=300, bbox_inches='tight')
print(f"Plot saved to {output_file}")

# Also save as PDF for better quality
output_pdf = 'plots/ber_plot.pdf'
plt.savefig(output_pdf, bbox_inches='tight')
print(f"Plot also saved to {output_pdf}")

# Show the plot if running interactively
# plt.show()

