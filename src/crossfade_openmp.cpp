#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <iomanip>
#include <filesystem>
#include <omp.h>
#include "stb_image.h"
#include "stb_image_write.h"

namespace fs = std::filesystem;

// Timing utilities
using Clock = std::chrono::high_resolution_clock;
using TimePoint = std::chrono::time_point<Clock>;
using Duration = std::chrono::duration<double>;

struct TimingResults {
    double read_time = 0.0;
    double convert_time = 0.0;
    double frames_time = 0.0;
    double write_time = 0.0;
    double total_time = 0.0;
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

// Function to read image
Image read_image(const std::string& filename, TimingResults& timing) {
    TimePoint start = Clock::now();

    int width, height, channels;
    unsigned char* data = stbi_load(filename.c_str(), &width, &height, &channels, 0);

    timing.read_time = std::chrono::duration_cast<Duration>(Clock::now() - start).count();

    if (!data) {
        std::cerr << "Error loading image: " << filename << std::endl;
        return {};
    }

    Image img(width, height, channels);
    img.data.assign(data, data + width * height * channels);
    stbi_image_free(data);

    return img;
}

// Function to convert to grayscale (parallelized)
Image convert_to_grayscale(const Image& color_img, TimingResults& timing) {
    TimePoint start = Clock::now();

    Image gray_img(color_img.width, color_img.height, 1);

    #pragma omp parallel for
    for (int y = 0; y < color_img.height; ++y) {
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

    timing.convert_time = std::chrono::duration_cast<Duration>(Clock::now() - start).count();
    return gray_img;
}

// Function to blend two images (parallelized)
Image blend_images(const Image& img1, const Image& img2, float alpha) {
    Image result(img1.width, img1.height, img1.channels);

    #pragma omp parallel for
    for (size_t i = 0; i < result.data.size(); ++i) {
        result.data[i] = static_cast<unsigned char>((1.0f - alpha) * img1.data[i] + alpha * img2.data[i]);
    }

    return result;
}

// Function to write image
void write_image(const Image& img, const std::string& filename, TimingResults& timing) {
    TimePoint start = Clock::now();

    int success = stbi_write_png(filename.c_str(), img.width, img.height, img.channels, img.data.data(), img.width * img.channels);

    timing.write_time += std::chrono::duration_cast<Duration>(Clock::now() - start).count();

    if (!success) {
        std::cerr << "Error writing image: " << filename << std::endl;
    }
}

// Main function
int main(int argc, char* argv[]) {
    if (argc < 2 || argc > 4) {
        std::cerr << "Usage: " << argv[0] << " <input_image> [-t num_threads]" << std::endl;
        return 1;
    }

    std::string input_filename = argv[1];
    int num_threads = 1;

    // Parse command line arguments
    for (int i = 2; i < argc; ++i) {
        if (std::string(argv[i]) == "-t" && i + 1 < argc) {
            num_threads = std::atoi(argv[i + 1]);
            ++i;
        }
    }

    // Set number of threads
    omp_set_num_threads(num_threads);

    TimingResults timing;

    TimePoint total_start = Clock::now();

    // Read input image
    Image color_img = read_image(input_filename, timing);
    if (color_img.data.empty()) {
        return 1;
    }

    // Convert to grayscale
    Image gray_img = convert_to_grayscale(color_img, timing);

    // Create frames directory
    fs::create_directories("frames");

    // Generate 96 frames (4 seconds at 24 fps)
    TimePoint frames_start = Clock::now();

    #pragma omp parallel for
    for (int frame = 0; frame < 96; ++frame) {
        float alpha = static_cast<float>(frame) / 95.0f;  // 0 to 1

        Image blended = blend_images(color_img, gray_img, alpha);

        char filename[32];
        std::snprintf(filename, sizeof(filename), "frames/frame_%03d.png", frame);
        write_image(blended, filename, timing);
    }

    timing.frames_time = std::chrono::duration_cast<Duration>(Clock::now() - frames_start).count();
    timing.total_time = std::chrono::duration_cast<Duration>(Clock::now() - total_start).count();

    // Output timing results
    std::cout << std::fixed << std::setprecision(6);
    std::cout << "OpenMP Version (Threads: " << num_threads << ")" << std::endl;
    std::cout << "Timing Results:" << std::endl;
    std::cout << "Read time: " << timing.read_time << " s" << std::endl;
    std::cout << "Convert time: " << timing.convert_time << " s" << std::endl;
    std::cout << "Frames time: " << timing.frames_time << " s" << std::endl;
    std::cout << "Write time: " << timing.write_time << " s" << std::endl;
    std::cout << "Total time: " << timing.total_time << " s" << std::endl;

    return 0;
}