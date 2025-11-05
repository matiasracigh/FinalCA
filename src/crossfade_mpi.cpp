#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <iomanip>
#include <filesystem>
#include <mpi.h>
#include "stb_image.h"
#include "stb_image_write.h"

namespace fs = std::filesystem;

// Timing utilities
using Clock = std::chrono::high_resolution_clock;
using TimePoint = std::chrono::time_point<Clock>;
using Duration = std::chrono::duration<double>;

struct TimingResults {
    double parallel_total = 0.0;
};

// Image structure
struct Image {
    int width = 0;
    int height = 0;
    int channels = 0;
    std::vector<unsigned char> data;

    Image() = default;
    Image(int w, int h, int c) : width(w), height(h), channels(c), data(w * h * c) {}
};

// Function to read image (only in rank 0)
Image read_image(const std::string& filename, int rank) {
    if (rank != 0) return {};

    int width, height, channels;
    unsigned char* data = stbi_load(filename.c_str(), &width, &height, &channels, 0);

    if (!data) {
        std::cerr << "Error loading image: " << filename << std::endl;
        return {};
    }

    Image img(width, height, channels);
    img.data.assign(data, data + width * height * channels);
    stbi_image_free(data);

    return img;
}

// Function to convert to grayscale (parallelized by rows)
Image convert_to_grayscale(const Image& color_img, int rank, int size) {
    Image gray_img(color_img.width, color_img.height, 1);

    // Calculate row distribution
    int rows_per_proc = color_img.height / size;
    int extra_rows = color_img.height % size;
    int start_row = rank * rows_per_proc + std::min(rank, extra_rows);
    int end_row = start_row + rows_per_proc + (rank < extra_rows ? 1 : 0);

    // Convert assigned rows
    for (int y = start_row; y < end_row; ++y) {
        for (int x = 0; x < color_img.width; ++x) {
            int idx = (y * color_img.width + x) * color_img.channels;
            unsigned char r = color_img.data[idx];
            unsigned char g = color_img.data[idx + 1];
            unsigned char b = color_img.data[idx + 2];

            // Luminance formula: 0.299*R + 0.587*G + 0.114*B
            unsigned char gray = static_cast<unsigned char>(0.299 * r + 0.587 * g + 0.114 * b);
            gray_img.data[y * color_img.width + x] = gray;
        }
    }

    return gray_img;
}

// Function to blend two images (parallelized by rows)
Image blend_images(const Image& img1, const Image& img2, float alpha, int rank, int size) {
    Image result(img1.width, img1.height, img1.channels);

    // Calculate row distribution
    int rows_per_proc = img1.height / size;
    int extra_rows = img1.height % size;
    int start_row = rank * rows_per_proc + std::min(rank, extra_rows);
    int end_row = start_row + rows_per_proc + (rank < extra_rows ? 1 : 0);

    // Blend assigned rows
    for (int y = start_row; y < end_row; ++y) {
        for (int x = 0; x < img1.width; ++x) {
            int idx = (y * img1.width + x) * img1.channels;
            for (int c = 0; c < img1.channels; ++c) {
                result.data[idx + c] = static_cast<unsigned char>((1.0f - alpha) * img1.data[idx + c] + alpha * img2.data[idx + c]);
            }
        }
    }

    return result;
}

// Function to write image (only rank 0 writes)
void write_image(const Image& img, const std::string& filename, int rank) {
    if (rank != 0) return;

    int success = stbi_write_png(filename.c_str(), img.width, img.height, img.channels, img.data.data(), img.width * img.channels);

    if (!success) {
        std::cerr << "Error writing image: " << filename << std::endl;
    }
}

// Function to gather grayscale image from all processes
void gather_grayscale(Image& global_gray, const Image& local_gray, int rank, int size, MPI_Comm comm) {
    // Gather dimensions first
    std::vector<int> widths(size), heights(size), channels(size);
    widths[rank] = local_gray.width;
    heights[rank] = local_gray.height;
    channels[rank] = local_gray.channels;

    MPI_Allgather(MPI_IN_PLACE, 0, MPI_INT, widths.data(), 1, MPI_INT, comm);
    MPI_Allgather(MPI_IN_PLACE, 0, MPI_INT, heights.data(), 1, MPI_INT, comm);
    MPI_Allgather(MPI_IN_PLACE, 0, MPI_INT, channels.data(), 1, MPI_INT, comm);

    // Calculate displacements for gathering
    std::vector<int> displs(size, 0);
    int total_size = 0;
    for (int i = 0; i < size; ++i) {
        displs[i] = total_size;
        total_size += widths[i] * heights[i] * channels[i];
    }

    // Gather data
    if (rank == 0) {
        global_gray.data.resize(total_size);
    }

    MPI_Gatherv(local_gray.data.data(), local_gray.data.size(), MPI_UNSIGNED_CHAR,
                global_gray.data.data(), widths.data(), displs.data(), MPI_UNSIGNED_CHAR, 0, comm);
}

// Function to gather blended frame from all processes
void gather_frame(Image& global_frame, const Image& local_frame, int rank, int size, MPI_Comm comm) {
    // Gather dimensions first
    std::vector<int> widths(size), heights(size), channels(size);
    widths[rank] = local_frame.width;
    heights[rank] = local_frame.height;
    channels[rank] = local_frame.channels;

    MPI_Allgather(MPI_IN_PLACE, 0, MPI_INT, widths.data(), 1, MPI_INT, comm);
    MPI_Allgather(MPI_IN_PLACE, 0, MPI_INT, heights.data(), 1, MPI_INT, comm);
    MPI_Allgather(MPI_IN_PLACE, 0, MPI_INT, channels.data(), 1, MPI_INT, comm);

    // Calculate displacements for gathering
    std::vector<int> displs(size, 0);
    int total_size = 0;
    for (int i = 0; i < size; ++i) {
        displs[i] = total_size;
        total_size += widths[i] * heights[i] * channels[i];
    }

    // Gather data
    if (rank == 0) {
        global_frame.data.resize(total_size);
    }

    MPI_Gatherv(local_frame.data.data(), local_frame.data.size(), MPI_UNSIGNED_CHAR,
                global_frame.data.data(), widths.data(), displs.data(), MPI_UNSIGNED_CHAR, 0, comm);
}

// Main function
int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (argc != 2) {
        if (rank == 0) {
            std::cerr << "Usage: mpirun -np <num_procs> " << argv[0] << " <input_image>" << std::endl;
        }
        MPI_Finalize();
        return 1;
    }

    std::string input_filename = argv[1];
    TimingResults timing;

    TimePoint parallel_start = Clock::now();

    // Read input image (only rank 0)
    Image color_img = read_image(input_filename, rank);
    if (rank == 0 && color_img.data.empty()) {
        MPI_Finalize();
        return 1;
    }

    // Broadcast image dimensions and data
    MPI_Bcast(&color_img.width, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&color_img.height, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&color_img.channels, 1, MPI_INT, 0, MPI_COMM_WORLD);

    if (rank != 0) {
        color_img.data.resize(color_img.width * color_img.height * color_img.channels);
    }
    MPI_Bcast(color_img.data.data(), color_img.data.size(), MPI_UNSIGNED_CHAR, 0, MPI_COMM_WORLD);

    // Convert to grayscale (distributed)
    Image local_gray = convert_to_grayscale(color_img, rank, size);
    Image global_gray(color_img.width, color_img.height, 1);
    gather_grayscale(global_gray, local_gray, rank, size, MPI_COMM_WORLD);

    // Create frames directory (only rank 0)
    if (rank == 0) {
        fs::create_directories("frames");
    }

    // Generate 96 frames (4 seconds at 24 fps)
    for (int frame = 0; frame < 96; ++frame) {
        float alpha = static_cast<float>(frame) / 95.0f;  // 0 to 1

        Image local_blended = blend_images(color_img, global_gray, alpha, rank, size);
        Image global_blended(color_img.width, color_img.height, color_img.channels);
        gather_frame(global_blended, local_blended, rank, size, MPI_COMM_WORLD);

        if (rank == 0) {
            char filename[32];
            std::snprintf(filename, sizeof(filename), "frames/frame_%03d.png", frame);
            write_image(global_blended, filename, rank);
        }
    }

    timing.parallel_total = std::chrono::duration_cast<Duration>(Clock::now() - parallel_start).count();

    // Output timing results (only rank 0)
    if (rank == 0) {
        std::cout << std::fixed << std::setprecision(6);
        std::cout << "MPI Version (Processes: " << size << ")" << std::endl;
        std::cout << "Parallel total time: " << timing.parallel_total << " s" << std::endl;
    }

    MPI_Finalize();
    return 0;
}