// ##### Credits

// ===== Anime Game Remap (AG Remap) =====
// Authors: Albert Gold#2696, NK#1321
//
// if you used it to remap your mods pls give credit for "Albert Gold#2696" and "Nhok0169"
// Special Thanks:
//   nguen#2011 (for support)
//   SilentNightSound#7430 (for internal knowdege so wrote the blendCorrection code)
//   HazrateGolabi#1364 (for being awesome, and improving the code)

// ##### EndCredits

#include "AGRemapCore/model/strategies/texEditors/texFilters/CoolGlowFilter.h"

#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

#include "AGRemapCore/model/files/TextureFile.h"

namespace AGRemapCore {

    void CoolGlowFilter::transform(TextureFile &texFile) {
        std::vector<std::uint8_t> pixels = texFile.getPixels();
        for (std::size_t i = 0; i + 3 < pixels.size(); i += 4) {
            const int red = pixels[i], green = pixels[i + 1], blue = pixels[i + 2];
            const int peak = std::max({red, green, blue});
            const bool bright = peak > brightPeak && blue > red;
            const bool darkBlue = peak > darkFloor && blue >= red + darkMargin && blue >= green + darkMargin;
            if (pixels[i + 3] <= glowAlpha || !(bright || darkBlue)) {
                continue;
            }

            pixels[i + 3] = 0;
            const double taper = std::clamp((gainTop - peak) / (gainTop - gainFull), 0.0, 1.0);
            const double scale = 1.0 + (gain - 1.0) * taper;
            for (std::size_t c = 0; c < 3; ++c) {
                pixels[i + c] = static_cast<std::uint8_t>(std::min(255.0, pixels[i + c] * scale + 0.5));
            }
        }
        const int width = texFile.getWidth();
        const int height = texFile.getHeight();
        texFile.setPixels(std::move(pixels), width, height);
    }
}
