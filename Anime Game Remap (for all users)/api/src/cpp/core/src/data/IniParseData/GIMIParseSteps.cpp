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

#include "AGRemapCore/data/IniParseData/GIMIParseSteps.h"

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/GlobalIniClassifiers.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"
#include "AGRemapCore/data/IniParseData/GIMITemplateParser.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/iftemplate/IfPredPart.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegFillMissing.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegIfTemplateAdd.h"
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
#include "AGRemapCore/tools/DownloadTools.h"
#include "AGRemapCore/tools/StringTools.h"
#include "AGRemapCore/tools/TextTools.h"
#include "AGRemapCore/tools/z3/Z3Context.h"
#include "AGRemapCore/tools/z3/Z3Predicate.h"


namespace AGRemapCore {
    namespace {
        using Base = GIMITemplateParser;
        using Classifier = Base::Classifier;
        using ModObj = Base::ModObj;
        using Graph = Base::Graph;
        using Section = Base::Section;
        using ContentPart = Base::ContentPart;
        using Value = GraphEditVariables::Value;
        using KVPs = GIMIParseSteps::KVPs;
        using EachGroup = IterGraphGroupEdit<>;

        // Hash-data keys, not .ini register names -- spelled literally for the same reason
        // HashToModObjData.cpp spells them that way.
        const std::string IbHashKey = "ib";
        const std::string BlendHashKey = "blend_vb";
        const std::string PositionHashKey = "position_vb";
        const std::string TexcoordHashKey = "texcoord_vb";

        // The VertexLimitRaise section: a hash type belonging to no drawn object of its own, and a
        // plain hash swap with no geometry behind it. That is what ("", "other") is for.
        const std::string DrawHashKey = "draw_vb";

        // The face's own diffuse. It gets a mod object of its own because the fix reaches into this graph to swap
        // the diffuse and lightmap registers, which GI 6.x swapped under everyone's feet. See GIMISteps.
        const std::string FaceDiffuseHashKey = "tex_face_diffuse";
        const std::string TexKeyPrefix = "tex_";
        const std::string FaceObjName = "face";

        // The version VertexCountData is keyed under. Every row in that table is 4.0; it is the
        // count of the model itself, which no game version since has changed.
        const std::string VertexCountVersion = "4.0";

        const std::string ConstantsSection = "constants";
        const std::string KeySectionPrefix = "key";
        const std::string ConditionKey = "condition";

        // The variables 'text' names, and 'text' with some renamed -- IniNamingTools's
        std::vector<std::string> varsIn(const std::string& text) {
            return IniNamingTools::varsIn(text);
        }

        std::string renameVars(const std::string& text, const std::map<std::string, std::string>& renames) {
            return IniNamingTools::renameVars(text, renames);
        }

        // The variable a `[Constants]` line declares (`global persist $color = 0` -> "color"), lowercased
        std::string declaredVar(const std::string& key) {
            const std::vector<std::string> vars = varsIn(key);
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
                    if (const auto* content = dynamic_cast<const IfTemplate<std::string, std::string>::ContentPart*>(part.get())) {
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

        // A toggled texture override (see readTextureOverrides): the register it binds, the resource, and the
        // condition it is bound under, as .ini predicate text (empty: always)
        struct CondBinding {
            std::string reg;
            std::string resource;
            std::string condition;
        };

        // the files of 'files', grouped by object in the order each object first appears
        std::vector<std::pair<ModObj, std::vector<const GIMIParseSteps::File*>>> byObj(const GIMIParseSteps::Files& files) {
            std::vector<std::pair<ModObj, std::vector<const GIMIParseSteps::File*>>> result;
            for (const GIMIParseSteps::File& file : files) {
                const ModObj modObj("", file.obj);
                auto found = std::find_if(result.begin(), result.end(), [&](const auto& entry) { return entry.first == modObj; });
                if (found == result.end()) {
                    result.emplace_back(modObj, std::vector<const GIMIParseSteps::File*>{});
                    found = std::prev(result.end());
                }
                found->second.push_back(&file);
            }
            return result;
        }

        // the variable 'name' of the parse, or nullptr
        template <typename T>
        T* variableOf(Base& parser, const std::string& name) {
            return parser.parseData().variables().template find<T>(name);
        }
    }


    std::string GIMIParseSteps::File::urlPath() const {
        return DownloadTools::urlPath(folder, version, prefix, file, ext);
    }


    std::string GIMIParseSteps::File::fixedName() const {
        return DownloadTools::fixedFileName(prefix, file, ext);
    }


    GIMIParseSteps::Files GIMIParseSteps::standardDownloads(const StandardFiles& standard) {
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
            entry.folder = standard.folder;
            entry.version = standard.version;
            entry.prefix = standard.prefix;
            entry.resourceKVPs = std::move(resourceKVPs);
            entry.refKVPs = std::move(refKVPs);
            entry.perSection = perSection;
            files.push_back(std::move(entry));
            return &files.back();
        };

        for (const std::string& obj : standard.drawnObjs) {
            // "head" is the mod object; "Head" is the middle of the file name AND of the .ini resource name -- the
            // object has to be in both, or head's and body's diffuse collapse into one resource
            const std::string file = TextTools::capitalize(obj);

            ObjRegs regs;
            for (const ObjRegs& override_ : standard.objRegs) {
                if (override_.obj == obj) {
                    regs = override_;
                    break;
                }
            }

            // referenced ONCE from the top of each root section the register does not fully cover: per part, a
            // body of two sequential if-blocks (GanyuTwilight) got stray ib lines, which became stray draws
            if (!regs.normalMapReg.empty()) {
                add(obj, regs.normalMapReg, "normalmap", file + "NormalMap", file + "NormalMap", ".dds", {}, {}, true);
            }
            add(obj, regs.diffuseReg, "diffuse", file + "Diffuse", file + "Diffuse", ".dds", {}, {}, true);
            if (std::find(standard.objsWithoutLightMap.begin(), standard.objsWithoutLightMap.end(), obj)
                    == standard.objsWithoutLightMap.end()) {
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
        if (standard.face) {
            File* face = add(FaceObjName, "ps-t0", "diffuse", "FaceDiffuse", "FaceDiffuse", ".dds");
            if (!standard.faceVersion.empty()) {
                face->version = standard.faceVersion;
            }
            if (!standard.facePrefix.empty()) {
                face->prefix = standard.facePrefix;
            }
        }

        // Per buffer kind. The blend needs refKVPs: a downloaded Blend.buf has to be drawn by hand
        const long long vertexCount = DownloadTools::vertexCountOf(
            VertexCountVersion, ModTypeIdTools::getName(standard.modTypeId), "");
        add("blend", IniKeywords::Vb1, "blend", IniKeywords::Blend, "Blend", ".buf",
            DownloadTools::bufResourceKVPs(standard.blendStride), DownloadTools::Download::blendRefKVPs(vertexCount));
        add("position", IniKeywords::Vb0, "position", IniKeywords::Position, "Position", ".buf",
            DownloadTools::bufResourceKVPs(standard.positionStride));
        add("texcoord", IniKeywords::Vb1, "texcoord", IniKeywords::Texcoord, "Texcoord", ".buf",
            DownloadTools::bufResourceKVPs(standard.texcoordStride));
        return files;
    }


    GIMIParseSteps::File* GIMIParseSteps::find(Files& files, const std::string& obj, const std::string& reg) {
        for (File& file : files) {
            if (file.obj == obj && file.reg == reg) {
                return &file;
            }
        }
        return nullptr;
    }


    void GIMIParseSteps::drop(Files& files, const std::string& obj, const std::string& reg) {
        files.erase(std::remove_if(files.begin(), files.end(), [&](const File& file) {
            return file.obj == obj && (reg.empty() || file.reg == reg);
        }), files.end());
    }


    /*
     * The parser the steps run in: it classifies the .ini (the drawn objects by the shared 'ib' hash and their
     * match_first_index, the rest by a hash of their own), and keeps what the steps build for as long as it lives.
     * What each step does is a method here, called by the step's edit -- the order is the row's list.
     */
    class GIMIParseSteps::Parser: public GIMITemplateParser {
        public:
            Parser(IniFile* iniFile, std::optional<int> modTypeId, std::vector<ModObj> modObjs,
                   std::unordered_map<std::string, ModObj> hashKeyOnlyToModObj,
                   std::unordered_map<std::string, Classifier::IndexModObjs> indexKeyToModObj,
                   std::vector<std::string> drawnObjs):
                GIMITemplateParser(iniFile, modTypeId, std::move(modObjs)), drawnObjs_(std::move(drawnObjs)) {

                // One section may name several mod objects -- see RaidenParser for the 3dmigoto grammar bug this
                // works around.
                this->disjointModObjs = false;

                // Copied before the classifier takes them: objIdentityKVPs needs the same two maps
                const auto hashOnlyMap = hashKeyOnlyToModObj;
                const auto indexMap = indexKeyToModObj;

                classifier_ = &this->ownClassifier(std::make_unique<Classifier>(
                    std::move(hashKeyOnlyToModObj), ctx_.modTypeHashes(),
                    std::move(indexKeyToModObj), ctx_.modTypeIndices(), ctx_.version()));

                // HASH lookups filtered to this character's own rows: a section carrying ANOTHER character's hash
                // of the same type (a YelanTranquil section in a Yelan mod's folder) is not one of this character's
                // objects. The INDEX lookup is left unfiltered: an index value is shared by every character.
                const std::string ownName = ctx_.modTypeName();
                if (!ownName.empty()) {
                    classifier_->setHashNonVersionVals({ownName, std::nullopt});
                }

                // What a section for this object would have carried, for the one case where the parser invents one
                // -- built from the very maps the classifier recognises a real section by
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

                        // An object the file that binds the buffers adopts is that file's to draw (GivenAwayVar).
                        // Drawn here as well, it would draw twice.
                        std::vector<ModObj> objs = classifier->classify(sectionName, section, *kvps);
                        const auto* givenAway = variableOf<std::vector<std::string>>(*this, GIMISteps::GivenAwayVar);
                        if (givenAway != nullptr) {
                            objs.erase(std::remove_if(objs.begin(), objs.end(), [givenAway](const ModObj& modObj) {
                                return std::find(givenAway->begin(), givenAway->end(), modObj.second) != givenAway->end();
                            }), objs.end());
                        }
                        return objs;
                    });
            }

            // The objects of this file a sibling adopts are not classified here: a classification rule, asked
            // before the sections are sorted
            void getSectionTargets() override {
                std::vector<std::string> givenAway;
                fileGivenAway(givenAway);
                this->parseData().variables().setObject(GIMISteps::GivenAwayVar, std::move(givenAway));
                GIMITemplateParser::getSectionTargets();
            }

            Step* keep(std::unique_ptr<Step> step) {
                return &this->ownStep(std::move(step));
            }

            void keepAlive(std::shared_ptr<void> object) {
                kept_.push_back(std::move(object));
            }

            void setList(std::vector<Step*> steps) {
                this->commandEdits.assign(steps.begin(), steps.end());
            }

            // ------------------------------------------------------------------------------------- readRecolours

            // The (object, register) a tex_<obj>_<role> key binds at -- the register 'files' references the object's
            // texture of that role at -- or an empty register for a texture no file of the table fills
            static std::pair<ModObj, std::string> bindingOf(const Files& files, const std::string& key) {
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
                for (const File& file : files) {
                    if (file.obj == obj && file.role == role && role != "ib") {
                        return {ModObj("", obj), file.reg};
                    }
                }
                return none;
            }

            // Reads the `this =` overrides of the character's own textures: this file's, and -- for a file that
            // draws the mesh itself -- its linked .ini files' (NeuvilletteMelusent1's tex.ini shape). A sibling's
            // resource cannot be named across .ini files, so it is declared again in this one under a RemapRef name.
            //
            // A RECOLOUR BEHIND A TOGGLE KEEPS ITS TOGGLE (2026-10-08): an override inside `if $color == 0` is bound
            // after the object's download under the same `if` (bindRecolours). A SIBLING's variable cannot be read
            // from this file, so its condition is carried under a copy of the variable, which this file declares and
            // drives with a copy of the sibling's key sections (CarriedVar). CherryHutao6's `left` key, on Hu Tao.
            std::vector<GIMISteps::Recolour> readRecolours(const Files& files) {
                textureBindings_.clear();
                std::map<ModObj, std::vector<CondBinding>> condBindings;
                carried_.clear();
                siblingRefs_.clear();
                ownTextureOverrides_ = false;
                needsSourceModel_ = false;

                IniFile* iniFile = this->getIniFile();
                const std::string ownName = ctx_.modTypeName();
                if (iniFile != nullptr && ctx_.modTypeHashes() != nullptr && !ownName.empty()) {
                    const IfTemplates& own = iniFile->getIfTemplates();
                    const std::set<std::string> ownVars = declaredVars(own);

                    // (object, register) -> the resource to bind and the `if` blocks it is bound in; this file's
                    // first, which win
                    std::map<std::pair<ModObj, std::string>, CondBinding> bindings;
                    std::set<std::string> carriedNames;
                    auto addOverrides = [&](IniFile& ini, const std::function<std::string(const std::string&)>& resourceOf,
                                            bool isOwn) {
                        const IfTemplates& templates = ini.getIfTemplates();
                        std::map<std::string, std::string> carried;
                        for (const auto& [hash, row] : textureOverrides(ini)) {
                            // every object the texture is drawn on: one texture may serve several
                            std::vector<std::pair<ModObj, std::string>> targets;
                            for (const std::string& key : textureKeysOf(*ctx_.modTypeHashes(), ownName, hash)) {
                                std::pair<ModObj, std::string> target = bindingOf(files, key);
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
                                ownTextureOverrides_ = true;

                                // A texture the target draws too is recoloured there by the override itself; only
                                // one the target does not share needs the source's model. And never the FACE's: its
                                // override is carried onto the target's face hash with the face section.
                                const bool drawnObj = std::any_of(targets.begin(), targets.end(),
                                    [](const std::pair<ModObj, std::string>& target) { return target.first.second != FaceObjName; });
                                needsSourceModel_ = needsSourceModel_ || (drawnObj && GlobalIniClassifiers::claims(hash) <= 1);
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
                                std::optional<std::string> renamed = carryCondition(templates, condition, ownVars, carried);
                                condition = renamed.has_value() ? std::move(*renamed) : std::string();
                            }
                            for (const auto& target : targets) {
                                bindings.emplace(target, CondBinding{target.second, resource, condition});
                            }
                        }

                        if (!isOwn) {
                            carrySections(templates, carried, ownVars, carriedNames);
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

                    for (const auto& [target, binding] : bindings) {
                        if (!binding.condition.empty()) {
                            condBindings[target.first].push_back(binding);
                            continue;
                        }
                        textureBindings_[target.first].emplace_back(target.second, binding.resource);
                    }
                }

                // the copies of a sibling's toggles: the fix declares them in every .ini it writes (carryToggles)
                this->parseData().variables().setObject(GIMISteps::CarriedVar, carried_);

                // each object's plain recolours, then its toggled ones, in the order they are bound
                std::vector<GIMISteps::Recolour> recolours;
                for (const auto& [modObj, binds] : textureBindings_) {
                    for (const auto& [reg, resource] : binds) {
                        recolours.push_back(GIMISteps::Recolour{modObj, reg, resource, ""});
                    }
                }
                for (const auto& [modObj, binds] : condBindings) {
                    for (const CondBinding& binding : binds) {
                        recolours.push_back(GIMISteps::Recolour{modObj, binding.reg, binding.resource, binding.condition});
                    }
                }
                return recolours;
            }

            // Whether a `[Key...]` section of 'templates' sets the variable 'var' (lowercased)
            static bool keySets(const IfTemplates& templates, const std::string& var) {
                for (const auto& entry : templates) {
                    if (entry.second == nullptr || !StringTools::startsWith(StringTools::toLower(entry.first), KeySectionPrefix)) {
                        continue;
                    }
                    for (const auto& part : entry.second->parts()) {
                        const auto* content = dynamic_cast<const IfTemplate<std::string, std::string>::ContentPart*>(part.get());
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

            // A SIBLING override's condition, reading this file's copies of the sibling's variables -- or nothing
            // when one cannot be read here. A variable the sibling declares and one of its key sections sets (a
            // toggle) is carried, as `$<name>RemapRef`; one this file declares itself is read as it is (`$active`).
            static std::optional<std::string> carryCondition(
                    const IfTemplates& sibling, const std::string& condition,
                    const std::set<std::string>& ownVars, std::map<std::string, std::string>& carried) {
                const std::set<std::string> siblingVars = declaredVars(sibling);
                std::map<std::string, std::string> renames;
                for (const std::string& var : varsIn(condition)) {
                    if (renames.count(var) != 0) {
                        continue;
                    }
                    if (siblingVars.count(var) != 0 && keySets(sibling, var)) {
                        renames.emplace(var, var + IniKeywords::RemapRef);
                    } else if (ownVars.count(var) == 0) {
                        return std::nullopt;
                    }
                }

                carried.insert(renames.begin(), renames.end());
                return renameVars(condition, renames);
            }

            // The copies 'carried' names (lowercased sibling variable -> copy): a `[Constants]` declaring each the
            // way the sibling does, and each sibling key section that sets one, as `[<its name>RemapRef]`. A key's
            // other variables are dropped, and so is a `condition` reading one this file cannot see.
            void carrySections(const IfTemplates& sibling, const std::map<std::string, std::string>& carried,
                               const std::set<std::string>& ownVars, std::set<std::string>& carriedNames) {
                if (carried.empty()) {
                    return;
                }

                std::set<std::string> visible = ownVars;
                for (const auto& entry : carried) {
                    visible.insert(StringTools::toLower(entry.second));
                }

                KVPs constants;
                for (const auto& entry : sibling) {
                    if (entry.second == nullptr || StringTools::toLower(entry.first) != ConstantsSection) {
                        continue;
                    }
                    for (const auto& part : entry.second->parts()) {
                        const auto* content = dynamic_cast<const IfTemplate<std::string, std::string>::ContentPart*>(part.get());
                        if (content == nullptr) {
                            continue;
                        }
                        for (const auto& kvp : content->entries()) {
                            const std::string var = declaredVar(kvp.first);
                            if (carried.count(var) != 0 && carriedNames.insert("$" + var).second) {
                                constants.emplace_back(renameVars(std::string(StringTools::strip(kvp.first)), carried),
                                                       std::string(StringTools::strip(kvp.second)));
                            }
                        }
                    }
                }
                if (!constants.empty()) {
                    carried_.push_back(GIMISteps::Ref{"Constants", std::move(constants)});
                }

                for (const auto& entry : sibling) {
                    if (entry.second == nullptr || !StringTools::startsWith(StringTools::toLower(entry.first), KeySectionPrefix)) {
                        continue;
                    }

                    KVPs body;
                    bool setsCarried = false;
                    for (const auto& part : entry.second->parts()) {
                        const auto* content = dynamic_cast<const IfTemplate<std::string, std::string>::ContentPart*>(part.get());
                        if (content == nullptr) {
                            continue;
                        }
                        for (const auto& kvp : content->entries()) {
                            const std::string key(StringTools::strip(kvp.first));
                            if (StringTools::startsWith(key, "$")) {
                                auto found = carried.find(StringTools::toLower(key.substr(1)));
                                if (found != carried.end()) {
                                    body.emplace_back("$" + found->second, std::string(StringTools::strip(kvp.second)));
                                    setsCarried = true;
                                }
                                continue;
                            }

                            if (StringTools::toLower(key) == ConditionKey) {
                                const std::string condition = renameVars(kvp.second, carried);
                                const std::vector<std::string> vars = varsIn(condition);
                                if (!std::all_of(vars.begin(), vars.end(), [&visible](const std::string& var) { return visible.count(var) != 0; })) {
                                    continue;
                                }
                                body.emplace_back(key, std::string(StringTools::strip(condition)));
                                continue;
                            }
                            body.emplace_back(key, std::string(StringTools::strip(kvp.second)));
                        }
                    }

                    const std::string name = entry.first + IniKeywords::RemapRef;
                    if (setsCarried && carriedNames.insert(StringTools::toLower(name)).second) {
                        carried_.push_back(GIMISteps::Ref{name, std::move(body)});
                    }
                }
            }

            // ----------------------------------------------------------------------------- the adoptions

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
            // objects of THIS file that a sibling binding the buffers adopts -- asked exactly as that sibling's
            // readAdoptions asks it, so the two files cannot disagree.
            void fileGivenAway(std::vector<std::string>& givenAway) {
                IniFile* iniFile = this->getIniFile();
                if (iniFile == nullptr || !iniFile->getFile().has_value() || bindsPosition(*iniFile)) {
                    return;
                }

                IniFile self(*iniFile->getFile());
                const IfTemplates& own = self.getIfTemplates();
                for (IniFile* linked : iniFile->linkedInis()) {
                    IniFile& sibling = *linked;
                    const IfTemplates& theirs = sibling.getIfTemplates();
                    if (!bindsPosition(sibling)) {
                        continue;
                    }
                    for (const std::string& obj : drawnObjs_) {
                        const std::pair<std::string, std::string> id = objIdentity(obj);
                        if (id.first.empty() || id.second.empty() || !sectionWith(theirs, id).empty()) {
                            continue;
                        }
                        const std::string root = sectionWith(own, id);
                        if (!root.empty() && adoptable(self, root, theirs)
                                && std::find(givenAway.begin(), givenAway.end(), obj) == givenAway.end()) {
                            givenAway.push_back(obj);
                        }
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

            // The adoption steps' edits: the sibling's sections, renamed (adoptedCopies), copied into the object's
            // graph by a GraphCreate -- after the .ini is classified, so nothing is put in the .ini for the classifier
            EachGroup::GroupEdits adoptEdits() {
                EachGroup::GroupEdits result;
                adoptedRefs_.clear();
                adoptedObjs_.clear();
                adoptedGraphs_.clear();
                adoptedSections_.clear();

                IniFile* iniFile = this->getIniFile();
                const auto* adoptions = variableOf<std::vector<GIMISteps::Adoption>>(*this, GIMISteps::AdoptedVar);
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
                    adoptedObjs_.insert(adoption.obj);
                }
                return result;
            }

            // ----------------------------------------------------------------------------- chooseDownloads

            // Which of 'files' this parse references (see GIMIParseSteps::chooseDownloads)
            Files chooseDownloads(Files files) {
                recolourOnly_ = false;

                // a texture a plain recolour replaces is never referenced: the recolour is bound in its place
                const auto* recolours = variableOf<std::vector<GIMISteps::Recolour>>(*this, GIMISteps::RecoloursVar);
                if (recolours != nullptr) {
                    for (const GIMISteps::Recolour& recolour : *recolours) {
                        if (recolour.condition.empty()) {
                            drop(files, recolour.obj.second, recolour.reg);
                        }
                    }
                }

                if (targetsBindSomething()) {
                    dropUndrawnObjDownloads(files);
                    dropSiblingSuppliedDownloads(files);
                    dropUnneededObjDownloads(files);
                } else if (!needsSourceModel_ || (ownTextureOverrides_ && siblingDrawsMesh())) {
                    // A FILE WITH NOTHING OF THE CHARACTER TO REMAP GETS NO DOWNLOADS: a file that only overrides UI
                    // icons, watches the position hash, or recolours a texture the target draws too, drew a second
                    // vanilla model over the real mod. So does a recolour whose mesh a SIBLING .ini draws.
                    textureBindings_.clear();
                    carried_.clear();
                    this->parseData().variables().setObject(GIMISteps::RecoloursVar, std::vector<GIMISteps::Recolour>{});
                    this->parseData().variables().setObject(GIMISteps::CarriedVar, carried_);
                    files.clear();
                } else {
                    recolourOnly_ = true;
                }

                this->parseData().variables().setObject(RecolourOnlyVar, recolourOnly_);
                return files;
            }

            // AN OBJECT THE MOD LEAVES UNDRAWN GETS NO DOWNLOAD (2026-10-10). A mod that carries the character's
            // buffers and skips its index buffer (`handling = skip`) draws exactly the objects it writes a section for;
            // the game's index buffer drawn over the MOD's vertices is shards. A mod that does not skip keeps them.
            void dropUndrawnObjDownloads(Files& files) {
                IniFile* iniFile = this->getIniFile();
                if (iniFile == nullptr) {
                    return;
                }

                const auto& targets = this->sectionTargets();
                auto sectionsOf = [&](const ModObj& modObj) -> const std::vector<std::string>* {
                    auto found = targets.find(modObj);
                    return (found == targets.end() || found->second.empty()) ? nullptr : &found->second;
                };

                const std::vector<std::string>* ibSections = sectionsOf(ModObj("", "ib"));
                if (sectionsOf(ModObj("", "position")) == nullptr || ibSections == nullptr) {
                    return;
                }

                // through `run =` and in any branch: a merged master skips inside its CommandList<Char>IB
                bool skips = false;
                for (const std::string& name : *ibSections) {
                    auto graph = iniFile->sectionGraph(name);
                    for (const auto& handling : GraphCollect<>::rowsOf(graph, IniKeywords::Handling)) {
                        if (StringTools::equalsIgnoreCase(handling.value, "skip")) {
                            skips = true;
                            break;
                        }
                    }
                    if (skips) {
                        break;
                    }
                }
                if (!skips) {
                    return;
                }

                for (const std::string& obj : drawnObjs_) {
                    if (sectionsOf(ModObj("", obj)) == nullptr && adoptedObjs_.count(obj) == 0) {
                        drop(files, obj);
                    }
                }
            }

            // A FILE WHOSE MESH A SIBLING BINDS GETS NONE OF THE MODEL'S DOWNLOADS (2026-10-11): when a sibling binds
            // this character's position buffer, this file keeps only its own objects.
            void dropSiblingSuppliedDownloads(Files& files) {
                auto own = this->sectionTargets().find(ModObj("", "position"));
                if ((own != this->sectionTargets().end() && !own->second.empty()) || !siblingBindsPosition()) {
                    return;
                }

                for (const std::string& kind : {"blend", "position", "texcoord"}) {
                    drop(files, kind);
                }
                for (const std::string& obj : drawnObjs_) {
                    auto found = this->sectionTargets().find(ModObj("", obj));
                    if (found == this->sectionTargets().end() || found->second.empty()) {
                        drop(files, obj);
                    }
                }
            }

            // A DOWNLOADED IB IS NEEDED ONLY IN A STATE THAT DRAWS WITHOUT THE MOD'S OWN (2026-10-11). Per object,
            // over every value of the mod's variables:
            //
            //   drawn without the mod's ib  =  !ib && (draws || (vb0 && !skip))
            //
            // Only when that can hold is the ib download kept; when the object cannot be drawn in ANY state its
            // texture downloads go too. Z3 does not know a toggle's range, so this only ever drops a download no
            // state needs.
            void dropUnneededObjDownloads(Files& files) {
                IniFile* iniFile = this->getIniFile();
                if (iniFile == nullptr) {
                    return;
                }

                const auto& targets = this->sectionTargets();
                auto sectionsOf = [&](const ModObj& modObj) {
                    auto found = targets.find(modObj);
                    return (found == targets.end()) ? std::vector<std::string>() : found->second;
                };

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

                // a mod with no position section of its own is drawn from the DOWNLOADED model and needs them all
                const std::vector<std::string> positionSections = sectionsOf(ModObj("", "position"));
                if (positionSections.empty()) {
                    return;
                }

                const std::vector<std::string> ibSections = sectionsOf(ModObj("", "ib"));
                const Z3Predicate vb0 = anyOf(positionSections, IniKeywords::Vb0, any);
                const Z3Predicate sharedDraws = anyOf(ibSections, IniKeywords::DrawIndexed, any) | anyOf(ibSections, "draw", any);
                const Z3Predicate sharedSkip = anyOf(ibSections, IniKeywords::Handling, isSkip);

                for (const std::string& obj : drawnObjs_) {
                    const ModObj modObj("", obj);
                    const bool hasFiles = std::any_of(files.begin(), files.end(), [&](const File& file) { return file.obj == obj; });
                    const std::vector<std::string> sections = sectionsOf(modObj);
                    Graph* adopted = adoptedObjs_.count(obj) != 0 ? this->getCommandGraph(modObj) : nullptr;
                    if (!hasFiles || (sections.empty() && adopted == nullptr)) {
                        continue;
                    }
                    auto objAnyOf = [&](const std::string& key, const std::function<bool(const std::string&)>& accept) {
                        return adopted != nullptr ? anyOfGraph(*adopted, key, accept) : anyOf(sections, key, accept);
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
            }

            // ----------------------------------------------------------------------------- fillDownloads

            // THE DOWNLOADS ARE STEPS (2026-11-15). Where the mod leaves out one of the game's files the parser
            // references it (RegFillMissing); an object the mod has no section for gets one carrying what matches its
            // draw and its references; and the parse files what it referenced (GIMISteps::DownloadsVar) for the
            // fixer's declareDownloads to declare and fetch.
            EachGroup::GroupEdits fillEdits() {
                EachGroup::GroupEdits result;
                fills_.clear();
                fillParts_.clear();

                std::vector<GIMISteps::Download> referenced;
                std::vector<GIMISteps::Download> invented;
                IniFile* iniFile = this->getIniFile();
                const auto* files = variableOf<Files>(*this, FilesVar);
                if (iniFile == nullptr || iniFile->downloadMode == DownloadMode::Disabled || files == nullptr) {
                    return result;
                }

                const std::string modName = ctx_.modTypeName();
                auto recordOf = [&](const File& file) {
                    GIMISteps::Download download;
                    download.obj = ModObj("", file.obj);
                    download.reg = file.reg;
                    download.name = file.name;
                    download.resource = IniNamingTools::getRemapDLResourceName(
                        TextTools::capitalize(modName) + TextTools::capitalize(file.name));
                    download.keys = file.resourceKVPs;
                    download.url = DownloadTools::downloadFolder() + "/" + file.urlPath();
                    download.file = file.fixedName();
                    return download;
                };

                const auto objs = byObj(*files);

                // the objects the mod has no section for, asked before any is given one
                std::set<ModObj> missing;
                for (const auto& entry : objs) {
                    Graph* graph = this->getCommandGraph(entry.first);
                    if (graph != nullptr && graph->isEmpty()) {
                        missing.insert(entry.first);
                    }
                }

                // an object the mod has no section for: one carrying what matches its draw and the references to its
                // files, in the order the parser always wrote them -- the first reference, what identifies the object
                // at the front, then each later one at the front (once per section) or after the rest
                for (const auto& [modObj, objFiles] : objs) {
                    Graph* graph = this->getCommandGraph(modObj);
                    if (graph == nullptr || missing.count(modObj) == 0 || objFiles.empty()) {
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

                    // the object's graph is the section itself, not a copy: the recolour bindings after this edit the
                    // section the .ini holds
                    graph->build(std::unordered_map<std::string, Section*>{{name, section}}, std::vector<std::string>{name});
                }

                // every other file, referenced where the mod leaves it out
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

                for (const auto& [modObj, objFiles] : objs) {
                    Graph* graph = this->getCommandGraph(modObj);
                    if (graph == nullptr || missing.count(modObj) != 0) {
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
                this->parseData().variables().setObject(GIMISteps::DownloadsVar, std::move(referenced));
                return result;
            }

            // ----------------------------------------------------------------------------- bindRecolours

            // THE RECOLOURS ARE BOUND BY STEPS (2026-11-16), at the TOP of the object's entry section, where a
            // download is bound too: a GIMI TextureOverride binds for its whole draw, and one the mod wrote itself
            // that binds the register as well keeps the last word.
            //
            // A plain recolour is a RegIfTemplateAdd of its line. A toggled one replaces the object's download for the
            // register: a RegRemove of the download line, and a RegIfTemplateAdd of the download first, then the
            // recolour under the override's own `if` blocks --
            //
            //     ps-t1 = Resource<Mod>HeadDiffuseRemapDL
            //     if $colorRemapRef == 0
            //         ps-t1 = ResourceHuTaoCherryHeadDiffuseRemapRef
            //     endif
            //
            // A register with no download there is one the mod binds itself, which a `this =` never reaches on the
            // source either.
            EachGroup::GroupEdits recolourEdits() {
                EachGroup::GroupEdits result;
                recolourParts_.clear();
                recolourAdds_.clear();
                recolourRemoves_.clear();
                recolourTemplates_.clear();
                condBound_.clear();

                IniFile* iniFile = this->getIniFile();
                const auto* recolours = variableOf<std::vector<GIMISteps::Recolour>>(*this, GIMISteps::RecoloursVar);
                if (iniFile == nullptr || recolours == nullptr || recolours->empty()) {
                    return result;
                }
                if (recolourZ3_ == nullptr) {
                    recolourZ3_ = std::make_unique<Z3Context>();
                }

                // the object's entry section: where its downloads are bound
                auto rootOf = [this](const ModObj& modObj) -> std::string {
                    Graph* graph = this->getCommandGraph(modObj);
                    return (graph == nullptr || graph->isEmpty() || graph->roots().empty()) ? std::string() : graph->roots().front();
                };
                auto onRoot = [](const std::string& root) {
                    return [root](const std::string& name, const Section&) { return name == root; };
                };
                auto addTemplate = [&](GraphGroupEdit<>::IniEdits& perObj, const ModObj& modObj, const std::string& root,
                                       std::vector<std::unique_ptr<IfTemplatePart>> parts) {
                    recolourTemplates_.push_back(std::make_unique<Section>(std::move(parts), this->config().runConfig, root));
                    auto add = std::make_unique<RegIfTemplateAdd<>>(recolourTemplates_.back().get(), RegIfTemplateAdd<>::Position::Top);
                    add->sectionFilter = onRoot(root);
                    recolourParts_.push_back(std::make_unique<GraphPartEdit<>>(add.get()));
                    perObj.edits[modObj].push_back(recolourParts_.back().get());
                    recolourAdds_.push_back(std::move(add));
                };

                // the plain recolours, each object's in one block; the toggled ones, by object, in the order read
                GraphGroupEdit<>::IniEdits plain;
                plain.edits = {};
                std::vector<std::pair<ModObj, KVPs>> plainOf;
                std::vector<std::pair<ModObj, std::vector<const GIMISteps::Recolour*>>> toggledOf;
                for (const GIMISteps::Recolour& recolour : *recolours) {
                    const ModObj modObj(recolour.obj.first, recolour.obj.second);
                    if (recolour.condition.empty()) {
                        auto found = std::find_if(plainOf.begin(), plainOf.end(), [&](const auto& e) { return e.first == modObj; });
                        if (found == plainOf.end()) {
                            plainOf.emplace_back(modObj, KVPs{});
                            found = std::prev(plainOf.end());
                        }
                        found->second.emplace_back(recolour.reg, recolour.resource);
                        continue;
                    }
                    auto found = std::find_if(toggledOf.begin(), toggledOf.end(), [&](const auto& e) { return e.first == modObj; });
                    if (found == toggledOf.end()) {
                        toggledOf.emplace_back(modObj, std::vector<const GIMISteps::Recolour*>{});
                        found = std::prev(toggledOf.end());
                    }
                    found->second.push_back(&recolour);
                }

                for (auto& [modObj, kvps] : plainOf) {
                    const std::string root = rootOf(modObj);
                    if (root.empty()) {
                        continue;
                    }
                    std::vector<std::unique_ptr<IfTemplatePart>> parts;
                    parts.push_back(std::make_unique<ContentPart>(kvps, 0));
                    addTemplate(plain, modObj, root, std::move(parts));
                }

                // the toggled ones: which registers carry a download is read off the entry section's first part,
                // where the fills referenced it
                GraphGroupEdit<>::IniEdits toggled;
                toggled.edits = {};
                for (const auto& [modObj, bindings] : toggledOf) {
                    const std::string root = rootOf(modObj);
                    Graph* objGraph = this->getCommandGraph(modObj);
                    Section* section = (root.empty() || objGraph == nullptr) ? nullptr : objGraph->getSection(root, false);
                    auto* first = (section == nullptr || section->parts().empty())
                                ? nullptr : dynamic_cast<ContentPart*>(section->parts().front().get());
                    if (first == nullptr) {
                        continue;
                    }

                    KVPs downloaded;
                    std::vector<std::pair<std::string, KVPs>> groups;
                    std::vector<std::pair<std::string, std::optional<RegRemove<>::RemoveKeyCheck>>> removals;
                    for (const GIMISteps::Recolour* binding : bindings) {
                        std::optional<std::string> download;
                        for (const std::string& val : first->getVals(binding->reg)) {
                            const std::string stripped(StringTools::strip(val));
                            if (StringTools::endsWith(stripped, IniKeywords::RemapDL)) {
                                download = stripped;
                                break;
                            }
                        }
                        if (!download.has_value()) {
                            continue;
                        }

                        removals.emplace_back(binding->reg, RegRemove<>::RemoveKeyCheck(
                            [downloadName = *download](long long, const std::string& val) {
                                return std::string(StringTools::strip(val)) == downloadName;
                            }));
                        downloaded.emplace_back(binding->reg, *download);

                        auto group = std::find_if(groups.begin(), groups.end(),
                            [&binding](const auto& g) { return g.first == binding->condition; });
                        if (group == groups.end()) {
                            groups.emplace_back(binding->condition, KVPs{});
                            group = std::prev(groups.end());
                        }
                        group->second.emplace_back(binding->reg, binding->resource);
                        condBound_.insert(binding->resource);
                    }
                    if (groups.empty()) {
                        continue;
                    }

                    auto remove = std::make_unique<RegRemove<>>(std::move(removals));
                    recolourParts_.push_back(std::make_unique<RegPartEdit<>>(remove.get(),
                        [root](const std::string& name) { return name == root; }));
                    toggled.edits[modObj].push_back(recolourParts_.back().get());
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
                    addTemplate(toggled, modObj, root, std::move(parts));
                }

                result.edits.push_back(std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(plain)}));
                result.edits.push_back(std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(toggled)}));
                return result;
            }

            // ----------------------------------------------------------------------------- declareRefs

            // The resources of a linked .ini this file binds: the fix declares them, after the downloads (its
            // declareDownloads step)
            std::vector<GIMISteps::Ref> declareRefs() {
                declareSiblingRefs(false);
                std::vector<GIMISteps::Ref> refs;
                for (auto& [name, keys] : siblingRefDecls_) {
                    refs.push_back(GIMISteps::Ref{name, keys});
                }
                return refs;
            }

            // ----------------------------------------------------------------------------- recolourDraw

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

            std::unique_ptr<Run> run;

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

            // The toggled recolours bindRecolours bound count as bound too
            void addBound(std::set<std::string>& bound) const override {
                bound.insert(condBound_.begin(), condBound_.end());
            }

        private:
            std::vector<std::string> drawnObjs_;
            Classifier* classifier_ = nullptr;     // owned by the base (ownClassifier)
            std::vector<std::shared_ptr<void>> kept_;

            // whether any of the character's textures this file overrides is one the target does not draw itself
            bool needsSourceModel_ = false;
            bool recolourOnly_ = false;

            // the copies of a sibling's toggles (GIMISteps::CarriedVar)
            std::vector<GIMISteps::Ref> carried_;

            // the objects this file adopts, and what the adoption copies them from, kept as long as the parser: the
            // copies first, so the graphs borrowing them go before them
            std::set<std::string> adoptedObjs_;
            std::vector<std::unique_ptr<Section>> adoptedSections_;
            std::vector<std::unique_ptr<Graph>> adoptedGraphs_;

            // what the download fills are built from
            std::vector<std::unique_ptr<RegFillMissing<>>> fills_;
            std::vector<std::unique_ptr<GraphPartEdit<>>> fillParts_;

            // what the recolour edits are built from; the context first, so the templates' `if` parts go before it
            std::unique_ptr<Z3Context> recolourZ3_;
            std::vector<std::unique_ptr<Section>> recolourTemplates_;
            std::vector<std::unique_ptr<RegIfTemplateAdd<>>> recolourAdds_;
            std::vector<std::unique_ptr<RegRemove<>>> recolourRemoves_;
            std::vector<std::unique_ptr<GraphGroupEdit<>::PartEdit>> recolourParts_;
            std::set<std::string> condBound_;
    };


    namespace {
        // a step deciding a record: 'decide' makes the variable 'into' when the parser files the step
        GIMIParseSteps::Step* decision(GIMIParseSteps::Run& run, const std::string& name, std::vector<std::string> inputs,
                                       std::function<Value()> decide, const std::string& into) {
            auto step = std::make_unique<GraphVarApply>(std::move(inputs),
                [decide = std::move(decide)](const std::vector<const Value*>&) -> std::optional<Value> { return decide(); },
                into);
            step->name = name;
            return run.parser.keep(std::move(step));
        }

        // a step editing the parser's graphs: 'edits' builds its edits when it runs (the parser has one group)
        GIMIParseSteps::Step* editing(GIMIParseSteps::Run& run, const std::string& name,
                                      std::function<EachGroup::GroupEdits()> edits) {
            auto step = std::make_unique<EachGroup>([edits = std::move(edits)](std::size_t iniIndex, EachGroup::GraphGroups&) {
                return iniIndex == 0 ? edits() : EachGroup::GroupEdits{};
            });
            step->name = name;
            return run.parser.keep(std::move(step));
        }
    }


    IniParseBuilder::Factory GIMIParseSteps::parser(ModTypeId modTypeId, std::vector<std::string> drawnObjs,
                                                    std::function<Steps(Run& run)> steps) {
        // FOUR kinds of mod object:
        //
        //  * the drawn objects all share one 'ib' and are told apart by the match_first_index that follows it --
        //    each keyed by the last two index columns of its own Indices row, (component, object)
        //  * blend/position/texcoord are each named outright by their own hash
        //  * ("", "ib") is the section carrying the 'ib' hash and NO match_first_index at all -- the shared draw call.
        //    With "ib" in BOTH maps, a part whose index matches resolves to a drawn object, and one with no index
        //    falls through to the hash-only entry (GIMISectionClassifier::classify)
        //  * ("", "other") and ("", "face") are each named by a hash of their own, like the buffers
        std::vector<ModObj> ibModObjs;
        for (const std::string& obj : drawnObjs) {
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
        const long long vertexCount = DownloadTools::vertexCountOf(VertexCountVersion, ModTypeIdTools::getName(modTypeId), "");

        return [modObjs, hashKeyOnlyToModObj, indexKeyToModObj, modTypeId, drawnObjs, vertexCount, steps](
                   IniFile* iniFile, std::optional<int> fileModTypeId) {
            auto parser = std::make_shared<Parser>(iniFile, fileModTypeId, modObjs, hashKeyOnlyToModObj, indexKeyToModObj,
                                                   drawnObjs);
            parser->run = std::make_unique<Run>(*parser, modTypeId, drawnObjs, vertexCount);
            parser->setList(steps(*parser->run));
            return std::shared_ptr<BaseIniParser<>>(parser);
        };
    }


    void GIMIParseSteps::keepAlive(Run& run, std::shared_ptr<void> object) {
        run.parser.keepAlive(std::move(object));
    }


    GIMIParseSteps::Step* GIMIParseSteps::readRecolours(Run& run, Files files) {
        Parser& parser = run.parser;
        return decision(run, "readRecolours", {}, [&parser, files = std::move(files)]() {
            return Value::of(parser.readRecolours(files));
        }, GIMISteps::RecoloursVar);
    }


    GIMIParseSteps::Step* GIMIParseSteps::readAdoptions(Run& run) {
        Parser& parser = run.parser;
        return decision(run, "readAdoptions", {}, [&parser]() {
            return Value::of(parser.readAdoptions());
        }, GIMISteps::AdoptedVar);
    }


    GIMIParseSteps::Step* GIMIParseSteps::adopt(Run& run) {
        Parser& parser = run.parser;
        return editing(run, "adopt", [&parser]() { return parser.adoptEdits(); });
    }


    GIMIParseSteps::Step* GIMIParseSteps::chooseDownloads(Run& run, Files files) {
        Parser& parser = run.parser;
        return decision(run, "chooseDownloads", {}, [&parser, files = std::move(files)]() {
            return Value::of(parser.chooseDownloads(files));
        }, FilesVar);
    }


    GIMIParseSteps::Step* GIMIParseSteps::fillDownloads(Run& run) {
        Parser& parser = run.parser;
        return editing(run, "fillDownloads", [&parser]() { return parser.fillEdits(); });
    }


    GIMIParseSteps::Step* GIMIParseSteps::bindRecolours(Run& run) {
        Parser& parser = run.parser;
        return editing(run, "bindRecolours", [&parser]() { return parser.recolourEdits(); });
    }


    GIMIParseSteps::Step* GIMIParseSteps::declareRefs(Run& run) {
        Parser& parser = run.parser;
        return decision(run, "declareRefs", {}, [&parser]() {
            return Value::of(parser.declareRefs());
        }, GIMISteps::RefsVar);
    }


    GIMIParseSteps::Step* GIMIParseSteps::recolourDraw(Run& run, int positionStride) {
        Parser& parser = run.parser;
        const long long vertexCount = run.vertexCount;
        return editing(run, "recolourDraw", [&parser, vertexCount, positionStride]() {
            const bool* recolourOnly = variableOf<bool>(parser, RecolourOnlyVar);
            if (recolourOnly != nullptr && *recolourOnly) {
                parser.inventSection(ModObj("", "ib"), "IB", {{IniKeywords::Handling, "skip"}});
                if (vertexCount > 0) {
                    parser.inventSection(ModObj("", "other"), "VertexLimitRaise",
                                         {{"override_byte_stride", std::to_string(positionStride)},
                                          {"override_vertex_count", std::to_string(vertexCount)}});
                }
            }
            return EachGroup::GroupEdits{};
        });
    }
}
