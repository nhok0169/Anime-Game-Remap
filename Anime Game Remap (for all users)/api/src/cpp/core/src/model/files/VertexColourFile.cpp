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

#include "AGRemapCore/model/files/VertexColourFile.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>

#include "AGRemapCore/tools/files/FileService.h"

namespace AGRemapCore {
    std::vector<std::size_t> VertexColourFile::verticesOf(const std::vector<long long>& indices, const std::vector<std::pair<long long, long long>>& ranges) {
        std::vector<std::size_t> vertices;
        const long long size = static_cast<long long>(indices.size());
        for (const auto& [count, first] : ranges) {
            for (long long i = std::max(0LL, first); i < std::min(size, first + count); ++i) {
                if (indices[static_cast<std::size_t>(i)] >= 0) {
                    vertices.push_back(static_cast<std::size_t>(indices[static_cast<std::size_t>(i)]));
                }
            }
        }
        std::sort(vertices.begin(), vertices.end());
        vertices.erase(std::unique(vertices.begin(), vertices.end()), vertices.end());
        return vertices;
    }


    VertexColourFile::Channels VertexColourFile::constantChannels(const std::vector<std::uint8_t>& bytes, const std::vector<std::size_t>& vertices) {
        Channels result;
        std::array<bool, 4> differs{};
        for (std::size_t v : vertices) {
            if ((v + 1) * Stride > bytes.size()) {
                continue;
            }
            for (std::size_t ch = 0; ch < 4; ++ch) {
                const std::uint8_t value = bytes[v * Stride + ch];
                if (!result[ch].has_value() && !differs[ch]) {
                    result[ch] = value;
                } else if (result[ch].has_value() && *result[ch] != value) {
                    result[ch] = std::nullopt;
                    differs[ch] = true;
                }
            }
        }
        return result;
    }


    VertexColourFile::Channels VertexColourFile::commonChannels(const std::vector<std::uint8_t>& bytes, const std::vector<std::size_t>& vertices) {
        Channels result;
        std::array<std::array<std::size_t, 256>, 4> counts{};
        bool any = false;
        for (std::size_t v : vertices) {
            if ((v + 1) * Stride > bytes.size()) {
                continue;
            }
            any = true;
            for (std::size_t ch = 0; ch < 4; ++ch) {
                ++counts[ch][bytes[v * Stride + ch]];
            }
        }
        if (!any) {
            return result;
        }
        for (std::size_t ch = 0; ch < 4; ++ch) {
            result[ch] = static_cast<std::uint8_t>(std::distance(counts[ch].begin(), std::max_element(counts[ch].begin(), counts[ch].end())));
        }
        return result;
    }


    VertexColourFile::Channels VertexColourFile::agreed(const Channels& held, const Channels& common) {
        Channels result;
        for (std::size_t ch = 0; ch < 4; ++ch) {
            if (held[ch].has_value() && common[ch].has_value() && *held[ch] == *common[ch]) {
                result[ch] = held[ch];
            }
        }
        return result;
    }


    std::optional<std::vector<std::uint8_t>> VertexColourFile::overwritten(const std::vector<std::uint8_t>& bytes, const std::vector<Overwrite>& overwrites) {
        std::vector<std::uint8_t> result = bytes;
        bool changed = false;
        for (const Overwrite& overwrite : overwrites) {
            for (std::size_t v : overwrite.vertices) {
                if ((v + 1) * Stride > result.size()) {
                    continue;
                }
                for (std::size_t ch = 0; ch < 4; ++ch) {
                    if (overwrite.values[ch].has_value() && result[v * Stride + ch] != *overwrite.values[ch]) {
                        result[v * Stride + ch] = *overwrite.values[ch];
                        changed = true;
                    }
                }
            }
        }
        if (!changed) {
            return std::nullopt;
        }
        return result;
    }


    std::optional<std::vector<std::uint8_t>> VertexColourFile::readBytes(const std::string& path) {
        std::error_code error;
        if (path.empty() || !std::filesystem::is_regular_file(FileService::strToPath(path), error)) {
            return std::nullopt;
        }
        std::ifstream file(FileService::strToPath(path), std::ios::binary);
        if (!file) {
            return std::nullopt;
        }
        return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    }
}
