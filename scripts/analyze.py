#!/usr/bin/env python3

import pandas as pd
import matplotlib.pyplot as plt
import numpy as np
import sys
import os

def load_data(csv_file):
    """Load benchmark data from CSV file"""
    if not os.path.exists(csv_file):
        print(f"Error: CSV file '{csv_file}' not found.")
        sys.exit(1)

    df = pd.read_csv(csv_file)
    return df

def calculate_speedup_efficiency(df):
    """Calculate speedup and efficiency for each version and configuration"""
    # Get sequential times for each image resolution
    sequential_times = {}
    for _, row in df[df['version'] == 'sequential'].iterrows():
        key = row['image_resolution']
        sequential_times[key] = row['time_total']

    # Calculate speedup and efficiency
    speedups = []
    efficiencies = []

    for _, row in df.iterrows():
        if row['version'] == 'sequential':
            continue

        resolution = row['image_resolution']
        if resolution not in sequential_times:
            continue

        seq_time = sequential_times[resolution]
        parallel_time = row['time_total']
        num_procs = row['num_procs_threads']

        speedup = seq_time / parallel_time if parallel_time > 0 else 0
        efficiency = speedup / num_procs if num_procs > 0 else 0

        speedups.append({
            'version': row['version'],
            'resolution': resolution,
            'num_procs': num_procs,
            'speedup': speedup
        })

        efficiencies.append({
            'version': row['version'],
            'resolution': resolution,
            'num_procs': num_procs,
            'efficiency': efficiency
        })

    return pd.DataFrame(speedups), pd.DataFrame(efficiencies)

def plot_speedup(speedup_df, output_dir='results'):
    """Plot speedup vs number of processes/threads"""
    os.makedirs(output_dir, exist_ok=True)

    resolutions = speedup_df['resolution'].unique()
    versions = speedup_df['version'].unique()

    for res in resolutions:
        plt.figure(figsize=(10, 6))

        for version in versions:
            data = speedup_df[(speedup_df['resolution'] == res) & (speedup_df['version'] == version)]
            if not data.empty:
                plt.plot(data['num_procs'], data['speedup'], marker='o', label=f'{version.upper()}')

        plt.xlabel('Number of Processes/Threads')
        plt.ylabel('Speedup')
        plt.title(f'Speedup vs Number of Processes/Threads\nResolution: {res}')
        plt.legend()
        plt.grid(True, alpha=0.3)

        # Add ideal speedup line
        max_procs = speedup_df['num_procs'].max()
        plt.plot([1, max_procs], [1, max_procs], 'k--', alpha=0.5, label='Ideal')

        plt.tight_layout()
        plt.savefig(f'{output_dir}/speedup_{res.replace("x", "_")}.png', dpi=300, bbox_inches='tight')
        plt.close()

def plot_efficiency(efficiency_df, output_dir='results'):
    """Plot efficiency vs number of processes/threads"""
    os.makedirs(output_dir, exist_ok=True)

    resolutions = efficiency_df['resolution'].unique()
    versions = efficiency_df['version'].unique()

    for res in resolutions:
        plt.figure(figsize=(10, 6))

        for version in versions:
            data = efficiency_df[(efficiency_df['resolution'] == res) & (efficiency_df['version'] == version)]
            if not data.empty:
                plt.plot(data['num_procs'], data['efficiency'], marker='s', label=f'{version.upper()}')

        plt.xlabel('Number of Processes/Threads')
        plt.ylabel('Efficiency')
        plt.title(f'Efficiency vs Number of Processes/Threads\nResolution: {res}')
        plt.legend()
        plt.grid(True, alpha=0.3)

        # Add ideal efficiency line (1.0)
        plt.axhline(y=1.0, color='k', linestyle='--', alpha=0.5, label='Ideal')

        plt.tight_layout()
        plt.savefig(f'{output_dir}/efficiency_{res.replace("x", "_")}.png', dpi=300, bbox_inches='tight')
        plt.close()

def print_summary(df, speedup_df, efficiency_df):
    """Print summary statistics"""
    print("=== Benchmark Summary ===\n")

    print("Raw timing data:")
    print(df.to_string(index=False))
    print()

    print("Speedup data:")
    print(speedup_df.to_string(index=False))
    print()

    print("Efficiency data:")
    print(efficiency_df.to_string(index=False))
    print()

    # Best configurations
    print("Best speedup by version and resolution:")
    for res in speedup_df['resolution'].unique():
        for version in speedup_df['version'].unique():
            data = speedup_df[(speedup_df['resolution'] == res) & (speedup_df['version'] == version)]
            if not data.empty:
                best = data.loc[data['speedup'].idxmax()]
                print(f"  {version.upper()} {res}: {best['speedup']:.2f}x speedup with {int(best['num_procs'])} processes/threads")

    print()

def main():
    if len(sys.argv) != 2:
        print("Usage: python analyze.py <csv_file>")
        sys.exit(1)

    csv_file = sys.argv[1]

    # Load data
    df = load_data(csv_file)

    # Calculate speedup and efficiency
    speedup_df, efficiency_df = calculate_speedup_efficiency(df)

    # Generate plots
    plot_speedup(speedup_df)
    plot_efficiency(efficiency_df)

    # Print summary
    print_summary(df, speedup_df, efficiency_df)

    print("Analysis completed. Plots saved in 'results/' directory.")

if __name__ == "__main__":
    main()