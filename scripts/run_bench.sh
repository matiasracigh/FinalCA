#!/bin/bash

# Benchmark script for cross-fading implementations
# Usage: ./run_bench.sh <image_path> [output_csv]

set -e

if [ $# -lt 1 ]; then
    echo "Usage: $0 <image_path> [output_csv]"
    exit 1
fi

IMAGE_PATH="$1"
OUTPUT_CSV="${2:-results/benchmark_results.csv}"

# Create results directory
mkdir -p results

# Check if executables exist
if [ ! -f "crossfade_seq" ] || [ ! -f "crossfade_openmp" ] || [ ! -f "crossfade_mpi" ]; then
    echo "Error: Executables not found. Run 'make' first."
    exit 1
fi

# Check if image exists
if [ ! -f "$IMAGE_PATH" ]; then
    echo "Error: Image file '$IMAGE_PATH' not found."
    exit 1
fi

# Initialize CSV file
echo "version,image_resolution,num_procs_threads,time_total,time_conversion,time_frames" > "$OUTPUT_CSV"

# Function to extract timing from output
extract_timing() {
    local output="$1"
    local version="$2"
    local resolution="$3"
    local procs="$4"

    # Extract times using grep and awk
    local total_time=$(echo "$output" | grep "Total time:" | awk '{print $3}' || echo "$output" | grep "Parallel total time:" | awk '{print $4}')
    local convert_time=$(echo "$output" | grep "Convert time:" | awk '{print $3}')
    local frames_time=$(echo "$output" | grep "Frames time:" | awk '{print $3}')

    # Write to CSV
    echo "$version,$resolution,$procs,$total_time,$convert_time,$frames_time" >> "$OUTPUT_CSV"
}

# Get image resolution
get_resolution() {
    local image="$1"
    # Use identify from ImageMagick if available, otherwise use file command
    if command -v identify >/dev/null 2>&1; then
        identify -format "%wx%h" "$image"
    else
        # Fallback: try to get dimensions from file output
        file "$image" | grep -o '[0-9]\+x[0-9]\+' | head -1
    fi
}

RESOLUTION=$(get_resolution "$IMAGE_PATH")
echo "Testing with image: $IMAGE_PATH (resolution: $RESOLUTION)"

# Clean previous frames
rm -rf frames
mkdir -p frames

echo "Running sequential version..."
SEQ_OUTPUT=$(./crossfade_seq "$IMAGE_PATH")
echo "$SEQ_OUTPUT"
extract_timing "$SEQ_OUTPUT" "sequential" "$RESOLUTION" "1"

# Test OpenMP with different thread counts
for threads in 1 2 4 8; do
    echo "Running OpenMP version with $threads threads..."
    rm -rf frames
    mkdir -p frames
    OPENMP_OUTPUT=$(./crossfade_openmp "$IMAGE_PATH" -t $threads)
    echo "$OPENMP_OUTPUT"
    extract_timing "$OPENMP_OUTPUT" "openmp" "$RESOLUTION" "$threads"
done

# Test MPI with different process counts
for procs in 1 2 4 8; do
    echo "Running MPI version with $procs processes..."
    rm -rf frames
    mkdir -p frames
    MPI_OUTPUT=$(mpirun -np $procs ./crossfade_mpi "$IMAGE_PATH")
    echo "$MPI_OUTPUT"
    extract_timing "$MPI_OUTPUT" "mpi" "$RESOLUTION" "$procs"
done

echo "Benchmark completed. Results saved to $OUTPUT_CSV"
echo "Generated frames are in the 'frames' directory"