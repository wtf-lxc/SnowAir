#pragma once
#include <algorithm>
#include <cstddef>

namespace AnimationFrame {
// Existing stored options 0/1/2 remain 480/720/1080. New default 3 is native.
inline constexpr int OriginalResolution = 3;
struct Size { int width; int height; };
inline Size outputSize(int width, int height, int quality) {
    if (quality < 0 || quality >= OriginalResolution) return {width, height};
    constexpr int limits[]{480, 720, 1080};
    const int maxHeight = limits[quality];
    if (height <= maxHeight) return {width, height};
    const int scaledWidth = std::min(width, std::max(2,
        static_cast<int>(width * (static_cast<double>(maxHeight) / height) + 0.5) & ~1));
    return {scaledWidth, maxHeight};
}

    // BGRA(sw×sh) → RGB(dw×dh)。尺寸相同则逐像素转换，否则面积平均缩小。
    inline void bgraToRgbScaled(const unsigned char* bgra, int sw, int sh,
        unsigned char* rgb, int dw, int dh)
    {
        if (dw == sw && dh == sh) {
            for (int row = 0; row < dh; ++row) {
                const unsigned char* s = bgra + (size_t)row * sw * 4;
                unsigned char* d = rgb + (size_t)row * dw * 3;
                for (int col = 0; col < dw; ++col) {
                    d[col * 3 + 0] = s[col * 4 + 2];
                    d[col * 3 + 1] = s[col * 4 + 1];
                    d[col * 3 + 2] = s[col * 4 + 0];
                }
            }
            return;
        }
        for (int j = 0; j < dh; ++j) {
            int sy0 = (int)((long long)j * sh / dh);
            int sy1 = (int)(((long long)(j + 1) * sh + dh - 1) / dh);
            if (sy1 <= sy0) sy1 = sy0 + 1;
            if (sy1 > sh) sy1 = sh;
            unsigned char* d = rgb + (size_t)j * dw * 3;
            for (int i = 0; i < dw; ++i) {
                int sx0 = (int)((long long)i * sw / dw);
                int sx1 = (int)(((long long)(i + 1) * sw + dw - 1) / dw);
                if (sx1 <= sx0) sx1 = sx0 + 1;
                if (sx1 > sw) sx1 = sw;
                unsigned int b = 0, g = 0, r = 0, n = 0;
                for (int y = sy0; y < sy1; ++y) {
                    const unsigned char* s = bgra + ((size_t)y * sw + sx0) * 4;
                    for (int x = sx0; x < sx1; ++x) {
                        b += s[0]; g += s[1]; r += s[2];
                        s += 4; ++n;
                    }
                }
                d[i * 3 + 0] = (unsigned char)(r / n);
                d[i * 3 + 1] = (unsigned char)(g / n);
                d[i * 3 + 2] = (unsigned char)(b / n);
            }
        }
    }

}
