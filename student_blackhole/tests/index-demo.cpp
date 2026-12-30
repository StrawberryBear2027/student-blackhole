#include "cinema.hpp"

#include <iostream>
#include <stdexcept>

namespace {

bool demonstrate(RasterSize size) {
    const bh::Params defaults;
    const auto width = static_cast<std::size_t>(size.width);
    const auto height = static_cast<std::size_t>(size.height);
    const auto count = width * height;
    std::vector<Color> correct(count);
    std::vector<Color> incorrect(count, {7, 11, 20, 255});
    std::vector<int> writes(count, 0);

    // 故意保留错误步幅供对照，实验文件与主程序分开。
    for (std::size_t row = 0; row < height; ++row) {
        for (std::size_t x = 0; x < width; ++x) {
            const auto correctIndex = row * width + x;
            const auto wrongIndex = row * height + x;
            const Color color = rasterPixel(static_cast<int>(x), static_cast<int>(row),
                size, defaults, true);
            correct.at(correctIndex) = color;
            incorrect.at(wrongIndex) = color;
            ++writes.at(wrongIndex);
        }
    }

    int overlaps = 0;
    int unwritten = 0;
    for (int countAtIndex : writes) {
        overlaps += countAtIndex > 1;
        unwritten += countAtIndex == 0;
    }

    const auto prefix = std::to_string(size.width) + "x" + std::to_string(size.height);
    const bool saved = exportPixels(prefix + "-wrong.png", size, incorrect)
        && exportPixels(prefix + "-fixed.png", size, correct);
    std::cout << prefix << " second row wrong=" << height << " fixed=" << width
        << " overwritten=" << overlaps << " unwritten=" << unwritten << '\n';
    return saved && overlaps > 0 && unwritten > 0;
}

} // namespace

int main() {
    try {
        const bool high = demonstrate(fullSize);
        const bool low = demonstrate(lowSize);
        return high && low ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
