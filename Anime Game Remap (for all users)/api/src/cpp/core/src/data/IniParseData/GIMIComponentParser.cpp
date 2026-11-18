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

#include "AGRemapCore/data/IniParseData/GIMIComponentParser.h"

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"
#include "AGRemapCore/data/IniFixData/RegValChecks.h"
#include "AGRemapCore/data/IniParseData/GIMITemplateParser.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/IniSectionText.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegFillMissing.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegIfTemplateAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCreate.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupPartEdits.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphVarApply.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/IterGraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniParsers/GIMIParser.h"
#include "AGRemapCore/model/strategies/iniParsers/IniFileParseContext.h"
#include "AGRemapCore/tools/DownloadTools.h"
#include "AGRemapCore/tools/StringTools.h"
#include "AGRemapCore/tools/TextTools.h"


namespace AGRemapCore {
    namespace {
        using Base = GIMITemplateParser;
        using Classifier = Base::Classifier;
        using ModObj = Base::ModObj;
        using Graph = Base::Graph;
        using Section = Base::Section;
        using ContentPart = Base::ContentPart;
        using Value = GraphEditVariables::Value;
        using KVPs = GIMIComponentParser::KVPs;
        using File = GIMIComponentParser::File;
        using Files = GIMIComponentParser::Files;
        using Recolour = GIMISteps::Recolour;
        using Recolours = std::vector<GIMISteps::Recolour>;
        using Refs = std::vector<GIMISteps::Ref>;
        using Adoptions = std::vector<GIMISteps::Adoption>;
        using DownloadList = std::vector<GIMISteps::Download>;
        using EachGroup = IterGraphGroupEdit<>;
        using Step = GIMIComponentParser::Step;
        using Steps = GIMIComponentParser::Steps;
        using Slot = GIMIComponentParser::Slot;
        using Component = GIMIComponentParser::Component;

        // Hash-data keys, not .ini register names -- spelled literally for the same reason HashToModObjData.cpp
        // spells them that way.
        const std::string IbHashKey = "ib";
        const std::string BlendHashKey = "blend_vb";
        const std::string PositionHashKey = "position_vb";
        const std::string TexcoordHashKey = "texcoord_vb";
        const std::string DrawHashKey = "draw_vb";
        const std::string FaceDiffuseHashKey = "tex_face_diffuse";
        const std::string TexKeyPrefix = "tex_";

        const ModObj FaceObj{"", "face"};

        // The variable the invent step files the downloads of the sections it invented in, for fill to leave those
        // objects alone and downloads to file after the filled ones'
        const std::string InventedVar = "invented";

        // the object of 'file'
        ModObj objOf(const File& file) {
            return ModObj(file.component, file.obj);
        }

        // the files of 'files', grouped by object in the order each object first appears
        std::vector<std::pair<ModObj, std::vector<const File*>>> byObj(const Files& files) {
            std::vector<std::pair<ModObj, std::vector<const File*>>> result;
            for (const File& file : files) {
                const ModObj modObj = objOf(file);
                auto found = std::find_if(result.begin(), result.end(), [&](const auto& entry) { return entry.first == modObj; });
                if (found == result.end()) {
                    result.emplace_back(modObj, std::vector<const File*>{});
                    found = std::prev(result.end());
                }
                found->second.push_back(&file);
            }
            return result;
        }

        // 'files' less the file of (modObj, reg), or every file of 'modObj' when 'reg' is empty
        void drop(Files& files, const ModObj& modObj, const std::string& reg = "") {
            files.erase(std::remove_if(files.begin(), files.end(), [&](const File& file) {
                return objOf(file) == modObj && (reg.empty() || file.reg == reg);
            }), files.end());
        }

        // the object of the variable 'inputs[i]', or an empty one
        template <typename T>
        T input(const std::vector<const Value*>& inputs, std::size_t i) {
            const T* found = (i < inputs.size() && inputs[i] != nullptr) ? inputs[i]->template as<T>() : nullptr;
            return found == nullptr ? T{} : *found;
        }

        // A slot's texture roles, in the order they are read: (role, register), with no normal map for a slot whose
        // shader reads none
        std::vector<std::pair<std::string, std::string>> roleRegsOf(const Slot& slot) {
            std::vector<std::pair<std::string, std::string>> roleRegs{{"diffuse", slot.diffuseReg}, {"lightmap", slot.lightMapReg}};
            if (!slot.normalMapReg.empty()) {
                roleRegs.emplace_back("normalmap", slot.normalMapReg);
            }
            return roleRegs;
        }
    }


    GIMIComponentParser::Files GIMIComponentParser::files(const Table& table) {
        Files files;
        auto add = [&](const std::string& component, const std::string& obj, const std::string& reg, const std::string& role,
                       const std::string& name, const std::string& file, const std::string& ext, KVPs resourceKVPs = {},
                       KVPs refKVPs = {}, bool perSection = false) {
            File entry;
            entry.component = component;
            entry.obj = obj;
            entry.reg = reg;
            entry.role = role;
            entry.name = name;
            entry.file = file;
            entry.ext = ext;
            entry.folder = table.downloadCharFolder;
            entry.version = table.downloadVersionFolder;
            entry.prefix = table.downloadPrefix;
            entry.resourceKVPs = std::move(resourceKVPs);
            entry.refKVPs = std::move(refKVPs);
            entry.perSection = perSection;
            files.push_back(std::move(entry));
        };

        // <Prefix><Component><Slot><Kind>: how Data/Mod Downloads/GI/<Char>/<X_Y>/ is laid out for a skin of several
        // components. A texture or an index buffer is referenced once from the top of each section that lacks it, a
        // buffer on every part that lacks it.
        for (const Component& component : table.components) {
            for (const Slot& slot : component.slots) {
                const std::string file = component.name + slot.name;

                // A SLOT THAT BINDS NOTHING RENDERS WITH THE GAME'S TEXTURES. A GIMI TextureOverride binds registers
                // for the draw call its hash matches and no other, so a slot whose own section declares no ps-t is
                // drawn with whatever the game had bound -- its donor's -- however the mod repainted the donor's
                // atlas; reading the donor out of the MOD put a repainted atlas under the game's UVs (2026-09-14).
                // Named after the DONOR, so two slots borrowing one donor share one resource.
                if (slot.noTextures && !slot.textureDonor.empty()) {
                    const std::size_t sep = slot.textureDonor.find(';');
                    if (sep != std::string::npos) {
                        const std::string donor = slot.textureDonor.substr(0, sep) + slot.textureDonor.substr(sep + 1);
                        add(component.name, slot.name, slot.diffuseReg, "diffuse", donor + "Diffuse", donor + "Diffuse", ".dds",
                            {}, {}, true);
                        add(component.name, slot.name, slot.lightMapReg, "lightmap", donor + "LightMap", donor + "LightMap",
                            ".dds", {}, {}, true);
                        if (slot.donorNormalMap && !slot.normalMapReg.empty()) {
                            add(component.name, slot.name, slot.normalMapReg, "normalmap", donor + "NormalMap",
                                donor + "NormalMap", ".dds", {}, {}, true);
                        }
                    }
                }

                if (!slot.noTextures) {
                    if (!slot.normalMapReg.empty()) {
                        add(component.name, slot.name, slot.normalMapReg, "normalmap", file + "NormalMap", file + "NormalMap",
                            ".dds", {}, {}, true);
                    }
                    add(component.name, slot.name, slot.diffuseReg, "diffuse", file + "Diffuse", file + "Diffuse", ".dds",
                        {}, {}, true);
                    add(component.name, slot.name, slot.lightMapReg, "lightmap", file + "LightMap", file + "LightMap", ".dds",
                        {}, {}, true);
                }

                add(component.name, slot.name, IniKeywords::Ib, "ib", file + "Ib", file, ".ib", DownloadTools::ibResourceKVPs(),
                    {}, true);
            }

            KVPs blendRef;
            if (component.vertexCount > 0) {
                blendRef = DownloadTools::Download::blendRefKVPs(component.vertexCount);
            }
            add(component.name, "blend", IniKeywords::Vb1, "blend", component.name + "Blend", component.name + "Blend", ".buf",
                DownloadTools::bufResourceKVPs(table.blendStride), std::move(blendRef));
            add(component.name, "position", IniKeywords::Vb0, "position", component.name + "Position",
                component.name + "Position", ".buf", DownloadTools::bufResourceKVPs(table.positionStride));
            add(component.name, "texcoord", IniKeywords::Vb1, "texcoord", component.name + "Texcoord",
                component.name + "Texcoord", ".buf", DownloadTools::bufResourceKVPs(component.texcoordStride));
        }

        // NO face-diffuse download, deliberately. A download is keyed by (object, register) and fires when that one
        // register is uncovered, and a 6.x skin's mods bind the face diffuse at either ps-t0 or ps-t1 (the identity
        // mod and the NSFW edit at ps-t1, a port at ps-t0). Whichever register one were registered on, the other half
        // of the mods would look like they were missing a face, and since the fixer renames the face diffuse onto
        // GIMIMergeFixerConfig::faceReg, the download would land on the same register as the mod's own face and
        // replace the face the modder drew.
        return files;
    }


    /*
     * The skin's parser: it classifies the .ini (one classifier per component, a slot by the component's ib hash and
     * the slot's literal match_first_index) and runs ONE list, written out in list() below. Each rule of that list is
     * a method; the steps hand each other data only through the parse data's variables.
     */
    class GIMIComponentParser::Parser: public GIMITemplateParser {
        public:
            Parser(IniFile* iniFile, std::optional<int> modTypeId, std::vector<ModObj> modObjs, const Table& table, Files files):
                GIMITemplateParser(iniFile, modTypeId, std::move(modObjs)), table_(table), files_(std::move(files)) {

                // One section may name several mod objects -- see RaidenParser.
                this->disjointModObjs = false;

                // ONE CLASSIFIER PER COMPONENT, each filtered to the component's own mod type name: a skin of several
                // components files each component's hashes under the COMPONENT's name, and a classifier's hash filter
                // can only name one. A hash value is unique to one character, so at most one answers a section. No
                // index map: a slot is resolved from the table below, its indices deliberately absent from IndexData.
                std::vector<Classifier*> classifiers;
                for (const Component& component : table_.components) {
                    std::unordered_map<std::string, ModObj> hashOnly = {
                        {PositionHashKey, ModObj(component.name, "position")},
                        {BlendHashKey, ModObj(component.name, "blend")},
                        {TexcoordHashKey, ModObj(component.name, "texcoord")},
                        {DrawHashKey, ModObj(component.name, "other")},
                        {IbHashKey, ModObj(component.name, "ib")},
                        {FaceDiffuseHashKey, FaceObj}};

                    auto classifier = std::make_unique<Classifier>(
                        std::move(hashOnly), ctx_.modTypeHashes(),
                        std::unordered_map<std::string, Classifier::IndexModObjs>{}, ctx_.modTypeIndices(), ctx_.version());
                    if (!component.modTypeName.empty()) {
                        classifier->setHashNonVersionVals({component.modTypeName, std::nullopt});
                    }
                    classifiers.push_back(&this->ownClassifier(std::move(classifier)));
                }

                const Table* cfg = &table_;
                this->objTargetFuncs.emplace_back(
                    [cfg, classifiers](GIMIParser<>&, const std::string& sectionName, Section* section, bool,
                                       ContentPart*, const Colouring* kvps) {
                        std::vector<ModObj> result;
                        if (kvps == nullptr) {
                            return result;
                        }

                        for (std::size_t i = 0; i < classifiers.size() && i < cfg->components.size(); ++i) {
                            result = classifiers[i]->classify(sectionName, section, *kvps);
                            if (result.empty()) {
                                continue;
                            }

                            // A drawn object: the component's shared ib hash plus a match_first_index this component
                            // knows -- resolved here rather than by the classifier, which would reverse-look it up in a
                            // table these rows are deliberately not in.
                            std::vector<std::string> indexVals = kvps->getVals(IniKeywords::MatchFirstIndex);

                            // A namespace-merged mod (namespace_merge.py) writes the hash at the top of the section and
                            // the match_first_index inside its `if $\<Char>\Master\swapvar == n`, so the part that holds
                            // the hash has no index: take it from the same section's other parts (Lumine12, 2026-10-20).
                            if (indexVals.empty() && section != nullptr) {
                                std::optional<std::string> index = section->firstVal(IniKeywords::MatchFirstIndex);
                                if (index.has_value()) {
                                    indexVals.push_back(*index);
                                }
                            }
                            if (indexVals.empty()) {
                                return result;
                            }

                            const Component& component = cfg->components[i];
                            for (ModObj& modObj : result) {
                                if (modObj.first != component.name || modObj.second != "ib") {
                                    continue;
                                }
                                for (const Slot& slot : component.slots) {
                                    if (slot.index == indexVals.front()) {
                                        modObj.second = slot.name;
                                        break;
                                    }
                                }
                            }
                            return result;
                        }
                        return result;
                    });

                // WHAT AN INVENTED SECTION HAS TO SAY ABOUT ITSELF (GIMIParser::objIdentityKVPs): a mod may not have one
                // of the components at all (the NSFW edit has no Eye), and the merge reads that component's buffers out
                // of the section invented for its downloads -- which, with no `hash`, matches no draw and which the
                // merge's own reading, walking the sections by `hash`, cannot find either.
                this->objIdentityKVPs = [this, cfg](const ModObj& modObj) {
                    KVPs kvps;
                    auto* hashes = ctx_.modTypeHashes();
                    if (hashes == nullptr) {
                        return kvps;
                    }

                    const std::optional<Version> version = ctx_.version();
                    auto addHash = [&](const std::string& modName, const std::string& hashKey) {
                        std::optional<std::string> hash = hashes->get({modName, hashKey}, version, false);
                        if (hash.has_value()) {
                            kvps.emplace_back(IniKeywords::Hash, *hash);
                        }
                    };

                    if (modObj == FaceObj) {
                        // filed under every component, identically -- the first will do
                        if (!cfg->components.empty()) {
                            addHash(cfg->components.front().modTypeName, FaceDiffuseHashKey);
                        }
                        return kvps;
                    }

                    for (const Component& component : cfg->components) {
                        if (modObj.first != component.name || component.modTypeName.empty()) {
                            continue;
                        }

                        // a DRAWN object: the component's shared ib hash plus the slot's match_first_index
                        for (const Slot& slot : component.slots) {
                            if (modObj.second == slot.name) {
                                addHash(component.modTypeName, IbHashKey);
                                kvps.emplace_back(IniKeywords::MatchFirstIndex, slot.index);
                                return kvps;
                            }
                        }

                        static const std::unordered_map<std::string, std::string> KindHashKeys = {
                            {"position", PositionHashKey}, {"blend", BlendHashKey},
                            {"texcoord", TexcoordHashKey}, {"other", DrawHashKey}, {"ib", IbHashKey}};
                        auto kind = KindHashKeys.find(modObj.second);
                        if (kind != KindHashKeys.end()) {
                            addHash(component.modTypeName, kind->second);
                        }
                        return kvps;
                    }
                    return kvps;
                };
            }

            void keepAlive(std::shared_ptr<void> object) {
                kept_.push_back(std::move(object));
            }

            void setList(const Steps& steps) {
                this->commandEdits.assign(steps.begin(), steps.end());
            }

            // ========================================================================================== THE LIST
            //
            // Every skin's parser, in the order it runs. A DECISION files a variable of the parse data (a GraphVarApply:
            // its inputs, the rule, the variable it files); an EDIT builds the library's edits from those variables when
            // it runs.
            Steps list() {
                using G = GIMISteps;
                using P = GIMIComponentParser;
                Steps steps = {
                    // the recolours, and the adoptions
                    decide("readRecolours", {}, G::RecoloursVar, [this](const auto&) { return Value::of(readRecolours()); }),
                    decide("readAdoptions", {}, G::AdoptedVar, [this](const auto&) { return Value::of(readAdoptions()); }),
                    edit("adopt", [this]() { return adopt(); }),

                    // which of the skin's files this mod needs, one rule at a time
                    decide("everyFile", {}, P::FilesVar, [this](const auto&) { return Value::of(files_); }),
                    decide("notRecoloured", {P::FilesVar, G::RecoloursVar}, P::FilesVar, [](const auto& in) {
                        return Value::of(notRecoloured(input<Files>(in, 0), input<Recolours>(in, 1))); })};

                if (table_.downloadsByName) {
                    steps.push_back(decide("byName", {P::FilesVar}, P::FilesVar, [this](const auto& in) {
                        return Value::of(byName(input<Files>(in, 0))); }));
                }

                const Steps rest = {
                    // whether the file has anything of the skin to remap
                    decide("noRecolours", {G::RecoloursVar}, G::RecoloursVar, [this](const auto& in) {
                        return Value::of(siblingDrawsRecolouredMesh() ? Recolours{} : input<Recolours>(in, 0)); }),
                    decide("remappable", {G::RecoloursVar}, P::RemappableVar, [this](const auto& in) {
                        return Value::of(remappable(input<Recolours>(in, 0))); }),
                    decide("noFiles", {P::FilesVar, P::RemappableVar}, P::FilesVar, [](const auto& in) {
                        return Value::of(input<bool>(in, 1) ? input<Files>(in, 0) : Files{}); }),
                    decide("notUndrawn", {P::FilesVar, P::RemappableVar}, P::FilesVar, [this](const auto& in) {
                        return Value::of(notUndrawn(input<Files>(in, 0), input<bool>(in, 1))); })};
                steps.insert(steps.end(), rest.begin(), rest.end());

                // each needed file referenced: a section for an object the mod has none for, a fill where it leaves one
                // out, and what the fix declares and fetches
                IniFile* iniFile = this->getIniFile();
                if (iniFile != nullptr && iniFile->downloadMode != DownloadMode::Disabled) {
                    steps.push_back(edit("invent", [this]() { return invent(); }));
                    steps.push_back(edit("fill", [this]() { return fill(); }));
                    steps.push_back(decide("downloads", {P::FilesVar, InventedVar}, G::DownloadsVar, [this](const auto& in) {
                        return Value::of(downloads(input<Files>(in, 0), input<DownloadList>(in, 1))); }));
                }

                // AFTER the files are referenced: the recolours are bound above the downloads (an invented section's
                // too), and the component-level sections are owned by the first component with a slot section --
                // invented ones included
                const Steps last = {
                    // the recolours bound, and the linked .ini's resources they bind
                    edit("bindRecolours", [this]() { return bindRecolours(); }),
                    decide("declareRefs", {}, G::RefsVar, [this](const auto&) { return Value::of(declareRefs()); }),

                    // the component-level sections the merge makes the target's out of, for a file with none
                    edit("skipGameDraw", [this]() { return inventComponentSection("ib", "IB", {{IniKeywords::Handling, "skip"}}); }),
                    edit("raiseVertexLimit", [this]() { return inventComponentSection("other", "VertexLimitRaise", {}); })};
                steps.insert(steps.end(), last.begin(), last.end());
                return steps;
            }

        protected:
            // The key (the hash's row, last value) a hash is filed under, for each of this skin's components
            std::vector<std::string> hashKeysOf(const std::string& hash) override {
                std::vector<std::string> keys;
                for (const Component& component : table_.components) {
                    keys.push_back(hashKeyOf(hash, component));
                }
                return keys;
            }

            // NOR THE FACE'S OWN SECTIONS AT ALL (2026-10-20): a face recolour written with `ps-t` lines rather than
            // `this` (Lumine12's Face Texture/Lumine.ini) drew the whole skin from downloads, outside the merged master's
            // outfit switch, over every outfit at once -- see targetsBindSomething
            bool skipsBindCheck(const ModObj& modObj) const override {
                return modObj == FaceObj;
            }

        private:
            GraphEditVariables& variables() {
                return this->parseData().variables();
            }

            // a decision: 'rule', given the variables 'inputs', files the variable 'into'
            Step* decide(const std::string& name, std::vector<std::string> inputs, const std::string& into,
                         std::function<Value(const std::vector<const Value*>&)> rule) {
                auto step = std::make_unique<GraphVarApply>(std::move(inputs),
                    [rule = std::move(rule)](const std::vector<const Value*>& in) -> std::optional<Value> { return rule(in); },
                    into);
                step->name = name;
                return &this->ownStep(std::move(step));
            }

            // an edit of the parser's graphs: 'edits' builds its edits when it runs (the parser has one group)
            Step* edit(const std::string& name, std::function<EachGroup::GroupEdits()> edits) {
                auto step = std::make_unique<EachGroup>([edits = std::move(edits)](std::size_t iniIndex, EachGroup::GraphGroups&) {
                    return iniIndex == 0 ? edits() : EachGroup::GroupEdits{};
                });
                step->name = name;
                return &this->ownStep(std::move(step));
            }

            // The key (the hash's row, last value) 'hash' is filed under for 'component', or empty
            std::string hashKeyOf(const std::string& hash, const Component& component) {
                auto* hashes = ctx_.modTypeHashes();
                if (hashes == nullptr || component.modTypeName.empty()) {
                    return "";
                }
                std::optional<std::vector<std::string>> key = hashes->getKey(
                    StringTools::toLower(StringTools::strip(hash)), ctx_.version(),
                    std::vector<std::optional<std::string>>{component.modTypeName, std::nullopt}, false);
                return (!key.has_value() || key->empty()) ? std::string() : key->back();
            }

            // the sections of the .ini sorted into 'modObj', or none
            const std::vector<std::string>* sectionsIn(const ModObj& modObj) const {
                auto found = this->sectionTargets().find(modObj);
                return (found == this->sectionTargets().end() || found->second.empty()) ? nullptr : &found->second;
            }

            // ----------------------------------------------------------------------------------- readRecolours

            // Every `this =` override in 'ini' whose hash is one of the skin's tex_<slot>_<role> rows, as
            // (component;slot;role) -> the resource to bind; 'bindingOf' turns the override's own resource into that
            // value, and an empty answer drops it. An earlier entry wins.
            void collectOverrides(IniFile& ini, const std::function<std::string(const std::string&)>& bindingOf,
                                  std::unordered_map<std::string, std::string>& overrides) {
                const auto* hashes = ctx_.modTypeHashes();
                if (hashes == nullptr) {
                    return;
                }
                for (const auto& [hash, row] : textureOverrides(ini)) {
                    for (const Component& component : table_.components) {
                        // every slot the texture is filed under: two slots may draw one texture (YelanTranquil's Body
                        // B and C), and the override recolours both
                        for (const std::string& key : textureKeysOf(*hashes, component.modTypeName, hash)) {
                            const std::string rest = key.substr(TexKeyPrefix.size());
                            const std::size_t sep = rest.rfind('_');
                            const std::string binding = bindingOf(row.value);
                            if (sep == std::string::npos || binding.empty()) {
                                continue;
                            }
                            overrides.emplace(component.name + ";" + rest.substr(0, sep) + ";" + rest.substr(sep + 1), binding);
                        }
                    }
                }
            }

            // A SKIN RECOLOURED BY TEXTURE HASH ALONE (2026-09-24): `hash = <the game's texture> / this = Resource...`
            // applies wherever the GAME binds that texture, and never to a download -- so CharlotteHurlock3's recolour
            // was dropped and base Charlotte wore the plain skin. Each override is bound on every slot that draws the
            // texture -- its own, or a slot with none that draws its DONOR's -- at the slot's register for its role.
            //
            // A RECOLOUR IN A SIBLING FILE (2026-09-25): NeuvilletteMelusent1 is its mesh in one .ini and `this =`
            // overrides in another (tex.ini). A file that draws the mesh reads its linked .ini files' overrides too,
            // after its own, which win; each sibling file is declared again here under a RemapRef name (declareRefs),
            // so an undo removes the section and keeps the mod's texture. Files OwnOverridesVar beside the recolours.
            Recolours readRecolours() {
                siblingRefs_.clear();
                bool ownOverrides = false;
                Recolours recolours;
                IniFile* iniFile = this->getIniFile();
                if (iniFile != nullptr && ctx_.modTypeHashes() != nullptr) {
                    std::unordered_map<std::string, std::string> overrides;
                    collectOverrides(*iniFile, [](const std::string& resource) { return resource; }, overrides);
                    ownOverrides = !overrides.empty();

                    if (drawsMesh(iniFile->getIfTemplates())) {
                        for (IniFile* linked : linkedInis()) {
                            const IfTemplates& templates = linked->getIfTemplates();
                            collectOverrides(*linked, [&](const std::string& resource) {
                                auto found = templates.find(resource);
                                if (found == templates.end() || found->second == nullptr) {
                                    return std::string();
                                }
                                const std::optional<std::string> file = found->second->firstVal(IniKeywords::Filename);
                                if (!file.has_value() || StringTools::strip(*file).empty()) {
                                    return std::string();
                                }
                                const std::string name = resource + IniKeywords::RemapRef;
                                siblingRefs_.emplace(name, std::string(StringTools::strip(*file)));
                                return name;
                            }, overrides);
                        }
                    }

                    for (const Component& component : table_.components) {
                        for (const Slot& slot : component.slots) {
                            std::string source = component.name + ";" + StringTools::toLower(slot.name);
                            if (slot.noTextures) {
                                const std::size_t sep = slot.textureDonor.find(';');
                                if (sep == std::string::npos) {
                                    continue;
                                }
                                source = slot.textureDonor.substr(0, sep) + ";"
                                       + StringTools::toLower(slot.textureDonor.substr(sep + 1));
                            }

                            for (const auto& [role, reg] : std::vector<std::pair<std::string, std::string>>{
                                     {"diffuse", slot.diffuseReg}, {"lightmap", slot.lightMapReg}, {"normalmap", slot.normalMapReg}}) {
                                auto found = overrides.find(source + ";" + role);
                                if (!reg.empty() && found != overrides.end()) {
                                    recolours.push_back(Recolour{{component.name, slot.name}, reg, found->second, ""});
                                }
                            }
                        }
                    }
                }

                variables().setObject(GIMIComponentParser::OwnOverridesVar, ownOverrides);
                return recolours;
            }

            // A RECOLOUR BESIDE ITS OWN MESH (2026-09-25): a file of nothing but texture overrides, whose mesh a sibling
            // .ini draws (NeuvilletteMelusent1's tex.ini) -- that sibling takes the recolour over, so this file keeps
            // only its own sections, as a file that watches the skin does
            bool siblingDrawsRecolouredMesh() {
                const bool* ownOverrides = variables().find<bool>(GIMIComponentParser::OwnOverridesVar);
                return !targetsBindSomething() && ownOverrides != nullptr && *ownOverrides && siblingDrawsMesh();
            }

            // ----------------------------------------------------------------------------------- the adoptions

            // (section -> (component, match_first_index)) of every slot section of 'templates'
            std::map<std::string, std::pair<std::string, std::string>> slotKeysOf(const IfTemplates& templates) {
                std::map<std::string, std::pair<std::string, std::string>> keys;
                for (const auto& entry : templates) {
                    if (entry.second == nullptr) {
                        continue;
                    }
                    const std::optional<std::string> hash = entry.second->firstVal(IniKeywords::Hash);
                    const std::optional<std::string> index = entry.second->firstVal(IniKeywords::MatchFirstIndex);
                    if (!hash.has_value() || !index.has_value()) {
                        continue;
                    }
                    for (const Component& component : table_.components) {
                        if (hashKeyOf(*hash, component) != IbHashKey) {
                            continue;
                        }
                        for (const Slot& slot : component.slots) {
                            if (slot.index == std::string(StringTools::strip(*index))) {
                                keys[entry.first] = {component.name, slot.index};
                            }
                        }
                    }
                }
                return keys;
            }

            // A SLOT DRAWN FROM A SIBLING .INI IS ADOPTED BY THE FILE THAT DRAWS THE MESH (2026-10-12). A merge needs
            // every slot in ONE file, and the sibling has no buffers to merge onto, so its slot was left undrawn on the
            // target. The file that binds the buffers takes the sibling's section of a slot it has none of -- with every
            // command list it runs -- when no name it brings collides with one here. The sibling itself is then a file
            // whose buffers another file binds: it remaps nothing (remappable).
            Adoptions readAdoptions() {
                Adoptions adoptions;
                IniFile* iniFile = this->getIniFile();
                if (iniFile == nullptr || !bindsPosition(*iniFile)) {
                    return adoptions;
                }

                const IfTemplates& own = iniFile->getIfTemplates();
                std::set<std::pair<std::string, std::string>> ownSlots;
                for (const auto& [name, key] : slotKeysOf(own)) {
                    ownSlots.insert(key);
                }

                for (IniFile* sibling : linkedInis()) {
                    if (!sibling->getFile().has_value()) {
                        continue;
                    }
                    for (const auto& [root, key] : slotKeysOf(sibling->getIfTemplates())) {
                        if (ownSlots.count(key) != 0 || !adoptable(*sibling, root, own)) {
                            continue;
                        }
                        for (const Component& component : table_.components) {
                            for (const Slot& slot : component.slots) {
                                if (component.name == key.first && slot.index == key.second) {
                                    adoptions.push_back(GIMISteps::Adoption{slot.name, root, *sibling->getFile(), component.name});
                                }
                            }
                        }
                        ownSlots.insert(key);
                    }
                }
                return adoptions;
            }

            // The graph of the adoption of 'modObj', or none
            Graph* adoptedGraph(const ModObj& modObj) {
                const auto* adoptions = variables().find<Adoptions>(GIMISteps::AdoptedVar);
                if (adoptions == nullptr) {
                    return nullptr;
                }
                for (const GIMISteps::Adoption& adoption : *adoptions) {
                    if (adoption.component == modObj.first && adoption.obj == modObj.second) {
                        return this->getCommandGraph(modObj);
                    }
                }
                return nullptr;
            }

            // The sibling's sections of each adoption, renamed (adoptedCopies), copied into the slot's graph by a
            // GraphCreate -- after the .ini is classified, so nothing is put in the .ini for the classifier
            EachGroup::GroupEdits adopt() {
                EachGroup::GroupEdits result;
                adoptedRefs_.clear();
                adoptedGraphs_.clear();
                adoptedSections_.clear();

                IniFile* iniFile = this->getIniFile();
                const auto* adoptions = variables().find<Adoptions>(GIMISteps::AdoptedVar);
                if (iniFile == nullptr || adoptions == nullptr) {
                    return result;
                }

                for (const GIMISteps::Adoption& adoption : *adoptions) {
                    IniFile* sibling = nullptr;
                    for (IniFile* linked : iniFile->linkedInis()) {
                        if (linked->getFile().has_value() && *linked->getFile() == adoption.sibling) {
                            sibling = linked;
                            break;
                        }
                    }
                    if (sibling == nullptr) {
                        continue;
                    }

                    std::unordered_map<std::string, Section*> byName;
                    for (auto& [name, section] : adoptedCopies(*sibling, adoption.root)) {
                        byName.emplace(name, section.get());
                        adoptedSections_.push_back(std::move(section));
                    }
                    adoptedGraphs_.push_back(std::make_unique<Graph>(std::move(byName), std::vector<std::string>{adoption.root},
                                                                     this->config().runConfig, true, false, ctx_.z3Ctx()));
                    result.edits.push_back(std::make_unique<GraphCreate<>>(
                        GraphCreate<>::GraphId(0, adoption.component, adoption.obj), adoptedGraphs_.back().get()));
                }
                return result;
            }

            // ----------------------------------------------------------------------------------- the file rules

            // A TEXTURE A RECOLOUR REPLACES IS NEVER REFERENCED: the recolour is bound in its place
            static Files notRecoloured(Files files, const Recolours& recolours) {
                for (const Recolour& recolour : recolours) {
                    drop(files, ModObj(recolour.obj.first, recolour.obj.second), recolour.reg);
                }
                return files;
            }

            // A SLOT WRITTEN IN THE GAME'S REGISTER ORDER (Table::downloadsByName), read off the slot's own entry
            // section (its hash the component's ib, its match_first_index the slot's), not through `run =`: a role the
            // mod binds under some register gets no download, and a role it lacks whose register holds another role's
            // texture has its download moved onto a slot register the section leaves free. Only when every texture
            // bound at the slot's registers names exactly one role, no two alike. A moved file goes after the slot's
            // others, kept ones first.
            Files byName(Files files) {
                IniFile* iniFile = this->getIniFile();
                if (iniFile == nullptr || ctx_.modTypeHashes() == nullptr) {
                    return files;
                }

                const IfTemplates& templates = iniFile->getIfTemplates();
                for (const Component& component : table_.components) {
                    for (const Slot& slot : component.slots) {
                        const ModObj modObj(component.name, slot.name);
                        if (slot.noTextures || std::none_of(files.begin(), files.end(), [&](const File& f) { return objOf(f) == modObj; })) {
                            continue;
                        }

                        const auto roleRegs = roleRegsOf(slot);
                        for (const auto& entry : templates) {
                            if (entry.second == nullptr) {
                                continue;
                            }
                            const std::optional<std::string> hash = entry.second->firstVal(IniKeywords::Hash);
                            const std::optional<std::string> index = entry.second->firstVal(IniKeywords::MatchFirstIndex);
                            if (!hash.has_value() || !index.has_value() || hashKeyOf(*hash, component) != IbHashKey
                                    || StringTools::strip(*index) != slot.index) {
                                continue;
                            }

                            // register -> role, of every texture the section binds at one of the slot's registers
                            std::unordered_map<std::string, std::string> boundRoles;
                            std::set<std::string> roles;
                            bool believed = true;
                            for (const auto& [role, reg] : roleRegs) {
                                const std::string res(IniNamingTools::boundResource(entry.second->firstVal(reg)));
                                if (res.empty()) {
                                    continue;
                                }
                                const char* named = RegValChecks::isNormalMap(res) ? "normalmap"
                                                  : RegValChecks::isLightMap(res) ? "lightmap"
                                                  : RegValChecks::isDiffuse(res) ? "diffuse" : nullptr;
                                believed = believed && named != nullptr && roles.insert(named).second;
                                if (named != nullptr) {
                                    boundRoles.emplace(reg, named);
                                }
                            }

                            // nothing bound, a name that says nothing, or two alike: the register reading stands
                            if (boundRoles.empty() || !believed) {
                                break;
                            }

                            bool gameOrder = false;
                            for (const auto& [reg, role] : boundRoles) {
                                for (const auto& [expectedRole, expectedReg] : roleRegs) {
                                    gameOrder = gameOrder || (expectedRole == role && expectedReg != reg);
                                }
                            }
                            if (!gameOrder) {
                                break;
                            }

                            // decided first, applied after, so a moved file is never read again under the role of the
                            // register it moved to
                            std::vector<File> kept;
                            std::vector<File> homeless;
                            for (const auto& [role, reg] : roleRegs) {
                                auto file = std::find_if(files.begin(), files.end(),
                                                         [&](const File& f) { return objOf(f) == modObj && f.reg == reg; });
                                if (file == files.end() || roles.count(role) != 0) {
                                    continue;   // none, or the mod brings this role itself under another register
                                }
                                (boundRoles.count(reg) != 0 ? homeless : kept).push_back(*file);
                            }

                            std::vector<File> placed = kept;
                            auto home = homeless.begin();
                            for (const auto& [role, reg] : roleRegs) {
                                if (home == homeless.end()) {
                                    break;
                                }
                                const bool taken = boundRoles.count(reg) != 0 || std::any_of(placed.begin(), placed.end(),
                                    [&reg](const File& f) { return f.reg == reg; });
                                if (!taken) {
                                    File moved = *home;
                                    moved.reg = reg;
                                    placed.push_back(std::move(moved));
                                    ++home;
                                }
                            }

                            // the slot's other files (its ib) where they were, then the placed ones after them
                            Files result;
                            std::size_t last = 0;
                            for (std::size_t i = 0; i < files.size(); ++i) {
                                if (objOf(files[i]) == modObj) {
                                    last = result.size();
                                    const bool texture = std::any_of(roleRegs.begin(), roleRegs.end(),
                                        [&](const auto& roleReg) { return roleReg.second == files[i].reg; });
                                    if (!texture) {
                                        result.push_back(files[i]);
                                        last = result.size();
                                    }
                                } else {
                                    result.push_back(files[i]);
                                }
                            }
                            result.insert(result.begin() + static_cast<std::ptrdiff_t>(last), placed.begin(), placed.end());
                            files = std::move(result);
                            break;
                        }
                    }
                }
                return files;
            }

            // A FILE WITH NOTHING OF THE SKIN TO REMAP GETS NO DOWNLOADS -- it has neither recolours nor anything it
            // binds -- and nor does A FILE WHOSE BUFFERS A SIBLING BINDS (2026-10-11): a mod may move one slot's section
            // into a second .ini, and filled from downloads that file merged its slot onto the GAME's buffers and bound
            // them on the target's hashes the first file binds the mod's merged buffers on. Set on the parse data too
            // (IniParseData::hasRemappableContent), which the merge asks.
            bool remappable(const Recolours& recolours) {
                const bool bindsSomething = targetsBindSomething();
                bool result = !recolours.empty() || bindsSomething;
                if (bindsSomething && !ownsPositionBuffer() && siblingBindsPosition()) {
                    result = false;
                }
                this->parseData().setRemappableContent(result);
                return result;
            }

            // whether this file has a position section of its own for any component
            bool ownsPositionBuffer() const {
                for (const Component& component : table_.components) {
                    if (sectionsIn(ModObj(component.name, "position")) != nullptr) {
                        return true;
                    }
                }
                return false;
            }

            // The rows of 'key' in the section 'name' through `run =`, or of an adopted slot's graph
            std::vector<GraphCollectRow<>> rowsOf(const std::string& name, const std::string& key, Graph* adopted) {
                if (adopted != nullptr) {
                    return GraphCollect<>::rowsOf(*adopted, key);
                }
                IniFile* iniFile = this->getIniFile();
                if (iniFile == nullptr) {
                    return {};
                }
                auto graph = iniFile->sectionGraph(name);
                return GraphCollect<>::rowsOf(graph, key);
            }

            // A SLOT THE MOD LEAVES UNDRAWN GETS NO DOWNLOAD (2026-09-24). A mod that carries a component's buffers and
            // skips its index buffer draws exactly the slots it writes a section for; the game's index buffer drawn over
            // the MOD's vertices, in an order they do not keep, is stretched shards (CharlotteHurlock1's skirt up to its
            // chest). A SLOT SECTION THAT ONLY SKIPS IS A HIDDEN SLOT too (2026-10-24, AetherHeavenSynthNoBang). A
            // component the mod does not carry, or does not skip, or whose ib section draws for itself keeps them: there
            // the game draws the slot. Marked on the parse data (IniParseData::isUndrawn), which the merge asks.
            Files notUndrawn(Files files, bool isRemappable) {
                this->parseData().clearUndrawn();
                if (!isRemappable || this->getIniFile() == nullptr) {
                    return files;
                }

                auto isSkip = [](const std::string& value) { return StringTools::equalsIgnoreCase(value, "skip"); };
                for (const Component& component : table_.components) {
                    const std::vector<std::string>* ibSections = sectionsIn(ModObj(component.name, "ib"));
                    if (sectionsIn(ModObj(component.name, "position")) == nullptr || ibSections == nullptr) {
                        continue;
                    }

                    // through `run =` and in any branch: a merged master skips inside its CommandList
                    bool skips = false;
                    bool ibDraws = false;
                    for (const std::string& name : *ibSections) {
                        for (const auto& handling : rowsOf(name, IniKeywords::Handling, nullptr)) {
                            skips = skips || isSkip(handling.value);
                        }
                        ibDraws = ibDraws || !rowsOf(name, IniKeywords::DrawIndexed, nullptr).empty();
                    }
                    if (!skips) {
                        continue;
                    }

                    for (const Slot& slot : component.slots) {
                        const ModObj modObj(component.name, slot.name);
                        Graph* adopted = adoptedGraph(modObj);
                        const std::vector<std::string>* slotSections = sectionsIn(modObj);
                        std::vector<std::string> names = slotSections == nullptr ? std::vector<std::string>{} : *slotSections;
                        if (adopted != nullptr) {
                            names = {""};
                        }

                        if (!names.empty()) {
                            if (ibDraws) {
                                continue;
                            }
                            bool draws = false;
                            bool slotSkips = false;
                            for (const std::string& name : names) {
                                for (const auto& ib : rowsOf(name, IniKeywords::Ib, adopted)) {
                                    draws = draws || !StringTools::equalsIgnoreCase(ib.value, IniKeywords::Null);
                                }
                                draws = draws || !rowsOf(name, IniKeywords::DrawIndexed, adopted).empty();
                                for (const auto& handling : rowsOf(name, IniKeywords::Handling, adopted)) {
                                    slotSkips = slotSkips || isSkip(handling.value);
                                }
                            }
                            if (draws || !slotSkips) {
                                continue;
                            }
                        }
                        drop(files, modObj);
                        this->parseData().addUndrawn(modObj);
                    }
                }
                return files;
            }

            // ----------------------------------------------------------------------------------- the recolours bound

            // the object's entry section: where its downloads are bound
            std::string rootOf(const ModObj& modObj) {
                Graph* graph = this->getCommandGraph(modObj);
                return (graph == nullptr || graph->isEmpty() || graph->roots().empty()) ? std::string() : graph->roots().front();
            }

            // EACH RECOLOUR AT THE TOP OF ITS SLOT'S ENTRY SECTION, above the downloads referenced there: a GIMI
            // TextureOverride binds for its whole draw, and one the mod wrote itself that binds the register as well keeps
            // the last word. Each slot's in one block (a RegIfTemplateAdd) -- an invented section's too.
            EachGroup::GroupEdits bindRecolours() {
                EachGroup::GroupEdits result;
                const auto* recolours = variables().find<Recolours>(GIMISteps::RecoloursVar);
                if (recolours == nullptr) {
                    return result;
                }

                std::vector<std::pair<ModObj, KVPs>> bindingsOf;
                for (const Recolour& recolour : *recolours) {
                    const ModObj modObj(recolour.obj.first, recolour.obj.second);
                    auto found = std::find_if(bindingsOf.begin(), bindingsOf.end(), [&](const auto& e) { return e.first == modObj; });
                    if (found == bindingsOf.end()) {
                        bindingsOf.emplace_back(modObj, KVPs{});
                        found = std::prev(bindingsOf.end());
                    }
                    found->second.emplace_back(recolour.reg, recolour.resource);
                }

                GraphGroupEdit<>::IniEdits perObj;
                perObj.edits = {};
                for (auto& [modObj, kvps] : bindingsOf) {
                    const std::string root = rootOf(modObj);
                    if (root.empty()) {
                        continue;
                    }
                    std::vector<std::unique_ptr<IfTemplatePart>> parts;
                    parts.push_back(std::make_unique<ContentPart>(kvps, 0));
                    recolourTemplates_.push_back(std::make_unique<Section>(std::move(parts), this->config().runConfig, root));
                    auto add = std::make_unique<RegIfTemplateAdd<>>(recolourTemplates_.back().get(), RegIfTemplateAdd<>::Position::Top);
                    add->sectionFilter = [root](const std::string& name, const Section&) { return name == root; };
                    recolourParts_.push_back(std::make_unique<GraphPartEdit<>>(add.get()));
                    perObj.edits[modObj].push_back(recolourParts_.back().get());
                    recolourAdds_.push_back(std::move(add));
                }
                result.edits.push_back(std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(perObj)}));
                return result;
            }

            // The resources of a linked .ini this file binds -- the recolours, and what an adopted section needs -- for
            // the fix to declare after the downloads
            Refs declareRefs() {
                textureBindings_.clear();
                if (const auto* recolours = variables().find<Recolours>(GIMISteps::RecoloursVar)) {
                    for (const Recolour& recolour : *recolours) {
                        textureBindings_[ModObj(recolour.obj.first, recolour.obj.second)].emplace_back(recolour.reg, recolour.resource);
                    }
                }

                declareSiblingRefs(false);
                Refs refs;
                for (auto& [name, keys] : siblingRefDecls_) {
                    refs.push_back(GIMISteps::Ref{name, keys});
                }
                return refs;
            }

            // ----------------------------------------------------------------------------------- component sections

            // A MOD WITH NO COMPONENT-LEVEL ib OR VertexLimitRaise SECTION STILL NEEDS THEM (2026-09-23): the merge makes
            // the TARGET's `handling = skip` and vertex limit out of the mod's own component-level sections, which a
            // texture-only CharlotteHurlock mod has none of -- so Charlotte's own head drew through her own index buffer
            // over the merged vertices. Only when NO component has one, for the first component the mod (or an
            // adoption) gives a slot, and only for a file with something to remap.
            EachGroup::GroupEdits inventComponentSection(const std::string& kind, const std::string& suffix, const KVPs& extra) {
                EachGroup::GroupEdits result;
                const bool* isRemappable = variables().find<bool>(GIMIComponentParser::RemappableVar);
                if (isRemappable == nullptr || !*isRemappable || !this->objIdentityKVPs) {
                    return result;
                }

                const Component* owner = nullptr;
                for (const Component& component : table_.components) {
                    Graph* graph = this->getCommandGraph(ModObj(component.name, kind));
                    if (graph != nullptr && !graph->isEmpty()) {
                        return result;
                    }
                    if (owner != nullptr) {
                        continue;
                    }
                    for (const Slot& slot : component.slots) {
                        Graph* slotGraph = this->getCommandGraph(ModObj(component.name, slot.name));
                        if (slotGraph != nullptr && !slotGraph->isEmpty()) {
                            owner = &component;
                            break;
                        }
                    }
                }
                if (owner == nullptr) {
                    return result;
                }

                const ModObj modObj(owner->name, kind);
                KVPs kvps = this->objIdentityKVPs(modObj);
                if (this->getCommandGraph(modObj) == nullptr || kvps.empty()) {
                    return result;
                }
                kvps.insert(kvps.end(), extra.begin(), extra.end());

                // named the way a mod names these, so the fix's copy comes out as `...<Component><Target>RemapIB`, the
                // same as for a mod that carries its own
                const std::string name = "TextureOverride" + ctx_.modTypeName() + owner->name + suffix;
                if (ctx_.getSection(name) != nullptr) {
                    return result;
                }
                result.edits.push_back(created(modObj, name, std::move(kvps)));
                return result;
            }

            // A GraphCreate of the section 'name' with the lines 'kvps', as the graph of 'modObj': the section is the
            // parser's, kept as long as it is, and never put in the .ini
            std::unique_ptr<GraphCreate<>> created(const ModObj& modObj, const std::string& name, KVPs kvps) {
                madeSections_.push_back(SectionText(*ctx_.z3Ctx(), name).keys(std::move(kvps)).build());
                Section* section = madeSections_.back().get();
                auto create = std::make_unique<GraphCreate<>>(GraphCreate<>::GraphId(0, modObj.first, modObj.second), nullptr);
                create->z3 = ctx_.z3Ctx();
                create->sectionsOf = [section](std::size_t group) {
                    return group == 0 ? std::vector<Section*>{section} : std::vector<Section*>{};
                };
                return create;
            }

            // ----------------------------------------------------------------------------------- invent, fill

            // the download record of 'file': the resource it is declared as, where it is fetched from, what it is saved as
            GIMISteps::Download recordOf(const File& file) {
                GIMISteps::Download download;
                download.obj = objOf(file);
                download.reg = file.reg;
                download.name = file.name;
                download.resource = IniNamingTools::getRemapDLResourceName(
                    TextTools::capitalize(ctx_.modTypeName()) + TextTools::capitalize(file.name));
                download.keys = file.resourceKVPs;
                download.url = DownloadTools::downloadFolder() + "/" + file.urlPath();
                download.file = file.fixedName();
                return download;
            }

            const Files* filesVar() {
                return variables().find<Files>(GIMIComponentParser::FilesVar);
            }

            // AN OBJECT THE MOD HAS NO SECTION FOR gets one carrying what matches its draw and the references to its
            // files: the first reference, what identifies the object at the front, then each later one at the front
            // (once per section) or after the rest -- a GraphCreate of the section as the object's graph.
            EachGroup::GroupEdits invent() {
                EachGroup::GroupEdits result;
                DownloadList invented;
                const Files* files = filesVar();
                if (files != nullptr) {
                    const std::string modName = ctx_.modTypeName();
                    for (const auto& [modObj, objFiles] : byObj(*files)) {
                        Graph* graph = this->getCommandGraph(modObj);
                        if (graph == nullptr || !graph->isEmpty() || objFiles.empty() || !this->objIdentityKVPs) {
                            continue;
                        }
                        const KVPs identity = this->objIdentityKVPs(modObj);
                        if (identity.empty()) {
                            continue;
                        }

                        KVPs lines;
                        bool first = true;
                        for (const File* file : objFiles) {
                            GIMISteps::Download download = recordOf(*file);
                            if (first) {
                                lines = identity;
                                lines.emplace_back(file->reg, download.resource);
                                first = false;
                            } else if (file->perSection) {
                                lines.insert(lines.begin(), {file->reg, download.resource});
                            } else {
                                lines.emplace_back(file->reg, download.resource);
                                lines.insert(lines.end(), file->refKVPs.begin(), file->refKVPs.end());
                            }
                            invented.push_back(std::move(download));
                        }

                        result.edits.push_back(created(modObj,
                            IniNamingTools::getTextureOverrideRemapFix(modObj.first, modObj.second, modName), std::move(lines)));
                    }
                }
                variables().setObject(InventedVar, std::move(invented));
                return result;
            }

            // EACH GAME FILE REFERENCED WHERE THE MOD LEAVES IT OUT (a RegFillMissing): once at the top of each section
            // that does not bind its register before it draws (a texture, an index buffer), or on every part that lacks
            // it (a buffer, with its keys). An object invent gave a section is left alone.
            //
            // BOUND BEFORE THE DRAW: a section that DRAWS before it binds a texture draws with whatever the game had
            // bound -- the TARGET's own textures once remapped (Citlali's gloves, boots and hat on a CitlaliWhisperofStars
            // mod) -- so a texture bound only after the first `drawindexed` does not cover the section
            // (RegFillMissing::bindBefore), and the download lands at its top, under the mod's own binding for the draws
            // after it.
            EachGroup::GroupEdits fill() {
                EachGroup::GroupEdits result;
                fills_.clear();
                fillParts_.clear();

                const Files* files = filesVar();
                const auto* invented = variables().find<DownloadList>(InventedVar);
                if (files == nullptr) {
                    return result;
                }
                auto wasInvented = [invented](const ModObj& modObj) {
                    return invented != nullptr && std::any_of(invented->begin(), invented->end(),
                        [&modObj](const GIMISteps::Download& download) { return download.obj == modObj; });
                };

                GraphGroupEdit<>::IniEdits perObj;
                perObj.edits = {};
                for (const auto& [modObj, objFiles] : byObj(*files)) {
                    Graph* graph = this->getCommandGraph(modObj);
                    if (graph == nullptr || wasInvented(modObj) || graph->isEmpty()) {
                        continue;
                    }
                    for (const File* file : objFiles) {
                        KVPs kvps{{file->reg, recordOf(*file).resource}};
                        if (!file->perSection) {
                            kvps.insert(kvps.end(), file->refKVPs.begin(), file->refKVPs.end());
                        }
                        const RegFillMissingMode mode = file->perSection ? RegFillMissingMode::TopdownCover : RegFillMissingMode::FillMissing;
                        auto edit = std::make_unique<RegFillMissing<>>(
                            file->reg, RegFillMissing<>::makeFillMissing(std::move(kvps), file->perSection), mode, true);
                        edit->coverOnlyUncovered = file->perSection;
                        edit->everyMissingPart = !file->perSection;
                        if (file->perSection) {
                            edit->bindBefore = IniKeywords::DrawIndexed;
                        }
                        fillParts_.push_back(std::make_unique<GraphPartEdit<>>(edit.get()));
                        perObj.edits[modObj].push_back(fillParts_.back().get());
                        fills_.push_back(std::move(edit));
                    }
                }
                result.edits.push_back(std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(perObj)}));
                return result;
            }

            // What the fix declares and fetches: each file of an object filled, then each invented. One record per
            // OBJECT and register, even where several name one resource -- a slot borrowing its donor's textures names the
            // donor slot's own download (Bangs A's diffuse is Body A's `...BodyADiffuseRemapDL`), and only the objects
            // that reference it declare it (GIMISteps::declareDownloads), so it is one resource either way
            DownloadList downloads(const Files& files, const DownloadList& invented) {
                DownloadList result;
                for (const File& file : files) {
                    const ModObj modObj = objOf(file);
                    if (std::none_of(invented.begin(), invented.end(), [&](const GIMISteps::Download& d) { return d.obj == modObj; })) {
                        result.push_back(recordOf(file));
                    }
                }
                result.insert(result.end(), invented.begin(), invented.end());
                return result;
            }

            Table table_;
            Files files_;
            std::vector<std::shared_ptr<void>> kept_;

            // what the adoptions copy the sections from, kept as long as the parser: the copies first, so the graphs
            // borrowing them go before them
            std::vector<std::unique_ptr<Section>> adoptedSections_;
            std::vector<std::unique_ptr<Graph>> adoptedGraphs_;

            // what the fills are built from
            std::vector<std::unique_ptr<RegFillMissing<>>> fills_;
            std::vector<std::unique_ptr<GraphPartEdit<>>> fillParts_;

            // the sections the parser makes (invent, skipGameDraw, raiseVertexLimit)
            std::vector<std::unique_ptr<Section>> madeSections_;

            // what the recolour edits are built from
            std::vector<std::unique_ptr<Section>> recolourTemplates_;
            std::vector<std::unique_ptr<RegIfTemplateAdd<>>> recolourAdds_;
            std::vector<std::unique_ptr<GraphGroupEdit<>::PartEdit>> recolourParts_;
    };


    IniParseBuilder::Factory GIMIComponentParser::parser(Table table, Rewrite rewrite) {
        // the objects: per component its slots and its buffers, then the face
        std::vector<ModObj> modObjs;
        for (const Component& component : table.components) {
            for (const Slot& slot : component.slots) {
                modObjs.emplace_back(component.name, slot.name);
            }
            for (const char* kind : {"ib", "blend", "position", "texcoord", "other"}) {
                modObjs.emplace_back(component.name, kind);
            }
        }
        modObjs.push_back(FaceObj);
        Files tableFiles = files(table);

        return [modObjs, table, tableFiles, rewrite](IniFile* iniFile, std::optional<int> modTypeId) {
            auto parser = std::make_shared<Parser>(iniFile, modTypeId, modObjs, table, tableFiles);
            Steps steps = parser->list();
            if (rewrite) {
                Parser* raw = parser.get();
                steps = rewrite(std::move(steps), [raw](std::shared_ptr<void> object) { raw->keepAlive(std::move(object)); });
            }
            parser->setList(steps);
            return std::shared_ptr<BaseIniParser<>>(parser);
        };
    }
}
