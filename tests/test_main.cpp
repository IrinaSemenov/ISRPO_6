#include <cassert>
#include <cstdio>
#include <iostream>
#include "bmp.h"
#include "watermark.h"

// Программа не падает, если нет файла
void TestMissingFile() {
    BmpImage img;
    bool ok = img.Load("no_such_file.bmp");
    assert(!ok); // Должно вернуться false
    std::cout << "[OK] TestMissingFile\n";
}

// Если водяной знак больше основного изображения, то должна вернуться ошибка
void TestWatermarkTooBig() {
    BmpImage base(5, 5);
    BmpImage mark(10, 10);

    ReturnCodes res = ApplyWatermark(base, mark, 128, PositionForWaterMark::kCenter);
    assert(res == ReturnCodes::kWatermarkBiggerThanOrig);
    std::cout << "[OK] TestWatermarkTooBig\n";
}

// Наложение белого знака 2x2 на чёрный фон 4x4 (прозрачность 255 = полная)
void TestApplyWatermark() {
    BmpImage base(4, 4, {0, 0, 0});      
    BmpImage mark(2, 2, {255, 255, 255}); 

    ReturnCodes res = ApplyWatermark(base, mark, 255, PositionForWaterMark::kLeftUp);
    assert(res == ReturnCodes::kAllGood);

    //картинка должна стать белой
    assert(base.At(0, 0).r == 255 && base.At(0, 0).g == 255 && base.At(0, 0).b == 255);
    //должен остаться чёрный фон
    assert(base.At(3, 3).r == 0 && base.At(3, 3).g == 0 && base.At(3, 3).b == 0);

    std::cout << "[OK] TestApplyWatermark\n";
}

int main() {
    TestMissingFile();
    TestSaveAndLoad();
    TestWatermarkTooBig();
    TestApplyWatermark();

    std::cout << "All tests passed!\n";
    return 0;
}
