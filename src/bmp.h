/** 
* @file bmp.h 
* @brief Функции и классы для работы с бмп. 
*/
#pragma once
#include <cstdint>
#include <filesystem>
#include <vector>

struct Pixel {
    uint8_t b = 0;
    uint8_t g = 0;
    uint8_t r = 0;
};

/**
 * @brief Представляет бмп.
 *
 * Хранит бмп, сохраняет, загружает, обращается по пикселю.
 */

class BmpImage {
   public:
    BmpImage() = default;
    BmpImage(uint32_t width, uint32_t height, Pixel fill = {});

    /**
     * @brief Загружает бмп.
     * @param path Путь к бмп
     */

    bool Load(const std::filesystem::path& path);

    /**
     * @brief Сохраняет бмп.
     * @param path Путь, куда сохранить бмп
     */
    bool Save(const std::filesystem::path& path) const;
    /**
     * @brief Гетер ширины.
     */
    uint32_t Width() const { return width_; }
    /**
     * @brief Гетер высоты.
     */
    uint32_t Height() const { return height_; }

    /**
     * @brief Обращение к пикселю.
     * @param x координата X
     * @param y координата Y
     * @return ссылка на пиксель по координатам
     */
    Pixel& At(const uint32_t x, const uint32_t y) {
        return pixels_[y * width_ + x];
    }

    /**
     * @brief Обращение к пикселю.
     * @param x координата X
     * @param y координата Y
     * @return константная ссылка на пиксель по координатам.
     */
    const Pixel& At(const uint32_t x, const uint32_t y) const {
        return pixels_[y * width_ + x];
    }

   private:
    uint32_t width_ = 0;
    uint32_t height_ = 0;
    std::vector<Pixel> pixels_;
};

/**
 * @brief Вычисление длины строки с padding`ом.
 * @param width длина строки
 */
uint32_t BmpRowSize(uint32_t width);

/**
 * @brief Сформировать заголовок для бмп
 * @param header ссылка на начало хедера
 * @param width ширина строки
 * @param height высота бмп
 * @param pixels_size количество пикселей
 */
bool BuildHeader(uint8_t* header, uint32_t width, uint32_t height,
                 uint32_t pixels_size);

/**
 * @brief Заполняет буфер строки
 * @param image бмп, из которого берётся строка
 * @param row номер строки
 * @param buffer буфер
 * @param row_size количество пикселей
 */
void FillRow(const BmpImage& image, uint32_t row, uint8_t* buffer,
             uint32_t row_size);


/**
 * @brief Метаданные хедера.
 */
struct BmpMetadata {
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t pixel_offset = 0;
};

/**
 * @brief Парсит хедер и записывает его в структуру метаданных
 * @param header указатель на хедео
 * @param meta ссылка на структуру, куда записать метаданные
 */

bool ParseHeader(const uint8_t* header, BmpMetadata& meta);


/**
 * @brief Читает одну строку из бмп
 * @param buffer указатель на буфер
 * @param row номер интересуемой строки
 * @param image бмп, из которого надо читать
 */

void ReadRow(const uint8_t* buffer, uint32_t row, BmpImage& image);