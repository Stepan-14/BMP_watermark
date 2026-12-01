#include "BMPImage.h"

#include <gtest/gtest.h>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <string>


namespace fs = std::filesystem;

namespace  {
    class BMPImageTest : public testing::Test {

    protected:
        void SetUp() override {
            const auto timestamp = std::chrono::high_resolution_clock::now()
                                    .time_since_epoch()
                                    .count();

            const fs::path candidate =
                fs::temp_directory_path() /
                ("bmp-watermark-" + std::to_string(timestamp));

            ASSERT_TRUE(fs::create_directory(candidate));
            directory = candidate;
        }

        void TearDown() override {
            if (!directory.empty()) {
                std::error_code error;
                fs::remove_all(directory, error);
            }
        }

        std::string path(const char* name) const {
            return (directory / name).string();
        }

        void writeBmp(bool topDown = false, unsigned char bits = 24, bool truncated = false) {
            unsigned char header[54] = {
                'B', 'M', 62, 0, 0, 0, 0, 0, 0, 0, 54, 0, 0, 0,
                40, 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0,
                1, 0, bits, 0, 0, 0, 0, 0, 8, 0, 0, 0
            };
            if (topDown) {
                header[22] = 254; // Signed little-endian height of -2.
                header[23] = header[24] = header[25] = 255;
            }

            const char top[] = {10, 20, 30, 1};
            const char bottom[] = {70, 80, 90, 2};
            std::ofstream file(path("input.bmp"), std::ios::binary);
            file.write(reinterpret_cast<const char*>(header), sizeof(header));
            file.write(topDown ? top : bottom, sizeof(top));
            file.write(topDown ? bottom : top, truncated ? 2 : sizeof(bottom));
            file.close();
            ASSERT_TRUE(file);
        }

        void writeConfig(const char* contents) {
            std::ofstream file(path("settings.ini"));
            file << contents;
            file.close();
            ASSERT_TRUE(file);
        }

        void expectPixels(BMPImage& image, std::initializer_list<Pixel> expected) {
            const auto& actual = image.getPixels();
            ASSERT_EQ(actual.size(), expected.size());
            std::size_t index = 0;
            for (Pixel pixel : expected) {
                SCOPED_TRACE(index);
                EXPECT_EQ(actual[index].blue, pixel.blue);
                EXPECT_EQ(actual[index].green, pixel.green);
                EXPECT_EQ(actual[index].red, pixel.red);
                ++index;
            }
        }

        BMPImage original;
        BMPImage watermark;
        BMPImage result;

    private:
        fs::path directory;
    };
}
TEST_F(BMPImageTest, ReadsBothRowOrdersAndSkipsPadding) {
    for (bool topDown : {false, true}) {
        SCOPED_TRACE(topDown);
        writeBmp(topDown);
        ASSERT_TRUE(original.read(path("input.bmp")));
        EXPECT_EQ(original.getWidth(), 1);
        EXPECT_EQ(original.getHeight(), 2);
        expectPixels(original, {{10, 20, 30}, {70, 80, 90}});
         
    }
}

TEST_F(BMPImageTest, RejectsMissingUnsupportedAndTruncatedFiles) {
    EXPECT_FALSE(original.read(path("missing.bmp")));

    writeBmp(false, 32);
    EXPECT_FALSE(original.read(path("input.bmp")));

    writeBmp(false, 24, true);
    EXPECT_FALSE(original.read(path("input.bmp")));
}

TEST_F(BMPImageTest, SavesPixelsAndPaddedRows) {
    writeBmp(true);
    ASSERT_TRUE(original.read(path("input.bmp")));
    ASSERT_TRUE(original.save(path("output.bmp")));
    EXPECT_EQ(fs::file_size(path("output.bmp")), 62u);

    ASSERT_TRUE(result.read(path("output.bmp")));
    EXPECT_EQ(result.getWidth(), 1);
    EXPECT_EQ(result.getHeight(), 2);
    expectPixels(result, {{10, 20, 30}, {70, 80, 90}});
}

TEST_F(BMPImageTest, BlendsChannelsAndClipsWatermarkAtBottomEdge) {
    writeBmp();
    ASSERT_TRUE(original.read(path("input.bmp")));
    ASSERT_TRUE(watermark.read(path("input.bmp")));
    writeConfig(" posX = 0\r\n\r\n posY = 1\r\n alpha = 25\r\n");

    ASSERT_TRUE(original.applyWatermark(watermark, path("settings.ini"),
                                        result, path("output.bmp")));
    expectPixels(result, {{10, 20, 30}, {55, 65, 75}});
    expectPixels(original, {{10, 20, 30}, {70, 80, 90}});

    BMPImage saved;
    ASSERT_TRUE(saved.read(path("output.bmp")));
    expectPixels(saved, {{10, 20, 30}, {55, 65, 75}});
}

TEST_F(BMPImageTest, HandlesAlphaEndpoints) {
    writeBmp();
    ASSERT_TRUE(original.read(path("input.bmp")));
    ASSERT_TRUE(watermark.read(path("input.bmp")));

    writeConfig("posY=1\nalpha=0\n");
    ASSERT_TRUE(original.applyWatermark(watermark, path("settings.ini"),
                                        result, path("output.bmp")));
    expectPixels(result, {{10, 20, 30}, {70, 80, 90}});

    writeConfig("posY=1\nalpha=100\n");
    ASSERT_TRUE(original.applyWatermark(watermark, path("settings.ini"),
                                        result, path("output.bmp")));
    expectPixels(result, {{10, 20, 30}, {10, 20, 30}});
}

TEST_F(BMPImageTest, RejectsInvalidConfigurationWithoutSaving) {
    writeBmp();
    ASSERT_TRUE(original.read(path("input.bmp")));
    ASSERT_TRUE(watermark.read(path("input.bmp")));

    for (const char* config : {"alpha=50x\n", "alpha=101\n", "posX=-1\n", "posY=3\n"}) {
        SCOPED_TRACE(config);
        writeConfig(config);
        EXPECT_FALSE(original.applyWatermark(watermark, path("settings.ini"),
                                             result, path("output.bmp")));
        EXPECT_FALSE(fs::exists(path("output.bmp")));
    }
}

