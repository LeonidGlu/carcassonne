#include "ai/ExperienceBuffer.h"
#include <iostream>
#include <vector>
#include <string>
#include <chrono>

void printUsage(const char* programName) {
    std::cout << "Usage: " << programName << " <output_file> <input_file1> <input_file2> [input_file3 ...]\n\n";
    std::cout << "Example:\n";
    std::cout << "  " << programName << " mixed.bin dataset1.bin dataset2.bin\n";
    std::cout << "  " << programName << " mixed.bin dataset1.bin dataset2.bin dataset3.bin\n\n";
    std::cout << "Options:\n";
    std::cout << "  --help, -h    Show this help\n";
}

int main(int argc, char* argv[]) {
    if (argc < 4) {
        std::cerr << "ERROR: Not enough arguments!\n";
        printUsage(argv[0]);
        return 1;
    }

    std::string helpFlag = "--help";
    std::string helpFlag2 = "-h";
    if (helpFlag == argv[1] || helpFlag2 == argv[1]) {
        printUsage(argv[0]);
        return 0;
    }

    std::string outputFile = argv[1];
    std::vector<std::string> inputFiles;

    for (int i = 2; i < argc; ++i) {
        inputFiles.push_back(argv[i]);
    }

    std::cout << "========================================\n";
    std::cout << "     Dataset Merger Utility\n";
    std::cout << "========================================\n\n";
    std::cout << "Output file: " << outputFile << "\n";
    std::cout << "Input files:\n";
    for (const auto& f : inputFiles) {
        std::cout << "  - " << f << "\n";
    }
    std::cout << "\n";

    auto startTime = std::chrono::high_resolution_clock::now();

    ExperienceBuffer mergedBuffer(2000000);

    for (const auto& inputFile : inputFiles) {
        std::cout << "Loading: " << inputFile << "... ";

        ExperienceBuffer tempBuffer(2000000);
        if (!tempBuffer.loadFromFile(inputFile)) {
            std::cerr << "\nERROR: Failed to load " << inputFile << "\n";
            return 1;
        }

        std::cout << "loaded " << tempBuffer.size() << " examples\n";

        auto samples = tempBuffer.getAllSamples();
        for (const auto& exp : samples) {
            mergedBuffer.add(exp);
        }

        std::cout << "  Merged buffer now: " << mergedBuffer.size() << " examples\n";
    }

    std::cout << "\n========================================\n";
    std::cout << "Final merged buffer size: " << mergedBuffer.size() << " examples\n";

    std::cout << "Saving to: " << outputFile << "... ";
    if (!mergedBuffer.saveToFile(outputFile)) {
        std::cerr << "\nERROR: Failed to save merged dataset!\n";
        return 1;
    }
    std::cout << "Ok\n";

    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(endTime - startTime);
    std::cout << "Time taken: " << duration.count() << " seconds\n";

    std::cout << "\n========================================\n";
    std::cout << "   Merge completed successfully!\n";
    std::cout << "========================================\n";

    return 0;
}