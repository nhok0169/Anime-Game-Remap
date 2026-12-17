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

#include "AGRemapCore/model/strategies/iniParsers/WWMISectionClassifier.h"

#include <algorithm>
#include <set>

#include "AGRemapCore/constants/IniGraphModObjKeywords.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/constants/WWMINames.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/assets/Hashes.h"
#include "AGRemapCore/model/assets/Indices.h"
#include "AGRemapCore/model/strategies/ModType.h"
#include "AGRemapCore/tools/StringTools.h"


namespace AGRemapCore {

    namespace {
        // every hash type and value of one character, over her rows of every version
        std::vector<std::pair<std::string, std::string>> hashRowsOf(const ModType& modType) {
            std::vector<std::pair<std::string, std::string>> rows;
            if (modType.hashes == nullptr) {
                return rows;
            }

            const std::string name = modType.name;
            modType.hashes->getRepo().forEachEntry([&](const std::vector<std::string>& nonVersionVals, const Version&, const std::string& value) {
                if (nonVersionVals.size() >= 2 && nonVersionVals[0] == name) {
                    rows.emplace_back(nonVersionVals[1], value);
                }
            });
            return rows;
        }
    }


    const std::vector<std::pair<std::string, std::string>>& WWMISectionClassifier::hashOnlyObjects() {
        static const std::vector<std::pair<std::string, std::string>> objects{
            {"cb4", "boneData"}, {"shapekey_offsets", "shapekeyOffsets"}, {"shapekey_scale", "shapekeyScale"}};
        return objects;
    }


    const WWMISectionClassifier::ModObj& WWMISectionClassifier::watchObj() {
        static const ModObj watch{"", "watch"};
        return watch;
    }


    std::vector<std::pair<std::string, std::string>> WWMISectionClassifier::defaultHashOnly(const ModType& modType) {
        std::vector<std::pair<std::string, std::string>> result = hashOnlyObjects();
        std::set<std::string> meshes;
        for (const auto& row : hashRowsOf(modType)) {
            const std::string root = Hashes::generationOf(row.first).first;
            if (StringTools::endsWith(root, "Mesh")) {
                meshes.insert(root);
            }
        }
        for (const std::string& mesh : meshes) {
            result.emplace_back(mesh, mesh);
        }
        return result;
    }


    std::vector<std::string> WWMISectionClassifier::defaultRoles(const ModType& modType, const std::optional<Version>& version) {
        std::vector<std::string> roles;
        for (const auto& kind : modType.getTextureKinds(version)) {
            roles.push_back(kind.first);
        }
        return roles;
    }


    std::vector<std::string> WWMISectionClassifier::defaultRemapNames(const ModType& modType) {
        std::vector<std::string> targets;
        for (const std::string& name : modType.getModsToFix()) {
            if (name != modType.name) {
                targets.push_back(name);
            }
        }
        std::sort(targets.begin(), targets.end());

        std::vector<std::string> names{modType.name};
        names.insert(names.end(), targets.begin(), targets.end());
        return names;
    }


    WWMISectionClassifier::Setup WWMISectionClassifier::setupOf(const ModType& modType, const std::vector<std::string>& components,
                                                               const std::vector<std::string>& roles,
                                                               const std::vector<std::pair<std::string, std::string>>& hashOnly) {
        Setup setup;
        const std::unordered_set<std::string> roleSet(roles.begin(), roles.end());

        std::vector<ModObj> textures;
        std::set<std::string> seenTypes;
        for (const auto& row : hashRowsOf(modType)) {
            if (row.first == IniKeywords::Vb0) {
                setup.vb0s.insert(StringTools::toLower(StringTools::strip(row.second)));
            }

            const std::string root = Hashes::generationOf(row.first).first;
            if (roleSet.count(root) == 0 || !seenTypes.insert(row.first).second) {
                continue;
            }

            ModObj texture{IniGraphModObjKeywords::Texture, root};
            setup.hashKeyOnlyToModObj[row.first] = texture;
            if (std::find(textures.begin(), textures.end(), texture) == textures.end()) {
                textures.push_back(texture);
            }
        }
        std::sort(textures.begin(), textures.end());

        for (const auto& entry : hashOnly) {
            setup.hashKeyOnlyToModObj[entry.first] = {"", entry.second};
        }

        IndexModObjs byIndex;
        for (const std::string& component : components) {
            byIndex[{"", component}] = {"", component};
        }
        setup.indexKeyToModObj[IniKeywords::Vb0] = std::move(byIndex);

        const auto add = [&setup](const ModObj& obj) {
            if (std::find(setup.objects.begin(), setup.objects.end(), obj) == setup.objects.end()) {
                setup.objects.push_back(obj);
            }
        };
        for (const std::string& component : components) {
            add({"", component});
        }
        for (const auto& entry : hashOnly) {
            add({"", entry.second});
        }
        for (const ModObj& texture : textures) {
            add(texture);
        }
        add({IniGraphModObjKeywords::Texture, ""});
        add(watchObj());
        return setup;
    }


    WWMISectionClassifier::WWMISectionClassifier(ModType& modType, std::optional<Version> version, const std::vector<std::string>& components,
                                                 const std::vector<std::string>& roles,
                                                 const std::vector<std::pair<std::string, std::string>>& hashOnly,
                                                 std::vector<std::string> remapNames):
        Base({}, modType.hashes.get(), {}, modType.indices.get(), std::move(version)), remapNames(std::move(remapNames)) {

        Setup setup = setupOf(modType, components, roles, hashOnly);
        hashKeyOnlyToModObj = std::move(setup.hashKeyOnlyToModObj);
        indexKeyToModObj = std::move(setup.indexKeyToModObj);
        vb0s = std::move(setup.vb0s);
        objects = std::move(setup.objects);
        setHashNonVersionVals({modType.name, std::nullopt});
        setIndexNonVersionVals({modType.name, std::nullopt, std::nullopt});
    }


    std::unique_ptr<WWMISectionClassifier> WWMISectionClassifier::buildDefaultClassifier(ModType& modType, std::optional<Version> version,
                                                                                       std::optional<std::vector<std::string>> roles) {
        std::vector<std::string> components;
        const std::size_t slots = modType.getComponentCount(WWMINames::SlotPrefix, version);
        for (std::size_t n = 0; n < slots; ++n) {
            components.push_back(WWMINames::SlotPrefix + std::to_string(n));
        }

        std::vector<std::string> classifiedRoles = roles.has_value() ? std::move(*roles) : defaultRoles(modType, version);
        return std::make_unique<WWMISectionClassifier>(modType, std::move(version), components, classifiedRoles,
                                                       defaultHashOnly(modType), defaultRemapNames(modType));
    }


    std::vector<WWMISectionClassifier::ModObj> WWMISectionClassifier::classifyPart(const std::string& sectionName, Section* section,
                                                                                  const ContentPart* part, const Colouring* kvps) const {
        return classifyPart(*this, vb0s, remapNames, sectionName, section, part, kvps);
    }


    std::vector<WWMISectionClassifier::ModObj> WWMISectionClassifier::classifyPart(const Base& classifier, const std::unordered_set<std::string>& vb0s,
                                                                                  const std::vector<std::string>& remapNames, const std::string& sectionName,
                                                                                  Section* section, const ContentPart* part, const Colouring* kvps) {
        if (kvps == nullptr) {
            return {};
        }

        const std::vector<std::string> hashes = part == nullptr ? std::vector<std::string>{} : part->getVals(IniKeywords::Hash);
        const bool noIndex = section == nullptr || !section->firstVal(IniKeywords::MatchFirstIndex).has_value();
        const bool remapped = IniNamingTools::looksRemapped(sectionName, remapNames);

        // her vb0 with no draw range: a section watching the character, not drawing a component
        if (!hashes.empty() && vb0s.count(StringTools::toLower(StringTools::strip(hashes.front()))) > 0 && noIndex && !remapped) {
            return {watchObj()};
        }

        std::vector<ModObj> found = classifier.classify(sectionName, section, *kvps);

        // a texture override of a hash her tables do not know
        if (found.empty() && StringTools::startsWith(sectionName, IniKeywords::TextureOverride) && !hashes.empty() && noIndex && !remapped) {
            found.push_back({IniGraphModObjKeywords::Texture, ""});
        }
        return found;
    }
}
