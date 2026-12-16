#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "../../common/image_io.h"
#include "../../common/histogram_plot.h"

using namespace std;
namespace fs = std::filesystem;

const int GRAY_LEVELS = 256;
const int RUNS = 3;

void computeHistogram(const GrayImage& image, int hist[GRAY_LEVELS]) {
    int total = image.width * image.height;
    const unsigned char* data = image.pixels.data();

    for (int i = 0; i < GRAY_LEVELS; i++)
        hist[i] = 0;

    for (int i = 0; i < total; i++)
        hist[data[i]]++;
}

void equalizeHistogram(const GrayImage& input, GrayImage& output, int hist[GRAY_LEVELS], int maxLevel = 255) {
    int total = input.width * input.height;
    output.width = input.width;
    output.height = input.height;
    output.pixels.resize(total);

    if (total == 0)
        return;

    // step 1: count pixels of each intensity
    computeHistogram(input, hist);

    // step 2: probability of each intensity
    double prob[GRAY_LEVELS];
    for (int i = 0; i < GRAY_LEVELS; i++)
        prob[i] = (double)hist[i] / total;

    // step 3: cumulative probability
    double cumProb[GRAY_LEVELS];
    double sum = 0.0;
    for (int i = 0; i < GRAY_LEVELS; i++) {
        sum += prob[i];
        cumProb[i] = sum;
    }

    // step 4: scale to max level and floor
    unsigned char lut[GRAY_LEVELS];
    for (int i = 0; i < GRAY_LEVELS; i++) {
        int v = (int)floor(cumProb[i] * maxLevel);
        if (v < 0) v = 0;
        if (v > maxLevel) v = maxLevel;
        lut[i] = (unsigned char)v;
    }

    // step 5: map every pixel to its new value
    const unsigned char* in = input.pixels.data();
    unsigned char* out = output.pixels.data();
    for (int i = 0; i < total; i++)
        out[i] = lut[in[i]];
}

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

    vector<unsigned char> expected = {
         8,  5, 11, 13,
        18, 18, 20,  5,
         8,  1,  5,  8,
        13, 11, 15, 18
    };

    int hist[GRAY_LEVELS];
    GrayImage out;
    equalizeHistogram(sample, out, hist, 20);
    return out.pixels == expected;
}

double runTimed(const GrayImage& input, GrayImage& output, int hist[GRAY_LEVELS]) {
    output.width = input.width;
    output.height = input.height;
    output.pixels.resize(input.width * input.height);

    auto start = chrono::steady_clock::now();
    equalizeHistogram(input, output, hist, 255);
    auto end = chrono::steady_clock::now();

    return chrono::duration<double, milli>(end - start).count();
}

double medianTime(const GrayImage& input, GrayImage& output, int hist[GRAY_LEVELS]) {
    double times[RUNS];
    for (int r = 0; r < RUNS; r++)
        times[r] = runTimed(input, output, hist);
    sort(times, times + RUNS);
    return times[RUNS / 2];
}

// compares our output with another version's output image (MATCH / DIFF / - if not found)
string compareWith(const string& path, const GrayImage& ref) {
    if (!fs::exists(path))
        return "-";

    GrayImage other;
    if (!loadGrayscaleImage(path, other))
        return "-";

    if (other.width == ref.width && other.height == ref.height && other.pixels == ref.pixels)
        return "MATCH";
    return "DIFF";
}

bool isSupportedImage(const fs::path& p) {
    string ext = getFileExtension(p.string());
    return ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "bmp" || ext == "pgm";
}

void makeOutputFolders(const string& outputRoot) {
    fs::create_directories(outputRoot + "/images");
    fs::create_directories(outputRoot + "/histograms");
    fs::create_directories(outputRoot + "/comparisons");
}

void saveExtras(const string& outputRoot, const string& stem,
                const GrayImage& input, int inHist[GRAY_LEVELS],
                const GrayImage& output, int outHist[GRAY_LEVELS]) {
    saveHistogramDiagram(outputRoot + "/histograms/" + stem + "_input_hist.png", inHist, "INPUT HISTOGRAM");
    saveHistogramDiagram(outputRoot + "/histograms/" + stem + "_output_hist.png", outHist, "OUTPUT HISTOGRAM");
    saveComparisonDiagram(outputRoot + "/comparisons/" + stem + "_comparison.png", input, inHist, output, outHist);
}

int runSingleImage(const string& inputPath, const string& outputPath) {
    const string outputRoot = "data/output/sequential";
    makeOutputFolders(outputRoot);

    GrayImage input;
    if (!loadGrayscaleImage(inputPath, input))
        return 1;

    int inHist[GRAY_LEVELS];
    int outHist[GRAY_LEVELS];
    GrayImage output;

    double ms = medianTime(input, output, inHist);
    computeHistogram(output, outHist);

    if (!saveGrayscaleImage(outputPath, output))
        return 1;

    string stem = fs::path(inputPath).stem().string();
    saveExtras(outputRoot, stem, input, inHist, output, outHist);

    cout << "Image:      " << input.width << " x " << input.height
         << " (" << (input.width * input.height) << " pixels)\n"
         << "Mode:       Sequential (1 thread)\n"
         << "Time:       " << fixed << setprecision(3) << ms << " ms (median of " << RUNS << " runs)\n"
         << "Output:     " << outputPath << "\n"
         << "Histograms: " << outputRoot << "/histograms/" << stem << "_input_hist.png , "
         << outputRoot << "/histograms/" << stem << "_output_hist.png\n"
         << "Comparison: " << outputRoot << "/comparisons/" << stem << "_comparison.png\n";
    return 0;
}

int runAllDataset(const string& inputDir, const string& outputRoot) {
    makeOutputFolders(outputRoot);
    fs::create_directories("benchmarks/results");

    cout << "4x4 Project Spec Check (1..8 -> 1..20): "
         << (verifySpecMatrix() ? "PASS" : "FAIL") << "\n\n";

    vector<fs::path> files;
    if (fs::exists(inputDir)) {
        for (const auto& entry : fs::directory_iterator(inputDir)) {
            if (entry.is_regular_file() && isSupportedImage(entry.path()))
                files.push_back(entry.path());
        }
    }
    sort(files.begin(), files.end());

    if (files.empty()) {
        cerr << "No images found in " << inputDir << "\n";
        return 1;
    }

    ofstream csv("benchmarks/results/sequential_results.csv");
    csv << "Image,Width,Height,Pixels_M,Time_ms\n";

    cout << left
         << setw(34) << "Image"
         << setw(12) << "Resolution"
         << right
         << setw(11) << "Time(ms)"
         << setw(10) << "OpenMP"
         << setw(8) << "MPI" << "\n";
    cout << string(75, '-') << "\n";

    double totalTime = 0.0;

    for (const auto& file : files) {
        string stem = file.stem().string();

        GrayImage input;
        if (!loadGrayscaleImage(file.string(), input))
            continue;

        int inHist[GRAY_LEVELS];
        int outHist[GRAY_LEVELS];
        GrayImage output;

        double ms = medianTime(input, output, inHist);
        totalTime += ms;
        computeHistogram(output, outHist);

        saveGrayscaleImage(outputRoot + "/images/" + stem + ".png", output);
        saveExtras(outputRoot, stem, input, inHist, output, outHist);

        string ompCheck = compareWith("data/output/openmp/images/" + stem + ".png", output);
        string mpiCheck = compareWith("data/output/mpi/images/" + stem + ".png", output);

        double pixelsM = (double)(input.width * input.height) / 1e6;
        csv << stem << "," << input.width << "," << input.height << ","
            << fixed << setprecision(2) << pixelsM << ","
            << setprecision(4) << ms << "\n";

        string res = to_string(input.width) + "x" + to_string(input.height);
        cout << left
             << setw(34) << stem
             << setw(12) << res
             << right << fixed << setprecision(3)
             << setw(11) << ms
             << setw(10) << ompCheck
             << setw(8) << mpiCheck << "\n";
    }

    cout << string(75, '-') << "\n"
         << "Total time: " << fixed << setprecision(3) << totalTime << " ms\n"
         << "(OpenMP / MPI columns: MATCH = same pixels as sequential output, - = output not found)\n";

    cout << "\nSaved outputs to:\n"
         << "  Images:      " << outputRoot << "/images/\n"
         << "  Histograms:  " << outputRoot << "/histograms/\n"
         << "  Comparisons: " << outputRoot << "/comparisons/\n"
         << "  CSV Report:  benchmarks/results/sequential_results.csv\n";
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc == 1)
        return runAllDataset("data/input", "data/output/sequential");

    if (argc == 3)
        return runSingleImage(argv[1], argv[2]);

    cerr << "Usage:\n"
         << "  Batch mode:  " << argv[0] << "\n"
         << "  Single mode: " << argv[0] << " <input_image> <output_image>\n";
    return 1;
}
