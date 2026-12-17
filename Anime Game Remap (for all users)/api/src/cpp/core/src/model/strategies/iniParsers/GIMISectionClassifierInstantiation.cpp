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

#include "AGRemapCore/model/strategies/iniParsers/GIMISectionClassifier.h"

#include <algorithm>
#include <string>
#include <vector>

#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollect.h"
#include "AGRemapCore/tools/StringTools.h"

namespace AGRemapCore {
    // Defined here rather than in GIMISectionClassifier.tpp: it needs the whole IniFile, which the header only declares
    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    bool GIMISectionClassifier<K, V, KeyHash, KeyEqual>::bindsBuffer(IniFile& ini, const std::string& obj, const K& reg) const {
        for (const auto& [name, section] : ini.getIfTemplates()) {
            const std::optional<std::string> hash = section == nullptr ? std::nullopt : section->firstVal(IniKeywords::Hash);
            if (!hash.has_value()) {
                continue;
            }
            const std::optional<ModObj> found = hashOnlyModObj(StringTools::toLower(std::string(StringTools::strip(*hash))));
            if (found.has_value() && found->second == obj) {
                auto graph = ini.sectionGraph(name);
                if (!GraphCollect<>::rowsOf(graph, reg).empty()) {
                    return true;
                }
            }
        }
        return false;
    }

    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    bool GIMISectionClassifier<K, V, KeyHash, KeyEqual>::bindsPosition(IniFile& ini) const {
        return bindsBuffer(ini, "position", IniKeywords::Vb0);
    }

    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    bool GIMISectionClassifier<K, V, KeyHash, KeyEqual>::linkedBindsPosition(IniFile& ini) const {
        const std::vector<IniFile*> linked = ini.linkedInis();
        return std::any_of(linked.begin(), linked.end(), [this](IniFile* file) { return bindsPosition(*file); });
    }

    // The instantiations every other translation unit is told about by the `extern template`
    //   lines at the bottom of GIMISectionClassifier.h.
    template class GIMISectionClassifier<std::string, std::string>;
}
