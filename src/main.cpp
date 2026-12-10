#include "bmp.h"
#include "watermark.h"
#include <iostream>
#include <string>
#include <cstring>
#include <cstdint>

static bool ParsePosition(const char* text, PositionForWaterMark& position) {
    if (text == nullptr) {
        return false;
    }
    if (std::strcmp(text, "center") == 0) {
        position = PositionForWaterMark::kCenter;
    } else if (std::strcmp(text, "left-up") == 0) {
        position = PositionForWaterMark::kLeftUp;
    } else if (std::strcmp(text, "left-down") == 0) {
        position = PositionForWaterMark::kLeftDown;
    } else if (std::strcmp(text, "right-up") == 0) {
        position = PositionForWaterMark::kRightUp;
    } else if (std::strcmp(text, "right-down") == 0) {
        position = PositionForWaterMark::kRightDown;
    } else {
        return false;
    }

    return true;
}

static void CoutHelp(){
    std::cout << "Накладывает водяной знак на BMP-изображение (24 бита, без сжатия).\n"
        << "Использование:\n"
        << " -i <файл> -w <файл> -r <файл> [-o <число>] [-p <позиция>]\n"
        << "\n"
        << "Обязательные флаги:\n"
        << "  -i <файл>     исходное изображение\n"
        << "  -w <файл>     вотермарка (размера не больше исходного изображения)\n"
        << "  -r <файл>     куда сохранить результат\n"
        << "\n"
        << "Необязательные флаги:\n"
        << "  -o <число>    непрозрачность от 0 (знак не виден) до 255 (знак\n"
        << "                перекрывает изображение), по умолчанию 128\n"
        << "  -p <позиция>  center (по умолчанию), left-up, left-down,\n"
        << "                right-up, right-down\n"
        << "  -h, --help    показать эту справку\n"
        << "\n"
        << "Пример:\n"
        << " -i photo.bmp -w mark.bmp -r result.bmp -o 200 -p right-down\n";
}


int main(int argc, char** argv) {
    if (argc == 1){
        CoutHelp();
        return 0;
    }

    const char* original_path = nullptr;
    const char* watermark_path = nullptr;
    const char* result_path = nullptr;
    PositionForWaterMark position = PositionForWaterMark::kCenter;
    uint8_t opacity = 128;
    

    for (int i = 1; i < argc; i += 2) {
        const std::string flag = argv[i];
 
        if (flag == "-h" || flag == "--help") {
            CoutHelp();
            return 0;
        }
 
        if (flag != "-i" && flag != "-w" && flag != "-r" && flag != "-o" && flag != "-p") {
            std::cerr << "Неизвестный флаг: " << flag << "\n";
            return 1;
        }
 
        if (i + 1 >= argc) {
            std::cerr << "Нет значения у флага " << flag << "\n";
            return 1;
        }
        const char* value = argv[i + 1];
 
        if (flag == "-i") {
            original_path = value;
        } else if (flag == "-w") {
            watermark_path = value;
        } else if (flag == "-r") {
            result_path = value;
        } else if (flag == "-o") {
            long x = std::strtol(value, nullptr, 10);
            if (0 <= x && x <= 255){
                opacity = static_cast<uint8_t> (x);
            }else{
                std::cerr << "Прозрачность должна быть в пределах от 0 до 255, а не: " << value << "\n";
                return 1;
            }
        } else if (flag == "-p") {
            if (!ParsePosition(value, position)){
                std::cerr << "Несуществующая позиция: " << value << "\n";
                return 1;
            }
        }
    }

    if (result_path == nullptr){
        std::cerr << "Не передан путь, куда записать результат\n";
        return 1;
    }
    if (original_path == nullptr){
        std::cerr << "Не передан путь к оригинальному изображению\n";
        return 1;
    }
    if (watermark_path == nullptr){
        std::cerr << "Не передан путь к вотермарке\n";
        return 1;
    }


    BmpImage original, watermark;
    if (!original.Load(original_path)) {
        std::cerr << "Не удалось прочитать " << original_path << '\n';
        return 1;
    }
 
    if (!watermark.Load(watermark_path)) {
        std::cerr << "Не удалось прочитать " << watermark_path << '\n';
        return 1;
    }
 
    ReturnCodes rc = ApplyWatermark(original, watermark, opacity, position);
    switch (rc)
    {
    case ReturnCodes::kAllGood:
        std::cout << "Применена вотермарка\n";
        break;
    case ReturnCodes::kWatermarkBiggerThanOrig:
        std::cerr << "Вотермарка больше изображения\n";
        return 1;

    case ReturnCodes::kWatermarkZeroSize:
        std::cerr << "Вотермарку нельзя применить\n";
        return 1;

    case ReturnCodes::kError:
        std::cerr << "Что-то пошло не так при применении вотермарки\n";
        return 1;
    }
 
    if (!original.Save(result_path)) {
        std::cerr << "Не удалось записать " << result_path << '\n';
        return 1;
    }
 
    std::cout << "Результат находится по адресу: " << result_path << '\n';
    return 0;
}