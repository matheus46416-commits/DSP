#pragma once
#include <QRect>
#include <QSize>
#include <QRegion>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <bit>
#include <vector>
namespace dsp {
// Test eight RGBA8 pixels at once. The threshold is exactly alpha > 2;
// nonzero RGB in a transparent pixel must not affect the mask.
inline bool transparentBlock8(const unsigned char *p) {
    if constexpr (std::endian::native == std::endian::little) {
        constexpr std::uint64_t high=0xfc000000fc000000ULL;
        constexpr std::uint64_t low=0x0100000001000000ULL;
        for(int i=0;i<4;++i) {
            std::uint64_t word;std::memcpy(&word,p+8*i,sizeof word);
            if((word&high) || ((word&(word>>1))&low)) return false;
        }
        return true;
    } else {
        for(int i=0;i<8;++i) if(p[4*i+3]>2) return false;
        return true;
    }
}
// Input is bottom-up RGBA8, as returned by OpenGL.
inline void alphaMaskBands(const unsigned char *rgba, QSize pixels, QSize logical,
                           qreal dpr, std::vector<QRect> &bands, bool fast=true) {
    const int pitch = 4 * pixels.width();
    if (!rgba || pixels.isEmpty() || logical.isEmpty() || dpr <= 0) { bands.clear(); return; }
    bands.clear();
    size_t previousStart = 0;
    for (int y = 0; y < logical.height(); ++y) {
        const int firstRow = int(y * dpr);
        const int lastRow = std::min(pixels.height(), int(std::ceil((y + 1) * dpr)));
        const auto directRow = rgba + size_t(pixels.height() - 1 - std::min(y, pixels.height()-1)) * pitch;
        const auto visible = [&](int x) {
            if (dpr == 1 && pixels == logical) {
                return directRow[4 * x + 3] > 2;
            }
            const int firstColumn = int(x * dpr);
            const int lastColumn = std::min(pixels.width(), int(std::ceil((x + 1) * dpr)));
            for (int py = firstRow; py < lastRow; ++py) {
                const auto row = size_t(pixels.height() - 1 - py) * pitch;
                for (int px = firstColumn; px < lastColumn; ++px)
                    if (rgba[row + 4 * px + 3] > 2)
                        return true;
            }
            return false;
        };
        const size_t rowStart = bands.size();
        // Common unscaled path: scan alpha runs directly, without per-pixel DPR checks.
        if (dpr == 1 && pixels == logical) {
            const int width = logical.width();
            int x = 0;
            while (x < width) {
                if(fast) while(x+8<=width && transparentBlock8(directRow+4*x)) x+=8;
                while (x < width && directRow[4 * x + 3] <= 2) {
                    ++x;
                    if(fast) while(x+8<=width && transparentBlock8(directRow+4*x)) x+=8;
                }
                const int start = x;
                while (x < width && directRow[4 * x + 3] > 2) ++x;
                if (x > start) bands.emplace_back(start, y, x - start, 1);
            }
        } else {
            int start = -1;
            for (int x = 0; x <= logical.width(); ++x) {
                if (x < logical.width() && visible(x)) {
                    if (start < 0) start = x;
                } else if (start >= 0) {
                    bands.emplace_back(start, y, x - start, 1);
                    start = -1;
                }
            }
        }
        const auto count = bands.size() - rowStart;
        const bool sameRuns = count > 0 && count == rowStart - previousStart &&
            std::equal(bands.begin() + previousStart, bands.begin() + rowStart,
                       bands.begin() + rowStart, [](const QRect &previous, const QRect &current) {
                return previous.x() == current.x() && previous.width() == current.width() &&
                       previous.bottom() + 1 == current.top();
            });
        if (sameRuns) {
            for (size_t i = previousStart; i < rowStart; ++i)
                bands[i].setBottom(y);
            bands.resize(rowStart);
        } else {
            previousStart = rowStart;
        }
    }
}
// Exact comparison, not a hash: no possibility of a collision hiding changed pixels.
inline bool refreshAlphaRegion(const std::vector<QRect> &bands, std::vector<QRect> &cached,
                               QRegion &region) {
    if (!region.isEmpty() && bands == cached) return false;
    cached = bands;
    if (bands.empty()) region = QRegion(QRect(-1, -1, 1, 1));
    else region.setRects(bands.data(), int(bands.size()));
    return true;
}
}
