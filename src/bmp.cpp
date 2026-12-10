#include "bmp.h"

#include <filesystem>
#include <fstream>

const uint32_t kFileHeaderSize = 14;
const uint32_t kInfoHeaderSize = 40;
const uint32_t kBmpHeaderSize = kFileHeaderSize + kInfoHeaderSize;

const uint8_t kSignature[2] = {'B', 'M'};
const uint32_t kReserved = 0;
const uint16_t kPlanes = 1;
const uint16_t kBitsPerPixel = 24;
const uint32_t kNoCompression = 0;
const uint32_t kResolutionUnspecified = 0;

const uint32_t kBytesPerPixel = 3;
const uint32_t kRowAlignment = 4;

BmpImage::BmpImage(uint32_t width, uint32_t height, Pixel fill):
    width_(width), height_(height), pixels_(static_cast<size_t>(width) * height, fill) {}

void PutLe16(uint8_t*& cursor, const uint16_t value) {
    cursor[0] = static_cast<uint8_t>(value & 0xFF);
    cursor[1] = static_cast<uint8_t>((value >> 8) & 0xFF);
    cursor += 2;
}

uint16_t ReadLe16(const uint8_t* data) {
    return static_cast<uint16_t>(data[0] | (data[1] << 8));
}

void PutLe32(uint8_t*& cursor, const uint32_t value) {
    for (uint32_t i = 0; i < 4; i++) {
        cursor[i] = static_cast<uint8_t>((value >> (8 * i)) & 0xFF);
    }
    cursor += 4;
}

uint32_t ReadLe32(const uint8_t* data) {
    uint32_t value = 0;
    for (uint32_t i = 0; i < 4; i++) {
        value |= static_cast<uint32_t>(data[i]) << (8 * i);
    }
    return value;
}

uint32_t DivideRoundUp(const uint32_t value, const uint32_t divisor) {
    return (value + divisor - 1) / divisor;
}

uint32_t BmpRowSize(uint32_t width) {
    return DivideRoundUp(width * kBytesPerPixel, kRowAlignment) * kRowAlignment;
}

bool BuildHeader(uint8_t* header, uint32_t width, uint32_t height, uint32_t pixels_size) {
    uint8_t* cursor = header;

    // BITMAPFILEHEADER
    *cursor++ = kSignature[0];
    *cursor++ = kSignature[1];
    PutLe32(cursor, kBmpHeaderSize + pixels_size);
    PutLe32(cursor, kReserved);
    PutLe32(cursor, kBmpHeaderSize);

    // BITMAPINFOHEADER
    PutLe32(cursor, kInfoHeaderSize);
    PutLe32(cursor, width);
    PutLe32(cursor, height);
    PutLe16(cursor, kPlanes);
    PutLe16(cursor, kBitsPerPixel);
    PutLe32(cursor, kNoCompression);
    PutLe32(cursor, pixels_size);
    PutLe32(cursor, kResolutionUnspecified);
    PutLe32(cursor, kResolutionUnspecified);
    PutLe32(cursor, 0);
    PutLe32(cursor, 0);

    return cursor == header + kBmpHeaderSize;
}

void FillRow(const BmpImage& image, uint32_t row, uint8_t* buffer, uint32_t row_size) {
    for (uint32_t i = 0; i < row_size; i++) {
        buffer[i] = 0;
    }

    for (uint32_t x = 0; x < image.Width(); x++) {
        const Pixel& pixel = image.At(x, row);

        buffer[x * kBytesPerPixel] = pixel.b;
        buffer[x * kBytesPerPixel + 1] = pixel.g;
        buffer[x * kBytesPerPixel + 2] = pixel.r;
    }
}

bool BmpImage::Save(const std::filesystem::path& path) const {
    if (width_ == 0 || height_ == 0) {
        return false;
    }

    const uint32_t row_size = BmpRowSize(width_);
    const uint32_t pixels_size = row_size * height_;

    uint8_t header[kBmpHeaderSize] = {};
    if (!BuildHeader(header, width_, height_, pixels_size)) {
        return false;
    }

    std::ofstream file(path, std::ios::binary);

    if (!file) {
        return false;
    }

    file.write(reinterpret_cast<const char*>(header), sizeof(header));

    std::vector<uint8_t> row_buffer(row_size);
    for (uint32_t i = 0; i < height_; i++) {
        // Первой идёт нижняя строка (bottom-up)
        FillRow(*this, height_ - 1 - i, row_buffer.data(), row_size);
        file.write(reinterpret_cast<const char*>(row_buffer.data()), row_size);
    }

    file.close();
    return !file.fail();
}

bool ParseHeader(const uint8_t* header, BmpMetadata& meta) {
    if (header[0] != kSignature[0] || header[1] != kSignature[1]) {
        return false;
    }

    const int32_t width = static_cast<int32_t>(ReadLe32(header + 18));
    const int32_t height = static_cast<int32_t>(ReadLe32(header + 22));
    const uint32_t pixel_offset = ReadLe32(header + 10);  // bfOffBits

    const bool supported = ReadLe32(header + 14) >= kInfoHeaderSize && ReadLe16(header + 26) == kPlanes &&
        ReadLe16(header + 28) == kBitsPerPixel && ReadLe32(header + 30) == kNoCompression &&
        width > 0 && height > 0 && pixel_offset >= kBmpHeaderSize;

    if (!supported) {
        return false;
    }

    meta.width = static_cast<uint32_t>(width);
    meta.height = static_cast<uint32_t>(height);
    meta.pixel_offset = pixel_offset;
    return true;
}

void ReadRow(const uint8_t* buffer, const uint32_t row, BmpImage& image) {
    for (uint32_t x = 0; x < image.Width(); x++) {
        image.At(x, row) = {buffer[x * kBytesPerPixel], buffer[x * kBytesPerPixel + 1], buffer[x * kBytesPerPixel + 2]};
    }
}

bool BmpImage::Load(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    uint8_t header[kBmpHeaderSize];
    file.read(reinterpret_cast<char*>(header), sizeof(header));

    if (file.gcount() != static_cast<std::streamsize>(sizeof(header))) {
        return false;
    }

    BmpMetadata meta;
    if (!ParseHeader(header, meta)) {
        return false;
    }

    file.seekg(meta.pixel_offset);

    const uint32_t row_size = BmpRowSize(meta.width);
    BmpImage loaded(meta.width, meta.height);
    std::vector<uint8_t> row_buffer(row_size);

    for (uint32_t i = 0; i < meta.height; i++) {
        file.read(reinterpret_cast<char*>(row_buffer.data()), row_size);

        if (file.gcount() != static_cast<std::streamsize>(row_size)) {
            return false;
        }

        ReadRow(row_buffer.data(), meta.height - 1 - i, loaded);
    }

    *this = std::move(loaded);
    return true;
}