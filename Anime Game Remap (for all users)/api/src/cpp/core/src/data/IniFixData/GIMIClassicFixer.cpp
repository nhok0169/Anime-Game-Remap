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

#include "AGRemapCore/data/IniFixData/GIMIClassicFixer.h"

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <tuple>
#include <unordered_set>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/constants/LineUse.h"
#include "AGRemapCore/constants/RegDelimitedAddMode.h"
#include "AGRemapCore/data/IniParseData/GIMIClassicParser.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/buffers/BufElementType.h"
#include "AGRemapCore/model/buffers/DrawUVCoverage.h"
#include "AGRemapCore/model/buffers/VGComponentSplit.h"
#include "AGRemapCore/model/buffers/InnerLayerOutline.h"
#include "AGRemapCore/model/files/IbFile.h"
#include "AGRemapCore/model/files/TexcoordFile.h"
#include "AGRemapCore/model/files/VbFile.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegAnchorAdd.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/strategies/ModType.h"
#include "AGRemapCore/model/strategies/iniFixers/GIMIObjPartFilter.h"
#include "AGRemapCore/model/strategies/iniFixers/IniFileFixContext.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/GraphRename.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegDelimitedAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegFillMissing.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegSurroundedAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupPartEdits.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/IterGraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/ResRegCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/PositionEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/TexEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/VGRemapBlendEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegAssetRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegNewVals.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegRemove.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegRestrict.h"
#include "AGRemapCore/model/strategies/iniParsers/MigotoParser.h"
#include "AGRemapCore/data/IniFixData/TexFxLayout.h"
#include "AGRemapCore/data/IniFixData/TexRegLayout.h"
#include "AGRemapCore/data/HashToModObjData.h"
#include "AGRemapCore/model/iniresources/VGMergeGroupResource.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupRemove.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphVarApply.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCreate.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/FileDownloadEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/ResGroupCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegBranchAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/VGMergeGroupResBuilder.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/TexGuideGroupResBuilder.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/IbSplitGroupResBuilder.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCopy.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegIfTemplateAdd.h"
#include "AGRemapCore/model/IniSectionText.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseRows.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/MaterialBandRemapFilter.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/BufEdit.h"
#include "AGRemapCore/tools/StringTools.h"
#include "AGRemapCore/tools/files/FileService.h"
#include "AGRemapCore/model/files/IbFile.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphFilter.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/VGSplitGroupResBuilder.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseData.h"
#include "AGRemapCore/model/strategies/texEditors/TexCreator.h"
#include <cctype>


namespace AGRemapCore {
    namespace {
        using F = GIMIClassicFixer;
        using Step = F::Step;
        using ObjGroupEdit = GraphGroupEdit<>;
        using ModObj = ObjGroupEdit::ModObj;
        using GraphId = BaseIniGraphGroupEdit<>::GraphId;
        using PartEdit = ObjGroupEdit::PartEdit;
        using Collector = ResRegCollect<>;
        using ObjFilter = GIMIObjPartFilter<>;
        using EachGroup = IterGraphGroupEdit<>;
        using ObjGroupRemap = GraphGroupRemap<>;

        const std::string IbHashKey = "ib";
        const std::string BlendHashKey = "blend_vb";

        // The objects every classic character shares, named by a hash of their own rather than drawn
        const std::vector<std::string>& SharedObjs = GIMISteps::SharedObjs;

        ModObj objOf(const std::string& obj) {
            return ModObj("", obj);
        }

        // What one fix's list is built for: the fixer it runs in, the .ini file and source mod type it fixes, and the
        // mod it fixes to. One per fixer, which owns it
        struct Run {
            Run(TemplateFixer& fixer, IniFileFixContext ctx, std::string toModName):
                fixer(fixer), ctx(std::move(ctx)), toModName(std::move(toModName)) {}

            TemplateFixer& fixer;
            IniFileFixContext ctx;
            std::string toModName;

            std::string fromModName() const {
                return ctx.modTypeName().value_or("");
            }

            std::optional<Version> toVersion() const {
                const IniFile* ini = ctx.getIniFile();
                return ini == nullptr ? std::nullopt : ini->toVersion;
            }

            // an edit the list borrows, owned by the fixer
            template <typename T>
            T* keep(std::unique_ptr<T> object) {
                T* raw = object.get();
                fixer.keepAlive(std::shared_ptr<T>(std::move(object)));
                return raw;
            }
        };

        // The texture overrides the parser classified: each an object named by its texture's hash type (tex_<obj>_<role>)
        std::vector<std::string> textureObjsOf(Run& run) {
            static const std::string texPrefix = "tex_";
            std::vector<std::string> found;
            const auto* parser = dynamic_cast<const MigotoParser<>*>(run.fixer.getParser());
            if (parser == nullptr) {
                return found;
            }
            for (const ModObj& obj : parser->modObjs()) {
                if (obj.first.empty() && StringTools::startsWith(obj.second, texPrefix)) {
                    found.push_back(obj.second);
                }
            }
            return found;
        }

        // (source object, target object, group): which group each claim of a target lands in -- the first claim the
        // mod's own file, each later one a copy (GraphGroupRemap)
        struct Claim {
            std::string src;
            std::string tgt;
            std::size_t group;
        };

        std::vector<Claim> claimsOf(const F::Splits& splits) {
            std::vector<std::pair<ModObj, ModObj>> pairs;
            for (const auto& [src, targets] : splits) {
                for (const std::string& tgt : targets) {
                    pairs.emplace_back(ModObj("", src), ModObj("", tgt));
                }
            }
            std::vector<Claim> claims;
            for (const auto& [from, targets] : GraphGroupRemap<>::copies(pairs)) {
                for (const auto& target : targets) {
                    claims.push_back({from.modObj.second, target.id.modObj.second, target.id.iniIndex});
                }
            }
            return claims;
        }

        std::size_t groupCountOf(const std::vector<Claim>& claims) {
            std::size_t count = 1;
            for (const Claim& claim : claims) {
                count = std::max(count, claim.group + 1);
            }
            return count;
        }

        // whether some source object becomes another target, or several
        bool moves(const F::Splits& splits) {
            return std::any_of(splits.begin(), splits.end(), [](const auto& split) {
                return split.second != std::vector<std::string>{split.first};
            });
        }

        // a step named 'name' of one entry that edits each object wherever it lands
        Step* everyGroupStep(Run& run, const std::string& name, ObjGroupEdit::IniEdits edits) {
            auto step = std::make_unique<ObjGroupEdit>(std::vector<ObjGroupEdit::IniEdits>{std::move(edits)}, false);
            step->everyGroup = true;
            step->name = name;
            return run.keep(std::move(step));
        }

        // The face's two registers swapped: its light map's (GIMIFixer::faceLightMapReg) and 'faceReg', where the target
        // reads its diffuse -- GI 6.x's order for a face written in the older one (GIMIFixer::faceMoves)
        std::unique_ptr<RegRemap<>> faceSwap(const std::string& faceReg) {
            const std::string lightMap = GIMIFixer::faceLightMapReg();
            return std::make_unique<RegRemap<>>(std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>>{
                RegRemap<>::renameRule(lightMap, {faceReg}), RegRemap<>::renameRule(faceReg, {lightMap})});
        }

        // a step named 'name' of one entry per group
        Step* perGroupStep(Run& run, const std::string& name, std::vector<ObjGroupEdit::IniEdits> edits) {
            auto step = std::make_unique<ObjGroupEdit>(std::move(edits), false);
            step->name = name;
            return run.keep(std::move(step));
        }

        Step* named(Run& run, const std::string& name, std::unique_ptr<Step> step) {
            return Step::named(name, run.keep(std::move(step)));
        }

        // The parser's game files the mod references (its `files` variable, in its order, less the ones the mod's own
        // resource binds), each under the resource name the parser referenced it by
        std::vector<std::pair<std::string, const GIMIClassicParser::File*>> gameFiles(const Run& run, const BaseIniParser<>* parser) {
            std::vector<std::pair<std::string, const GIMIClassicParser::File*>> found;
            const auto* files = parser == nullptr ? nullptr
                : parser->parseData().variables().find<GIMIClassicParser::Files>(GIMIClassicParser::FilesVar);
            if (files == nullptr) {
                return found;
            }
            for (const GIMIClassicParser::File& file : *files) {
                if (file.bindings.empty()) {
                    found.emplace_back(file.reference(run.fromModName()), &file);
                }
            }
            return found;
        }

        // declareDownloads: each game file the parser referenced, declared and fetched -- once, over every object naming it,
        // where something binds it -- then each linked .ini resource it bound (its `adoptedRefs`)
        Step* declareDownloads(Run& run, const BaseIniParser<>* parser) {
            auto step = std::make_unique<EachGroup>([&run, parser](std::size_t group, EachGroup::GraphGroups&) {
                EachGroup::GroupEdits edits;
                if (group != 0 || parser == nullptr) {
                    return edits;
                }
                std::vector<std::vector<std::pair<std::string, const GIMIClassicParser::File*>>> byResource;
                for (const auto& entry : gameFiles(run, parser)) {
                    auto found = std::find_if(byResource.begin(), byResource.end(), [&entry](const auto& sharing) {
                        return sharing.front().first == entry.first; });
                    if (found == byResource.end()) {
                        byResource.push_back({entry});
                    } else {
                        found->push_back(entry);
                    }
                }
                for (const auto& sharing : byResource) {
                    const std::string& resource = sharing.front().first;
                    const GIMIClassicParser::File& file = *sharing.front().second;
                    FileDownloadCreate<>::File download;
                    download.keys = file.resourceKVPs;
                    download.file = file.fixedName();
                    download.url = file.url();
                    auto* create = run.keep(std::make_unique<FileDownloadCreate<>>(
                        GraphId(0, IniGraphModObjKeywords::Download, file.name),
                        std::unordered_map<std::string, FileDownloadCreate<>::File>{{resource, std::move(download)}},
                        TemplateFixer::resEditConfig()));
                    auto collect = std::make_unique<Collector>();
                    collect->resEdits = {{"download", create}};
                    for (const auto& [name, record] : sharing) {
                        const GraphId src(0, record->component, record->obj);
                        collect->srcRegs.emplace(src, record->reg);
                        collect->resPredicates[src] = [name = name](const std::string&, const std::string& val, const Collector::IterData&) {
                            return StringTools::strip(val) == name;
                        };
                    }
                    edits.borrowed.push_back(run.keep(std::move(collect)));
                }
                const auto* refs = parser->parseData().variables().find<IniFile::Resources>(GIMIClassicParser::AdoptedRefsVar);
                for (const auto& [name, keys] : refs == nullptr ? IniFile::Resources{} : *refs) {
                    TemplateFixer::Section* section = run.keep(TemplateFixer::makeSection(name, keys));
                    auto create = std::make_unique<GraphCreate<>>(GraphId(0, IniGraphModObjKeywords::Download, name), nullptr);
                    create->runConfig = TemplateFixer::sectionRunConfig();
                    create->sectionsOf = [section](std::size_t g) {
                        return g == 0 ? std::vector<TemplateFixer::Section*>{section} : std::vector<TemplateFixer::Section*>{};
                    };
                    edits.borrowed.push_back(run.keep(std::move(create)));
                }
                return edits;
            });
            return named(run, "declareDownloads", std::move(step));
        }

        std::vector<std::pair<std::string, std::optional<RegRemove<>::RemoveKeyCheck>>> removeKeysOf(
                const std::vector<F::RegRef>& regs) {
            std::vector<std::pair<std::string, std::optional<RegRemove<>::RemoveKeyCheck>>> keys;
            for (const F::RegRef& ref : regs) {
                if (!ref.check) {
                    keys.emplace_back(ref.reg, std::nullopt);
                    continue;
                }
                keys.emplace_back(ref.reg, RegRemove<>::RemoveKeyCheck(
                    [check = ref.check](long long, const std::string& val) { return check(val); }));
            }
            return keys;
        }

        std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>> remapRulesOf(const std::vector<F::RegRemapRule>& rules) {
            std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>> remaps;
            for (const F::RegRemapRule& rule : rules) {
                RemapList<std::string, std::string> targets;
                for (const F::RegRef& to : rule.to) {
                    if (!to.check) {
                        targets.push_back(to.reg);
                        continue;
                    }
                    targets.push_back(RemappedKeyData<std::string, std::string>(
                        to.reg, RemappedKeyData<std::string, std::string>::CheckPredicate(
                            [check = to.check](const std::string&, const std::string& val) { return check(val); })));
                }
                if (rule.keepIfNoneMatch) {
                    remaps.emplace_back(rule.from, RegRemap<>::KeyRemapValue(
                        KeyRemapData<std::string, std::string>(std::move(targets), true)));
                } else {
                    remaps.emplace_back(rule.from, RegRemap<>::KeyRemapValue(std::move(targets)));
                }
            }
            return remaps;
        }

        // one RegPartEdit per target object a source object's registers apply to, in the group of each claim
        template <typename Make>
        Step* perSourceStep(Run& run, const std::string& name, const F::Splits& splits,
                            const std::vector<std::string>& srcObjs, Make make) {
            const std::vector<Claim> claims = claimsOf(splits);
            std::vector<ObjGroupEdit::IniEdits> perGroup(groupCountOf(claims));
            for (std::size_t i = 0; i < srcObjs.size(); ++i) {
                for (const Claim& claim : claims) {
                    if (claim.src != srcObjs[i]) {
                        continue;
                    }
                    perGroup[claim.group].edits[objOf(claim.tgt)] = {run.keep(std::make_unique<RegPartEdit<>>(make(i)))};
                    perGroup[claim.group].trackKeys[objOf(claim.tgt)] = false;
                }
            }
            return perGroupStep(run, name, std::move(perGroup));
        }


        // ======================================================================== THE LIST
        F::Steps list(Run& run, const F::Table& table) {
            const F::Splits& splits = table.splits;
            const std::vector<Claim> claims = claimsOf(splits);
            const std::size_t groups = groupCountOf(claims);
            const std::vector<std::string> targets = F::targetsOf(splits);
            const bool split = moves(splits);
            auto* objFilter = run.keep(std::make_unique<ObjFilter>(run.ctx.modTypeHashes(), run.ctx.modTypeIndices(),
                                                                   ObjFilter::KeySet{IbHashKey}, run.ctx.version()));
            F::Steps steps;

            // declareDownloads: each game file the parser referenced, declared and fetched, then each linked .ini resource
            steps.push_back(declareDownloads(run, run.fixer.getParser()));

            // faceRows: what the mod writes for its face, each line with the `if` it sits under; faceMoves: its diffuse sits
            // where GI 6.x reads the face's light map (GIMIFixer::faceLightMapReg, ::faceMoves) -- a face already in the 6.x order
            // is not swapped
            {
                auto collect = std::make_unique<GraphCollect<>>();
                collect->keyMatches[GraphId(0, "", GIMISteps::FaceObj)] = [](const std::string&) { return true; };
                collect->into = "faceRows";
                collect->withConditions = true;
                steps.push_back(named(run, "faceRows", std::move(collect)));
                steps.push_back(named(run, "faceMoves", std::make_unique<GraphVarApply>(std::vector<std::string>{"faceRows"},
                    [faceReg = table.faceReg](const std::vector<const GraphEditVariables::Value*>& in) -> std::optional<GraphEditVariables::Value> {
                        const auto* rows = in.empty() || in[0] == nullptr ? nullptr : in[0]->as<std::vector<GraphCollectRow<>>>();
                        return GraphEditVariables::Value::of(rows != nullptr && GIMIFixer::faceMoves(*rows, objOf(GIMISteps::FaceObj), faceReg));
                    }, "faceMoves")));
            }

            // split: each source object's graph moved to its targets, renamed as it is copied. When a target is claimed
            // more than once, the shared objects go into every group too. A fix whose objects each stay themselves
            // moves nothing
            {
                ObjGroupRemap::RemapList remap;
                if (split) {
                    for (const auto& [src, tgts] : splits) {
                        std::vector<ObjGroupRemap::RemapTarget> to;
                        for (const std::string& tgt : tgts) {
                            to.emplace_back(GraphId(0, "", tgt));
                        }
                        remap.emplace_back(GraphId(0, "", src), std::move(to));
                    }
                    if (groups > 1) {
                        const ObjGroupRemap::RenameFunc keepName = [](const std::string& name) { return name; };
                        for (const std::string& obj : SharedObjs) {
                            remap.emplace_back(GraphId(0, "", obj), std::vector<ObjGroupRemap::RemapTarget>(groups,
                                ObjGroupRemap::RemapTarget(GraphId(0, "", obj), keepName)));
                        }
                    }
                }
                if (split) {
                    steps.push_back(named(run, "split", std::make_unique<ObjGroupRemap>(std::move(remap))));
                } else {
                    steps.push_back(everyGroupStep(run, "split", {}));
                }
            }

            // blendRemap: the blend buffer (vb1 of the section carrying a blend_vb hash) onto the target's vertex groups
            steps.push_back(named(run, "blendRemap", std::make_unique<EachGroup>(
                [&run, objFilter](std::size_t group, EachGroup::GraphGroups&) {
                    const GraphId blend(group, "", GIMISteps::BlendObj);
                    auto* replace = run.keep(std::make_unique<VGRemapBlendReplace<>>(
                        GraphId(group, "", "blendRemapBlend"), TemplateFixer::resEditConfig(), run.ctx.modType(),
                        run.ctx.version(), run.toVersion()));
                    auto collect = std::make_unique<Collector>();
                    collect->srcRegs = {{blend, IniKeywords::Vb1}};
                    collect->resEdits = {{IniKeywords::Blend, replace}};
                    collect->partPredicates = {{blend, objFilter->hashTypeParts(BlendHashKey)}};
                    collect->trackKeysIsGlobal = false;
                    collect->trackKeys = {{blend, true}};
                    collect->keysToTrack = {{blend, std::unordered_set<std::string>{IniKeywords::Hash}}};
                    EachGroup::GroupEdits edits;
                    edits.borrowed.push_back(run.keep(std::move(collect)));
                    return edits;
                })));

            // positionEdit: the position buffer (vb0 of position), each line edited
            steps.push_back(named(run, "positionEdit", std::make_unique<EachGroup>(
                [&run, filter = table.positionEdit](std::size_t group, EachGroup::GraphGroups&) {
                    EachGroup::GroupEdits edits;
                    if (!filter) {
                        return edits;
                    }
                    auto* replace = run.keep(std::make_unique<PositionEditReplace<>>(
                        GraphId(group, "", "positionRemapPosition"), TemplateFixer::resEditConfig(), filter));
                    auto collect = std::make_unique<Collector>();
                    collect->srcRegs = {{GraphId(group, "", GIMISteps::PositionObj), IniKeywords::Vb0}};
                    collect->resEdits = {{IniKeywords::Position, replace}};
                    edits.borrowed.push_back(run.keep(std::move(collect)));
                    return edits;
                })));

            // texEdit: each texture of the table edited -- in each group where its object came from its source object
            for (const F::TexEdit& edit : table.texEdits) {
                steps.push_back(named(run, "texEdit", std::make_unique<EachGroup>(
                    [&run, claims, edit](std::size_t group, EachGroup::GraphGroups&) {
                        EachGroup::GroupEdits edits;
                        if (!edit.srcObj.empty() && std::none_of(claims.begin(), claims.end(), [&](const Claim& claim) {
                                return claim.group == group && claim.tgt == edit.obj && claim.src == edit.srcObj; })) {
                            return edits;
                        }
                        const GraphId src(group, "", edit.obj);
                        auto* replace = run.keep(std::make_unique<TexReplace<>>(
                            GraphId(group, "", edit.obj + "RemapTex" + edit.name),
                            std::make_shared<TexEditor>(std::vector<TexEditor::Filter>{edit.filter}, edit.compress),
                            TemplateFixer::resEditConfig(), "resourceRemapTexEdit", edit.name));
                        replace->modObj = edit.srcObj.empty() ? edit.obj : edit.srcObj;

                        auto collect = std::make_unique<Collector>();
                        collect->srcRegs = {{src, edit.reg}};
                        collect->resEdits = {{edit.obj, replace}};
                        if (!edit.toReg.empty()) {
                            collect->bindToReg = edit.toReg;
                        }
                        if (edit.check) {
                            collect->resPredicates[src] = [check = edit.check](const std::string&, const std::string& val,
                                                                               const Collector::IterData&) { return check(val); };
                        }
                        edits.borrowed.push_back(run.keep(std::move(collect)));
                        return edits;
                    })));
            }

            // firstIndex: each target object's match_first_index, looked up forward in the source's index table -- only
            // in the window of the source object it came from
            {
                Indices* indices = run.ctx.modTypeIndices();
                std::vector<ObjGroupEdit::IniEdits> perGroup(groups);
                for (const Claim& claim : claims) {
                    const std::optional<std::string> index = indices == nullptr ? std::nullopt
                        : indices->get({run.toModName, "", claim.tgt}, run.toVersion(), false);
                    if (!index.has_value()) {
                        continue;
                    }
                    auto* edit = run.keep(std::make_unique<RegNewVals<>>(std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>>{
                        {IniKeywords::MatchFirstIndex, RegNewVals<>::NewValSpec(RegNewVals<>::NewVal(*index))}}));
                    ObjGroupEdit::IniEdits& edits = perGroup[claim.group];
                    edits.edits[objOf(claim.tgt)] = {run.keep(std::make_unique<RegPartEdit<>>(edit))};
                    edits.keyFilters[objOf(claim.tgt)] = {objFilter->filter(objOf(claim.src))};
                    edits.keysToTrack[objOf(claim.tgt)] = objFilter->keysToTrack();
                    edits.trackKeys[objOf(claim.tgt)] = true;
                }
                steps.push_back(perGroupStep(run, "firstIndex", std::move(perGroup)));
            }

            // removeRegs: the registers each target object loses
            {
                ObjGroupEdit::IniEdits edits;
                for (const auto& [obj, regs] : table.removeRegs) {
                    auto* edit = run.keep(std::make_unique<RegRemove<>>(removeKeysOf(regs)));
                    edits.edits[objOf(obj)] = {run.keep(std::make_unique<RegPartEdit<>>(edit))};
                    edits.trackKeys[objOf(obj)] = false;
                }
                steps.push_back(everyGroupStep(run, "removeRegs", std::move(edits)));
            }

            // reflectionKeys: GIMI's old reflection keys (GIMIFixer::reflectionKeys), which name the source's objects, on
            // each drawn object
            {
                std::vector<std::pair<std::string, std::optional<RegRemove<>::RemoveKeyCheck>>> keys;
                for (const std::string& key : GIMIFixer::reflectionKeys()) {
                    keys.emplace_back(key, std::nullopt);
                }
                PartEdit* part = run.keep(std::make_unique<RegPartEdit<>>(run.keep(std::make_unique<RegRemove<>>(std::move(keys)))));
                ObjGroupEdit::IniEdits edits;
                for (const std::string& obj : targets) {
                    edits.edits[objOf(obj)] = {part};
                    edits.trackKeys[objOf(obj)] = false;
                }
                steps.push_back(everyGroupStep(run, "reflectionKeys", std::move(edits)));
            }

            // srcRemoveRegs: the registers each target loses, by the source object it came from
            {
                std::vector<std::string> srcObjs;
                for (const auto& entry : table.srcRemoveRegs) {
                    srcObjs.push_back(entry.first);
                }
                steps.push_back(perSourceStep(run, "srcRemoveRegs", splits, srcObjs, [&run, &table](std::size_t i) {
                    return run.keep(std::make_unique<RegRemove<>>(removeKeysOf(table.srcRemoveRegs[i].second)));
                }));
            }

            // removeFixCalls: the mod's own run = calls of ORFix / NNFix, and of the table's paths, on each drawn object
            {
                auto* edit = run.keep(RegRemove<>::of(IniKeywords::Run, RegRemove<>::RemoveKeyCheck(
                    [paths = table.removeFixCallPaths](long long, const std::string& value) {
                        return GIMIFixer::isFixLibraryCall(value)
                            || std::find(paths.begin(), paths.end(), value) != paths.end();
                    })));
                PartEdit* part = run.keep(std::make_unique<RegPartEdit<>>(edit));
                ObjGroupEdit::IniEdits edits;
                for (const std::string& obj : targets) {
                    edits.edits[objOf(obj)] = {part};
                    edits.trackKeys[objOf(obj)] = false;
                }
                steps.push_back(everyGroupStep(run, "removeFixCalls", std::move(edits)));
            }

            // remapRegs: each target object's registers renamed together in one pass
            {
                ObjGroupEdit::IniEdits edits;
                for (const auto& [obj, rules] : table.remapRegs) {
                    auto* edit = run.keep(std::make_unique<RegRemap<>>(remapRulesOf(rules)));
                    edits.edits[objOf(obj)] = {run.keep(std::make_unique<RegPartEdit<>>(edit))};
                    edits.trackKeys[objOf(obj)] = false;
                }
                steps.push_back(everyGroupStep(run, "remapRegs", std::move(edits)));
            }

            // srcRemapRegs: each target's registers renamed, by the source object it came from
            {
                std::vector<std::string> srcObjs;
                for (const auto& entry : table.srcRemapRegs) {
                    srcObjs.push_back(entry.first);
                }
                steps.push_back(perSourceStep(run, "srcRemapRegs", splits, srcObjs, [&run, &table](std::size_t i) {
                    return run.keep(std::make_unique<RegRemap<>>(remapRulesOf(table.srcRemapRegs[i].second)));
                }));
            }

            // rename: every copied section its remap name -- the drawn objects (when the split did not rename them as it
            // moved them), the face, other and each texture override by getRemapFixName, the buffers by their own
            {
                const auto renamer = [&run](std::function<std::string(const std::string&, const std::string&)> name) {
                    auto* edit = run.keep(std::make_unique<GraphRename<>>(
                        [name = std::move(name), toModName = run.toModName](const std::string& old) { return name(old, toModName); }));
                    return run.keep(std::make_unique<GraphPartEdit<>>(edit));
                };
                PartEdit* fixName = renamer(&IniNamingTools::getRemapFixName);

                ObjGroupEdit::IniEdits edits;
                for (const std::string& obj : split ? std::vector<std::string>{} : targets) {
                    edits.edits[objOf(obj)] = {fixName};
                }
                edits.edits[objOf(GIMISteps::IbObj)] = {renamer(&IniNamingTools::getRemapIbName)};
                edits.edits[objOf(GIMISteps::BlendObj)] = {renamer(&IniNamingTools::getRemapBlendName)};
                edits.edits[objOf(GIMISteps::PositionObj)] = {renamer(&IniNamingTools::getRemapPositionName)};
                edits.edits[objOf(GIMISteps::TexcoordObj)] = {renamer(&IniNamingTools::getRemapTexcoordName)};
                edits.edits[objOf(GIMISteps::OtherObj)] = {fixName};
                edits.edits[objOf(GIMISteps::FaceObj)] = {fixName};
                for (const std::string& obj : textureObjsOf(run)) {
                    edits.edits[objOf(obj)] = {fixName};
                }
                for (const auto& entry : edits.edits) {
                    edits.trackKeys[entry.first] = false;
                }
                steps.push_back(everyGroupStep(run, "rename", std::move(edits)));
            }

            // moveDrawIndexed: the shared drawindexed off the ib sections, drawindexed = auto on each drawn object (a
            // part with handling = skip left alone)
            {
                auto* fill = run.keep(std::make_unique<RegFillMissing<>>(
                    IniKeywords::DrawIndexed, RegFillMissing<>::makeFillMissing(IniKeywords::DrawIndexed, "auto"),
                    RegFillMissingMode::FillMissing, false, false, std::nullopt, false, false,
                    std::make_pair(IniKeywords::Handling, IniKeywords::Skip)));
                PartEdit* fillPart = run.keep(std::make_unique<GraphPartEdit<>>(fill));
                auto* remove = run.keep(RegRemove<>::of(IniKeywords::DrawIndexed));

                ObjGroupEdit::IniEdits edits;
                for (const std::string& obj : targets) {
                    edits.edits[objOf(obj)] = {fillPart};
                    edits.trackKeys[objOf(obj)] = false;
                }
                edits.edits[objOf(GIMISteps::IbObj)] = {run.keep(std::make_unique<RegPartEdit<>>(remove))};
                edits.trackKeys[objOf(GIMISteps::IbObj)] = false;
                steps.push_back(everyGroupStep(run, "moveDrawIndexed", std::move(edits)));
            }

            // fixCalls: each drawn object's fix library calls. ORFix / NNFix once on each path before its draw; a TexFx
            // call where the mod binds ps-t69 / ps-t70
            {
                ObjGroupEdit::IniEdits edits;
                for (const std::string& obj : targets) {
                    std::vector<std::string> paths = {IniKeywords::NNFixPath};
                    for (const auto& [named, namedPaths] : table.fixCalls) {
                        if (named == obj) {
                            paths = namedPaths;
                        }
                    }

                    std::vector<PartEdit*> parts;
                    for (const std::string& path : paths) {
                        if (TexFxLayout::isCall(path)) {
                            auto* add = run.keep(std::make_unique<RegSurroundedAdd<>>(
                                RegSurroundedAdd<>::Additions{{IniKeywords::Run, path}}, RegSurroundedAdd<>::RegMap{},
                                RegSurroundedAdd<>::RegMap{}, false,
                                RegSurroundedAdd<>::RegMap{{IniKeywords::PsT69, {}}, {IniKeywords::PsT70, {}}}));
                            parts.push_back(run.keep(std::make_unique<GraphPartEdit<>>(add)));
                            continue;
                        }
                        auto* add = run.keep(std::make_unique<RegDelimitedAdd<>>(
                            RegDelimitedAdd<>::Additions{{IniKeywords::Run, path}},
                            RegDelimitedAdd<>::RegMap{{IniKeywords::DrawIndexed, {}}},
                            /*pathEndOnlyWhenUndelimited*/ false, RegDelimitedAddMode::PerPath));
                        parts.push_back(run.keep(std::make_unique<GraphPartEdit<>>(add)));
                    }
                    if (parts.empty()) {
                        continue;
                    }
                    edits.edits[objOf(obj)] = std::move(parts);
                    edits.trackKeys[objOf(obj)] = false;
                }
                steps.push_back(everyGroupStep(run, "fixCalls", std::move(edits)));
            }

            // remapHashes: every hash the target's -- on a drawn or shared object a hash with no target becomes
            // HashNotFound; the face and each texture override keep one
            {
                const auto hashes = [&run](std::optional<std::string> notFound) {
                    auto* edit = run.keep(std::make_unique<RegAssetRemap<>>(
                        std::vector<std::pair<std::string, RegAssetRemap<>::AssetSpec>>{
                            {IniKeywords::Hash, RegAssetRemap<>::AssetSpec(run.ctx.modTypeHashes(), std::move(notFound))}},
                        run.toModName, run.fromModName(), run.ctx.version(), run.toVersion()));
                    return run.keep(std::make_unique<RegPartEdit<>>(edit));
                };
                PartEdit* remap = hashes(IniKeywords::HashNotFound);

                ObjGroupEdit::IniEdits edits;
                for (const std::string& obj : targets) {
                    edits.edits[objOf(obj)] = {remap};
                }
                for (const std::string& obj : GIMISteps::SharedObjs) {
                    if (obj == GIMISteps::FaceObj) {
                        continue;
                    }
                    edits.edits[objOf(obj)] = {remap};
                }
                PartEdit* keepUnmatched = hashes(std::nullopt);
                edits.edits[objOf(GIMISteps::FaceObj)] = {keepUnmatched};
                for (const std::string& obj : textureObjsOf(run)) {
                    edits.edits[objOf(obj)] = {keepUnmatched};
                }
                for (const auto& entry : edits.edits) {
                    edits.trackKeys[entry.first] = false;
                }
                steps.push_back(everyGroupStep(run, "remapHashes", std::move(edits)));
            }

            // newVals: registers forced onto each target object's parts
            {
                ObjGroupEdit::IniEdits edits;
                for (const auto& [obj, vals] : table.newVals) {
                    std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>> specs;
                    for (const auto& [reg, val] : vals) {
                        specs.emplace_back(reg, RegNewVals<>::NewValSpec(RegNewVals<>::NewVal(val)));
                    }
                    auto* edit = run.keep(std::make_unique<RegNewVals<>>(std::move(specs)));
                    edits.edits[objOf(obj)] = {run.keep(std::make_unique<RegPartEdit<>>(edit))};
                    edits.trackKeys[objOf(obj)] = false;
                }
                steps.push_back(everyGroupStep(run, "newVals", std::move(edits)));
            }

            // faceSwap: GI 6.x reads the face's diffuse at faceReg and its light map at GIMIFixer::faceLightMapReg --
            // where `faceMoves` says the mod's face is in the older order
            {
                auto* edit = run.keep(faceSwap(table.faceReg));
                ObjGroupEdit::IniEdits edits;
                edits.edits[objOf(GIMISteps::FaceObj)] = {run.keep(std::make_unique<RegPartEdit<>>(edit))};
                edits.trackKeys[objOf(GIMISteps::FaceObj)] = false;
                Step* swap = everyGroupStep(run, "faceSwap", std::move(edits));
                swap->onlyWhen = "faceMoves";
                steps.push_back(swap);
            }

            // texAdd: each texture of the table made and bound -- in each group
            for (const F::TexAdd& add : table.texAdds) {
                steps.push_back(named(run, "texAdd", std::make_unique<EachGroup>(
                    [&run, add](std::size_t group, EachGroup::GraphGroups&) {
                        auto* create = run.keep(std::make_unique<TexCreate<>>(
                            GraphId(group, "", add.obj + "RemapTexAdd"), add.name, std::make_shared<TexCreator>(add.creator),
                            TemplateFixer::resEditConfig()));
                        auto collect = std::make_unique<Collector>();
                        collect->srcRegs = {{GraphId(group, "", add.obj), add.reg}};
                        collect->resEdits = {{add.obj, create}};
                        EachGroup::GroupEdits edits;
                        edits.borrowed.push_back(run.keep(std::move(collect)));
                        return edits;
                    })));
            }
            return steps;
        }


        // ======================================================================== A SKIN OF SEVERAL COMPONENTS

        // The list of a skin of several components onto the target's one mesh: every step a skin's pair may need, each
        // switched by the table -- the skin lists of Tools/Misc/Prototypes (yelanList.py ...) each carry the steps their own
        // pair needs, under the same names and in this order. Its decisions are GraphVarApply steps filed in the parse data (TemplateFixer files a step's result
        // there, as MigotoFixer does) beside the parser's -- GIMIClassicParser's targetNormalMap, normalLayout, byName,
        // fetched, gameDraw, downloadsOn and linkedBuffers -- and its edits are built once, each gated on a decision
        using P = GIMIClassicParser;
        using ObjSet = std::set<ModObj>;
        using KeySet = std::set<std::pair<std::string, std::string>>;
        using GroupObjSet = std::set<std::tuple<long long, std::string, std::string>>;
        using CollectedRow = GraphCollectRow<>;
        using Value = GraphEditVariables::Value;
        const std::string FixRows = "fixRows";

        template <typename T>
        const T& ref(const std::vector<const Value*>& inputs, std::size_t i) {
            static const T none{};
            const T* found = (i < inputs.size() && inputs[i] != nullptr) ? inputs[i]->template as<T>() : nullptr;
            return found == nullptr ? none : *found;
        }


        // a table row the list cannot do without: refused, never guessed
        template <typename T>
        T need(std::optional<T> value, const std::string& what) {
            if (!value.has_value()) {
                throw std::runtime_error("no " + what + " in the asset tables");
            }
            return std::move(*value);
        }

        F::Steps componentList(Run& run, const F::Table& table) {
            using GroupCollector = ResGroupCollect<>;
            using Remap = GraphGroupRemap<>;
            BaseIniParser<>* parser = run.fixer.getParser();
            IniFile* iniFile = run.ctx.getIniFile();
            Z3Context* z3 = iniFile == nullptr ? nullptr : iniFile->getZ3Ctx();
            const std::string source = run.fromModName(), toModName = run.toModName;
            const std::optional<Version> fromVersion = run.ctx.version(), toVersion = run.toVersion();
            const auto* parsed = parser == nullptr ? nullptr : &parser->parseData().variables();
            const auto var = [parsed](const std::string& name) { return parsed == nullptr ? nullptr : parsed->value(name); };
            const auto isFixCall = [](const std::string& value) { return GIMIFixer::isFixLibraryCall(value); };

            // the target's layout and fix library, as the parser has it
            const bool targetNormal = var(P::TargetNormalMapVar) != nullptr && var(P::TargetNormalMapVar)->as<bool>() != nullptr
                && *var(P::TargetNormalMapVar)->as<bool>();
            const std::string fixCall = targetNormal ? IniKeywords::ORFixPath : IniKeywords::NNFixPath;

            // her slots and which of the target's objects each is drawn through, and which .ini each lands in: an object's
            // first slot the mod's own (0), each later one a copy (1, ...)
            const F::Component& first = table.components.front();
            std::vector<ModObj> slotObjs, textures;
            std::map<ModObj, std::string> slotTargets;
            std::map<ModObj, long long> groupOf;
            std::vector<std::pair<ModObj, ModObj>> claims;     // each slot onto its target object, in order (Remap::copies)
            std::vector<std::string> targetObjs;
            std::set<long long> filesOut;
            std::vector<ModObj> allSlots;                 // every slot, the split ones (Slot::splitFrom) too
            std::map<ModObj, ModObj> sourceOf;            // the slot a slot's sections come from: a split slot's, its splitFrom
            for (const F::Component& c : table.components) {
                for (const F::Slot& slot : c.slots) {
                    const ModObj obj(c.name, slot.name);
                    if (slot.splitFrom.empty()) {
                        slotObjs.push_back(obj);
                    }
                    allSlots.push_back(obj);
                    sourceOf[obj] = slot.splitFrom.empty() ? obj : ModObj(c.name, slot.splitFrom);
                    slotTargets[obj] = slot.target;
                    claims.emplace_back(obj, ModObj("", slot.target));
                    if (std::find(targetObjs.begin(), targetObjs.end(), slot.target) == targetObjs.end()) {
                        targetObjs.push_back(slot.target);
                    }
                }
            }
            for (const auto& [from, targets] : Remap::copies(claims)) {
                groupOf[from.modObj] = static_cast<long long>(targets.front().id.iniIndex);
                filesOut.insert(groupOf[from.modObj]);
            }
            std::vector<ModObj> objs;
            if (const auto* gimi = dynamic_cast<const MigotoParser<>*>(parser)) {
                objs = gimi->modObjs();
            }
            std::set<std::string> componentNames;
            for (const F::Component& c : table.components) {
                componentNames.insert(c.name);
            }
            for (const ModObj& obj : objs) {
                if (componentNames.count(obj.first) != 0 && StringTools::startsWith(obj.second, "tex_")) {
                    textures.push_back(obj);
                }
            }
            const std::vector<std::string> Kinds = {GIMISteps::IbObj, GIMISteps::BlendObj, GIMISteps::PositionObj, GIMISteps::TexcoordObj,
                                                     GIMISteps::OtherObj};
            const std::vector<std::string> DrawKinds = {GIMISteps::IbObj, GIMISteps::OtherObj};
            const std::vector<std::string>& TexRegs = TexRegLayout::registers();
            const ModObj Face("", GIMISteps::FaceObj);
            std::vector<ModObj> sides;                  // her side meshes: unskinned draws of no mod object, by their hash types
            for (const std::string& kind : table.sideMeshes) {
                sides.emplace_back("", kind);
            }
            const auto graph = [](const ModObj& obj, long long group = 0) { return GraphId(group, obj.first, obj.second); };

            // the list's kinds of step
            F::Steps steps;
            const auto decide = [&run](const std::string& into, std::vector<std::string> inputs,
                                       std::function<std::optional<Value>(const std::vector<const Value*>&)> rule) -> Step* {
                return named(run, into, std::make_unique<GraphVarApply>(std::move(inputs), std::move(rule), into));
            };
            const auto gate = [](Step* step, const std::string& onlyWhen, std::optional<ModObj> key = std::nullopt) {
                step->onlyWhen = onlyWhen;
                step->onlyWhenKey = std::move(key);
                return step;
            };
            const auto reg = [&run](auto edit) -> PartEdit* {
                return run.keep(std::make_unique<RegPartEdit<>>(run.keep(std::move(edit))));
            };
            const auto graphPart = [&run](auto edit) -> PartEdit* {
                return run.keep(std::make_unique<GraphPartEdit<>>(run.keep(std::move(edit))));
            };
            // a slot's edits; with a decision's name, only on the objects that decision picked
            const auto edits = [&run](const std::string& name, std::map<ModObj, std::vector<PartEdit*>> perObj,
                                      const std::string& onlyObjsIn = "", bool everyGroup = false) -> Step* {
                ObjGroupEdit::IniEdits ini;
                for (auto& [obj, list] : perObj) {
                    ini.edits[obj] = std::move(list);
                }
                auto step = std::make_unique<ObjGroupEdit>(std::vector<ObjGroupEdit::IniEdits>{std::move(ini)});
                step->onlyObjsIn = onlyObjsIn;
                step->everyGroup = everyGroup;
                return named(run, name, std::move(step));
            };
            const auto remapStep = [&run](const std::string& name, Remap::RemapList remap) -> Step* {
                return named(run, name, std::make_unique<Remap>(std::move(remap)));
            };
            const Remap::RenameFunc keepName = [](const std::string& name) { return name; };

            // fixRows: what the mod writes for each object, each line with the `if` it sits under
            {
                auto collect = std::make_unique<GraphCollect<>>();
                for (const ModObj& obj : objs) {
                    collect->keyMatches[graph(obj)] = [](const std::string&) { return true; };
                }
                collect->into = FixRows;
                collect->withConditions = true;
                steps.push_back(named(run, FixRows, std::move(collect)));
            }

            // THE DECISIONS, each off the slots' own sections (through `run =`), each a set of slots -- with the parser's
            // `normalLayout` and `byName`:
            //   otherLayout: read in the layout other than the target's; shifts: of those, the ones moved by position (their
            //     names cannot be believed)
            steps.push_back(decide("otherLayout", {P::NormalLayoutVar}, [slotObjs, targetNormal](const auto& in) {
                const ObjSet& normal = ref<ObjSet>(in, 0);
                if (!targetNormal) {
                    return Value::of(normal);
                }
                ObjSet other;
                for (const ModObj& slot : slotObjs) {
                    if (normal.count(slot) == 0) {
                        other.insert(slot);
                    }
                }
                return Value::of(std::move(other));
            }));
            steps.push_back(decide("shifts", {"otherLayout", P::ByNameVar}, [](const auto& in) {
                ObjSet shifts;
                for (const ModObj& slot : ref<ObjSet>(in, 0)) {
                    if (ref<ObjSet>(in, 1).count(slot) == 0) {
                        shifts.insert(slot);
                    }
                }
                return Value::of(std::move(shifts));
            }));
            //   keepsOwnFixAt: per .ini, the target object of each slot already in the target's normal-map layout that calls a
            //     fix library itself, which keeps its call; addsFixAt: every other
            steps.push_back(decide("keepsOwnFixAt", {P::NormalLayoutVar, FixRows}, [targetNormal, groupOf, slotTargets, isFixCall](const auto& in) {
                GroupObjSet keeps;
                for (const ModObj& slot : ref<ObjSet>(in, 0)) {
                    const std::vector<const CollectedRow*> runs = GraphCollect<>::rowsOf(ref<std::vector<CollectedRow>>(in, 1), slot, IniKeywords::Run);
                    if (targetNormal && std::any_of(runs.begin(), runs.end(), [&](const CollectedRow* r) { return isFixCall(r->value); })) {
                        keeps.emplace(groupOf.at(slot), "", slotTargets.at(slot));
                    }
                }
                return Value::of(std::move(keeps));
            }));
            steps.push_back(decide("addsFixAt", {"keepsOwnFixAt"}, [groupOf, slotTargets](const auto& in) {
                GroupObjSet adds;
                for (const auto& [slot, obj] : slotTargets) {
                    const auto at = std::make_tuple(groupOf.at(slot), std::string(), obj);
                    if (ref<GroupObjSet>(in, 0).count(at) == 0) {
                        adds.insert(at);
                    }
                }
                return Value::of(std::move(adds));
            }));
            //   carriesNothing: no slot of hers is drawn here, her face is not recoloured here and her position is not watched
            //   here (no slot, face, side mesh or first component's position section matches a hash) -- a sibling recolouring her
            //   slot textures, which the parser binds on the slots of the file that draws them. A face recolour or side mesh hide
            //   is carried wherever it sits (an override by hash, onto the target's hash), and so is a watcher of her position (a
            //   glider shown while `$active` is set): on the target her position hash never fires
            steps.push_back(decide("carriesNothing", {FixRows}, [slotObjs, Face, sides, firstPosition = ModObj(first.name, GIMISteps::PositionObj)](const auto& in) {
                std::vector<ModObj> carried = slotObjs;
                carried.push_back(Face);
                carried.push_back(firstPosition);
                carried.insert(carried.end(), sides.begin(), sides.end());
                return Value::of(std::none_of(carried.begin(), carried.end(), [&](const ModObj& obj) {
                    return !GraphCollect<>::rowsOf(ref<std::vector<CollectedRow>>(in, 0), obj, IniKeywords::Hash).empty(); }));
            }));
            //   downloads: the game files the parser fetched, by name
            steps.push_back(decide("downloads", {P::FetchedVar}, [](const auto& in) {
                KeySet downloads;
                for (const auto& [row, name] : ref<KeySet>(in, 0)) {
                    downloads.emplace(IniGraphModObjKeywords::Download, name);
                }
                return Value::of(std::move(downloads));
            }));
            //   noBuffers: the slots with nothing to draw -- downloads off, no linked .ini binding her buffers, and the slot's
            //   component binds none here: drawn, its own index buffer would index the game's vertices (shards). With none of
            //   her first component's, every slot: nothing to merge onto, and the first component's slots would draw her
            //   textures on the target's own mesh
            steps.push_back(decide("noBuffers", {IniParseRows::Objs, P::DownloadsOnVar, P::LinkedBuffersVar}, [table, slotObjs](const auto& in) {
                ObjSet none;
                if (ref<bool>(in, 1) || ref<bool>(in, 2)) {
                    return Value::of(std::move(none));
                }
                const auto has = [&](const F::Component& c) { return !GraphCollect<>::rowsOf(ref<std::vector<CollectedRow>>(in, 0), ModObj(c.name, GIMISteps::PositionObj)).empty(); };
                if (!has(table.components.front())) {
                    return Value::of(ObjSet(slotObjs.begin(), slotObjs.end()));
                }
                for (const F::Component& c : table.components) {
                    for (const F::Slot& slot : c.slots) {
                        if (!has(c) && slot.splitFrom.empty()) {
                            none.emplace(c.name, slot.name);
                        }
                    }
                }
                return Value::of(std::move(none));
            }));
            //   drawsNothing: every slot has nothing to draw (`noBuffers`): her game's draw is then left to the game, never skipped
            steps.push_back(decide("drawsNothing", {"noBuffers"}, [slotObjs](const auto& in) {
                const ObjSet& none = ref<ObjSet>(in, 0);
                return Value::of(std::all_of(slotObjs.begin(), slotObjs.end(), [&](const ModObj& slot) { return none.count(slot) != 0; }));
            }));
            //   faceMoves: her face's diffuse sits where the target reads the face's light map (GIMIFixer::faceLightMapReg) -- the binding there
            //   names a diffuse, or the face binds nothing on faceReg (a pre-6.x face of one texture). A 6.x face, its light
            //   map on ps-t0 and its diffuse on faceReg, stays; and a face not carried (faceReg empty) never moves
            const std::string faceReg = table.faceReg;
            steps.push_back(decide("faceMoves", {FixRows}, [Face, faceReg](const auto& in) {
                return Value::of(GIMIFixer::faceMoves(ref<std::vector<CollectedRow>>(in, 0), Face, faceReg));
            }));
            //   watchers: the lines setting the mod's own variables (`$active = 1`, ...) in her later components' position
            //     sections, as a template -- their sections go, so the first component's position section, written into every
            //     file, sets them (each line once: none the first component's section already has)
            steps.push_back(decide("watchers", {FixRows}, [table, z3](const auto& in) -> std::optional<Value> {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 0);
                const auto setters = [&](const F::Component& c) {
                    std::vector<CollectedRow> found;
                    for (const CollectedRow* r : GraphCollect<>::rowsOf(rows, ModObj(c.name, GIMISteps::PositionObj))) {
                        if (StringTools::startsWith(std::string(StringTools::strip(r->key)), "$")) {
                            found.push_back(*r);
                        }
                    }
                    return found;
                };
                std::vector<CollectedRow> later;
                for (std::size_t i = 1; i < table.components.size(); ++i) {
                    const std::vector<CollectedRow> set = setters(table.components[i]);
                    later.insert(later.end(), set.begin(), set.end());
                }
                const std::vector<CollectedRow> found = GraphCollect<>::distinctRows(later, setters(table.components.front()));
                if (found.empty() || z3 == nullptr) {
                    return std::nullopt;
                }
                return Value::of(std::move(*GraphCollect<>::templateOf(found, *z3)));
            }));
            //   faceStays: the mod's own face section already does on the target what a copy would -- her face hash is the
            //     target's (one face mesh, one texture, on both) and its diffuse does not move (`faceMoves`): a copy would be a
            //     second override of one hash, which 3DMigoto reports as a mod conflict. And a face not carried (faceReg empty)
            //     stays as the mod wrote it
            {
                // her game's hash table, which holds the target's rows too (the hash remap reads both off it)
                Hashes* hashes = run.ctx.modTypeHashes();
                const std::string faceKey = "tex_face_diffuse";
                const std::optional<std::string> skinFace = hashes == nullptr ? std::nullopt
                    : hashes->get({first.modTypeName, faceKey}, fromVersion, false);
                const bool sameFace = skinFace.has_value() && skinFace == hashes->get({toModName, faceKey}, toVersion, false);
                steps.push_back(decide("faceStays", {"faceMoves"}, [sameFace, carried = !faceReg.empty()](const auto& in) {
                    return Value::of(!carried || (sameFace && !ref<bool>(in, 0)));
                }));
            }
            std::vector<ModObj> drawObjs;
            for (const std::string& kind : DrawKinds) {
                drawObjs.emplace_back(first.name, kind);
            }
            //   skipsGameFace: the mod hides the game's face (`handling = skip` on its face section) -- a component moved only with
            //     the game's face (Component::offset) stays
            steps.push_back(decide("skipsGameFace", {FixRows}, [Face](const auto& in) {
                return Value::of(!GraphCollect<>::rowsOf(ref<std::vector<CollectedRow>>(in, 0), Face, IniKeywords::Handling,
                                                         IniKeywords::Skip).empty());
            }));
            //   texFxGuards: the target objects no slot lands on (her objects with an index row of the target's), where the mod
            //     calls TexFx and carries anything: that object's own outline draw would serve a TexFx request the mod's last
            //     draw left pending, by drawing its whole ib over the merged buffers
            std::vector<std::string> unlanded;
            if (Indices* indices = run.ctx.modTypeIndices(); indices != nullptr) {
                for (const auto& [key, obj] : Data::getIndexKeyToModObj().at(IbHashKey)) {
                    if (std::find(targetObjs.begin(), targetObjs.end(), obj.second) == targetObjs.end()
                            && indices->get({toModName, "", obj.second}, toVersion, false).has_value()) {
                        unlanded.push_back(obj.second);
                    }
                }
            }
            steps.push_back(decide("texFxGuards", {"carriesNothing"}, [guarded = unlanded, iniFile](const auto& in) {
                ObjSet objs;
                if (iniFile != nullptr && TexFxLayout::calledIn(*iniFile) && !ref<bool>(in, 0)) {
                    for (const std::string& obj : guarded) {
                        objs.insert(objOf(obj));
                    }
                }
                return Value::of(std::move(objs));
            }));

            // 1. each game file the parser referenced, declared and fetched once over every object naming it (one edit per game
            //    file, run when `downloads` has it), then each resource an adopted section binds (the parser's `adoptedRefs`).
            //    With downloads off nothing is downloaded, so nothing is declared
            const P::Files* files = parsed == nullptr ? nullptr : parsed->find<P::Files>(P::FilesVar);
            if (iniFile != nullptr && iniFile->downloadMode != DownloadMode::Disabled && files != nullptr) {
                std::vector<std::string> names;
                for (const P::File& f : *files) {
                    if (std::find(names.begin(), names.end(), f.name) == names.end()) {
                        names.push_back(f.name);
                    }
                }
                for (const std::string& name : names) {
                    std::vector<const P::File*> rows;
                    for (const P::File& f : *files) {
                        if (f.name == name) {
                            rows.push_back(&f);
                        }
                    }
                    const P::File& f = *rows.front();
                    const std::string resource = f.reference(source);
                    FileDownloadCreate<>::File download;
                    download.keys = f.resourceKVPs;
                    download.file = f.fixedName();
                    download.url = f.url();
                    auto* create = run.keep(std::make_unique<FileDownloadCreate<>>(
                        GraphId(0, IniGraphModObjKeywords::Download, name),
                        std::unordered_map<std::string, FileDownloadCreate<>::File>{{resource, std::move(download)}},
                        TemplateFixer::resEditConfig()));
                    auto collect = std::make_unique<Collector>();
                    collect->resEdits = {{"download", create}};
                    for (const P::File* g : rows) {
                        const GraphId src(0, g->component, g->obj);
                        if (collect->srcRegs.find(src) == collect->srcRegs.end()) {
                            collect->srcRegs.emplace(src, g->reg);
                        } else if (collect->srcRegs.at(src) != g->reg) {
                            collect->extraSrcRegs[src].push_back(g->reg);
                        }
                        collect->resPredicates[src] = [resource](const std::string&, const std::string& val, const Collector::IterData&) {
                            return StringTools::strip(val) == resource;
                        };
                    }
                    steps.push_back(gate(named(run, "declare", std::move(collect)), "downloads",
                                         ModObj(IniGraphModObjKeywords::Download, name)));
                }
            }
            {
                auto create = std::make_unique<GraphCreate<>>(GraphId(0, IniGraphModObjKeywords::Download, "adoptedRefs"), nullptr);
                create->z3 = z3;
                create->plainSections = [parser]() {
                    const auto* refs = parser == nullptr ? nullptr : parser->parseData().variables().find<IniFile::Resources>(P::AdoptedRefsVar);
                    return refs == nullptr ? GraphCreate<>::PlainSections{} : *refs;
                };
                steps.push_back(named(run, "declareRefs", std::move(create)));
            }

            // then a file carrying none of her slots or her face writes nothing -- the declarations above with the rest
            steps.push_back(gate(named(run, "writeNothing", std::make_unique<GraphGroupRemove<>>()), "carriesNothing"));

            // 2. every slot onto the target's layout: by NAME where its names can be believed (each bound resource names one
            //    role, no two the same), else by position (`shifts`) -- onto a plain target a normal-map slot loses its normal
            //    map and shifts down, onto a normal-map target a plain slot shifts up -- and a slot read in the other layout
            //    calls TexFx's variants for the target's
            {
                using RemapTo = RemapList<std::string, std::string>;
                const TexRegLayout::Roles roles = TexRegLayout::fixLibraryRoles(targetNormal);
                // the other layout moved by position (TexRegLayout::shift): onto a normal-map target, the plain layout with
                // its normal map where the parser binds one (TexRegLayout::plainFree) -- a rotation
                TexRegLayout::Roles otherRoles = TexRegLayout::fixLibraryRoles(!targetNormal);
                if (targetNormal) {
                    otherRoles.normalMap = TexRegLayout::plainFree();
                }
                const TexRegLayout::Shift moved = TexRegLayout::shift(otherRoles, roles);
                std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>> moves;
                for (const auto& [from, to] : moved.moves) {
                    moves.emplace_back(from, RegRemap<>::KeyRemapValue(RemapTo{to}));
                }
                std::map<ModObj, std::vector<PartEdit*>> byName, shift, texFx;
                for (const ModObj& slot : slotObjs) {
                    if (!targetNormal) {
                        byName[slot].push_back(reg(std::make_unique<RegRemove<>>(TexRegLayout::removeNormalMap(TexRegs))));
                    }
                    byName[slot].push_back(reg(std::make_unique<RegRemap<>>(TexRegLayout::byName(roles, TexRegs))));
                    for (const std::string& removed : moved.removed) {
                        shift[slot].push_back(reg(RegRemove<>::of(removed)));
                    }
                    shift[slot].push_back(reg(std::make_unique<RegRemap<>>(moves)));
                    for (auto& edit : TexFxLayout::switches(targetNormal)) {
                        texFx[slot].push_back(reg(std::move(edit)));
                    }
                }
                steps.push_back(edits("byName", std::move(byName), P::ByNameVar));
                steps.push_back(edits("shift", std::move(shift), "shifts"));
                steps.push_back(edits("texFxLayout", std::move(texFx), "otherLayout"));
            }

            // 2a. each split slot (Slot::splitFrom): a copy of the slot it comes from (its sections renamed after it), and that
            //     slot's index buffer split between the two by one of its textures (IbSplitGroupResource): the triangles whose
            //     texel of the role is in the ranges go to the split slot, the rest stay -- each state's index buffer against
            //     that state's texcoord and texture, one collect a half. Each half keeps every triangle in its place (the
            //     other half's degenerate), so the mod's draws hold for both. After step 2, so the role is read where the
            //     target reads it
            for (const F::Component& c : table.components) {
                for (const F::Slot& slot : c.slots) {
                    if (slot.splitFrom.empty()) {
                        continue;
                    }
                    const ModObj split(c.name, slot.name), src(c.name, slot.splitFrom);
                    steps.push_back(named(run, "splits", std::make_unique<GraphCopy<>>(graph(src), graph(split))));
                    steps.push_back(edits("splits", {{split, {graphPart(std::make_unique<GraphRename<>>(
                        [suffix = slot.name](const std::string& section) { return section + suffix; }))}}}));
                    const std::string roleReg = TexRegLayout::fixLibraryRoles(targetNormal).of(slot.splitRole);
                    if (roleReg.empty()) {
                        throw std::invalid_argument("GIMIClassicFixer: the split slot " + slot.name + " splits by '" + slot.splitRole
                                                    + "', a role the target's fix library reads nowhere");
                    }
                    for (const bool taken : {true, false}) {
                        const ModObj obj = taken ? split : src;
                        const std::string half = taken ? "Taken" : "Rest";
                        const GraphId ib(0, c.name, slot.name + "Ib" + half), uv(0, c.name, slot.name + "UV" + half),
                                      texture(0, c.name, slot.name + "Texture" + half);
                        BaseResEdit<>::ResEditConfig ibConfig = TemplateFixer::resEditConfig({{IniKeywords::Format, IniKeywords::FormatR32UInt}});
                        ibConfig.filePerSection = true;
                        auto* uvIdentity = run.keep(std::make_unique<ResIdentity<>>(uv, TemplateFixer::resEditConfig()));
                        uvIdentity->resType = "texcoord";
                        auto* textureIdentity = run.keep(std::make_unique<ResIdentity<>>(texture, TemplateFixer::resEditConfig()));
                        textureIdentity->resType = "texture";
                        GroupCollector::ByGraph<GroupCollector::ByGraph<std::string>> srcRegs;
                        srcRegs[ib] = {{graph(obj), IniKeywords::Ib}};
                        srcRegs[uv] = {{graph(ModObj(c.name, GIMISteps::TexcoordObj)), IniKeywords::Vb1}};
                        srcRegs[texture] = {{graph(src), roleReg}};
                        GroupCollector::ByGraph<tsl::ordered_map<std::string, GroupCollector::ResEdit*>> resEdits;
                        resEdits[ib] = {{"split", run.keep(std::make_unique<BufReplace<>>(ib, std::move(ibConfig), "ib", std::optional<std::string>(half)))}};
                        resEdits[uv] = {{"split", uvIdentity}};
                        resEdits[texture] = {{"split", textureIdentity}};
                        IbSplitConfig config;
                        config.ranges = slot.splitRanges;
                        config.texcoordLayout = GIMIClassicFixer::texcoordLayout(c.texcoordStride);
                        config.taken = taken;
                        auto* builder = run.keep(std::make_unique<IbSplitGroupResBuilder>(obj.first + obj.second + "Split", std::move(config), iniFile));
                        auto collect = std::make_unique<GroupCollector>(std::vector<std::string>{"split"}, std::move(srcRegs), std::move(resEdits),
                            tsl::ordered_map<std::string, GroupCollector::GroupedResBuilder*>{{"split", builder}},
                            [](const std::string& sectionName) { return sectionName; }, 0);
                        collect->optionalResTypes.insert(uv);
                        collect->optionalResTypes.insert(texture);
                        collect->inputResTypes.insert(uv);
                        collect->inputResTypes.insert(texture);
                        steps.push_back(named(run, "splits", std::move(collect)));
                    }
                }
            }

            // 3. her light map bands onto the target's, each slot's gated by the diffuse beside it: the two collected together,
            //    per state of the mod, the diffuse read only and handed to that slot's band filter as its guide
            //    (TexGuideGroupResource), and ONE edited file per source light map in each slot's collect, whichever states
            //    pair it (perFileResTypes) -- a light map two slots share is edited once for each. After step 2, so every slot
            //    reads its diffuse and its light map where the target does. A gated band move applies only where the diffuse
            //    is read: no guide (a failed download, downloads off), and the mod's band stays
            if (!table.bands.empty()) {
                const TexRegLayout::Roles roles = TexRegLayout::fixLibraryRoles(targetNormal);
                const std::string& diffuseReg = roles.diffuse;
                const std::string& lightMapReg = roles.lightMap;
                for (const ModObj& slot : allSlots) {
                    auto band = std::make_shared<MaterialBandRemapFilter>(table.bands, "", 3, /*passUnguided*/ false);
                    const GraphId diffuse(0, slot.first, slot.second + "DiffuseGuide"), lightMap(0, slot.first, slot.second + "LightMapBands");
                    auto editor = std::make_shared<TexEditor>(std::vector<TexEditor::Filter>{[band](TextureFile& texture) { band->transform(texture); }},
                                                              false, true);
                    auto* identity = run.keep(std::make_unique<ResIdentity<>>(diffuse, TemplateFixer::resEditConfig()));
                    identity->resType = "diffuse";
                    auto* replace = run.keep(std::make_unique<TexReplace<>>(GraphId(0, slot.first, slot.second + "RemapTexLightMap"), editor,
                        TemplateFixer::resEditConfig(), "resourceRemapTexEdit", "LightMap"));
                    auto* builder = run.keep(std::make_unique<TexGuideGroupResBuilder>(slot.first + slot.second + "Bands", "diffuse",
                        std::vector<std::shared_ptr<BaseTexFilter>>{band}, iniFile));
                    GroupCollector::ByGraph<GroupCollector::ByGraph<std::string>> srcRegs;
                    srcRegs[diffuse] = {{graph(slot), diffuseReg}};
                    srcRegs[lightMap] = {{graph(slot), lightMapReg}};
                    GroupCollector::ByGraph<tsl::ordered_map<std::string, GroupCollector::ResEdit*>> resEdits;
                    resEdits[diffuse] = {{"bands", identity}};
                    resEdits[lightMap] = {{"bands", replace}};
                    auto collect = std::make_unique<GroupCollector>(std::vector<std::string>{"bands"}, std::move(srcRegs), std::move(resEdits),
                        tsl::ordered_map<std::string, GroupCollector::GroupedResBuilder*>{{"bands", builder}},
                        [](const std::string& sectionName) { return sectionName; }, 0);
                    collect->optionalResTypes.insert(diffuse);
                    collect->inputResTypes.insert(diffuse);
                    collect->perFileResTypes.insert(lightMap);
                    steps.push_back(named(run, "lightMaps", std::move(collect)));
                }
            }
            //    ...and her diffuse edited on the slots drawn through a target object with an edit (Table::diffuseEdits): one
            //    edited file per diffuse each such slot binds
            for (const ModObj& slot : allSlots) {
                const auto edit = table.diffuseEdits.find(slotTargets.at(slot));
                if (edit == table.diffuseEdits.end()) {
                    continue;
                }
                auto editor = std::make_shared<TexEditor>(edit->second, false, true);
                auto* replace = run.keep(std::make_unique<TexReplace<>>(GraphId(0, slot.first, slot.second + "RemapTexDiffuse"), editor,
                    TemplateFixer::resEditConfig(), "resourceRemapTexEdit", "Diffuse"));
                replace->modObj = slot.second;
                auto collect = std::make_unique<Collector>();
                collect->srcRegs = {{graph(slot), TexRegLayout::fixLibraryRoles(targetNormal).diffuse}};
                collect->resEdits = {{slot.second, replace}};
                steps.push_back(named(run, "diffuseEdits", std::move(collect)));
            }

            // 4. THE BUFFERS MERGED: each component's blend, position and texcoord, and the index buffer of each slot past the
            //    first component, collected together -- one merged set per state of the mod's toggles. The first component's
            //    buffers take the merged ones; the others' are read only (ResIdentity). A later component with no buffers in a
            //    state is merged without it (optionalResTypes); the first component's are needed (`noBuffers` drops every slot
            //    when none are). The index buffers past the first component are written 32-bit, once per section naming them
            {
                const std::vector<std::pair<std::string, std::string>> buffers = {
                    {GIMISteps::BlendObj, IniKeywords::Vb1}, {GIMISteps::PositionObj, IniKeywords::Vb0}, {GIMISteps::TexcoordObj, IniKeywords::Vb1}};
                GroupCollector::ByGraph<GroupCollector::ByGraph<std::string>> srcRegs;
                GroupCollector::ByGraph<tsl::ordered_map<std::string, GroupCollector::ResEdit*>> resEdits;
                std::vector<GraphId> optional, inputs;
                for (const F::Component& c : table.components) {
                    for (const auto& [kind, bufReg] : buffers) {
                        const GraphId buffer(0, c.name, kind + "Merged");
                        srcRegs[buffer] = {{graph(ModObj(c.name, kind)), bufReg}};
                        if (c.name == first.name) {
                            // takes the merged buffer -- a texcoord at the target's stride, where the table gives one
                            std::vector<std::pair<std::string, std::string>> stride;
                            if (kind == GIMISteps::TexcoordObj && table.texcoordStride != 0) {
                                stride.emplace_back(IniKeywords::Stride, std::to_string(table.texcoordStride));
                            }
                            resEdits[buffer] = {{"merge", run.keep(std::make_unique<BufReplace<>>(buffer, TemplateFixer::resEditConfig(std::move(stride)), kind))}};
                        } else {
                            auto* identity = run.keep(std::make_unique<ResIdentity<>>(buffer, TemplateFixer::resEditConfig()));
                            identity->resType = kind;
                            resEdits[buffer] = {{"merge", identity}};
                            optional.push_back(buffer);
                            inputs.push_back(buffer);
                        }
                    }
                }
                for (const ModObj& slot : allSlots) {
                    if (slot.first == first.name) {
                        continue;
                    }
                    const GraphId ib(0, slot.first, slot.second + "IbMerged");
                    BaseResEdit<>::ResEditConfig config = TemplateFixer::resEditConfig({{IniKeywords::Format, IniKeywords::FormatR32UInt}});
                    config.filePerSection = true;
                    srcRegs[ib] = {{graph(slot), IniKeywords::Ib}};
                    resEdits[ib] = {{"merge", run.keep(std::make_unique<BufReplace<>>(ib, std::move(config), "ib",
                                                                                       std::optional<std::string>(slotTargets.at(slot))))}};
                    optional.push_back(ib);
                }
                // one state's merged buffers: each component's onto the target's skeleton, by its vertex group remap -- with
                // its game file's count, for a blend downloaded only later -- its position moved by its offset (not one moved
                // only with the game's face the mod hides: `skipsGameFace`), the texcoord at the target's stride
                const ModType* modType = run.ctx.modType();
                std::vector<VGMergeComponentFiles> components;
                for (const F::Component& c : table.components) {
                    VGMergeComponentFiles component;
                    component.spec.name = c.name;
                    component.spec.remap = need(modType == nullptr || modType->vgRemaps == nullptr ? std::nullopt
                        : modType->vgRemaps->get({source, c.name, toModName, std::string("")}, {fromVersion, toVersion}, false),
                        source + " " + c.name + " -> " + toModName + " vertex group remap");
                    component.spec.splitGroups = c.splitGroups;
                    component.vertexCount = c.vertexCount;
                    component.pushAway = c.pushAway;
                    components.push_back(std::move(component));
                }
                std::vector<std::optional<F::Offset>> offsets;
                for (const F::Component& c : table.components) {
                    offsets.push_back(c.offset);
                }
                const auto merge = [components, offsets, var, stride = table.texcoordStride, padFrom = table.texcoordPadFrom](const Z3Predicate*) {
                    const Value* skips = var("skipsGameFace");
                    const bool skipsGameFace = skips != nullptr && skips->as<bool>() != nullptr && *skips->as<bool>();
                    VGMergeGroupConfig config;
                    config.texcoordStride = static_cast<std::size_t>(stride);
                    config.texcoordPadFrom = padFrom;
                    config.components = components;
                    for (std::size_t i = 0; i < offsets.size(); ++i) {
                        const std::optional<F::Offset>& offset = offsets[i];
                        if (offset.has_value() && !(offset->onlyWithGameFace && skipsGameFace)) {
                            config.components[i].positionLineEdit = [o = *offset](const ByteVec& line) {
                                return VGComponentSplit::offsetPositionLine(line, o.offset, o.fade);
                            };
                        }
                    }
                    return config;
                };
                auto* builder = run.keep(std::make_unique<VGMergeGroupResBuilder>(source + toModName + "Buffers",
                                                                                  VGMergeGroupResBuilder::ConfigResolver(merge), iniFile));
                auto collect = std::make_unique<GroupCollector>(std::vector<std::string>{"merge"}, std::move(srcRegs), std::move(resEdits),
                    tsl::ordered_map<std::string, GroupCollector::GroupedResBuilder*>{{"merge", builder}},
                    [](const std::string& sectionName) { return sectionName; }, 0);
                collect->optionalResTypes.insert(optional.begin(), optional.end());
                collect->inputResTypes.insert(inputs.begin(), inputs.end());
                steps.push_back(named(run, "bufferMerge", std::move(collect)));
            }

            // 5. the merged vertex count, for the vertex limit and the blend's draw: the most any state of the mod merges, read
            //    off the groups step 4 registered on the .ini (so it runs after step 4: the merge's output IS those groups) --
            //    none when nothing merged, so the draws below write no count
            steps.push_back(decide("mergedVertexCount", {}, [iniFile](const auto&) -> std::optional<Value> {
                std::optional<long long> most;
                for (const auto& group : iniFile == nullptr ? std::vector<std::shared_ptr<IniGroupedResource>>{} : iniFile->getGroupedResources()) {
                    if (const auto* merged = dynamic_cast<const VGMergeGroupResource*>(group.get())) {
                        const long long count = merged->config.vertexCount();
                        most = std::max(most.value_or(count), count);
                    }
                }
                return most.has_value() ? std::optional<Value>(Value::of(*most)) : std::nullopt;
            }));
            steps.push_back(decide("mergedDraw", {"mergedVertexCount"}, [](const auto& in) -> std::optional<Value> {
                const long long* count = in.empty() || in[0] == nullptr ? nullptr : in[0]->template as<long long>();
                return count == nullptr ? std::nullopt : std::optional<Value>(Value::of(std::to_string(*count) + ",0"));
            }));

            // 6. every hash the target's (each component's under its own mod type name, a side mesh's under the skin's), and
            //    each slot's index
            {
                const auto hashRemap = [&run, reg](const std::string& modTypeName, std::optional<std::string> notFound) {
                    return reg(std::make_unique<RegAssetRemap<>>(std::vector<std::pair<std::string, RegAssetRemap<>::AssetSpec>>{
                            {IniKeywords::Hash, RegAssetRemap<>::AssetSpec(run.ctx.modTypeHashes(), std::move(notFound))}},
                        run.toModName, modTypeName, run.ctx.version(), run.toVersion()));
                };
                Indices* indices = run.ctx.modTypeIndices();
                std::map<ModObj, std::vector<PartEdit*>> perObj;
                for (const F::Component& c : table.components) {
                    for (const F::Slot& slot : c.slots) {
                        const std::string index = need(indices == nullptr ? std::nullopt : indices->get({toModName, "", slot.target}, toVersion, false),
                                                       toModName + " " + slot.target + " index");
                        perObj[ModObj(c.name, slot.name)] = {hashRemap(c.modTypeName, IniKeywords::HashNotFound),
                            reg(std::make_unique<RegNewVals<>>(std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>>{
                                {IniKeywords::MatchFirstIndex, RegNewVals<>::NewValSpec(RegNewVals<>::NewVal(index))}}))};
                    }
                    for (const std::string& kind : Kinds) {
                        perObj[ModObj(c.name, kind)] = {hashRemap(c.modTypeName, IniKeywords::HashNotFound)};
                    }
                }
                perObj[Face] = {hashRemap(first.modTypeName, std::nullopt)};
                for (const ModObj& side : sides) {
                    perObj[side] = {hashRemap(source, std::nullopt)};
                }
                steps.push_back(edits("remapHashes", std::move(perObj)));
            }

            // 7. the slots `noBuffers` picked draw nothing. Then each slot onto the target's object (an object's first slot in
            //    the mod's own file, each later one in a copy of it); every component's buffers onto the target's through the
            //    first component's; the first component's position section into EVERY file, setting the mod's variables
            //    (`watchers`) there -- a merged mod's toggles read the `$active` a position section sets, and each copy has
            //    toggles of its own; her game draw's sections from the first component (the parser invented them where it has
            //    none), every other component's gone -- or the first's too where every slot draws nothing (`drawsNothing`); and
            //    each recolour's override gone (the parser bound the recolour on its slots)
            for (const ModObj& slot : allSlots) {
                steps.push_back(gate(remapStep("dropSlots", {{graph(slot), {}}}), "noBuffers", sourceOf.at(slot)));
            }
            {
                Remap::RemapList drop;
                for (const ModObj& obj : drawObjs) {
                    drop.emplace_back(graph(obj), std::vector<Remap::RemapTarget>{});
                }
                steps.push_back(gate(remapStep("dropGameDraw", std::move(drop)), "drawsNothing"));
            }
            {
                auto* add = run.keep(std::make_unique<RegIfTemplateAdd<>>());
                add->templateVariable = "watchers";
                steps.push_back(edits("watch", {{ModObj(first.name, GIMISteps::PositionObj), {run.keep(std::make_unique<GraphPartEdit<>>(add))}}}));
            }
            {
                Remap::RemapList remap;
                for (const F::Component& c : table.components) {
                    for (const std::string& kind : Kinds) {
                        std::vector<Remap::RemapTarget> to;
                        if (c.name == first.name && kind == GIMISteps::PositionObj) {
                            for (long long group : filesOut) {
                                to.emplace_back(GraphId(group, "", kind), keepName);
                            }
                        } else if (c.name == first.name) {
                            to.emplace_back(GraphId(0, "", kind), keepName);
                        }
                        remap.emplace_back(graph(ModObj(c.name, kind)), std::move(to));
                    }
                }
                for (const ModObj& slot : allSlots) {
                    remap.emplace_back(graph(slot), std::vector<Remap::RemapTarget>{Remap::RemapTarget(GraphId(groupOf.at(slot), "", slotTargets.at(slot)))});
                }
                remap.emplace_back(graph(Face), std::vector<Remap::RemapTarget>{Remap::RemapTarget(graph(Face), keepName)});
                for (const ModObj& side : sides) {
                    remap.emplace_back(graph(side), std::vector<Remap::RemapTarget>{Remap::RemapTarget(graph(side), keepName)});
                }
                for (const ModObj& texture : textures) {
                    remap.emplace_back(graph(texture), std::vector<Remap::RemapTarget>{});
                }
                steps.push_back(remapStep("split", std::move(remap)));
                steps.push_back(gate(remapStep("dropFace", {{graph(Face), {}}}), "faceStays"));
            }

            // 8. every copied section its remap name
            {
                const auto rename = [&run, graphPart](std::string (*name)(const std::string&, const std::string&)) {
                    return graphPart(std::make_unique<GraphRename<>>([name, toModName = run.toModName](const std::string& old) {
                        return name(old, toModName); }));
                };
                std::map<ModObj, std::vector<PartEdit*>> perObj;
                for (const std::string& obj : targetObjs) {
                    perObj[objOf(obj)] = {rename(&IniNamingTools::getRemapFixName)};
                }
                for (const std::string& obj : {GIMISteps::PositionObj, GIMISteps::TexcoordObj, GIMISteps::OtherObj}) {
                    perObj[objOf(obj)] = {rename(&IniNamingTools::getRemapFixName)};
                }
                perObj[objOf(GIMISteps::IbObj)] = {rename(&IniNamingTools::getRemapIbName)};
                perObj[objOf(GIMISteps::BlendObj)] = {rename(&IniNamingTools::getRemapBlendName)};
                perObj[Face] = {rename(&IniNamingTools::getRemapFixName)};
                for (const ModObj& side : sides) {
                    perObj[side] = {rename(&IniNamingTools::getRemapFixName)};
                }
                steps.push_back(edits("renames", std::move(perObj), "", true));
            }

            // 9. the draws: each object's index buffer drawn whole where its slot draws nothing, the ib section's off, the
            //    blend skinning every merged vertex and the vertex limit raised to them; and her game's draw skipped where the
            //    parser invented its section (`gameDraw`: no component writes one, so that section is the only one in the ib graph)
            {
                using Fill = RegFillMissing<>;
                const auto fill = [graphPart](const std::string& key, const std::string& value, std::string valueVariable = "") {
                    auto edit = std::make_unique<Fill>(key, Fill::makeFillMissing(key, value), RegFillMissingMode::BottomCover);
                    edit->valueVariable = std::move(valueVariable);
                    return graphPart(std::move(edit));
                };
                const auto newVals = [reg](std::vector<std::pair<std::string, std::string>> vals, std::vector<std::pair<std::string, std::string>> fromVariables) {
                    std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>> specs;
                    for (auto& [key, val] : vals) {
                        specs.emplace_back(key, RegNewVals<>::NewValSpec(RegNewVals<>::NewVal(val)));
                    }
                    return reg(std::make_unique<RegNewVals<>>(std::move(specs), false, std::move(fromVariables)));
                };
                const std::string stride = std::to_string(table.positionStride);
                std::map<ModObj, std::vector<PartEdit*>> perObj;
                for (const std::string& obj : targetObjs) {
                    perObj[objOf(obj)] = {graphPart(std::make_unique<Fill>(IniKeywords::DrawIndexed, Fill::makeFillMissing(IniKeywords::DrawIndexed, "auto"),
                        RegFillMissingMode::BottomCover, false, false, std::nullopt, false, false, std::make_pair(IniKeywords::Handling, IniKeywords::Skip),
                        std::nullopt, std::vector<std::string>{}, /*onlyWhenAbsent*/ true))};
                }
                perObj[objOf(GIMISteps::IbObj)] = {reg(RegRemove<>::of(IniKeywords::DrawIndexed))};
                perObj[objOf(GIMISteps::BlendObj)] = {newVals({}, {{IniKeywords::Draw, "mergedDraw"}}), fill(IniKeywords::Handling, IniKeywords::Skip),
                                          fill(IniKeywords::Draw, "", "mergedDraw")};
                perObj[objOf(GIMISteps::OtherObj)] = {newVals({{IniKeywords::OverrideByteStride, stride}}, {{IniKeywords::OverrideVertexCount, "mergedVertexCount"}}),
                                          fill(IniKeywords::OverrideByteStride, stride), fill(IniKeywords::OverrideVertexCount, "", "mergedVertexCount")};
                steps.push_back(edits("draws", std::move(perObj), "", true));
                //    ...and after the fill, the draw a GIMI export writes in a component's ib section (`handling = skip`,
                //    `drawindexed = auto`), which the ib section loses above: each target object drawn whole in the states where a
                //    component landing on it drew through its ib section and the object still draws nothing
                //    (`ibDraws <group>/<obj>`) -- per state, so a merged master's variant drawn that way still draws where another
                //    variant draws its slots itself
                std::set<std::pair<long long, std::string>> drawnAt;
                for (const auto& [slot, obj] : slotTargets) {
                    drawnAt.emplace(groupOf.at(slot), obj);
                }
                if (z3 != nullptr) {
                    auto collect = std::make_unique<GraphCollect<>>();
                    for (const auto& [group, obj] : drawnAt) {
                        collect->keyMatches[GraphId(group, "", obj)] = [](const std::string& key) {
                            return IniSectionGraph<std::string, std::string>::drawUse(key, "") == LineUse::Here;
                        };
                    }
                    collect->into = "targetDraws";
                    collect->withConditions = true;
                    steps.push_back(named(run, "targetDraws", std::move(collect)));

                    const auto varOf = [](long long group, const std::string& obj) { return "ibDraws " + std::to_string(group) + "/" + obj; };
                    for (const auto& [group, obj] : drawnAt) {
                        std::set<std::string> components;
                        for (const auto& [slot, to] : slotTargets) {
                            if (to == obj && groupOf.at(slot) == group) {
                                components.insert(slot.first);
                            }
                        }
                        //   ibDraws <group>/<obj>: target object `obj`'s draw in file `group` where only the ib sections of its
                        //     components drew
                        steps.push_back(decide(varOf(group, obj), {FixRows, "targetDraws"},
                                               [at = GraphId(group, "", obj), components, z3](const auto& in) -> std::optional<Value> {
                            std::vector<CollectedRow> ib, own;
                            for (const std::string& c : components) {
                                for (const CollectedRow* r : GraphCollect<>::rowsOf(ref<std::vector<CollectedRow>>(in, 0), ModObj(c, GIMISteps::IbObj),
                                                                                    IniKeywords::DrawIndexed)) {
                                    ib.push_back(*r);
                                }
                            }
                            for (const CollectedRow& r : ref<std::vector<CollectedRow>>(in, 1)) {
                                if (r.graphId == at) {
                                    own.push_back(r);
                                }
                            }
                            const std::vector<CollectedRow> draw = GraphCollect<>::whereUnless(ib, own, "auto", IniKeywords::DrawIndexed, *z3);
                            if (draw.empty()) {
                                return std::nullopt;
                            }
                            return Value::of(std::move(*GraphCollect<>::templateOf(draw, *z3)));
                        }));
                    }
                    for (const auto& [group, obj] : drawnAt) {
                        auto* add = run.keep(std::make_unique<RegIfTemplateAdd<>>());
                        add->position = RegIfTemplateAdd<>::Position::Bottom;
                        add->templateVariable = varOf(group, obj);
                        std::vector<ObjGroupEdit::IniEdits> groups(static_cast<std::size_t>(group) + 1);
                        groups.back().edits[objOf(obj)] = {run.keep(std::make_unique<GraphPartEdit<>>(add))};
                        steps.push_back(named(run, "ibDrawn", std::make_unique<ObjGroupEdit>(std::move(groups))));
                    }
                }
                steps.push_back(gate(edits("skipGameDraw", {{objOf(GIMISteps::IbObj), {fill(IniKeywords::Handling, IniKeywords::Skip)}}}, "", true),
                                     P::GameDrawVar, ModObj(first.name, GIMISteps::IbObj)));
            }
            //    ...and each slot `notOutlined` names drawn only outside the target's outline pass: each of its draws (the mod's,
            //    or the one filled above), where it stands, under `if vs != <ORFix's outline filter_index>`
            if (!table.notOutlined.empty() && z3 != nullptr) {
                const auto* gate = run.keep(SectionText(*z3, "").open("vs != " + IniKeywords::ORFixOutlineFilter).close().build());
                for (const ModObj& slot : table.notOutlined) {
                    std::vector<ObjGroupEdit::IniEdits> groups(static_cast<std::size_t>(groupOf.at(slot)) + 1);
                    for (const std::string& key : IniKeywords::DrawCommands) {
                        // every section of the slot, the lists its sections call included: a merged master draws in those
                        auto* add = run.keep(std::make_unique<RegIfTemplateAdd<>>(gate, RegIfTemplateAdd<>::Position::AroundKey, key, true));
                        groups.back().edits[objOf(slotTargets.at(slot))].push_back(run.keep(std::make_unique<GraphPartEdit<>>(add)));
                    }
                    steps.push_back(named(run, "outlineGate", std::make_unique<ObjGroupEdit>(std::move(groups))));
                }
            }
            //    ...and on each target object `texFxGuards` picked, a section withdrawing the pending TexFx request: TexFx leaves
            //    that draw to the game's own shader
            for (const std::string& obj : unlanded) {
                Hashes* hashes = run.ctx.modTypeHashes();
                Indices* indices = run.ctx.modTypeIndices();
                const std::string ib = need(hashes == nullptr ? std::nullopt : hashes->get({toModName, IbHashKey}, toVersion, false),
                                            toModName + " ib");
                const std::string index = need(indices == nullptr ? std::nullopt : indices->get({toModName, "", obj}, toVersion, false),
                                               toModName + " " + obj + " index");
                const GraphCreate<>::PlainSections section = {{IniNamingTools::getTextureOverrideRemapFix("", obj + "TexFxGuard", toModName),
                    GIMIFixer::texFxGuardKeys(ib, index)}};
                auto create = std::make_unique<GraphCreate<>>(GraphId(0, "", obj + "TexFxGuard"), nullptr);
                create->z3 = z3;
                create->plainSections = [section]() { return section; };
                steps.push_back(gate(named(run, "guards", std::move(create)), "texFxGuards", objOf(obj)));
            }

            // 10. the target's fix library: the mod's own ORFix / NNFix calls go and the target's is called once on each path
            //     before its draw -- or, where the mod's own call stays (`keepsOwnFixAt`), once per binding generation its calls
            //     do not already serve. Per .ini: the object each slot there became
            {
                RegDelimitedAdd<>::RegMap invalidators;
                for (const std::string& texReg : TexRegs) {
                    invalidators.emplace(texReg, RegDelimitedAdd<>::Predicate{});
                }
                PartEdit* perPath = graphPart(std::make_unique<RegDelimitedAdd<>>(RegDelimitedAdd<>::Additions{{IniKeywords::Run, fixCall}},
                    RegDelimitedAdd<>::RegMap{{IniKeywords::DrawIndexed, {}}}, false, RegDelimitedAddMode::PerPath));
                PartEdit* perGeneration = graphPart(std::make_unique<RegDelimitedAdd<>>(RegDelimitedAdd<>::Additions{{IniKeywords::Run, fixCall}},
                    RegDelimitedAdd<>::RegMap{{IniKeywords::DrawIndexed, {}}}, false, RegDelimitedAddMode::PerBindingGeneration,
                    std::move(invalidators), RegDelimitedAdd<>::RegMap{{IniKeywords::Run, [isFixCall](const std::string& val) { return isFixCall(val); }}}));
                PartEdit* removeFixCall = reg(RegRemove<>::of(IniKeywords::Run, RegRemove<>::RemoveKeyCheck(
                    [isFixCall](long long, const std::string& value) { return isFixCall(value); })));
                std::map<ModObj, std::vector<PartEdit*>> removes, adds, keeps;
                for (const std::string& obj : targetObjs) {
                    removes[objOf(obj)] = {removeFixCall};
                    adds[objOf(obj)] = {perPath};
                    keeps[objOf(obj)] = {perGeneration};
                }
                steps.push_back(edits("removeFixCalls", std::move(removes), "addsFixAt", true));
                // ...and GIMI's old reflection keys, which name her objects (GIMIFixer::reflectionKeys)
                std::vector<std::pair<std::string, std::optional<RegRemove<>::RemoveKeyCheck>>> reflectionKeys;
                for (const std::string& key : GIMIFixer::reflectionKeys()) {
                    reflectionKeys.emplace_back(key, std::nullopt);
                }
                PartEdit* removeReflection = reg(std::make_unique<RegRemove<>>(std::move(reflectionKeys)));
                std::map<ModObj, std::vector<PartEdit*>> reflections;
                for (const std::string& obj : targetObjs) {
                    reflections[objOf(obj)] = {removeReflection};
                }
                steps.push_back(edits("reflectionKeys", std::move(reflections), "", true));
                steps.push_back(edits("addsFix", std::move(adds), "addsFixAt", true));
                steps.push_back(edits("keepsFix", std::move(keeps), "keepsOwnFixAt", true));

                // 11. the face: no fix call, and its diffuse onto faceReg where `faceMoves` says it sits on the face's light
                //     map register (GIMIFixer::faceLightMapReg) -- swapped with what faceReg binds, the face's light map
                steps.push_back(edits("faceNoFix", {{Face, {removeFixCall}}}, "", true));
                steps.push_back(gate(edits("faceSwap", {{Face, {reg(faceSwap(faceReg))}}}, "", true), "faceMoves"));
            }
            return steps;
        }


        // ======================================================================== A CLASSIC CHARACTER SPLIT ONTO A SKIN

        // The list of a classic character onto a skin of several components (Table::splitInto), ONE fixer for the whole
        // skin: Tools/Misc/Prototypes/yelanTranquilList.py, step for step and under the same names. Each source object goes
        // in an .ini of its own and onto the slot of every component drawing it; per component, the mod's buffers split
        // for it (VGSplitGroupResource), one set per state of the mod's toggles
        F::Steps splitList(Run& run, const F::Table& table) {
            using GroupCollector = ResGroupCollect<>;
            using Remap = GraphGroupRemap<>;
            BaseIniParser<>* parser = run.fixer.getParser();
            IniFile* iniFile = run.ctx.getIniFile();
            Z3Context* z3 = iniFile == nullptr ? nullptr : iniFile->getZ3Ctx();
            const std::string source = run.fromModName(), toModName = run.toModName;
            const std::optional<Version> fromVersion = run.ctx.version(), toVersion = run.toVersion();
            const auto* parsed = parser == nullptr ? nullptr : &parser->parseData().variables();
            const auto var = [parsed](const std::string& name) { return parsed == nullptr ? nullptr : parsed->value(name); };
            const auto isFixCall = [](const std::string& value) { return GIMIFixer::isFixLibraryCall(value); };
            const std::vector<F::SplitComponent>& components = table.splitInto;
            const std::vector<std::string>& drawn = table.splitObjs;

            const ModObj Ib("", GIMISteps::IbObj), Blend("", GIMISteps::BlendObj), Position("", GIMISteps::PositionObj),
                Texcoord("", GIMISteps::TexcoordObj), Other("", GIMISteps::OtherObj), Face("", GIMISteps::FaceObj);
            const std::vector<ModObj> buffers = {Ib, Blend, Position, Texcoord, Other};
            std::vector<ModObj> objs;                       // every object the parser classified
            if (const auto* gimi = dynamic_cast<const MigotoParser<>*>(parser)) {
                objs = gimi->modObjs();
            }
            std::map<std::string, long long> groupOf;       // each source object in an .ini of its own, in draw order
            for (std::size_t i = 0; i < drawn.size(); ++i) {
                groupOf[drawn[i]] = static_cast<long long>(i);
            }
            //    every component may draw every object: which it keeps no triangle of is decided off the mod's files (`unkept`)
            //    and its graphs leave those files after the split
            const auto groupsOf = [&groupOf, &drawn](const F::SplitComponent&) {
                std::vector<long long> groups;
                for (const std::string& obj : drawn) {
                    groups.push_back(groupOf.at(obj));
                }
                return groups;
            };
            const auto graph = [](const ModObj& obj, long long group = 0) { return GraphId(group, obj.first, obj.second); };
            //    the slot a component draws one of the source's objects through (SplitComponent::objSlots), and its index
            const auto slotOf = [](const F::SplitComponent& c, const std::string& obj) {
                const auto other = c.objSlots.find(obj);
                return ModObj(c.name, other == c.objSlots.end() ? c.slot : other->second.first);
            };
            const auto indexOf = [](const F::SplitComponent& c, const std::string& obj) {
                const auto other = c.objSlots.find(obj);
                return other == c.objSlots.end() ? c.index : other->second.second;
            };
            //    every slot a component draws through
            const auto slotsOf = [slotOf, &drawn](const F::SplitComponent& c) {
                std::vector<ModObj> slots;
                for (const std::string& obj : drawn) {
                    const ModObj slot = slotOf(c, obj);
                    if (std::find(slots.begin(), slots.end(), slot) == slots.end()) {
                        slots.push_back(slot);
                    }
                }
                return slots;
            };
            const auto own = [](const F::SplitComponent& c, const ModObj& obj) { return ModObj(c.name, obj.second); };
            const Remap::RenameFunc keepName = [](const std::string& name) { return name; };
            //    her side meshes (unskinned draws of no mod object, eg. the face's): a mod's section on one is carried onto the
            //    skin's, under the skin's hash
            std::vector<ModObj> sides;
            for (const std::string& kind : table.sideMeshes) {
                sides.emplace_back("", kind);
            }
            const auto isSide = [&sides](const ModObj& obj) { return std::find(sides.begin(), sides.end(), obj) != sides.end(); };

            // the list's kinds of step
            F::Steps steps;
            const auto decide = [&run](const std::string& into, std::vector<std::string> inputs,
                                       std::function<std::optional<Value>(const std::vector<const Value*>&)> rule) -> Step* {
                return named(run, into, std::make_unique<GraphVarApply>(std::move(inputs), std::move(rule), into));
            };
            const auto gate = [](Step* step, const std::string& onlyWhen, std::optional<ModObj> key = std::nullopt) {
                step->onlyWhen = onlyWhen;
                step->onlyWhenKey = std::move(key);
                return step;
            };
            const auto reg = [&run](auto edit) -> PartEdit* {
                return run.keep(std::make_unique<RegPartEdit<>>(run.keep(std::move(edit))));
            };
            const auto graphPart = [&run](auto edit) -> PartEdit* {
                return run.keep(std::make_unique<GraphPartEdit<>>(run.keep(std::move(edit))));
            };
            const auto everyGroup = [&run](const std::string& name, std::map<ModObj, std::vector<PartEdit*>> perObj) -> Step* {
                ObjGroupEdit::IniEdits ini;
                for (auto& [obj, list] : perObj) {
                    ini.edits[obj] = std::move(list);
                    ini.trackKeys[obj] = false;
                }
                return everyGroupStep(run, name, std::move(ini));
            };
            //    a step over the .ini of one source object alone
            const auto onObj = [&run, &groupOf, &drawn](const std::string& name, const std::string& obj, std::map<ModObj, std::vector<PartEdit*>> perSlot) {
                std::vector<ObjGroupEdit::IniEdits> perGroup(drawn.size());
                ObjGroupEdit::IniEdits& edits = perGroup[static_cast<std::size_t>(groupOf.at(obj))];
                for (auto& [slot, list] : perSlot) {
                    edits.edits[slot] = std::move(list);
                    edits.trackKeys[slot] = false;
                }
                return perGroupStep(run, name, std::move(perGroup));
            };

            // the rows the decisions read, each line with the `if` it sits under
            const auto rowsOf = [var](const ModObj& obj, std::optional<std::string> key = std::nullopt) {
                const Value* rows = var(FixRows);
                const auto* found = rows == nullptr ? nullptr : rows->as<std::vector<CollectedRow>>();
                return found == nullptr ? std::vector<const CollectedRow*>{} : GraphCollect<>::rowsOf(*found, obj, key);
            };
            const auto adoptedRefs = [parser]() {
                const auto* refs = parser == nullptr ? nullptr : parser->parseData().variables().find<IniFile::Resources>(P::AdoptedRefsVar);
                return refs == nullptr ? IniFile::Resources{} : *refs;
            };

            // 5 (read first: the decisions read the split). the object's ib file in one state of the mod (none for `ib = null`), and its index width -- its resource declared
            //    here, or in a linked .ini whose sections the parser adopted
            const auto ibOf = [rowsOf, iniFile, adoptedRefs, z3](const std::string& obj, const std::optional<Z3Predicate>& local)
                    -> std::pair<std::string, std::size_t> {
                std::vector<CollectedRow> ibs;
                for (const CollectedRow* r : rowsOf(objOf(obj), IniKeywords::Ib)) {
                    ibs.push_back(*r);
                }
                const std::string value(StringTools::strip(GraphCollect<>::valueUnder(ibs, std::string(), local, z3)));
                if (iniFile == nullptr || value.empty() || StringTools::equalsIgnoreCase(value, IniKeywords::Null)) {
                    return {"", 4};
                }
                const auto kvps = iniFile->resourceKVPs(value, adoptedRefs());
                std::string file;
                std::size_t width = 4;
                for (const auto& [key, val] : kvps.value_or(std::vector<std::pair<std::string, std::string>>{})) {
                    if (StringTools::equalsIgnoreCase(key, IniKeywords::Filename) && file.empty()) {
                        file = val;
                    } else if (StringTools::equalsIgnoreCase(key, IniKeywords::Format)
                               && StringTools::equalsIgnoreCase(StringTools::strip(val), IniKeywords::FormatR16UInt)) {
                        width = 2;
                    }
                }
                return {file.empty() ? std::string() : FileService::absPathOfRelPath(file, iniFile->getFolder()), width};
            };
            //    each component's bones; for one drawing every vertex, its own bones mapped back as well (the reverse row)
            std::vector<VGComponentSpec> specs;
            {
                const ModType* modType = run.ctx.modType();
                for (const F::SplitComponent& c : components) {
                    const std::string rows = c.vgComponent.value_or(c.name);     // the component its vertex group rows name
                    VGComponentSpec spec;
                    spec.name = c.name;
                    spec.remap = need(modType == nullptr ? std::nullopt : modType->getVGRemap(toModName, fromVersion, toVersion, "", rows),
                                      source + " -> " + toModName + " " + c.name + " vertex group remap");
                    spec.negativeIndex = c.negativeIndex;
                    if (c.negativeIndex && modType->vgRemaps != nullptr) {
                        const std::optional<VGRemap> reverse = modType->vgRemaps->get({toModName, rows, source, std::string("")},
                                                                                       {std::nullopt, std::nullopt}, false);
                        if (reverse.has_value()) {
                            for (const auto& [bone, src] : reverse->getRemap()) {
                                if (spec.remap.getRemap().count(src) == 0 && spec.secondary.count(src) == 0) {
                                    spec.secondary[src] = bone;
                                }
                            }
                        }
                    }
                    //    its stand-ins for groups its row does not map, its overlap band and its shared groups
                    for (const auto& [src, bone] : c.standIns) {
                        if (spec.remap.getRemap().count(src) == 0) {
                            spec.secondary.emplace(src, bone);
                        }
                    }
                    spec.overlapRings = c.overlapRings;
                    spec.splitGroups = c.splitGroups;
                    specs.push_back(std::move(spec));
                }
            }

            // 2. THE DECISIONS, off what the mod writes for each object, read before anything moves
            {
                auto collect = std::make_unique<GraphCollect<>>();
                for (const ModObj& obj : objs) {
                    collect->keyMatches[graph(obj)] = [](const std::string&) { return true; };
                }
                collect->into = FixRows;
                collect->withConditions = true;
                steps.push_back(named(run, FixRows, std::move(collect)));
            }
            //   faceMoves: her face's diffuse sits where GI 6.x reads its light map (it then swaps with the 6.x face register)
            steps.push_back(decide("faceMoves", {FixRows}, [Face, faceReg = table.faceReg](const auto& in) {
                return Value::of(GIMIFixer::faceMoves(ref<std::vector<CollectedRow>>(in, 0), Face, faceReg));
            }));
            //   noBuffers: the file binds no blend of the mod's (a side .ini naming nothing of the mod's main one: at most the
            //     game's, downloaded; or one naming a file not on disk), so it has none of her buffers to split and writes
            //     nothing. A blend another file declares (an adoption) counts: its folder is not known here
            //   skipsGameFace: the mod hides the game's face (`handling = skip` on its face section) -- a component moved only with
            //     the game's face (SplitComponent::offset) stays
            steps.push_back(decide("skipsGameFace", {FixRows}, [Face](const auto& in) {
                return Value::of(!GraphCollect<>::rowsOf(ref<std::vector<CollectedRow>>(in, 0), Face, IniKeywords::Handling,
                                                         IniKeywords::Skip).empty());
            }));
            steps.push_back(decide("noBuffers", {FixRows}, [rowsOf, iniFile, adoptedRefs, Blend](const auto&) {
                const std::vector<const CollectedRow*> blends = rowsOf(Blend, IniKeywords::Vb1);
                return Value::of(iniFile == nullptr || std::none_of(blends.begin(), blends.end(), [&](const CollectedRow* r) {
                    const std::string binding(StringTools::strip(r->value));
                    const auto own = iniFile->resourceKVPs(binding);
                    if (!own.has_value()) {
                        return iniFile->resourceKVPs(binding, adoptedRefs()).has_value();
                    }
                    const auto file = std::find_if(own->begin(), own->end(), [](const auto& kvp) {
                        return StringTools::equalsIgnoreCase(kvp.first, IniKeywords::Filename); });
                    return file == own->end() || FileService::fileSize(FileService::absPathOfRelPath(
                        std::string(StringTools::strip(file->second)), iniFile->getFolder())).has_value();
                }));
            }));
            //   undrawn: the objects the file draws in no state -- no section of theirs here, or every ib null: nothing of them
            //     is remapped
            steps.push_back(decide("undrawn", {FixRows}, [rowsOf, drawn](const auto&) {
                ObjSet undrawn;
                for (const std::string& obj : drawn) {
                    const std::vector<const CollectedRow*> ibs = rowsOf(objOf(obj), IniKeywords::Ib);
                    if (rowsOf(objOf(obj)).empty() || !ibs.empty() && std::all_of(ibs.begin(), ibs.end(), [](const CollectedRow* r) {
                            return StringTools::equalsIgnoreCase(StringTools::strip(r->value), IniKeywords::Null); })) {
                        undrawn.insert(objOf(obj));
                    }
                }
                return Value::of(std::move(undrawn));
            }));
            //   unkept: per component, the objects it keeps no triangle of in any state of the mod -- the split read off the
            //     mod's files, state by state, before anything is collected (VGComponentSplit::fromFiles). A state whose files
            //     are not all on disk (eg. a linked .ini's, from another folder) counts every object it draws as kept
            const auto fileOf = [iniFile, adoptedRefs](const std::string& binding) -> std::string {
                if (iniFile == nullptr || binding.empty() || StringTools::equalsIgnoreCase(binding, IniKeywords::Null)) {
                    return "";
                }
                const auto kvps = iniFile->resourceKVPs(binding, adoptedRefs());
                for (const auto& [key, val] : kvps.value_or(std::vector<std::pair<std::string, std::string>>{})) {
                    if (StringTools::equalsIgnoreCase(key, IniKeywords::Filename)) {
                        return FileService::absPathOfRelPath(std::string(StringTools::strip(val)), iniFile->getFolder());
                    }
                }
                return "";
            };
            steps.push_back(decide("unkept", {FixRows}, [rowsOf, ibOf, fileOf, specs, drawn, components, Blend, Position, z3](const auto&) {
                const auto copied = [&rowsOf](const ModObj& obj, const std::string& key) {
                    std::vector<CollectedRow> found;
                    for (const CollectedRow* r : rowsOf(obj, key)) {
                        found.push_back(*r);
                    }
                    return found;
                };
                const std::vector<CollectedRow> blends = copied(Blend, IniKeywords::Vb1), positions = copied(Position, IniKeywords::Vb0);
                std::vector<std::vector<CollectedRow>> ibRows;
                ibRows.reserve(drawn.size());
                std::vector<const std::vector<CollectedRow>*> lists = {&blends};
                for (const std::string& obj : drawn) {
                    ibRows.push_back(copied(objOf(obj), IniKeywords::Ib));
                    lists.push_back(&ibRows.back());
                }
                const auto onDisk = [](const std::string& file) { return !file.empty() && FileService::fileSize(file).has_value(); };
                std::map<std::string, ObjSet> kept;
                for (const std::optional<Z3Predicate>& state : GraphCollect<>::states(lists, z3)) {
                    const std::string blend = fileOf(std::string(StringTools::strip(GraphCollect<>::valueUnder(blends, std::string(), state, z3))));
                    std::vector<std::string> objsOfState, ibPaths;
                    std::unordered_map<std::string, std::size_t> widths;
                    bool allOnDisk = onDisk(blend);
                    for (const std::string& obj : drawn) {
                        const auto [file, width] = ibOf(obj, state);
                        if (file.empty()) {
                            continue;
                        }
                        objsOfState.push_back(obj);
                        ibPaths.push_back(file);
                        if (width != 4) {
                            widths[file] = width;
                        }
                        allOnDisk = allOnDisk && onDisk(file);
                    }
                    if (!allOnDisk) {
                        for (const F::SplitComponent& c : components) {
                            for (const std::string& obj : objsOfState) {
                                kept[c.name].insert(objOf(obj));
                            }
                        }
                        continue;
                    }
                    std::string position = fileOf(std::string(StringTools::strip(GraphCollect<>::valueUnder(positions, std::string(), state, z3))));
                    if (!onDisk(position)) {
                        position.clear();
                    }
                    const VGComponentSplit split = VGComponentSplit::fromFiles(blend, ibPaths, specs, widths, position);
                    for (const F::SplitComponent& c : components) {
                        const std::vector<std::size_t> triangles = split.split(c.name).stats.trianglesKept;
                        for (std::size_t i = 0; i < objsOfState.size() && i < triangles.size(); ++i) {
                            if (triangles[i] > 0) {
                                kept[c.name].insert(objOf(objsOfState[i]));
                            }
                        }
                    }
                }
                std::map<std::string, ObjSet> unkept;
                for (const F::SplitComponent& c : components) {
                    ObjSet& none = unkept[c.name];
                    for (const std::string& obj : drawn) {
                        if (kept[c.name].count(objOf(obj)) == 0) {
                            none.insert(objOf(obj));
                        }
                    }
                }
                return Value::of(std::move(unkept));
            }));
            for (const F::SplitComponent& c : components) {
                steps.push_back(decide("unkept " + c.name, {"unkept"}, [name = c.name](const auto& in) {
                    const auto& unkept = ref<std::map<std::string, ObjSet>>(in, 0);
                    const auto found = unkept.find(name);
                    return Value::of(found == unkept.end() ? ObjSet{} : found->second);
                }));
            }
            //   hidden: the components none of whose objects the mod draws, or keeps a triangle of: the skin's own draw of each
            //     is hidden
            steps.push_back(decide("hidden", {FixRows, "undrawn", "unkept"}, [rowsOf, drawn, components](const auto& in) {
                const ObjSet& undrawn = ref<ObjSet>(in, 1);
                const auto& unkept = ref<std::map<std::string, ObjSet>>(in, 2);
                std::set<std::string> hidden;
                if (std::none_of(drawn.begin(), drawn.end(), [&](const std::string& obj) { return !rowsOf(objOf(obj)).empty(); })) {
                    return Value::of(std::move(hidden));
                }
                for (const F::SplitComponent& c : components) {
                    const auto none = unkept.find(c.name);
                    if (std::none_of(drawn.begin(), drawn.end(), [&](const std::string& obj) {
                            return !rowsOf(objOf(obj)).empty() && undrawn.count(objOf(obj)) == 0
                                && (none == unkept.end() || none->second.count(objOf(obj)) == 0); })) {
                        hidden.insert(c.modTypeName);
                    }
                }
                return Value::of(std::move(hidden));
            }));
            //   normalLayout: the objects whose section is on the normal-map layout already, as TexRegLayout::readRows reads
            //     it -- the mod's own bindings, else what the parser placed on it by its role (a game file it filled in, or a
            //     recolour by texture hash: a placed diffuse at ps-t1 is the normal-map layout, at ps-t0 the plain one), and
            //     a section calling NNFix itself and no ORFix plain; plainLayout: every other object the mod has;
            //     callsLibrary: the objects whose slot gets the fix library -- all but one on the normal-map layout calling
            //     ORFix itself
            std::vector<ModObj> recolourObjs;
            for (const ModObj& obj : objs) {
                if (obj.first.empty() && obj != Face && std::find(buffers.begin(), buffers.end(), obj) == buffers.end()
                        && std::find(drawn.begin(), drawn.end(), obj.second) == drawn.end() && !isSide(obj)) {
                    recolourObjs.push_back(obj);
                }
            }
            //   ownCallPlain: of the sections calling NNFix itself and no ORFix, those binding something at ps-t2, which the
            //     shift's light map is about to land on
            const auto ownCallPlain = [rowsOf](const ModObj& obj) {
                const std::vector<const CollectedRow*> runs = rowsOf(obj, IniKeywords::Run);
                const auto calls = [&runs](const std::string& path) {
                    return std::any_of(runs.begin(), runs.end(), [&path](const CollectedRow* r) {
                        return StringTools::equalsIgnoreCase(StringTools::strip(r->value), path); });
                };
                return calls(IniKeywords::NNFixPath) && !calls(IniKeywords::ORFixPath);
            };
            steps.push_back(decide("normalLayout", {FixRows}, [rowsOf, drawn, parsed, source, recolourObjs](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 0);
                const auto* files = parsed == nullptr ? nullptr : parsed->find<GIMIClassicParser::Files>(GIMIClassicParser::FilesVar);
                // each placed binding's role: a game file's own, a recolour's from its hash type's name (tex_head_diffuse)
                std::unordered_map<std::string, std::string> placedRoles;
                if (files != nullptr) {
                    for (const GIMIClassicParser::File& file : *files) {
                        placedRoles.emplace(file.reference(source), file.role);
                    }
                }
                for (const ModObj& obj : recolourObjs) {
                    const std::optional<std::string> role = TexRegLayout::roleOf(obj.second);
                    for (const CollectedRow* r : rowsOf(obj, IniKeywords::This)) {
                        placedRoles.emplace(std::string(StringTools::strip(r->value)), role.value_or(""));
                    }
                }
                ObjSet normal;
                for (const std::string& obj : drawn) {
                    if (TexRegLayout::readRows(rows, objOf(obj), TexRegLayout::registers(), false, placedRoles).normalMap) {
                        normal.insert(objOf(obj));
                    }
                }
                return Value::of(std::move(normal));
            }));
            steps.push_back(decide("plainLayout", {FixRows, "normalLayout"}, [rowsOf, drawn](const auto& in) {
                const ObjSet& normal = ref<ObjSet>(in, 1);
                ObjSet plain;
                for (const std::string& obj : drawn) {
                    if (!rowsOf(objOf(obj)).empty() && normal.count(objOf(obj)) == 0) {
                        plain.insert(objOf(obj));
                    }
                }
                return Value::of(std::move(plain));
            }));
            steps.push_back(decide("ownCallPlain", {FixRows}, [rowsOf, drawn, ownCallPlain](const auto&) {
                ObjSet plain;
                for (const std::string& obj : drawn) {
                    if (ownCallPlain(objOf(obj)) && !rowsOf(objOf(obj), "ps-t2").empty()) {
                        plain.insert(objOf(obj));
                    }
                }
                return Value::of(std::move(plain));
            }));
            steps.push_back(decide("callsLibrary", {FixRows, "normalLayout"}, [rowsOf, drawn](const auto& in) {
                const ObjSet& normal = ref<ObjSet>(in, 1);
                ObjSet calls;
                for (const std::string& obj : drawn) {
                    const std::vector<const CollectedRow*> runs = rowsOf(objOf(obj), IniKeywords::Run);
                    if (normal.count(objOf(obj)) == 0 || std::none_of(runs.begin(), runs.end(), [](const CollectedRow* r) {
                            return StringTools::equalsIgnoreCase(StringTools::strip(r->value), IniKeywords::ORFixPath); })) {
                        calls.insert(objOf(obj));
                    }
                }
                return Value::of(std::move(calls));
            }));
            //   byName: the objects whose bound resources' NAMES can be believed (TexRegLayout::Reading::named) -- each binding
            //     then goes where its name says, in the layout the object reads as (`byName plainLayout`, `byName normalLayout`):
            //     a mod dumped from the game binds its textures in the game's order, which the shift by position would misread
            steps.push_back(decide("byName", {FixRows}, [drawn](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 0);
                ObjSet named;
                for (const std::string& obj : drawn) {
                    if (TexRegLayout::readRows(rows, objOf(obj), TexRegLayout::registers(), false).named) {
                        named.insert(objOf(obj));
                    }
                }
                return Value::of(std::move(named));
            }));
            for (const std::string layout : {"plainLayout", "normalLayout"}) {
                steps.push_back(decide("byName " + layout, {"byName", layout}, [](const auto& in) {
                    const ObjSet& named = ref<ObjSet>(in, 0);
                    const ObjSet& onLayout = ref<ObjSet>(in, 1);
                    ObjSet both;
                    for (const ModObj& obj : named) {
                        if (onLayout.count(obj) > 0) {
                            both.insert(obj);
                        }
                    }
                    return Value::of(std::move(both));
                }));
            }
            //   seeThrough: per object, the mod's draws (`drawindexed` values) its TexFx mask (the object's first file at ps-t69)
            //     marks see-through -- most of the range's vertices on a mask code of 1-254 at their first UV. Only where the
            //     object binds one ib and the mod one texcoord (a merged master's ranges belong to each variant's ib); a file
            //     that cannot be read marks nothing. A component with SplitComponent::seeThrough blends them (`seeThrough`)
            const bool anySeeThrough = std::any_of(components.begin(), components.end(), [](const F::SplitComponent& c) {
                return c.seeThrough > 0.0f; });
            const std::string SeeThrough = "seeThrough";
            using SeeThroughDraws = std::map<std::string, std::set<std::string>>;
            if (anySeeThrough) {
                steps.push_back(decide(SeeThrough, {FixRows}, [rowsOf, ibOf, fileOf, iniFile, adoptedRefs, drawn, Texcoord](const auto&) {
                    SeeThroughDraws found;
                    const auto oneValue = [](const std::vector<const CollectedRow*>& rows) -> std::optional<std::string> {
                        std::optional<std::string> value;
                        for (const CollectedRow* r : rows) {
                            const std::string v(StringTools::strip(r->value));
                            if (value.has_value() && !StringTools::equalsIgnoreCase(*value, v)) {
                                return std::nullopt;
                            }
                            value = v;
                        }
                        return value;
                    };
                    const std::optional<std::string> texcoordValue = oneValue(rowsOf(Texcoord, IniKeywords::Vb1));
                    if (iniFile == nullptr || !texcoordValue.has_value()) {
                        return Value::of(std::move(found));
                    }
                    const std::string texcoord = fileOf(*texcoordValue);
                    int stride = 0;
                    for (const auto& [key, val] : iniFile->resourceKVPs(*texcoordValue, adoptedRefs()).value_or(std::vector<std::pair<std::string, std::string>>{})) {
                        if (StringTools::equalsIgnoreCase(key, IniKeywords::Stride)) {
                            try {
                                stride = std::stoi(std::string(StringTools::strip(val)));
                            } catch (const std::exception&) {
                                stride = 0;
                            }
                        }
                    }
                    const std::vector<std::pair<std::string, std::string>> layout = F::texcoordLayout(stride);
                    if (texcoord.empty() || stride != (layout.size() > 2 ? 20 : 12)) {
                        return Value::of(std::move(found));
                    }
                    for (const std::string& obj : drawn) {
                        const std::optional<std::string> ibValue = oneValue(rowsOf(objOf(obj), IniKeywords::Ib));
                        std::string mask;
                        for (const CollectedRow* r : rowsOf(objOf(obj), IniKeywords::PsT69)) {
                            mask = fileOf(std::string(StringTools::strip(r->value)));
                            if (!mask.empty()) {
                                break;
                            }
                        }
                        if (!ibValue.has_value() || StringTools::equalsIgnoreCase(*ibValue, IniKeywords::Null) || mask.empty()) {
                            continue;
                        }
                        try {
                            const auto [ib, width] = ibOf(obj, std::nullopt);
                            TextureFile maskFile(mask);
                            maskFile.open();
                            const long long w = maskFile.getWidth(), h = maskFile.getHeight();
                            std::vector<std::unique_ptr<BufElementType>> elements;
                            for (const auto& [semantic, format] : layout) {
                                elements.push_back(std::make_unique<BufElementType>(semantic, format, VbFile::parseFormatName(format)));
                            }
                            TexcoordFile uvs(texcoord, std::move(elements), "TEXCOORD");
                            std::vector<double> us = uvs.column("TEXCOORD", 0), vs = uvs.column("TEXCOORD", 1);
                            const std::size_t vertices = us.size();
                            const DrawUVCoverage coverage(IbFile(ib, width).getIndices(), std::move(us), std::move(vs), vertices);
                            if (ib.empty() || w <= 0 || h <= 0) {
                                continue;
                            }
                            for (const CollectedRow* r : rowsOf(objOf(obj), IniKeywords::DrawIndexed)) {
                                const std::optional<IniParseData::DrawRange> range = IniParseData::drawRangeOf(r->value);
                                if (!range.has_value()) {
                                    continue;
                                }
                                const DrawUVCoverage::Count count = coverage.count(range->second, range->first, w, h, [&maskFile](long long x, long long y) {
                                    const int red = maskFile.getPixel(static_cast<int>(x), static_cast<int>(y)).red;
                                    return red >= 1 && red <= 254;
                                });
                                if (count.vertices > 0 && count.matched * 2 > count.vertices) {
                                    found[obj].insert(std::string(StringTools::strip(r->value)));
                                }
                            }
                        } catch (const std::exception&) {
                            continue;
                        }
                    }
                    return Value::of(std::move(found));
                }));
            }
            //   ...and an undrawn object's lines go
            for (const std::string& obj : drawn) {
                steps.push_back(named(run, "undrawnLines", std::make_unique<GraphFilter<>>(std::vector<GraphId>{graph(objOf(obj))},
                    [var, obj](const auto&, const auto&, std::size_t) {
                        const Value* undrawn = var("undrawn");
                        const ObjSet* set = undrawn == nullptr ? nullptr : undrawn->as<ObjSet>();
                        return set == nullptr || set->count(objOf(obj)) == 0;
                    })));
            }
            //   ...and each recolour by texture hash's own section -- the objects the parser classified besides the drawn ones,
            //   her buffers and her face: the parser bound it on its object (GIMIClassicParser::Table::bindRecolours), and the
            //   skin has no counterpart of its hash
            {
                std::vector<GraphId> overrides;
                for (const ModObj& obj : objs) {
                    if (obj.first.empty() && obj != Face && std::find(buffers.begin(), buffers.end(), obj) == buffers.end()
                            && std::find(drawn.begin(), drawn.end(), obj.second) == drawn.end() && !isSide(obj)) {
                        overrides.push_back(graph(obj));
                    }
                }
                auto remove = std::make_unique<GraphFilter<>>(std::move(overrides), [](const auto&, const auto&, std::size_t) { return false; });
                remove->removeEmptied = true;
                steps.push_back(named(run, "overrides", std::move(remove)));
            }
            // ...and a file with none of her buffers writes nothing -- before anything is built for it
            steps.push_back(gate(named(run, "writeNothing", std::make_unique<GraphGroupRemove<>>()), "noBuffers"));

            // 1. each game file the parser referenced, declared once over every object naming it; then each resource an adopted
            //    section binds
            steps.push_back(declareDownloads(run, parser));

            // 3. THE SPLIT: each of her objects onto the slot of every component drawing it, in its own .ini; her buffers, her
            //    vertex limit and her face onto each such component's own, in every .ini it draws in
            {
                Remap::RemapList remap;
                for (const std::string& obj : drawn) {
                    std::vector<Remap::RemapTarget> to;
                    for (const F::SplitComponent& c : components) {
                        to.emplace_back(graph(slotOf(c, obj), groupOf.at(obj)), keepName);
                    }
                    remap.emplace_back(graph(objOf(obj)), std::move(to));
                }
                for (const ModObj& buffer : buffers) {
                    std::vector<Remap::RemapTarget> to;
                    for (const F::SplitComponent& c : components) {
                        for (long long group : groupsOf(c)) {
                            to.emplace_back(graph(own(c, buffer), group), keepName);
                        }
                    }
                    remap.emplace_back(graph(buffer), std::move(to));
                }
                std::vector<Remap::RemapTarget> faces;
                for (const F::SplitComponent& c : components) {
                    if (c.face) {
                        for (long long group : groupsOf(c)) {
                            faces.emplace_back(graph(own(c, Face), group), keepName);
                        }
                    }
                }
                remap.emplace_back(graph(Face), std::move(faces));
                for (const ModObj& side : sides) {
                    remap.emplace_back(graph(side), std::vector<Remap::RemapTarget>{Remap::RemapTarget(graph(side), keepName)});
                }
                steps.push_back(named(run, "split", std::make_unique<Remap>(std::move(remap))));
            }
            //    ...and each component's slot and copies gone from the file of each object it keeps no triangle of (`unkept`)
            for (const F::SplitComponent& c : components) {
                for (const std::string& obj : drawn) {
                    const long long g = groupOf.at(obj);
                    std::vector<GraphId> ids = {graph(slotOf(c, obj), g)};
                    for (const ModObj& buffer : buffers) {
                        ids.push_back(graph(own(c, buffer), g));
                    }
                    if (c.face) {
                        ids.push_back(graph(own(c, Face), g));
                    }
                    auto remove = std::make_unique<GraphFilter<>>(std::move(ids), [](const auto&, const auto&, std::size_t) { return false; });
                    remove->removeEmptied = true;
                    steps.push_back(gate(named(run, "unkept", std::move(remove)), "unkept " + c.name, objOf(obj)));
                }
            }

            //    ...and each binding of an object whose names can be believed (`byName`) put where its name says, in the layout
            //    it reads as -- in the plain one its normal map dropped (the shift up gives it the flat one)
            {
                const auto onEverySlot = [&components, slotOf](const std::string& obj, const std::vector<PartEdit*>& edits) {
                    std::map<ModObj, std::vector<PartEdit*>> perSlot;
                    for (const F::SplitComponent& c : components) {
                        perSlot[slotOf(c, obj)] = edits;
                    }
                    return perSlot;
                };
                const std::vector<PartEdit*> plain = {reg(std::make_unique<RegRemove<>>(TexRegLayout::removeNormalMap(TexRegLayout::registers()))),
                    reg(std::make_unique<RegRemap<>>(TexRegLayout::byName(TexRegLayout::fixLibraryRoles(false), TexRegLayout::registers())))};
                const std::vector<PartEdit*> normalMapped = {
                    reg(std::make_unique<RegRemap<>>(TexRegLayout::byName(TexRegLayout::fixLibraryRoles(true), TexRegLayout::registers())))};
                for (const std::string& obj : drawn) {
                    steps.push_back(gate(onObj("byName", obj, onEverySlot(obj, plain)), "byName plainLayout", objOf(obj)));
                    steps.push_back(gate(onObj("byName", obj, onEverySlot(obj, normalMapped)), "byName normalLayout", objOf(obj)));
                }
            }

            // 4. on each slot reading a normal map: her light map bands onto the skin's, gated by the diffuse beside it, and her
            //    diffuse edited (Table::diffuseEdits) -- the bands first: their gate reads the diffuse as the mod painted it; then
            //    each texture up a slot (the diffuse also at ps-t0, for the normal map to replace) and a flat normal map at ps-t0
            std::vector<F::SplitComponent> normal;
            for (const F::SplitComponent& c : components) {
                if (c.normalMap) {
                    normal.push_back(c);
                }
            }
            const auto bandSlots = [&normal, &groupOf, graph, slotOf](const std::string& obj) {
                std::vector<GraphId> slots;                 // one texture, edited ONCE
                for (const F::SplitComponent& c : normal) {
                    slots.push_back(graph(slotOf(c, obj), groupOf.at(obj)));
                }
                return slots;
            };
            //    the bands read where the mod's section has its diffuse and light map: the plain layout's registers, or (a section
            //    on the source's own normal-map layout: the decision `normalLayout`) the normal-map layout's
            const std::vector<std::pair<std::string, bool>> bandLayouts = {{"plainLayout", false}, {"normalLayout", true}};
            if (!table.bands.empty()) {
                for (const std::string& obj : drawn) {
                  for (const auto& [layout, normalMapLayout] : bandLayouts) {
                    const std::vector<GraphId> slots = bandSlots(obj);
                    if (slots.empty() || (!table.bandObjs.empty()
                            && std::find(table.bandObjs.begin(), table.bandObjs.end(), obj) == table.bandObjs.end())) {
                        continue;
                    }
                    const TexRegLayout::Roles roles = TexRegLayout::fixLibraryRoles(normalMapLayout);
                    const long long group = groupOf.at(obj);
                    // a gated move applies only where the diffuse is read, as in the merge: with no guide (a section
                    // binding no diffuse, a failed download) a gate cannot be decided, and only the ungated moves apply
                    auto band = std::make_shared<MaterialBandRemapFilter>(table.bands, "", 3, /*passUnguided*/ false);
                    const GraphId diffuse(group, "", obj + "DiffuseGuide"), lightMap(group, "", obj + "LightMapBands");
                    // not BC7-compressed: the alpha is a band SELECTOR, which a lossy block format moves
                    auto editor = std::make_shared<TexEditor>(std::vector<TexEditor::Filter>{[band](TextureFile& texture) { band->transform(texture); }},
                                                              false, true);
                    auto* identity = run.keep(std::make_unique<ResIdentity<>>(diffuse, TemplateFixer::resEditConfig()));
                    identity->resType = "diffuse";
                    auto* replace = run.keep(std::make_unique<TexReplace<>>(GraphId(group, "", obj + "RemapTexLightMap"), editor,
                        TemplateFixer::resEditConfig(), "resourceRemapTexEdit", "LightMap"));
                    replace->modObj = obj;
                    auto* builder = run.keep(std::make_unique<TexGuideGroupResBuilder>(obj + "Bands", "diffuse",
                        std::vector<std::shared_ptr<BaseTexFilter>>{band}, iniFile));
                    // the light map first: a collect's groups start from its first type, and the diffuse is optional (a
                    // section binding no diffuse still has its ungated moves applied)
                    GroupCollector::ByGraph<GroupCollector::ByGraph<std::string>> srcRegs;
                    for (const GraphId& slot : slots) {
                        srcRegs[lightMap][slot] = roles.lightMap;
                    }
                    for (const GraphId& slot : slots) {
                        srcRegs[diffuse][slot] = roles.diffuse;
                    }
                    GroupCollector::ByGraph<tsl::ordered_map<std::string, GroupCollector::ResEdit*>> resEdits;
                    resEdits[lightMap] = {{"bands", replace}};
                    resEdits[diffuse] = {{"bands", identity}};
                    auto collect = std::make_unique<GroupCollector>(std::vector<std::string>{"bands"}, std::move(srcRegs), std::move(resEdits),
                        tsl::ordered_map<std::string, GroupCollector::GroupedResBuilder*>{{"bands", builder}},
                        [](const std::string& sectionName) { return sectionName; }, 0);
                    collect->optionalResTypes.insert(diffuse);
                    collect->inputResTypes.insert(diffuse);
                    collect->perFileResTypes.insert(lightMap);
                    steps.push_back(gate(named(run, "texEdits", std::move(collect)), layout, objOf(obj)));
                  }
                }
            }
            //    ...and the diffuse edited where the mod's section has it, in the same two layouts
            for (const std::string& obj : drawn) {
              for (const auto& [layout, normalMapLayout] : bandLayouts) {
                const auto edit = table.diffuseEdits.find(obj);
                const std::vector<GraphId> slots = bandSlots(obj);
                if (edit == table.diffuseEdits.end() || slots.empty()) {
                    continue;
                }
                auto editor = std::make_shared<TexEditor>(edit->second, table.diffuseEditsCompressed, true);
                auto* replace = run.keep(std::make_unique<TexReplace<>>(GraphId(groupOf.at(obj), "", obj + "RemapTexDiffuse"), editor,
                    TemplateFixer::resEditConfig(), "resourceRemapTexEdit", "Diffuse"));
                replace->modObj = obj;
                auto collect = std::make_unique<Collector>();
                for (const GraphId& slot : slots) {
                    collect->srcRegs.emplace(slot, TexRegLayout::fixLibraryRoles(normalMapLayout).diffuse);
                }
                collect->resEdits = {{obj, replace}};
                steps.push_back(gate(named(run, "texEdits", std::move(collect)), layout, objOf(obj)));
              }
            }
            //    ...each slot onto the layout it reads, per source object: a section on the plain layout (`plainLayout`), on a
            //    slot reading a normal map, has each texture up a slot (the diffuse also at ps-t0, for the normal map to
            //    replace) and the flat normal map at ps-t0; a section on the normal-map layout (`normalLayout`), on a slot that
            //    reads none, has its normal map dropped and the other two down a slot; and either way the mod's TexFx calls go
            //    onto the variant the slot reads; a section on the normal-map layout binding no normal map of its own, on a
            //    slot reading one, gets the flat one there (a marker filled where ps-t0 is missing, and only the marker
            //    collected, so a normal map of the mod's own is never replaced)
            {
                PartEdit* up = reg(std::make_unique<RegRemap<>>(std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>>{
                    RegRemap<>::renameRule("ps-t1", {"ps-t2"}), RegRemap<>::renameRule("ps-t0", {"ps-t0", "ps-t1"})}));
                //    (down is the normal-map layout moved by position onto the plain one: TexRegLayout::shift)
                const TexRegLayout::Shift downShift = TexRegLayout::shift(TexRegLayout::fixLibraryRoles(true), TexRegLayout::fixLibraryRoles(false));
                std::vector<PartEdit*> down;
                for (const std::string& removed : downShift.removed) {
                    down.push_back(reg(RegRemove<>::of(removed)));
                }
                std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>> downMoves;
                for (const auto& [from, to] : downShift.moves) {
                    downMoves.push_back(RegRemap<>::renameRule(from, {to}));
                }
                down.push_back(reg(std::make_unique<RegRemap<>>(std::move(downMoves))));
                std::map<bool, std::vector<PartEdit*>> texFx;
                for (bool normalMap : {true, false}) {
                    for (auto& edit : TexFxLayout::switches(normalMap)) {
                        texFx[normalMap].push_back(reg(std::move(edit)));
                    }
                }
                const auto onSlots = [&components, slotOf](const std::string& obj, bool normalMap, const std::vector<PartEdit*>& edits) {
                    std::map<ModObj, std::vector<PartEdit*>> perSlot;
                    for (const F::SplitComponent& c : components) {
                        if (c.normalMap == normalMap) {
                            perSlot[slotOf(c, obj)] = edits;
                        }
                    }
                    return perSlot;
                };
                //    one flat normal map per component, whichever objects' slots bind it
                std::map<std::string, TexCreate<>*> flatNormalMaps;
                for (const F::SplitComponent& c : normal) {
                    flatNormalMaps[c.name] = run.keep(std::make_unique<TexCreate<>>(GraphId(0, c.name, "NormalMapRemapTex"), "NormalMap",
                        std::make_shared<TexCreator>(1024, 1024, table.flatNormalMap, true, true), TemplateFixer::resEditConfig()));
                }
                const std::string flatMarker = "RemapFlatNormalMap";
                auto* markFill = run.keep(std::make_unique<RegFillMissing<>>("ps-t0",
                    RegFillMissing<>::makeFillMissing("ps-t0", flatMarker, true), RegFillMissingMode::TopdownCover, false, false,
                    std::nullopt, true));
                PartEdit* markMissing = run.keep(std::make_unique<GraphPartEdit<>>(markFill));
                PartEdit* dropOwnLightMap = reg(RegRemove<>::of("ps-t2"));
                for (const std::string& obj : drawn) {
                    steps.push_back(gate(onObj("ownCallPlain", obj, onSlots(obj, true, {dropOwnLightMap})), "ownCallPlain", objOf(obj)));
                    steps.push_back(gate(onObj("shift", obj, onSlots(obj, true, {up})), "plainLayout", objOf(obj)));
                    steps.push_back(gate(onObj("shift", obj, onSlots(obj, false, down)), "normalLayout", objOf(obj)));
                    for (const F::SplitComponent& c : normal) {
                        auto collect = std::make_unique<Collector>();
                        collect->srcRegs.emplace(graph(slotOf(c, obj), groupOf.at(obj)), "ps-t0");
                        collect->resEdits = {{c.name, flatNormalMaps.at(c.name)}};
                        steps.push_back(gate(named(run, "normalMap", std::move(collect)), "plainLayout", objOf(obj)));
                    }
                    steps.push_back(gate(onObj("normalMap", obj, onSlots(obj, true, {markMissing})), "normalLayout", objOf(obj)));
                    for (const F::SplitComponent& c : normal) {
                        const GraphId slot = graph(slotOf(c, obj), groupOf.at(obj));
                        auto collect = std::make_unique<Collector>();
                        collect->srcRegs.emplace(slot, "ps-t0");
                        collect->resPredicates[slot] = [flatMarker](const std::string&, const std::string& value, const Collector::IterData&) {
                            return StringTools::strip(value) == flatMarker; };
                        collect->resEdits = {{c.name, flatNormalMaps.at(c.name)}};
                        steps.push_back(gate(named(run, "normalMap", std::move(collect)), "normalLayout", objOf(obj)));
                    }
                    steps.push_back(gate(onObj("texFxLayout", obj, onSlots(obj, true, texFx[true])), "plainLayout", objOf(obj)));
                    steps.push_back(gate(onObj("texFxLayout", obj, onSlots(obj, false, texFx[false])), "normalLayout", objOf(obj)));
                }
            }

            //    ...and the mod's TexFx lines off each slot whose shader TexFx does not serve (SplitComponent::dropTexFx): its
            //    calls, and the mask and pattern they read at ps-t69 / ps-t70
            {
                PartEdit* drop = reg(std::make_unique<RegRemove<>>(std::vector<std::pair<std::string, std::optional<RegRemove<>::RemoveKeyCheck>>>{
                    {IniKeywords::PsT69, std::nullopt}, {IniKeywords::PsT70, std::nullopt},
                    {IniKeywords::Run, RegRemove<>::RemoveKeyCheck([](long long, const std::string& value) { return TexFxLayout::isCall(value); })}}));
                std::map<ModObj, std::vector<PartEdit*>> perSlot;
                for (const F::SplitComponent& c : components) {
                    if (c.dropTexFx) {
                        for (const ModObj& slot : slotsOf(c)) {
                            perSlot[slot] = {drop};
                        }
                    }
                }
                if (!perSlot.empty()) {
                    steps.push_back(everyGroup("dropTexFx", std::move(perSlot)));
                }
            }

            // 5. THE BUFFERS SPLIT, one set per state of the mod's toggles: per component, the mod's blend, texcoord, position
            //    (but where the component draws every vertex) and each object's ib, written for that component alone. The split
            //    reads every object's ib of the state -- a component keeps the vertices of all its triangles
            for (const F::SplitComponent& c : components) {
                for (const std::string& obj : drawn) {
                    const long long g = groupOf.at(obj);
                    GroupCollector::ByGraph<GroupCollector::ByGraph<std::string>> srcRegs;
                    GroupCollector::ByGraph<tsl::ordered_map<std::string, GroupCollector::ResEdit*>> resEdits;
                    std::vector<std::tuple<ModObj, std::string, std::string>> kinds = {
                        {Blend, IniKeywords::Vb1, "blend"}, {Texcoord, IniKeywords::Vb1, "texcoord"}};
                    if (!c.negativeIndex) {
                        kinds.emplace_back(Position, IniKeywords::Vb0, "position");
                    }
                    for (const auto& [shared, bufReg, kind] : kinds) {
                        const GraphId rt(g, c.name, "Remap" + std::string(1, static_cast<char>(std::toupper(kind[0]))) + kind.substr(1));
                        srcRegs[rt] = {{graph(own(c, shared), g), bufReg}};
                        // named after the component: several components draw one object's file, each its own buffers; the
                        // texcoord at the component's width (SplitComponent::texcoordStride)
                        BaseResEdit<>::ResEditConfig config = (kind == "texcoord" && c.texcoordStride != 0)
                            ? TemplateFixer::resEditConfig({{IniKeywords::Stride, std::to_string(c.texcoordStride)}}) : TemplateFixer::resEditConfig();
                        resEdits[rt] = {{c.name, run.keep(std::make_unique<BufReplace<>>(rt, std::move(config), kind,
                                                                                          std::optional<std::string>(c.name)))}};
                    }
                    //    the split ib is written 32-bit, whatever width the mod's was (a 16-bit ib's section says otherwise)
                    const GraphId ibRt(g, c.name, obj + "RemapIB");
                    BaseResEdit<>::ResEditConfig ibConfig = TemplateFixer::resEditConfig({{IniKeywords::Format, IniKeywords::FormatR32UInt}});
                    ibConfig.filePerSection = true;
                    srcRegs[ibRt] = {{graph(slotOf(c, obj), g), IniKeywords::Ib}};
                    resEdits[ibRt] = {{c.name, run.keep(std::make_unique<BufReplace<>>(ibRt, std::move(ibConfig), "ib",
                                                                                            std::optional<std::string>(c.name + TextTools::capitalize(obj))))}};
                    //    each texcoord line resized to the component's width first, when it has one
                    VGSplitGroupConfig::LineEdit line = table.splitTexcoordLine;
                    if (c.texcoordStride != 0) {
                        line = [edit = table.splitTexcoordLine, width = static_cast<std::size_t>(c.texcoordStride)](const ByteVec& texcoord) {
                            ByteVec resized = VGComponentSplit::fitTexcoordLine(texcoord, width, false, false);
                            return edit ? edit(resized) : resized;
                        };
                    }
                    //    its position moved by its offset (not one moved only with the game's face, where the mod hides that face)
                    const auto resolve = [ibOf, drawn, specs, components, name = c.name, line, z3, var, offset = c.offset,
                                          pushAway = c.pushAway, mirrored = !c.mirroredObjs.empty(),
                                          mirrorOffset = c.mirrorOffset, mirrorBackUV = c.mirrorBackUV,
                                          innerOutlineObjs = c.innerOutlineObjs](const Z3Predicate* query) {
                        std::optional<Z3Predicate> local;
                        if (query != nullptr && z3 != nullptr) {
                            local = GroupCollector::combineQueries(*query, Z3Predicate::trueValue(*z3), z3);
                        }
                        VGSplitGroupConfig config;
                        config.component = name;
                        config.specs = specs;
                        std::vector<std::string> objsOfState;
                        for (const std::string& o : drawn) {
                            const auto [file, width] = ibOf(o, local);
                            if (file.empty()) {
                                continue;
                            }
                            objsOfState.push_back(o);
                            config.ibPaths.push_back(file);
                            if (width != 4) {
                                config.ibBytesPerIndex[file] = width;
                            }
                        }
                        //    every component's mirrored inner layer, by the position of its objects in this state's ibs (each
                        //    component's split reads every spec); this component's twins turned round and set back
                        for (VGComponentSpec& spec : config.specs) {
                            for (const F::SplitComponent& other : components) {
                                if (other.name != spec.name || other.mirroredObjs.empty()) {
                                    continue;
                                }
                                spec.mirrorBackedReach = other.mirrorBackedReach;
                                for (std::size_t i = 0; i < objsOfState.size(); ++i) {
                                    if (std::find(other.mirroredObjs.begin(), other.mirroredObjs.end(), objsOfState[i]) != other.mirroredObjs.end()) {
                                        spec.mirroredIbs.push_back(i);
                                    }
                                }
                            }
                        }
                        if (mirrored) {
                            config.mirrorLineEdit = [mirrorOffset](const ByteVec& position) {
                                return VGComponentSplit::mirrorPositionLine(position, mirrorOffset); };
                            config.mirrorOffset = mirrorOffset;
                            config.mirrorBackUV = mirrorBackUV;
                        }
                        //    no outline on the inner layers of its innerOutlineObjs drawn in this state, by their position in its ibs
                        for (std::size_t i = 0; i < objsOfState.size(); ++i) {
                            if (std::find(innerOutlineObjs.begin(), innerOutlineObjs.end(), objsOfState[i]) != innerOutlineObjs.end()) {
                                config.innerOutlineIbs.push_back(i);
                            }
                        }
                        if (!config.innerOutlineIbs.empty()) {
                            config.innerOutline = InnerLayerOutline();
                        }
                        config.texcoordLineEdit = line;
                        const Value* skips = var("skipsGameFace");
                        const bool skipsGameFace = skips != nullptr && skips->as<bool>() != nullptr && *skips->as<bool>();
                        if (offset.has_value() && !(offset->onlyWithGameFace && skipsGameFace)) {
                            config.positionLineEdit = [o = *offset](const ByteVec& position) {
                                return VGComponentSplit::offsetPositionLine(position, o.offset, o.fade);
                            };
                        }
                        config.pushAway = pushAway;
                        return config;
                    };
                    std::string objName = obj;
                    objName[0] = static_cast<char>(std::toupper(objName[0]));
                    auto* builder = run.keep(std::make_unique<VGSplitGroupResBuilder>(source + toModName + c.name + objName + "Buffers",
                        VGSplitGroupResBuilder::ConfigResolver(resolve), iniFile));
                    auto collect = std::make_unique<GroupCollector>(std::vector<std::string>{c.name}, std::move(srcRegs), std::move(resEdits),
                        tsl::ordered_map<std::string, GroupCollector::GroupedResBuilder*>{{c.name, builder}},
                        [](const std::string& sectionName) { return sectionName; }, 0);
                    steps.push_back(named(run, "bufferSplit", std::move(collect)));
                }
            }
            //    ...and how many vertices each component keeps (the largest state's), read off the groups registered above
            const auto splitsOf = [iniFile](const std::string& component) {
                std::vector<std::pair<const VGSplitGroupResource*, VGComponentBuffers>> found;
                for (const auto& group : iniFile == nullptr ? std::vector<std::shared_ptr<IniGroupedResource>>{} : iniFile->getGroupedResources()) {
                    const auto* split = dynamic_cast<const VGSplitGroupResource*>(group.get());
                    if (split == nullptr || split->config.component != component) {
                        continue;
                    }
                    if (std::optional<VGComponentBuffers> buffers = split->split()) {
                        found.emplace_back(split, std::move(*buffers));
                    }
                }
                return found;
            };
            for (const F::SplitComponent& c : components) {
                steps.push_back(decide("kept " + c.name, {}, [splitsOf, name = c.name](const auto&) -> std::optional<Value> {
                    std::optional<long long> most;
                    for (const auto& [group, buffers] : splitsOf(name)) {
                        const long long kept = static_cast<long long>(buffers.stats.keptVertices);
                        most = std::max(most.value_or(kept), kept);
                    }
                    return most.has_value() ? std::optional<Value>(Value::of(*most)) : std::nullopt;
                }));
                steps.push_back(decide("draw " + c.name, {"kept " + c.name}, [](const auto& in) -> std::optional<Value> {
                    const long long* count = in.empty() || in[0] == nullptr ? nullptr : in[0]->template as<long long>();
                    return count == nullptr ? std::nullopt : std::optional<Value>(Value::of(std::to_string(*count) + ",0"));
                }));
            }
            //    ...and each numbered draw of the mod's (`drawindexed = <count>, <first>, <base>`, eg. a toggled part) moved onto
            //    the component's split index buffer of the state it draws in (`local`): it keeps only some of the object's
            //    triangles, and in a merged master each variant's own
            const auto remapRange = [ibOf, splitsOf](const std::string& obj, const std::string& component, const std::string& old,
                                                     const std::optional<Z3Predicate>& local) -> std::string {
                const std::optional<IniParseData::DrawRange> numbered = IniParseData::drawRangeOf(old);
                const std::string file = ibOf(obj, local).first;
                if (!numbered.has_value()) {
                    return old;
                }
                for (const auto& [group, buffers] : splitsOf(component)) {
                    const std::vector<std::string>& ibPaths = group->config.ibPaths;
                    const auto at = std::find(ibPaths.begin(), ibPaths.end(), file);
                    if (at == ibPaths.end()) {
                        continue;
                    }
                    const auto [count, first] = IbFile::remapDrawRange(static_cast<std::size_t>(numbered->first),
                        static_cast<std::size_t>(numbered->second), buffers.keptTriangleIds[static_cast<std::size_t>(at - ibPaths.begin())]);
                    // every field past the first two kept, as the mod wrote it
                    std::string remapped = std::to_string(count) + ", " + std::to_string(first);
                    std::size_t start = 0;
                    for (std::size_t field = 0; start <= old.size(); ++field) {
                        const std::size_t end = std::min(old.find(',', start), old.size());
                        if (field >= 2) {
                            remapped += ", " + std::string(StringTools::strip(std::string_view(old).substr(start, end - start)));
                        }
                        start = end + 1;
                    }
                    return remapped;
                }
                return old;
            };
            //    (a see-through draw is a `run =` of its own CustomShader, named after the component and the remapped range)
            const auto seeThroughShader = [](const F::SplitComponent& c, const std::string& remapped) {
                std::string suffix;
                for (char ch : remapped) {
                    if (ch >= '0' && ch <= '9') {
                        suffix += ch;
                    } else if (ch == ',' && !suffix.empty() && suffix.back() != '_') {
                        suffix += '_';
                    }
                }
                return IniKeywords::CustomShader + c.modTypeName + IniKeywords::Remap + "SeeThrough" + suffix;
            };
            //    ...the see-through ones (`seeThrough`) first, each drawn by a `run =` of its CustomShader in place
            for (const F::SplitComponent& c : components) {
                if (c.seeThrough <= 0.0f) {
                    continue;
                }
                for (const std::string& obj : drawn) {
                    PartEdit* reroute = reg(std::make_unique<RegAnchorAdd<>>(std::vector<std::string>{IniKeywords::DrawIndexed},
                        [var, remapRange, seeThroughShader, obj, c, SeeThrough](const std::string&, const std::string& value)
                                -> std::optional<std::vector<std::pair<std::string, std::string>>> {
                            const Value* decided = var(SeeThrough);
                            const auto* found = decided == nullptr ? nullptr : decided->as<SeeThroughDraws>();
                            const auto draws = found == nullptr ? SeeThroughDraws::const_iterator() : found->find(obj);
                            if (found == nullptr || draws == found->end() || draws->second.count(std::string(StringTools::strip(value))) == 0) {
                                return std::nullopt;
                            }
                            return std::vector<std::pair<std::string, std::string>>{
                                {IniKeywords::Run, seeThroughShader(c, remapRange(obj, c.name, std::string(StringTools::strip(value)), std::nullopt))}};
                        }, RegAnchorAdd<>::Placement::Replace));
                    steps.push_back(onObj(SeeThrough, obj, {{slotOf(c, obj), {reroute}}}));
                }
            }
            {
                std::vector<ObjGroupEdit::IniEdits> perGroup(drawn.size());
                for (const std::string& obj : drawn) {
                    for (const F::SplitComponent& c : components) {
                        //    each part's draws, every one remapped through the ib of the state the part runs under
                        auto ranges = std::make_unique<RegBranchAdd<>>([remapRange, obj, name = c.name, z3](const Z3Predicate& query,
                                                                                                           const RegBranchAdd<>::IterData& part) {
                            RegBranchAdd<>::Branch branch;
                            const std::vector<std::string> olds = part.part == nullptr ? std::vector<std::string>{}
                                                                                       : part.part->getVals(IniKeywords::DrawIndexed);
                            if (olds.empty() || z3 == nullptr) {
                                return branch;
                            }
                            const std::optional<Z3Predicate> local = GroupCollector::combineQueries(query, Z3Predicate::trueValue(*z3), z3);
                            std::vector<std::string> remapped;
                            for (const std::string& old : olds) {
                                remapped.push_back(remapRange(obj, name, std::string(StringTools::strip(old)), local));
                            }
                            branch.key = part.sectionName + ";" + std::to_string(part.part->id());
                            branch.perOccurrence = {{IniKeywords::DrawIndexed, std::move(remapped)}};
                            return branch;
                        });
                        ObjGroupEdit::IniEdits& edits = perGroup[static_cast<std::size_t>(groupOf.at(obj))];
                        edits.edits[slotOf(c, obj)] = {graphPart(std::move(ranges))};
                        edits.trackKeys[slotOf(c, obj)] = false;
                    }
                }
                steps.push_back(perGroupStep(run, "drawRanges", std::move(perGroup)));
            }
            //    ...and each see-through draw's CustomShader, in the .ini of the object it draws: the remapped range blended into
            //    the colour target by SplitComponent::seeThrough, every other target left as it was under the part
            for (const std::string& obj : anySeeThrough ? drawn : std::vector<std::string>{}) {
                auto create = std::make_unique<GraphCreate<>>(GraphId(groupOf.at(obj), "", SeeThrough + "Shaders"), nullptr);
                create->z3 = z3;
                create->plainSections = [var, components, obj, remapRange, seeThroughShader, SeeThrough]() {
                    GraphCreate<>::PlainSections sections;
                    const Value* decided = var(SeeThrough);
                    const auto* found = decided == nullptr ? nullptr : decided->as<SeeThroughDraws>();
                    const auto draws = found == nullptr ? SeeThroughDraws::const_iterator() : found->find(obj);
                    if (found == nullptr || draws == found->end()) {
                        return sections;
                    }
                    std::set<std::string> written;
                    for (const F::SplitComponent& c : components) {
                        if (c.seeThrough <= 0.0f) {
                            continue;
                        }
                        const std::string factor = std::to_string(c.seeThrough);
                        for (const std::string& value : draws->second) {
                            const std::string remapped = remapRange(obj, c.name, value, std::nullopt);
                            const std::string name = seeThroughShader(c, remapped);
                            if (!written.insert(name).second) {
                                continue;
                            }
                            std::vector<std::pair<std::string, std::string>> kvps;
                            for (int target = 0; target < 8; ++target) {
                                kvps.emplace_back(IniKeywords::BlendState + "[" + std::to_string(target) + "]",
                                    std::to_string(target) == IniKeywords::GIMIColourTarget ? IniKeywords::BlendByFactor : IniKeywords::BlendKeepTarget);
                            }
                            for (int channel = 0; channel < 4; ++channel) {
                                kvps.emplace_back(IniKeywords::BlendFactor + "[" + std::to_string(channel) + "]", factor);
                            }
                            kvps.emplace_back(IniKeywords::DrawIndexed, remapped);
                            sections.push_back({name, std::move(kvps)});
                        }
                    }
                    return sections;
                };
                steps.push_back(named(run, SeeThrough + "Shaders", std::move(create)));
            }
            //    ...and each slot binding only the texture registers the skin's slot reads, each once (SplitComponent::registers)
            {
                const std::function<bool(const std::string&)> isTextureRegister = [](const std::string& key) {
                    return StringTools::startsWith(key, "ps-t") && key != IniKeywords::PsT69 && key != IniKeywords::PsT70;
                };
                std::map<ModObj, std::vector<PartEdit*>> trim;
                for (const F::SplitComponent& c : components) {
                    if (c.registers.empty()) {
                        continue;
                    }
                    PartEdit* restrict = reg(std::make_unique<RegRestrict<>>(std::optional<std::vector<std::string>>(c.registers), isTextureRegister));
                    for (const ModObj& slot : slotsOf(c)) {
                        trim[slot] = {restrict};
                    }
                }
                if (!trim.empty()) {
                    steps.push_back(everyGroup("trim", std::move(trim)));
                }
            }

            // 6. each slot's index the skin's, written only in the window of her object it came from
            {
                auto* window = run.keep(std::make_unique<ObjFilter>(run.ctx.modTypeHashes(), run.ctx.modTypeIndices(),
                                                                    ObjFilter::KeySet{IbHashKey}, fromVersion));
                std::vector<ObjGroupEdit::IniEdits> perGroup(drawn.size());
                for (const std::string& obj : drawn) {
                    ObjGroupEdit::IniEdits& edits = perGroup[static_cast<std::size_t>(groupOf.at(obj))];
                    for (const F::SplitComponent& c : components) {
                        const ModObj slot = slotOf(c, obj);
                        edits.edits[slot] = {reg(std::make_unique<RegNewVals<>>(std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>>{
                            {IniKeywords::MatchFirstIndex, RegNewVals<>::NewValSpec(RegNewVals<>::NewVal(indexOf(c, obj)))}}))};
                        edits.keyFilters[slot] = {window->filter(objOf(obj))};
                        edits.keysToTrack[slot] = window->keysToTrack();
                        edits.trackKeys[slot] = true;
                    }
                }
                steps.push_back(perGroupStep(run, "firstIndex", std::move(perGroup)));
            }

            // 7. THE DRAWS: each slot drawn where it draws nothing itself (anywhere, with `splitDrawOnlyWhenUndrawn`), the ib section's draw off, the blend skinning the
            //    component's kept vertices, the vertex limit raised to them
            {
                using Fill = RegFillMissing<>;
                const auto fill = [graphPart](const std::string& key, const std::string& value, std::string valueVariable = "") {
                    auto edit = std::make_unique<Fill>(key, Fill::makeFillMissing(key, value), RegFillMissingMode::BottomCover);
                    edit->valueVariable = std::move(valueVariable);
                    return graphPart(std::move(edit));
                };
                const auto newVals = [reg](std::vector<std::pair<std::string, std::string>> vals, std::vector<std::pair<std::string, std::string>> fromVariables) {
                    std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>> specs;
                    for (auto& [key, val] : vals) {
                        specs.emplace_back(key, RegNewVals<>::NewValSpec(RegNewVals<>::NewVal(val)));
                    }
                    return reg(std::make_unique<RegNewVals<>>(std::move(specs), false, std::move(fromVariables)));
                };
                const std::string stride = std::to_string(table.positionStride);
                std::map<ModObj, std::vector<PartEdit*>> perObj;
                for (const F::SplitComponent& c : components) {
                    const std::string kept = "kept " + c.name, draw = "draw " + c.name;
                    PartEdit* drawAuto = graphPart(std::make_unique<Fill>(IniKeywords::DrawIndexed, Fill::makeFillMissing(IniKeywords::DrawIndexed, "auto"),
                        RegFillMissingMode::BottomCover, false, false, std::nullopt, false, false, std::make_pair(IniKeywords::Handling, IniKeywords::Skip),
                        std::nullopt, std::vector<std::string>{}, /*onlyWhenAbsent*/ table.splitDrawOnlyWhenUndrawn));
                    for (const ModObj& slot : slotsOf(c)) {
                        perObj[slot] = {drawAuto};
                    }
                    perObj[own(c, Ib)] = {reg(RegRemove<>::of(IniKeywords::DrawIndexed))};
                    perObj[own(c, Blend)] = {newVals({}, {{IniKeywords::Draw, draw}}), fill(IniKeywords::Handling, IniKeywords::Skip),
                                             fill(IniKeywords::Draw, "", draw)};
                    perObj[own(c, Other)] = {newVals({{IniKeywords::OverrideByteStride, stride}}, {{IniKeywords::OverrideVertexCount, kept}}),
                                             fill(IniKeywords::OverrideByteStride, stride), fill(IniKeywords::OverrideVertexCount, "", kept)};
                }
                steps.push_back(everyGroup("draws", std::move(perObj)));
            }

            // 8. the fix libraries: GIMI's old reflection keys go; ORFix or NNFix (what the slot reads) once on each path before
            //    its draw, the mod's own calls removed -- except on a slot reading a normal map, whose section on the normal-map
            //    layout already calling ORFix keeps it (`callsLibrary`). The face takes none
            {
                std::vector<std::pair<std::string, std::optional<RegRemove<>::RemoveKeyCheck>>> reflectionKeys;
                for (const std::string& key : GIMIFixer::reflectionKeys()) {
                    reflectionKeys.emplace_back(key, std::nullopt);
                }
                PartEdit* removeReflection = reg(std::make_unique<RegRemove<>>(std::move(reflectionKeys)));
                PartEdit* removeFixCall = reg(RegRemove<>::of(IniKeywords::Run, RegRemove<>::RemoveKeyCheck(
                    [isFixCall](long long, const std::string& value) { return isFixCall(value); })));
                std::map<bool, PartEdit*> addFixCall;
                for (bool normalMap : {true, false}) {
                    addFixCall[normalMap] = graphPart(std::make_unique<RegDelimitedAdd<>>(
                        RegDelimitedAdd<>::Additions{{IniKeywords::Run, normalMap ? IniKeywords::ORFixPath : IniKeywords::NNFixPath}},
                        RegDelimitedAdd<>::RegMap{{IniKeywords::DrawIndexed, {}}}, false, RegDelimitedAddMode::PerPath));
                }
                std::map<ModObj, std::vector<PartEdit*>> reflections, faceRemoves;
                for (const F::SplitComponent& c : components) {
                    for (const ModObj& slot : slotsOf(c)) {
                        reflections[slot] = {removeReflection};
                    }
                    if (c.face) {
                        faceRemoves[own(c, Face)] = {removeFixCall};
                    }
                }
                //    one source object's slots reading a normal map (or not), each given `edit`
                const auto onSlots = [&components, slotOf](const std::string& obj, bool normalMap, PartEdit* edit) {
                    std::map<ModObj, std::vector<PartEdit*>> slots;
                    for (const F::SplitComponent& c : components) {
                        if (c.normalMap == normalMap) {
                            slots[slotOf(c, obj)] = {edit};
                        }
                    }
                    return slots;
                };
                steps.push_back(everyGroup("reflectionKeys", std::move(reflections)));
                steps.push_back(everyGroup("removeFixCalls", std::move(faceRemoves)));
                for (const std::string& obj : drawn) {
                    steps.push_back(onObj("removeFixCalls", obj, onSlots(obj, false, removeFixCall)));
                    steps.push_back(gate(onObj("removeFixCalls", obj, onSlots(obj, true, removeFixCall)), "callsLibrary", objOf(obj)));
                }
                for (const std::string& obj : drawn) {
                    steps.push_back(onObj("fixCalls", obj, onSlots(obj, false, addFixCall[false])));
                    steps.push_back(gate(onObj("fixCalls", obj, onSlots(obj, true, addFixCall[true])), "callsLibrary", objOf(obj)));
                }
            }

            // 9. every hash the skin's (each component's under its own name), every section its remap name
            {
                const auto hashRemap = [&run, reg, source](const std::string& modTypeName, std::optional<std::string> notFound) {
                    return reg(std::make_unique<RegAssetRemap<>>(std::vector<std::pair<std::string, RegAssetRemap<>::AssetSpec>>{
                            {IniKeywords::Hash, RegAssetRemap<>::AssetSpec(run.ctx.modTypeHashes(), std::move(notFound))}},
                        modTypeName, source, run.ctx.version(), run.toVersion()));
                };
                std::map<ModObj, std::vector<PartEdit*>> hashes, renames;
                const auto rename = [graphPart](std::string (*name)(const std::string&, const std::string&), const std::string& modTypeName) {
                    return graphPart(std::make_unique<GraphRename<>>([name, modTypeName](const std::string& old) { return name(old, modTypeName); }));
                };
                for (const F::SplitComponent& c : components) {
                    for (const ModObj& buffer : buffers) {
                        hashes[own(c, buffer)] = {hashRemap(c.modTypeName, IniKeywords::HashNotFound)};
                    }
                    for (const ModObj& slot : slotsOf(c)) {
                        hashes[slot] = {hashRemap(c.modTypeName, IniKeywords::HashNotFound)};
                    }
                    if (c.face) {
                        hashes[own(c, Face)] = {hashRemap(c.modTypeName, std::nullopt)};
                    }
                    renames[own(c, Ib)] = {rename(&IniNamingTools::getRemapIbName, c.modTypeName)};
                    renames[own(c, Blend)] = {rename(&IniNamingTools::getRemapBlendName, c.modTypeName)};
                    std::vector<ModObj> fixNamed = slotsOf(c);
                    fixNamed.insert(fixNamed.end(), {own(c, Position), own(c, Texcoord), own(c, Other)});
                    if (c.face) {
                        fixNamed.push_back(own(c, Face));
                    }
                    for (const ModObj& obj : fixNamed) {
                        renames[obj] = {rename(&IniNamingTools::getRemapFixName, c.modTypeName)};
                    }
                }
                for (const ModObj& side : sides) {
                    hashes[side] = {hashRemap(toModName, std::nullopt)};
                    renames[side] = {rename(&IniNamingTools::getRemapFixName, toModName)};
                }
                steps.push_back(everyGroup("remapHashes", std::move(hashes)));
                steps.push_back(everyGroup("renames", std::move(renames)));
            }

            // 10. the face's diffuse onto the 6.x register where `faceMoves` says it sits on the older one
            {
                std::map<ModObj, std::vector<PartEdit*>> swaps;
                for (const F::SplitComponent& c : components) {
                    if (c.face) {
                        swaps[own(c, Face)] = {reg(faceSwap(table.faceReg))};
                    }
                }
                steps.push_back(gate(everyGroup("faceSwap", std::move(swaps)), "faceMoves"));
            }

            // 11. the skin's own draw of each component the mod draws nothing onto (and of every Table::splitHidden one), skipped;
            //     each Table::splitGuards index withdrawing a TexFx request where the mod calls TexFx; and the copy .ini of an
            //     object the mod hides in every state goes (from the last copy down: the indices stay)
            {
                Hashes* hashes = run.ctx.modTypeHashes();
                auto create = std::make_unique<GraphCreate<>>(GraphId(0, "", "hidden"), nullptr);
                create->z3 = z3;
                create->plainSections = [var, components, hashes, toVersion, iniFile, alwaysHidden = table.splitHidden,
                                         guards = table.splitGuards]() {
                    GraphCreate<>::PlainSections sections;
                    const Value* noBuffers = var("noBuffers");
                    if (noBuffers != nullptr && noBuffers->as<bool>() != nullptr && *noBuffers->as<bool>()) {
                        return sections;
                    }
                    const Value* hidden = var("hidden");
                    const auto* names = hidden == nullptr ? nullptr : hidden->as<std::set<std::string>>();
                    const auto ibOf = [hashes, toVersion](const std::string& modTypeName) {
                        return hashes == nullptr ? std::nullopt : hashes->get({modTypeName, IbHashKey}, toVersion, false);
                    };
                    std::vector<std::string> hide;
                    for (const F::SplitComponent& c : components) {
                        if (names != nullptr && names->count(c.modTypeName) > 0) {
                            hide.push_back(c.modTypeName);
                        }
                    }
                    hide.insert(hide.end(), alwaysHidden.begin(), alwaysHidden.end());
                    for (const std::string& name : hide) {
                        if (const std::optional<std::string> ib = ibOf(name)) {
                            sections.push_back({"TextureOverride" + name + "IB" + IniKeywords::Remap + "Hide",
                                                {{IniKeywords::Hash, *ib}, {IniKeywords::Handling, IniKeywords::Skip}}});
                        }
                    }
                    if (iniFile == nullptr || !TexFxLayout::calledIn(*iniFile)) {
                        return sections;
                    }
                    for (const auto& [name, indices] : guards) {
                        const std::optional<std::string> ib = ibOf(name);
                        for (const std::string& index : indices) {
                            if (ib.has_value()) {
                                sections.push_back({"TextureOverride" + name + index + IniKeywords::Remap + "TexFxGuard",
                                                    GIMIFixer::texFxGuardKeys(*ib, index)});
                            }
                        }
                    }
                    return sections;
                };
                steps.push_back(named(run, "hide", std::move(create)));
            }
            for (auto obj = drawn.rbegin(); obj != drawn.rend(); ++obj) {
                const long long group = groupOf.at(*obj);
                if (group > 0) {
                    steps.push_back(gate(named(run, "undrawnCopies", std::make_unique<GraphGroupRemove<>>(
                        std::vector<std::size_t>{static_cast<std::size_t>(group)})), "undrawn", objOf(*obj)));
                }
            }
            return steps;
        }
    }


    std::vector<std::pair<std::string, std::string>> GIMIClassicFixer::texcoordLayout(int stride) {
        std::vector<std::pair<std::string, std::string>> layout = {{"COLOR", "R8G8B8A8_UNORM"}, {"TEXCOORD", "R32G32_FLOAT"}};
        if (stride > 12) {
            layout.emplace_back("TEXCOORD1", "R32G32_FLOAT");
        }
        return layout;
    }


    IniFixBuilder::Factory GIMIClassicFixer::fixer(Table table) {
        return [table = std::move(table)](BaseIniParser<>* parser, const std::string& toModName, std::optional<int> modTypeId) {
            auto fixer = std::make_shared<GIMIFixer>(parser, toModName, modTypeId);
            for (const std::string& obj : table.hiddenObjs) {
                fixer->hiddenModObjs.insert(objOf(obj));
            }
            fixer->copyPreamble = table.copyPreamble;

            // owned by the fixer: a step that builds its edits per group does so when the fix runs
            auto run = std::make_shared<Run>(*fixer, IniFileFixContext(parser != nullptr ? parser->getIniFile() : nullptr,
                                                                       modTypeId), toModName);
            fixer->keepAlive(run);
            fixer->setList(!table.splitInto.empty() ? splitList(*run, table)
                           : table.components.empty() ? list(*run, table) : componentList(*run, table));
            return std::shared_ptr<BaseIniFixer<>>(fixer);
        };
    }


    std::function<GIMIClassicFixer::Steps(TemplateFixer&, GIMIClassicFixer::Steps)> GIMIClassicFixer::without(
            std::vector<std::string> names) {
        return [names = std::move(names)](TemplateFixer&, Steps steps) {
            steps.erase(std::remove_if(steps.begin(), steps.end(), [&names](const Step* step) {
                return std::find(names.begin(), names.end(), step->name) != names.end();
            }), steps.end());
            return steps;
        };
    }


    GIMIClassicFixer::Splits GIMIClassicFixer::oneToOne(const std::vector<std::string>& drawnObjs) {
        Splits splits;
        for (const std::string& obj : drawnObjs) {
            splits.emplace_back(obj, std::vector<std::string>{obj});
        }
        return splits;
    }


    std::vector<std::string> GIMIClassicFixer::targetsOf(const Splits& splits) {
        std::vector<std::string> targets;
        for (const auto& [src, tgts] : splits) {
            for (const std::string& tgt : tgts) {
                if (std::find(targets.begin(), targets.end(), tgt) == targets.end()) {
                    targets.push_back(tgt);
                }
            }
        }
        return targets;
    }
}
