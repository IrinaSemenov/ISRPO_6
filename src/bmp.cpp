#include "bmp.h"

const uint32_t kBytesPerPixel = 3;
const uint32_t kRowAlignment = 4;

uint32_t DivideRoundUp(const uint32_t value, const uint32_t divisor) {
    return (value + divisor - 1) / divisor;
}

uint32_t BmpRowSize(uint32_t width) {
    return DivideRoundUp(width * kBytesPerPixel, kRowAlignment) * kRowAlignment;
}
