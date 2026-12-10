#pragma once
#include <cstdint>
#include <filesystem>
#include <vector>

struct Pixel {
    uint8_t b = 0;
    uint8_t g = 0;
    uint8_t r = 0;
};

class BmpImage {
    public:
        BmpImage() = default;
        BmpImage(uint32_t width, uint32_t height, Pixel fill = {});

        bool Load(const std::filesystem::path& path);

        bool Save(const std::filesystem::path& path) const;

        uint32_t Width() const {
            return width_;
        }

        uint32_t Height() const {
            return height_;
        }

        Pixel& At(const uint32_t x, const uint32_t y) {
            return pixels_[y * width_ + x];
        }

        const Pixel& At(const uint32_t x, const uint32_t y) const {
            return pixels_[y * width_ + x];
        }

    private:
        uint32_t width_ = 0;
        uint32_t height_ = 0;
        std::vector<Pixel> pixels_;
};

uint32_t BmpRowSize(uint32_t width);

bool BuildHeader(uint8_t* header, uint32_t width, uint32_t height, uint32_t pixels_size);

void FillRow(const BmpImage& image, uint32_t row, uint8_t* buffer, uint32_t row_size);

struct BmpMetadata {
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t pixel_offset = 0; // bfOffBits: где начинаются пиксели в файле
};

bool ParseHeader(const uint8_t* header, BmpMetadata& meta);

void ReadRow(const uint8_t* buffer, uint32_t row, BmpImage& image);