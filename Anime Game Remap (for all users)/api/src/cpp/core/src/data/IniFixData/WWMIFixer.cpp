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

#include "AGRemapCore/data/IniFixData/WWMIFixer.h"

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/constants/WWMINames.h"
#include "AGRemapCore/model/strategies/ModType.h"


namespace AGRemapCore {
    std::string WWMIFixer::passGuard(const ModType& modType, const std::string& slot, const std::string& kind,
                                     const std::optional<Version>& version, bool off) {
        std::vector<std::string> tags;
        for (const std::string& pass : modType.getDrawPassNames(slot, kind, version)) {
            for (const std::string& tag : modType.getDrawPassTags(slot, pass, version)) {
                if (std::find(tags.begin(), tags.end(), tag) == tags.end()) {
                    tags.push_back(tag);
                }
            }
        }

        std::string result;
        for (const std::string& tag : tags) {
            if (!result.empty()) {
                result += off ? " && " : " || ";
            }
            result += (off ? "vs != " : "vs == ") + tag;
        }
        return result;
    }


    std::vector<std::pair<std::string, std::string>> WWMIFixer::passOverrides(const ModType& modType, const std::optional<Version>& version) {
        std::vector<std::pair<std::string, std::string>> result;
        const std::size_t slots = modType.getComponentCount(WWMINames::SlotPrefix, version);
        for (const std::string kind : {"main", "other"}) {
            for (std::size_t n = 0; n < slots; ++n) {
                const std::string slot = WWMINames::SlotPrefix + std::to_string(n);
                for (const std::string& pass : modType.getDrawPassNames(slot, kind, version)) {
                    const std::vector<std::string> shaders = modType.getDrawPassShaders(slot, pass, version);
                    const std::vector<std::string> tags = modType.getDrawPassTags(slot, pass, version);
                    for (std::size_t i = 0; i < shaders.size() && i < tags.size(); ++i) {
                        auto found = std::find_if(result.begin(), result.end(), [&](const auto& entry) { return entry.first == shaders[i]; });
                        if (found == result.end()) {
                            result.emplace_back(shaders[i], tags[i]);
                        } else {
                            found->second = tags[i];
                        }
                    }
                }
            }
        }
        return result;
    }


    std::vector<WWMIFixer::RegRemoval> WWMIFixer::removedLines() {
        // a source past 256 bones: the three overrides point the draw at WWMI's blend remap of the SOURCE
        std::vector<RegRemoval> lines = {{IniKeywords::WWMIBlendBufferOverride, IniKeywords::Ref},
                                         {IniKeywords::WWMIMergedSkeletonOverride, IniKeywords::Ref},
                                         {IniKeywords::WWMIExtraMergedSkeletonOverride, IniKeywords::Ref}};

        // the mod's own merge list and merged-skeleton bindings, which the fix's merged skeleton replaces
        const std::vector<RegRemoval> skeleton = {{IniKeywords::Run, WWMINames::MergeSkeletonList},
                                                  {IniKeywords::CheckTextureOverride, IniKeywords::WWMIExtraBoneDataCb},
                                                  {IniKeywords::CheckTextureOverride, IniKeywords::WWMIBoneDataCb},
                                                  {IniKeywords::WWMIExtraBoneDataCb, IniKeywords::WWMIExtraMergedSkeleton},
                                                  {IniKeywords::WWMIBoneDataCb, IniKeywords::WWMIMergedSkeleton},
                                                  {IniKeywords::WWMIExtraBoneDataCb, IniKeywords::WWMIMergedSkeleton}};
        lines.insert(lines.end(), skeleton.begin(), skeleton.end());
        return lines;
    }


    int WWMIFixer::mergedSkeletonSlotsFor(long long bones) {
        const long long step = WWMINames::MergedSkeletonStep;
        return static_cast<int>(std::max(1LL, (3 * bones + step - 1) / step) * step);
    }
}
