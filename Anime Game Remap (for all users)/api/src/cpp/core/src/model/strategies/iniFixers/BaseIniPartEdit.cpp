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

#include "AGRemapCore/model/strategies/iniFixers/BaseIniPartEdit.h"

#include <set>
#include <string>
#include <tuple>

#include "AGRemapCore/model/strategies/iniFixers/GraphEditVariables.h"


namespace AGRemapCore {
    void BaseIniPartEdit::clear() {}

    bool BaseIniPartEdit::whenOpen() const {
        if (onlyWhen.empty()) {
            return true;
        }
        if (runVariables == nullptr) {
            return false;
        }
        if (const bool* flag = runVariables->find<bool>(onlyWhen)) {
            return *flag;
        }
        using Objs = std::set<std::pair<std::string, std::string>>;
        if (const Objs* objs = runVariables->find<Objs>(onlyWhen)) {
            return onlyWhenKey.has_value() && objs->count(*onlyWhenKey) > 0;
        }
        using GroupObjs = std::set<std::tuple<long long, std::string, std::string>>;
        if (const GroupObjs* objs = runVariables->find<GroupObjs>(onlyWhen)) {
            if (!onlyWhenKey.has_value()) {
                return false;
            }
            for (const auto& [group, component, obj] : *objs) {
                if (component == onlyWhenKey->first && obj == onlyWhenKey->second) {
                    return true;
                }
            }
        }
        return false;
    }
}
