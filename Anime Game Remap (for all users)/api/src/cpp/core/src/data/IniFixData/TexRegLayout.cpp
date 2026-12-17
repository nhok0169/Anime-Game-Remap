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


#include "AGRemapCore/data/IniFixData/TexRegLayout.h"

#include <algorithm>
#include <functional>

#include "AGRemapCore/data/IniFixData/RegValChecks.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollect.h"
#include "AGRemapCore/tools/StringTools.h"


namespace AGRemapCore {
    namespace {
        // Mutually exclusive by construction -- see TexRegLayout::byName. Precedence: normal map,
        // then light map, then diffuse.
        bool normalMapNamed(const std::string& val) {
            return RegValChecks::isNormalMap(val);
        }

        bool lightMapNamed(const std::string& val) {
            return RegValChecks::isLightMap(val) && !RegValChecks::isNormalMap(val);
        }

        bool diffuseNamed(const std::string& val) {
            return RegValChecks::isDiffuse(val) && !RegValChecks::isLightMap(val)
                    && !RegValChecks::isNormalMap(val);
        }
    }


    const std::string& TexRegLayout::Roles::of(const std::string& role) const {
        static const std::string none;
        return role == NormalMap ? normalMap : role == Diffuse ? diffuse : role == LightMap ? lightMap : none;
    }


    std::optional<std::string> TexRegLayout::roleOf(const std::string& resource) {
        if (normalMapNamed(resource)) {
            return NormalMap;
        }
        if (lightMapNamed(resource)) {
            return LightMap;
        }
        if (diffuseNamed(resource)) {
            return Diffuse;
        }
        return std::nullopt;
    }


    TexRegLayout::Reading TexRegLayout::read(const std::vector<std::pair<std::string, std::string>>& given, bool normalMapByDefault,
                                             bool unreadSaysNothing) {
        // each register as 3DMigoto reads it: stripped and without regard to case
        std::vector<std::pair<std::string, std::string>> bindings;
        for (const auto& [reg, resource] : given) {
            bindings.emplace_back(StringTools::toLower(std::string(StringTools::strip(reg))), resource);
        }
        const Roles normal = fixLibraryRoles(true), plain = fixLibraryRoles(false);
        // a role named at the register one layout puts it at and the other does not says that layout
        const auto names = [&](const Roles& here, const Roles& there) {
            return std::any_of(bindings.begin(), bindings.end(), [&](const auto& binding) {
                const std::optional<std::string> role = roleOf(binding.second);
                return role.has_value() && here.of(*role) == binding.first && there.of(*role) != binding.first;
            });
        };
        // and so does a register only the normal-map layout has -- unless, with 'unreadSaysNothing', what it binds is named
        // as a texture neither layout reads (an older GIMI export's metal map or shadow ramp)
        const auto onlyNormal = std::any_of(bindings.begin(), bindings.end(), [&](const auto& binding) {
            const std::string& reg = binding.first;
            return (reg == normal.normalMap || reg == normal.diffuse || reg == normal.lightMap)
                && reg != plain.diffuse && reg != plain.lightMap
                && (!unreadSaysNothing || (!RegValChecks::isMetalMap(binding.second) && !RegValChecks::isShadow(binding.second)));
        });

        Reading reading;
        reading.normalMap = onlyNormal || names(normal, plain) ? true : names(plain, normal) ? false : normalMapByDefault;
        reading.roles = reading.normalMap ? normal : plain;
        for (const auto& binding : bindings) {
            reading.regs.push_back(binding.first);
        }

        std::vector<std::string> roles;
        for (const auto& binding : bindings) {
            const std::optional<std::string> role = roleOf(binding.second);
            if (!role.has_value() || std::find(roles.begin(), roles.end(), *role) != roles.end()) {
                return reading;
            }
            roles.push_back(*role);
        }
        reading.named = !roles.empty();
        return reading;
    }


    const std::vector<std::string>& TexRegLayout::registers() {
        static const std::vector<std::string> regs = [] {
            const Roles roles = fixLibraryRoles(true);
            return std::vector<std::string>{roles.normalMap, roles.diffuse, roles.lightMap};
        }();
        return regs;
    }


    const std::string& TexRegLayout::plainFree() {
        static const std::string reg = [] {
            const Roles plain = fixLibraryRoles(false);
            for (const std::string& candidate : registers()) {
                if (candidate != plain.diffuse && candidate != plain.lightMap) {
                    return candidate;
                }
            }
            return std::string();
        }();
        return reg;
    }


    TexRegLayout::Shift TexRegLayout::shift(const Roles& from, const Roles& to) {
        Shift result;
        for (const std::string& role : {Diffuse, LightMap, NormalMap}) {
            const std::string& fromReg = from.of(role);
            const std::string& toReg = to.of(role);
            if (fromReg.empty()) {
                continue;
            }
            if (toReg.empty()) {
                result.removed.push_back(fromReg);
            } else if (fromReg != toReg) {
                result.moves.emplace_back(fromReg, toReg);
            }
        }
        return result;
    }


    TexRegLayout::Roles TexRegLayout::fixLibraryRoles(bool normalMap) {
        // ORFix's CommandListReference, and NNFix's ReferenceNoNormal below it.
        if (normalMap) {
            return Roles{"ps-t0", "ps-t1", "ps-t2"};
        }

        return Roles{"", "ps-t0", "ps-t1"};
    }


    std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>> TexRegLayout::byName(
            const Roles& roles, const std::vector<std::string>& fromRegs) {
        using Remapped = RemappedKeyData<std::string, std::string>;

        std::vector<std::pair<std::string, std::function<bool(const std::string&)>>> destinations;
        if (!roles.normalMap.empty()) {
            destinations.emplace_back(roles.normalMap, &normalMapNamed);
        }
        if (!roles.diffuse.empty()) {
            destinations.emplace_back(roles.diffuse, &diffuseNamed);
        }
        if (!roles.lightMap.empty()) {
            destinations.emplace_back(roles.lightMap, &lightMapNamed);
        }

        // One rule per register a mod may have bound, each listing every role's destination:
        // IfContentPart::remapKeys consults the rules once per ORIGINAL key in a single pass, so a
        // rotation cannot re-read its own output (the property GIMIClassicFixer's faceSwap step's two-way swap
        // relies on as well).
        std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>> remaps;
        remaps.reserve(fromRegs.size());

        for (const std::string& from : fromRegs) {
            RemapList<std::string, std::string> targets;
            for (const auto& destination : destinations) {
                const auto check = destination.second;
                targets.push_back(Remapped(destination.first, Remapped::CheckPredicate(
                    [check](const std::string&, const std::string& val) { return check(val); })));
            }

            // keep: a register bound to something that names no role at all stays put
            remaps.emplace_back(from, RegRemap<>::KeyRemapValue(
                KeyRemapData<std::string, std::string>(std::move(targets), true)));
        }

        return remaps;
    }


    std::vector<std::pair<std::string, std::optional<RegRemove<>::RemoveKeyCheck>>> TexRegLayout::removeNormalMap(
            const std::vector<std::string>& fromRegs) {
        std::vector<std::pair<std::string, std::optional<RegRemove<>::RemoveKeyCheck>>> keys;
        keys.reserve(fromRegs.size());

        for (const std::string& reg : fromRegs) {
            keys.emplace_back(reg, RegRemove<>::RemoveKeyCheck(
                [](long long, const std::string& val) { return normalMapNamed(val); }));
        }

        return keys;
    }

    TexRegLayout::Reading TexRegLayout::readRows(const std::vector<GraphCollectRow<>>& rows, const std::pair<std::string, std::string>& obj,
                                                 const std::vector<std::string>& regs, bool normalMapByDefault,
                                                 const std::unordered_map<std::string, std::string>& placedRoles,
                                                 const std::optional<std::pair<std::string, std::string>>& donor,
                                                 std::optional<bool> donorNormalMapByDefault, bool unreadSaysNothing) {
        // the first binding at each register of the object's own, and of what was placed on it (as its role)
        std::vector<std::pair<std::string, std::string>> own, placed;
        for (const std::string& reg : regs) {
            bool ownFound = false, placedFound = false;
            for (const GraphCollectRow<>* row : GraphCollect<>::rowsOf(rows, obj, reg)) {
                const std::string value(StringTools::strip(row->value));
                const auto role = placedRoles.find(value);
                if (role == placedRoles.end() && !ownFound) {
                    own.emplace_back(reg, IniNamingTools::boundResource(value));
                    ownFound = true;
                } else if (role != placedRoles.end() && !role->second.empty() && !placedFound) {
                    placed.emplace_back(reg, role->second);
                    placedFound = true;
                }
            }
        }

        Reading reading = read(own.empty() ? placed : own, normalMapByDefault, unreadSaysNothing);
        if (own.empty() && !placed.empty()) {
            // a placed binding is the fix's: it says the layout, and nothing of names to believe
            reading.named = false;
        }

        // a section calling NNFix itself and no ORFix is plain: NNFix reads only ps-t0 and ps-t1
        const std::vector<const GraphCollectRow<>*> runs = GraphCollect<>::rowsOf(rows, obj, IniKeywords::Run);
        const auto calls = [&runs](const std::string& path) {
            return std::any_of(runs.begin(), runs.end(), [&path](const GraphCollectRow<>* r) {
                return StringTools::equalsIgnoreCase(StringTools::strip(r->value), path); });
        };
        if (reading.normalMap && calls(IniKeywords::NNFixPath) && !calls(IniKeywords::ORFixPath)) {
            reading.normalMap = false;
            reading.roles = fixLibraryRoles(false);
        }

        // binding none, it draws with its donor's set
        if (reading.regs.empty() && donor.has_value()) {
            return readRows(rows, *donor, regs, donorNormalMapByDefault.value_or(normalMapByDefault), placedRoles, std::nullopt,
                            std::nullopt, unreadSaysNothing);
        }
        return reading;
    }

    bool TexRegLayout::Reading::bindsRole(const std::string& role, const std::string& key, const std::string& value) const {
        const std::string reg = StringTools::toLower(std::string(StringTools::strip(key)));
        if (named) {
            return std::find(regs.begin(), regs.end(), reg) != regs.end()
                && roleOf(IniNamingTools::boundResource(std::string(StringTools::strip(value)))) == role;
        }
        const std::string& at = roles.of(role);
        return !at.empty() && reg == at;
    }
}
