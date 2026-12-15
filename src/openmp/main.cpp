#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include <omp.h>

#include "../../common/image_io.h"
#include "../../common/histogram_plot.h"

using namespace std;
namespace fs = std::filesystem;

const int GRAY_LEVELS = 256;

// Initialize OpenMP thread count and ensure output folders exist
void init(int numThreads, const string& outputRoot) {
    if (numThreads <= 0) {
        numThreads = omp_get_max_threads();
    }
    omp_set_num_threads(numThreads);

    fs::create_directories(outputRoot + "/images");
    fs::create_directories(outputRoot + "/histograms");
    fs::create_directories(outputRoot + "/comparisons");
}

// Step 1 helper: Count total pixels for each intensity level (0..255) in parallel
void computeHistogramOpenMP(const GrayImage& image, int histogram[GRAY_LEVELS]) {
    const int totalPixels = image.width * image.height;
    const unsigned char* data = image.pixels.data();

    for (int i = 0; i < GRAY_LEVELS; i++) {
        histogram[i] = 0;
    }

    #pragma omp parallel
    {
        // Thread-local histogram avoids race conditions and false sharing
        int localHist[GRAY_LEVELS] = {0};

        #pragma omp for schedule(static)
        for (int i = 0; i < totalPixels; i++) {
            localHist[data[i]]++;
        }

        #pragma omp critical
        {
            for (int level = 0; level < GRAY_LEVELS; level++) {
                histogram[level] += localHist[level];
            }
        }
    }
}

// Exact 5-step Parallel Histogram Equalization using OpenMP
void equalizeHistogramOpenMP(const GrayImage& input,
                             GrayImage& output,
                             int inputHist[GRAY_LEVELS],
                             int maxLevel = 255) {
    const int totalPixels = input.width * input.height;
    output.width = input.width;
    output.height = input.height;
    output.pixels.resize(totalPixels);

    if (totalPixels == 0) {
        return;
    }

    // Step 1: Count total number of pixels for each intensity (parallel)
    computeHistogramOpenMP(input, inputHist);

    // Step 2: Calculate probability of each intensity (no.pixels / Total No. of pixels)
    double probability[GRAY_LEVELS] = {0.0};
    for (int i = 0; i < GRAY_LEVELS; i++) {
        probability[i] = (double)inputHist[i] / (double)totalPixels;
    }

    // Step 3: Calculate cumulative probability (prefix sum)
    double cumProb[GRAY_LEVELS] = {0.0};
    double runningSum = 0.0;
    for (int i = 0; i < GRAY_LEVELS; i++) {
        runningSum += probability[i];
        cumProb[i] = runningSum;
    }

    // Step 4: Multiply cumulative probability by target max intensity and floor round
    unsigned char lut[GRAY_LEVELS] = {0};
    for (int i = 0; i < GRAY_LEVELS; i++) {
        int mapped = (int)floor(cumProb[i] * (double)maxLevel);
        if (mapped < 0) mapped = 0;
        if (mapped > maxLevel) mapped = maxLevel;
        lut[i] = (unsigned char)mapped;
    }

    // Step 5: Map every pixel in the input image to its new intensity (parallel)
    const unsigned char* inData = input.pixels.data();
    unsigned char* outData = output.pixels.data();

    #pragma omp parallel for schedule(static)
    for (int i = 0; i < totalPixels; i++) {
        outData[i] = lut[inData[i]];
    }
}

// Verify exact match against the 4x4 worked example from the project spec (1..8 -> 1..20)
bool verifySpecMatrix() {
    GrayImage sample;
    sample.width = 4;
    sample.height = 4;
    sample.pixels = {
        3, 2, 4, 5,
        7, 7, 8, 2,
        3, 1, 2, 3,
        5, 4, 6, 7
    };

    const vector<unsigned char> expected = {
         8,  5, 11, 13,
        18, 18, 20,  5,
         8,  1,  5,  8,
        13, 11, 15, 18
    };

    int hist[GRAY_LEVELS];
    GrayImage out1, out4;

    omp_set_num_threads(1);
    equalizeHistogramOpenMP(sample, out1, hist, 20);

    omp_set_num_threads(4);
    equalizeHistogramOpenMP(sample, out4, hist, 20);

    return (out1.pixels == expected) && (out4.pixels == expected);
}

bool isSupportedImage(const fs::path& p) {
    string ext = getFileExtension(p.string());
    return ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "bmp" || ext == "pgm";
}

double runTimed(const GrayImage& input, GrayImage& output, int hist[GRAY_LEVELS], int threads) {
    omp_set_num_threads(threads);
    output.width = input.width;
    output.height = input.height;
    output.pixels.resize(input.width * input.height);

    auto start = chrono::steady_clock::now();
    equalizeHistogramOpenMP(input, output, hist, 255);
    auto end = chrono::steady_clock::now();

    return chrono::duration<double, milli>(end - start).count();
}

int runSingleImage(const string& inputPath, const string& outputPath, int numThreads) {
    const string outputRoot = "data/output/openmp";
    init(numThreads, outputRoot);

    GrayImage input;
    if (!loadGrayscaleImage(inputPath, input)) {
        return 1;
    }

    int inHist[GRAY_LEVELS];
    int outHist[GRAY_LEVELS];
    GrayImage output;

    const int runsPerConfig = 3;
    double runs[3];
    for (int r = 0; r < runsPerConfig; r++) {
        runs[r] = runTimed(input, output, inHist, numThreads);
    }
    sort(runs, runs + runsPerConfig);
    double elapsedMs = runs[runsPerConfig / 2];
    computeHistogramOpenMP(output, outHist);

    fs::path outParent = fs::path(outputPath).parent_path();
    if (!outParent.empty()) {
        fs::create_directories(outParent);
    }

    string stem = fs::path(inputPath).stem().string();
    string inHistPath = outputRoot + "/histograms/" + stem + "_input_hist.png";
    string outHistPath = outputRoot + "/histograms/" + stem + "_output_hist.png";
    string compPath = outputRoot + "/comparisons/" + stem + "_comparison.png";

    if (!saveGrayscaleImage(outputPath, output) ||
        !saveHistogramDiagram(inHistPath, inHist, "INPUT HISTOGRAM") ||
        !saveHistogramDiagram(outHistPath, outHist, "OUTPUT HISTOGRAM") ||
        !saveComparisonDiagram(compPath, input, inHist, output, outHist)) {
        cerr << "Error: could not save all output files.\n";
        return 1;
    }

    cout << "Image:      " << input.width << " x " << input.height
         << " (" << (input.width * input.height) << " pixels)\n"
         << "Threads:    " << numThreads << "\n"
         << "Time:       " << fixed << setprecision(3) << elapsedMs << " ms\n"
         << "Output:     " << outputPath << "\n"
         << "Histograms: " << inHistPath << " , " << outHistPath << "\n"
         << "Comparison: " << compPath << "\n";
    return 0;
}

int runAllDataset(const string& inputDir, const string& outputRoot, int defaultThreads) {
    init(defaultThreads, outputRoot);
    fs::create_directories("benchmarks/results");

    cout << "4x4 Project Spec Check (1..8 -> 1..20): "
         << (verifySpecMatrix() ? "PASS" : "FAIL") << "\n\n";

    vector<fs::path> files;
    if (fs::exists(inputDir)) {
        for (const auto& entry : fs::directory_iterator(inputDir)) {
            if (entry.is_regular_file() && isSupportedImage(entry.path())) {
                files.push_back(entry.path());
            }
        }
    }
    sort(files.begin(), files.end());

    if (files.empty()) {
        cerr << "No images found in " << inputDir << "\n";
        return 1;
    }

    const int threadList[] = {1, 2, 4, 8};
    const int numConfigs = 4;
    const int runsPerConfig = 3;

    ofstream csv("benchmarks/results/openmp_results.csv");
    csv << "Image,Width,Height,Pixels_M,Threads,Time_ms\n";

    cout << left
         << setw(34) << "Image"
         << setw(12) << "Resolution"
         << right
         << setw(9) << "1T(ms)"
         << setw(9) << "2T(ms)"
         << setw(9) << "4T(ms)"
         << setw(9) << "8T(ms)"
         << setw(9) << "Speedup"
         << setw(7) << "Check" << "\n";
    cout << string(98, '-') << "\n";

    for (int f = 0; f < (int)files.size(); f++) {
        string path = files[f].string();
        string stem = files[f].stem().string();

        GrayImage input;
        if (!loadGrayscaleImage(path, input)) {
            continue;
        }

        int inHist[GRAY_LEVELS];
        int outHist[GRAY_LEVELS];
        GrayImage refOut, curOut;
        double medTime[4] = {0.0, 0.0, 0.0, 0.0};
        bool exactMatch = true;
        double pixelsM = (double)(input.width * input.height) / 1e6;

        for (int c = 0; c < numConfigs; c++) {
            int t = threadList[c];
            double runs[3];
            for (int r = 0; r < runsPerConfig; r++) {
                runs[r] = runTimed(input, curOut, inHist, t);
            }
            sort(runs, runs + runsPerConfig);
            medTime[c] = runs[1];

            if (t == 1) {
                refOut = curOut;
            } else if (curOut.pixels != refOut.pixels) {
                exactMatch = false;
            }

            csv << stem << "," << input.width << "," << input.height << ","
                << fixed << setprecision(2) << pixelsM << ","
                << t << "," << setprecision(4) << medTime[c] << "\n";
        }

        // Compute output histogram and save image, histograms, and 2x2 comparison card
        omp_set_num_threads(defaultThreads);
        computeHistogramOpenMP(refOut, outHist);

        string outImgPath  = outputRoot + "/images/" + stem + ".png";
        string inHistPath  = outputRoot + "/histograms/" + stem + "_input_hist.png";
        string outHistPath = outputRoot + "/histograms/" + stem + "_output_hist.png";
        string compPath    = outputRoot + "/comparisons/" + stem + "_comparison.png";

        saveGrayscaleImage(outImgPath, refOut);
        saveHistogramDiagram(inHistPath, inHist, "INPUT HISTOGRAM");
        saveHistogramDiagram(outHistPath, outHist, "OUTPUT HISTOGRAM");
        saveComparisonDiagram(compPath, input, inHist, refOut, outHist);

        double speedup = (medTime[3] > 0.0) ? (medTime[0] / medTime[3]) : 0.0;
        string res = to_string(input.width) + "x" + to_string(input.height);

        cout << left
             << setw(34) << stem
             << setw(12) << res
             << right << fixed << setprecision(3)
             << setw(9) << medTime[0]
             << setw(9) << medTime[1]
             << setw(9) << medTime[2]
             << setw(9) << medTime[3]
             << setprecision(2)
             << setw(8) << speedup << "x"
             << setw(7) << (exactMatch ? "PASS" : "FAIL") << "\n";
    }

    cout << "\nSaved outputs to:\n"
         << "  Images:      " << outputRoot << "/images/\n"
         << "  Histograms:  " << outputRoot << "/histograms/\n"
         << "  Comparisons: " << outputRoot << "/comparisons/\n"
         << "  CSV Report:  benchmarks/results/openmp_results.csv\n";
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc == 1) {
        return runAllDataset("data/input", "data/output/openmp", omp_get_max_threads());
    }

    if (argc >= 3 && argc <= 4) {
        int numThreads = omp_get_max_threads();
        if (argc == 4) {
            try {
                numThreads = stoi(argv[3]);
            } catch (...) {
                cerr << "Error: num_threads must be a positive integer.\n";
                return 1;
            }
            if (numThreads <= 0) {
                cerr << "Error: num_threads must be greater than 0.\n";
                return 1;
            }
        }
        return runSingleImage(argv[1], argv[2], numThreads);
    }

    cerr << "Usage:\n"
         << "  Batch mode:  " << argv[0] << "\n"
         << "  Single mode: " << argv[0] << " <input_image> <output_image> [num_threads]\n";
    return 1;
}
