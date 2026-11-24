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
#include <unordered_set>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/constants/RegDelimitedAddMode.h"
#include "AGRemapCore/data/IniParseData/GIMIClassicParser.h"
#include "AGRemapCore/model/IniNamingTools.h"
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
                if (file.resource.empty()) {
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

        // What the component list reads as it runs, each a named step a user's list can read or replace: every line of each
        // object with the `if` it sits under (the collect `fixRows`, filed in the .ini's parse data -- at the start of the
        // fix, so it sees the game files the parser referenced too), and its DECISIONS, each a GraphVarApply into the
        // fixer's variables: which slots are in the normal-map layout (`normalLayout`), whose texture names can be
        // believed (`byName`) and which call ORFix / NNFix themselves (`ownFix`) -- each a set of slots
        using SlotSet = std::set<ModObj>;
        const std::string FixRows = "fixRows";

        // The list of a skin of several components onto the target's one mesh: the classic list for a merge, with what a
        // skin adds -- tools/Misc/Prototypes/yelanList.py is it in Python, step for step
        F::Steps componentList(Run& run, const F::Table& table) {
            using Row = GraphCollectRow<>;
            using Remap = GraphGroupRemap<>;
            using GroupCollector = ResGroupCollect<>;
            const GIMIParser<>* parser = dynamic_cast<const GIMIParser<>*>(run.fixer.getParser());
            IniFile* iniFile = run.ctx.getIniFile();
            const std::string source = run.fromModName();
            const std::string first = table.components.front().name;
            GraphEditVariables* vars = &run.fixer.fixVariables();
            // fixRows, the collect every rule reads (TemplateFixer runs a list without filing a step's result in the parse
            // data, so the rows are read off the collect itself)
            auto* fixRows = run.keep(std::make_unique<GraphCollect<>>());

            // her slots, which target object each is drawn through, and which .ini it lands in: an object's first slot the
            // mod's own (0), each later one a copy (1, ...) -- the classic merge's rule
            std::vector<std::pair<ModObj, std::string>> slots;
            std::map<ModObj, std::size_t> groupOf;
            std::vector<std::string> targets;
            std::map<std::string, std::size_t> claims;
            for (const F::Component& component : table.components) {
                for (const F::Slot& slot : component.slots) {
                    const ModObj obj(component.name, slot.name);
                    slots.emplace_back(obj, slot.target);
                    groupOf[obj] = claims[slot.target]++;
                    if (std::find(targets.begin(), targets.end(), slot.target) == targets.end()) {
                        targets.push_back(slot.target);
                    }
                }
            }
            std::vector<ModObj> objs, textures;
            if (parser != nullptr) {
                for (const ModObj& obj : parser->modObjs()) {
                    objs.push_back(obj);
                    if (!obj.first.empty() && StringTools::startsWith(obj.second, "tex_")) {
                        textures.push_back(obj);
                    }
                }
            }
            const std::vector<std::string> Kinds = {"ib", "blend", "position", "texcoord", "other"};
            const ModObj Face("", "face");

            auto rows = [fixRows](const ModObj& obj, const std::string& key) {
                std::vector<const Row*> found;
                for (const Row& row : fixRows->rows()) {
                    if (row.graphId.modObj == obj && StringTools::toLower(std::string(StringTools::strip(row.key))) == key) {
                        found.push_back(&row);
                    }
                }
                return found;
            };
            auto decided = [vars](const std::string& decision, const ModObj& slot) {
                const SlotSet* found = vars->find<SlotSet>(decision);
                return found != nullptr && found->count(slot) != 0;
            };
            auto normal = [decided](const ModObj& slot) { return decided("normalLayout", slot); };
            auto byName = [decided](const ModObj& slot) { return decided("byName", slot); };
            // a slot in the target's own normal-map layout that calls ORFix itself keeps its call
            const bool target = table.targetNormalMap;
            auto keepsOwnFix = [decided, normal, target](const ModObj& slot) { return target && normal(slot) && decided("ownFix", slot); };
            auto decide = [&run](const std::string& name, std::function<SlotSet()> rule) {
                return named(run, name, std::make_unique<GraphVarApply>(std::vector<std::string>{},
                    [rule = std::move(rule)](const std::vector<const GraphEditVariables::Value*>&) -> std::optional<GraphEditVariables::Value> {
                        return GraphEditVariables::Value::of(rule());
                    }, name));
            };
            const std::vector<std::string> TexRegs = {"ps-t0", "ps-t1", "ps-t2"};

            // a binding's resource keys: its section here, else a game file or linked .ini resource the parser referenced
            // (IniFile::resourceKVPs) -- a value of them by its key
            auto elsewhere = [&run, parser]() {
                IniFile::Resources found;
                for (const auto& [resource, file] : gameFiles(run, parser)) {
                    auto keys = file->resourceKVPs;
                    keys.emplace_back(IniKeywords::Filename, file->fixedName());
                    found.emplace_back(resource, std::move(keys));
                }
                if (const auto* refs = parser == nullptr ? nullptr
                        : parser->parseData().variables().find<IniFile::Resources>(GIMIClassicParser::AdoptedRefsVar)) {
                    found.insert(found.end(), refs->begin(), refs->end());
                }
                return found;
            };
            auto resourceVal = [iniFile, elsewhere](const std::string& binding, const std::string& key) -> std::string {
                const auto kvps = iniFile == nullptr ? std::nullopt : iniFile->resourceKVPs(binding, elsewhere());
                for (const auto& [k, v] : kvps.value_or(std::vector<std::pair<std::string, std::string>>{})) {
                    if (StringTools::equalsIgnoreCase(k, key)) {
                        return v;
                    }
                }
                return "";
            };
            // the file a binding names
            auto fileOf = [iniFile, resourceVal](const std::string& value) -> std::string {
                const std::string name = resourceVal(value, IniKeywords::Filename);
                return name.empty() ? "" : FileService::absPathOfRelPath(FileService::iniPathToRel(name), iniFile->getFolder());
            };
            auto drawsSkin = [rows, slots]() {
                return std::any_of(slots.begin(), slots.end(), [&rows](const auto& slot) { return !rows(slot.first, IniKeywords::Hash).empty(); });
            };
            auto onGroup0 = [&run](const std::string& name, std::function<EachGroup::GroupEdits()> make) {
                return named(run, name, std::make_unique<EachGroup>([make = std::move(make)](std::size_t group, EachGroup::GraphGroups&) {
                    return group == 0 ? make() : EachGroup::GroupEdits{};
                }));
            };
            F::Steps steps;

            // fixRows: every line of each object
            for (const ModObj& obj : objs) {
                fixRows->keyMatches[GraphId(0, obj.first, obj.second)] = [](const std::string&) { return true; };
            }
            fixRows->withConditions = true;
            fixRows->name = FixRows;
            fixRows->Step::name = FixRows;
            steps.push_back(fixRows);

            // normalLayout: a slot binding a ps-t2 reads normal map / diffuse / light map at ps-t0 / ps-t1 / ps-t2, any other
            // diffuse / light map at ps-t0 / ps-t1 (mods of one slot disagree)
            steps.push_back(decide("normalLayout", [rows, slots]() {
                SlotSet found;
                for (const auto& slot : slots) {
                    if (!rows(slot.first, "ps-t2").empty()) {
                        found.insert(slot.first);
                    }
                }
                return found;
            }));

            // byName: whether a slot's texture NAMES can be believed -- every texture at ps-t0..2 names exactly one role, no
            // two the same (one mod of another skin labels its textures one position off, and "Shadow" names none). A slot
            // binding none of them has no names to believe
            if (table.texRegsByName) {
                steps.push_back(decide("byName", [rows, slots, TexRegs]() {
                    SlotSet found;
                    for (const auto& slot : slots) {
                        std::set<std::string> roles;
                        bool believed = true, any = false;
                        for (const std::string& reg : TexRegs) {
                            const std::vector<const Row*> bound = rows(slot.first, reg);
                            const std::string res = bound.empty() ? "" : IniNamingTools::boundResource(bound.front()->value);
                            if (res.empty()) {
                                continue;
                            }
                            any = true;
                            const char* role = RegValChecks::isNormalMap(res) ? "normalmap" : RegValChecks::isLightMap(res) ? "lightmap"
                                             : RegValChecks::isDiffuse(res) ? "diffuse" : nullptr;
                            believed = believed && role != nullptr && roles.insert(role).second;
                        }
                        if (believed && any) {
                            found.insert(slot.first);
                        }
                    }
                    return found;
                }));
            }

            // ownFix: which slots call ORFix / NNFix themselves
            steps.push_back(decide("ownFix", [rows, slots]() {
                SlotSet found;
                for (const auto& slot : slots) {
                    for (const Row* row : rows(slot.first, IniKeywords::Run)) {
                        if (TemplateFixer::isFixLibraryCall(row->value)) {
                            found.insert(slot.first);
                        }
                    }
                }
                return found;
            }));

            // writeNothing: a file drawing none of her slots (a recolour sibling, bound on the slots of the file that draws
            // them) is left alone
            steps.push_back(onGroup0("writeNothing", [drawsSkin]() {
                EachGroup::GroupEdits edits;
                if (!drawsSkin()) {
                    edits.edits.push_back(std::make_unique<GraphGroupRemove<>>());
                }
                return edits;
            }));

            // declareDownloads: each game file the parser referenced, declared and fetched, then each linked .ini resource
            steps.push_back(declareDownloads(run, parser));

            // lightMaps: her light map bands onto the target's, gated by the diffuse beside it
            steps.push_back(onGroup0("lightMaps", [&run, table, slots, rows, normal, fileOf]() {
                EachGroup::GroupEdits edits;
                if (table.bands.empty()) {
                    return edits;
                }
                for (const auto& [slot, target] : slots) {
                    const std::string diffuseReg = normal(slot) ? "ps-t1" : "ps-t0", lightMapReg = normal(slot) ? "ps-t2" : "ps-t1";
                    const std::vector<const Row*> diffuse = rows(slot, diffuseReg);
                    auto editor = std::make_shared<TexEditor>(std::vector<TexEditor::Filter>{MaterialBandRemapFilter::lightMapEdit(table.bands)(
                        diffuse.empty() ? std::string() : fileOf(diffuse.front()->value))}, false, true);
                    auto* replace = run.keep(std::make_unique<TexReplace<>>(GraphId(0, slot.first, slot.second + "RemapTexLightMap"), editor,
                        TemplateFixer::resEditConfig(), "resourceRemapTexEdit", "LightMap"));
                    auto collect = std::make_unique<Collector>();
                    collect->srcRegs = {{GraphId(0, slot.first, slot.second), lightMapReg}};
                    collect->resEdits = {{"lightMap", replace}};
                    edits.borrowed.push_back(run.keep(std::move(collect)));
                }
                return edits;
            }));

            // texFxLayout: a slot read in a layout other than the target's calls TexFx's variants for its own: the target's
            steps.push_back(onGroup0("texFxLayout", [&run, slots, normal, target]() {
                EachGroup::GroupEdits edits;
                ObjGroupEdit::IniEdits perObj;
                for (const auto& [slot, to] : slots) {
                    if (normal(slot) == target) {
                        continue;
                    }
                    for (auto& edit : TexFxLayout::switches(target)) {
                        perObj.edits[slot].push_back(run.keep(std::make_unique<RegPartEdit<>>(run.keep(std::move(edit)))));
                    }
                    perObj.trackKeys[slot] = false;
                }
                edits.edits.push_back(std::make_unique<ObjGroupEdit>(std::vector<ObjGroupEdit::IniEdits>{std::move(perObj)}, false));
                return edits;
            }));

            // layout: every slot onto the target's layout -- by NAME where its names can be believed (TexRegLayout), else by
            // position: a normal-map slot onto a plain target loses its normal map and shifts down (the diffuse to ps-t0, the
            // light map to ps-t1), a plain slot onto a normal-map target shifts up
            steps.push_back(onGroup0("layout", [&run, slots, normal, byName, target, TexRegs]() {
                using RemapTo = RemapList<std::string, std::string>;
                const auto remapOf = [&run](std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>> rules) -> PartEdit* {
                    return run.keep(std::make_unique<RegPartEdit<>>(run.keep(std::make_unique<RegRemap<>>(std::move(rules)))));
                };
                EachGroup::GroupEdits edits;
                ObjGroupEdit::IniEdits perObj;
                for (const auto& [slot, to] : slots) {
                    if (byName(slot)) {
                        if (!target) {
                            perObj.edits[slot].push_back(run.keep(std::make_unique<RegPartEdit<>>(
                                run.keep(std::make_unique<RegRemove<>>(TexRegLayout::removeNormalMap(TexRegs))))));
                        }
                        perObj.edits[slot].push_back(remapOf(TexRegLayout::byName(TexRegLayout::fixLibraryRoles(target), TexRegs)));
                    } else if (normal(slot) && !target) {
                        perObj.edits[slot] = {run.keep(std::make_unique<RegPartEdit<>>(run.keep(RegRemove<>::of("ps-t0")))),
                                              remapOf({{"ps-t1", RegRemap<>::KeyRemapValue(RemapTo{"ps-t0"})},
                                                       {"ps-t2", RegRemap<>::KeyRemapValue(RemapTo{"ps-t1"})}})};
                    } else if (!normal(slot) && target) {
                        perObj.edits[slot] = {remapOf({{"ps-t0", RegRemap<>::KeyRemapValue(RemapTo{"ps-t1"})},
                                                       {"ps-t1", RegRemap<>::KeyRemapValue(RemapTo{"ps-t2"})}})};
                    } else {
                        continue;
                    }
                    perObj.trackKeys[slot] = false;
                }
                edits.edits.push_back(std::make_unique<ObjGroupEdit>(std::vector<ObjGroupEdit::IniEdits>{std::move(perObj)}, false));
                return edits;
            }));

            // removeFixCalls: every ORFix / NNFix call of the mod goes -- fixCalls calls the target's again, once before each
            // draw -- but the own call of a slot already in the target's normal-map layout
            auto* removeFixCall = run.keep(RegRemove<>::of(IniKeywords::Run, RegRemove<>::RemoveKeyCheck(
                [](long long, const std::string& value) { return TemplateFixer::isFixLibraryCall(value); })));
            PartEdit* removeFixCallPart = run.keep(std::make_unique<RegPartEdit<>>(removeFixCall));
            steps.push_back(onGroup0("removeFixCalls", [slots, keepsOwnFix, removeFixCallPart]() {
                ObjGroupEdit::IniEdits perObj;
                for (const auto& [slot, to] : slots) {
                    if (!keepsOwnFix(slot)) {
                        perObj.edits[slot] = {removeFixCallPart};
                        perObj.trackKeys[slot] = false;
                    }
                }
                EachGroup::GroupEdits edits;
                edits.edits.push_back(std::make_unique<ObjGroupEdit>(std::vector<ObjGroupEdit::IniEdits>{std::move(perObj)}, false));
                return edits;
            }));

            // remapAssets: the target's hashes and indices, before the remap folds the components together (each component's
            // hashes are filed under its own mod type name)
            {
                const auto hashRemap = [&run](const std::string& fromName, std::optional<std::string> notFound) {
                    auto* edit = run.keep(std::make_unique<RegAssetRemap<>>(
                        std::vector<std::pair<std::string, RegAssetRemap<>::AssetSpec>>{
                            {IniKeywords::Hash, RegAssetRemap<>::AssetSpec(run.ctx.modTypeHashes(), std::move(notFound))}},
                        run.toModName, fromName, run.ctx.version(), run.toVersion()));
                    return run.keep(std::make_unique<RegPartEdit<>>(edit));
                };
                Indices* indices = run.ctx.modTypeIndices();
                ObjGroupEdit::IniEdits perObj;
                for (const F::Component& component : table.components) {
                    PartEdit* remap = hashRemap(component.modTypeName, IniKeywords::HashNotFound);
                    for (const F::Slot& slot : component.slots) {
                        const ModObj obj(component.name, slot.name);
                        perObj.edits[obj] = {remap};
                        const std::optional<std::string> index = indices == nullptr ? std::nullopt
                            : indices->get({run.toModName, "", slot.target}, run.toVersion(), false);
                        if (index.has_value()) {
                            auto* edit = run.keep(std::make_unique<RegNewVals<>>(std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>>{
                                {IniKeywords::MatchFirstIndex, RegNewVals<>::NewValSpec(RegNewVals<>::NewVal(*index))}}));
                            perObj.edits[obj].push_back(run.keep(std::make_unique<RegPartEdit<>>(edit)));
                        }
                    }
                    for (const std::string& kind : Kinds) {
                        perObj.edits[ModObj(component.name, kind)] = {remap};
                    }
                }
                perObj.edits[Face] = {hashRemap(table.components.front().modTypeName, std::nullopt)};
                for (const auto& entry : perObj.edits) {
                    perObj.trackKeys[entry.first] = false;
                }
                steps.push_back(named(run, "remapAssets", std::make_unique<ObjGroupEdit>(std::vector<ObjGroupEdit::IniEdits>{perObj}, false)));
            }

            // a component's buffer file in a state of the mod: the one the mod binds there, else her game file
            Z3Context* z3 = iniFile == nullptr ? nullptr : iniFile->getZ3Ctx();
            auto conditioned = [](std::string value, const std::optional<Z3Predicate>& condition) {
                Row row;
                row.value = std::move(value);
                row.condition = condition;
                return row;
            };
            const std::string downloadPrefix = table.downloadPrefix;
            auto filesOf = [rows, fileOf, conditioned, z3, iniFile, downloadPrefix](const std::string& component, const std::string& kind,
                                                                                    const std::string& reg, const std::optional<Z3Predicate>& here) {
                std::vector<Row> found;
                for (const Row* row : rows(ModObj(component, kind), reg)) {
                    const std::string file = fileOf(row->value);
                    if (!file.empty()) {
                        found.push_back(conditioned(file, row->condition));
                    }
                }
                if (!found.empty()) {
                    return GraphCollect<>::valueUnder(found, found.front().value, here, z3);
                }
                // her game file -- none with downloads off: the merge goes without the component
                return (iniFile == nullptr || iniFile->downloadMode == DownloadMode::Disabled) ? std::string() : FileService::absPathOfRelPath(
                    DownloadTools::fixedFileName(downloadPrefix, component + TextTools::capitalize(kind), ".buf"), iniFile->getFolder());
            };
            std::size_t groups = 0;                             // the .ini files the slots land in
            for (const auto& entry : groupOf) {
                groups = std::max(groups, entry.second + 1);
            }

            // bufferMerge: THE BUFFERS MERGED, one set per state of the mod's toggles -- each component's files in that state
            // (her game file where the mod has none), each component's blend through its own vertex group row, and each slot's
            // index buffer shifted by the components before it. Before the slots move: every slot is still its own graph in
            // the mod's own file, so the merge reads one file's states; the remap then carries each rebound section to its object
            {
                const std::optional<Version> fromVersion = run.ctx.version(), toVersion = run.toVersion();
                const ModType* modType = run.ctx.modType();
                auto ibOf = [rows, fileOf, conditioned, z3](const ModObj& slot, const std::optional<Z3Predicate>& here) {
                    std::vector<Row> found;
                    for (const Row* row : rows(slot, IniKeywords::Ib)) {
                        const bool null = StringTools::toLower(std::string(StringTools::strip(row->value))) == IniKeywords::Null;
                        found.push_back(conditioned(null ? std::string() : fileOf(row->value), row->condition));
                    }
                    return found.empty() ? std::string() : GraphCollect<>::valueUnder(found, found.front().value, here, z3);
                };
                // the declared format of the resource a binding names -- an adopted one's too
                auto formatOf = [resourceVal](const std::string& value) {
                    return resourceVal(value, IniKeywords::Format);
                };

                auto resolve = [=, &run](const Z3Predicate* query) {
                    VGMergeGroupConfig config;
                    std::set<std::string> merged;
                    std::optional<Z3Predicate> here;
                    if (query != nullptr && z3 != nullptr) {
                        here = GroupCollector::combineQueries(*query, Z3Predicate::trueValue(*z3), z3);
                    }
                    for (const F::Component& component : table.components) {
                        if (filesOf(component.name, "blend", IniKeywords::Vb1, here).empty()) {
                            continue;                   // no file of it to merge (downloads off) -- merged without it
                        }
                        VGMergeComponentFiles files;
                        files.spec.name = component.name;
                        if (modType != nullptr && modType->vgRemaps != nullptr) {
                            files.spec.remap = modType->vgRemaps->get({source, component.name, run.toModName, std::string("")},
                                                                      {fromVersion, toVersion}, false).value_or(VGRemap{});
                        }
                        files.blendPath = filesOf(component.name, "blend", IniKeywords::Vb1, here);
                        files.positionPath = filesOf(component.name, "position", IniKeywords::Vb0, here);
                        files.texcoordPath = filesOf(component.name, "texcoord", IniKeywords::Vb1, here);
                        config.components.push_back(std::move(files));
                        merged.insert(component.name);
                    }
                    for (const auto& [slot, target] : slots) {
                        if (merged.count(slot.first) == 0) {
                            continue;                   // its component is merged without it
                        }
                        const std::string ib = ibOf(slot, here);
                        if (!ib.empty()) {
                            VGMergeObject object;
                            object.srcPath = ib;
                            object.members = {{slot.first, ib}};
                            config.objects.push_back(std::move(object));
                        }
                        for (const Row* row : rows(slot, IniKeywords::Ib)) {
                            if (StringTools::equalsIgnoreCase(formatOf(row->value), IniKeywords::FormatR16UInt)) {
                                config.ibBytesPerIndex[fileOf(row->value)] = 2;
                            }
                        }
                    }
                    return config;
                };

                const std::string MergeType = "merge";
                auto* builder = run.keep(std::make_unique<VGMergeGroupResBuilder>(source + run.toModName + "Buffers", resolve, iniFile));
                GroupCollector::ByGraph<GroupCollector::ByGraph<std::string>> srcRegs;
                GroupCollector::ByGraph<tsl::ordered_map<std::string, GroupCollector::ResEdit*>> resEdits;
                std::vector<GraphId> optional;
                for (const auto& [kind, reg] : std::vector<std::pair<std::string, std::string>>{
                        {"blend", IniKeywords::Vb1}, {"position", IniKeywords::Vb0}, {"texcoord", IniKeywords::Vb1}}) {
                    const GraphId resObj(0, "", "Merged" + TextTools::capitalize(kind));
                    BaseResEdit<>::ResEditConfig config = TemplateFixer::resEditConfig();
                    config.filePerSection = true;
                    srcRegs[resObj] = {{GraphId(0, first, kind), reg}};
                    resEdits[resObj] = {{MergeType, run.keep(std::make_unique<BufReplace<>>(resObj, std::move(config), kind, std::nullopt))}};
                }
                // an index buffer past the first component, shifted by the ones before it -- an OPTIONAL member: a state where
                // the slot is `null` merges the others without it
                for (const auto& [slot, target] : slots) {
                    if (slot.first == first) {
                        continue;
                    }
                    const GraphId resObj(0, "", slot.first + slot.second + "MergedIb");
                    BaseResEdit<>::ResEditConfig config = TemplateFixer::resEditConfig({{IniKeywords::Format, IniKeywords::FormatR32UInt}});
                    config.filePerSection = true;
                    srcRegs[resObj] = {{GraphId(0, slot.first, slot.second), IniKeywords::Ib}};
                    resEdits[resObj] = {{MergeType, run.keep(std::make_unique<BufReplace<>>(resObj, std::move(config), "ib",
                                                                                           std::optional<std::string>(target)))}};
                    optional.push_back(resObj);
                }
                auto collect = std::make_shared<GroupCollector>(std::vector<std::string>{MergeType}, std::move(srcRegs), std::move(resEdits),
                    tsl::ordered_map<std::string, GroupCollector::GroupedResBuilder*>{{MergeType, builder}},
                    [](const std::string& sectionName) { return sectionName; }, 0);
                for (const GraphId& resObj : optional) {
                    collect->optionalResTypes.insert(resObj);
                }
                run.fixer.keepAlive(collect);
                steps.push_back(onGroup0("bufferMerge", [collect, drawsSkin]() {
                    EachGroup::GroupEdits edits;
                    if (drawsSkin()) {
                        edits.borrowed.push_back(collect.get());
                    }
                    return edits;
                }));
            }

            // slotRemap: each slot onto the target's object, as the classic merge does -- the first slot of an object in the
            // mod's own file, each later one in a copy of it. Every component's buffers onto the target's through the first
            // component's; a recolour is bound on its slots, so its override goes
            {
                const Remap::RenameFunc keepName = [](const std::string& name) { return name; };
                Remap::RemapList remap;
                for (const F::Component& component : table.components) {
                    for (const std::string& kind : Kinds) {
                        std::vector<Remap::RemapTarget> to;
                        if (component.name == first) {
                            to.emplace_back(GraphId(0, "", kind), keepName);
                        }
                        remap.emplace_back(GraphId(0, component.name, kind), std::move(to));
                    }
                }
                for (const auto& [slot, target] : slots) {
                    remap.emplace_back(GraphId(0, slot.first, slot.second),
                                       std::vector<Remap::RemapTarget>{Remap::RemapTarget(GraphId(groupOf[slot], "", target))});
                }
                remap.emplace_back(GraphId(0, Face.first, Face.second), std::vector<Remap::RemapTarget>{Remap::RemapTarget(GraphId(0, Face.first, Face.second), keepName)});
                for (const ModObj& texture : textures) {
                    remap.emplace_back(GraphId(0, texture.first, texture.second), std::vector<Remap::RemapTarget>{});
                }
                steps.push_back(named(run, "slotRemap", std::make_unique<Remap>(std::move(remap))));
            }

            // rename: every section its remap name
            {
                const auto renamer = [&run](std::function<std::string(const std::string&, const std::string&)> name) {
                    auto* edit = run.keep(std::make_unique<GraphRename<>>(
                        [name = std::move(name), toModName = run.toModName](const std::string& old) { return name(old, toModName); }));
                    return run.keep(std::make_unique<GraphPartEdit<>>(edit));
                };
                PartEdit* fixName = renamer(&IniNamingTools::getRemapFixName);
                ObjGroupEdit::IniEdits edits;
                for (const std::string& obj : targets) {
                    edits.edits[objOf(obj)] = {fixName};
                }
                for (const char* obj : {"position", "texcoord", "other"}) {
                    edits.edits[objOf(obj)] = {fixName};
                }
                edits.edits[objOf("ib")] = {renamer(&IniNamingTools::getRemapIbName)};
                edits.edits[objOf("blend")] = {renamer(&IniNamingTools::getRemapBlendName)};
                edits.edits[Face] = {fixName};
                for (const auto& entry : edits.edits) {
                    edits.trackKeys[entry.first] = false;
                }
                steps.push_back(everyGroupStep(run, "rename", std::move(edits)));
            }

            // draws: each object's index buffer drawn whole where it has no draw, the ib section's off, the blend skinning every
            // merged vertex and the vertex limit raised to them -- the most any state of the mod merges
            {
                auto blendOf = [filesOf](const std::string& component, const std::optional<Z3Predicate>& here) {
                    return filesOf(component, "blend", IniKeywords::Vb1, here);
                };
                // the most vertices any state of the mod merges: every state EVERY component's blend can be in together
                // (GraphCollect::states) -- one component may toggle its buffers on its own
                auto vertices = [rows, blendOf, table, z3]() {
                    auto total = [&](const std::optional<Z3Predicate>& here) {
                        long long sum = 0;
                        for (const F::Component& component : table.components) {
                            const std::string blend = blendOf(component.name, here);
                            const std::optional<std::size_t> lines = BufFile::linesOf(blend, table.blendStride);
                            sum += blend.empty() ? 0 : (lines.has_value() && *lines > 0) ? static_cast<long long>(*lines) : component.vertexCount;
                        }
                        return sum;
                    };
                    std::vector<std::vector<Row>> blends;
                    for (const F::Component& component : table.components) {
                        blends.emplace_back();
                        for (const Row* row : rows(ModObj(component.name, "blend"), IniKeywords::Vb1)) {
                            blends.back().push_back(*row);
                        }
                    }
                    std::vector<const std::vector<Row>*> lists;
                    for (const auto& blend : blends) {
                        lists.push_back(&blend);
                    }
                    long long most = 0;
                    for (const std::optional<Z3Predicate>& state : GraphCollect<>::states(lists, z3)) {
                        most = std::max(most, total(state));
                    }
                    return most;
                };
                steps.push_back(onGroup0("draws", [&run, vertices, table, slots, groupOf, groups, rows]() {
                    const std::string count = std::to_string(vertices()), stride = std::to_string(table.positionStride);
                    auto fill = [&run](const std::string& key, const std::string& val) {
                        return run.keep(std::make_unique<GraphPartEdit<>>(run.keep(std::make_unique<RegFillMissing<>>(
                            key, RegFillMissing<>::makeFillMissing(key, val), RegFillMissingMode::BottomCover))));
                    };
                    auto newVals = [&run](std::vector<std::pair<std::string, std::string>> vals) {
                        std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>> specs;
                        for (auto& [key, val] : vals) {
                            specs.emplace_back(key, RegNewVals<>::NewValSpec(RegNewVals<>::NewVal(val)));
                        }
                        return run.keep(std::make_unique<RegPartEdit<>>(run.keep(std::make_unique<RegNewVals<>>(std::move(specs)))));
                    };
                    auto* drawFill = run.keep(std::make_unique<RegFillMissing<>>(
                        IniKeywords::DrawIndexed, RegFillMissing<>::makeFillMissing(IniKeywords::DrawIndexed, "auto"), RegFillMissingMode::BottomCover,
                        false, false, std::nullopt, false, false, std::make_pair(IniKeywords::Handling, IniKeywords::Skip)));
                    PartEdit* drawPart = run.keep(std::make_unique<GraphPartEdit<>>(drawFill));

                    // a slot drawing anything has said what it wants drawn (an `if` chain the fill cannot prove exhaustive, an
                    // `ib = null` branch): only a slot that draws nothing gets `drawindexed = auto`. Per .ini: the slot each
                    // one holds
                    std::vector<ObjGroupEdit::IniEdits> fills(groups);
                    for (const auto& [slot, to] : slots) {
                        if (rows(slot, IniKeywords::DrawIndexed).empty()) {
                            fills[groupOf.at(slot)].edits[objOf(to)] = {drawPart};
                            fills[groupOf.at(slot)].trackKeys[objOf(to)] = false;
                        }
                    }

                    ObjGroupEdit::IniEdits perObj;
                    perObj.edits[objOf("ib")] = {run.keep(std::make_unique<RegPartEdit<>>(run.keep(RegRemove<>::of(IniKeywords::DrawIndexed))))};
                    perObj.edits[objOf("blend")] = {newVals({{IniKeywords::Draw, count + ",0"}}), fill(IniKeywords::Handling, IniKeywords::Skip),
                                                    fill(IniKeywords::Draw, count + ",0")};
                    perObj.edits[objOf("other")] = {newVals({{IniKeywords::OverrideByteStride, stride}, {IniKeywords::OverrideVertexCount, count}}),
                                                    fill(IniKeywords::OverrideByteStride, stride), fill(IniKeywords::OverrideVertexCount, count)};
                    for (const auto& entry : perObj.edits) {
                        perObj.trackKeys[entry.first] = false;
                    }
                    auto edit = std::make_unique<ObjGroupEdit>(std::vector<ObjGroupEdit::IniEdits>{std::move(perObj)}, false);
                    edit->everyGroup = true;
                    EachGroup::GroupEdits edits;
                    edits.edits.push_back(std::make_unique<ObjGroupEdit>(std::move(fills), false));
                    edits.edits.push_back(std::move(edit));
                    return edits;
                }));
            }

            // fixCalls: the target's fix library (NNFix, or ORFix for a normal-map target), once on each path before its draw --
            // or, where the mod's own call stays, once per binding generation the mod's calls do not already serve. Per .ini:
            // the slot each one holds
            {
                const std::string call = target ? IniKeywords::ORFixPath : IniKeywords::NNFixPath;
                PartEdit* perPath = run.keep(std::make_unique<GraphPartEdit<>>(run.keep(std::make_unique<RegDelimitedAdd<>>(
                    RegDelimitedAdd<>::Additions{{IniKeywords::Run, call}},
                    RegDelimitedAdd<>::RegMap{{IniKeywords::DrawIndexed, {}}}, true, RegDelimitedAddMode::PerPath))));
                RegDelimitedAdd<>::RegMap bindings;
                for (const std::string& reg : TexRegs) {
                    bindings.emplace(reg, RegDelimitedAdd<>::Predicate{});
                }
                PartEdit* perGeneration = run.keep(std::make_unique<GraphPartEdit<>>(run.keep(std::make_unique<RegDelimitedAdd<>>(
                    RegDelimitedAdd<>::Additions{{IniKeywords::Run, call}},
                    RegDelimitedAdd<>::RegMap{{IniKeywords::DrawIndexed, {}}}, false, RegDelimitedAddMode::PerBindingGeneration,
                    std::move(bindings),
                    RegDelimitedAdd<>::RegMap{{IniKeywords::Run, [](const std::string& val) { return TemplateFixer::isFixLibraryCall(val); }}}))));
                steps.push_back(onGroup0("fixCalls", [slots, groupOf, groups, keepsOwnFix, perPath, perGeneration]() {
                    std::vector<ObjGroupEdit::IniEdits> perGroup(groups);
                    for (const auto& [slot, to] : slots) {
                        ObjGroupEdit::IniEdits& edits = perGroup[groupOf.at(slot)];
                        edits.edits[objOf(to)] = {keepsOwnFix(slot) ? perGeneration : perPath};
                        edits.trackKeys[objOf(to)] = false;
                    }
                    EachGroup::GroupEdits edits;
                    edits.edits.push_back(std::make_unique<ObjGroupEdit>(std::move(perGroup), false));
                    return edits;
                }));
            }

            // faceSwap: the face's diffuse where the target reads it, no fix call
            {
                using RemapTo = RemapList<std::string, std::string>;
                auto* remap = run.keep(std::make_unique<RegRemap<>>(std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>>{
                    {"ps-t0", RegRemap<>::KeyRemapValue(RemapTo{table.faceReg})}}));
                ObjGroupEdit::IniEdits edits;
                edits.edits[Face] = {removeFixCallPart, run.keep(std::make_unique<RegPartEdit<>>(remap))};
                edits.trackKeys[Face] = false;
                steps.push_back(everyGroupStep(run, "faceSwap", std::move(edits)));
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
