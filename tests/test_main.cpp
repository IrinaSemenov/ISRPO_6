#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include "bmp.h"
#include "watermark.h"

static std::filesystem::path TempPath(const char* name) {
    return std::filesystem::temp_directory_path() / name;
}

// Программа не падает, если нет файла
TEST(BmpImageTest, MissingFile) {
    BmpImage img;
    EXPECT_FALSE(img.Load("no_such_file.bmp"));
}

// Строка BMP выравнивается по 4 байтам
TEST(BmpImageTest, RowSize) {
    for (uint32_t width = 1; width < 2000; width++) {
        EXPECT_EQ(BmpRowSize(width) % 4, 0u) << "width = " << width;
    }
}

// Пустое изображение и несуществующая папка: Save возвращает false
TEST(BmpImageTest, SaveErrors) {
    EXPECT_FALSE(BmpImage().Save(TempPath("wm_empty.bmp")));
    EXPECT_FALSE(BmpImage(2, 2).Save(TempPath("wm_no_such_dir") / "out.bmp"));
}

// Если водяной знак больше основного изображения, то должна вернуться ошибка
TEST(WatermarkTest, TooBig) {
    BmpImage base(5, 5);
    BmpImage mark(10, 10);

    EXPECT_EQ(ApplyWatermark(base, mark, 128, kCenter), kWatermarkBiggerThanOrig);
}

// Наложение белого знака 2x2 на чёрный фон 4x4 (непрозрачность 255 = знак перекрывает фон)
TEST(WatermarkTest, Apply) {
    BmpImage base(4, 4, {0, 0, 0});
    BmpImage mark(2, 2, {255, 255, 255});

    ASSERT_EQ(ApplyWatermark(base, mark, 255, kLeftUp), kAllGood);

    // Левый верхний угол стал белым
    EXPECT_EQ(base.At(0, 0).r, 255);
    EXPECT_EQ(base.At(0, 0).g, 255);
    EXPECT_EQ(base.At(0, 0).b, 255);
    // Правый нижний остался чёрным
    EXPECT_EQ(base.At(3, 3).r, 0);
    EXPECT_EQ(base.At(3, 3).g, 0);
    EXPECT_EQ(base.At(3, 3).b, 0);
}

static bool SamePixel(const Pixel& a, const Pixel& b) {
    return a.r == b.r && a.g == b.g && a.b == b.b;
}
 
// Левый верхний угол прямоугольника, который должен измениться
struct PositionCase {
    PositionForWaterMark position;
    const char* name;
    uint32_t left;
    uint32_t top;
};
 
// Знак 2x3 на фоне 7x6: в каждой позиции меняется ровно нужный прямоугольник
TEST(WatermarkTest, AllPositionsChangeOnlyTheirRectangle) {
    const PositionCase cases[] = {
        {kCenter, "center", 2, 2},
        {kLeftUp, "left-up", 0, 0},
        {kLeftDown, "left-down", 0, 3},
        {kRightUp, "right-up", 5, 0},
        {kRightDown, "right-down", 5, 3},
    };
    constexpr uint32_t kMarkW = 2;
    constexpr uint32_t kMarkH = 3;
 
    for (const PositionCase& c : cases) {
        BmpImage base(7, 6, {0, 0, 0});
        BmpImage mark(kMarkW, kMarkH, {255, 255, 255});
        ASSERT_EQ(ApplyWatermark(base, mark, 255, c.position), kAllGood);
 
        for (uint32_t y = 0; y < base.Height(); y++) {
            for (uint32_t x = 0; x < base.Width(); x++) {
                const bool inside = x >= c.left && x < c.left + kMarkW &&
                                    y >= c.top && y < c.top + kMarkH;
                const uint8_t expected = inside ? 255 : 0;
                EXPECT_TRUE(SamePixel(base.At(x, y), {expected, expected, expected}))
                    << "pixel (" << x << ", " << y << ")";
            }
        }
    }
}
 
// Нечётная разница размеров: смещение центра округляется вниз (5/2 - 2/2 = 1)
TEST(WatermarkTest, CenterWithOddDifference) {
    BmpImage base(5, 5, {0, 0, 0});
    BmpImage mark(2, 2, {255, 255, 255});
    ASSERT_EQ(ApplyWatermark(base, mark, 255, kCenter), kAllGood);
 
    for (uint32_t y = 0; y < 5; y++) {
        for (uint32_t x = 0; x < 5; x++) {
            const bool inside = x >= 1 && x <= 2 && y >= 1 && y <= 2;
            const uint8_t expected = inside ? 255 : 0;
            EXPECT_TRUE(SamePixel(base.At(x, y), {expected, expected, expected}))
                << "pixel (" << x << ", " << y << ")";
        }
    }
}
 
// Непрозрачность 0 не меняет фон, 255 полностью заменяет его знаком
TEST(WatermarkTest, OpacityBounds) {
    const Pixel original{0, 200, 100};  // {b, g, r}
    const Pixel mark_pixel{255, 0, 200};
 
    BmpImage invisible(1, 1, original);
    BmpImage mark(1, 1, mark_pixel);
    ASSERT_EQ(ApplyWatermark(invisible, mark, 0, kCenter), kAllGood);
    EXPECT_TRUE(SamePixel(invisible.At(0, 0), original));
 
    BmpImage opaque(1, 1, original);
    ASSERT_EQ(ApplyWatermark(opaque, mark, 255, kCenter), kAllGood);
    EXPECT_TRUE(SamePixel(opaque.At(0, 0), mark_pixel));
}


//--------------------------Смешивание--------------------------------
// Смешивание по каналам с округлением: (фон * (255 - o) + знак * o + 127) / 255
TEST(WatermarkTest, BlendOpacity1) {
    BmpImage base(1, 1, {0, 200, 100});   // r = 100, g = 200, b = 0
    BmpImage mark(1, 1, {255, 0, 200});   // r = 200, g = 0, b = 255
    ASSERT_EQ(ApplyWatermark(base, mark, 1, kCenter), kAllGood);

    EXPECT_EQ(base.At(0, 0).r, 100);
    EXPECT_EQ(base.At(0, 0).g, 199);
    EXPECT_EQ(base.At(0, 0).b, 1);
}

TEST(WatermarkTest, BlendOpacity64) {
    BmpImage base(1, 1, {0, 200, 100});   // r = 100, g = 200, b = 0
    BmpImage mark(1, 1, {255, 0, 200});   // r = 200, g = 0, b = 255
    ASSERT_EQ(ApplyWatermark(base, mark, 64, kCenter), kAllGood);

    EXPECT_EQ(base.At(0, 0).r, 125);
    EXPECT_EQ(base.At(0, 0).g, 150);
    EXPECT_EQ(base.At(0, 0).b, 64);
}

TEST(WatermarkTest, BlendOpacity127) {
    BmpImage base(1, 1, {0, 200, 100});   // r = 100, g = 200, b = 0
    BmpImage mark(1, 1, {255, 0, 200});   // r = 200, g = 0, b = 255
    ASSERT_EQ(ApplyWatermark(base, mark, 127, kCenter), kAllGood);

    EXPECT_EQ(base.At(0, 0).r, 150);
    EXPECT_EQ(base.At(0, 0).g, 100);
    EXPECT_EQ(base.At(0, 0).b, 127);
}

TEST(WatermarkTest, BlendOpacity129) {
    BmpImage base(1, 1, {0, 200, 100});   // r = 100, g = 200, b = 0
    BmpImage mark(1, 1, {255, 0, 200});   // r = 200, g = 0, b = 255
    ASSERT_EQ(ApplyWatermark(base, mark, 129, kCenter), kAllGood);

    EXPECT_EQ(base.At(0, 0).r, 151);
    EXPECT_EQ(base.At(0, 0).g, 99);
    EXPECT_EQ(base.At(0, 0).b, 129);
}

TEST(WatermarkTest, BlendOpacity254) {
    BmpImage base(1, 1, {0, 200, 100});   // r = 100, g = 200, b = 0
    BmpImage mark(1, 1, {255, 0, 200});   // r = 200, g = 0, b = 255
    ASSERT_EQ(ApplyWatermark(base, mark, 254, kCenter), kAllGood);

    EXPECT_EQ(base.At(0, 0).r, 200);
    EXPECT_EQ(base.At(0, 0).g, 1);
    EXPECT_EQ(base.At(0, 0).b, 254);
}

TEST(WatermarkTest, BlendGray) {
    BmpImage base(1, 1, {50, 50, 50});      // r = 50, g = 50, b = 50
    BmpImage mark(1, 1, {250, 250, 250});   // r = 250, g = 250, b = 250
    ASSERT_EQ(ApplyWatermark(base, mark, 51, kCenter), kAllGood);

    EXPECT_EQ(base.At(0, 0).r, 90);
    EXPECT_EQ(base.At(0, 0).g, 90);
    EXPECT_EQ(base.At(0, 0).b, 90);
}

TEST(WatermarkTest, BlendRedOverGreen) {
    BmpImage base(1, 1, {0, 0, 255});   // r = 255, g = 0, b = 0
    BmpImage mark(1, 1, {0, 255, 0});   // r = 0, g = 255, b = 0
    ASSERT_EQ(ApplyWatermark(base, mark, 128, kCenter), kAllGood);

    EXPECT_EQ(base.At(0, 0).r, 127);
    EXPECT_EQ(base.At(0, 0).g, 128);
    EXPECT_EQ(base.At(0, 0).b, 0);
}

TEST(WatermarkTest, BlendBlueOverRed) {
    BmpImage base(1, 1, {255, 0, 0});   // r = 0, g = 0, b = 255
    BmpImage mark(1, 1, {0, 0, 255});   // r = 255, g = 0, b = 0
    ASSERT_EQ(ApplyWatermark(base, mark, 200, kCenter), kAllGood);

    EXPECT_EQ(base.At(0, 0).r, 200);
    EXPECT_EQ(base.At(0, 0).g, 0);
    EXPECT_EQ(base.At(0, 0).b, 55);
}

TEST(WatermarkTest, BlendMarkDarkerThanBase) {
    BmpImage base(1, 1, {120, 180, 240});   // r = 240, g = 180, b = 120
    BmpImage mark(1, 1, {30, 20, 10});      // r = 10, g = 20, b = 30
    ASSERT_EQ(ApplyWatermark(base, mark, 77, kCenter), kAllGood);

    EXPECT_EQ(base.At(0, 0).r, 171);
    EXPECT_EQ(base.At(0, 0).g, 132);
    EXPECT_EQ(base.At(0, 0).b, 93);
}

//-----------------------------------------------------------------------------

// Сам водяной знак при наложении не меняется
TEST(WatermarkTest, MarkIsNotModified) {
    BmpImage base(3, 3, {10, 20, 30});
    BmpImage mark(2, 2, {200, 150, 100});
    ASSERT_EQ(ApplyWatermark(base, mark, 100, kLeftUp), kAllGood);
 
    for (uint32_t y = 0; y < 2; y++) {
        for (uint32_t x = 0; x < 2; x++) {
            EXPECT_TRUE(SamePixel(mark.At(x, y), {200, 150, 100}));
        }
    }
}
 
// Знак того же размера, что и фон, допустим: закрывает его целиком
TEST(WatermarkTest, SameSizeAsBase) {
    BmpImage base(3, 3, {0, 0, 0});
    BmpImage mark(3, 3, {1, 2, 3});
    ASSERT_EQ(ApplyWatermark(base, mark, 255, kCenter), kAllGood);
 
    for (uint32_t y = 0; y < 3; y++) {
        for (uint32_t x = 0; x < 3; x++) {
            EXPECT_TRUE(SamePixel(base.At(x, y), {1, 2, 3}));
        }
    }
}
 
// Знак 1x1 меняет ровно один пиксель
TEST(WatermarkTest, SinglePixelMark) {
    BmpImage base(3, 3, {0, 0, 0});
    BmpImage mark(1, 1, {255, 255, 255});
    ASSERT_EQ(ApplyWatermark(base, mark, 255, kRightDown), kAllGood);
 
    for (uint32_t y = 0; y < 3; y++) {
        for (uint32_t x = 0; x < 3; x++) {
            const uint8_t expected = (x == 2 && y == 2) ? 255 : 0;
            EXPECT_TRUE(SamePixel(base.At(x, y), {expected, expected, expected}));
        }
    }
}
 
// Пустой знак (хотя бы одна сторона 0) отклоняется
TEST(WatermarkTest, ZeroSizeMark) {
    BmpImage base(5, 5);
 
    BmpImage empty;
    BmpImage no_width(0, 3);
    BmpImage no_height(3, 0);
    EXPECT_EQ(ApplyWatermark(base, empty, 128, kCenter), kWatermarkZeroSize);
    EXPECT_EQ(ApplyWatermark(base, no_width, 128, kCenter), kWatermarkZeroSize);
    EXPECT_EQ(ApplyWatermark(base, no_height, 128, kCenter), kWatermarkZeroSize);
}
 
// Достаточно превысить размер фона по одной стороне
TEST(WatermarkTest, TooBigByOneSideOnly) {
    BmpImage base(5, 5);
 
    BmpImage too_wide(6, 1);
    BmpImage too_tall(1, 6);
    EXPECT_EQ(ApplyWatermark(base, too_wide, 128, kCenter), kWatermarkBiggerThanOrig);
    EXPECT_EQ(ApplyWatermark(base, too_tall, 128, kCenter), kWatermarkBiggerThanOrig);
}
 
// При ошибке фон остаётся нетронутым
TEST(WatermarkTest, BaseUntouchedOnError) {
    BmpImage base(2, 2, {9, 8, 7});
    BmpImage mark(3, 3, {255, 255, 255});
    ASSERT_EQ(ApplyWatermark(base, mark, 255, kCenter), kWatermarkBiggerThanOrig);
    EXPECT_TRUE(SamePixel(base.At(0, 0), {9, 8, 7}));
    EXPECT_TRUE(SamePixel(base.At(1, 1), {9, 8, 7}));
}

//-----------------------Функции для тестов-----------------

static std::vector<char> ReadBytes(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}
 
static void WriteBytes(const std::filesystem::path& path, const std::vector<char>& data) {
    std::ofstream file(path, std::ios::binary);
    file.write(data.data(), static_cast<std::streamsize>(data.size()));
}
 
// Создание корректного BMP 3x2, чтение его в оперативку и удаление временного файла
static std::vector<char> ValidBmpBytes() {
    const auto path = TempPath("wm_valid.bmp");
    BmpImage(3, 2, {10, 20, 30}).Save(path);
    std::vector<char> data = ReadBytes(path);
    std::filesystem::remove(path);
    return data;
}
 
static bool LoadsFromBytes(const std::vector<char>& data) {
    const auto path = TempPath("wm_case.bmp");
    WriteBytes(path, data);
    BmpImage img;
    const bool ok = img.Load(path);
    std::filesystem::remove(path);
    return ok;
}
//------------------------------------------------------------------------------


// После Save и Load размеры и пиксели не меняются (ширины 1..4 покрывают все выравнивания)
TEST(BmpFileTest, SaveLoadRoundTrip) {
    const auto path = TempPath("wm_roundtrip.bmp");
 
    for (uint32_t width = 1; width <= 4; width++) {
        BmpImage src(width, 3);
        for (uint32_t y = 0; y < 3; y++) {
            for (uint32_t x = 0; x < width; x++) {
                src.At(x, y) = {static_cast<uint8_t>(x), static_cast<uint8_t>(y),
                                static_cast<uint8_t>(10 * x + y)};
            }
        }
        ASSERT_TRUE(src.Save(path));
 
        BmpImage loaded;
        ASSERT_TRUE(loaded.Load(path));
        ASSERT_EQ(loaded.Width(), width);
        ASSERT_EQ(loaded.Height(), 3u);
        for (uint32_t y = 0; y < 3; y++) {
            for (uint32_t x = 0; x < width; x++) {
                EXPECT_TRUE(SamePixel(loaded.At(x, y), src.At(x, y)))
                    << "pixel (" << x << ", " << y << ")";
            }
        }
    }
    std::filesystem::remove(path);
}
 
// Размер файла = 54 + BmpRowSize * height
TEST(BmpFileTest, FileSize) {
    const auto path = TempPath("wm_size.bmp");
    for (uint32_t width = 1; width <= 5; width++) {
        ASSERT_TRUE(BmpImage(width, 3).Save(path));
        EXPECT_EQ(std::filesystem::file_size(path), 54u + BmpRowSize(width) * 3) << "width = " << width;
    }
    std::filesystem::remove(path);
}
 
// Сигнатура BM, порядок каналов B, G, R, нижняя строка идёт первой
TEST(BmpFileTest, FileLayout) {
    const auto path = TempPath("wm_layout.bmp");
    BmpImage img(1, 2);
    img.At(0, 0) = {1, 2, 3};  // верхний пиксель {b, g, r}
    img.At(0, 1) = {4, 5, 6};  // нижний пиксель
    ASSERT_TRUE(img.Save(path));
 
    const std::vector<char> data = ReadBytes(path);
    ASSERT_EQ(data.size(), 62u);
    EXPECT_EQ(data[0], 'B');
    EXPECT_EQ(data[1], 'M');
    EXPECT_EQ(data[54], 4);
    EXPECT_EQ(data[55], 5);
    EXPECT_EQ(data[56], 6);
    EXPECT_EQ(data[58], 1);
    EXPECT_EQ(data[59], 2);
    EXPECT_EQ(data[60], 3);
    std::filesystem::remove(path);
}
 
// Повреждённые и неподдерживаемые файлы отклоняются
struct BrokenCase {
    const char* name;
    size_t offset;  // какой байт портим
    char value;     // чем заменяем
};
 
class BrokenBmpTest : public testing::TestWithParam<BrokenCase> {};


//ломаем байт, ждём отклонения
TEST_P(BrokenBmpTest, LoadFails) {
    std::vector<char> data = ValidBmpBytes();
    ASSERT_TRUE(LoadsFromBytes(data));  // без порчи файл корректен
    data[GetParam().offset] = GetParam().value;
    EXPECT_FALSE(LoadsFromBytes(data));
}

//данные для теста выше
INSTANTIATE_TEST_SUITE_P(
    Fields, BrokenBmpTest,
    testing::Values(BrokenCase{"WrongSignature", 0, 'X'},
                    BrokenCase{"ShortInfoHeader", 14, 12},
                    BrokenCase{"ZeroWidth", 18, 0},
                    BrokenCase{"ZeroHeight", 22, 0},
                    BrokenCase{"NegativeHeight", 25, '\xFF'},
                    BrokenCase{"PlanesNotOne", 26, 2},
                    BrokenCase{"Not24Bit", 28, 32},
                    BrokenCase{"Compressed", 30, 1},
                    BrokenCase{"PixelsInsideHeader", 10, 20}),
    [](const testing::TestParamInfo<BrokenCase>& info) { return info.param.name; });
 
TEST(BmpFileTest, EmptyFile) {
    EXPECT_FALSE(LoadsFromBytes({}));
}
 
TEST(BmpFileTest, TruncatedPixels) {
    std::vector<char> data = ValidBmpBytes();
    data.pop_back();
    EXPECT_FALSE(LoadsFromBytes(data));
}
 
TEST(BmpFileTest, TruncatedHeader) {
    std::vector<char> data = ValidBmpBytes();
    data.resize(30);
    EXPECT_FALSE(LoadsFromBytes(data));
}
 
// Неудачный Load не портит уже загруженное изображение
TEST(BmpFileTest, FailedLoadKeepsImage) {
    BmpImage img(2, 2, {7, 8, 9});
    EXPECT_FALSE(img.Load("no_such_file.bmp"));
    EXPECT_EQ(img.Width(), 2u);
    EXPECT_EQ(img.Height(), 2u);
    EXPECT_TRUE(SamePixel(img.At(1, 1), {7, 8, 9}));
}
 
// Между заголовком и пикселями могут лежать лишние байты (bfOffBits > 54)
TEST(BmpFileTest, ExtraBytesBeforePixels) {
    std::vector<char> data = ValidBmpBytes();
    data.insert(data.begin() + 54, 4, '\x7F');
    data[10] = 58;  // bfOffBits
    const auto path = TempPath("wm_offset.bmp");
    WriteBytes(path, data);
 
    BmpImage img;
    ASSERT_TRUE(img.Load(path));
    EXPECT_EQ(img.Width(), 3u);
    EXPECT_EQ(img.Height(), 2u);
    EXPECT_TRUE(SamePixel(img.At(0, 0), {10, 20, 30}));
    EXPECT_TRUE(SamePixel(img.At(2, 1), {10, 20, 30}));
    std::filesystem::remove(path);
}