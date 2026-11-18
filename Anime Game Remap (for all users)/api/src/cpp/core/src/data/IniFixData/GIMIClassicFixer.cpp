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
#include <unordered_set>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/constants/RegDelimitedAddMode.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"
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

            // declareDownloads: each file the parser referenced, declared and fetched
            steps.push_back(GIMISteps::declareDownloads(run.fixer));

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
                    IniKeywords::DrawIndexed, RegFillMissing<>::makeFillMissing(IniKeywords::DrawIndexed, "auto")));
                fill->skipWhen = std::make_pair(IniKeywords::Handling, std::string("skip"));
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
            fixer->setList(list(*run, table));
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
