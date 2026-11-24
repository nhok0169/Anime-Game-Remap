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

#include "AGRemapCore/model/iniresources/VGMergeGroupResource.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <utility>

#include "AGRemapCore/model/files/BinaryFile.h"
#include "AGRemapCore/model/files/BlendFile.h"
#include "AGRemapCore/model/files/IbFile.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/tools/StringTools.h"
#include "AGRemapCore/tools/files/FileService.h"
#include "AGRemapCore/view/BaseLogger.h"

namespace AGRemapCore {
    namespace {
        constexpr const char* BlendType = "blend";
        constexpr const char* PositionType = "position";
        constexpr const char* TexcoordType = "texcoord";
        constexpr const char* IbType = "buf";

        bool samePath(const std::string& a, const std::string& b) {
            std::error_code ec;
            std::filesystem::path pa = std::filesystem::absolute(FileService::strToPath(a), ec);
            std::filesystem::path pb = std::filesystem::absolute(FileService::strToPath(b), ec);
            return pa.lexically_normal() == pb.lexically_normal();
        }

        void writeBytes(const std::string& path, const ByteVec& bytes) {
            std::ofstream file(FileService::strToPath(path), std::ios::binary);
            if (!file) {
                throw std::runtime_error("could not write '" + path + "'");
            }
            file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        }
    }


    long long VGMergeGroupConfig::indexCountOf(const std::string& path) const {
        if (path.empty()) {
            return 0;
        }

        // The DECLARED width -- see ibBytesPerIndex.
        auto width = ibBytesPerIndex.find(path);
        const std::size_t bytes = (width == ibBytesPerIndex.end() || width->second == 0) ? 4 : width->second;
        const long long measured = static_cast<long long>(FileService::fileSize(path).value_or(0) / bytes);
        if (measured > 0) {
            return measured;
        }

        auto known = indexCounts.find(path);
        return (known == indexCounts.end()) ? 0 : known->second;
    }


    std::vector<VGMergeDraw> VGMergeGroupConfig::drawsOf(const VGMergeObject& object) const {
        std::vector<VGMergeDraw> draws;
        long long start = 0;
        for (const auto& [component, path] : object.members) {
            if (path.empty()) {
                continue;
            }

            const long long count = indexCountOf(path);
            if (count <= 0) {
                return {};
            }

            draws.push_back({component, path, count, start});
            start += count;
        }
        return draws;
    }


    void VGMergeGroupConfig::addMember(const std::string& component, const IniResource& resource) {
        if (resource.srcPath.empty()) {
            return;
        }

        if (resource.type == IbType) {
            const bool known = std::any_of(objects.begin(), objects.end(), [&resource](const VGMergeObject& object) {
                return samePath(object.srcPath, resource.srcPath); });
            if (!known) {
                VGMergeObject object;
                object.srcPath = resource.srcPath;
                object.members = {{component, resource.srcPath}};
                objects.push_back(std::move(object));
            }
            for (const auto& [key, value] : resource.keys) {
                if (ibBytesPerIndex.count(resource.srcPath) == 0 && StringTools::equalsIgnoreCase(StringTools::strip(key), IniKeywords::Format)
                        && StringTools::equalsIgnoreCase(StringTools::strip(value), IniKeywords::FormatR16UInt)) {
                    ibBytesPerIndex[resource.srcPath] = 2;
                }
            }
            return;
        }

        for (VGMergeComponentFiles& files : components) {
            if (files.spec.name != component) {
                continue;
            }
            std::string* path = resource.type == BlendType ? &files.blendPath : resource.type == PositionType ? &files.positionPath
                : resource.type == TexcoordType ? &files.texcoordPath : nullptr;
            if (path != nullptr && path->empty()) {
                *path = resource.srcPath;
            }
            return;
        }
    }


    long long VGMergeGroupConfig::vertexCount() const {
        long long total = 0;
        for (const VGMergeComponentFiles& files : components) {
            if (files.blendPath.empty()) {
                continue;
            }
            if (FileService::fileSize(files.blendPath).value_or(0) > 0) {
                BlendFile blendFile(files.blendPath);
                total += static_cast<long long>(VGComponentSplit::readBlend(blendFile).first.size());
            } else {
                total += files.vertexCount;
            }
        }
        return total;
    }


    bool fixVGMergeGroup(IniGroupedResource& group, const VGMergeGroupConfig& config, BaseLogger* logger) {
        IniFixResource* blend = nullptr;
        IniFixResource* position = nullptr;
        IniFixResource* texcoord = nullptr;
        std::vector<IniFixResource*> ibs;

        for (IniResource* member : group.memberResources()) {
            // only a member the fix writes: one a collect gathered as an input (no fixed path) is read, not written
            auto* fixResource = dynamic_cast<IniFixResource*>(member);
            if (fixResource == nullptr || fixResource->fixedPath.empty()) {
                continue;
            }
            if (member->type == BlendType) {
                blend = fixResource;
            } else if (member->type == PositionType) {
                position = fixResource;
            } else if (member->type == TexcoordType) {
                texcoord = fixResource;
            } else if (member->type == IbType) {
                ibs.push_back(fixResource);
            }
        }

        if (blend == nullptr) {
            throw std::invalid_argument("the group '" + group.name + "' has no Blend.buf member to merge into");
        }
        // a component with no Blend.buf in this state of the mod is merged without
        if (std::none_of(config.components.begin(), config.components.end(), [](const VGMergeComponentFiles& files) {
                return !files.blendPath.empty(); })) {
            throw std::invalid_argument("the group '" + group.name + "' was given no components to merge");
        }

        if (logger != nullptr) {
            std::string names;
            for (const VGMergeComponentFiles& component : config.components) {
                if (!component.blendPath.empty()) {
                    names += (names.empty() ? "" : ", ") + component.spec.name;
                }
            }
            logger->log("Merging the " + names + " buffers of "
                        + FileService::pathToStr(FileService::strToPath(blend->srcPath).filename()) + "...");
        }

        std::vector<VGComponentMerge::Component> components;
        components.reserve(config.components.size());
        for (const VGMergeComponentFiles& files : config.components) {
            if (files.blendPath.empty()) {
                continue;
            }
            VGComponentMerge::Component component;
            component.spec = files.spec;

            BlendFile blendFile(files.blendPath);
            auto [weights, indices] = VGComponentSplit::readBlend(blendFile);
            component.weights = std::move(weights);
            component.indices = std::move(indices);

            BinaryFile positionFile(files.positionPath);
            component.position = positionFile.read();

            // The pushes, from the positions as the mod wrote them -- see VGMergeComponentFiles::pushAway.
            std::vector<std::array<float, 3>> pushes;
            if (!files.pushAway.empty() && !component.weights.empty() && component.position.size() % component.weights.size() == 0) {
                const std::size_t stride = component.position.size() / component.weights.size();
                pushes.assign(component.weights.size(), {0.0f, 0.0f, 0.0f});
                for (std::size_t v = 0; v < component.weights.size() && stride >= 3 * sizeof(float); ++v) {
                    float pos[3];
                    std::memcpy(pos, component.position.data() + v * stride, sizeof(pos));
                    for (const VGPushAway& push : files.pushAway) {
                        const std::array<float, 3> moved = push.displacement(pos, component.weights[v], component.indices[v]);
                        for (std::size_t k = 0; k < 3; ++k) {
                            pushes[v][k] += moved[k];
                        }
                    }
                }
            }

            // Line by line -- see VGMergeComponentFiles::positionLineEdit.
            if (files.positionLineEdit && !component.weights.empty() && component.position.size() % component.weights.size() == 0) {
                const std::size_t stride = component.position.size() / component.weights.size();
                for (std::size_t i = 0; i < component.weights.size(); ++i) {
                    const auto from = component.position.begin() + static_cast<std::ptrdiff_t>(i * stride);
                    ByteVec edited = files.positionLineEdit(ByteVec(from, from + static_cast<std::ptrdiff_t>(stride)));
                    if (edited.size() != stride) {
                        throw std::invalid_argument("a position line edit of '" + files.positionPath + "' changed a line's size");
                    }
                    std::copy(edited.begin(), edited.end(), from);
                }
            }
            if (!pushes.empty()) {
                const std::size_t stride = component.position.size() / component.weights.size();
                for (std::size_t v = 0; v < pushes.size(); ++v) {
                    float pos[3];
                    std::memcpy(pos, component.position.data() + v * stride, sizeof(pos));
                    for (std::size_t k = 0; k < 3; ++k) {
                        pos[k] += pushes[v][k];
                    }
                    std::memcpy(component.position.data() + v * stride, pos, sizeof(pos));
                }
            }
            BinaryFile texcoordFile(files.texcoordPath);
            component.texcoord = texcoordFile.read();

            components.push_back(std::move(component));
        }

        VGComponentMerge merge(std::move(components), config.texcoordStride, config.texcoordPadFrom);

        // A group whose bones have nowhere to go writes a NEGATIVE index and the model kinks there,
        // which nothing downstream reports -- so say so here
        if (logger != nullptr && !merge.stats().unmapped.empty()) {
            std::string groups;
            for (const auto& entry : merge.stats().unmapped) {
                groups += (groups.empty() ? "" : ", ") + entry.first + " " + std::to_string(entry.second);
            }
            logger->log("WARNING: these vertex groups carry weight and have no remap, so they become negative bone"
                        " indices and the model will kink there: " + groups);
        }

        writeBytes(blend->fixedPath, merge.blend());
        if (position != nullptr) {
            writeBytes(position->fixedPath, merge.position());
        }
        if (texcoord != nullptr) {
            writeBytes(texcoord->fixedPath, merge.texcoord());
        }

        for (IniFixResource* ib : ibs) {
            const VGMergeObject* object = nullptr;
            for (const VGMergeObject& candidate : config.objects) {
                if (samePath(candidate.srcPath, ib->srcPath)) {
                    object = &candidate;
                    break;
                }
            }
            if (object == nullptr) {
                throw std::invalid_argument("'" + ib->srcPath + "' is not the index buffer of any object the merge was given");
            }

            std::vector<std::pair<std::string, VGComponentSplit::Triangles>> members;
            members.reserve(object->members.size());
            for (const auto& member : object->members) {
                // The DECLARED width -- see VGMergeGroupConfig::ibBytesPerIndex.
                auto widthIt = config.ibBytesPerIndex.find(member.second);
                IbFile ibFile(member.second, widthIt == config.ibBytesPerIndex.end() ? 4 : widthIt->second);
                members.emplace_back(member.first, VGComponentSplit::readIb(ibFile));
            }
            writeBytes(ib->fixedPath, VGComponentSplit::encodeIb(merge.mergeIbs(members)));
        }

        return true;
    }


    VGMergeGroupResource::VGMergeGroupResource(std::string name, std::unordered_map<std::string, std::unique_ptr<IniResource>> resources,
                                                VGMergeGroupConfig config, std::function<bool(IniGroupedResource&)> fixFunc, bool isBuilt):
        RemapIniGroupedResource(std::move(name), std::move(resources), std::move(fixFunc), isBuilt), config(std::move(config)) {}


    bool VGMergeGroupResource::_fix() {
        return fixVGMergeGroup(*this, config, logger.get());
    }
}
