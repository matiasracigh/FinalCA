#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <filesystem>
#include "stb_image.h"

namespace fs = std::filesystem;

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
Image read_image(const std::string& filename) {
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

// Function to convert to grayscale
Image convert_to_grayscale(const Image& color_img) {
    Image gray_img(color_img.width, color_img.height, 1);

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

    return gray_img;
}

// Function to calculate MSE between two images
double calculate_mse(const Image& img1, const Image& img2) {
    if (img1.width != img2.width || img1.height != img2.height || img1.channels != img2.channels) {
        std::cerr << "Images have different dimensions or channels" << std::endl;
        return -1.0;
    }

    double mse = 0.0;
    size_t num_pixels = img1.data.size();

    for (size_t i = 0; i < num_pixels; ++i) {
        double diff = static_cast<double>(img1.data[i]) - static_cast<double>(img2.data[i]);
        mse += diff * diff;
    }

    mse /= num_pixels;
    return mse;
}

// Function to blend two images
Image blend_images(const Image& img1, const Image& img2, float alpha) {
    Image result(img1.width, img1.height, img1.channels);

    for (size_t i = 0; i < result.data.size(); ++i) {
        result.data[i] = static_cast<unsigned char>((1.0f - alpha) * img1.data[i] + alpha * img2.data[i]);
    }

    return result;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <input_image>" << std::endl;
        return 1;
    }

    std::string input_filename = argv[1];

    // Read original image
    Image original = read_image(input_filename);
    if (original.data.empty()) {
        return 1;
    }

    // Convert to grayscale
    Image grayscale = convert_to_grayscale(original);

    // Check if frames directory exists
    if (!fs::exists("frames")) {
        std::cerr << "Error: frames directory not found. Run a crossfade program first." << std::endl;
        return 1;
    }

    std::cout << "Verifying correctness..." << std::endl;

    // Check first frame (should be close to original, alpha=0)
    Image first_frame = read_image("frames/frame_000.png");
    if (first_frame.data.empty()) {
        std::cerr << "Error: Could not load frame_000.png" << std::endl;
        return 1;
    }

    double mse_first = calculate_mse(original, first_frame);
    std::cout << "MSE between original and frame_000 (expected ~0): " << mse_first << std::endl;

    // Check last frame (should be close to grayscale, alpha=1)
    Image last_frame = read_image("frames/frame_095.png");
    if (last_frame.data.empty()) {
        std::cerr << "Error: Could not load frame_095.png" << std::endl;
        return 1;
    }

    // Convert grayscale to 3 channels for comparison
    Image grayscale_3ch(grayscale.width, grayscale.height, 3);
    for (int i = 0; i < grayscale.width * grayscale.height; ++i) {
        unsigned char gray = grayscale.data[i];
        grayscale_3ch.data[i * 3] = gray;
        grayscale_3ch.data[i * 3 + 1] = gray;
        grayscale_3ch.data[i * 3 + 2] = gray;
    }

    double mse_last = calculate_mse(grayscale_3ch, last_frame);
    std::cout << "MSE between grayscale and frame_095 (expected ~0): " << mse_last << std::endl;

    // Check intermediate frame (e.g., frame 48, alpha=0.5)
    Image mid_frame = read_image("frames/frame_048.png");
    if (mid_frame.data.empty()) {
        std::cerr << "Error: Could not load frame_048.png" << std::endl;
        return 1;
    }

    Image expected_mid = blend_images(original, grayscale_3ch, 0.505263);  // 48/95 ≈ 0.505263
    double mse_mid = calculate_mse(expected_mid, mid_frame);
    std::cout << "MSE between expected mid-frame and frame_048: " << mse_mid << std::endl;

    // Summary
    std::cout << "\nCorrectness verification completed." << std::endl;
    std::cout << "Low MSE values (< 1.0) indicate correct implementation." << std::endl;

    return 0;
}