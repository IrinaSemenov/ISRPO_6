#pragma once
#include "bmp.h"

/**
 * @brief Коды, которые возвращает ReturnCodes ApplyWatermark
 */
enum ReturnCodes {
    kAllGood, /// Функция отработала

    kWatermarkBiggerThanOrig, /// Ватермарка больше самого изображения

    kWatermarkZeroSize, /// Ватермарка со стороной 0

    kError /// Ошибка на адресации к пикселю
};

enum PositionForWaterMark { kCenter, kLeftUp, kLeftDown, kRightUp, kRightDown};

ReturnCodes ApplyWatermark(BmpImage& original, BmpImage& watermark,
                           uint8_t opacity, PositionForWaterMark position);
