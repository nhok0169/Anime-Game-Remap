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

#include "AGRemapCore/model/iniresources/IbSplitGroupResource.h"

#include <filesystem>
#include <memory>
#include <stdexcept>
#include <utility>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/model/buffers/BufElementType.h"
#include "AGRemapCore/model/buffers/DrawUVCoverage.h"
#include "AGRemapCore/model/buffers/VGComponentSplit.h"
#include "AGRemapCore/model/files/BinaryFile.h"
#include "AGRemapCore/model/files/BlendFile.h"
#include "AGRemapCore/model/files/IbFile.h"
#include "AGRemapCore/model/files/TexcoordFile.h"
#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/files/VbFile.h"
#include "AGRemapCore/tools/StringTools.h"
#include "AGRemapCore/tools/files/FileService.h"


namespace AGRemapCore {

    namespace {
        // the first member of 'type' among 'members', or nullptr
        IniResource* memberOf(const std::vector<IniResource*>& members, const std::string& type) {
            for (IniResource* member : members) {
                if (member != nullptr && member->type == type) {
                    return member;
                }
            }
            return nullptr;
        }

        bool readable(const std::string& path) {
            std::error_code error;
            return !path.empty() && std::filesystem::is_regular_file(FileService::strToPath(path), error);
        }
    }


    IbSplitGroupResource::IbSplitGroupResource(std::string name, IbSplitConfig config, bool isBuilt):
        RemapIniGroupedResource(std::move(name), std::unordered_map<std::string, std::unique_ptr<IniResource>>{}, nullptr, isBuilt),
        config(std::move(config)) {}


    std::optional<std::pair<std::size_t, std::size_t>> IbSplitGroupResource::split(const std::vector<IniResource*>& members, const IbSplitConfig& config) {
        // the index buffer: the member the fix writes, neither input
        IniFixResource* source = nullptr;
        for (IniResource* member : members) {
            auto* fixed = dynamic_cast<IniFixResource*>(member);
            if (fixed != nullptr && !fixed->fixedPath.empty() && member->type != config.texcoordType && member->type != config.textureType
                && member->type != config.blendType) {
                source = fixed;
                break;
            }
        }
        const IniResource* texcoord = memberOf(members, config.texcoordType);
        const IniResource* texture = memberOf(members, config.textureType);
        if (source == nullptr || !readable(source->srcPath)) {
            return std::nullopt;
        }

        IbFile ibFile(source->srcPath, IbFile::bytesPerIndexOf(source->keys));
        const VGComponentSplit::Triangles triangles = VGComponentSplit::readIb(ibFile);

        // by vertex groups: whether each vertex is weighted to one of them
        const bool byGroups = !config.groups.empty();
        std::vector<bool> weighted;
        if (const IniResource* blend = memberOf(members, config.blendType); byGroups && blend != nullptr && readable(blend->srcPath)) {
            BlendFile blendFile(blend->srcPath);
            const auto [weights, indices] = VGComponentSplit::readBlend(blendFile);
            for (std::size_t i = 0; i < weights.size(); ++i) {
                double weight = 0.0;
                for (std::size_t slot = 0; slot < weights[i].size(); ++slot) {
                    weight += config.groups.count(indices[i][slot]) ? weights[i][slot] : 0.0;
                }
                weighted.push_back(weight > config.minWeight);
            }
        }

        // by a texture: each vertex's UV, and the texture's channel: none when either cannot be read, which leaves every triangle to the rest
        std::vector<double> us, vs;
        TextureFile textureFile(texture == nullptr ? std::string() : texture->srcPath);
        if (!byGroups && texcoord != nullptr && texture != nullptr && readable(texcoord->srcPath) && readable(texture->srcPath)) {
            std::vector<std::unique_ptr<BufElementType>> layout;
            for (const auto& [semantic, format] : config.texcoordLayout) {
                layout.push_back(std::make_unique<BufElementType>(semantic, format, VbFile::parseFormatName(format)));
            }
            TexcoordFile uvs(texcoord->srcPath, std::move(layout), config.uvElement);
            us = uvs.column(config.uvElement, 0);
            vs = uvs.column(config.uvElement, 1);
            textureFile.open();
        }
        const bool tested = !us.empty() && textureFile.hasImage() && textureFile.getWidth() > 0 && textureFile.getHeight() > 0
                            && config.channel >= 0 && config.channel <= 3;
        const std::vector<std::uint8_t> channel = tested ? textureFile.shaderChannel(static_cast<std::size_t>(config.channel), true)
                                                         : std::vector<std::uint8_t>{};

        std::size_t taken = 0;
        std::vector<bool> takenAt;
        for (const auto& triangle : triangles) {
            if (byGroups) {
                bool reads = true, any = false;
                for (unsigned long long corner : triangle) {
                    reads = reads && corner < weighted.size();
                    any = any || (corner < weighted.size() && weighted[static_cast<std::size_t>(corner)]);
                }
                taken += reads && any ? 1 : 0;
                takenAt.push_back(reads && any);
                continue;
            }
            bool takes = tested;
            double u = 0.0, v = 0.0;
            for (unsigned long long corner : triangle) {
                if (!takes || corner >= us.size() || corner >= vs.size()) {
                    takes = false;
                    break;
                }
                u += us[static_cast<std::size_t>(corner)] / 3.0;
                v += vs[static_cast<std::size_t>(corner)] / 3.0;
            }
            if (takes) {
                const auto [x, y] = DrawUVCoverage::texelOf(u, v, textureFile.getWidth(), textureFile.getHeight());
                const std::uint8_t value = channel[static_cast<std::size_t>(y * textureFile.getWidth() + x)];
                takes = false;
                for (const auto& [low, high] : config.ranges) {
                    takes = takes || (value >= low && value <= high);
                }
            }
            taken += takes ? 1 : 0;
            takenAt.push_back(takes);
        }

        // every triangle in its place, one this half does not draw degenerate: the source's draw ranges hold for the half
        VGComponentSplit::Triangles written;
        written.reserve(triangles.size());
        for (std::size_t i = 0; i < triangles.size(); ++i) {
            const auto& triangle = triangles[i];
            written.push_back(takenAt[i] == config.taken ? triangle : std::array<unsigned long long, 3>{triangle[0], triangle[0], triangle[0]});
        }
        BinaryFile::write(source->fixedPath, VGComponentSplit::encodeIb(written));
        return std::make_pair(taken, triangles.size() - taken);
    }


    bool IbSplitGroupResource::_fix() {
        return split(memberResources(), config).has_value();
    }
}
