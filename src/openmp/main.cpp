#include <iostream>
#include <string>
#include <omp.h>

#include "../../common/image_io.h"

void equalizeHistogramOpenMP(const GrayImage& input, GrayImage& output) {
    output.width = input.width;
    output.height = input.height;
    output.pixels = input.pixels;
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
    equalizeHistogramOpenMP(input, output);

    if (!saveGrayscaleImage(outputPath, output)) {
        return 1;
    }

    std::cout << "Loaded " << input.width << "x" << input.height
              << " (" << input.totalPixels() << " pixels) using "
              << numThreads << " thread(s).\n";
    return 0;
}
