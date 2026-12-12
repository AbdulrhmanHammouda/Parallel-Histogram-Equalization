#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>
#include <omp.h>

#include "../../common/image_io.h"

constexpr int GRAY_LEVELS = 256;

void equalizeHistogramOpenMP(const GrayImage& input, GrayImage& output) {
    const long long totalPixels = input.totalPixels();
    output.width = input.width;
    output.height = input.height;
    output.pixels.resize(static_cast<std::size_t>(totalPixels));

    if (totalPixels == 0) {
        return;
    }

    const unsigned char* inData = input.pixels.data();
    unsigned char* outData = output.pixels.data();

    // Step 1: Build the 256-bin histogram in parallel using thread-local bins
    long long histogram[GRAY_LEVELS] = {0};

    #pragma omp parallel
    {
        long long localHist[GRAY_LEVELS] = {0};

        #pragma omp for schedule(static)
        for (long long i = 0; i < totalPixels; ++i) {
            localHist[inData[i]]++;
        }

        #pragma omp critical
        {
            for (int level = 0; level < GRAY_LEVELS; ++level) {
                histogram[level] += localHist[level];
            }
        }
    }

    // Steps 2-4: Compute probability, cumulative probability (CDF), and lookup table
    // Only 256 bins, so keeping this sequential avoids unnecessary parallel overhead
    double cdf[GRAY_LEVELS] = {0.0};
    unsigned char lut[GRAY_LEVELS] = {0};
    double runningSum = 0.0;

    for (int level = 0; level < GRAY_LEVELS; ++level) {
        double probability = static_cast<double>(histogram[level]) /
                             static_cast<double>(totalPixels);
        runningSum += probability;
        cdf[level] = runningSum;

        int mapped = static_cast<int>(std::floor(cdf[level] * 255.0));
        if (mapped < 0) mapped = 0;
        if (mapped > 255) mapped = 255;
        lut[level] = static_cast<unsigned char>(mapped);
    }

    // Step 5: Map each pixel to its new equalized intensity in parallel
    #pragma omp parallel for schedule(static)
    for (long long i = 0; i < totalPixels; ++i) {
        outData[i] = lut[inData[i]];
    }
}

int main(int argc, char* argv[]) {
    if (argc < 3 || argc > 4) {
        std::cerr << "Usage: " << argv[0]
                  << " <input_image> <output_image> [num_threads]\n";
        return 1;
    }

    std::string inputPath = argv[1];
    std::string outputPath = argv[2];

    int numThreads = omp_get_max_threads();
    if (argc == 4) {
        try {
            numThreads = std::stoi(argv[3]);
        } catch (const std::exception&) {
            std::cerr << "Error: num_threads must be a positive integer.\n";
            return 1;
        }
        if (numThreads <= 0) {
            std::cerr << "Error: num_threads must be greater than 0.\n";
            return 1;
        }
    }

    omp_set_num_threads(numThreads);

    GrayImage input;
    if (!loadGrayscaleImage(inputPath, input)) {
        return 1;
    }

    GrayImage output;
    output.width = input.width;
    output.height = input.height;
    output.pixels.resize(static_cast<std::size_t>(input.totalPixels()));

    auto startTime = std::chrono::steady_clock::now();
    equalizeHistogramOpenMP(input, output);
    auto endTime = std::chrono::steady_clock::now();
    double elapsedMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();

    if (!saveGrayscaleImage(outputPath, output)) {
        return 1;
    }

    std::cout << "Image:   " << input.width << " x " << input.height
              << " (" << input.totalPixels() << " pixels)\n"
              << "Threads: " << numThreads << "\n"
              << "Time:    " << std::fixed << std::setprecision(3)
              << elapsedMs << " ms\n"
              << "Output:  " << outputPath << "\n";
    return 0;
}
