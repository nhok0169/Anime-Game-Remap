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

#include "AGRemapCore/model/strategies/texEditors/texFilters/GuidedScaleFilter.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

#include "AGRemapCore/model/files/TextureFile.h"

namespace AGRemapCore {

    GuidedScaleFilter GuidedScaleFilter::byMaterial(const std::vector<std::array<double, 4>>& amounts) {
        if (amounts.size() != 16) {
            throw std::invalid_argument("a code map names 16 materials: expected an amount for each, got " + std::to_string(amounts.size()));
        }
        GuidedScaleFilter filter;
        filter.read = ChannelMapFilter::Read::ShaderCode;
        for (std::size_t code = 0; code < 256; ++code) {
            const std::size_t first = code & 15, second = code >> 4;
            filter.offsets.push_back(amounts[first]);
            filter.opaqueOffsets.push_back(amounts[second == 0 ? first : second]);
        }
        return filter;
    }


    void GuidedScaleFilter::transform(TextureFile &texFile) {
        if (guide.empty() || (factors.empty() && offsets.empty() && opaqueOffsets.empty())) {
            return;
        }
        const auto fits = [](const auto& table) { return table.empty() || table.size() == 256; };
        if (!fits(factors) || !fits(offsets) || !fits(opaqueOffsets) || channel < 0 || channel > 3) {
            throw std::invalid_argument("GuidedScaleFilter: 'factors', 'offsets' and 'opaqueOffsets' must hold 256 entries each and 'channel' be 0 to 3");
        }

        TextureFile guideTex(guide);
        guideTex.open();
        if (!guideTex.hasImage()) {
            return;
        }

        std::vector<std::uint8_t> values;
        if (read == ChannelMapFilter::Read::Raw) {
            const std::vector<std::uint8_t>& stored = guideTex.getPixels();
            values.resize(stored.size() / 4);
            for (std::size_t i = 0; i < values.size(); ++i) {
                values[i] = stored[i * 4 + channel];
            }
        } else {
            values = guideTex.shaderChannel(static_cast<std::size_t>(channel), read == ChannelMapFilter::Read::ShaderCode);
        }

        // where a texel's alpha is another texture's: that one's
        std::vector<std::uint8_t> alphas;
        int aw = 0, ah = 0;
        if (!opacity.empty() && !opaqueOffsets.empty()) {
            TextureFile opacityTex(opacity);
            opacityTex.open();
            if (opacityTex.hasImage()) {
                alphas = opacityTex.shaderChannel(3);
                aw = opacityTex.getWidth();
                ah = opacityTex.getHeight();
            }
        }
        const auto nearest = [](int at, int size, int other) { return std::min(other - 1, static_cast<int>((static_cast<long long>(at) * other) / size)); };

        // per guide value, each channel's 256 results -- built the first time that value is met
        const bool decode = linear && texFile.getGamma().has_value();
        std::vector<std::optional<std::array<std::array<std::uint8_t, 256>, 3>>> tables(256);
        const auto tableOf = [&](std::uint8_t v) -> const std::array<std::array<std::uint8_t, 256>, 3>& {
            if (!tables[v].has_value()) {
                std::array<std::array<std::uint8_t, 256>, 3> table{};
                for (int k = 0; k < 3; ++k) {
                    for (int b = 0; b < 256; ++b) {
                        const double in = decode ? std::pow(b / 255.0, 2.2) * 255.0 : b;
                        const double scaled = std::min(255.0, std::max(0.0, in * factors[v][k]));
                        const double out = decode ? std::pow(scaled / 255.0, 1.0 / 2.2) * 255.0 : scaled;
                        table[k][b] = static_cast<std::uint8_t>(std::floor(out + 0.5));
                    }
                }
                tables[v] = table;
            }
            return *tables[v];
        };

        const int w = texFile.getWidth();
        const int h = texFile.getHeight();
        const int gw = guideTex.getWidth();
        const int gh = guideTex.getHeight();
        std::vector<std::uint8_t> px = texFile.getPixels();
        for (int y = 0; y < h; ++y) {
            const int gy = nearest(y, h, gh);
            for (int x = 0; x < w; ++x) {
                const std::size_t i = (static_cast<std::size_t>(y) * w + x) * 4;
                const int gx = nearest(x, w, gw);
                const std::size_t g = static_cast<std::size_t>(gy) * gw + gx;
                if (i + 3 >= px.size() || g >= values.size()) {
                    continue;
                }

                const std::uint8_t v = values[g];
                const std::uint8_t alpha = alphas.empty() ? px[i + 3] : alphas[static_cast<std::size_t>(nearest(y, h, ah)) * aw + nearest(x, w, aw)];
                const auto& added = alpha >= 128 && !opaqueOffsets.empty() ? opaqueOffsets : offsets;
                if (!factors.empty() && (decode || factors[v] != std::array<double, 3>{1.0, 1.0, 1.0})) {
                    const auto& table = tableOf(v);
                    for (int k = 0; k < 3; ++k) {
                        px[i + k] = table[k][px[i + k]];
                    }
                }
                for (int k = 0; !added.empty() && k < 4; ++k) {
                    if (added[v][k] == 0) {
                        continue;
                    }
                    const bool encoded = k < 3 && texFile.getGamma().has_value();
                    const double shaderValue = encoded ? std::pow(px[i + k] / 255.0, 2.2) * 255.0 : px[i + k];
                    const double sum = std::min(255.0, std::max(0.0, shaderValue + added[v][k]));
                    px[i + k] = static_cast<std::uint8_t>(std::floor((encoded ? std::pow(sum / 255.0, 1.0 / 2.2) * 255.0 : sum) + 0.5));
                }
            }
        }

        texFile.setPixels(std::move(px), w, h);
    }
}
