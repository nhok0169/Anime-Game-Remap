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

#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollect.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/data/IniParseData/GIMICharParser.h"

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/IniGraphModObjKeywords.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/constants/GlobalIniClassifiers.h"
#include "AGRemapCore/model/iftemplate/IfPredPart.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegFillMissing.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegIfTemplateAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCreate.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegRemove.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupPartEdits.h"
#include "AGRemapCore/model/strategies/iniParsers/GIMIParser.h"
#include "AGRemapCore/model/strategies/iniParsers/GIMISectionClassifier.h"
#include "AGRemapCore/model/strategies/iniParsers/IniFileParseContext.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"
#include "AGRemapCore/data/IniParseData/GIMITemplateParser.h"
#include "AGRemapCore/tools/DownloadTools.h"
#include "AGRemapCore/tools/StringTools.h"
#include "AGRemapCore/tools/TextTools.h"
#include "AGRemapCore/tools/z3/Z3Context.h"
#include "AGRemapCore/tools/z3/Z3Predicate.h"


namespace AGRemapCore {
    namespace {
        using Parser = GIMITemplateParser;
        using Classifier = Parser::Classifier;
        using ModObj = Parser::ModObj;

        // Hash-data keys, not .ini register names -- spelled literally for the same reason
        // HashToModObjData.cpp spells them that way.
        const std::string IbHashKey = "ib";
        const std::string BlendHashKey = "blend_vb";
        const std::string PositionHashKey = "position_vb";
        const std::string TexcoordHashKey = "texcoord_vb";

        // The VertexLimitRaise section: a hash type belonging to no drawn object of its own, and a
        // plain hash swap with no geometry behind it. That is what ("", "other") is for.
        const std::string DrawHashKey = "draw_vb";

        // The face's own diffuse. It gets a mod object of its own -- rather than sharing
        // ("", "other") with the above, which is where it used to live -- because the fix reaches
        // into this graph to swap the diffuse and lightmap registers, which GI 6.x swapped under
        // everyone's feet. See GIMISteps.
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

        // A toggled texture override (see GIMICharGIMIParser::readTextureOverrides): the register it
        // binds, the resource, and the condition it is bound under, as .ini predicate text (empty: always)
        struct CondBinding {
            std::string reg;
            std::string resource;
            std::string condition;
        };

        // `key = val`, or the bare key for a line that had no `=`
        std::string iniLine(const std::string& key, const std::string& val) {
            const std::string_view strippedVal = StringTools::strip(val);
            return strippedVal.empty() ? key : key + " = " + std::string(strippedVal);
        }


        /**
         * A GIMIParser that owns its context, its classifier AND every download it was given.
         *
         * GIMIParser's 'downloads' map holds BORROWED pointers, so the DownloadData objects have to
         * outlive the parser -- the same ownership story as the context and the classifier, and the
         * same reason a Factory subclass exists at all rather than a bare lambda.
         */
        class GIMICharGIMIParser: public Parser {
            public:
                GIMICharGIMIParser(IniFile* iniFile, std::optional<int> modTypeId, std::vector<ModObj> modObjs,
                                    std::unordered_map<std::string, ModObj> hashKeyOnlyToModObj,
                                    std::unordered_map<std::string, Classifier::IndexModObjs> indexKeyToModObj,
                                    const GIMICharParserConfig& config, long long vertexCount):
                    Parser(iniFile, modTypeId, std::move(modObjs)), config_(config), vertexCount_(vertexCount) {

                    // One section may name several mod objects -- see RaidenParser for the 3dmigoto
                    // grammar bug this works around.
                    this->disjointModObjs = false;

                    // Copied before the classifier takes them: the parser needs the same two maps
                    // to answer objIdentityKVPs below, and the classifier's constructor moves from
                    // these.
                    const auto hashOnlyMap = hashKeyOnlyToModObj;
                    const auto indexMap = indexKeyToModObj;

                    classifier_ = &this->ownClassifier(std::make_unique<Classifier>(
                        std::move(hashKeyOnlyToModObj), ctx_.modTypeHashes(),
                        std::move(indexKeyToModObj), ctx_.modTypeIndices(), ctx_.version()));

                    // HASH lookups filtered to this character's own rows. A hash value is unique
                    // to one character, so for a well-formed mod this changes nothing -- what it
                    // stops is a section carrying ANOTHER character's hash of the same TYPE being
                    // read as one of this character's objects: a hand-made YelanTranquil section
                    // (her ib hash, index 0) in a Yelan mod's folder classified as Yelan's HEAD,
                    // followed its `ib = null`, and failed the whole file (2026-09-13). Every name
                    // in HashData is a ModTypeId name, so the filter can never miss a real row.
                    //
                    // The INDEX lookup is deliberately left unfiltered: an index value is shared by
                    // every character (0 is every head), and ModMappedAssets::getKey resolves it
                    // through the newest version bucket holding the value -- a bucket that need
                    // not hold this character's row at all. The object NAME is what identifies the
                    // row's tail, and that is the same for every character.
                    const std::string ownName = ctx_.modTypeName();
                    if (!ownName.empty()) {
                        classifier_->setHashNonVersionVals({ownName, std::nullopt});
                    }

                    // WHAT A SECTION FOR THIS OBJECT WOULD HAVE CARRIED, for the one case where the
                    // parser has to invent one -- see GIMIParser::objIdentityKVPs. Built from the
                    // very maps the classifier uses to recognise a real section, so the two cannot
                    // drift: whatever identifies an object on the way in is what an invented section
                    // says about itself on the way out.
                    this->objIdentityKVPs =
                        [this, hashOnlyMap, indexMap](const ModObj& modObj) {
                            std::vector<std::pair<std::string, std::string>> kvps;

                            // Asked of the context rather than captured: it is the same name the
                            // classifier's own lookups are filtered by, and asking keeps the two
                            // from drifting if the .ini is reclassified.
                            const std::string srcModName = ctx_.modTypeName();

                            auto* hashes = ctx_.modTypeHashes();
                            auto* indices = ctx_.modTypeIndices();
                            const std::optional<Version> version = ctx_.version();

                            // A DRAWN object first: identified by the shared 'ib' hash AND its own
                            // match_first_index. Checked before the hash-only map because ('', 'ib')
                            // lives in both -- see makeGIMICharParser's note on that overlap.
                            for (const auto& indexEntry : indexMap) {
                                for (const auto& objEntry : indexEntry.second) {
                                    if (objEntry.second != modObj) {
                                        continue;
                                    }

                                    if (hashes != nullptr) {
                                        std::optional<std::string> hash =
                                            hashes->get({srcModName, indexEntry.first}, version, false);
                                        if (hash.has_value()) {
                                            kvps.emplace_back(IniKeywords::Hash, *hash);
                                        }
                                    }

                                    if (indices != nullptr) {
                                        std::optional<std::string> index =
                                            indices->get({srcModName, objEntry.first.first, objEntry.first.second},
                                                          version, false);
                                        if (index.has_value()) {
                                            kvps.emplace_back(IniKeywords::MatchFirstIndex, *index);
                                        }
                                    }

                                    return kvps;
                                }
                            }

                            // Everything else -- the face, the buffers -- is named by a hash of its
                            // own and has no index at all.
                            for (const auto& hashEntry : hashOnlyMap) {
                                if (hashEntry.second != modObj || hashes == nullptr) {
                                    continue;
                                }

                                std::optional<std::string> hash =
                                    hashes->get({srcModName, hashEntry.first}, version, false);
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

                            // An object the file that binds the buffers adopts is that file's to draw
                            // -- see adoptSiblingObjs. Drawn here as well, it would draw twice.
                            std::vector<ModObj> objs = classifier->classify(sectionName, section, *kvps);
                            const auto* givenAway = this->parseData().variables().template find<std::vector<std::string>>(
                                GIMISteps::GivenAwayVar);
                            if (givenAway != nullptr) {
                                objs.erase(std::remove_if(objs.begin(), objs.end(), [givenAway](const ModObj& modObj) {
                                    return std::find(givenAway->begin(), givenAway->end(), modObj.second) != givenAway->end();
                                }), objs.end());
                            }
                            return objs;
                        });

                    buildDownloads(config, vertexCount);
                    allDownloads_ = downloads_;
                }

                // A MOD THAT ONLY REPLACES TEXTURES (2026-10-07). A recolour may be nothing but
                // `hash = <the character's texture> / this = Resource...`, which applies wherever the
                // GAME binds that texture -- and never to a download, which is a resource of the mod's
                // own with no hash. Every object of such a mod is filled from downloads, so the
                // remap drew the vanilla model on the target and the recolour was lost, for every
                // character on this template. The override is read before anything is parsed: the
                // object's download for that texture is never registered, and the mod's own resource
                // is bound in its place (bindTextureOverrides). The multi-component skins' parser
                // does the same; see GIMIComponentParser's readTextureOverrides.
                //
                // AND A FILE WITH NOTHING OF THE CHARACTER TO REMAP GETS NO DOWNLOADS. Filled from
                // downloads, a file that only overrides UI icons, only watches the position hash
                // (a toggle or help menu), or only recolours a texture the target draws too (a face
                // two skins share), drew a second whole vanilla model over the real mod. It now keeps
                // only its own sections. So does a recolour whose mesh is drawn by a SIBLING .ini of
                // the folder: the sibling binds the recolour instead (readTextureOverrides).
                void getSectionTargets() override {
                    downloads_ = allDownloads_;
                    recolourOnly_ = false;
                    readTextureOverrides();
                    findGivenAwayObjs();
                    Parser::getSectionTargets();
                }

                // Which of the game's files this parse references, once the objects are classified and adopted
                void decideDownloads() {
                    if (targetsBindSomething()) {
                        dropUndrawnObjDownloads();
                        dropSiblingSuppliedDownloads();
                        dropUnneededObjDownloads();
                        return;
                    }

                    if (!needsSourceModel_ || (ownTextureOverrides_ && siblingDrawsMesh())) {
                        textureBindings_.clear();
                        condBindings_.clear();
                        carried_.clear();
                        downloads_.clear();
                        return;
                    }
                    recolourOnly_ = true;
                }

            protected:
                // THE DOWNLOADS ARE STEPS (2026-11-15). Where the mod leaves out one of the game's files the parser
                // references it (RegFillMissing); an object the mod has no section for gets one carrying what matches
                // its draw and its references (GraphCreate); and the parse files what it referenced
                // (GIMISteps::DownloadsVar) for the fixer's declareDownloads to declare and fetch.
                void fillDownloads() {
                    downloadSteps_.clear();
                    fills_.clear();
                    fillParts_.clear();
                    IniFile* iniFile = this->getIniFile();
                    if (iniFile == nullptr || iniFile->downloadMode == DownloadMode::Disabled) {
                        return;
                    }

                    const std::string modName = ctx_.modTypeName();
                    std::vector<GIMISteps::Download> referenced;
                    std::vector<GIMISteps::Download> invented;

                    auto recordOf = [&](const ModObj& modObj, const std::string& reg, const Parser::DownloadData& data) {
                        GIMISteps::Download download;
                        download.obj = modObj;
                        download.reg = reg;
                        download.name = data.name();
                        download.resource = IniNamingTools::getRemapDLResourceName(
                            TextTools::capitalize(modName) + TextTools::capitalize(data.name()));
                        if (const auto* typed = dynamic_cast<const DownloadTools::Download*>(&data)) {
                            download.keys = typed->resourceKVPs();
                        }
                        const auto source = sources_.find({modObj, reg});
                        if (source != sources_.end()) {
                            download.url = source->second.first;
                            download.file = source->second.second;
                        }
                        return download;
                    };

                    auto refKVPsOf = [](const Parser::DownloadData& data) {
                        const auto* typed = dynamic_cast<const DownloadTools::Download*>(&data);
                        return typed == nullptr ? std::vector<std::pair<std::string, std::string>>() : typed->downloadRefKVPs();
                    };

                    // the objects the mod has no section for, asked before any is given one
                    std::set<ModObj> missing;
                    for (const auto& entry : downloads_) {
                        Graph* graph = this->getCommandGraph(entry.first);
                        if (graph != nullptr && graph->isEmpty()) {
                            missing.insert(entry.first);
                        }
                    }

                    // an object the mod has no section for: one carrying what matches its draw and the references to
                    // its files, in the order the parser always wrote them -- the first reference, what identifies the
                    // object at the front, then each later one at the front (once per section) or after the rest
                    for (const auto& [modObj, regs] : downloads_) {
                        Graph* graph = this->getCommandGraph(modObj);
                        if (graph == nullptr || missing.count(modObj) == 0 || regs.empty()) {
                            continue;
                        }
                        const std::vector<std::pair<std::string, std::string>> identity = classifier_->identityOf(modObj, modName);
                        if (identity.empty()) {
                            continue;
                        }

                        std::vector<std::pair<std::string, std::string>> lines;
                        bool first = true;
                        for (const auto& [reg, data] : regs) {
                            if (data == nullptr) {
                                continue;
                            }
                            GIMISteps::Download download = recordOf(modObj, reg, *data);
                            if (first) {
                                lines = identity;
                                lines.emplace_back(reg, download.resource);
                                first = false;
                            } else if (data->refToSection()) {
                                lines.insert(lines.begin(), {reg, download.resource});
                            } else {
                                lines.emplace_back(reg, download.resource);
                                const auto extra = refKVPsOf(*data);
                                lines.insert(lines.end(), extra.begin(), extra.end());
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

                        // the object's graph is the section itself, not a copy: the recolour bindings after this edit
                        // the section the .ini holds
                        graph->build(std::unordered_map<std::string, Section*>{{name, section}}, std::vector<std::string>{name});
                    }

                    // every other file, referenced where the mod leaves it out
                    GraphGroupEdit<>::IniEdits perObj;
                    perObj.edits = {};
                    auto addFill = [&](const ModObj& modObj, const std::string& reg,
                                       std::vector<std::pair<std::string, std::string>> kvps, bool perSection,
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

                    for (const auto& [modObj, regs] : downloads_) {
                        Graph* graph = this->getCommandGraph(modObj);
                        if (graph == nullptr || missing.count(modObj) != 0) {
                            continue;
                        }

                        // The textures of an object with cover registers are ONE set: a section binding any cover
                        // register brings its own, one binding none gets all of them. So they are one fill -- a fill
                        // per texture would see the textures an earlier one referenced as the mod's own. Referenced
                        // in the order separate fills to the front would leave them (the last one first).
                        std::string setReg;
                        std::vector<std::pair<std::string, std::string>> setKVPs;
                        std::vector<std::string> setCovers;

                        // the set's fill goes where its LAST texture's would have
                        std::string lastSetReg;
                        for (const auto& [reg, data] : regs) {
                            if (data != nullptr && data->refToSection() && coverRegs_.count({modObj, reg}) != 0) {
                                lastSetReg = reg;
                            }
                        }

                        for (const auto& [reg, data] : regs) {
                            if (data == nullptr) {
                                continue;
                            }
                            GIMISteps::Download download = recordOf(modObj, reg, *data);
                            const bool perSection = data->refToSection();
                            const auto covers = coverRegs_.find({modObj, reg});

                            if (perSection && covers != coverRegs_.end()) {
                                if (setReg.empty()) {
                                    setReg = reg;
                                }
                                setKVPs.insert(setKVPs.begin(), {reg, download.resource});
                                for (const std::string& cover : covers->second) {
                                    if (cover != setReg && std::find(setCovers.begin(), setCovers.end(), cover) == setCovers.end()) {
                                        setCovers.push_back(cover);
                                    }
                                }
                                if (reg != setReg && std::find(setCovers.begin(), setCovers.end(), reg) == setCovers.end()) {
                                    setCovers.push_back(reg);
                                }
                                referenced.push_back(std::move(download));
                                if (reg == lastSetReg) {
                                    addFill(modObj, setReg, std::move(setKVPs), true, std::move(setCovers));
                                }
                                continue;
                            }

                            std::vector<std::pair<std::string, std::string>> kvps{{reg, download.resource}};
                            if (!perSection) {
                                const auto extra = refKVPsOf(*data);
                                kvps.insert(kvps.end(), extra.begin(), extra.end());
                            }
                            addFill(modObj, reg, std::move(kvps), perSection,
                                    covers != coverRegs_.end() ? covers->second : std::vector<std::string>{});
                            referenced.push_back(std::move(download));
                        }

                    }
                    downloadSteps_.push_back(std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(perObj)}));

                    for (const auto& step : downloadSteps_) {
                        step->editFromIni(ctx_.graphGroups(), iniFile, nullptr, modName);
                    }

                    referenced.insert(referenced.end(), std::make_move_iterator(invented.begin()), std::make_move_iterator(invented.end()));
                    this->parseData().variables().setObject(GIMISteps::DownloadsVar, std::move(referenced));
                }

                void editCommands() override {
                    readAdoptions();
                    adoptSiblingObjs();
                    decideDownloads();
                    fillDownloads();
                    // what the fixer needs from all of the above -- see IniParseData::isRecolourOnly
                    // and IniParseData::carriedSections
                    this->parseData().setRecolourOnly(recolourOnly_);
                    // the copies of a sibling's toggles: the fix declares them in every .ini it writes -- its carryToggles step
                    this->parseData().variables().setObject(GIMISteps::CarriedVar, carried_);
                    fileRecolours();
                    bindRecolours();
                    // the fix declares them, after the downloads -- its declareDownloads step
                    declareSiblingRefs(false);
                    std::vector<GIMISteps::Ref> refs;
                    for (auto& [name, keys] : siblingRefDecls_) {
                        refs.push_back(GIMISteps::Ref{name, keys});
                    }
                    this->parseData().variables().setObject(GIMISteps::RefsVar, std::move(refs));
                    if (recolourOnly_) {
                        inventSection(ModObj("", "ib"), "IB", {{IniKeywords::Handling, "skip"}});
                        if (vertexCount_ > 0) {
                            inventSection(ModObj("", "other"), "VertexLimitRaise",
                                          {{"override_byte_stride", std::to_string(config_.positionStride)},
                                           {"override_vertex_count", std::to_string(vertexCount_)}});
                        }
                    }
                    Parser::editCommands();
                }

                // A RECOLOUR HAS NONE OF THE SECTIONS THAT TURN THE GAME'S DRAW OFF (2026-10-07). A mod
                // that draws its own mesh skips the character's draw call (`handling = skip` on its
                // ib) and raises the vertex limit; the fix copies both onto the target's hashes, so
                // the target's own model stops drawing under the remapped one. A recolour carries
                // neither, so without these the target's model drew through the downloaded one, and
                // a fixer that draws its objects through the skip section's copy (LisaStudent and
                // XianglingCheer, onto their base characters) drew nothing at all. Invented the way a
                // mod writes them, so the fix comes out in a mesh mod's shape. The component parser
                // does the same for a skin; see its inventComponentSection.
                void inventSection(const ModObj& modObj, const std::string& suffix,
                                   const std::vector<std::pair<std::string, std::string>>& extra) {
                    Graph* graph = this->getCommandGraph(modObj);
                    if (graph == nullptr || !graph->isEmpty() || !this->objIdentityKVPs) {
                        return;
                    }

                    std::vector<std::pair<std::string, std::string>> kvps = this->objIdentityKVPs(modObj);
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
                    return {hashKeyOf(hash)};
                }

                // The toggled bindings bindConditionally bound count as bound too
                void addBound(std::set<std::string>& bound) const override {
                    bound.insert(condBound_.begin(), condBound_.end());
                }

            private:
                // The key HashData files 'hash' under for this character (eg. tex_body_diffuse), or empty.
                std::string hashKeyOf(const std::string& hash) {
                    auto* hashes = ctx_.modTypeHashes();
                    const std::string ownName = ctx_.modTypeName();
                    if (hashes == nullptr || ownName.empty()) {
                        return "";
                    }

                    std::optional<std::vector<std::string>> key = hashes->getKey(
                        StringTools::toLower(StringTools::strip(hash)), ctx_.version(),
                        std::vector<std::optional<std::string>>{ownName, std::nullopt}, false);
                    return (!key.has_value() || key->empty()) ? std::string() : key->back();
                }

                // The (object, register) a tex_<obj>_<role> key binds at -- the register the object's
                // download for that role is registered on -- or an empty register for a texture no
                // download of this parser fills (a shadow ramp, a metal map, the face's light map).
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
                    if (obj == FaceObjName) {
                        return (role == "diffuse" && config_.faceDownload) ? std::make_pair(ModObj("", obj), std::string("ps-t0")) : none;
                    }

                    if (std::find(config_.drawnObjs.begin(), config_.drawnObjs.end(), obj) == config_.drawnObjs.end()) {
                        return none;
                    }

                    GIMICharParserConfig::ObjDownloadRegs regs;
                    for (const auto& override_ : config_.objDownloadRegs) {
                        if (override_.obj == obj) {
                            regs = override_;
                            break;
                        }
                    }

                    const std::string reg = (role == "diffuse") ? regs.diffuseReg
                                          : (role == "lightmap") ? regs.lightMapReg
                                          : (role == "normalmap") ? regs.normalMapReg : std::string();
                    return reg.empty() ? none : std::make_pair(ModObj("", obj), reg);
                }

                // Reads the `this =` overrides of the character's own textures: this file's, and --
                // for a file that draws the mesh itself -- its siblings' (NeuvilletteMelusent1's
                // tex.ini shape: the mesh in one .ini, its recolour in another). A sibling's resource
                // cannot be named across .ini files, so it is declared again in this one under a
                // RemapRef name, which an undo removes while leaving the mod's texture alone.
                //
                // A RECOLOUR BEHIND A TOGGLE KEEPS ITS TOGGLE (2026-10-08). An override inside
                // `if $color == 0` is the mod's only while the toggle says so, and the game's texture
                // otherwise; bound unconditionally, the toggle did nothing on the target. Such an
                // override keeps the object's download and is bound after it under the same `if`
                // (bindTextureOverrides). A SIBLING's variable cannot be read from this file -- a file
                // with no `namespace =` is named after its path -- so its condition is carried under a
                // copy of the variable, which this file declares and drives with a copy of the
                // sibling's key sections (carriedSections). CherryHutao6's `left` key, on Hu Tao.
                void readTextureOverrides() {
                    textureBindings_.clear();
                    condBindings_.clear();
                    carried_.clear();
                    siblingRefs_.clear();
                    ownTextureOverrides_ = false;
                    needsSourceModel_ = false;
                    IniFile* iniFile = this->getIniFile();
                    const std::string ownName = ctx_.modTypeName();
                    if (iniFile == nullptr || ctx_.modTypeHashes() == nullptr || ownName.empty()) {
                        return;
                    }

                    const IfTemplates& own = iniFile->getIfTemplates();
                    const std::set<std::string> ownVars = declaredVars(own);

                    // (object, register) -> the resource to bind and the `if` blocks it is bound in;
                    // this file's first, which win
                    std::map<std::pair<ModObj, std::string>, CondBinding> bindings;
                    std::set<std::string> carriedNames;
                    auto addOverrides = [&](IniFile& ini,
                                            const std::function<std::string(const std::string&)>& resourceOf,
                                            bool own) {
                        const IfTemplates& templates = ini.getIfTemplates();
                        std::map<std::string, std::string> carried;
                        for (const auto& [hash, row] : textureOverrides(ini)) {
                            // Every object the texture is drawn on: one texture may serve several
                            // (Yelan's body and dress share one diffuse)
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

                            if (own) {
                                ownTextureOverrides_ = true;

                                // A texture the target draws too is recoloured there by the override
                                // itself; only one the target does not share needs the source's model.
                                // And never the FACE's: the face is a draw of its own on both
                                // characters, and its override is carried onto the target's face hash
                                // with the face section, so a face recolour (Bennett2's "adventurer
                                // face" mod) must not bring the source's whole outfit with it.
                                const bool drawnObj = std::any_of(targets.begin(), targets.end(),
                                    [](const std::pair<ModObj, std::string>& target) { return target.first.second != FaceObjName; });
                                needsSourceModel_ = needsSourceModel_ || (drawnObj && GlobalIniClassifiers::claims(hash) <= 1);
                            }

                            // The override's own `if` blocks, as one condition; one with no .ini form is dropped
                            std::string condition;
                            if (!row.guards.empty()) {
                                const std::optional<std::string> text = row.condition.has_value()
                                    ? IfPredPart::getIfPredStr(*row.condition) : std::nullopt;
                                if (!text.has_value()) {
                                    continue;
                                }
                                condition = *text;
                            }
                            if (!own && !condition.empty()) {
                                std::optional<std::string> renamed = carryCondition(templates, condition, ownVars, carried);
                                condition = renamed.has_value() ? std::move(*renamed) : std::string();
                            }
                            for (const auto& target : targets) {
                                bindings.emplace(target, CondBinding{target.second, resource, condition});
                            }
                        }

                        if (!own) {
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
                            condBindings_[target.first].push_back(binding);
                            continue;
                        }

                        auto objDownloads = downloads_.find(target.first);
                        if (objDownloads != downloads_.end()) {
                            objDownloads.value().erase(target.second);
                        }
                        textureBindings_[target.first].emplace_back(target.second, binding.resource);
                    }
                }

                // AN OBJECT THE MOD LEAVES UNDRAWN GETS NO DOWNLOAD (2026-10-10). A mod that carries the
                // character's buffers and skips its index buffer (`handling = skip`) draws exactly the
                // objects it writes a section for; any other is never drawn on its own character.
                // Downloading the game's index buffer for one of those and drawing it over the MOD's
                // vertices -- in the game's vertex order, which the mod's buffers do not keep -- is
                // shards: a Fischl mod with no dress section, merged onto FischlHighness's body, drew
                // the downloaded dress as jagged triangles through her open jacket. Its textures go
                // too, so no section is invented for it at all. A mod that does not skip the index
                // buffer keeps its downloads: there the game draws the object too. The component
                // parser does the same per slot; see GIMIComponentParser's findUndrawnSlots.
                void dropUndrawnObjDownloads() {
                    IniFile* iniFile = this->getIniFile();
                    if (iniFile == nullptr) {
                        return;
                    }

                    const auto& templates = iniFile->getIfTemplates();
                    const auto& targets = this->sectionTargets();
                    auto sectionsOf = [&](const ModObj& modObj) -> const std::vector<std::string>* {
                        auto found = targets.find(modObj);
                        return (found == targets.end() || found->second.empty()) ? nullptr : &found->second;
                    };

                    const std::vector<std::string>* ibSections = sectionsOf(ModObj("", "ib"));
                    if (sectionsOf(ModObj("", "position")) == nullptr || ibSections == nullptr) {
                        return;
                    }

                    // Through `run =` and in any branch: a merged master skips inside its
                    // CommandList<Char>IB, and a skip in one branch means that branch draws only what
                    // the mod writes sections for.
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

                    for (const std::string& obj : config_.drawnObjs) {
                        const ModObj modObj("", obj);
                        if (sectionsOf(modObj) == nullptr && adoptedObjs_.count(obj) == 0) {
                            downloads_.erase(modObj);
                        }
                    }
                }

                // A FILE WHOSE MESH A SIBLING BINDS GETS NONE OF THE MODEL'S DOWNLOADS (2026-10-11). A mod
                // may split its draws across .ini files of one folder: the buffers, the ib skip and some
                // objects in one, another object's section in a second. The second file has no position
                // section, so the parser filled it as a mod missing everything -- the game's buffers on
                // the target's hashes (the same hashes the first file binds the MOD's buffers on) and a
                // vanilla copy of every object it does not draw, over whichever buffers won. When a
                // sibling binds this character's position buffer, this file keeps only its own objects:
                // the buffers and every object without a section here are the sibling's.
                void dropSiblingSuppliedDownloads() {
                    auto own = this->sectionTargets().find(ModObj("", "position"));
                    if ((own != this->sectionTargets().end() && !own->second.empty()) || !siblingBindsPosition()) {
                        return;
                    }

                    for (const std::string& kind : {"blend", "position", "texcoord"}) {
                        downloads_.erase(ModObj("", kind));
                    }
                    for (const std::string& obj : config_.drawnObjs) {
                        auto found = this->sectionTargets().find(ModObj("", obj));
                        if (found == this->sectionTargets().end() || found->second.empty()) {
                            downloads_.erase(ModObj("", obj));
                        }
                    }
                }

                // AN OBJECT DRAWN FROM A SIBLING .INI IS ADOPTED BY THE FILE THAT BINDS THE BUFFERS
                // (2026-10-12). A mod may keep its buffers and most objects in one .ini and one object's
                // section in another file of the folder. The second file has no buffers of its own and
                // remaps nothing (dropSiblingSuppliedDownloads), so that object was left undrawn on the
                // target. The file that binds the position buffer now takes the section in -- with the
                // command lists it runs and each resource it binds declared again here under a RemapRef
                // name -- for an object it has no section of its own for. GIMIComponentParser's
                // adoptSiblingSlots does the same for a skin's slots.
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

                // The objects of THIS file that a sibling binding the buffers adopts -- asked exactly as
                // that sibling's adoptSiblingObjs asks it, so the two files cannot disagree.
                void findGivenAwayObjs() {
                    std::vector<std::string> givenAway;
                    fileGivenAway(givenAway);
                    this->parseData().variables().setObject(GIMISteps::GivenAwayVar, std::move(givenAway));
                }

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
                        for (const std::string& obj : config_.drawnObjs) {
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

                // The objects this file adopts (GIMISteps::AdoptedVar): asked of the sibling exactly as its
                // findGivenAwayObjs asks it. An object whose sections an earlier adoption already brings is left to it.
                void readAdoptions() {
                    std::vector<GIMISteps::Adoption> adoptions;
                    IniFile* iniFile = this->getIniFile();
                    if (iniFile != nullptr && this->objIdentityKVPs && bindsPosition(*iniFile)) {
                        const IfTemplates& own = iniFile->getIfTemplates();
                        std::set<std::string> taken;
                        for (const std::string& obj : config_.drawnObjs) {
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
                    }
                    this->parseData().variables().setObject(GIMISteps::AdoptedVar, std::move(adoptions));
                }

                // THE ADOPTION IS A STEP (2026-11-16): the sibling's sections, renamed (adoptedCopies), copied into the
                // object's graph by a GraphCreate -- after the .ini is classified, so nothing is put in the .ini for
                // the classifier to find
                void adoptSiblingObjs() {
                    adoptedRefs_.clear();
                    adoptedObjs_.clear();
                    adoptSteps_.clear();
                    adoptedGraphs_.clear();
                    adoptedSections_.clear();

                    IniFile* iniFile = this->getIniFile();
                    const auto* adoptions = this->parseData().variables().template find<std::vector<GIMISteps::Adoption>>(
                        GIMISteps::AdoptedVar);
                    if (iniFile == nullptr || adoptions == nullptr) {
                        return;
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
                        adoptSteps_.push_back(std::make_unique<GraphCreate<>>(
                            typename GraphCreate<>::GraphId(0, "", adoption.obj), adoptedGraphs_.back().get()));
                        adoptedObjs_.insert(adoption.obj);
                    }

                    for (const auto& step : adoptSteps_) {
                        step->editFromIni(ctx_.graphGroups(), iniFile, nullptr, ctx_.modTypeName());
                    }
                }

                // A DOWNLOADED IB IS NEEDED ONLY IN A STATE THAT DRAWS WITHOUT THE MOD'S OWN (2026-10-11).
                // The coverage test behind the downloads asks whether every PATH of an object's section
                // binds an ib, and a path may lack one for a reason that needs none: the variant skips
                // the draw, or the mod is switched off there. ShenheFrostFlower5 binds its ib, its
                // vb0 and its skip under `if $vision == 0` only; with $vision == 1 the game draws its
                // own model, and the downloaded ib bound on the target's draw turned vanilla Shenhe
                // into shards. So, per object, over every value of the mod's variables:
                //
                //   drawn without the mod's ib  =  !ib && (draws || (vb0 && !skip))
                //
                // where `draws` is a drawindexed / draw of the object's sections or of the shared ib
                // section, `vb0` the mod's position buffer, and `skip` a `handling = skip` on either.
                // Only when that can hold is the ib download kept; when the object cannot be drawn in
                // ANY state its texture downloads go too. Z3 does not know a toggle's range, so a
                // value no key reaches still counts -- this only ever drops a download no state needs.
                void dropUnneededObjDownloads() {
                    IniFile* iniFile = this->getIniFile();
                    if (iniFile == nullptr) {
                        return;
                    }

                    const auto& templates = iniFile->getIfTemplates();
                    const auto& targets = this->sectionTargets();
                    auto sectionsOf = [&](const ModObj& modObj) {
                        auto found = targets.find(modObj);
                        return (found == targets.end()) ? std::vector<std::string>() : found->second;
                    };

                    Z3Context& z3 = *iniFile->getZ3Ctx();
                    auto anyOf = [&](const std::vector<std::string>& sections, const std::string& key,
                                     const std::function<bool(const std::string&)>& accept) {
                        Z3Predicate result = Z3Predicate::falseValue(z3);
                        for (const std::string& name : sections) {
                            auto graph = iniFile->sectionGraph(name);
                            for (const auto& value : GraphCollect<>::rowsOf(graph, key)) {
                                if (!accept(value.value)) {
                                    continue;
                                }
                                const std::optional<Z3Predicate>& query = value.condition;
                                if (!query.has_value()) {
                                    return Z3Predicate::trueValue(z3);
                                }
                                result = result | *query;
                            }
                        }
                        return result;
                    };
                    auto any = [](const std::string&) { return true; };
                    auto isSkip = [](const std::string& value) { return StringTools::equalsIgnoreCase(value, "skip"); };

                    // A mod with no position section of its own is drawn from the DOWNLOADED model --
                    // a recolour (LisaStudent1) -- and needs every download it has.
                    const std::vector<std::string> positionSections = sectionsOf(ModObj("", "position"));
                    if (positionSections.empty()) {
                        return;
                    }

                    const std::vector<std::string> ibSections = sectionsOf(ModObj("", "ib"));
                    const Z3Predicate vb0 = anyOf(positionSections, IniKeywords::Vb0, any);
                    const Z3Predicate sharedDraws = anyOf(ibSections, IniKeywords::DrawIndexed, any) | anyOf(ibSections, "draw", any);
                    const Z3Predicate sharedSkip = anyOf(ibSections, IniKeywords::Handling, isSkip);

                    // an adopted object's sections are in its graph, not in the .ini
                    auto anyOfGraph = [&](Graph& graph, const std::string& key, const std::function<bool(const std::string&)>& accept) {
                        Z3Predicate result = Z3Predicate::falseValue(z3);
                        for (const auto& value : GraphCollect<>::rowsOf(graph, key)) {
                            if (!accept(value.value)) {
                                continue;
                            }
                            if (!value.condition.has_value()) {
                                return Z3Predicate::trueValue(z3);
                            }
                            result = result | *value.condition;
                        }
                        return result;
                    };

                    for (const std::string& obj : config_.drawnObjs) {
                        const ModObj modObj("", obj);
                        auto objDownloads = downloads_.find(modObj);
                        const std::vector<std::string> sections = sectionsOf(modObj);
                        Graph* adopted = adoptedObjs_.count(obj) != 0 ? this->getCommandGraph(modObj) : nullptr;
                        if (objDownloads == downloads_.end() || (sections.empty() && adopted == nullptr)) {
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
                            downloads_.erase(modObj);
                        } else if (!(!ib & (draws | gameDraws)).isSatisfiable()) {
                            objDownloads.value().erase(IniKeywords::Ib);
                        }
                    }
                }

                // The recolours readTextureOverrides read (GIMISteps::RecoloursVar): each object's plain ones, then its toggled
                // ones, in the order they are bound
                void fileRecolours() {
                    std::vector<GIMISteps::Recolour> recolours;
                    for (const auto& [modObj, bindings] : textureBindings_) {
                        for (const auto& [reg, resource] : bindings) {
                            recolours.push_back(GIMISteps::Recolour{modObj, reg, resource, ""});
                        }
                    }
                    for (const auto& [modObj, bindings] : condBindings_) {
                        for (const CondBinding& binding : bindings) {
                            recolours.push_back(GIMISteps::Recolour{modObj, binding.reg, binding.resource, binding.condition});
                        }
                    }
                    this->parseData().variables().setObject(GIMISteps::RecoloursVar, std::move(recolours));
                }

                // THE RECOLOURS ARE BOUND BY STEPS (2026-11-16), built from GIMISteps::RecoloursVar and run after the
                // download fills, at the TOP of the object's entry section, where a download is bound too: a GIMI
                // TextureOverride binds for its whole draw, and one the mod wrote itself that binds the register as well
                // keeps the last word.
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
                // -- so whichever branch the toggle is in, the register is bound before the section draws, and every
                // later register edit sees both. A register with no download there is one the mod binds itself, which a
                // `this =` never reaches on the source either.
                void bindRecolours() {
                    recolourSteps_.clear();
                    recolourParts_.clear();
                    recolourAdds_.clear();
                    recolourRemoves_.clear();
                    recolourTemplates_.clear();
                    condBound_.clear();

                    IniFile* iniFile = this->getIniFile();
                    const auto* recolours = this->parseData().variables().template find<std::vector<GIMISteps::Recolour>>(
                        GIMISteps::RecoloursVar);
                    if (iniFile == nullptr || recolours == nullptr || recolours->empty()) {
                        return;
                    }
                    if (recolourZ3_ == nullptr) {
                        recolourZ3_ = std::make_unique<Z3Context>();
                    }

                    using Kvps = std::vector<std::pair<std::string, std::string>>;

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

                    // the plain recolours, each object's in one block
                    GraphGroupEdit<>::IniEdits plain;
                    plain.edits = {};
                    std::vector<std::pair<ModObj, Kvps>> plainOf;
                    // the toggled ones, by object, in the order read
                    std::vector<std::pair<ModObj, std::vector<const GIMISteps::Recolour*>>> toggledOf;
                    for (const GIMISteps::Recolour& recolour : *recolours) {
                        const ModObj modObj(recolour.obj.first, recolour.obj.second);
                        if (recolour.condition.empty()) {
                            auto found = std::find_if(plainOf.begin(), plainOf.end(), [&](const auto& e) { return e.first == modObj; });
                            if (found == plainOf.end()) {
                                plainOf.emplace_back(modObj, Kvps{});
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

                        Kvps downloaded;
                        std::vector<std::pair<std::string, Kvps>> groups;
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
                                groups.emplace_back(binding->condition, Kvps{});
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

                    recolourSteps_.push_back(std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(plain)}));
                    recolourSteps_.push_back(std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(toggled)}));
                    for (const auto& step : recolourSteps_) {
                        step->editFromIni(ctx_.graphGroups(), iniFile, nullptr, ctx_.modTypeName());
                    }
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

                // A SIBLING override's condition, reading this file's copies of the sibling's
                // variables -- or nothing when one cannot be read here. A variable the sibling
                // declares and one of its key sections sets (a toggle) is carried, as
                // `$<name>RemapRef`; one this file declares itself is read as it is (`$active`).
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

                // The copies 'carried' names (lowercased sibling variable -> copy): a `[Constants]`
                // declaring each the way the sibling does, and each sibling key section that sets one,
                // as `[<its name>RemapRef]`. A key's other variables are dropped, and so is a
                // `condition` reading one this file cannot see -- the key then works everywhere.
                void carrySections(const IfTemplates& sibling, const std::map<std::string, std::string>& carried,
                                   const std::set<std::string>& ownVars, std::set<std::string>& carriedNames) {
                    if (carried.empty()) {
                        return;
                    }

                    std::set<std::string> visible = ownVars;
                    for (const auto& entry : carried) {
                        visible.insert(StringTools::toLower(entry.second));
                    }

                    std::vector<std::pair<std::string, std::string>> constants;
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

                        std::vector<std::pair<std::string, std::string>> body;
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

                /**
                 * The default parts a modder may have left out, so a fix can still reference them.
                 *
                 * Per-object file downloads and per-.buf-kind downloads share one 'downloads' map,
                 * keyed by mod object throughout: the .buf kinds ARE mod objects here (the parser
                 * classifies blend/position/texcoord in their own right), so no information is lost.
                 *
                 * The shape is the same for every character this builds: two textures and an index
                 * buffer per drawn object, the three buffers, and the face. Only the names differ.
                 */
                void buildDownloads(const GIMICharParserConfig& config, long long vertexCount) {
                    for (const std::string& obj : config.drawnObjs) {
                        // "head" is the mod object; "Head" is the middle of the file name AND of the
                        // .ini resource name.
                        //
                        // THE OBJECT HAS TO BE IN THE .INI NAME, not just the file name.
                        // createDownloadResource builds the resource section as
                        // "<modType><download name>" and dedupes on it, so calling these "Diffuse"
                        // gave every drawn object the same section: head's and body's diffuse
                        // downloads collapsed into one [Resource<Mod>DiffuseRemapDL], one of them
                        // silently winning. Naming them "HeadDiffuse"/"BodyDiffuse" separates them
                        // and matches the old script, which emits [Resource<Mod>BodyDiffuseRemapDL].
                        const std::string file = TextTools::capitalize(obj);

                        // refToSection: referenced ONCE from the top of each root section the
                        // register does not fully cover, which is what the pure-Python original
                        // does -- its output carries all three on
                        // [TextureOverride<Mod><Obj><Target>RemapFix].
                        //
                        // Per-part placement (the default) only agrees with that while every
                        // branch of a CommandList binds every register, as Ningguang's single
                        // if-block does. GanyuTwilight's body is two sequential if-blocks -- six
                        // branches binding ib, then two binding ps-t0/ps-t1 -- so per-part gave
                        // the $Tight branches an ib they should not have and the ib branches a
                        // ps-t0 they should not have. The draw call is derived from ib, so the two
                        // stray ib lines became two stray drawindexed: 8 draws instead of 6, and
                        // ORFix/NNFix run 8 times instead of 2. ORFix swaps the diffuse and
                        // lightmap registers per call, so the surplus swaps turned the model green
                        // and yellow.
                        // ps-t0/ps-t1 unless this object says otherwise -- see
                        // GIMICharParserConfig::objDownloadRegs for why a 4.0-era character does.
                        GIMICharParserConfig::ObjDownloadRegs regs;
                        for (const auto& override_ : config.objDownloadRegs) {
                            if (override_.obj == obj) {
                                regs = override_;
                                break;
                            }
                        }

                        // Before the diffuse, matching the order the pure-Python table lists them
                        // in -- the .ini file's sections come out in the order they were added.
                        if (!regs.normalMapReg.empty()) {
                            add(config, {"", obj}, regs.normalMapReg, file + "NormalMap", file + "NormalMap", ".dds",
                                 {}, {}, true);
                        }

                        add(config, {"", obj}, regs.diffuseReg, file + "Diffuse", file + "Diffuse", ".dds",
                             {}, {}, true);
                        // ...unless there is no lightmap upstream to fetch -- see
                        // GIMICharParserConfig::objsWithoutLightMap.
                        if (std::find(config.objsWithoutLightMap.begin(), config.objsWithoutLightMap.end(), obj)
                                == config.objsWithoutLightMap.end()) {
                            add(config, {"", obj}, regs.lightMapReg, file + "LightMap", file + "LightMap", ".dds",
                                 {}, {}, true);
                        }
                        add(config, {"", obj}, IniKeywords::Ib, file + "Ib", file, ".ib",
                             DownloadTools::ibResourceKVPs(), {}, true);

                        // A texture download any of the object's cover registers satisfies -- see
                        // GIMICharParserConfig::ObjDownloadRegs::coverRegs.
                        if (!regs.coverRegs.empty()) {
                            for (const std::string& reg : {regs.normalMapReg, regs.diffuseReg, regs.lightMapReg}) {
                                if (reg.empty()) {
                                    continue;
                                }
                                std::vector<std::string> alts;
                                for (const std::string& cover : regs.coverRegs) {
                                    if (cover != reg) {
                                        alts.push_back(cover);
                                    }
                                }
                                coverRegs_[{ModObj("", obj), reg}] = std::move(alts);
                            }
                        }
                    }

                    // The face diffuse. Named for the character rather than for an object, so
                    // 'FaceDiffuse' serves as both the .ini name and the middle of the file name.
                    //
                    // Filled on the register the mod WOULD have used, ps-t0, and left for the
                    // fixer's swap to move to ps-t1 along with everything else in the graph. The
                    // parser adds a download's KVP straight into the part it is missing from
                    // (GIMIParser::addDownloads), so by the time the fix runs a downloaded diffuse
                    // is indistinguishable from one the mod shipped -- which is exactly what makes
                    // the ordering work.
                    // ...from wherever this character's face diffuse actually lives, which for three
                    // of them is not where the rest of their assets do -- see
                    // GIMICharParserConfig::faceDownloadVersionFolder.
                    GIMICharParserConfig faceConfig = config;
                    if (!config.faceDownloadVersionFolder.empty()) {
                        faceConfig.downloadVersionFolder = config.faceDownloadVersionFolder;
                    }

                    if (!config.faceDownloadPrefix.empty()) {
                        faceConfig.downloadPrefix = config.faceDownloadPrefix;
                    }

                    if (config.faceDownload) {
                        add(faceConfig, {"", "face"}, "ps-t0", "FaceDiffuse", "FaceDiffuse", ".dds");
                    }

                    // Per buffer kind. The blend is the one that needs downloadRefKVPs -- see
                    // DownloadData::blendRefKVPs for why a downloaded Blend.buf has to be drawn
                    // by hand.
                    add(config, {"", "blend"}, IniKeywords::Vb1, IniKeywords::Blend, "Blend", ".buf",
                         DownloadTools::bufResourceKVPs(config.blendStride),
                         DownloadTools::Download::blendRefKVPs(vertexCount));
                    add(config, {"", "position"}, IniKeywords::Vb0, IniKeywords::Position, "Position", ".buf",
                         DownloadTools::bufResourceKVPs(config.positionStride));
                    add(config, {"", "texcoord"}, IniKeywords::Vb1, IniKeywords::Texcoord, "Texcoord", ".buf",
                         DownloadTools::bufResourceKVPs(config.texcoordStride));
                }

                /**
                 * One download, named the same way on both sides.
                 *
                 * 'kind' is what the download is called in the .ini file it creates; 'file' is the
                 * middle of the file name on GitHub and on disk. They differ where the file name
                 * carries the object ("HeadDiffuse") but the .ini name does not ("Diffuse").
                 */
                void add(const GIMICharParserConfig& config, const ModObj& modObj, const std::string& reg,
                          const std::string& kind, const std::string& file, const std::string& ext,
                          DownloadTools::KVPs resourceKVPs = {}, DownloadTools::KVPs downloadRefKVPs = {},
                          bool refToSection = false) {
                    sources_[{modObj, reg}] = {DownloadTools::downloadFolder() + "/" + DownloadTools::urlPath(
                                                     config.downloadCharFolder, config.downloadVersionFolder,
                                                     config.downloadPrefix, file, ext),
                                                 DownloadTools::fixedFileName(config.downloadPrefix, file, ext)};
                    downloadStore_.add(
                        downloads_, modObj, reg,
                        DownloadTools::make(kind,
                                             DownloadTools::urlPath(config.downloadCharFolder,
                                                                     config.downloadVersionFolder,
                                                                     config.downloadPrefix, file, ext),
                                             DownloadTools::fixedFileName(config.downloadPrefix, file, ext),
                                             std::move(resourceKVPs), std::move(downloadRefKVPs),
                                             refToSection));
                }

                GIMICharParserConfig config_;

                // The game model's vertex count, for a recolour's invented VertexLimitRaise
                long long vertexCount_;
                Classifier* classifier_ = nullptr;     // owned by the base (ownClassifier)
                DownloadStore downloadStore_;

                // Every download the constructor registered: a parse drops the ones a texture override
                // replaces, and the next parse of the same file starts from all of them again.
                Parser::Downloads allDownloads_;

                // The downloads this parse references -- allDownloads_ less what the parse drops. The parser's own
                // download stage gets none: they are steps (fillDownloads)
                Parser::Downloads downloads_;

                // (object, register) -> other registers that cover its download, and where its file comes from
                std::map<std::pair<ModObj, std::string>, std::vector<std::string>> coverRegs_;
                std::map<std::pair<ModObj, std::string>, std::pair<std::string, std::string>> sources_;

                // the download steps and what they are built from, kept as long as the parser
                std::vector<std::unique_ptr<BaseIniGraphGroupEdit<>>> downloadSteps_;
                std::vector<std::unique_ptr<RegFillMissing<>>> fills_;
                std::vector<std::unique_ptr<GraphPartEdit<>>> fillParts_;

                // the objects this file adopts, and the adoption steps with what they are built from, kept as long
                // as the parser: the copies first, so the graphs borrowing them go before them
                std::set<std::string> adoptedObjs_;
                std::vector<std::unique_ptr<Section>> adoptedSections_;
                std::vector<std::unique_ptr<Graph>> adoptedGraphs_;
                std::vector<std::unique_ptr<BaseIniGraphGroupEdit<>>> adoptSteps_;

                // Whether any of the character's textures this file overrides is one the target does not draw itself
                bool needsSourceModel_ = false;

                // object -> its toggled overrides, and the resources bindConditionally bound
                std::map<ModObj, std::vector<CondBinding>> condBindings_;
                std::set<std::string> condBound_;

                // The copies of a sibling's toggles, filed for the fixer (GIMISteps::CarriedVar)
                std::vector<GIMISteps::Ref> carried_;

                // the recolour steps and what they are built from, kept as long as the parser; the context first, so
                // the templates' `if` parts go before it
                std::unique_ptr<Z3Context> recolourZ3_;
                std::vector<std::unique_ptr<Section>> recolourTemplates_;
                std::vector<std::unique_ptr<RegIfTemplateAdd<>>> recolourAdds_;
                std::vector<std::unique_ptr<RegRemove<>>> recolourRemoves_;
                std::vector<std::unique_ptr<GraphGroupEdit<>::PartEdit>> recolourParts_;
                std::vector<std::unique_ptr<BaseIniGraphGroupEdit<>>> recolourSteps_;

                bool recolourOnly_ = false;
        };
    }


    IniParseBuilder::Factory makeGIMICharParser(GIMICharParserConfig config) {
        // FOUR kinds of mod object, and only the first needs anything the classifier does not
        // already do on its own:
        //
        //  * the drawn objects all share one 'ib' and are told apart by the match_first_index that
        //    follows it -- each keyed by the last two index columns of its own Indices row,
        //    (component, object)
        //  * blend/position/texcoord are each named outright by their own hash
        //  * ("", "ib") is the section carrying the 'ib' hash and NO match_first_index at all --
        //    the shared draw call the objects run into. GIMISectionClassifier already does this:
        //    with "ib" in BOTH maps, a part whose index matches resolves to a drawn object, and one
        //    with no index falls through to the hash-only entry. See its classify(), where
        //    'inHashOnly' is what catches the no-index case
        //  * ("", "other") and ("", "face") are each named by a hash of their own, like the buffers
        std::vector<ModObj> ibModObjs;
        for (const std::string& obj : config.drawnObjs) {
            ibModObjs.emplace_back("", obj);
        }

        const ModObj otherObj{"", "other"};
        const ModObj faceObj{"", "face"};
        const std::vector<std::pair<std::string, ModObj>> hashOnlyObjs = {
            {IbHashKey, {"", "ib"}},
            {BlendHashKey, {"", "blend"}},
            {PositionHashKey, {"", "position"}},
            {TexcoordHashKey, {"", "texcoord"}},
            {DrawHashKey, otherObj},
            {FaceDiffuseHashKey, faceObj}};

        // Deduplicated, because the map above may be many-hash-types-to-one-object: an object
        // appearing twice there must appear once here, or the parser is handed a duplicate graph.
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
        const std::unordered_map<std::string, Classifier::IndexModObjs> indexKeyToModObj = {
            {IbHashKey, std::move(indexModObjs)}};

        // Baked in once, exactly as the pure-Python original bakes 'VertexCountData[4.0][<char>]'
        // into its own table.
        const long long vertexCount = DownloadTools::vertexCountOf(
            VertexCountVersion, ModTypeIdTools::getName(config.modTypeId), "");

        return [modObjs, hashKeyOnlyToModObj, indexKeyToModObj, config, vertexCount](
                   IniFile* iniFile, std::optional<int> modTypeId) {
            return std::make_shared<GIMICharGIMIParser>(iniFile, modTypeId, modObjs, hashKeyOnlyToModObj,
                                                         indexKeyToModObj, config, vertexCount);
        };
    }
}
