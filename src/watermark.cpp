#include "watermark.h"

#include <cstdint>

static uint8_t SumTwoPixels(uint8_t first_p, uint8_t second_p,
                            uint8_t opacity) {
    uint32_t sum_in_int =
        static_cast<uint32_t>(first_p) * (UINT8_MAX - opacity) +
        static_cast<uint32_t>(second_p) * opacity;
    uint8_t rez_p = (sum_in_int + 127) / (UINT8_MAX);
    return rez_p;
}

/**
 * @brief Наложение вотермарки на оригинальное изображение.
 *
 * Накладывает на оригинальное изображение вотермарку по параметрам.
 *
 * @param original Оригинальное бмп.
 * @param b Вотермарка бмп.
 * @param opacity Непрозрачность наложения.
 * @param position Позиция для наложения
 * @return Статус работы.
 */

ReturnCodes ApplyWatermark(BmpImage& original, BmpImage& watermark,
                           uint8_t opacity, PositionForWaterMark position) {
    if (watermark.Height() > original.Height() ||
        watermark.Width() > original.Width()) {
        return ReturnCodes::kWatermarkBiggerThanOrig;
    }
    if (watermark.Height() == 0 || watermark.Width() == 0) {
        return ReturnCodes::kWatermarkZeroSize;
    }

    uint32_t left_up_corner_to_apply_x;
    uint32_t left_up_corner_to_apply_y;

    switch (position) {
        case PositionForWaterMark::kCenter:
            left_up_corner_to_apply_x =
                original.Width() / 2 - watermark.Width() / 2;
            left_up_corner_to_apply_y =
                original.Height() / 2 - watermark.Height() / 2;
            break;

        case PositionForWaterMark::kLeftDown:
            left_up_corner_to_apply_x = 0;
            left_up_corner_to_apply_y = original.Height() - watermark.Height();
            break;

        case PositionForWaterMark::kLeftUp:
            left_up_corner_to_apply_x = 0;
            left_up_corner_to_apply_y = 0;
            break;

        case PositionForWaterMark::kRightDown:
            left_up_corner_to_apply_x = original.Width() - watermark.Width();
            left_up_corner_to_apply_y = original.Height() - watermark.Height();
            break;
        
        case PositionForWaterMark::kRightUp:
            left_up_corner_to_apply_x = original.Width() - watermark.Width();
            left_up_corner_to_apply_y = 0;
            break;
        default:
            left_up_corner_to_apply_x = 0;
            left_up_corner_to_apply_y = 0;
            break;
    }

    if (left_up_corner_to_apply_x >= original.Width() ||
        left_up_corner_to_apply_y >= original.Height()) {
        return ReturnCodes::kError;
    }

    for (uint32_t y = 0; y < watermark.Height(); y++) {
        for (uint32_t x = 0; x < watermark.Width(); x++) {
            Pixel& pixel_from_watermark = watermark.At(x, y);
            Pixel& pixel_to_sum = original.At(left_up_corner_to_apply_x + x,
                                              left_up_corner_to_apply_y + y);
            pixel_to_sum.r =
                SumTwoPixels(pixel_to_sum.r, pixel_from_watermark.r, opacity);
            pixel_to_sum.g =
                SumTwoPixels(pixel_to_sum.g, pixel_from_watermark.g, opacity);
            pixel_to_sum.b =
                SumTwoPixels(pixel_to_sum.b, pixel_from_watermark.b, opacity);
        }
    }
    return ReturnCodes::kAllGood;
}