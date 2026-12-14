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
#include "AGRemapCore/data/IniFixData/TemplateFixer.h"
#include "AGRemapCore/data/IniFixData/TexRegLayout.h"
#include "AGRemapCore/data/HashToModObjData.h"
#include "AGRemapCore/data/IniParseData/GIMIParser.h"
#include "AGRemapCore/data/IniFixData/GIMIFixer.h"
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
#include "AGRemapCore/model/strategies/iniParsers/MigotoParser.h"
#include "AGRemapCore/model/strategies/iniParsers/GIMISectionClassifier.h"
#include "AGRemapCore/model/strategies/iniParsers/IniFileParseContext.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseRows.h"
#include "AGRemapCore/tools/DownloadTools.h"
#include "AGRemapCore/tools/StringTools.h"
#include "AGRemapCore/tools/TextTools.h"
#include "AGRemapCore/tools/z3/Z3Context.h"
#include "AGRemapCore/tools/z3/Z3Predicate.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollectRow.h"


namespace AGRemapCore {
    namespace {
        using Base = GIMIParser;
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

        // The shared objects both parsers name: the shared draw call (`ib` and no match_first_index) and the buffers
        const ModObj IbObj("", GIMISteps::IbObj), BlendObj("", GIMISteps::BlendObj), PositionObj("", GIMISteps::PositionObj),
                     TexcoordObj("", GIMISteps::TexcoordObj);

        // The face's own diffuse. It gets a mod object of its own because the fix reaches into this graph to swap the
        // diffuse and lightmap registers, which GI 6.x swapped under everyone's feet. See GIMISteps.
        const std::string TexKeyPrefix = "tex_";
        const ModObj FaceObj("", GIMISteps::FaceObj);

        // The objects a hash names alone (no match_first_index): every one of the shared objects, and the face
        const std::vector<std::pair<std::string, ModObj>> HashOnlyObjs = [] {
            std::vector<std::pair<std::string, ModObj>> objs;
            for (const auto& [hashType, kind] : GIMIParser::hashObjects()) {
                objs.emplace_back(hashType, ModObj("", kind));
            }
            objs.emplace_back(GIMIParser::faceDiffuseHashKey(), FaceObj);
            return objs;
        }();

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
        return {file.component + file.obj + "@" + file.role, file.name};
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
        // own) -- each once, by role, its register given per mod by the parser (`atLayout`) -- and its index buffer, then
        // each component's buffers. No face diffuse: a 6.x skin's mods bind it at either register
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
            for (const Component& component : table.components) {
                for (const Slot& slot : component.slots) {
                    const std::pair<std::string, std::string> owner = slot.donor.second.empty()
                        ? std::make_pair(component.name, slot.name) : slot.donor;
                    const Slot* ownerSlot = slotOf(owner);
                    for (const auto& [role, suffix] : std::vector<std::pair<std::string, std::string>>{
                            {TexRegLayout::NormalMap, "NormalMap"}, {TexRegLayout::Diffuse, "Diffuse"}, {TexRegLayout::LightMap, "LightMap"}}) {
                        if (role == TexRegLayout::NormalMap && (ownerSlot == nullptr || !ownerSlot->normalMap)) {
                            continue;
                        }
                        File* entry = add(slot.name, "", role, owner.first + owner.second + suffix, owner.first + owner.second + suffix,
                                          ".dds", {}, {}, true);
                        entry->component = component.name;
                        entry->texture = {owner.first, "tex_" + StringTools::toLower(owner.second) + "_" + role};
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
                add(GIMISteps::BlendObj, IniKeywords::Vb1, "blend", name + "Blend", name + "Blend", ".buf",
                    DownloadTools::bufResourceKVPs(table.blendStride), draw)->component = name;
                add(GIMISteps::PositionObj, IniKeywords::Vb0, "position", name + "Position", name + "Position", ".buf",
                    DownloadTools::bufResourceKVPs(table.positionStride))->component = name;
                add(GIMISteps::TexcoordObj, IniKeywords::Vb1, "texcoord", name + "Texcoord", name + "Texcoord", ".buf",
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
            // each texture the hash object a recolour of it overrides (tex_<obj>_<role>), as a skin's
            const auto texture = [&obj](File* entry) { entry->texture = {"", "tex_" + StringTools::toLower(obj) + "_" + entry->role}; };
            if (!regs.normalMapReg.empty()) {
                texture(add(obj, regs.normalMapReg, TexRegLayout::NormalMap, file + "NormalMap", file + "NormalMap", ".dds", {}, {}, true));
            }
            texture(add(obj, regs.diffuseReg, TexRegLayout::Diffuse, file + "Diffuse", file + "Diffuse", ".dds", {}, {}, true));
            if (std::find(table.objsWithoutLightMap.begin(), table.objsWithoutLightMap.end(), obj)
                    == table.objsWithoutLightMap.end()) {
                texture(add(obj, regs.lightMapReg, TexRegLayout::LightMap, file + "LightMap", file + "LightMap", ".dds", {}, {}, true));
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
            // an older face binds its diffuse where GI 6.x reads the face's light map
            File* face = add(GIMISteps::FaceObj, GIMIFixer::faceLightMapReg(), TexRegLayout::Diffuse, "FaceDiffuse", "FaceDiffuse", ".dds");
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
        add(GIMISteps::BlendObj, IniKeywords::Vb1, "blend", IniKeywords::Blend, "Blend", ".buf",
            DownloadTools::bufResourceKVPs(table.blendStride), DownloadTools::Download::blendRefKVPs(vertexCount));
        add(GIMISteps::PositionObj, IniKeywords::Vb0, "position", IniKeywords::Position, "Position", ".buf",
            DownloadTools::bufResourceKVPs(table.positionStride));
        add(GIMISteps::TexcoordObj, IniKeywords::Vb1, "texcoord", IniKeywords::Texcoord, "Texcoord", ".buf",
            DownloadTools::bufResourceKVPs(table.texcoordStride));
        return files;
    }


    namespace {
        // The step 'step', owned by 'parser' and named 'name' (BaseIniGraphGroupEdit::named)
        Step* ownedStep(TemplateParser& parser, const std::string& name, std::unique_ptr<Step> step) {
            return Step::named(name, &parser.ownStep(std::move(step)));
        }

        // A decision named 'name': 'rule', given the variables 'inputs', files the variable 'into'
        Step* decision(TemplateParser& parser, const std::string& name, std::vector<std::string> inputs, const std::string& into,
                       GraphEditVariables::Apply rule) {
            return ownedStep(parser, name, std::make_unique<GraphVarApply>(std::move(inputs), std::move(rule), into));
        }

        // An edit of the parser's graphs named 'name': 'make' builds its edits when it runs, in the parser's one group
        Step* groupZeroEdit(TemplateParser& parser, const std::string& name, std::function<EachGroup::GroupEdits()> make) {
            return ownedStep(parser, name, std::make_unique<EachGroup>(
                [make = std::move(make)](std::size_t iniIndex, EachGroup::GraphGroups&) {
                    return iniIndex == 0 ? make() : EachGroup::GroupEdits{};
                }));
        }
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

        std::vector<ModObj> textures;
        for (const auto& [key, obj] : Data::getHashKeyOnlyToModObj()) {
            const bool named = std::any_of(HashOnlyObjs.begin(), HashOnlyObjs.end(), [&key](const auto& e) { return e.first == key; });
            if (StringTools::startsWith(key, TexKeyPrefix) && !named) {
                textures.push_back(obj);
            }
        }
        std::sort(textures.begin(), textures.end());

        std::vector<ModObj> objs = drawn;
        for (const auto& entry : HashOnlyObjs) {
            objs.push_back(entry.second);
        }
        objs.insert(objs.end(), textures.begin(), textures.end());
        for (const std::string& kind : table.sideMeshes) {
            objs.emplace_back("", kind);                 // her side meshes: unskinned draws of no mod object, by their hash types
        }

        return [table, tableFiles, rewrite, drawn, textures, objs](IniFile* iniFile, std::optional<int> modTypeId) {
            using Row = IniParseData::CollectedRow;
            using GraphId = Step::GraphId;
            using Fill = RegFillMissing<>;
            using PartEdits = GraphGroupEdit<>::IniEdits;

            const std::string AdoptionsVar = "adoptions";

            auto parser = std::make_shared<GIMIParser>(iniFile, modTypeId, objs);
            TemplateParser* p = parser.get();
            IniParseContext<>* ctx = p->ctx();
            const std::string source = ctx->modTypeName();
            Z3Context* z3 = ctx->z3Ctx();
            p->disjointModObjs = false;                // one section may name several objects (see RaidenParser)

            // ---- the classifier: the default one, with this character's names for the shared objects; a hash lookup
            //      only among its own rows (a YelanTranquil section in a Yelan mod's folder is not hers)
            Classifier* classifier = &p->ownClassifier(Classifier::buildDefaultClassifier(
                ctx->modTypeHashes(), ctx->modTypeIndices(), ctx->version()));
            for (const auto& [key, obj] : HashOnlyObjs) {
                classifier->hashKeyOnlyToModObj[key] = obj;
            }
            for (const std::string& kind : table.sideMeshes) {
                classifier->hashKeyOnlyToModObj[kind] = ModObj("", kind);
            }
            if (!source.empty()) {
                classifier->setHashNonVersionVals({source, std::nullopt});
            }

            // what the mod writes for each object, each line with the `if` it sits under
            auto rows = [p](const ModObj& obj, const std::string& key) {
                return GraphCollect<>::rowsOf(p->parseData().collected(IniParseRows::Objs), obj,
                                              key.empty() ? std::nullopt : std::optional<std::string>(key));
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

            auto bindsPosition = [classifier](IniFile& ini) { return classifier->bindsPosition(ini); };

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

            p->objTargetFuncs.emplace_back([classifier](MigotoParser<>&, const std::string& name, Section* section, bool, ContentPart*,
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
            std::vector<ModObj> mesh = drawn;
            mesh.insert(mesh.end(), {IbObj, BlendObj, PositionObj, TexcoordObj});
            auto drawsMesh = [p, mesh](const Files& files) {
                // a file binding none of her mesh (icons, a watcher of her position, a recolour by texture hash)
                // downloads nothing
                return GIMIParser::bindsMesh(p->parseData().collected(IniParseRows::Objs), mesh) ? files : Files{};
            };
            // a drawn object's texture recoloured by hash, bound on the object (Table::bindRecolours): the lines binding what
            // the override's `this =` lines bind, at the file's register, each under its condition, the later keeping the
            // last word
            auto recolourOf = [rows](const File& file) {
                std::vector<Row> found;
                for (const Row* row : rows(ModObj("", TexKeyPrefix + file.obj + "_" + file.role), IniKeywords::This)) {
                    found.push_back(Row::conditioned(IniNamingTools::boundResource(std::string(StringTools::strip(row->value))),
                                                     row->condition));
                }
                return GraphCollect<>::lastWord(found, std::nullopt, file.reg);
            };
            const std::set<std::string> drawnNames(table.drawnObjs.begin(), table.drawnObjs.end());
            const auto bindsRecolour = [bind = table.bindRecolours, drawnNames](const File& file) {
                return bind && drawnNames.count(file.obj) != 0 && StringTools::startsWith(file.reg, "ps-t");
            };
            auto notRecoloured = [rows, textures, recolourOf, bindsRecolour](Files files) {
                // a texture the mod recolours by hash is left to the game, where the remapped override replaces it -- or,
                // bound on its object (Table::bindRecolours), still downloaded while some state binds no recolour
                std::set<std::string> recoloured;
                for (const ModObj& texture : textures) {
                    if (!rows(texture, IniKeywords::This).empty()) {
                        recoloured.insert(texture.second);
                    }
                }
                files.erase(std::remove_if(files.begin(), files.end(), [&](const File& file) {
                    if (!bindsRecolour(file)) {
                        return false;
                    }
                    recoloured.erase(TexKeyPrefix + file.obj + "_" + file.role);
                    const std::vector<Row> lines = recolourOf(file);
                    return !lines.empty() && GraphCollect<>::covers({lines.front()});
                }), files.end());
                if (!rows(FaceObj, IniKeywords::This).empty()) {
                    recoloured.insert(GIMIParser::faceDiffuseHashKey());
                }
                files.erase(std::remove_if(files.begin(), files.end(), [&recoloured](const File& file) {
                    return recoloured.count(TexKeyPrefix + file.obj + "_" + file.role) != 0;
                }), files.end());
                return files;
            };
            auto skips = [p](const ModObj& obj) {
                return GraphCollect<>::rowsOf(p->parseData().collected(IniParseRows::Objs), obj, IniKeywords::Handling, IniKeywords::Skip);
            };
            auto notUndrawn = [rows, skips, drawn](Files files) {
                // an object the mod skips the game's draw for and has no section of: the game's ib over its vertices
                // is shards
                files.erase(std::remove_if(files.begin(), files.end(), [&](const File& file) {
                    const ModObj obj(file.component, file.obj);
                    const bool isDrawn = std::find(drawn.begin(), drawn.end(), obj) != drawn.end();
                    return isDrawn && !skips(IbObj).empty() && !rows(PositionObj, "").empty() && rows(obj, "").empty();
                }), files.end());
                return files;
            };
            auto notSiblingSupplied = [rows, iniFile, classifier](Files files) {
                // a file whose buffers a linked .ini binds: only its own objects
                if (!rows(PositionObj, "").empty() || iniFile == nullptr || !classifier->linkedBindsPosition(*iniFile)) {
                    return files;
                }
                files.erase(std::remove_if(files.begin(), files.end(), [&](const File& file) {
                    const ModObj obj(file.component, file.obj);
                    return obj == BlendObj || obj == PositionObj || obj == TexcoordObj || rows(obj, "").empty();
                }), files.end());
                return files;
            };
            auto notUnneeded = [rows, skips, filesOf, drawn, iniFile](Files files) {
                // an object's game ib only where some state of the mod draws without the mod's own, and none of its
                // files where no state draws it --
                //   drawn without the mod's ib  =  !ib && (draws || (vb0 && !skip))
                // (a merged master's variant that switches the mod off)
                if (rows(PositionObj, "").empty() || iniFile == nullptr || iniFile->getZ3Ctx() == nullptr) {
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
                auto drawsOf = [&rows](const ModObj& obj) {
                    std::vector<const Row*> found;
                    for (const std::string& command : IniKeywords::DrawCommands) {
                        const std::vector<const Row*> drawn = rows(obj, command);
                        found.insert(found.end(), drawn.begin(), drawn.end());
                    }
                    return found;
                };
                const Z3Predicate vb0 = anyOf(rows(PositionObj, IniKeywords::Vb0));
                const Z3Predicate sharedSkip = anyOf(skips(IbObj));
                const Z3Predicate sharedDraws = anyOf(drawsOf(IbObj));
                for (const ModObj& obj : drawn) {
                    if (rows(obj, "").empty() || filesOf(files, obj).empty()) {
                        continue;
                    }
                    const Z3Predicate ib = anyOf(rows(obj, IniKeywords::Ib));
                    const Z3Predicate draws = sharedDraws | anyOf(drawsOf(obj));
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
            //   an object's textures with cover registers (GIMIClassicParser::ObjRegs::coverRegs) are ONE set: a section binding
            //   any cover register brings its own, one binding none gets all of them -- one fill, referenced in the order
            //   separate fills to the front would leave them (the last one first). Separate fills would each count the
            //   one before as a cover. A register the object's recolours bind (Table::bindRecolours, above the fill) is no
            //   cover: those lines are the parser's, not the section's own set.
            auto fillSet = [resourceOf](const std::vector<const File*>& set, const std::set<std::string>& notCovers) {
                KVPs kvps;
                std::vector<std::string> covers;
                for (const File* file : set) {
                    kvps.insert(kvps.begin(), {file->reg, resourceOf(*file)});
                    for (const std::string& reg : file->covers) {
                        if (reg != set.front()->reg && notCovers.count(reg) == 0 && std::find(covers.begin(), covers.end(), reg) == covers.end()) {
                            covers.push_back(reg);
                        }
                    }
                    if (file->reg != set.front()->reg && notCovers.count(file->reg) == 0 &&
                        std::find(covers.begin(), covers.end(), file->reg) == covers.end()) {
                        covers.push_back(file->reg);
                    }
                }
                return std::make_unique<Fill>(set.front()->reg, Fill::makeFillMissing(std::move(kvps), true),
                    RegFillMissingMode::TopdownCover, true, false, std::nullopt, true, false, std::nullopt, std::nullopt,
                    std::move(covers));
            };

            // ---- the list's two kinds of step
            auto decide = [p](const std::string& name, std::vector<std::string> inputs, const std::string& into,
                              GraphEditVariables::Apply rule) { return decision(*p, name, std::move(inputs), into, std::move(rule)); };
            auto onGroup0 = [p](const std::string& name, std::function<EachGroup::GroupEdits()> make) {
                return groupZeroEdit(*p, name, std::move(make)); };
            auto filter = [decide](const std::string& name, std::function<Files(Files)> rule) {
                return decide(name, {FilesVar}, FilesVar, [rule = std::move(rule)](const auto& in) {
                    return Value::of(rule(input<Files>(in, 0))); });
            };

            auto collect = std::make_unique<GraphCollect<>>();
            for (const ModObj& obj : objs) {
                collect->keyMatches[GraphId(0, obj.first, obj.second)] = [](const std::string&) { return true; };
            }
            collect->into = IniParseRows::Objs;
            collect->withConditions = true;
            Step* collectStep = ownedStep(*p, "collect", std::move(collect));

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
                    steps.push_back(ownedStep(*p, "invent", std::move(create)));
                }
            }

            // each drawn object's recolours by hash at the top of its root sections (Table::bindRecolours) -- a download,
            // filled after them, goes above where some state binds none: `recoloured <obj>` (the lines, as a template)
            // and `bindRecolours`
            if (table.bindRecolours) {
                for (const ModObj& obj : drawn) {
                    std::vector<File> objFiles;
                    for (const File& file : tableFiles) {
                        if (file.obj == obj.second && bindsRecolour(file)) {
                            objFiles.push_back(file);
                        }
                    }
                    const std::string var = "recoloured " + obj.second;
                    steps.push_back(decide(var, {IniParseRows::Objs}, var, [recolourOf, objFiles, z3](const auto&) -> std::optional<Value> {
                        std::vector<Row> lines;
                        for (const File& file : objFiles) {
                            const std::vector<Row> found = recolourOf(file);
                            lines.insert(lines.end(), found.begin(), found.end());
                        }
                        if (lines.empty() || z3 == nullptr) {
                            return std::nullopt;
                        }
                        return Value::of(std::move(*GraphCollect<>::templateOf(lines, *z3)));
                    }));
                    auto add = std::make_shared<RegIfTemplateAdd<>>(nullptr, RegIfTemplateAdd<>::Position::Top);
                    add->templateVariable = var;
                    auto part = std::make_shared<GraphPartEdit<>>(add.get());
                    p->keepAlive(add);
                    p->keepAlive(part);
                    PartEdits edits;
                    edits.edits[obj] = {part.get()};
                    steps.push_back(ownedStep(*p, "bindRecolours", std::make_unique<GraphGroupEdit<>>(std::vector<PartEdits>{std::move(edits)})));
                }
            }

            if (downloads) {
                // each file referenced where the mod leaves it out
                auto fills = std::make_shared<std::vector<std::shared_ptr<void>>>();
                p->keepAlive(fills);
                steps.push_back(onGroup0("fill", [rows, objs, filesOf, filesVar, fill, fillSet, fills, tableFiles, bindsRecolour, recolourOf]() {
                    EachGroup::GroupEdits edits;
                    fills->clear();
                    PartEdits perObj;
                    perObj.edits = {};
                    const Files files = filesVar();
                    for (const ModObj& obj : objs) {
                        if (rows(obj, "").empty()) {
                            continue;
                        }
                        std::vector<const File*> set;
                        std::set<std::string> recolouredRegs;
                        for (const File& file : tableFiles) {
                            if (file.obj == obj.second && bindsRecolour(file) && !recolourOf(file).empty()) {
                                recolouredRegs.insert(file.reg);
                            }
                        }
                        const auto add = [&](std::shared_ptr<Fill> edit) {
                            auto part = std::make_shared<GraphPartEdit<>>(edit.get());
                            perObj.edits[obj].push_back(part.get());
                            fills->push_back(edit);
                            fills->push_back(part);
                        };
                        const std::vector<const File*> objFiles = filesOf(files, obj);
                        const auto inSet = [](const File* file) { return file->perSection && !file->covers.empty(); };
                        const auto last = std::find_if(objFiles.rbegin(), objFiles.rend(), inSet);
                        for (const File* file : objFiles) {
                            if (!inSet(file)) {
                                add(fill(*file));
                                continue;
                            }
                            set.push_back(file);
                            if (file == *last) {
                                add(fillSet(set, recolouredRegs));
                            }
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
    // A skin of several components (any of the eight skins, eg. YelanTranquil) onto a target of one mesh, the
    // parser the skin lists of Tools/Misc/Prototypes (yelanList.py ...) each carry the steps of, under the same names: a plain parser (TemplateParser) whose classifier knows
    // each component's objects, and ONE list of the library's edits. A DECISION is a GraphVarApply (its inputs, the rule,
    // the variable it files); an EDIT is a library edit, built once and gated on a decision (onlyWhen / onlyWhenKey).
    namespace {
        using CollectedRow = GraphCollectRow<>;
        using ObjSet = std::set<ModObj>;
        using KeySet = std::set<std::pair<std::string, std::string>>;
        using Slot = GIMIClassicParser::Slot;
        using SlotTable = std::map<ModObj, Slot>;

        // a variable 'i' of a decision's inputs, by reference (an empty one where it is missing)
        template <typename T>
        const T& ref(const std::vector<const Value*>& inputs, std::size_t i) {
            static const T none{};
            const T* found = (i < inputs.size() && inputs[i] != nullptr) ? inputs[i]->template as<T>() : nullptr;
            return found == nullptr ? none : *found;
        }

        // how slot 'slot' is bound (TexRegLayout::readRows), off its OWN lines (before the parser's fills), the skin's
        // layout (its table's normalMap) where they do not say -- and where it binds none, as its donor is (it draws with
        // the donor's set)
        TexRegLayout::Reading readingOf(const SlotTable& slots, const std::vector<CollectedRow>& rows, const ModObj& slot) {
            const Slot& info = slots.at(slot);
            if (info.donor.second.empty()) {
                return TexRegLayout::readRows(rows, slot, TexRegLayout::registers(), info.normalMap);
            }
            return TexRegLayout::readRows(rows, slot, TexRegLayout::registers(), info.normalMap, {}, info.donor,
                                          slots.at(info.donor).normalMap);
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
                for (const std::string& role : {TexRegLayout::NormalMap, TexRegLayout::Diffuse, TexRegLayout::LightMap}) {
                    if (role != TexRegLayout::NormalMap || slot.normalMap) {
                        textures.emplace_back(component.name, "tex_" + StringTools::toLower(slot.name) + "_" + role);
                    }
                }
            }
            for (const std::string& kind : GIMISteps::SharedObjs) {
                if (kind == GIMISteps::FaceObj) {
                    continue;
                }
                kinds.emplace_back(component.name, kind);
            }
        }
        std::vector<ModObj> objs = slotObjs;
        objs.insert(objs.end(), kinds.begin(), kinds.end());
        objs.insert(objs.end(), textures.begin(), textures.end());
        objs.push_back(FaceObj);
        for (const std::string& kind : table.sideMeshes) {
            objs.emplace_back("", kind);                 // her side meshes: unskinned draws of no mod object, by their hash types
        }
        const Files tableFiles = files(table);

        return [table, tableFiles, rewrite, slots, modTypeOf, slotObjs, textures, objs](IniFile* iniFile, std::optional<int> modTypeId) {
            using GraphId = Step::GraphId;
            using Fill = RegFillMissing<>;
            const std::string first = table.components.front().name;
            const std::string ROWS = IniParseRows::Objs;

            auto parser = std::make_shared<GIMIParser>(iniFile, modTypeId, objs);
            TemplateParser* p = parser.get();
            IniParseContext<>* ctx = p->ctx();
            const std::string source = ctx->modTypeName();
            Z3Context* z3 = ctx->z3Ctx();
            const std::optional<Version> version = ctx->version();
            p->disjointModObjs = false;                // one section may name several objects (see RaidenParser)

            // what a step owns, alive as long as the parser
            auto own = [p](std::unique_ptr<Step> step, const std::string& name) { return ownedStep(*p, name, std::move(step)); };
            auto keep = [p](auto object) {
                auto* raw = object.get();
                p->keepAlive(std::shared_ptr<typename decltype(object)::element_type>(std::move(object)));
                return raw;
            };
            auto decide = [p](const std::string& into, std::vector<std::string> inputs, GraphEditVariables::Apply rule) {
                return decision(*p, into, std::move(inputs), into, std::move(rule));
            };
            // a step over her game files, named 'name': 'rule' makes the files variable from its 'inputs'
            auto filter = [p](const std::string& name, std::vector<std::string> inputs, GraphEditVariables::Apply rule) {
                return decision(*p, name, std::move(inputs), FilesVar, std::move(rule));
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
                    std::unordered_map<std::string, ModObj> hashOnly;
                    for (const auto& [hashType, kind] : GIMIParser::hashObjects()) {
                        hashOnly.emplace(hashType, ModObj(component.name, kind));
                    }
                    for (const ModObj& texture : textures) {
                        if (texture.first == component.name) {
                            hashOnly[texture.second] = texture;
                        }
                    }
                    if (component.name == first) {
                        hashOnly[GIMIParser::faceDiffuseHashKey()] = FaceObj;
                    }
                    perModType.emplace_back(component.modTypeName, std::move(hashOnly));
                    for (const Slot& slot : component.slots) {
                        literalIndices[ModObj(component.name, GIMISteps::IbObj)][slot.index] = ModObj(component.name, slot.name);
                    }
                }
                classifier = &p->ownClassifier(std::make_unique<Classifier>(std::unordered_map<std::string, ModObj>{},
                    ctx->modTypeHashes(), std::unordered_map<std::string, Classifier::IndexModObjs>{}, ctx->modTypeIndices(),
                    version, Classifier::defaultConfig(), std::move(perModType), std::move(literalIndices)));
            }
            p->objTargetFuncs.emplace_back([classifier](MigotoParser<>&, const std::string& name, Section* section, bool, ContentPart*,
                                                        const TemplateParser::Colouring* kvps) {
                return kvps == nullptr ? std::vector<ModObj>() : classifier->classify(name, section, *kvps);
            });
            // what a section of an object carries to be found
            auto identity = [classifier, source](const ModObj& obj) { return classifier->identityOf(obj, source); };

            auto bindsPosition = [classifier](IniFile& ini) { return classifier->bindsPosition(ini); };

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
                collect->into = ROWS;
                collect->withConditions = true;
                steps.push_back(own(std::move(collect), "collect"));
            }

            // ---- FACTS off the .ini, each a variable the decisions below name as an input:
            //   downloadsOn: her game files may be downloaded (the run's download mode)
            //   linkedBuffers: a linked .ini binds her buffers (the other file of a split mod draws the mesh)
            //   bindsMesh: the mod binds any of her mesh -- a buffer, an ib, a draw or a texture of a slot
            steps.push_back(decide(DownloadsOnVar, {}, [iniFile](const auto&) {
                return Value::of(iniFile != nullptr && iniFile->downloadMode != DownloadMode::Disabled); }));
            steps.push_back(decide(LinkedBuffersVar, {}, [iniFile, classifier](const auto&) {
                return Value::of(iniFile != nullptr && classifier->linkedBindsPosition(*iniFile));
            }));
            std::vector<ModObj> mesh = slotObjs;
            for (const Component& c : table.components) {
                for (const std::string& kind : GIMISteps::BufferObjs) {
                    mesh.emplace_back(c.name, kind);
                }
            }
            steps.push_back(decide("bindsMesh", {ROWS}, [mesh](const auto& in) {
                return Value::of(GIMIParser::bindsMesh(ref<std::vector<CollectedRow>>(in, 0), mesh));
            }));

            // ---- THE LAYOUTS, each off the mod's OWN lines (before the fills below), each a set of slots -- for the fixer too:
            //   targetNormalMap: the target reads a normal map (the pair's data, for the fixer to read)
            //   normalLayout: bound in the normal-map layout (`readingOf`)
            //   byName: its bound resources' NAMES can be believed (`byNamed`)
            const bool targetNormal = table.targetNormalMap;
            steps.push_back(decide(TargetNormalMapVar, {}, [targetNormal](const auto&) { return Value::of(targetNormal); }));
            steps.push_back(decide(NormalLayoutVar, {ROWS}, [slots, slotObjs](const auto& in) {
                ObjSet found;
                for (const ModObj& slot : slotObjs) {
                    if (readingOf(slots, ref<std::vector<CollectedRow>>(in, 0), slot).normalMap) {
                        found.insert(slot);
                    }
                }
                return Value::of(std::move(found));
            }));
            // remapped by its resources' NAMES
            auto byNamed = [slots](const std::vector<CollectedRow>& rows, const ModObj& slot) {
                return readingOf(slots, rows, slot).named;
            };
            steps.push_back(decide(ByNameVar, {ROWS}, [slotObjs, byNamed](const auto& in) {
                ObjSet found;
                for (const ModObj& slot : slotObjs) {
                    if (byNamed(ref<std::vector<CollectedRow>>(in, 0), slot)) {
                        found.insert(slot);
                    }
                }
                return Value::of(std::move(found));
            }));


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
                return graph == nullptr ? std::nullopt : std::optional<Z3Predicate>(graph->usedWhere(IniSectionGraph<std::string, std::string>::drawUse, true));
            };
            auto slotOf = [](const File& f) { return ModObj(f.component, f.obj); };
            //   modDraws: the states the mod draws any slot in, among the values its variables can take
            //   (IniFile::variableBounds) -- where a fill's `else` may run (`fetch`)
            steps.push_back(decide("modDraws", {}, [slotObjs, drawnOf, z3, iniFile](const auto&) {
                std::optional<Z3Predicate> found;
                for (const ModObj& slot : slotObjs) {
                    std::optional<Z3Predicate> drawn = drawnOf(slot);
                    if (drawn.has_value()) {
                        found = found.has_value() ? std::optional<Z3Predicate>(*found | *drawn) : drawn;
                    }
                }
                if (found.has_value() && iniFile != nullptr) {
                    const std::optional<Z3Predicate>& bounds = iniFile->variableBounds();
                    if (bounds.has_value() && bounds->sameContext(*found)) {
                        found = *found & *bounds;
                    }
                }
                if (!found.has_value() && z3 == nullptr) {
                    return Value();
                }
                return Value::of(found.has_value() ? std::move(*found) : Z3Predicate::falseValue(*z3));
            }));

            // the resources 'rows' bind, each under its condition
            auto resources = [](const std::vector<const CollectedRow*>& rows) {
                std::vector<CollectedRow> found;
                for (const CollectedRow* row : rows) {
                    found.push_back(CollectedRow::conditioned(IniNamingTools::boundResource(std::string(StringTools::strip(row->value))),
                                                              row->condition));
                }
                return found;
            };

            // ---- which of her game files the mod needs, one rule at a time, each over the files the rule before it kept
            steps.push_back(filter("everyFile", {}, [tableFiles](const auto&) { return Value::of(tableFiles); }));
            //   recolourOnly: a file binding none of her mesh that recolours her textures by hash, with no linked .ini binding
            //   her buffers: her game files ARE the mesh it draws -- the whole skin, with its recolours
            steps.push_back(decide(RecolourOnlyVar, {ROWS, "bindsMesh", LinkedBuffersVar}, [textures](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 0);
                const bool recolours = std::any_of(textures.begin(), textures.end(), [&](const ModObj& obj) {
                    return !GraphCollect<>::rowsOf(rows, obj, IniKeywords::This).empty(); });
                return Value::of(!ref<bool>(in, 1) && recolours && !ref<bool>(in, 2));
            }));
            //   drawsMesh: a file binding none of her mesh (icons, a watcher of her position) downloads nothing, unless it is a
            //   recolour only
            steps.push_back(filter("drawsMesh", {FilesVar, "bindsMesh", RecolourOnlyVar}, [](const auto& in) {
                return Value::of(ref<bool>(in, 1) || ref<bool>(in, 2) ? ref<Files>(in, 0) : Files{}); }));

            //   atLayout: each texture at the register the list puts its role at -- by name, the target's (the remap by name
            //   sends the slot's named bindings there); else the mod's own layout's (a normal map in the plain layout at
            //   TexRegLayout::plainFree, which the fixer's shift up onto a normal-map target turns onto ps-t0)
            steps.push_back(filter("atLayout", {FilesVar, ROWS, TargetNormalMapVar}, [slots, byNamed, slotOf](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 1);
                Files files = ref<Files>(in, 0);
                for (File& f : files) {
                    if (!f.texture.second.empty()) {
                        const std::string reg = (byNamed(rows, slotOf(f)) ? TexRegLayout::fixLibraryRoles(ref<bool>(in, 2))
                                                                          : readingOf(slots, rows, slotOf(f)).roles).of(f.role);
                        f.reg = reg.empty() ? TexRegLayout::plainFree() : reg;
                    }
                }
                return Value::of(std::move(files));
            }));

            //   notSelfBound: a texture its slot binds itself before each of its draws, in every state it draws in after the
            //   fix (IniSectionGraph::uncoveredWhere): its own binding stays, and her game file is not needed. The states it
            //   draws in after the fix are the mod's, and -- downloads on -- those the `fetch` step's `else` adds her game ib
            //   in: where the mod draws anything (`modDraws`) and the slot's sections bind no ib. That added draw binds no
            //   texture of its own, so every role of the slot is unbound there
            steps.push_back(filter("notSelfBound", {FilesVar, ROWS, "modDraws", DownloadsOnVar}, [graphOf, slots, slotOf](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 1);
                const Z3Predicate* modDraws = (in.size() > 2 && in[2] != nullptr) ? in[2]->template as<Z3Predicate>() : nullptr;
                const bool downloadsOn = ref<bool>(in, 3);
                Files files;
                for (const File& f : ref<Files>(in, 0)) {
                    Graph* graph = f.texture.second.empty() ? nullptr : graphOf(slotOf(f));
                    if (graph != nullptr) {
                        const TexRegLayout::Reading reading = readingOf(slots, rows, slotOf(f));
                        const auto covering = [&reading, &f](const std::string& key, const std::string& value) {
                            return reading.bindsRole(f.role, key, value) ? std::optional<bool>(true) : std::nullopt; };
                        bool added = false;
                        if (downloadsOn && modDraws != nullptr) {
                            // any `ib =` of the mod's, `ib = null` (it hides the slot) included: the `else` fills neither
                            const Z3Predicate bindsIb = graph->usedWhere([](const std::string& key, const std::string&) {
                                return key == IniKeywords::Ib ? LineUse::AtEnd : LineUse::Unused; });
                            added = modDraws->sameContext(bindsIb) && (*modDraws & !bindsIb).isSatisfiable();
                        }
                        if (!added && !graph->uncoveredWhere(IniSectionGraph<std::string, std::string>::drawUse, covering, true).isSatisfiable()) {
                            continue;
                        }
                    }
                    files.push_back(f);
                }
                return Value::of(std::move(files));
            }));

            //   boundByMod: a texture of a slot that does not bind it itself in every state it draws in (`notSelfBound`) is bound
            //   by the mod's resources, each under the `if` the mod writes it under, the later ones keeping the last word
            //   (states none binds keep her game file):
            //   - a recolour by hash of her texture: each `this =` of the override -- her draws never bind her own textures on
            //     the target, so it would never fire (adopted from a linked .ini, its first `this =` alone, always: its `if`s
            //     read that file's variables);
            //   - then, with downloads off, on a slot drawing with a donor's textures, what the donor binds the role with --
            //     none where the slot's component is her game's (the mod binds none of its buffers): its UVs are then the
            //     game's. With downloads on it is none: on her own model the game binds its own textures for the slot's draw,
            //     so her game file is what the slot draws with (a mod's donor atlas may hold anything at the slot's UVs)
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
            steps.push_back(filter("boundByMod", {FilesVar, ROWS, "adopted", LinkedBuffersVar, DownloadsOnVar},
                                   [slots, shared, drawnOf, resources, slotOf](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 1);
                const auto& adopted = ref<ObjSet>(in, 2);
                const bool linked = ref<bool>(in, 3);
                const bool downloadsOn = ref<bool>(in, 4);
                Files files = ref<Files>(in, 0);
                for (File& f : files) {
                    if (f.texture.second.empty()) {
                        continue;
                    }
                    const ModObj slot = slotOf(f);
                    const std::optional<Z3Predicate> drawn = drawnOf(slot);
                    const std::pair<std::string, std::string>& donor = slots.at(slot).donor;
                    const bool ownMesh = linked || !GraphCollect<>::rowsOf(rows, ModObj(slot.first, GIMISteps::PositionObj)).empty();
                    std::vector<const CollectedRow*> donorRows;
                    if (!donor.second.empty() && ownMesh && !downloadsOn) {
                        const TexRegLayout::Reading reading = readingOf(slots, rows, donor);
                        for (const CollectedRow* row : GraphCollect<>::rowsOf(rows, donor)) {
                            if (reading.bindsRole(f.role, row->key, row->value)) {
                                donorRows.push_back(row);
                            }
                        }
                    }
                    std::vector<const CollectedRow*> recolour;
                    bool recolourAdopted = false;
                    for (const ModObj& obj : shared.at(f.texture)) {
                        const std::vector<const CollectedRow*> found = GraphCollect<>::rowsOf(rows, obj, IniKeywords::This);
                        recolour.insert(recolour.end(), found.begin(), found.end());
                        recolourAdopted = recolourAdopted || adopted.count(obj) != 0;
                    }
                    if (!recolour.empty() && recolourAdopted) {
                        f.bindings = {CollectedRow::conditioned(IniNamingTools::boundResource(std::string(StringTools::strip(recolour.front()->value))),
                                                       std::nullopt, f.reg)};
                        const std::vector<CollectedRow> fromDonor = GraphCollect<>::lastWord(resources(donorRows), drawn, f.reg);
                        f.bindings.insert(f.bindings.end(), fromDonor.begin(), fromDonor.end());
                        continue;
                    }
                    recolour.insert(recolour.end(), donorRows.begin(), donorRows.end());
                    f.bindings = GraphCollect<>::lastWord(resources(recolour), drawn, f.reg);
                }
                return Value::of(std::move(files));
            }));

            //   notUndrawn: a slot the mod skips the game's draw for and has no section of: the game's ib over its vertices is shards
            steps.push_back(filter("notUndrawn", {FilesVar, ROWS}, [slotObjs](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 1);
                Files files;
                for (const File& f : ref<Files>(in, 0)) {
                    const ModObj obj(f.component, f.obj);
                    const bool skipsGameDraw = !GraphCollect<>::rowsOf(rows, ModObj(f.component, GIMISteps::IbObj), IniKeywords::Handling,
                                                                       IniKeywords::Skip).empty();
                    const bool undrawn = std::find(slotObjs.begin(), slotObjs.end(), obj) != slotObjs.end() && GraphCollect<>::rowsOf(rows, obj).empty()
                        && !GraphCollect<>::rowsOf(rows, ModObj(f.component, GIMISteps::PositionObj)).empty() && skipsGameDraw;
                    if (!undrawn) {
                        files.push_back(f);
                    }
                }
                return Value::of(std::move(files));
            }));


            //   readByTarget: her normal maps only on a target that reads one: a plain target's layout move drops every normal
            //   map binding, so one fetched would be declared and bound by nothing
            steps.push_back(filter("readByTarget", {FilesVar, TargetNormalMapVar}, [](const auto& in) {
                Files files;
                for (const File& f : ref<Files>(in, 0)) {
                    if (f.role != TexRegLayout::NormalMap || ref<bool>(in, 1)) {
                        files.push_back(f);
                    }
                }
                return Value::of(std::move(files));
            }));

            //   notSiblingSupplied: a file whose buffers a linked .ini binds: only its own objects
            steps.push_back(filter("notSiblingSupplied", {FilesVar, ROWS, LinkedBuffersVar}, [table, slotObjs](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 1);
                const bool ownPosition = std::any_of(table.components.begin(), table.components.end(), [&](const Component& c) {
                    return !GraphCollect<>::rowsOf(rows, ModObj(c.name, GIMISteps::PositionObj)).empty(); });
                if (ownPosition || !ref<bool>(in, 2)) {
                    return Value::of(ref<Files>(in, 0));
                }
                Files files;
                for (const File& f : ref<Files>(in, 0)) {
                    const ModObj obj(f.component, f.obj);
                    if (std::find(slotObjs.begin(), slotObjs.end(), obj) != slotObjs.end() && !GraphCollect<>::rowsOf(rows, obj).empty()) {
                        files.push_back(f);
                    }
                }
                return Value::of(std::move(files));
            }));
            // NO `notUnneeded` (the classic list's): a branch of a merged master with no ib of its own still gets her game ib,
            // so that variant draws the whole skin from her game files where a classic character's leaves the target's own draw

            // ---- what each of the files kept is bound by, as decisions per row of the table (a row is known by #fileKey):
            //   fetched: the rows her game file is downloaded for -- downloads on, and no binding of the mod's that always holds
            //     (a binding in only some states keeps her game file as the default for the others)
            steps.push_back(decide(FetchedVar, {FilesVar, DownloadsOnVar}, [](const auto& in) {
                KeySet fetched;
                for (const File& f : ref<Files>(in, 0)) {
                    const bool always = std::any_of(f.bindings.begin(), f.bindings.end(), [](const CollectedRow& b) {
                        return GraphCollect<>::covers({b}); });
                    if (ref<bool>(in, 1) && !always) {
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
            //   gameDraw: her game's draw where the mod draws her mesh and its first component writes no section of it -- the
            //     first component's ib (the fixer skips its draw) and vertex limit (the fixer raises it to the merged count), the
            //     one the target has of each: a recolour only, or a mod leaving them to the game, would otherwise draw her own
            //     mesh under the merge, cut at her vertex limit
            const std::vector<ModObj> gameDraws = {ModObj(first, GIMISteps::IbObj), ModObj(first, GIMISteps::OtherObj)};
            steps.push_back(decide(GameDrawVar, {FilesVar, ROWS}, [gameDraws](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 1);
                ObjSet found;
                for (const ModObj& obj : gameDraws) {
                    if (!ref<Files>(in, 0).empty() && GraphCollect<>::rowsOf(rows, obj).empty()) {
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
                        if (GraphCollect<>::rowsOf(rows, obj).empty() && !identity(obj).empty()) {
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
                auto create = std::make_unique<GraphCreate<>>(GraphId(0, obj.first, obj.second), nullptr);
                create->z3 = z3;
                create->plainSections = [section = GraphCreate<>::PlainSections{
                        {IniNamingTools::getTextureOverrideRemapFix(obj.first, obj.second, source), identity(obj)}}]() { return section; };
                steps.push_back(gate(own(std::move(create), "invent"), "invented", obj));
            }
            // a buffer or ib row's game file where the mod binds none: an ib once per section that binds none, at its top and
            // before its draw; a buffer on every part missing it, with the keys its reference carries -- and both in an `else`
            // of their own where the mod binds them in some branches of a chain only (a merged master's variant with no copy
            // of the component draws her game's, as the textures' `bound <row>` already does) -- only where the mod draws
            // (`modDraws`): not after a chain over every state, nor after a namespace-merged member's own variant
            for (const File& f : tableFiles) {
                if (!f.texture.second.empty()) {
                    continue;
                }
                KVPs kvps{{f.reg, f.reference(source)}};
                if (!f.perSection) {
                    kvps.insert(kvps.end(), f.refKVPs.begin(), f.refKVPs.end());
                }
                std::vector<GraphGroupEdit<>::PartEdit*> fills;
                if (f.perSection) {
                    fills.push_back(keep(std::make_unique<GraphPartEdit<>>(keep(std::make_unique<Fill>(f.reg,
                        Fill::makeFillMissing(kvps, true), RegFillMissingMode::TopdownCover, true, false, std::nullopt,
                        true, false, std::nullopt, std::optional<std::string>(IniKeywords::DrawIndexed))))));
                }
                auto elseFill = std::make_unique<Fill>(f.reg, Fill::makeFillMissing(std::move(kvps), false),
                    RegFillMissingMode::FillMissingElse, true, false, std::nullopt, false, !f.perSection);
                elseFill->elseWhereVariable = "modDraws";
                fills.push_back(keep(std::make_unique<GraphPartEdit<>>(keep(std::move(elseFill)))));
                PartEdits edits;
                edits.edits[ModObj(f.component, f.obj)] = fills;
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
