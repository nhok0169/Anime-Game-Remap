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
#include "AGRemapCore/constants/RegDelimitedAddMode.h"
#include "AGRemapCore/data/IniParseData/GIMIClassicParser.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/buffers/VGComponentSplit.h"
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
#include "AGRemapCore/model/strategies/iniParsers/GIMIParser.h"
#include "AGRemapCore/data/IniFixData/TexFxLayout.h"
#include "AGRemapCore/data/IniFixData/TexRegLayout.h"
#include "AGRemapCore/data/IniFixData/RegValChecks.h"
#include "AGRemapCore/model/iniresources/VGMergeGroupResource.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupRemove.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphVarApply.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCreate.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/FileDownloadEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/ResGroupCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/VGMergeGroupResBuilder.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/TexGuideGroupResBuilder.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/IbSplitGroupResBuilder.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCopy.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegIfTemplateAdd.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseRows.h"
#include "AGRemapCore/model/iftemplate/IfPredPart.h"
#include "AGRemapCore/tools/parsing/ParseContext.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/MaterialBandRemapFilter.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/BufEdit.h"
#include "AGRemapCore/tools/DownloadTools.h"
#include "AGRemapCore/tools/TextTools.h"
#include "AGRemapCore/tools/files/FileService.h"
#include "AGRemapCore/tools/StringTools.h"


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
        const std::vector<std::string> SharedObjs = {"ib", "blend", "position", "texcoord", "other", "face"};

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
            const auto* parser = dynamic_cast<const GIMIParser<>*>(run.fixer.getParser());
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
            std::vector<Claim> claims;
            std::map<std::string, std::size_t> counts;
            for (const auto& [src, targets] : splits) {
                for (const std::string& tgt : targets) {
                    claims.push_back({src, tgt, counts[tgt]++});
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

        // a step named 'name' of one entry per group
        Step* perGroupStep(Run& run, const std::string& name, std::vector<ObjGroupEdit::IniEdits> edits) {
            auto step = std::make_unique<ObjGroupEdit>(std::move(edits), false);
            step->name = name;
            return run.keep(std::move(step));
        }

        Step* named(Run& run, const std::string& name, std::unique_ptr<Step> step) {
            step->name = name;
            return run.keep(std::move(step));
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
                    const GraphId blend(group, "", "blend");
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
                    collect->srcRegs = {{GraphId(group, "", "position"), IniKeywords::Vb0}};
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
                        return TemplateFixer::isFixLibraryCall(value)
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
                edits.edits[objOf("ib")] = {renamer(&IniNamingTools::getRemapIbName)};
                edits.edits[objOf("blend")] = {renamer(&IniNamingTools::getRemapBlendName)};
                edits.edits[objOf("position")] = {renamer(&IniNamingTools::getRemapPositionName)};
                edits.edits[objOf("texcoord")] = {renamer(&IniNamingTools::getRemapTexcoordName)};
                edits.edits[objOf("other")] = {fixName};
                edits.edits[objOf("face")] = {fixName};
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
                edits.edits[objOf("ib")] = {run.keep(std::make_unique<RegPartEdit<>>(remove))};
                edits.trackKeys[objOf("ib")] = false;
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
                        if (StringTools::startsWith(path, IniKeywords::TexFxFolder)) {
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
                            /*pathEndOnlyWhenUndelimited*/ true, RegDelimitedAddMode::PerPath));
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
                for (const std::string& obj : {"ib", "blend", "position", "texcoord", "other"}) {
                    edits.edits[objOf(obj)] = {remap};
                }
                PartEdit* keepUnmatched = hashes(std::nullopt);
                edits.edits[objOf("face")] = {keepUnmatched};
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

            // faceSwap: GI 6.x reads the face's diffuse at ps-t1 and its light map at ps-t0
            {
                using RemapTo = RemapList<std::string, std::string>;
                auto* edit = run.keep(std::make_unique<RegRemap<>>(std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>>{
                    {"ps-t0", RegRemap<>::KeyRemapValue(RemapTo{"ps-t1"})},
                    {"ps-t1", RegRemap<>::KeyRemapValue(RemapTo{"ps-t0"})}}));
                ObjGroupEdit::IniEdits edits;
                edits.edits[objOf("face")] = {run.keep(std::make_unique<RegPartEdit<>>(edit))};
                edits.trackKeys[objOf("face")] = false;
                steps.push_back(everyGroupStep(run, "faceSwap", std::move(edits)));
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

        // The list of a skin of several components onto the target's one mesh, Tools/Misc/Prototypes/yelanList.py's fixer
        // step for step. Its decisions are GraphVarApply steps filed in the parse data (TemplateFixer files a step's result
        // there, as GIMIFixer does) beside the parser's -- GIMIClassicParser's targetNormalMap, normalLayout, byName,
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

        std::string lowered(const std::string& text) {
            return StringTools::toLower(std::string(StringTools::strip(text)));
        }

        // of 'rows', the ones of object 'obj' -- and of those, the ones of key 'key', if given
        std::vector<const CollectedRow*> rowsOf(const std::vector<CollectedRow>& rows, const ModObj& obj, const std::string& key = "") {
            std::vector<const CollectedRow*> found;
            for (const CollectedRow& row : rows) {
                if (row.graphId.modObj == obj && (key.empty() || lowered(row.key) == key)) {
                    found.push_back(&row);
                }
            }
            return found;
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
            const auto isFixCall = [](const std::string& value) { return TemplateFixer::isFixLibraryCall(value); };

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
            std::map<std::string, long long> claims;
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
                    groupOf[obj] = claims[slot.target]++;
                    filesOut.insert(groupOf[obj]);
                    if (std::find(targetObjs.begin(), targetObjs.end(), slot.target) == targetObjs.end()) {
                        targetObjs.push_back(slot.target);
                    }
                }
            }
            std::vector<ModObj> objs;
            if (const auto* gimi = dynamic_cast<const GIMIParser<>*>(parser)) {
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
            const std::vector<std::string> Kinds = {"ib", "blend", "position", "texcoord", "other"};
            const std::vector<std::string> DrawKinds = {"ib", "other"};
            const std::vector<std::string> TexRegs = {"ps-t0", "ps-t1", "ps-t2"};
            const ModObj Face("", "face");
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
                collect->name = FixRows;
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
                    const std::vector<const CollectedRow*> runs = rowsOf(ref<std::vector<CollectedRow>>(in, 1), slot, IniKeywords::Run);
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
            steps.push_back(decide("carriesNothing", {FixRows}, [slotObjs, Face, sides, firstPosition = ModObj(first.name, "position")](const auto& in) {
                std::vector<ModObj> carried = slotObjs;
                carried.push_back(Face);
                carried.push_back(firstPosition);
                carried.insert(carried.end(), sides.begin(), sides.end());
                return Value::of(std::none_of(carried.begin(), carried.end(), [&](const ModObj& obj) {
                    return !rowsOf(ref<std::vector<CollectedRow>>(in, 0), obj, IniKeywords::Hash).empty(); }));
            }));
            //   emptyCopies: the copy .ini files no slot of this file is drawn in -- the first component's position section,
            //   written into every file, stays out of them
            steps.push_back(decide("emptyCopies", {FixRows}, [allSlots, sourceOf, groupOf, filesOut](const auto& in) {
                ObjSet empty;
                for (long long group : filesOut) {
                    if (group != 0) {
                        empty.emplace("file", std::to_string(group));
                    }
                }
                for (const ModObj& slot : allSlots) {
                    if (!rowsOf(ref<std::vector<CollectedRow>>(in, 0), sourceOf.at(slot), IniKeywords::Hash).empty()) {
                        empty.erase(ModObj("file", std::to_string(groupOf.at(slot))));
                    }
                }
                return Value::of(std::move(empty));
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
                const auto has = [&](const F::Component& c) { return !rowsOf(ref<std::vector<CollectedRow>>(in, 0), ModObj(c.name, "position")).empty(); };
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
                        //   faceMoves: her face's diffuse sits on ps-t0, where the target reads the face's light map -- the binding there
            //   names a diffuse, or the face binds nothing on faceReg (a pre-6.x face of one texture). A 6.x face, its light
            //   map on ps-t0 and its diffuse on faceReg, stays; and a face not carried (faceReg empty) never moves
            const std::string faceReg = table.faceReg;
            steps.push_back(decide("faceMoves", {FixRows}, [Face, faceReg](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 0);
                const std::vector<const CollectedRow*> onZero = rowsOf(rows, Face, "ps-t0");
                if (faceReg.empty() || faceReg == "ps-t0" || onZero.empty()) {
                    return Value::of(false);
                }
                return Value::of(RegValChecks::isDiffuse(IniNamingTools::boundResource(std::string(StringTools::strip(onZero.front()->value))))
                                 || rowsOf(rows, Face, faceReg).empty());
            }));
            //   watchers: the lines setting the mod's own variables (`$active = 1`, ...) in her later components' position
            //     sections, as a template -- their sections go, so the first component's position section, written into every
            //     file, sets them (each line once: none the first component's section already has)
            steps.push_back(decide("watchers", {FixRows}, [table, z3](const auto& in) -> std::optional<Value> {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 0);
                const auto line = [](const CollectedRow* r) {
                    return std::make_tuple(std::string(StringTools::strip(r->key)), std::string(StringTools::strip(r->value)),
                                           r->condition.has_value() ? r->condition->toString() : std::string("None"));
                };
                const auto setters = [&](const F::Component& c) {
                    std::vector<const CollectedRow*> found;
                    for (const CollectedRow* r : rowsOf(rows, ModObj(c.name, "position"))) {
                        if (StringTools::startsWith(std::string(StringTools::strip(r->key)), "$")) {
                            found.push_back(r);
                        }
                    }
                    return found;
                };
                std::set<std::tuple<std::string, std::string, std::string>> firstLines, seen;
                for (const CollectedRow* r : setters(table.components.front())) {
                    firstLines.insert(line(r));
                }
                std::vector<CollectedRow> found;
                for (std::size_t i = 1; i < table.components.size(); ++i) {
                    for (const CollectedRow* r : setters(table.components[i])) {
                        if (firstLines.count(line(r)) == 0 && seen.insert(line(r)).second) {
                            found.push_back(*r);
                        }
                    }
                }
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
                const auto skips = rowsOf(ref<std::vector<CollectedRow>>(in, 0), Face, IniKeywords::Handling);
                return Value::of(std::any_of(skips.begin(), skips.end(), [](const CollectedRow* r) {
                    return StringTools::equalsIgnoreCase(StringTools::strip(r->value), IniKeywords::Skip); }));
            }));
            //   texFxGuards: the target objects no slot lands on that are guarded (Table::texFxGuards), where the mod calls TexFx
            //     and carries anything: that object's own outline draw would serve a TexFx request the mod's last draw left
            //     pending, by drawing its whole ib over the merged buffers
            steps.push_back(decide("texFxGuards", {FixRows, "carriesNothing"}, [guarded = table.texFxGuards](const auto& in) {
                const auto& rows = ref<std::vector<CollectedRow>>(in, 0);
                const bool callsTexFx = std::any_of(rows.begin(), rows.end(), [](const CollectedRow& r) {
                    return StringTools::containsIgnoreCase(r.value, IniKeywords::TexFxFolder + "\\"); });
                ObjSet objs;
                if (callsTexFx && !ref<bool>(in, 1)) {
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
                auto made = std::make_shared<std::vector<std::unique_ptr<TemplateFixer::Section>>>();
                run.fixer.keepAlive(made);
                auto create = std::make_unique<GraphCreate<>>(GraphId(0, IniGraphModObjKeywords::Download, "adoptedRefs"), nullptr);
                create->z3 = z3;
                create->sectionsOf = [parser, made, z3](std::size_t group) {
                    std::vector<TemplateFixer::Section*> sections;
                    const auto* refs = parser == nullptr ? nullptr : parser->parseData().variables().find<IniFile::Resources>(P::AdoptedRefsVar);
                    if (group != 0 || refs == nullptr || z3 == nullptr) {
                        return sections;
                    }
                    for (const auto& [name, keys] : *refs) {
                        std::vector<CollectedRow> lines;
                        for (const auto& [key, value] : keys) {
                            lines.push_back(CollectedRow::conditioned(value, std::nullopt, key));
                        }
                        made->push_back(GraphCollect<>::templateOf(lines, *z3, name));
                        sections.push_back(made->back().get());
                    }
                    return sections;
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
                std::map<ModObj, std::vector<PartEdit*>> byName, shift, texFx;
                for (const ModObj& slot : slotObjs) {
                    if (!targetNormal) {
                        byName[slot].push_back(reg(std::make_unique<RegRemove<>>(TexRegLayout::removeNormalMap(TexRegs))));
                    }
                    byName[slot].push_back(reg(std::make_unique<RegRemap<>>(TexRegLayout::byName(roles, TexRegs))));
                    if (targetNormal) {
                        shift[slot] = {reg(std::make_unique<RegRemap<>>(std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>>{
                            {"ps-t0", RegRemap<>::KeyRemapValue(RemapTo{"ps-t1"})}, {"ps-t1", RegRemap<>::KeyRemapValue(RemapTo{"ps-t2"})}}))};
                    } else {
                        shift[slot] = {reg(RegRemove<>::of("ps-t0")),
                                       reg(std::make_unique<RegRemap<>>(std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>>{
                                           {"ps-t1", RegRemap<>::KeyRemapValue(RemapTo{"ps-t0"})}, {"ps-t2", RegRemap<>::KeyRemapValue(RemapTo{"ps-t1"})}}))};
                    }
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
            //     that state's texcoord and texture, one collect a half. Neither keeps the mod's draws, which address the
            //     unsplit buffer: each draws its whole half (step 9). After step 2, so the role is read where the target reads it
            for (const F::Component& c : table.components) {
                for (const F::Slot& slot : c.slots) {
                    if (slot.splitFrom.empty()) {
                        continue;
                    }
                    const ModObj split(c.name, slot.name), src(c.name, slot.splitFrom);
                    steps.push_back(named(run, "splits", std::make_unique<GraphCopy<>>(graph(src), graph(split))));
                    steps.push_back(edits("splits", {{split, {graphPart(std::make_unique<GraphRename<>>(
                        [suffix = slot.name](const std::string& section) { return section + suffix; }))}}}));
                    const std::string roleReg = slot.splitRole == "diffuse" ? (targetNormal ? "ps-t1" : "ps-t0") : (targetNormal ? "ps-t2" : "ps-t1");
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
                        srcRegs[uv] = {{graph(ModObj(c.name, "texcoord")), IniKeywords::Vb1}};
                        srcRegs[texture] = {{graph(src), roleReg}};
                        GroupCollector::ByGraph<tsl::ordered_map<std::string, GroupCollector::ResEdit*>> resEdits;
                        resEdits[ib] = {{"split", run.keep(std::make_unique<BufReplace<>>(ib, std::move(ibConfig), "ib", std::optional<std::string>(half)))}};
                        resEdits[uv] = {{"split", uvIdentity}};
                        resEdits[texture] = {{"split", textureIdentity}};
                        IbSplitConfig config;
                        config.ranges = slot.splitRanges;
                        config.texcoordLayout = {{"COLOR", "R8G8B8A8_UNORM"}, {"TEXCOORD", "R32G32_FLOAT"}};
                        if (c.texcoordStride > 12) {
                            config.texcoordLayout.emplace_back("TEXCOORD1", "R32G32_FLOAT");
                        }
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
                    steps.push_back(edits("splits", {{split, {reg(RegRemove<>::of(IniKeywords::DrawIndexed))}},
                                                     {src, {reg(RegRemove<>::of(IniKeywords::DrawIndexed))}}}));
                }
            }

            // 3. her light map bands onto the target's, each slot's gated by the diffuse beside it: the two collected together,
            //    per state of the mod, the diffuse read only and handed to that slot's band filter as its guide
            //    (TexGuideGroupResource), and ONE edited file per source light map in each slot's collect, whichever states
            //    pair it (perFileResTypes) -- a light map two slots share is edited once for each. After step 2, so every slot
            //    reads its diffuse and its light map where the target does. A gated band move applies only where the diffuse
            //    is read: no guide (a failed download, downloads off), and the mod's band stays
            if (!table.bands.empty()) {
                const std::string diffuseReg = targetNormal ? "ps-t1" : "ps-t0", lightMapReg = targetNormal ? "ps-t2" : "ps-t1";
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
                collect->srcRegs = {{graph(slot), targetNormal ? "ps-t1" : "ps-t0"}};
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
                    {"blend", IniKeywords::Vb1}, {"position", IniKeywords::Vb0}, {"texcoord", IniKeywords::Vb1}};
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
                            if (kind == "texcoord" && table.texcoordStride != 0) {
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
                steps.push_back(edits("watch", {{ModObj(first.name, "position"), {run.keep(std::make_unique<GraphPartEdit<>>(add))}}}));
            }
            {
                Remap::RemapList remap;
                for (const F::Component& c : table.components) {
                    for (const std::string& kind : Kinds) {
                        std::vector<Remap::RemapTarget> to;
                        if (c.name == first.name && kind == "position") {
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
                for (long long group : filesOut) {
                    if (group != 0) {
                        steps.push_back(gate(remapStep("dropPositions", {{GraphId(group, "", "position"), {}}}), "emptyCopies",
                                             ModObj("file", std::to_string(group))));
                    }
                }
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
                for (const char* obj : {"position", "texcoord", "other"}) {
                    perObj[objOf(obj)] = {rename(&IniNamingTools::getRemapFixName)};
                }
                perObj[objOf("ib")] = {rename(&IniNamingTools::getRemapIbName)};
                perObj[objOf("blend")] = {rename(&IniNamingTools::getRemapBlendName)};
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
                perObj[objOf("ib")] = {reg(RegRemove<>::of(IniKeywords::DrawIndexed))};
                perObj[objOf("blend")] = {newVals({}, {{IniKeywords::Draw, "mergedDraw"}}), fill(IniKeywords::Handling, IniKeywords::Skip),
                                          fill(IniKeywords::Draw, "", "mergedDraw")};
                perObj[objOf("other")] = {newVals({{IniKeywords::OverrideByteStride, stride}}, {{IniKeywords::OverrideVertexCount, "mergedVertexCount"}}),
                                          fill(IniKeywords::OverrideByteStride, stride), fill(IniKeywords::OverrideVertexCount, "", "mergedVertexCount")};
                steps.push_back(edits("draws", std::move(perObj), "", true));
                steps.push_back(gate(edits("skipGameDraw", {{objOf("ib"), {fill(IniKeywords::Handling, IniKeywords::Skip)}}}, "", true),
                                     P::GameDrawVar, ModObj(first.name, "ib")));
            }
            //    ...and each slot `notOutlined` names drawn only outside the target's outline pass: its draws (the mod's, or the
            //    one filled above) moved to the bottom of its section, each under its own `if` and `vs != <ORFix's outline
            //    filter_index>`
            if (!table.notOutlined.empty() && z3 != nullptr) {
                const std::optional<Z3Predicate> notOutlined = IfPredPart::getLogicQuery(
                    ParseContext("vs != " + IniKeywords::ORFixOutlineFilter), *z3);
                const auto drawsOf = [&groupOf, &slotTargets](const ModObj& slot) {    // the graph the slot's draws are in, after step 7
                    return GraphId(groupOf.at(slot), "", slotTargets.at(slot));
                };
                const auto varOf = [](const ModObj& slot) { return "notOutlined " + slot.first + "/" + slot.second; };
                auto collect = std::make_unique<GraphCollect<>>();
                for (const ModObj& slot : table.notOutlined) {
                    collect->keyMatches[drawsOf(slot)] = [](const std::string& key) {
                        return lowered(key) == IniKeywords::DrawIndexed || lowered(key) == IniKeywords::Draw;
                    };
                }
                collect->name = "outlineDraws";
                collect->withConditions = true;
                steps.push_back(named(run, "outlineDraws", std::move(collect)));

                //   notOutlined <slot>: slot `slot`'s draws as a template, each under its own `if` and outside the outline pass
                for (const ModObj& slot : table.notOutlined) {
                    steps.push_back(decide(varOf(slot), {"outlineDraws"}, [at = drawsOf(slot), notOutlined, z3](const auto& in) -> std::optional<Value> {
                        std::vector<CollectedRow> drawn;
                        for (const CollectedRow& r : ref<std::vector<CollectedRow>>(in, 0)) {
                            if (r.graphId == at && notOutlined.has_value()) {
                                // the row's own `if`, read back as a predicate (simplified, as the list's IfPredPart.reparent is)
                                std::optional<Z3Predicate> own = r.condition.has_value() ? IfPredPart::reparent(*r.condition, *z3) : std::nullopt;
                                if (!own.has_value() && r.condition.has_value()) {
                                    own = *r.condition;
                                }
                                drawn.push_back(CollectedRow::conditioned(r.value, own.has_value() ? *own & *notOutlined : *notOutlined, r.key));
                            }
                        }
                        if (drawn.empty()) {
                            return std::nullopt;
                        }
                        return Value::of(std::move(*GraphCollect<>::templateOf(drawn, *z3)));
                    }));
                }
                //   outlineGate: slot `slot`'s draws removed, and written back under that condition
                for (const ModObj& slot : table.notOutlined) {
                    auto* add = run.keep(std::make_unique<RegIfTemplateAdd<>>());
                    add->position = RegIfTemplateAdd<>::Position::Bottom;
                    add->templateVariable = varOf(slot);
                    std::vector<ObjGroupEdit::IniEdits> groups(static_cast<std::size_t>(groupOf.at(slot)) + 1);
                    groups.back().edits[objOf(slotTargets.at(slot))] = {reg(RegRemove<>::of(IniKeywords::DrawIndexed)), reg(RegRemove<>::of(IniKeywords::Draw)),
                                                                        run.keep(std::make_unique<GraphPartEdit<>>(add))};
                    steps.push_back(named(run, "outlineGate", std::make_unique<ObjGroupEdit>(std::move(groups))));
                }
            }
            //    ...and on each target object `texFxGuards` picked, a section withdrawing the pending TexFx request: TexFx leaves
            //    that draw to the game's own shader
            for (const std::string& obj : table.texFxGuards) {
                Hashes* hashes = run.ctx.modTypeHashes();
                Indices* indices = run.ctx.modTypeIndices();
                const std::string ib = need(hashes == nullptr ? std::nullopt : hashes->get({toModName, IbHashKey}, toVersion, false),
                                            toModName + " ib");
                const std::string index = need(indices == nullptr ? std::nullopt : indices->get({toModName, "", obj}, toVersion, false),
                                               toModName + " " + obj + " index");
                const std::vector<CollectedRow> lines = {CollectedRow::conditioned(ib, std::nullopt, IniKeywords::Hash),
                    CollectedRow::conditioned(index, std::nullopt, IniKeywords::MatchFirstIndex),
                    CollectedRow::conditioned("-1", std::nullopt, IniKeywords::TexFxUseDefaultShader)};
                const std::string name = IniNamingTools::getTextureOverrideRemapFix("", obj + "TexFxGuard", toModName);
                auto made = std::make_shared<std::vector<std::unique_ptr<TemplateFixer::Section>>>();
                run.fixer.keepAlive(made);
                auto create = std::make_unique<GraphCreate<>>(GraphId(0, "", obj + "TexFxGuard"), nullptr);
                create->z3 = z3;
                create->sectionsOf = [made, lines, name, z3](std::size_t group) {
                    std::vector<TemplateFixer::Section*> sections;
                    if (group == 0 && z3 != nullptr) {
                        made->push_back(GraphCollect<>::templateOf(lines, *z3, name));
                        sections.push_back(made->back().get());
                    }
                    return sections;
                };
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
                    RegDelimitedAdd<>::RegMap{{IniKeywords::DrawIndexed, {}}}, true, RegDelimitedAddMode::PerPath));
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
                steps.push_back(edits("addsFix", std::move(adds), "addsFixAt", true));
                steps.push_back(edits("keepsFix", std::move(keeps), "keepsOwnFixAt", true));

                // 11. the face: no fix call, and its diffuse onto faceReg where `faceMoves` says it sits on ps-t0 -- swapped
                //     with what faceReg binds, the face's light map
                using RemapTo = RemapList<std::string, std::string>;
                steps.push_back(edits("faceNoFix", {{Face, {removeFixCall}}}, "", true));
                steps.push_back(gate(edits("faceSwap", {{Face, {reg(std::make_unique<RegRemap<>>(std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>>{
                    {"ps-t0", RegRemap<>::KeyRemapValue(RemapTo{faceReg})}, {faceReg, RegRemap<>::KeyRemapValue(RemapTo{"ps-t0"})}}))}}}, "", true),
                    "faceMoves"));
            }
            return steps;
        }
    }


    IniFixBuilder::Factory GIMIClassicFixer::fixer(Table table) {
        return [table = std::move(table)](BaseIniParser<>* parser, const std::string& toModName, std::optional<int> modTypeId) {
            auto fixer = std::make_shared<TemplateFixer>(parser, toModName, modTypeId);
            for (const std::string& obj : table.hiddenObjs) {
                fixer->hiddenModObjs.insert(objOf(obj));
            }
            fixer->copyPreamble = table.copyPreamble;

            // owned by the fixer: a step that builds its edits per group does so when the fix runs
            auto run = std::make_shared<Run>(*fixer, IniFileFixContext(parser != nullptr ? parser->getIniFile() : nullptr,
                                                                       modTypeId), toModName);
            fixer->keepAlive(run);
            fixer->setList(table.components.empty() ? list(*run, table) : componentList(*run, table));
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
