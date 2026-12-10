#pragma once
#include "bmp.h"


/*
kAllGood                    - Функция отработала 
kWatermarkBiggerThanOrig    - Ватермарка больше самого изображения
kWatermarkZeroSize          - Ватермарка со стороной 0
kError                      - Ошибка на адресации к пикселю

*/

enum ReturnCodes{
    kAllGood, kWatermarkBiggerThanOrig, kWatermarkZeroSize, kError
};



ReturnCodes ApplyWatermark(BmpImage& original, BmpImage& watermark, uint8_t opacity);
