// =============================================================================
//  Project #4 - Parallel Histogram Equalization of Grayscale Images
//  Approach  : MPI (distributed memory)
//  Authors   : Seif Amjad & Ahmed Hossam
//
//  How it works (P = number of processes, chosen at run time with mpiexec -n P):
//    - Rank 0 loads the image and broadcasts its size to everyone.
//    - Scatter : rank 0 splits the pixels into P chunks (MPI_Scatterv).
//    - Step 1  : every rank counts the intensities of its own chunk, then
//                MPI_Allreduce sums the counts -> everyone has the full histogram.
//    - Step 2  : probability of each intensity.
//    - Step 3  : cumulative probability.
//    - Step 4  : multiply by the max intensity and round down -> lookup table.
//    - Step 5  : every rank maps its own pixels to their new intensities.
//    - Gather  : rank 0 collects the chunks (MPI_Gatherv) and saves the results.
// =============================================================================

#include <cmath>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include <mpi.h>

#include "../../common/image_io.h"
#include "../../common/histogram_plot.h"

constexpr int GRAY_LEVELS = 256;

// Count how many pixels have each intensity level (0..255)
void countIntensities(const std::vector<unsigned char>& pixels, int histogram[GRAY_LEVELS]) {
    for (int level = 0; level < GRAY_LEVELS; ++level) {
        histogram[level] = 0;
    }
    for (unsigned char pixel : pixels) {
        histogram[pixel]++;
    }
}

// Equalize an image using all processes. Every rank must call this function.
// Only rank 0 needs a filled 'input', and only rank 0 gets the 'output'.
// 'histogram' receives the histogram of the full input image on every rank.
void equalizeHistogramMPI(const GrayImage& input, GrayImage& output,
                          int width, int height,
                          int histogram[GRAY_LEVELS], int maxLevel = 255) {
    int rank, numProcs;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &numProcs);

    const int totalPixels = width * height;

    // ---- Scatter: decide how many pixels each rank gets and send them ------
    std::vector<int> counts(numProcs);   // pixels owned by each rank
    std::vector<int> offsets(numProcs);  // where each rank's chunk starts

    int base = totalPixels / numProcs;
    int extra = totalPixels % numProcs;  // first 'extra' ranks get one more pixel
    for (int r = 0, offset = 0; r < numProcs; ++r) {
        counts[r] = base + (r < extra ? 1 : 0);
        offsets[r] = offset;
        offset += counts[r];
    }

    std::vector<unsigned char> localPixels(counts[rank]);
    MPI_Scatterv(input.pixels.data(), counts.data(), offsets.data(), MPI_UNSIGNED_CHAR,
                 localPixels.data(), counts[rank], MPI_UNSIGNED_CHAR,
                 0, MPI_COMM_WORLD);

    // ---- Step 1: count intensities locally, then add all counts together ---
    int localHist[GRAY_LEVELS];
    countIntensities(localPixels, localHist);
    MPI_Allreduce(localHist, histogram, GRAY_LEVELS, MPI_INT, MPI_SUM, MPI_COMM_WORLD);

    // ---- Step 2: probability of each intensity -----------------------------
    double probability[GRAY_LEVELS];
    for (int level = 0; level < GRAY_LEVELS; ++level) {
        probability[level] = static_cast<double>(histogram[level]) / totalPixels;
    }

    // ---- Step 3: cumulative probability (running sum) ----------------------
    double cumProb[GRAY_LEVELS];
    double runningSum = 0.0;
    for (int level = 0; level < GRAY_LEVELS; ++level) {
        runningSum += probability[level];
        cumProb[level] = runningSum;
    }

    // ---- Step 4: scale to the max intensity and round down -----------------
    unsigned char lut[GRAY_LEVELS];
    for (int level = 0; level < GRAY_LEVELS; ++level) {
        int mapped = static_cast<int>(std::floor(cumProb[level] * maxLevel));
        if (mapped < 0) mapped = 0;                // guard against rounding error
        if (mapped > maxLevel) mapped = maxLevel;
        lut[level] = static_cast<unsigned char>(mapped);
    }

    // ---- Step 5: map this rank's pixels to their new intensities -----------
    for (unsigned char& pixel : localPixels) {
        pixel = lut[pixel];
    }

    // ---- Gather: collect all chunks back on rank 0 -------------------------
    if (rank == 0) {
        output.width = width;
        output.height = height;
        output.pixels.resize(totalPixels);
    }
    MPI_Gatherv(localPixels.data(), counts[rank], MPI_UNSIGNED_CHAR,
                output.pixels.data(), counts.data(), offsets.data(), MPI_UNSIGNED_CHAR,
                0, MPI_COMM_WORLD);
}

// Check the 4x4 worked example from the project PDF (intensities 1..8 -> 1..20)
int runSpecCheck(int rank, int numProcs) {
    GrayImage sample, result;
    if (rank == 0) {
        sample.width = 4;
        sample.height = 4;
        sample.pixels = {3, 2, 4, 5,
                         7, 7, 8, 2,
                         3, 1, 2, 3,
                         5, 4, 6, 7};
    }

    int histogram[GRAY_LEVELS];
    equalizeHistogramMPI(sample, result, 4, 4, histogram, 20);

    if (rank != 0) return 0;

    const std::vector<unsigned char> expected = { 8,  5, 11, 13,
                                                 18, 18, 20,  5,
                                                  8,  1,  5,  8,
                                                 13, 11, 15, 18};
    bool passed = (result.pixels == expected);
    std::cout << "4x4 Project Spec Check (1..8 -> 1..20), " << numProcs
              << " processes: " << (passed ? "PASS" : "FAIL") << "\n";
    return passed ? 0 : 1;
}

// Equalize one image and save the result, its histograms and the comparison card
int runSingleImage(const std::string& inputPath, const std::string& outputPath,
                   int rank, int numProcs) {
    // Rank 0 reads the image and shares its size
    GrayImage input, output;
    int size[2] = {0, 0};  // {width, height}
    if (rank == 0 && loadGrayscaleImage(inputPath, input)) {
        size[0] = input.width;
        size[1] = input.height;
    }
    MPI_Bcast(size, 2, MPI_INT, 0, MPI_COMM_WORLD);
    if (size[0] == 0 || size[1] == 0) {  // image failed to load
        return 1;
    }

    // Rank 0 allocates the output image now, so the allocation is not timed
    if (rank == 0) {
        output.pixels.resize(input.pixels.size());
    }

    // Wait for everyone, then time the algorithm only (no file I/O)
    int inHist[GRAY_LEVELS];
    MPI_Barrier(MPI_COMM_WORLD);
    double startTime = MPI_Wtime();
    equalizeHistogramMPI(input, output, size[0], size[1], inHist);
    double elapsedMs = (MPI_Wtime() - startTime) * 1000.0;

    if (rank != 0) return 0;

    // Rank 0 saves the image, both histograms and the comparison card
    const std::string outputRoot = "data/output/mpi";
    std::filesystem::create_directories(outputRoot + "/images");
    std::filesystem::create_directories(outputRoot + "/histograms");
    std::filesystem::create_directories(outputRoot + "/comparisons");

    const std::string name = std::filesystem::path(inputPath).stem().string();
    const std::string inHistPath = outputRoot + "/histograms/" + name + "_input_hist.png";
    const std::string outHistPath = outputRoot + "/histograms/" + name + "_output_hist.png";
    const std::string compPath = outputRoot + "/comparisons/" + name + "_comparison.png";

    int outHist[GRAY_LEVELS];
    countIntensities(output.pixels, outHist);

    if (!saveGrayscaleImage(outputPath, output) ||
        !saveHistogramDiagram(inHistPath, inHist, "INPUT HISTOGRAM") ||
        !saveHistogramDiagram(outHistPath, outHist, "OUTPUT HISTOGRAM") ||
        !saveComparisonDiagram(compPath, input, inHist, output, outHist)) {
        std::cerr << "Error: could not save all output files.\n";
        return 1;
    }

    std::cout << "Image:      " << size[0] << " x " << size[1]
              << " (" << output.pixels.size() << " pixels)\n"
              << "Processes:  " << numProcs << "\n"
              << "Time:       " << std::fixed << std::setprecision(3) << elapsedMs << " ms\n"
              << "Output:     " << outputPath << "\n"
              << "Histograms: " << inHistPath << " , " << outHistPath << "\n"
              << "Comparison: " << compPath << "\n";
    return 0;
}

int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);

    int rank, numProcs;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &numProcs);

    int exitCode = 1;
    if (argc == 1) {
        exitCode = runSpecCheck(rank, numProcs);
    } else if (argc == 3) {
        exitCode = runSingleImage(argv[1], argv[2], rank, numProcs);
    } else if (rank == 0) {
        std::cerr << "Usage:\n"
                  << "  4x4 spec check: mpiexec -n <num_processes> " << argv[0] << "\n"
                  << "  Single image:   mpiexec -n <num_processes> " << argv[0]
                  << " <input_image> <output_image>\n";
    }

    MPI_Finalize();
    return exitCode;
}
