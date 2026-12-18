/** 
* @file watermark.h 
* @brief Функции для объединения бмп. 
*/

#pragma once
#include "bmp.h"

/**
 * @brief Коды, которые возвращает ReturnCodes ApplyWatermark
 */
enum class ReturnCodes {
    kAllGood,  /// Функция отработала

    kWatermarkBiggerThanOrig,  /// Ватермарка больше самого изображения

    kWatermarkZeroSize,  /// Ватермарка со стороной 0

    kError  /// Ошибка на адресации к пикселю
};

/**
 * @brief Коды, обозначающие позицию вотермарки
 */

enum class PositionForWaterMark {
    kCenter,
    kLeftUp,
    kLeftDown,
    kRightUp,
    kRightDown
};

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
                           uint8_t opacity, PositionForWaterMark position);
