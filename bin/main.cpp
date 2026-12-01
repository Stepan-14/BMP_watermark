#include <iostream>
#include <string>
#include <cstring>
#include "BMPImage.h"

// arguments : settings path, watermark path, input path, output path
// --settings/-s <path>
// --watermark/-w <path>
// --input/-i <path>
// --output/-o <path>

struct Arguments {
    std::string settingsPath = "";
    std::string watermarkPath = "";
    std::string inputPath = "";
    std::string outputPath = "";
};

bool parseArguments(int argc, char* argv[], Arguments& args) {
    if (argc != 9) return false;
    Arguments parsed;
    for (int i = 1; i < argc; i += 2) {
        const std::string option = argv[i];
        std::string* destination = nullptr;
        if (option == "--settings" || option == "-s") destination = &parsed.settingsPath;
        else if (option == "--watermark" || option == "-w") destination = &parsed.watermarkPath;
        else if (option == "--input" || option == "-i") destination = &parsed.inputPath;
        else if (option == "--output" || option == "-o") destination = &parsed.outputPath;
        else return false;

        // Each option must occur once and have a nonempty value.
        if (!destination->empty() || argv[i + 1][0] == '\0') return false;
        *destination = argv[i + 1];
    }
    if (parsed.settingsPath.empty() || parsed.watermarkPath.empty() ||
        parsed.inputPath.empty() || parsed.outputPath.empty()) return false;
    args = parsed;
    return true;
}


int main(int argc, char* argv[]) {
    Arguments args;

    if (parseArguments(argc, argv, args)) {
        BMPImage image;
        if (!image.read(args.inputPath)) {
            std::cerr << "Bad image input path\n";
            return 1;
        }
        
        BMPImage watermark;
        if (!watermark.read(args.watermarkPath)) {
            std::cerr << "Bad watermark input path\n";
            return 1;
        }

        BMPImage resultImage;
        if (image.applyWatermark(watermark, args.settingsPath, resultImage, args.outputPath)) {
            std::cout << "Recording and Saving were ended correctly!\n";
            return 0;
        }
        else {
            return 1;
        }
    }
    else {
        std::cerr << "Insufficient arguments. Command must contain settings path, watermark path, input path, output path\n";
        return 1;
    }
}
