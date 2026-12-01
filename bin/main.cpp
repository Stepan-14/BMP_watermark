#include <iostream>
#include <string>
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
    for (int i = 1; i < argc; ++i) {
        if (argv[i][0] == '-') {
            if (std::strcmp(argv[i], "--settings") || std::strcmp(argv[i], "-s")) {
                args.settingsPath = argv[++i];
            }
            else if (std::strcmp(argv[i], "--watermark") || std::strcmp(argv[i], "-w")) {
                args.watermarkPath = argv[++i];
            }
            else if (std::strcmp(argv[i], "--input") || std::strcmp(argv[i], "-i")) {
                args.inputPath = argv[++i];
            }
            else if (std::strcmp(argv[i], "--output") || std::strcmp(argv[i], "-o")) {
                args.outputPath = argv[++i];
            }
        }
    }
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
        std::cerr << "Bad arguments\n";
        return 1;
    }
}