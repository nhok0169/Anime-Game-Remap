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

#include "AGRemapCore/data/IniParseData/GIMIClassicParser.h"

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <tuple>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/GlobalIniClassifiers.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"
#include "AGRemapCore/data/IniFixData/RegValChecks.h"
#include "AGRemapCore/data/IniFixData/TexRegLayout.h"
#include "AGRemapCore/data/HashToModObjData.h"
#include "AGRemapCore/data/IniParseData/GIMITemplateParser.h"
#include "AGRemapCore/data/IniParseData/TemplateParser.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/IniSectionText.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/iftemplate/IfPredPart.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegFillMissing.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegIfTemplateAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCreate.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupPartEdits.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphVarApply.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/IterGraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegRemove.h"
#include "AGRemapCore/model/strategies/iniParsers/GIMIParser.h"
#include "AGRemapCore/model/strategies/iniParsers/GIMISectionClassifier.h"
#include "AGRemapCore/model/strategies/iniParsers/IniFileParseContext.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseRows.h"
#include "AGRemapCore/tools/DownloadTools.h"
#include "AGRemapCore/tools/StringTools.h"
#include "AGRemapCore/tools/TextTools.h"
#include "AGRemapCore/tools/z3/Z3Context.h"
#include "AGRemapCore/tools/z3/Z3Predicate.h"
#include "AGRemapCore/constants/LineUse.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollectRow.h"


namespace AGRemapCore {
    namespace {
        using Base = GIMITemplateParser;
        using Classifier = Base::Classifier;
        using ModObj = Base::ModObj;
        using Graph = Base::Graph;
        using Section = Base::Section;
        using ContentPart = Base::ContentPart;
        using Value = GraphEditVariables::Value;
        using KVPs = GIMIClassicParser::KVPs;
        using File = GIMIClassicParser::File;
        using Files = GIMIClassicParser::Files;
        using Recolour = GIMISteps::Recolour;
        using Recolours = std::vector<GIMISteps::Recolour>;
        using Refs = std::vector<GIMISteps::Ref>;
        using DownloadList = std::vector<GIMISteps::Download>;
        using EachGroup = IterGraphGroupEdit<>;
        using Step = GIMIClassicParser::Step;
        using Toggled = GIMIClassicParser::Toggled;

        // Hash-data keys, not .ini register names -- spelled literally for the same reason HashToModObjData.cpp
        // spells them that way.
        const std::string IbHashKey = "ib";
        const std::string BlendHashKey = "blend_vb";
        const std::string PositionHashKey = "position_vb";
        const std::string TexcoordHashKey = "texcoord_vb";

        // The VertexLimitRaise section: a hash type belonging to no drawn object of its own, and a plain hash swap
        // with no geometry behind it. That is what ("", "other") is for.
        const std::string DrawHashKey = "draw_vb";

        // The face's own diffuse. It gets a mod object of its own because the fix reaches into this graph to swap the
        // diffuse and lightmap registers, which GI 6.x swapped under everyone's feet. See GIMISteps.
        const std::string FaceDiffuseHashKey = "tex_face_diffuse";
        const std::string TexKeyPrefix = "tex_";
        const std::string FaceObjName = "face";

        // The version VertexCountData is keyed under. Every row in that table is 4.0; it is the count of the model
        // itself, which no game version since has changed.
        const std::string VertexCountVersion = "4.0";

        const std::string ConstantsSection = "constants";
        const std::string KeySectionPrefix = "key";
        const std::string ConditionKey = "condition";

        // The variable a `[Constants]` line declares (`global persist $color = 0` -> "color"), lowercased
        std::string declaredVar(const std::string& key) {
            const std::vector<std::string> vars = IniNamingTools::varsIn(key);
            return vars.empty() ? std::string() : vars.back();
        }

        // Every variable the `[Constants]` sections of 'templates' declare, lowercased
        std::set<std::string> declaredVars(const IfTemplates& templates) {
            std::set<std::string> result;
            for (const auto& entry : templates) {
                if (entry.second == nullptr || StringTools::toLower(entry.first) != ConstantsSection) {
                    continue;
                }
                for (const auto& part : entry.second->parts()) {
                    if (const auto* content = dynamic_cast<const ContentPart*>(part.get())) {
                        for (const auto& kvp : content->entries()) {
                            const std::string var = declaredVar(kvp.first);
                            if (!var.empty()) {
                                result.insert(var);
                            }
                        }
                    }
                }
            }
            return result;
        }

        // the files of 'files', grouped by object in the order each object first appears
        std::vector<std::pair<ModObj, std::vector<const File*>>> byObj(const Files& files) {
            std::vector<std::pair<ModObj, std::vector<const File*>>> result;
            for (const File& file : files) {
                const ModObj modObj("", file.obj);
                auto found = std::find_if(result.begin(), result.end(), [&](const auto& entry) { return entry.first == modObj; });
                if (found == result.end()) {
                    result.emplace_back(modObj, std::vector<const File*>{});
                    found = std::prev(result.end());
                }
                found->second.push_back(&file);
            }
            return result;
        }

        // 'files' less the file of (obj, reg), or every file of 'obj' when 'reg' is empty
        void drop(Files& files, const std::string& obj, const std::string& reg = "") {
            files.erase(std::remove_if(files.begin(), files.end(), [&](const File& file) {
                return file.obj == obj && (reg.empty() || file.reg == reg);
            }), files.end());
        }

        // the object of the variable 'name' of 'inputs[i]', or an empty one
        template <typename T>
        T input(const std::vector<const Value*>& inputs, std::size_t i) {
            const T* found = (i < inputs.size() && inputs[i] != nullptr) ? inputs[i]->template as<T>() : nullptr;
            return found == nullptr ? T{} : *found;
        }
    }


    std::string GIMIClassicParser::File::urlPath() const {
        return DownloadTools::urlPath(folder, version, prefix, file, ext);
    }


    std::string GIMIClassicParser::File::url() const {
        return DownloadTools::url("GI", folder, version, prefix, file, ext);
    }


    std::string GIMIClassicParser::File::fixedName() const {
        return DownloadTools::fixedFileName(prefix, file, ext);
    }


    std::string GIMIClassicParser::File::reference(const std::string& source) const {
        return IniNamingTools::getRemapDLResourceName(TextTools::capitalize(source) + TextTools::capitalize(name));
    }


    std::pair<std::string, std::string> GIMIClassicParser::fileKey(const File& file) {
        return {file.component + file.obj + "@" + file.reg, file.name};
    }


    GIMIClassicParser::Files GIMIClassicParser::files(const Table& table) {
        Files files;
        auto add = [&](const std::string& obj, const std::string& reg, const std::string& role, const std::string& name,
                       const std::string& file, const std::string& ext, KVPs resourceKVPs = {}, KVPs refKVPs = {},
                       bool perSection = false) {
            File entry;
            entry.obj = obj;
            entry.reg = reg;
            entry.role = role;
            entry.name = name;
            entry.file = file;
            entry.ext = ext;
            entry.folder = table.folder;
            entry.version = table.version;
            entry.prefix = table.prefix;
            entry.resourceKVPs = std::move(resourceKVPs);
            entry.refKVPs = std::move(refKVPs);
            entry.perSection = perSection;
            files.push_back(std::move(entry));
            return &files.back();
        };

        // A SKIN OF SEVERAL COMPONENTS: per slot its textures (its donor's, every one of them, for a slot with none of its
        // own) -- each listed at the register of its role in BOTH layouts, the parser keeping the one the mod's own layout
        // gives it -- and its index buffer, then each component's buffers. No face diffuse: a 6.x skin's mods bind it at
        // either register
        if (!table.components.empty()) {
            const auto slotOf = [&table](const std::pair<std::string, std::string>& obj) -> const Slot* {
                for (const Component& c : table.components) {
                    for (const Slot& slot : c.slots) {
                        if (c.name == obj.first && slot.name == obj.second) {
                            return &slot;
                        }
                    }
                }
                return nullptr;
            };
            const TexRegLayout::Roles normal = TexRegLayout::fixLibraryRoles(true), plain = TexRegLayout::fixLibraryRoles(false);
            for (const Component& component : table.components) {
                for (const Slot& slot : component.slots) {
                    const std::pair<std::string, std::string> owner = slot.donor.second.empty()
                        ? std::make_pair(component.name, slot.name) : slot.donor;
                    const Slot* ownerSlot = slotOf(owner);
                    for (const auto& [role, suffix, inNormal, inPlain] : std::vector<std::tuple<std::string, std::string, std::string, std::string>>{
                            {"normalmap", "NormalMap", normal.normalMap, plain.normalMap}, {"diffuse", "Diffuse", normal.diffuse, plain.diffuse},
                            {"lightmap", "LightMap", normal.lightMap, plain.lightMap}}) {
                        if (role == "normalmap" && (ownerSlot == nullptr || !ownerSlot->normalMap)) {
                            continue;
                        }
                        std::set<std::string> regs{inNormal, inPlain};
                        regs.erase("");
                        for (const std::string& reg : regs) {
                            File* entry = add(slot.name, reg, role, owner.first + owner.second + suffix, owner.first + owner.second + suffix,
                                              ".dds", {}, {}, true);
                            entry->component = component.name;
                            entry->texture = {owner.first, "tex_" + StringTools::toLower(owner.second) + "_" + role};
                        }
                    }
                    File* ib = add(slot.name, IniKeywords::Ib, "ib", component.name + slot.name + "Ib", component.name + slot.name,
                                   ".ib", DownloadTools::ibResourceKVPs(), {}, true);
                    ib->component = component.name;
                }
                const std::string name = component.name;
                KVPs draw;
                if (component.vertexCount > 0) {
                    draw = DownloadTools::Download::blendRefKVPs(component.vertexCount);
                }
                add("blend", IniKeywords::Vb1, "blend", name + "Blend", name + "Blend", ".buf",
                    DownloadTools::bufResourceKVPs(table.blendStride), draw)->component = name;
                add("position", IniKeywords::Vb0, "position", name + "Position", name + "Position", ".buf",
                    DownloadTools::bufResourceKVPs(table.positionStride))->component = name;
                add("texcoord", IniKeywords::Vb1, "texcoord", name + "Texcoord", name + "Texcoord", ".buf",
                    DownloadTools::bufResourceKVPs(component.texcoordStride))->component = name;
            }
            return files;
        }

        for (const std::string& obj : table.drawnObjs) {
            // "head" is the mod object; "Head" is the middle of the file name AND of the .ini resource name -- the
            // object has to be in both, or head's and body's diffuse collapse into one resource
            const std::string file = TextTools::capitalize(obj);

            ObjRegs regs;
            for (const ObjRegs& override_ : table.objRegs) {
                if (override_.obj == obj) {
                    regs = override_;
                    break;
                }
            }

            // referenced ONCE from the top of each root section the register does not fully cover: per part, a body
            // of two sequential if-blocks (GanyuTwilight) got stray ib lines, which became stray draws
            if (!regs.normalMapReg.empty()) {
                add(obj, regs.normalMapReg, "normalmap", file + "NormalMap", file + "NormalMap", ".dds", {}, {}, true);
            }
            add(obj, regs.diffuseReg, "diffuse", file + "Diffuse", file + "Diffuse", ".dds", {}, {}, true);
            if (std::find(table.objsWithoutLightMap.begin(), table.objsWithoutLightMap.end(), obj)
                    == table.objsWithoutLightMap.end()) {
                add(obj, regs.lightMapReg, "lightmap", file + "LightMap", file + "LightMap", ".dds", {}, {}, true);
            }
            add(obj, IniKeywords::Ib, "ib", file + "Ib", file, ".ib", DownloadTools::ibResourceKVPs(), {}, true);

            // a texture download any of the object's cover registers satisfies
            if (!regs.coverRegs.empty()) {
                for (File& entry : files) {
                    if (entry.obj != obj || entry.role == "ib") {
                        continue;
                    }
                    entry.covers.clear();
                    for (const std::string& cover : regs.coverRegs) {
                        if (cover != entry.reg) {
                            entry.covers.push_back(cover);
                        }
                    }
                }
            }
        }

        // The face diffuse, on the register the mod WOULD have used (ps-t0), for the fixer's swap to move -- from
        // wherever this character's face diffuse actually lives
        if (table.face) {
            File* face = add(FaceObjName, "ps-t0", "diffuse", "FaceDiffuse", "FaceDiffuse", ".dds");
            if (!table.faceVersion.empty()) {
                face->version = table.faceVersion;
            }
            if (!table.facePrefix.empty()) {
                face->prefix = table.facePrefix;
            }
        }

        // Per buffer kind. The blend needs refKVPs: a downloaded Blend.buf has to be drawn by hand
        const long long vertexCount = DownloadTools::vertexCountOf(
            VertexCountVersion, ModTypeIdTools::getName(table.modTypeId), "");
        add("blend", IniKeywords::Vb1, "blend", IniKeywords::Blend, "Blend", ".buf",
            DownloadTools::bufResourceKVPs(table.blendStride), DownloadTools::Download::blendRefKVPs(vertexCount));
        add("position", IniKeywords::Vb0, "position", IniKeywords::Position, "Position", ".buf",
            DownloadTools::bufResourceKVPs(table.positionStride));
        add("texcoord", IniKeywords::Vb1, "texcoord", IniKeywords::Texcoord, "Texcoord", ".buf",
            DownloadTools::bufResourceKVPs(table.texcoordStride));
        return files;
    }


    /*
     * The classic parser: it classifies the .ini (the drawn objects by the shared 'ib' hash and their
     * match_first_index, the rest by a hash of their own) and runs ONE list, written out in list() at the bottom.
     * Each rule of that list is a method above it; the steps hand each other data only through the parse data's
     * variables.
     */
    class GIMIClassicParser::Parser: public GIMITemplateParser {
        public:
            Parser(IniFile* iniFile, std::optional<int> modTypeId, std::vector<ModObj> modObjs,
                   std::unordered_map<std::string, ModObj> hashKeyOnlyToModObj,
                   std::unordered_map<std::string, Classifier::IndexModObjs> indexKeyToModObj,
                   const Table& table, Files files, long long vertexCount):
                GIMITemplateParser(iniFile, modTypeId, std::move(modObjs)), drawnObjs_(table.drawnObjs),
                files_(std::move(files)), positionStride_(table.positionStride), vertexCount_(vertexCount) {

                // One section may name several mod objects -- see RaidenParser for the 3dmigoto grammar bug this works
                // around.
                this->disjointModObjs = false;

                // Copied before the classifier takes them: objIdentityKVPs needs the same two maps
                const auto hashOnlyMap = hashKeyOnlyToModObj;
                const auto indexMap = indexKeyToModObj;

                classifier_ = &this->ownClassifier(std::make_unique<Classifier>(
                    std::move(hashKeyOnlyToModObj), ctx_.modTypeHashes(),
                    std::move(indexKeyToModObj), ctx_.modTypeIndices(), ctx_.version()));

                // HASH lookups filtered to this character's own rows: a section carrying ANOTHER character's hash of the
                // same type (a YelanTranquil section in a Yelan mod's folder) is not one of this character's objects.
                // The INDEX lookup is left unfiltered: an index value is shared by every character.
                const std::string ownName = ctx_.modTypeName();
                if (!ownName.empty()) {
                    classifier_->setHashNonVersionVals({ownName, std::nullopt});
                }

                // What a section for this object would have carried, for the one case where the parser invents one --
                // built from the very maps the classifier recognises a real section by
                this->objIdentityKVPs = [this, hashOnlyMap, indexMap](const ModObj& modObj) {
                    KVPs kvps;
                    const std::string srcModName = ctx_.modTypeName();
                    auto* hashes = ctx_.modTypeHashes();
                    auto* indices = ctx_.modTypeIndices();
                    const std::optional<Version> version = ctx_.version();

                    // a DRAWN object first: the shared 'ib' hash AND its own match_first_index
                    for (const auto& indexEntry : indexMap) {
                        for (const auto& objEntry : indexEntry.second) {
                            if (objEntry.second != modObj) {
                                continue;
                            }
                            if (hashes != nullptr) {
                                std::optional<std::string> hash = hashes->get({srcModName, indexEntry.first}, version, false);
                                if (hash.has_value()) {
                                    kvps.emplace_back(IniKeywords::Hash, *hash);
                                }
                            }
                            if (indices != nullptr) {
                                std::optional<std::string> index =
                                    indices->get({srcModName, objEntry.first.first, objEntry.first.second}, version, false);
                                if (index.has_value()) {
                                    kvps.emplace_back(IniKeywords::MatchFirstIndex, *index);
                                }
                            }
                            return kvps;
                        }
                    }

                    // everything else -- the face, the buffers -- is named by a hash of its own
                    for (const auto& hashEntry : hashOnlyMap) {
                        if (hashEntry.second != modObj || hashes == nullptr) {
                            continue;
                        }
                        std::optional<std::string> hash = hashes->get({srcModName, hashEntry.first}, version, false);
                        if (hash.has_value()) {
                            kvps.emplace_back(IniKeywords::Hash, *hash);
                        }
                        return kvps;
                    }
                    return kvps;
                };

                Classifier* classifier = classifier_;
                this->objTargetFuncs.emplace_back(
                    [this, classifier](GIMIParser<>&, const std::string& sectionName, Section* section, bool,
                                        ContentPart*, const Colouring* kvps) {
                        if (kvps == nullptr) {
                            return std::vector<ModObj>();
                        }

                        // An object the file that binds the buffers adopts is that file's to draw (GivenAwayVar). Drawn
                        // here as well, it would draw twice.
                        std::vector<ModObj> objs = classifier->classify(sectionName, section, *kvps);
                        const auto* givenAway = variables().find<std::vector<std::string>>(GIMISteps::GivenAwayVar);
                        if (givenAway != nullptr) {
                            objs.erase(std::remove_if(objs.begin(), objs.end(), [givenAway](const ModObj& modObj) {
                                return std::find(givenAway->begin(), givenAway->end(), modObj.second) != givenAway->end();
                            }), objs.end());
                        }
                        return objs;
                    });
            }

            // The objects of this file a sibling adopts are not classified here: a classification rule, asked before
            // the sections are sorted
            void getSectionTargets() override {
                std::vector<std::string> givenAway;
                fileGivenAway(givenAway);
                variables().setObject(GIMISteps::GivenAwayVar, std::move(givenAway));
                GIMITemplateParser::getSectionTargets();
            }

            void keepAlive(std::shared_ptr<void> object) {
                kept_.push_back(std::move(object));
            }

            void setList(const Steps& steps) {
                this->commandEdits.assign(steps.begin(), steps.end());
            }

            // ========================================================================================== THE LIST
            //
            // Every classic character's parser, in the order it runs. A DECISION files a variable of the parse data
            // (a GraphVarApply: its inputs, the rule, the variable it files); an EDIT builds the library's edits from
            // those variables when it runs.
            Steps list() {
                using G = GIMISteps;
                using P = GIMIClassicParser;
                return {
                    // the recolours, and the adoptions
                    decide("readRecolours", {}, G::RecoloursVar, [this](const auto&) { return Value::of(readRecolours()); }),
                    decide("readAdoptions", {}, G::AdoptedVar, [this](const auto&) { return Value::of(readAdoptions()); }),
                    edit("adopt", [this]() { return adopt(); }),

                    // which of the game's files this mod needs, one rule at a time
                    decide("everyFile", {}, P::FilesVar, [this](const auto&) { return Value::of(files_); }),
                    decide("notRecoloured", {P::FilesVar, G::RecoloursVar}, P::FilesVar, [this](const auto& in) {
                        return Value::of(notRecoloured(input<Files>(in, 0), input<Recolours>(in, 1))); }),
                    decide("notUndrawn", {P::FilesVar}, P::FilesVar, [this](const auto& in) {
                        return Value::of(notUndrawn(input<Files>(in, 0))); }),
                    decide("notSiblingSupplied", {P::FilesVar}, P::FilesVar, [this](const auto& in) {
                        return Value::of(notSiblingSupplied(input<Files>(in, 0))); }),
                    decide("notUnneeded", {P::FilesVar}, P::FilesVar, [this](const auto& in) {
                        return Value::of(notUnneeded(input<Files>(in, 0))); }),
                    decide("noFiles", {P::FilesVar}, P::FilesVar, [this](const auto& in) {
                        return Value::of(nothingToRemap() ? Files{} : input<Files>(in, 0)); }),
                    decide("noRecolours", {G::RecoloursVar}, G::RecoloursVar, [this](const auto& in) {
                        return Value::of(nothingToRemap() ? Recolours{} : input<Recolours>(in, 0)); }),
                    decide("recolourOnly", {}, P::RecolourOnlyVar, [this](const auto&) {
                        return Value::of(!targetsBindSomething() && !nothingToRemap()); }),

                    // each of them referenced: a section for an object the mod has none for, a fill where it leaves one out
                    edit("invent", [this]() { return invent(); }),
                    edit("fill", [this]() { return fill(); }),

                    // the recolours bound: the plain ones, then each toggled one in place of its download
                    decide("toggledBound", {G::RecoloursVar}, P::ToggledBoundVar, [this](const auto& in) {
                        return Value::of(toggledBound(input<Recolours>(in, 0))); }),
                    edit("bindPlain", [this]() { return bindPlain(); }),
                    edit("bindToggled", [this]() { return bindToggled(); }),

                    // the linked .ini's resources this file binds, for the fix to declare
                    decide("declareRefs", {}, G::RefsVar, [this](const auto&) { return Value::of(declareRefs()); }),

                    // a recolour turns the game's draw off, as a mesh mod does
                    edit("skipGameDraw", [this]() {
                        if (recolourOnly()) {
                            inventSection(ModObj("", "ib"), "IB", {{IniKeywords::Handling, "skip"}});
                        }
                        return EachGroup::GroupEdits{};
                    }),
                    edit("raiseVertexLimit", [this]() {
                        if (recolourOnly() && vertexCount_ > 0) {
                            inventSection(ModObj("", "other"), "VertexLimitRaise",
                                          {{"override_byte_stride", std::to_string(positionStride_)},
                                           {"override_vertex_count", std::to_string(vertexCount_)}});
                        }
                        return EachGroup::GroupEdits{};
                    }),
                };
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

            // ----------------------------------------------------------------------------------- readRecolours

            // The (object, register) a tex_<obj>_<role> key binds at -- the register the table references the object's
            // texture of that role at -- or an empty register for a texture no file of the table fills
            std::pair<ModObj, std::string> bindingOf(const std::string& key) const {
                const std::pair<ModObj, std::string> none{ModObj("", ""), ""};
                if (!StringTools::startsWith(key, TexKeyPrefix)) {
                    return none;
                }
                const std::string rest = key.substr(TexKeyPrefix.size());
                const std::size_t sep = rest.rfind('_');
                if (sep == std::string::npos) {
                    return none;
                }
                const std::string obj = rest.substr(0, sep);
                const std::string role = rest.substr(sep + 1);
                for (const File& file : files_) {
                    if (file.obj == obj && file.role == role && role != "ib") {
                        return {ModObj("", obj), file.reg};
                    }
                }
                return none;
            }

            // The `this =` overrides of the character's own textures: this file's, and -- for a file that draws the
            // mesh itself -- its linked .ini files' (NeuvilletteMelusent1's tex.ini shape). A sibling's resource cannot
            // be named across .ini files, so it is declared again in this one under a RemapRef name.
            //
            // A RECOLOUR BEHIND A TOGGLE KEEPS ITS TOGGLE (2026-10-08): an override inside `if $color == 0` is bound
            // after the object's download under the same `if` (bindToggled). A SIBLING's variable cannot be read from
            // this file, so its condition reads a copy of the variable, `$<name>RemapRef` (carryCondition).
            //
            // Files NeedsModelVar and OwnOverridesVar beside the recolours it returns.
            Recolours readRecolours() {
                siblingRefs_.clear();
                bool ownOverrides = false;
                bool needsModel = false;

                // (object, register) -> the recolour bound there; this file's first, which win
                std::map<std::pair<ModObj, std::string>, Recolour> bindings;
                IniFile* iniFile = this->getIniFile();
                const std::string ownName = ctx_.modTypeName();
                if (iniFile != nullptr && ctx_.modTypeHashes() != nullptr && !ownName.empty()) {
                    const IfTemplates& own = iniFile->getIfTemplates();
                    const std::set<std::string> ownVars = declaredVars(own);

                    auto addOverrides = [&](IniFile& ini, const std::function<std::string(const std::string&)>& resourceOf,
                                            bool isOwn) {
                        const IfTemplates& templates = ini.getIfTemplates();
                        std::map<std::string, std::string> renames;
                        for (const auto& [hash, row] : textureOverrides(ini)) {
                            // every object the texture is drawn on: one texture may serve several
                            std::vector<std::pair<ModObj, std::string>> targets;
                            for (const std::string& key : textureKeysOf(*ctx_.modTypeHashes(), ownName, hash)) {
                                std::pair<ModObj, std::string> target = bindingOf(key);
                                if (!target.second.empty()) {
                                    targets.push_back(std::move(target));
                                }
                            }
                            if (targets.empty()) {
                                continue;
                            }

                            const std::string resource = resourceOf(row.value);
                            if (resource.empty()) {
                                continue;
                            }

                            if (isOwn) {
                                ownOverrides = true;

                                // A texture the target draws too is recoloured there by the override itself; only one
                                // the target does not share needs the source's model. And never the FACE's: its override
                                // is carried onto the target's face hash with the face section.
                                const bool drawnObj = std::any_of(targets.begin(), targets.end(),
                                    [](const std::pair<ModObj, std::string>& target) { return target.first.second != FaceObjName; });
                                needsModel = needsModel || (drawnObj && GlobalIniClassifiers::claims(hash) <= 1);
                            }

                            // the override's own `if` blocks, as one condition; one with no .ini form is dropped
                            std::string condition;
                            if (!row.guards.empty()) {
                                const std::optional<std::string> text = row.condition.has_value()
                                    ? IfPredPart::getIfPredStr(*row.condition) : std::nullopt;
                                if (!text.has_value()) {
                                    continue;
                                }
                                condition = *text;
                            }
                            if (!isOwn && !condition.empty()) {
                                std::optional<std::string> renamed = carryCondition(templates, condition, ownVars, renames);
                                condition = renamed.has_value() ? std::move(*renamed) : std::string();
                            }
                            for (const auto& target : targets) {
                                bindings.emplace(target, Recolour{target.first, target.second, resource, condition});
                            }
                        }
                    };

                    addOverrides(*iniFile, [](const std::string& resource) { return resource; }, true);

                    if (drawsMesh(own)) {
                        for (IniFile* linked : iniFile->linkedInis()) {
                            IniFile& sibling = *linked;
                            const IfTemplates& templates = sibling.getIfTemplates();
                            addOverrides(sibling, [&](const std::string& resource) {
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
                            }, false);
                        }
                    }
                }

                variables().setObject(NeedsModelVar, needsModel);
                variables().setObject(OwnOverridesVar, ownOverrides);

                // each object's plain recolours, then its toggled ones, in the order they are bound
                Recolours plain;
                Recolours toggled;
                for (const auto& entry : bindings) {
                    (entry.second.condition.empty() ? plain : toggled).push_back(entry.second);
                }
                plain.insert(plain.end(), toggled.begin(), toggled.end());
                return plain;
            }

            // Whether a `[Key...]` section of 'templates' sets the variable 'var' (lowercased)
            static bool keySets(const IfTemplates& templates, const std::string& var) {
                for (const auto& entry : templates) {
                    if (entry.second == nullptr || !StringTools::startsWith(StringTools::toLower(entry.first), KeySectionPrefix)) {
                        continue;
                    }
                    for (const auto& part : entry.second->parts()) {
                        const auto* content = dynamic_cast<const ContentPart*>(part.get());
                        if (content == nullptr) {
                            continue;
                        }
                        for (const auto& kvp : content->entries()) {
                            if (StringTools::toLower(StringTools::strip(kvp.first)) == "$" + var) {
                                return true;
                            }
                        }
                    }
                }
                return false;
            }

            // A SIBLING override's condition, reading this file's copies of the sibling's variables -- or nothing when
            // one cannot be read here. A variable the sibling declares and one of its key sections sets (a toggle) is
            // carried, as `$<name>RemapRef`; one this file declares itself is read as it is (`$active`).
            static std::optional<std::string> carryCondition(
                    const IfTemplates& sibling, const std::string& condition,
                    const std::set<std::string>& ownVars, std::map<std::string, std::string>& renamed) {
                const std::set<std::string> siblingVars = declaredVars(sibling);
                std::map<std::string, std::string> renames;
                for (const std::string& var : IniNamingTools::varsIn(condition)) {
                    if (renames.count(var) != 0) {
                        continue;
                    }
                    if (siblingVars.count(var) != 0 && keySets(sibling, var)) {
                        renames.emplace(var, var + IniKeywords::RemapRef);
                    } else if (ownVars.count(var) == 0) {
                        return std::nullopt;
                    }
                }

                renamed.insert(renames.begin(), renames.end());
                return IniNamingTools::renameVars(condition, renames);
            }

            // ----------------------------------------------------------------------------------- the adoptions

            // (hash, match_first_index) an object's section carries, or empty
            std::pair<std::string, std::string> objIdentity(const std::string& obj) {
                std::pair<std::string, std::string> id;
                if (!this->objIdentityKVPs) {
                    return id;
                }
                for (const auto& [key, value] : this->objIdentityKVPs(ModObj("", obj))) {
                    if (key == IniKeywords::Hash) {
                        id.first = StringTools::toLower(value);
                    } else if (key == IniKeywords::MatchFirstIndex) {
                        id.second = value;
                    }
                }
                return id;
            }

            // The section of 'templates' carrying 'id', or empty
            static std::string sectionWith(const IfTemplates& templates, const std::pair<std::string, std::string>& id) {
                for (const auto& entry : templates) {
                    if (entry.second == nullptr) {
                        continue;
                    }
                    const std::optional<std::string> hash = entry.second->firstVal(IniKeywords::Hash);
                    const std::optional<std::string> index = entry.second->firstVal(IniKeywords::MatchFirstIndex);
                    if (hash.has_value() && index.has_value()
                            && StringTools::toLower(std::string(StringTools::strip(*hash))) == id.first
                            && std::string(StringTools::strip(*index)) == id.second) {
                        return entry.first;
                    }
                }
                return std::string();
            }

            // AN OBJECT DRAWN FROM A SIBLING .INI IS ADOPTED BY THE FILE THAT BINDS THE BUFFERS (2026-10-12). The
            // objects of THIS file that a sibling binding the buffers adopts (IniFile::givenAway, over the files already
            // read) -- found by hash AND index, so one with no index row is found by nothing
            void fileGivenAway(std::vector<std::string>& givenAway) {
                IniFile* iniFile = this->getIniFile();
                if (iniFile == nullptr) {
                    return;
                }
                std::vector<IniFile::Identity> identities;
                for (const std::string& obj : drawnObjs_) {
                    const std::pair<std::string, std::string> id = objIdentity(obj);
                    identities.push_back(id.first.empty() || id.second.empty() ? IniFile::Identity{}
                        : IniFile::Identity{{IniKeywords::Hash, id.first}, {IniKeywords::MatchFirstIndex, id.second}});
                }
                for (std::size_t i : iniFile->givenAway(identities, [this](IniFile& ini) { return bindsPosition(ini); })) {
                    if (std::find(givenAway.begin(), givenAway.end(), drawnObjs_[i]) == givenAway.end()) {
                        givenAway.push_back(drawnObjs_[i]);
                    }
                }
            }

            // The objects this file adopts: asked of the sibling exactly as its fileGivenAway asks it. An object whose
            // sections an earlier adoption already brings is left to it.
            std::vector<GIMISteps::Adoption> readAdoptions() {
                std::vector<GIMISteps::Adoption> adoptions;
                IniFile* iniFile = this->getIniFile();
                if (iniFile == nullptr || !this->objIdentityKVPs || !bindsPosition(*iniFile)) {
                    return adoptions;
                }

                const IfTemplates& own = iniFile->getIfTemplates();
                std::set<std::string> taken;
                for (const std::string& obj : drawnObjs_) {
                    const std::pair<std::string, std::string> id = objIdentity(obj);
                    if (id.first.empty() || id.second.empty() || !sectionWith(own, id).empty()) {
                        continue;
                    }

                    for (IniFile* linked : iniFile->linkedInis()) {
                        IniFile& sibling = *linked;
                        const std::string root = sectionWith(sibling.getIfTemplates(), id);
                        if (root.empty() || !sibling.getFile().has_value() || !adoptable(sibling, root, own)) {
                            continue;
                        }
                        auto graph = sibling.sectionGraph(root);
                        if (std::any_of(graph.sections().begin(), graph.sections().end(),
                                        [&taken](const auto& entry) { return taken.count(entry.first) != 0; })) {
                            continue;
                        }
                        for (const auto& entry : graph.sections()) {
                            taken.insert(entry.first);
                        }
                        adoptions.push_back(GIMISteps::Adoption{obj, root, *sibling.getFile()});
                        break;
                    }
                }
                return adoptions;
            }

            // Whether 'obj' is adopted (AdoptedVar)
            bool adopted(const std::string& obj) {
                const auto* adoptions = variables().find<std::vector<GIMISteps::Adoption>>(GIMISteps::AdoptedVar);
                return adoptions != nullptr && std::any_of(adoptions->begin(), adoptions->end(),
                    [&obj](const GIMISteps::Adoption& adoption) { return adoption.obj == obj; });
            }

            // The sibling's sections of each adoption, renamed (adoptedCopies), copied into the object's graph by a
            // GraphCreate -- after the .ini is classified, so nothing is put in the .ini for the classifier
            EachGroup::GroupEdits adopt() {
                EachGroup::GroupEdits result;
                adoptedRefs_.clear();
                adoptedGraphs_.clear();
                adoptedSections_.clear();

                IniFile* iniFile = this->getIniFile();
                const auto* adoptions = variables().find<std::vector<GIMISteps::Adoption>>(GIMISteps::AdoptedVar);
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
                        GraphCreate<>::GraphId(0, "", adoption.obj), adoptedGraphs_.back().get()));
                }
                return result;
            }

            // ----------------------------------------------------------------------------------- the file rules

            // the sections of the .ini sorted into 'modObj', or none
            std::vector<std::string> sectionsIn(const ModObj& modObj) {
                auto found = this->sectionTargets().find(modObj);
                return found == this->sectionTargets().end() ? std::vector<std::string>() : found->second;
            }

            // A TEXTURE A PLAIN RECOLOUR REPLACES IS NEVER REFERENCED: the recolour is bound in its place
            static Files notRecoloured(Files files, const Recolours& recolours) {
                for (const Recolour& recolour : recolours) {
                    if (recolour.condition.empty()) {
                        drop(files, recolour.obj.second, recolour.reg);
                    }
                }
                return files;
            }

            // AN OBJECT THE MOD LEAVES UNDRAWN GETS NO DOWNLOAD (2026-10-10). A mod that carries the character's
            // buffers and skips its index buffer (`handling = skip`) draws exactly the objects it writes a section for;
            // the game's index buffer drawn over the MOD's vertices is shards. A mod that does not skip keeps them.
            Files notUndrawn(Files files) {
                IniFile* iniFile = this->getIniFile();
                const std::vector<std::string> ibSections = sectionsIn(ModObj("", "ib"));
                if (iniFile == nullptr || !targetsBindSomething() || sectionsIn(ModObj("", "position")).empty()
                        || ibSections.empty()) {
                    return files;
                }

                // through `run =` and in any branch: a merged master skips inside its CommandList<Char>IB
                bool skips = false;
                for (const std::string& name : ibSections) {
                    auto graph = iniFile->sectionGraph(name);
                    for (const auto& handling : GraphCollect<>::rowsOf(graph, IniKeywords::Handling)) {
                        skips = skips || StringTools::equalsIgnoreCase(handling.value, "skip");
                    }
                }
                if (!skips) {
                    return files;
                }

                for (const std::string& obj : drawnObjs_) {
                    if (sectionsIn(ModObj("", obj)).empty() && !adopted(obj)) {
                        drop(files, obj);
                    }
                }
                return files;
            }

            // A FILE WHOSE MESH A SIBLING BINDS GETS NONE OF THE MODEL'S DOWNLOADS (2026-10-11): when a sibling binds
            // this character's position buffer, this file keeps only its own objects.
            Files notSiblingSupplied(Files files) {
                if (!targetsBindSomething() || !sectionsIn(ModObj("", "position")).empty() || !siblingBindsPosition()) {
                    return files;
                }

                for (const std::string& kind : {"blend", "position", "texcoord"}) {
                    drop(files, kind);
                }
                for (const std::string& obj : drawnObjs_) {
                    if (sectionsIn(ModObj("", obj)).empty()) {
                        drop(files, obj);
                    }
                }
                return files;
            }

            // A DOWNLOADED IB IS NEEDED ONLY IN A STATE THAT DRAWS WITHOUT THE MOD'S OWN (2026-10-11). Per object, over
            // every value of the mod's variables:
            //
            //   drawn without the mod's ib  =  !ib && (draws || (vb0 && !skip))
            //
            // Only when that can hold is the ib download kept; when the object cannot be drawn in ANY state its texture
            // downloads go too. Z3 does not know a toggle's range, so this only ever drops a download no state needs.
            Files notUnneeded(Files files) {
                IniFile* iniFile = this->getIniFile();
                const std::vector<std::string> positionSections = sectionsIn(ModObj("", "position"));

                // a mod with no position section of its own is drawn from the DOWNLOADED model and needs them all
                if (iniFile == nullptr || !targetsBindSomething() || positionSections.empty()) {
                    return files;
                }

                Z3Context& z3 = *iniFile->getZ3Ctx();
                auto anyOfRows = [&](const auto& rows, const std::function<bool(const std::string&)>& accept,
                                     Z3Predicate& result) {
                    for (const auto& value : rows) {
                        if (!accept(value.value)) {
                            continue;
                        }
                        if (!value.condition.has_value()) {
                            return true;
                        }
                        result = result | *value.condition;
                    }
                    return false;
                };
                auto anyOf = [&](const std::vector<std::string>& sections, const std::string& key,
                                 const std::function<bool(const std::string&)>& accept) {
                    Z3Predicate result = Z3Predicate::falseValue(z3);
                    for (const std::string& name : sections) {
                        auto graph = iniFile->sectionGraph(name);
                        if (anyOfRows(GraphCollect<>::rowsOf(graph, key), accept, result)) {
                            return Z3Predicate::trueValue(z3);
                        }
                    }
                    return result;
                };
                // an adopted object's sections are in its graph, not in the .ini
                auto anyOfGraph = [&](Graph& graph, const std::string& key, const std::function<bool(const std::string&)>& accept) {
                    Z3Predicate result = Z3Predicate::falseValue(z3);
                    if (anyOfRows(GraphCollect<>::rowsOf(graph, key), accept, result)) {
                        return Z3Predicate::trueValue(z3);
                    }
                    return result;
                };
                auto any = [](const std::string&) { return true; };
                auto isSkip = [](const std::string& value) { return StringTools::equalsIgnoreCase(value, "skip"); };

                const std::vector<std::string> ibSections = sectionsIn(ModObj("", "ib"));
                const Z3Predicate vb0 = anyOf(positionSections, IniKeywords::Vb0, any);
                const Z3Predicate sharedDraws = anyOf(ibSections, IniKeywords::DrawIndexed, any) | anyOf(ibSections, "draw", any);
                const Z3Predicate sharedSkip = anyOf(ibSections, IniKeywords::Handling, isSkip);

                for (const std::string& obj : drawnObjs_) {
                    const ModObj modObj("", obj);
                    const bool hasFiles = std::any_of(files.begin(), files.end(), [&](const File& file) { return file.obj == obj; });
                    const std::vector<std::string> sections = sectionsIn(modObj);
                    Graph* adoptedGraph = adopted(obj) ? this->getCommandGraph(modObj) : nullptr;
                    if (!hasFiles || (sections.empty() && adoptedGraph == nullptr)) {
                        continue;
                    }
                    auto objAnyOf = [&](const std::string& key, const std::function<bool(const std::string&)>& accept) {
                        return adoptedGraph != nullptr ? anyOfGraph(*adoptedGraph, key, accept) : anyOf(sections, key, accept);
                    };

                    const Z3Predicate ib = objAnyOf(IniKeywords::Ib, any);
                    const Z3Predicate draws = sharedDraws | objAnyOf(IniKeywords::DrawIndexed, any) | objAnyOf("draw", any);
                    const Z3Predicate skip = sharedSkip | objAnyOf(IniKeywords::Handling, isSkip);
                    const Z3Predicate gameDraws = vb0 & !skip;

                    if (!(ib | draws | gameDraws).isSatisfiable()) {
                        drop(files, obj);
                    } else if (!(!ib & (draws | gameDraws)).isSatisfiable()) {
                        drop(files, obj, IniKeywords::Ib);
                    }
                }
                return files;
            }

            // A FILE WITH NOTHING OF THE CHARACTER TO REMAP GETS NO DOWNLOADS: a file that only overrides UI icons,
            // watches the position hash, or recolours a texture the target draws too, drew a second vanilla model over
            // the real mod. So does a recolour whose mesh a SIBLING .ini draws.
            bool nothingToRemap() {
                const bool* needsModel = variables().find<bool>(NeedsModelVar);
                const bool* ownOverrides = variables().find<bool>(OwnOverridesVar);
                return !targetsBindSomething()
                    && (needsModel == nullptr || !*needsModel
                        || (ownOverrides != nullptr && *ownOverrides && siblingDrawsMesh()));
            }

            bool recolourOnly() {
                const bool* only = variables().find<bool>(RecolourOnlyVar);
                return only != nullptr && *only;
            }

            // ----------------------------------------------------------------------------------- invent, fill

            // the download record of 'file': the resource it is declared as, where it is fetched from, what it is saved as
            GIMISteps::Download recordOf(const File& file) {
                GIMISteps::Download download;
                download.obj = ModObj("", file.obj);
                download.reg = file.reg;
                download.name = file.name;
                download.resource = file.reference(ctx_.modTypeName());
                download.keys = file.resourceKVPs;
                download.url = file.url();
                download.file = file.fixedName();
                return download;
            }

            // the files to reference: none when downloads are off
            const Files* referencedFiles() {
                IniFile* iniFile = this->getIniFile();
                if (iniFile == nullptr || iniFile->downloadMode == DownloadMode::Disabled) {
                    return nullptr;
                }
                return variables().find<Files>(FilesVar);
            }

            // AN OBJECT THE MOD HAS NO SECTION FOR gets one carrying what matches its draw and the references to its
            // files, in the order the parser always wrote them -- the first reference, what identifies the object at
            // the front, then each later one at the front (once per section) or after the rest. The section is added
            // to the .ini, and the object's graph is the section itself, so the recolour bindings after this edit it.
            EachGroup::GroupEdits invent() {
                DownloadList invented;
                const Files* files = referencedFiles();
                if (files != nullptr) {
                    const std::string modName = ctx_.modTypeName();
                    for (const auto& [modObj, objFiles] : byObj(*files)) {
                        Graph* graph = this->getCommandGraph(modObj);
                        if (graph == nullptr || !graph->isEmpty() || objFiles.empty()) {
                            continue;
                        }
                        const KVPs identity = classifier_->identityOf(modObj, modName);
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

                        const std::string name = IniNamingTools::getTextureOverrideRemapFix(modObj.first, modObj.second, modName);
                        Section* section = ctx_.addSection(name,
                            std::make_unique<Section>(std::vector<std::unique_ptr<IfTemplatePart>>{}, this->config().runConfig, name));
                        if (section == nullptr) {
                            continue;
                        }
                        section->addKVPsToFront(lines);
                        graph->build(std::unordered_map<std::string, Section*>{{name, section}}, std::vector<std::string>{name});
                    }
                }
                variables().setObject(InventedVar, std::move(invented));
                return EachGroup::GroupEdits{};
            }

            // EACH GAME FILE REFERENCED WHERE THE MOD LEAVES IT OUT (a RegFillMissing): once at the top of each section
            // that does not bind its register (a texture, an index buffer), or on every part that lacks it (a buffer,
            // with its keys). An object invent gave a section is left alone. Files DownloadsVar -- these, then the
            // invented ones -- for the fixer to declare and fetch.
            EachGroup::GroupEdits fill() {
                EachGroup::GroupEdits result;
                fills_.clear();
                fillParts_.clear();

                const Files* files = referencedFiles();
                if (files == nullptr) {
                    return result;
                }
                DownloadList invented = input<DownloadList>({variables().value(InventedVar)}, 0);
                auto wasInvented = [&invented](const ModObj& modObj) {
                    return std::any_of(invented.begin(), invented.end(),
                                       [&modObj](const GIMISteps::Download& download) { return download.obj == modObj; });
                };

                DownloadList referenced;
                GraphGroupEdit<>::IniEdits perObj;
                perObj.edits = {};
                auto addFill = [&](const ModObj& modObj, const std::string& reg, KVPs kvps, bool perSection,
                                   std::vector<std::string> coverRegs) {
                    const RegFillMissingMode mode = perSection ? RegFillMissingMode::TopdownCover : RegFillMissingMode::FillMissing;
                    auto fill = std::make_unique<RegFillMissing<>>(
                        reg, RegFillMissing<>::makeFillMissing(std::move(kvps), perSection), mode, true);
                    fill->coverOnlyUncovered = perSection;
                    // a file referenced per part goes on every part that lacks it, each branch included
                    fill->everyMissingPart = !perSection;
                    fill->coverRegs = std::move(coverRegs);
                    fillParts_.push_back(std::make_unique<GraphPartEdit<>>(fill.get()));
                    perObj.edits[modObj].push_back(fillParts_.back().get());
                    fills_.push_back(std::move(fill));
                };

                for (const auto& [modObj, objFiles] : byObj(*files)) {
                    Graph* graph = this->getCommandGraph(modObj);
                    if (graph == nullptr || wasInvented(modObj) || graph->isEmpty()) {
                        continue;
                    }

                    // The textures of an object with cover registers are ONE set: a section binding any cover register
                    // brings its own, one binding none gets all of them. So they are one fill, referenced in the order
                    // separate fills to the front would leave them (the last one first), where the LAST one's goes.
                    std::string setReg;
                    KVPs setKVPs;
                    std::vector<std::string> setCovers;
                    std::string lastSetReg;
                    for (const File* file : objFiles) {
                        if (file->perSection && !file->covers.empty()) {
                            lastSetReg = file->reg;
                        }
                    }

                    for (const File* file : objFiles) {
                        GIMISteps::Download download = recordOf(*file);
                        if (file->perSection && !file->covers.empty()) {
                            if (setReg.empty()) {
                                setReg = file->reg;
                            }
                            setKVPs.insert(setKVPs.begin(), {file->reg, download.resource});
                            for (const std::string& cover : file->covers) {
                                if (cover != setReg && std::find(setCovers.begin(), setCovers.end(), cover) == setCovers.end()) {
                                    setCovers.push_back(cover);
                                }
                            }
                            if (file->reg != setReg && std::find(setCovers.begin(), setCovers.end(), file->reg) == setCovers.end()) {
                                setCovers.push_back(file->reg);
                            }
                            referenced.push_back(std::move(download));
                            if (file->reg == lastSetReg) {
                                addFill(modObj, setReg, std::move(setKVPs), true, std::move(setCovers));
                            }
                            continue;
                        }

                        KVPs kvps{{file->reg, download.resource}};
                        if (!file->perSection) {
                            kvps.insert(kvps.end(), file->refKVPs.begin(), file->refKVPs.end());
                        }
                        addFill(modObj, file->reg, std::move(kvps), file->perSection, file->covers);
                        referenced.push_back(std::move(download));
                    }
                }
                result.edits.push_back(std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(perObj)}));

                referenced.insert(referenced.end(), std::make_move_iterator(invented.begin()), std::make_move_iterator(invented.end()));
                variables().setObject(GIMISteps::DownloadsVar, std::move(referenced));
                return result;
            }

            // ----------------------------------------------------------------------------------- the recolours bound

            // the object's entry section: where its downloads are bound
            std::string rootOf(const ModObj& modObj) {
                Graph* graph = this->getCommandGraph(modObj);
                return (graph == nullptr || graph->isEmpty() || graph->roots().empty()) ? std::string() : graph->roots().front();
            }

            // a RegIfTemplateAdd of 'parts' at the top of the entry section 'root' of 'modObj', added to 'perObj'
            void addAtTop(GraphGroupEdit<>::IniEdits& perObj, const ModObj& modObj, const std::string& root,
                          std::vector<std::unique_ptr<IfTemplatePart>> parts) {
                recolourTemplates_.push_back(std::make_unique<Section>(std::move(parts), this->config().runConfig, root));
                auto add = std::make_unique<RegIfTemplateAdd<>>(recolourTemplates_.back().get(), RegIfTemplateAdd<>::Position::Top);
                add->sectionFilter = [root](const std::string& name, const Section&) { return name == root; };
                recolourParts_.push_back(std::make_unique<GraphPartEdit<>>(add.get()));
                perObj.edits[modObj].push_back(recolourParts_.back().get());
                recolourAdds_.push_back(std::move(add));
            }

            // THE RECOLOURS ARE BOUND AT THE TOP OF THE OBJECT'S ENTRY SECTION (2026-11-16), where a download is bound
            // too: a GIMI TextureOverride binds for its whole draw, and one the mod wrote itself that binds the register
            // as well keeps the last word. A plain recolour is a RegIfTemplateAdd of its line, each object's in one block.
            EachGroup::GroupEdits bindPlain() {
                EachGroup::GroupEdits result;
                const auto* recolours = variables().find<Recolours>(GIMISteps::RecoloursVar);
                if (recolours == nullptr) {
                    return result;
                }

                std::vector<std::pair<ModObj, KVPs>> plainOf;
                for (const Recolour& recolour : *recolours) {
                    if (!recolour.condition.empty()) {
                        continue;
                    }
                    const ModObj modObj(recolour.obj.first, recolour.obj.second);
                    auto found = std::find_if(plainOf.begin(), plainOf.end(), [&](const auto& e) { return e.first == modObj; });
                    if (found == plainOf.end()) {
                        plainOf.emplace_back(modObj, KVPs{});
                        found = std::prev(plainOf.end());
                    }
                    found->second.emplace_back(recolour.reg, recolour.resource);
                }

                GraphGroupEdit<>::IniEdits plain;
                plain.edits = {};
                for (auto& [modObj, kvps] : plainOf) {
                    const std::string root = rootOf(modObj);
                    if (root.empty()) {
                        continue;
                    }
                    std::vector<std::unique_ptr<IfTemplatePart>> parts;
                    parts.push_back(std::make_unique<ContentPart>(kvps, 0));
                    addAtTop(plain, modObj, root, std::move(parts));
                }
                result.edits.push_back(std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(plain)}));
                return result;
            }

            // A TOGGLED RECOLOUR REPLACES THE OBJECT'S DOWNLOAD FOR ITS REGISTER -- only where there is one: the
            // download the fills referenced, read off the entry section's first part (before bindPlain adds to it). A
            // register with no download there is one the mod binds itself, which a `this =` never reaches on the source
            // either.
            std::vector<Toggled> toggledBound(const Recolours& recolours) {
                std::vector<Toggled> result;
                for (const Recolour& recolour : recolours) {
                    if (recolour.condition.empty()) {
                        continue;
                    }
                    const ModObj modObj(recolour.obj.first, recolour.obj.second);
                    const std::string root = rootOf(modObj);
                    Graph* objGraph = this->getCommandGraph(modObj);
                    Section* section = (root.empty() || objGraph == nullptr) ? nullptr : objGraph->getSection(root, false);
                    auto* first = (section == nullptr || section->parts().empty())
                                ? nullptr : dynamic_cast<ContentPart*>(section->parts().front().get());
                    if (first == nullptr) {
                        continue;
                    }
                    for (const std::string& val : first->getVals(recolour.reg)) {
                        const std::string stripped(StringTools::strip(val));
                        if (StringTools::endsWith(stripped, IniKeywords::RemapDL)) {
                            result.push_back(Toggled{recolour, stripped});
                            break;
                        }
                    }
                }
                return result;
            }

            // Each toggled recolour of ToggledBoundVar in place of its download: a RegRemove of the download line, and a
            // RegIfTemplateAdd of the download first, then the recolour under the override's own `if` blocks --
            //
            //     ps-t1 = Resource<Mod>HeadDiffuseRemapDL
            //     if $colorRemapRef == 0
            //         ps-t1 = ResourceHuTaoCherryHeadDiffuseRemapRef
            //     endif
            EachGroup::GroupEdits bindToggled() {
                EachGroup::GroupEdits result;
                const auto* toggled = variables().find<std::vector<Toggled>>(ToggledBoundVar);
                if (toggled == nullptr || toggled->empty()) {
                    return result;
                }
                if (recolourZ3_ == nullptr) {
                    recolourZ3_ = std::make_unique<Z3Context>();
                }

                std::vector<std::pair<ModObj, std::vector<const Toggled*>>> byObject;
                for (const Toggled& binding : *toggled) {
                    const ModObj modObj(binding.recolour.obj.first, binding.recolour.obj.second);
                    auto found = std::find_if(byObject.begin(), byObject.end(), [&](const auto& e) { return e.first == modObj; });
                    if (found == byObject.end()) {
                        byObject.emplace_back(modObj, std::vector<const Toggled*>{});
                        found = std::prev(byObject.end());
                    }
                    found->second.push_back(&binding);
                }

                GraphGroupEdit<>::IniEdits perObj;
                perObj.edits = {};
                for (const auto& [modObj, bindings] : byObject) {
                    const std::string root = rootOf(modObj);
                    KVPs downloaded;
                    std::vector<std::pair<std::string, KVPs>> groups;
                    std::vector<std::pair<std::string, std::optional<RegRemove<>::RemoveKeyCheck>>> removals;
                    for (const Toggled* binding : bindings) {
                        const Recolour& recolour = binding->recolour;
                        removals.emplace_back(recolour.reg, RegRemove<>::RemoveKeyCheck(
                            [downloadName = binding->download](long long, const std::string& val) {
                                return std::string(StringTools::strip(val)) == downloadName;
                            }));
                        downloaded.emplace_back(recolour.reg, binding->download);

                        auto group = std::find_if(groups.begin(), groups.end(),
                            [&recolour](const auto& g) { return g.first == recolour.condition; });
                        if (group == groups.end()) {
                            groups.emplace_back(recolour.condition, KVPs{});
                            group = std::prev(groups.end());
                        }
                        group->second.emplace_back(recolour.reg, recolour.resource);
                    }

                    auto remove = std::make_unique<RegRemove<>>(std::move(removals));
                    recolourParts_.push_back(std::make_unique<RegPartEdit<>>(remove.get(),
                        [root](const std::string& name) { return name == root; }));
                    perObj.edits[modObj].push_back(recolourParts_.back().get());
                    recolourRemoves_.push_back(std::move(remove));

                    std::vector<std::unique_ptr<IfTemplatePart>> parts;
                    parts.push_back(std::make_unique<ContentPart>(downloaded, 0));
                    for (const auto& [condition, binds] : groups) {
                        const int depth = condition.empty() ? 0 : 1;
                        if (depth > 0) {
                            parts.push_back(std::make_unique<IfPredPart>(
                                IfPredPartTypeTools::getName(IfPredPartType::If) + " " + condition, IfPredPartType::If, *recolourZ3_));
                        }
                        parts.push_back(std::make_unique<ContentPart>(binds, depth));
                        if (depth > 0) {
                            parts.push_back(std::make_unique<IfPredPart>(
                                IfPredPartTypeTools::getName(IfPredPartType::EndIf), IfPredPartType::EndIf, *recolourZ3_));
                        }
                    }
                    addAtTop(perObj, modObj, root, std::move(parts));
                }
                result.edits.push_back(std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(perObj)}));
                return result;
            }

            // ----------------------------------------------------------------------------------- declareRefs

            // The resources of a linked .ini this file binds -- the recolours it binds, plain or in place of a
            // download, and what an adopted section needs -- for the fix to declare after the downloads
            Refs declareRefs() {
                textureBindings_.clear();
                if (const auto* recolours = variables().find<Recolours>(GIMISteps::RecoloursVar)) {
                    for (const Recolour& recolour : *recolours) {
                        if (recolour.condition.empty()) {
                            textureBindings_[ModObj(recolour.obj.first, recolour.obj.second)].emplace_back(recolour.reg, recolour.resource);
                        }
                    }
                }
                if (const auto* toggled = variables().find<std::vector<Toggled>>(ToggledBoundVar)) {
                    for (const Toggled& binding : *toggled) {
                        const Recolour& recolour = binding.recolour;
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

            // ----------------------------------------------------------------------------------- recolourDraw

            // A RECOLOUR HAS NONE OF THE SECTIONS THAT TURN THE GAME'S DRAW OFF (2026-10-07). A mod that draws its own
            // mesh skips the character's draw call (`handling = skip` on its ib) and raises the vertex limit; the fix
            // copies both onto the target's hashes. A recolour carries neither, so without these the target's model
            // drew through the downloaded one. Invented the way a mod writes them.
            void inventSection(const ModObj& modObj, const std::string& suffix, const KVPs& extra) {
                Graph* graph = this->getCommandGraph(modObj);
                if (graph == nullptr || !graph->isEmpty() || !this->objIdentityKVPs) {
                    return;
                }

                KVPs kvps = this->objIdentityKVPs(modObj);
                if (kvps.empty()) {
                    return;
                }
                kvps.insert(kvps.end(), extra.begin(), extra.end());

                const std::string name = "TextureOverride" + ctx_.modTypeName() + suffix;
                if (ctx_.getSection(name) != nullptr) {
                    return;
                }
                Section* section = ctx_.addSection(name,
                    std::make_unique<Section>(std::vector<std::unique_ptr<IfTemplatePart>>{}, this->config().runConfig, name));
                section->addKVPsToFront(kvps);
                graph->build(std::unordered_map<std::string, Section*>{{name, section}}, std::vector<std::string>{name});
            }

        protected:
            std::vector<std::string> hashKeysOf(const std::string& hash) override {
                auto* hashes = ctx_.modTypeHashes();
                const std::string ownName = ctx_.modTypeName();
                if (hashes == nullptr || ownName.empty()) {
                    return {""};
                }
                std::optional<std::vector<std::string>> key = hashes->getKey(
                    StringTools::toLower(StringTools::strip(hash)), ctx_.version(),
                    std::vector<std::optional<std::string>>{ownName, std::nullopt}, false);
                return {(!key.has_value() || key->empty()) ? std::string() : key->back()};
            }

        private:
            std::vector<std::string> drawnObjs_;
            Files files_;
            int positionStride_;
            long long vertexCount_;
            Classifier* classifier_ = nullptr;     // owned by the base (ownClassifier)
            std::vector<std::shared_ptr<void>> kept_;

            // what the adoptions copy the sections from, kept as long as the parser: the copies first, so the graphs
            // borrowing them go before them
            std::vector<std::unique_ptr<Section>> adoptedSections_;
            std::vector<std::unique_ptr<Graph>> adoptedGraphs_;

            // what the fills are built from
            std::vector<std::unique_ptr<RegFillMissing<>>> fills_;
            std::vector<std::unique_ptr<GraphPartEdit<>>> fillParts_;

            // what the recolour edits are built from; the context first, so the templates' `if` parts go before it
            std::unique_ptr<Z3Context> recolourZ3_;
            std::vector<std::unique_ptr<Section>> recolourTemplates_;
            std::vector<std::unique_ptr<RegIfTemplateAdd<>>> recolourAdds_;
            std::vector<std::unique_ptr<RegRemove<>>> recolourRemoves_;
            std::vector<std::unique_ptr<GraphGroupEdit<>::PartEdit>> recolourParts_;
    };


    IniParseBuilder::Factory GIMIClassicParser::bindingParser(Table table, Rewrite rewrite) {
        // FOUR kinds of mod object:
        //
        //  * the drawn objects all share one 'ib' and are told apart by the match_first_index that follows it -- each
        //    keyed by the last two index columns of its own Indices row, (component, object)
        //  * blend/position/texcoord are each named outright by their own hash
        //  * ("", "ib") is the section carrying the 'ib' hash and NO match_first_index at all -- the shared draw call.
        //    With "ib" in BOTH maps, a part whose index matches resolves to a drawn object, and one with no index falls
        //    through to the hash-only entry (GIMISectionClassifier::classify)
        //  * ("", "other") and ("", "face") are each named by a hash of their own, like the buffers
        std::vector<ModObj> ibModObjs;
        for (const std::string& obj : table.drawnObjs) {
            ibModObjs.emplace_back("", obj);
        }

        const std::vector<std::pair<std::string, ModObj>> hashOnlyObjs = {
            {IbHashKey, {"", "ib"}},
            {BlendHashKey, {"", "blend"}},
            {PositionHashKey, {"", "position"}},
            {TexcoordHashKey, {"", "texcoord"}},
            {DrawHashKey, {"", "other"}},
            {FaceDiffuseHashKey, {"", FaceObjName}}};

        std::vector<ModObj> modObjs = ibModObjs;
        for (const auto& entry : hashOnlyObjs) {
            if (std::find(modObjs.begin(), modObjs.end(), entry.second) == modObjs.end()) {
                modObjs.push_back(entry.second);
            }
        }

        Classifier::IndexModObjs indexModObjs;
        for (const ModObj& modObj : ibModObjs) {
            indexModObjs.emplace(Classifier::IndexKey(modObj.first, modObj.second), modObj);
        }

        const std::unordered_map<std::string, ModObj> hashKeyOnlyToModObj(hashOnlyObjs.begin(), hashOnlyObjs.end());
        const std::unordered_map<std::string, Classifier::IndexModObjs> indexKeyToModObj = {{IbHashKey, std::move(indexModObjs)}};
        const long long vertexCount = DownloadTools::vertexCountOf(VertexCountVersion, ModTypeIdTools::getName(table.modTypeId), "");
        Files tableFiles = files(table);

        return [modObjs, hashKeyOnlyToModObj, indexKeyToModObj, table, tableFiles, vertexCount, rewrite](
                   IniFile* iniFile, std::optional<int> fileModTypeId) {
            auto parser = std::make_shared<Parser>(iniFile, fileModTypeId, modObjs, hashKeyOnlyToModObj, indexKeyToModObj,
                                                   table, tableFiles, vertexCount);
            Steps steps = parser->list();
            if (rewrite) {
                Parser* raw = parser.get();
                steps = rewrite(std::move(steps), [raw](std::shared_ptr<void> object) { raw->keepAlive(std::move(object)); });
            }
            parser->setList(steps);
            return std::shared_ptr<BaseIniParser<>>(parser);
        };
    }


    // ============================================================================================== THE LIST
    //
    // A classic character's parser: a plain parser (TemplateParser, which only owns what the list borrows) whose
    // classifier is the default one, and ONE list of the library's edits. A DECISION is a GraphVarApply (its inputs,
    // the rule, the variable it files); an EDIT builds library edits from those variables when it runs. The rules
    // read the rows the collect files (IniParseRows::Objs), as Tools/Misc/Prototypes/amberList.py does.
    IniParseBuilder::Factory GIMIClassicParser::parser(Table table, Rewrite rewrite) {
        if (!table.components.empty()) {
            return componentParser(std::move(table), std::move(rewrite));      // a skin of several components
        }
        const Files tableFiles = files(table);

        // The objects: the drawn ones by ib + match_first_index, the rest by a hash type of their own -- a texture's
        // included, so a texture override is an object too (the fix remaps its hash)
        std::vector<ModObj> drawn;
        for (const std::string& obj : table.drawnObjs) {
            drawn.emplace_back("", obj);
        }
        const std::vector<std::pair<std::string, ModObj>> hashObjects = {
            {IbHashKey, {"", "ib"}}, {BlendHashKey, {"", "blend"}}, {PositionHashKey, {"", "position"}},
            {TexcoordHashKey, {"", "texcoord"}}, {DrawHashKey, {"", "other"}}, {FaceDiffuseHashKey, {"", FaceObjName}}};

        std::vector<ModObj> textures;
        for (const auto& [key, obj] : Data::getHashKeyOnlyToModObj()) {
            const bool named = std::any_of(hashObjects.begin(), hashObjects.end(), [&key](const auto& e) { return e.first == key; });
            if (StringTools::startsWith(key, TexKeyPrefix) && !named) {
                textures.push_back(obj);
            }
        }
        std::sort(textures.begin(), textures.end());

        std::vector<ModObj> objs = drawn;
        for (const auto& entry : hashObjects) {
            objs.push_back(entry.second);
        }
        objs.insert(objs.end(), textures.begin(), textures.end());

        return [table, tableFiles, rewrite, drawn, hashObjects, textures, objs](IniFile* iniFile, std::optional<int> modTypeId) {
            using Row = IniParseData::CollectedRow;
            using GraphId = Step::GraphId;
            using Fill = RegFillMissing<>;
            using PartEdits = GraphGroupEdit<>::IniEdits;

            const ModObj IB("", "ib"), BLEND("", "blend"), POSITION("", "position"), TEXCOORD("", "texcoord"),
                         FACE("", FaceObjName);
            const std::string AdoptionsVar = "adoptions";

            auto parser = std::make_shared<TemplateParser>(iniFile, modTypeId, objs);
            TemplateParser* p = parser.get();
            IniParseContext<>* ctx = p->ctx();
            const std::string source = ctx->modTypeName();
            Z3Context* z3 = ctx->z3Ctx();
            p->disjointModObjs = false;                // one section may name several objects (see RaidenParser)

            // ---- the classifier: the default one, with this character's names for the shared objects; a hash lookup
            //      only among its own rows (a YelanTranquil section in a Yelan mod's folder is not hers)
            Classifier* classifier = &p->ownClassifier(Classifier::buildDefaultClassifier(
                ctx->modTypeHashes(), ctx->modTypeIndices(), ctx->version()));
            for (const auto& [key, obj] : hashObjects) {
                classifier->hashKeyOnlyToModObj[key] = obj;
            }
            if (!source.empty()) {
                classifier->setHashNonVersionVals({source, std::nullopt});
            }

            // what the mod writes for each object, each line with the `if` it sits under
            auto rows = [p](const ModObj& obj, const std::string& key) {
                std::vector<const Row*> found;
                for (const Row& row : p->parseData().collected(IniParseRows::Objs)) {
                    if (row.graphId.iniIndex == 0 && row.graphId.modObj == obj
                            && (key.empty() || StringTools::toLower(std::string(StringTools::strip(row.key))) == key)) {
                        found.push_back(&row);
                    }
                }
                return found;
            };
            auto filesOf = [](const Files& files, const ModObj& obj) {
                std::vector<const File*> found;
                for (const File& file : files) {
                    if (file.component == obj.first && file.obj == obj.second) {
                        found.push_back(&file);
                    }
                }
                return found;
            };

            // whether a file binds her position buffer: a section whose hash is her position, binding a vb0
            auto bindsPosition = [classifier](IniFile& ini) {
                for (const auto& [name, section] : ini.getIfTemplates()) {
                    const std::optional<std::string> hash = section == nullptr ? std::nullopt : section->firstVal(IniKeywords::Hash);
                    const std::optional<ModObj> obj = !hash.has_value() ? std::nullopt
                        : classifier->hashOnlyModObj(StringTools::toLower(std::string(StringTools::strip(*hash))));
                    if (obj.has_value() && obj->second == "position") {
                        auto graph = ini.sectionGraph(name);
                        if (!GraphCollect<>::rowsOf(graph, IniKeywords::Vb0).empty()) {
                            return true;
                        }
                    }
                }
                return false;
            };

            // ---- AN OBJECT DRAWN FROM A LINKED .INI MOVES TO THE FILE THAT BINDS THE BUFFERS: adopted there, given
            //      away here (IniFile::adoptions / givenAway). An object is found by what its section carries: its
            //      classifier's identityOf
            auto identityKVPs = [classifier, source](const ModObj& obj) { return classifier->identityOf(obj, source); };

            // what may be adopted: a drawn object, found by its hash AND index -- one with no index row by nothing
            std::vector<ModObj> adoptable = drawn;
            auto identities = [adoptable, identityKVPs]() {
                std::vector<IniFile::Identity> found;
                for (const ModObj& obj : adoptable) {
                    IniFile::Identity id = identityKVPs(obj);
                    const bool indexed = std::any_of(id.begin(), id.end(), [](const auto& kvp) { return kvp.first == IniKeywords::MatchFirstIndex; });
                    found.push_back(indexed ? std::move(id) : IniFile::Identity{});
                }
                return found;
            };

            p->objTargetFuncs.emplace_back([classifier](GIMIParser<>&, const std::string& name, Section* section, bool, ContentPart*,
                                                        const TemplateParser::Colouring* kvps) {
                return kvps == nullptr ? std::vector<ModObj>() : classifier->classify(name, section, *kvps);
            });

            // this file's objects a linked .ini that binds the buffers adopts -- dropped by the step `giveAway`
            const std::string GivenAwayVar = "givenAway";
            auto givenAway = [iniFile, adoptable, identities, bindsPosition]() {
                std::vector<ModObj> given;
                if (iniFile != nullptr) {
                    for (std::size_t i : iniFile->givenAway(identities(), bindsPosition)) {
                        given.push_back(adoptable[i]);
                    }
                }
                return given;
            };

            // (object, its sections and the resources they bind) for each object this file, which binds the buffers,
            // lacks -- the resources renamed <name>RemapRef, for the fix to declare here (IniFile::copyGraph)
            struct Adopted {
                ModObj obj;
                std::shared_ptr<IniFile::GraphCopy> copy;
            };
            auto adoptions = [iniFile, adoptable, identities, bindsPosition]() {
                std::vector<Adopted> found;
                if (iniFile != nullptr) {
                    for (IniFile::Adoption& adoption : iniFile->adoptions(identities(), bindsPosition)) {
                        found.push_back(Adopted{adoptable[adoption.identity], std::move(adoption.copy)});
                    }
                }
                return found;
            };

            // ---- which of the character's game files the mod needs, one rule at a time
            auto drawsMesh = [rows, drawn, IB, BLEND, POSITION, TEXCOORD](const Files& files) {
                // a file binding none of her mesh (icons, a watcher of her position, a recolour by texture hash)
                // downloads nothing
                std::vector<ModObj> mesh = drawn;
                mesh.insert(mesh.end(), {IB, BLEND, POSITION, TEXCOORD});
                for (const ModObj& obj : mesh) {
                    for (const std::string& key : {IniKeywords::Vb0, IniKeywords::Vb1, std::string("vb2"), IniKeywords::Ib,
                                                   IniKeywords::DrawIndexed, IniKeywords::Draw, std::string("ps-t0"),
                                                   std::string("ps-t1"), std::string("ps-t2"), std::string("ps-t3")}) {
                        if (!rows(obj, key).empty()) {
                            return files;
                        }
                    }
                }
                return Files{};
            };
            auto notRecoloured = [rows, textures, FACE](Files files) {
                // a texture the mod recolours by hash is left to the game, where the remapped override replaces it
                std::set<std::string> recoloured;
                for (const ModObj& texture : textures) {
                    if (!rows(texture, IniKeywords::This).empty()) {
                        recoloured.insert(texture.second);
                    }
                }
                if (!rows(FACE, IniKeywords::This).empty()) {
                    recoloured.insert(FaceDiffuseHashKey);
                }
                files.erase(std::remove_if(files.begin(), files.end(), [&recoloured](const File& file) {
                    return recoloured.count(TexKeyPrefix + file.obj + "_" + file.role) != 0;
                }), files.end());
                return files;
            };
            auto skips = [rows](const ModObj& obj) {
                std::vector<const Row*> found;
                for (const Row* row : rows(obj, IniKeywords::Handling)) {
                    if (StringTools::toLower(std::string(StringTools::strip(row->value))) == IniKeywords::Skip) {
                        found.push_back(row);
                    }
                }
                return found;
            };
            auto notUndrawn = [rows, skips, drawn, IB, POSITION](Files files) {
                // an object the mod skips the game's draw for and has no section of: the game's ib over its vertices
                // is shards
                files.erase(std::remove_if(files.begin(), files.end(), [&](const File& file) {
                    const ModObj obj(file.component, file.obj);
                    const bool isDrawn = std::find(drawn.begin(), drawn.end(), obj) != drawn.end();
                    return isDrawn && !skips(IB).empty() && !rows(POSITION, "").empty() && rows(obj, "").empty();
                }), files.end());
                return files;
            };
            auto notSiblingSupplied = [rows, iniFile, bindsPosition, POSITION](Files files) {
                // a file whose buffers a linked .ini binds: only its own objects
                const bool ownsPosition = !rows(POSITION, "").empty();
                if (ownsPosition || iniFile == nullptr) {
                    return files;
                }
                const std::vector<IniFile*> linked = iniFile->linkedInis();
                if (!std::any_of(linked.begin(), linked.end(), [&](IniFile* sibling) { return bindsPosition(*sibling); })) {
                    return files;
                }
                files.erase(std::remove_if(files.begin(), files.end(), [&](const File& file) {
                    return file.obj == "blend" || file.obj == "position" || file.obj == "texcoord"
                        || rows(ModObj(file.component, file.obj), "").empty();
                }), files.end());
                return files;
            };
            auto notUnneeded = [rows, skips, filesOf, drawn, iniFile, IB, POSITION](Files files) {
                // an object's game ib only where some state of the mod draws without the mod's own, and none of its
                // files where no state draws it --
                //   drawn without the mod's ib  =  !ib && (draws || (vb0 && !skip))
                // (a merged master's variant that switches the mod off)
                if (rows(POSITION, "").empty() || iniFile == nullptr || iniFile->getZ3Ctx() == nullptr) {
                    return files;
                }
                Z3Context& z3 = *iniFile->getZ3Ctx();
                auto anyOf = [&z3](const std::vector<const Row*>& found) {
                    Z3Predicate result = Z3Predicate::falseValue(z3);
                    for (const Row* row : found) {
                        if (!row->condition.has_value()) {
                            return Z3Predicate::trueValue(z3);
                        }
                        result = result | *row->condition;
                    }
                    return result;
                };
                const Z3Predicate vb0 = anyOf(rows(POSITION, IniKeywords::Vb0));
                const Z3Predicate sharedSkip = anyOf(skips(IB));
                const Z3Predicate sharedDraws = anyOf(rows(IB, IniKeywords::DrawIndexed)) | anyOf(rows(IB, IniKeywords::Draw));
                for (const ModObj& obj : drawn) {
                    if (rows(obj, "").empty() || filesOf(files, obj).empty()) {
                        continue;
                    }
                    const Z3Predicate ib = anyOf(rows(obj, IniKeywords::Ib));
                    const Z3Predicate draws = sharedDraws | anyOf(rows(obj, IniKeywords::DrawIndexed)) | anyOf(rows(obj, IniKeywords::Draw));
                    const Z3Predicate gameDraws = vb0 & !(sharedSkip | anyOf(skips(obj)));
                    if (!(ib | draws | gameDraws).isSatisfiable()) {
                        drop(files, obj.second);
                    } else if (!(!ib & (draws | gameDraws)).isSatisfiable()) {
                        drop(files, obj.second, IniKeywords::Ib);
                    }
                }
                return files;
            };

            auto filledFirst = [rows](Files files) {
                // the files of the objects the mod has sections of first, then the ones it has none of -- the order the
                // fix declares them in
                std::stable_partition(files.begin(), files.end(), [&rows](const File& file) {
                    return !rows(ModObj(file.component, file.obj), "").empty(); });
                return files;
            };

            // ---- each needed file referenced: an object with no section gets one, carrying what matches its draw
            auto resourceOf = [source](const File& file) {
                return file.reference(source);
            };
            auto filesVar = [p]() {
                const Files* files = p->parseData().variables().find<Files>(FilesVar);
                return files == nullptr ? Files{} : *files;
            };
            auto invented = [identityKVPs, filesOf, filesVar, resourceOf](const ModObj& obj) {
                KVPs lines;
                const KVPs identityLines = identityKVPs(obj);
                if (identityLines.empty()) {
                    return lines;
                }
                const Files files = filesVar();
                bool first = true;
                for (const File* file : filesOf(files, obj)) {
                    const std::pair<std::string, std::string> ref{file->reg, resourceOf(*file)};
                    if (first) {
                        lines = identityLines;
                        lines.push_back(ref);
                        first = false;
                    } else if (file->perSection) {
                        lines.insert(lines.begin(), ref);
                    } else {
                        lines.push_back(ref);
                        lines.insert(lines.end(), file->refKVPs.begin(), file->refKVPs.end());
                    }
                }
                return lines;
            };
            auto fill = [resourceOf](const File& file) {
                // referenced where the mod leaves it out: at the top of each section (a texture, an ib), or on every
                // part (a buffer)
                KVPs kvps{{file.reg, resourceOf(file)}};
                if (!file.perSection) {
                    kvps.insert(kvps.end(), file.refKVPs.begin(), file.refKVPs.end());
                }
                return std::make_unique<Fill>(file.reg, Fill::makeFillMissing(std::move(kvps), file.perSection),
                    file.perSection ? RegFillMissingMode::TopdownCover : RegFillMissingMode::FillMissing, true, false, std::nullopt,
                    file.perSection, !file.perSection);
            };

            // ---- the list's two kinds of step
            auto decide = [p](const std::string& name, std::vector<std::string> inputs, const std::string& into,
                              std::function<Value(const std::vector<const Value*>&)> rule) -> Step* {
                auto step = std::make_unique<GraphVarApply>(std::move(inputs),
                    [rule = std::move(rule)](const std::vector<const Value*>& in) -> std::optional<Value> { return rule(in); }, into);
                step->name = name;
                return &p->ownStep(std::move(step));
            };
            auto onGroup0 = [p](const std::string& name, std::function<EachGroup::GroupEdits()> make) -> Step* {
                auto step = std::make_unique<EachGroup>([make = std::move(make)](std::size_t iniIndex, EachGroup::GraphGroups&) {
                    return iniIndex == 0 ? make() : EachGroup::GroupEdits{};
                });
                step->name = name;
                return &p->ownStep(std::move(step));
            };
            auto filter = [decide](const std::string& name, std::function<Files(Files)> rule) {
                return decide(name, {FilesVar}, FilesVar, [rule = std::move(rule)](const auto& in) {
                    return Value::of(rule(input<Files>(in, 0))); });
            };

            auto collect = std::make_unique<GraphCollect<>>();
            for (const ModObj& obj : objs) {
                collect->keyMatches[GraphId(0, obj.first, obj.second)] = [](const std::string&) { return true; };
            }
            collect->name = IniParseRows::Objs;
            collect->withConditions = true;
            Step* collectStep = &p->ownStep(std::move(collect));
            collectStep->name = "collect";

            Steps steps = {
                // what a linked .ini that binds the buffers adopts from this file, dropped here
                decide(GivenAwayVar, {}, GivenAwayVar, [givenAway](const auto&) { return Value::of(givenAway()); }),
                onGroup0("giveAway", [p, GivenAwayVar]() {
                    EachGroup::GroupEdits edits;
                    const auto* given = p->parseData().variables().find<std::vector<ModObj>>(GivenAwayVar);
                    if (given != nullptr && !given->empty()) {
                        GraphGroupRemap<>::RemapList remap;
                        for (const ModObj& obj : *given) {
                            remap.emplace_back(GraphId(0, obj.first, obj.second), std::vector<GraphGroupRemap<>::RemapTarget>{});
                        }
                        edits.edits.push_back(std::make_unique<GraphGroupRemap<>>(std::move(remap)));
                    }
                    return edits;
                }),

                // the adoptions, and the resources they bind (for the fix to declare)
                decide("adoptions", {}, AdoptionsVar, [adoptions](const auto&) { return Value::of(adoptions()); }),
                decide("adoptedRefs", {AdoptionsVar}, AdoptedRefsVar, [](const auto& in) {
                    IniFile::Resources found;
                    for (const Adopted& adopted : input<std::vector<Adopted>>(in, 0)) {
                        found.insert(found.end(), adopted.copy->resources.begin(), adopted.copy->resources.end());
                    }
                    std::sort(found.begin(), found.end());
                    return Value::of(std::move(found));
                }),
                onGroup0("adopt", [p, z3, AdoptionsVar]() {
                    EachGroup::GroupEdits edits;
                    const auto* found = p->parseData().variables().find<std::vector<Adopted>>(AdoptionsVar);
                    for (const Adopted& adopted : found == nullptr ? std::vector<Adopted>{} : *found) {
                        auto create = std::make_unique<GraphCreate<>>(GraphId(0, adopted.obj.first, adopted.obj.second), nullptr);
                        create->z3 = z3;
                        create->sectionsOf = [copy = adopted.copy](std::size_t group) {
                            std::vector<Section*> sections;
                            for (auto& entry : copy->sections) {
                                if (group == 0) {
                                    sections.push_back(entry.second.get());
                                }
                            }
                            return sections;
                        };
                        edits.edits.push_back(std::move(create));
                    }
                    return edits;
                }),

                // what the mod writes for each object
                collectStep,

                // which of the game's files this mod needs, one rule at a time
                decide("everyFile", {}, FilesVar, [tableFiles](const auto&) { return Value::of(tableFiles); }),
                filter("drawsMesh", drawsMesh),
                filter("notRecoloured", notRecoloured),
                filter("notUndrawn", notUndrawn),
                filter("notSiblingSupplied", notSiblingSupplied),
                filter("notUnneeded", notUnneeded),
                filter("filledFirst", filledFirst)};

            const bool downloads = iniFile != nullptr && iniFile->downloadMode != DownloadMode::Disabled;
            if (downloads) {
                // an object the mod has no section for gets one, carrying its hash (and match_first_index) and the
                // references to its files
                auto sections = std::make_shared<std::vector<std::unique_ptr<Section>>>();
                p->keepAlive(sections);
                for (const ModObj& obj : objs) {
                    auto create = std::make_unique<GraphCreate<>>(GraphId(0, obj.first, obj.second), nullptr);
                    create->z3 = z3;
                    create->sectionsOf = [obj, rows, invented, sections, z3, source](std::size_t group) {
                        std::vector<Section*> made;
                        if (group != 0 || !rows(obj, "").empty() || z3 == nullptr) {
                            return made;
                        }
                        const KVPs lines = invented(obj);
                        if (lines.empty()) {
                            return made;
                        }
                        sections->push_back(SectionText(*z3, IniNamingTools::getTextureOverrideRemapFix(obj.first, obj.second, source))
                                                .keys(lines).build());
                        made.push_back(sections->back().get());
                        return made;
                    };
                    Step* step = &p->ownStep(std::move(create));
                    step->name = "invent";
                    steps.push_back(step);
                }

                // each file referenced where the mod leaves it out
                auto fills = std::make_shared<std::vector<std::shared_ptr<void>>>();
                p->keepAlive(fills);
                steps.push_back(onGroup0("fill", [rows, objs, filesOf, filesVar, fill, fills]() {
                    EachGroup::GroupEdits edits;
                    fills->clear();
                    PartEdits perObj;
                    perObj.edits = {};
                    const Files files = filesVar();
                    for (const ModObj& obj : objs) {
                        if (rows(obj, "").empty()) {
                            continue;
                        }
                        for (const File* file : filesOf(files, obj)) {
                            std::shared_ptr<Fill> edit = fill(*file);
                            auto part = std::make_shared<GraphPartEdit<>>(edit.get());
                            perObj.edits[obj].push_back(part.get());
                            fills->push_back(edit);
                            fills->push_back(part);
                        }
                    }
                    edits.edits.push_back(std::make_unique<GraphGroupEdit<>>(std::vector<PartEdits>{std::move(perObj)}));
                    return edits;
                }));
            }

            if (rewrite) {
                steps = rewrite(std::move(steps), [p](std::shared_ptr<void> object) { p->keepAlive(std::move(object)); });
            }
            p->commandEdits.assign(steps.begin(), steps.end());
            return std::shared_ptr<BaseIniParser<>>(parser);
        };
    }


    // ============================================================================================== A SKIN'S LIST
    //
    // A skin of several components (YelanTranquil, BennettAdventure, CharlotteHurlock) onto a target of one mesh, the
    // parser of Tools/Misc/Prototypes/yelanList.py step for step: a plain parser (TemplateParser) whose classifier knows
    // each component's objects, and ONE list of the library's edits. A DECISION is a GraphVarApply (its inputs, the rule,
    // the variable it files); an EDIT is a library edit, built once and gated on a decision (onlyWhen / onlyWhenKey).
    namespace {
        using CollectedRow = GraphCollectRow<>;
        using ObjSet = std::set<ModObj>;
        using KeySet = std::set<std::pair<std::string, std::string>>;
        using Roles = std::map<std::string, std::string>;
        using Named = std::map<std::string, std::optional<std::string>>;
        using Slot = GIMIClassicParser::Slot;
        using SlotTable = std::map<ModObj, Slot>;

        const std::vector<std::string> TexRegs = {"ps-t0", "ps-t1", "ps-t2"};

        // a variable 'i' of a decision's inputs, by reference (an empty one where it is missing)
        template <typename T>
        const T& ref(const std::vector<const Value*>& inputs, std::size_t i) {
            static const T none{};
            const T* found = (i < inputs.size() && inputs[i] != nullptr) ? inputs[i]->template as<T>() : nullptr;
            return found == nullptr ? none : *found;
        }

        std::string lowered(const std::string& text) {
            return StringTools::toLower(std::string(StringTools::strip(text)));
        }

        // of 'rows' (what a GraphCollect filed), the ones of object 'obj' -- and of those, the ones of key 'key', if given
        std::vector<const CollectedRow*> rowsOf(const std::vector<CollectedRow>& rows, const ModObj& obj, const std::string& key = "") {
            std::vector<const CollectedRow*> found;
            for (const CollectedRow& row : rows) {
                if (row.graphId.modObj == obj && (key.empty() || lowered(row.key) == key)) {
                    found.push_back(&row);
                }
            }
            return found;
        }

        // what a line of a slot's sections reads (IniSectionGraph::uncoveredWhere): a draw, the bindings at its line; an
        // index buffer, the bindings once the section has run (the game draws then) -- never `ib = null`, which hides the slot
        LineUse useOf(const std::string& key, const std::string& value) {
            const std::string k = lowered(key), v = lowered(value);
            if (k == IniKeywords::DrawIndexed || k == IniKeywords::Draw) {
                return LineUse::Here;
            }
            return k == IniKeywords::Ib && v != IniKeywords::Null ? LineUse::AtEnd : LineUse::Unused;
        }

        // the texture role a resource's NAME says, or none
        std::optional<std::string> roleOf(const std::string& resource) {
            if (RegValChecks::isNormalMap(resource)) {
                return "normalmap";
            }
            if (RegValChecks::isLightMap(resource)) {
                return "lightmap";
            }
            if (RegValChecks::isDiffuse(resource)) {
                return "diffuse";
            }
            return std::nullopt;
        }

        // a texture role's register in the normal-map layout or the plain one ("" for none)
        Roles layoutRegs(bool normal) {
            const TexRegLayout::Roles roles = TexRegLayout::fixLibraryRoles(normal);
            return {{"normalmap", roles.normalMap}, {"diffuse", roles.diffuse}, {"lightmap", roles.lightMap}};
        }

        // the register each role sits at in one layout and not in the other: a role NAMED there says which layout a slot is in
        Roles onlyIn(bool normal) {
            Roles found;
            const Roles here = layoutRegs(normal), there = layoutRegs(!normal);
            for (const auto& [role, reg] : here) {
                if (!reg.empty() && there.at(role) != reg) {
                    found[role] = reg;
                }
            }
            return found;
        }

        // the role each register slot 'slot' binds NAMES, by its first binding (none where the name says none)
        Named namedRoles(const std::vector<CollectedRow>& rows, const ModObj& slot) {
            Named named;
            for (const std::string& reg : TexRegs) {
                const std::vector<const CollectedRow*> bound = rowsOf(rows, slot, reg);
                if (!bound.empty()) {
                    named[reg] = roleOf(IniNamingTools::boundResource(std::string(StringTools::strip(bound.front()->value))));
                }
            }
            return named;
        }

        // the registers the mod binds slot 'slot''s roles at, read off its OWN lines (before the parser's fills): the
        // normal-map layout where it binds a ps-t2 or names a role where only that layout puts it, the plain one where it
        // names a role where only the plain one does; where its lines do not say, the skin's (its table's normalMap) --
        // and where it binds none, its donor's (it draws with the donor's set)
        Roles layoutOf(const SlotTable& slots, const std::vector<CollectedRow>& rows, const ModObj& slot) {
            const Named named = namedRoles(rows, slot);
            const Slot& info = slots.at(slot);
            if (named.empty() && !info.donor.second.empty()) {
                return layoutOf(slots, rows, info.donor);
            }
            const auto saysIn = [&named](bool normal) {
                const Roles only = onlyIn(normal);
                return std::any_of(named.begin(), named.end(), [&only](const auto& entry) {
                    if (!entry.second.has_value()) {
                        return false;
                    }
                    const auto found = only.find(*entry.second);
                    return found != only.end() && found->second == entry.first;
                });
            };
            if (named.count("ps-t2") != 0 || saysIn(true)) {
                return layoutRegs(true);
            }
            return layoutRegs(saysIn(false) ? false : info.normalMap);
        }

        // slot 'slot' is remapped by its resources' NAMES (where the pair says so): each it binds names one role, no two
        // the same -- and where it binds none, its donor is (it draws with the donor's set)
        bool byNamed(const SlotTable& slots, bool texRegsByName, const std::vector<CollectedRow>& rows, const ModObj& slot) {
            const Named named = namedRoles(rows, slot);
            const Slot& info = slots.at(slot);
            if (named.empty()) {
                return !info.donor.second.empty() && byNamed(slots, texRegsByName, rows, info.donor);
            }
            std::set<std::string> roles;
            for (const auto& [reg, role] : named) {
                if (!role.has_value()) {
                    return false;
                }
                roles.insert(*role);
            }
            return texRegsByName && roles.size() == named.size();
        }

        // the edits of one (component, mod object), wrapped
        using PartEdits = GraphGroupEdit<>::IniEdits;
    }


    IniParseBuilder::Factory GIMIClassicParser::componentParser(Table table, Rewrite rewrite) {
        // her objects, per component: each drawn slot, each buffer kind, and each texture of a slot with textures of its own
        // (tex_<slot>_<role>) -- so a recolour by texture hash is an object too
        SlotTable slots;
        std::map<std::string, std::string> modTypeOf;              // each component's mod type
        std::vector<ModObj> slotObjs, kinds, textures;
        for (const Component& component : table.components) {
            modTypeOf[component.name] = component.modTypeName;
            for (const Slot& slot : component.slots) {
                const ModObj obj(component.name, slot.name);
                slots[obj] = slot;
                slotObjs.push_back(obj);
                if (!slot.donor.second.empty()) {
                    continue;
                }
                for (const char* role : {"normalmap", "diffuse", "lightmap"}) {
                    if (std::string(role) != "normalmap" || slot.normalMap) {
                        textures.emplace_back(component.name, "tex_" + StringTools::toLower(slot.name) + "_" + role);
                    }
                }
            }
            for (const char* kind : {"ib", "blend", "position", "texcoord", "other"}) {
                kinds.emplace_back(component.name, kind);
            }
        }
        std::vector<ModObj> objs = slotObjs;
        objs.insert(objs.end(), kinds.begin(), kinds.end());
        objs.insert(objs.end(), textures.begin(), textures.end());
        objs.emplace_back("", FaceObjName);
        for (const std::string& kind : table.sideMeshes) {
            objs.emplace_back("", kind);                 // her side meshes: unskinned draws of no mod object, by their hash types
        }
        const Files tableFiles = files(table);

        return [table, tableFiles, rewrite, slots, modTypeOf, slotObjs, textures, objs](IniFile* iniFile, std::optional<int> modTypeId) {
            using GraphId = Step::GraphId;
            using Fill = RegFillMissing<>;
            const ModObj FACE("", FaceObjName);
            const std::string first = table.components.front().name;
            const std::string ROWS = IniParseRows::Objs;

            auto parser = std::make_shared<TemplateParser>(iniFile, modTypeId, objs);
            TemplateParser* p = parser.get();
            IniParseContext<>* ctx = p->ctx();
            const std::string source = ctx->modTypeName();
            Z3Context* z3 = ctx->z3Ctx();
            const std::optional<Version> version = ctx->version();
            p->disjointModObjs = false;                // one section may name several objects (see RaidenParser)

            // what a step owns, alive as long as the parser
            auto own = [p](std::unique_ptr<Step> step, const std::string& name) -> Step* {
                step->name = name;
                return &p->ownStep(std::move(step));
            };
            auto keep = [p](auto object) {
                auto* raw = object.get();
                p->keepAlive(std::shared_ptr<typename decltype(object)::element_type>(std::move(object)));
                return raw;
            };
            auto decide = [own](const std::string& into, std::vector<std::string> inputs,
                                std::function<std::optional<Value>(const std::vector<const Value*>&)> rule) {
                return own(std::make_unique<GraphVarApply>(std::move(inputs), std::move(rule), into), into);
            };
            auto gate = [](Step* step, const std::string& onlyWhen, std::optional<ModObj> key = std::nullopt) {
                step->onlyWhen = onlyWhen;
                step->onlyWhenKey = std::move(key);
                return step;
            };

            // THE CLASSIFIER, its objects per component: each component's buffers and textures by their hashes among its
            // own mod type's rows (the face among the first's), her side meshes among the skin's own, and a slot by its
            // component's ib refined by the slot's LITERAL match_first_index
            Classifier* classifier = nullptr;
            {
                std::vector<std::pair<std::string, std::unordered_map<std::string, ModObj>>> perModType;
                std::unordered_map<std::string, ModObj> sides;
                for (const std::string& kind : table.sideMeshes) {
                    sides.emplace(kind, ModObj("", kind));
                }
                perModType.emplace_back(source, std::move(sides));
                std::unordered_map<ModObj, std::map<std::string, ModObj>, Classifier::ModObjHash> literalIndices;
                for (const Component& component : table.components) {
                    std::unordered_map<std::string, ModObj> hashOnly = {
                        {PositionHashKey, ModObj(component.name, "position")}, {BlendHashKey, ModObj(component.name, "blend")},
                        {TexcoordHashKey, ModObj(component.name, "texcoord")}, {DrawHashKey, ModObj(component.name, "other")},
                        {IbHashKey, ModObj(component.name, "ib")}};
                    for (const ModObj& texture : textures) {
                        if (texture.first == component.name) {
                            hashOnly[texture.second] = texture;
                        }
                    }
                    if (component.name == first) {
                        hashOnly[FaceDiffuseHashKey] = FACE;
                    }
                    perModType.emplace_back(component.modTypeName, std::move(hashOnly));
                    for (const Slot& slot : component.slots) {
                        literalIndices[ModObj(component.name, "ib")][slot.index] = ModObj(component.name, slot.name);
                    }
                }
                classifier = &p->ownClassifier(std::make_unique<Classifier>(std::unordered_map<std::string, ModObj>{},
                    ctx->modTypeHashes(), std::unordered_map<std::string, Classifier::IndexModObjs>{}, ctx->modTypeIndices(),
                    version, Classifier::defaultConfig(), std::move(perModType), std::move(literalIndices)));
            }
            p->objTargetFuncs.emplace_back([classifier](GIMIParser<>&, const std::string& name, Section* section, bool, ContentPart*,
                                                        const TemplateParser::Colouring* kvps) {
                return kvps == nullptr ? std::vector<ModObj>() : classifier->classify(name, section, *kvps);
            });
            // what a section of an object carries to be found
            auto identity = [classifier, source](const ModObj& obj) { return classifier->identityOf(obj, source); };

            // whether .ini 'f' binds her position buffer: a section whose hash is a component's position, binding a vb0
            auto bindsPosition = [classifier](IniFile& f) {
                for (const auto& [name, section] : f.getIfTemplates()) {
                    const std::optional<std::string> hash = section == nullptr ? std::nullopt : section->firstVal(IniKeywords::Hash);
                    const std::optional<ModObj> obj = !hash.has_value() ? std::nullopt : classifier->hashOnlyModObj(lowered(*hash));
                    if (obj.has_value() && obj->second == "position") {
                        auto graph = f.sectionGraph(name);
                        if (!GraphCollect<>::rowsOf(graph, IniKeywords::Vb0).empty()) {
                            return true;
                        }
                    }
                }
                return false;
            };

            // ---- AN OBJECT A LINKED .INI DRAWS MOVES TO THE FILE THAT BINDS THE BUFFERS: adopted there (IniFile::adoptions),
            //      given away here (IniFile::givenAway) -- a slot, or a recolour of one of her textures
            std::vector<ModObj> adoptable = slotObjs;
            adoptable.insert(adoptable.end(), textures.begin(), textures.end());
            auto identities = [adoptable, identity]() {
                std::vector<IniFile::Identity> found;
                for (const ModObj& obj : adoptable) {
                    found.push_back(identity(obj));
                }
                return found;
            };
            using Adoptions = std::map<ModObj, std::shared_ptr<IniFile::GraphCopy>>;

            Steps steps;

            //   givenAway: the objects a linked .ini draws
            steps.push_back(decide("givenAway", {}, [iniFile, adoptable, identities, bindsPosition](const auto&) {
                ObjSet given;
                for (std::size_t i : iniFile == nullptr ? std::vector<std::size_t>{} : iniFile->givenAway(identities(), bindsPosition)) {
                    given.insert(adoptable[i]);
                }
                return Value::of(std::move(given));
            }));
            for (const ModObj& obj : adoptable) {
                steps.push_back(gate(own(std::make_unique<GraphGroupRemap<>>(GraphGroupRemap<>::RemapList{
                    {GraphId(0, obj.first, obj.second), {}}}), "giveAway"), "givenAway", obj));
            }

            //   adoptions: each object adopted, with its sections and the resources they bind (renamed <name>RemapRef, for the
            //   fix to declare here: IniFile::copyGraph); adopted: those objects
            steps.push_back(decide("adoptions", {}, [iniFile, adoptable, identities, bindsPosition](const auto&) {
                Adoptions found;
                if (iniFile != nullptr) {
                    for (IniFile::Adoption& adoption : iniFile->adoptions(identities(), bindsPosition)) {
                        found[adoptable[adoption.identity]] = std::move(adoption.copy);
                    }
                }
                return Value::of(std::move(found));
            }));
            steps.push_back(decide("adopted", {"adoptions"}, [](const auto& in) {
                ObjSet found;
                for (const auto& entry : ref<Adoptions>(in, 0)) {
                    found.insert(entry.first);
                }
                return Value::of(std::move(found));
            }));
            //   adoptedRefs: the resources the adoptions bind -- of a recolour, only the one its first `this =` binds (`boundByMod`):
            //   its other branches' would be declared and bound by nothing
            steps.push_back(decide(AdoptedRefsVar, {"adoptions"}, [textures](const auto& in) {
                IniFile::Resources found;
                for (const auto& [obj, copy] : ref<Adoptions>(in, 0)) {
                    const bool isTexture = std::find(textures.begin(), textures.end(), obj) != textures.end();
                    std::optional<std::string> firstThis;
                    for (const auto& entry : copy->sections) {
                        const std::optional<std::string> value = entry.second == nullptr ? std::nullopt : entry.second->firstVal(IniKeywords::This);
                        if (value.has_value()) {
                            firstThis = IniNamingTools::boundResource(*value);
                            break;
                        }
                    }
                    for (const auto& resource : copy->resources) {
                        if (!isTexture || (firstThis.has_value() && resource.first == *firstThis)) {
                            found.push_back(resource);
                        }
                    }
                }
                std::sort(found.begin(), found.end());
                return Value::of(std::move(found));
            }));
            for (const ModObj& obj : adoptable) {
                auto create = std::make_unique<GraphCreate<>>(GraphId(0, obj.first, obj.second), nullptr);
                create->z3 = z3;
                create->sectionsOf = [p, obj](std::size_t group) {
                    std::vector<Section*> sections;
                    const auto* found = p->parseData().variables().find<Adoptions>("adoptions");
                    const auto it = found == nullptr ? Adoptions::const_iterator() : found->find(obj);
                    if (group == 0 && found != nullptr && it != found->end()) {
                        for (auto& entry : it->second->sections) {
                            sections.push_back(entry.second.get());
                        }
                    }
                    return sections;
                };
                steps.push_back(gate(own(std::move(create), "adopt"), "adopted", obj));
            }

            // what the mod writes for each object, each line with the `if` it sits under
            {
                auto collect = std::make_unique<GraphCollect<>>();
                for (const ModObj& obj : objs) {
                    collect->keyMatches[GraphId(0, obj.first, obj.second)] = [](const std::string&) { return true; };
                }
                collect->name = ROWS;
                collect->withConditions = true;
                steps.push_back(own(std::move(collect), "collect"));
            }

            // ---- FACTS off the .ini, each a variable the decisions below name as an input:
            //   downloadsOn: her game files may be downloaded (the run's download mode)
            //   linkedBuffers: a linked .ini binds her buffers (the other file of a split mod draws the mesh)
            //   bindsMesh: the mod binds any of her mesh -- a buffer, an ib, a draw or a texture of a slot
            steps.push_back(decide(DownloadsOnVar, {}, [iniFile](const auto&) {
                return Value::of(iniFile != nullptr && iniFile->downloadMode != DownloadMode::Disabled); }));
            steps.push_back(decide(LinkedBuffersVar, {}, [iniFile, bindsPosition](const auto&) {
                const std::vector<IniFile*> linked = iniFile == nullptr ? std::vector<IniFile*>{} : iniFile->linkedInis();
                return Value::of(std::any_of(linked.begin(), linked.end(), [&](IniFile* f) { return bindsPosition(*f); }));
            }));
            std::vector<ModObj> mesh = slotObjs;
            for (const Component& c : table.components) {
                for (const char* kind : {"ib", "blend", "position", "texcoord"}) {
                    mesh.emplace_back(c.name, kind);
                }
            }
            // what binds a mesh: its vertex buffers (a skin's vb2 is its texcoord or blend), its ib, a draw, and the textures
            // of a slot (ps-t3: the registers a mod may write past her three)
            const std::vector<std::string> meshKeys = {IniKeywords::Vb0, IniKeywords::Vb1, "vb2", IniKeywords::Ib, IniKeywords::DrawIndexed,
                                                       IniKeywords::Draw, "ps-t0", "ps-t1", "ps-t2", "ps-t3"};
            steps.push_back(decide("bindsMesh", {ROWS}, [mesh, meshKeys](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 0);
                return Value::of(std::any_of(mesh.begin(), mesh.end(), [&](const ModObj& obj) {
                    return std::any_of(meshKeys.begin(), meshKeys.end(), [&](const std::string& key) { return !rowsOf(rows, obj, key).empty(); });
                }));
            }));

            // ---- THE LAYOUTS, each off the mod's OWN lines (before the fills below), each a set of slots -- for the fixer too:
            //   targetNormalMap: the target reads a normal map (the pair's data, for the fixer to read)
            //   normalLayout: bound in the normal-map layout (`layoutOf`)
            //   byName: its bound resources' NAMES can be believed (`byNamed`)
            const bool targetNormal = table.targetNormalMap, byNameOn = table.texRegsByName;
            steps.push_back(decide(TargetNormalMapVar, {}, [targetNormal](const auto&) { return Value::of(targetNormal); }));
            steps.push_back(decide(NormalLayoutVar, {ROWS}, [slots, slotObjs](const auto& in) {
                ObjSet found;
                for (const ModObj& slot : slotObjs) {
                    if (!layoutOf(slots, ref<std::vector<CollectedRow>>(in, 0), slot).at("normalmap").empty()) {
                        found.insert(slot);
                    }
                }
                return Value::of(std::move(found));
            }));
            steps.push_back(decide(ByNameVar, {ROWS}, [slots, slotObjs, byNameOn](const auto& in) {
                ObjSet found;
                for (const ModObj& slot : slotObjs) {
                    if (byNamed(slots, byNameOn, ref<std::vector<CollectedRow>>(in, 0), slot)) {
                        found.insert(slot);
                    }
                }
                return Value::of(std::move(found));
            }));

            // where the list puts slot 'slot''s roles: by name, the target's own registers (the remap by name sends the slot's
            // named bindings there and leaves a resource naming no role where it is); else where its layout puts them
            auto roleRegs = [slots, byNameOn, targetNormal](const std::vector<CollectedRow>& rows, const ModObj& slot) {
                return byNamed(slots, byNameOn, rows, slot) ? layoutRegs(targetNormal) : layoutOf(slots, rows, slot);
            };
            // whether a line (key, value) of slot 'slot' binds role 'role': by name, a binding naming it; else one at its
            // layout's register
            auto bindsRole = [slots, byNameOn](const std::vector<CollectedRow>& rows, const ModObj& slot, const std::string& role) {
                const bool named = byNamed(slots, byNameOn, rows, slot);
                const std::string reg = layoutOf(slots, rows, slot).at(role);
                return [named, reg, role](const std::string& key, const std::string& value) {
                    if (named) {
                        const std::string k = lowered(key);
                        return std::find(TexRegs.begin(), TexRegs.end(), k) != TexRegs.end()
                            && roleOf(IniNamingTools::boundResource(std::string(StringTools::strip(value)))) == role;
                    }
                    return !reg.empty() && lowered(key) == reg;
                };
            };
            // slot 'slot''s own lines binding role 'role'
            auto roleRows = [bindsRole](const std::vector<CollectedRow>& rows, const ModObj& slot, const std::string& role) {
                const auto binds = bindsRole(rows, slot, role);
                std::vector<const CollectedRow*> found;
                for (const CollectedRow* row : rowsOf(rows, slot)) {
                    if (binds(row->key, row->value)) {
                        found.push_back(row);
                    }
                }
                return found;
            };

            // slot 'slot''s sections (none: it has no section), and the states it draws in (IniSectionGraph::usedWhere; none,
            // every state -- a section the parser invents for it draws in all)
            auto graphOf = [p](const ModObj& slot) -> Graph* {
                for (const auto& [obj, graph] : p->commandGraphs()) {
                    if (obj == slot) {
                        return graph != nullptr && !graph->isEmpty() ? graph : nullptr;
                    }
                }
                return nullptr;
            };
            auto drawnOf = [graphOf](const ModObj& slot) -> std::optional<Z3Predicate> {
                Graph* graph = graphOf(slot);
                return graph == nullptr ? std::nullopt : std::optional<Z3Predicate>(graph->usedWhere(useOf, true));
            };
            auto slotOf = [](const File& f) { return ModObj(f.component, f.obj); };

            // the bindings 'rows' make at register 'reg', each a row of the resource it binds under the `if` it is written
            // under, the later ones keeping the last word. Where they hold together in every state the slot draws in
            // ('drawn'; none, every state: GraphCollect::covers), the first is written with no `if` (it binds whatever the
            // later ones do not), and one resource in all of them is one binding; where they do not, the drawn states they
            // miss are left to her game file
            auto bindingsOf = [](const std::vector<const CollectedRow*>& rows, const std::optional<Z3Predicate>& drawn, const std::string& reg) {
                std::vector<CollectedRow> found, given;
                for (const CollectedRow* row : rows) {
                    given.push_back(*row);
                    found.push_back(CollectedRow::conditioned(IniNamingTools::boundResource(std::string(StringTools::strip(row->value))),
                                                     row->condition, reg));
                }
                if (found.empty() || !GraphCollect<>::covers(given, drawn)) {
                    return found;
                }
                std::vector<CollectedRow> covering{CollectedRow::conditioned(found.front().value, std::nullopt, reg)};
                const bool oneResource = std::all_of(found.begin(), found.end(), [&](const CollectedRow& r) { return r.value == found.front().value; });
                if (!oneResource) {
                    covering.insert(covering.end(), found.begin() + 1, found.end());
                }
                return covering;
            };

            // ---- which of her game files the mod needs, one rule at a time, each over the files the rule before it kept
            steps.push_back(decide(FilesVar, {}, [tableFiles](const auto&) { return Value::of(tableFiles); }));
            //   recolourOnly: a file binding none of her mesh that recolours her textures by hash, with no linked .ini binding
            //   her buffers: her game files ARE the mesh it draws -- the whole skin, with its recolours
            steps.push_back(decide(RecolourOnlyVar, {ROWS, "bindsMesh", LinkedBuffersVar}, [textures](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 0);
                const bool recolours = std::any_of(textures.begin(), textures.end(), [&](const ModObj& obj) {
                    return !rowsOf(rows, obj, IniKeywords::This).empty(); });
                return Value::of(!ref<bool>(in, 1) && recolours && !ref<bool>(in, 2));
            }));
            //   drawsMesh: a file binding none of her mesh (icons, a watcher of her position) downloads nothing, unless it is a
            //   recolour only
            steps.push_back(decide(FilesVar, {FilesVar, "bindsMesh", RecolourOnlyVar}, [](const auto& in) {
                return Value::of(ref<bool>(in, 1) || ref<bool>(in, 2) ? ref<Files>(in, 0) : Files{}); }));
            steps.back()->name = "drawsMesh";

            //   selfBound: the texture rows whose slot binds the row's role itself before each of its draws, in every state it
            //   draws in (IniSectionGraph::uncoveredWhere): its own binding stays
            steps.push_back(decide("selfBound", {FilesVar, ROWS}, [graphOf, bindsRole, slotOf](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 1);
                KeySet found;
                for (const File& f : ref<Files>(in, 0)) {
                    Graph* graph = f.texture.second.empty() ? nullptr : graphOf(slotOf(f));
                    if (graph == nullptr) {
                        continue;
                    }
                    const auto binds = bindsRole(rows, slotOf(f), f.role);
                    const auto covering = [&binds](const std::string& key, const std::string& value) {
                        return binds(key, value) ? std::optional<bool>(true) : std::nullopt; };
                    if (!graph->uncoveredWhere(useOf, covering, true).isSatisfiable()) {
                        found.insert(fileKey(f));
                    }
                }
                return Value::of(std::move(found));
            }));

            //   boundByMod: a texture of a slot that does not bind it itself in every state it draws in (`selfBound`) is bound
            //   by the mod's resources, each under the `if` the mod writes it under, the later ones keeping the last word
            //   (states none binds keep her game file):
            //   - a recolour by hash of her texture: each `this =` of the override -- her draws never bind her own textures on
            //     the target, so it would never fire (adopted from a linked .ini, its first `this =` alone, always: its `if`s
            //     read that file's variables);
            //   - then, on a slot drawing with a donor's textures, what the donor binds the role with -- none where the slot's
            //     component is her game's (the mod binds none of its buffers): its UVs are then the game's. It stays bound
            //     into the slot's draw, and an override by hash never fires on a mod's own resource
            // A texture hash two of her textures share (one atlas on two slots) is classified as one of them: `shared` gives
            // each texture every texture of its hash, so a recolour of it reaches both
            auto* hashes = ctx->modTypeHashes();
            std::map<ModObj, std::vector<ModObj>> shared;
            {
                auto hashOf = [&](const ModObj& obj) -> std::optional<std::string> {
                    return hashes == nullptr ? std::nullopt : hashes->get({modTypeOf.at(obj.first), obj.second}, version, false);
                };
                for (const ModObj& obj : textures) {
                    for (const ModObj& other : textures) {
                        if (hashOf(other).has_value() && hashOf(other) == hashOf(obj)) {
                            shared[obj].push_back(other);
                        }
                    }
                    if (shared[obj].empty()) {
                        shared[obj] = {obj};
                    }
                }
            }
            steps.push_back(decide(FilesVar, {FilesVar, ROWS, "selfBound", "adopted", LinkedBuffersVar},
                                   [slots, shared, drawnOf, roleRows, bindingsOf, slotOf](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 1);
                const auto& selfBound = ref<KeySet>(in, 2);
                const auto& adopted = ref<ObjSet>(in, 3);
                const bool linked = ref<bool>(in, 4);
                Files files = ref<Files>(in, 0);
                for (File& f : files) {
                    if (f.texture.second.empty() || selfBound.count(fileKey(f)) != 0) {
                        continue;
                    }
                    const ModObj slot = slotOf(f);
                    const std::optional<Z3Predicate> drawn = drawnOf(slot);
                    const std::pair<std::string, std::string>& donor = slots.at(slot).donor;
                    const bool ownMesh = linked || !rowsOf(rows, ModObj(slot.first, "position")).empty();
                    const std::vector<const CollectedRow*> donorRows = !donor.second.empty() && ownMesh ? roleRows(rows, donor, f.role)
                                                                                              : std::vector<const CollectedRow*>{};
                    std::vector<const CollectedRow*> recolour;
                    bool recolourAdopted = false;
                    for (const ModObj& obj : shared.at(f.texture)) {
                        const std::vector<const CollectedRow*> found = rowsOf(rows, obj, IniKeywords::This);
                        recolour.insert(recolour.end(), found.begin(), found.end());
                        recolourAdopted = recolourAdopted || adopted.count(obj) != 0;
                    }
                    if (!recolour.empty() && recolourAdopted) {
                        f.bindings = {CollectedRow::conditioned(IniNamingTools::boundResource(std::string(StringTools::strip(recolour.front()->value))),
                                                       std::nullopt, f.reg)};
                        const std::vector<CollectedRow> fromDonor = bindingsOf(donorRows, drawn, f.reg);
                        f.bindings.insert(f.bindings.end(), fromDonor.begin(), fromDonor.end());
                        continue;
                    }
                    recolour.insert(recolour.end(), donorRows.begin(), donorRows.end());
                    f.bindings = bindingsOf(recolour, drawn, f.reg);
                }
                return Value::of(std::move(files));
            }));
            steps.back()->name = "boundByMod";

            //   notUndrawn: a slot the mod skips the game's draw for and has no section of: the game's ib over its vertices is shards
            steps.push_back(decide(FilesVar, {FilesVar, ROWS}, [slotObjs](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 1);
                Files files;
                for (const File& f : ref<Files>(in, 0)) {
                    const ModObj obj(f.component, f.obj);
                    bool skipsGameDraw = false;
                    for (const CollectedRow* row : rowsOf(rows, ModObj(f.component, "ib"), IniKeywords::Handling)) {
                        skipsGameDraw = skipsGameDraw || lowered(row->value) == IniKeywords::Skip;
                    }
                    const bool undrawn = std::find(slotObjs.begin(), slotObjs.end(), obj) != slotObjs.end() && rowsOf(rows, obj).empty()
                        && !rowsOf(rows, ModObj(f.component, "position")).empty() && skipsGameDraw;
                    if (!undrawn) {
                        files.push_back(f);
                    }
                }
                return Value::of(std::move(files));
            }));
            steps.back()->name = "notUndrawn";

            //   onModLayout: each texture at the register the list puts its role at (`roleRegs`): of a texture's rows (one per
            //   layout), the one at that register -- so a slot the mod binds in the plain layout gets her game light map at
            //   ps-t1, never at ps-t2
            steps.push_back(decide(FilesVar, {FilesVar, ROWS}, [roleRegs, slotOf](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 1);
                Files files;
                for (const File& f : ref<Files>(in, 0)) {
                    if (f.texture.second.empty() || roleRegs(rows, slotOf(f)).at(f.role) == f.reg) {
                        files.push_back(f);
                    }
                }
                return Value::of(std::move(files));
            }));
            steps.back()->name = "onModLayout";

            //   readByTarget: her normal maps only on a target that reads one: a plain target's layout move drops every normal
            //   map binding, so one fetched would be declared and bound by nothing
            steps.push_back(decide(FilesVar, {FilesVar}, [targetNormal](const auto& in) {
                Files files;
                for (const File& f : ref<Files>(in, 0)) {
                    if (f.role != "normalmap" || targetNormal) {
                        files.push_back(f);
                    }
                }
                return Value::of(std::move(files));
            }));
            steps.back()->name = "readByTarget";

            //   notSiblingSupplied: a file whose buffers a linked .ini binds: only its own objects
            steps.push_back(decide(FilesVar, {FilesVar, ROWS, LinkedBuffersVar}, [table, slotObjs](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 1);
                const bool ownPosition = std::any_of(table.components.begin(), table.components.end(), [&](const Component& c) {
                    return !rowsOf(rows, ModObj(c.name, "position")).empty(); });
                if (ownPosition || !ref<bool>(in, 2)) {
                    return Value::of(ref<Files>(in, 0));
                }
                Files files;
                for (const File& f : ref<Files>(in, 0)) {
                    const ModObj obj(f.component, f.obj);
                    if (std::find(slotObjs.begin(), slotObjs.end(), obj) != slotObjs.end() && !rowsOf(rows, obj).empty()) {
                        files.push_back(f);
                    }
                }
                return Value::of(std::move(files));
            }));
            steps.back()->name = "notSiblingSupplied";
            // NO `notUnneeded` (the classic list's): a branch of a merged master with no ib of its own still gets her game ib,
            // so that variant draws the whole skin from her game files where a classic character's leaves the target's own draw

            // ---- what each of the files kept is bound by, as decisions per row of the table (a row is known by #fileKey):
            //   fetched: the rows her game file is downloaded for -- downloads on, no binding of the mod's that always holds,
            //     and a texture never where its slot binds it itself (`selfBound`; a binding in only some states keeps her game
            //     file as the default for the others)
            steps.push_back(decide(FetchedVar, {FilesVar, "selfBound", DownloadsOnVar}, [](const auto& in) {
                KeySet fetched;
                const auto& selfBound = ref<KeySet>(in, 1);
                for (const File& f : ref<Files>(in, 0)) {
                    const bool always = std::any_of(f.bindings.begin(), f.bindings.end(), [](const CollectedRow& b) {
                        return GraphCollect<>::covers({b}); });
                    if (ref<bool>(in, 2) && !always && selfBound.count(fileKey(f)) == 0) {
                        fetched.insert(fileKey(f));
                    }
                }
                return Value::of(std::move(fetched));
            }));
            //   bound <row>: a texture row's lines, as a template: her game file where it is fetched, then each of the mod's
            //     resources binding it (`boundByMod`) under its own `if`
            auto boundVar = [](const std::pair<std::string, std::string>& key) { return "bound " + key.first + "/" + key.second; };
            for (const File& row : tableFiles) {
                if (row.texture.second.empty()) {
                    continue;
                }
                const std::pair<std::string, std::string> key = fileKey(row);
                steps.push_back(decide(boundVar(key), {FilesVar, FetchedVar}, [key, z3, source](const auto& in) -> std::optional<Value> {
                    const auto& fetched = ref<KeySet>(in, 1);
                    for (const File& f : ref<Files>(in, 0)) {
                        if (fileKey(f) != key || (fetched.count(key) == 0 && f.bindings.empty())) {
                            continue;
                        }
                        std::vector<CollectedRow> lines;
                        if (fetched.count(key) != 0) {
                            lines.push_back(CollectedRow::conditioned(f.reference(source), std::nullopt, f.reg));
                        }
                        lines.insert(lines.end(), f.bindings.begin(), f.bindings.end());
                        return Value::of(std::move(*GraphCollect<>::templateOf(lines, *z3)));
                    }
                    return std::nullopt;
                }));
            }
            //   gameDraw: her game's draw where the mod draws her mesh and no component writes the section -- her first
            //     component's ib (the fixer skips its draw) and its vertex limit (the fixer raises it to the merged count): a
            //     recolour only, or a mod leaving them to the game, would otherwise draw her own mesh under the merge, cut at
            //     her vertex limit
            const std::vector<ModObj> gameDraws = {ModObj(first, "ib"), ModObj(first, "other")};
            steps.push_back(decide(GameDrawVar, {FilesVar, ROWS}, [table, gameDraws](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 1);
                ObjSet found;
                for (const ModObj& obj : gameDraws) {
                    const bool written = std::any_of(table.components.begin(), table.components.end(), [&](const Component& c) {
                        return !rowsOf(rows, ModObj(c.name, obj.second)).empty(); });
                    if (!ref<Files>(in, 0).empty() && !written) {
                        found.insert(obj);
                    }
                }
                return Value::of(std::move(found));
            }));
            //   invented: the objects that get a section carrying their identity -- those with files kept and no section
            //     (downloads on), and her game's draw (`gameDraw`)
            steps.push_back(decide("invented", {FilesVar, ROWS, DownloadsOnVar, GameDrawVar}, [identity](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 1);
                ObjSet found = ref<ObjSet>(in, 3);
                if (ref<bool>(in, 2)) {
                    for (const File& f : ref<Files>(in, 0)) {
                        const ModObj obj(f.component, f.obj);
                        if (rowsOf(rows, obj).empty() && !identity(obj).empty()) {
                            found.insert(obj);
                        }
                    }
                }
                return Value::of(std::move(found));
            }));

            // ---- the files referenced: an invented section first, her buffers and index buffers where the mod binds none,
            //      then each texture row's lines (`bound <row>`) at the top of the row's object's root sections (a binding the
            //      section writes itself comes later and keeps the last word) -- after the buffer and ib fills, which never
            //      see their `if`s
            for (const ModObj& obj : objs) {
                std::vector<CollectedRow> lines;
                for (const auto& [key, value] : identity(obj)) {
                    lines.push_back(CollectedRow::conditioned(value, std::nullopt, key));
                }
                Section* section = z3 == nullptr ? nullptr : keep(GraphCollect<>::templateOf(lines, *z3,
                    IniNamingTools::getTextureOverrideRemapFix(obj.first, obj.second, source)));
                auto create = std::make_unique<GraphCreate<>>(GraphId(0, obj.first, obj.second), nullptr);
                create->z3 = z3;
                create->sectionsOf = [section](std::size_t group) {
                    return group == 0 && section != nullptr ? std::vector<Section*>{section} : std::vector<Section*>{};
                };
                steps.push_back(gate(own(std::move(create), "invent"), "invented", obj));
            }
            // a buffer or ib row's game file where the mod binds none: an ib once per section that binds none, at its top and
            // before its draw; a buffer on every part missing it, with the keys its reference carries
            for (const File& f : tableFiles) {
                if (!f.texture.second.empty()) {
                    continue;
                }
                KVPs kvps{{f.reg, f.reference(source)}};
                if (!f.perSection) {
                    kvps.insert(kvps.end(), f.refKVPs.begin(), f.refKVPs.end());
                }
                Fill* fill = keep(std::make_unique<Fill>(f.reg, Fill::makeFillMissing(std::move(kvps), f.perSection),
                    f.perSection ? RegFillMissingMode::TopdownCover : RegFillMissingMode::FillMissing, true, false, std::nullopt,
                    f.perSection, !f.perSection, std::nullopt,
                    f.perSection ? std::optional<std::string>(IniKeywords::DrawIndexed) : std::nullopt));
                PartEdits edits;
                edits.edits[ModObj(f.component, f.obj)] = {keep(std::make_unique<GraphPartEdit<>>(fill))};
                steps.push_back(gate(own(std::make_unique<GraphGroupEdit<>>(std::vector<PartEdits>{std::move(edits)}), "fetch"),
                                     FetchedVar, fileKey(f)));
            }
            for (const File& f : tableFiles) {
                if (f.texture.second.empty()) {
                    continue;
                }
                auto* add = keep(std::make_unique<RegIfTemplateAdd<>>(nullptr, RegIfTemplateAdd<>::Position::Top));
                add->templateVariable = boundVar(fileKey(f));
                PartEdits edits;
                edits.edits[ModObj(f.component, f.obj)] = {keep(std::make_unique<GraphPartEdit<>>(add))};
                steps.push_back(own(std::make_unique<GraphGroupEdit<>>(std::vector<PartEdits>{std::move(edits)}), "bind"));
            }

            if (rewrite) {
                steps = rewrite(std::move(steps), [p](std::shared_ptr<void> object) { p->keepAlive(std::move(object)); });
            }
            p->commandEdits.assign(steps.begin(), steps.end());
            return std::shared_ptr<BaseIniParser<>>(parser);
        };
    }
}
