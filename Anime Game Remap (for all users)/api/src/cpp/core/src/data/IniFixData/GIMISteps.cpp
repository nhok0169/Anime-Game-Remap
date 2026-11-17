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

#include "AGRemapCore/data/IniFixData/GIMISteps.h"

#include <algorithm>
#include <map>
#include <optional>
#include <tuple>
#include <unordered_set>

#include "AGRemapCore/constants/IniGraphModObjKeywords.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/constants/RegDelimitedAddMode.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/strategies/ModType.h"
#include "AGRemapCore/model/strategies/iniFixers/GIMIObjPartFilter.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/GraphRename.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegDelimitedAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegFillMissing.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegSurroundedAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCreate.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupPartEdits.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/IterGraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/ResRegCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/FileDownloadEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/PositionEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/TexEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/VGRemapBlendEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegAssetRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegNewVals.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegRemove.h"
#include "AGRemapCore/model/strategies/iniParsers/BaseIniParser.h"
#include "AGRemapCore/model/strategies/iniParsers/GIMIParser.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseData.h"
#include "AGRemapCore/tools/StringTools.h"


namespace AGRemapCore {
    namespace {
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
        const std::vector<std::string> SharedObjs = {"ib", "blend", "position", "texcoord", "other", "face"};

        ModObj objOf(const std::string& obj) {
            return ModObj("", obj);
        }

        // The texture overrides the parser classified: each an object named by its texture's hash type (tex_<obj>_<role>)
        std::vector<std::string> textureObjsOf(GIMISteps::Run& run) {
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

        // (source object, target object, group): which group each claim of a target lands in -- the first claim
        // the mod's own file, each later one a copy (GraphGroupRemap)
        struct Claim {
            std::string src;
            std::string tgt;
            std::size_t group;
        };

        std::vector<Claim> claimsOf(const GIMISteps::Splits& splits) {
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

        // a step named 'name' of one entry that edits each object wherever it lands
        std::unique_ptr<ObjGroupEdit> everyGroupStep(const std::string& name, ObjGroupEdit::IniEdits edits) {
            auto step = std::make_unique<ObjGroupEdit>(std::vector<ObjGroupEdit::IniEdits>{std::move(edits)}, false);
            step->everyGroup = true;
            step->name = name;
            return step;
        }

        // a step named 'name' of one entry per group
        std::unique_ptr<ObjGroupEdit> perGroupStep(const std::string& name, std::vector<ObjGroupEdit::IniEdits> edits) {
            auto step = std::make_unique<ObjGroupEdit>(std::move(edits), false);
            step->name = name;
            return step;
        }

        std::vector<std::pair<std::string, std::optional<RegRemove<>::RemoveKeyCheck>>> removeKeysOf(
                const std::vector<GIMISteps::RegRef>& regs) {
            std::vector<std::pair<std::string, std::optional<RegRemove<>::RemoveKeyCheck>>> keys;
            for (const GIMISteps::RegRef& ref : regs) {
                if (!ref.check) {
                    keys.emplace_back(ref.reg, std::nullopt);
                    continue;
                }
                keys.emplace_back(ref.reg, RegRemove<>::RemoveKeyCheck(
                    [check = ref.check](long long, const std::string& val) { return check(val); }));
            }
            return keys;
        }

        std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>> remapRulesOf(
                const std::vector<GIMISteps::RegRemapRule>& rules) {
            std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>> remaps;
            for (const GIMISteps::RegRemapRule& rule : rules) {
                RemapList<std::string, std::string> targets;
                for (const GIMISteps::RegRef& to : rule.to) {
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
    }


    std::string GIMISteps::Run::fromModName() const {
        return ctx.modTypeName().value_or("");
    }


    std::optional<Version> GIMISteps::Run::toVersion() const {
        const IniFile* ini = ctx.getIniFile();
        return ini == nullptr ? std::nullopt : ini->toVersion;
    }

    std::optional<Version> GIMISteps::Run::fromVersion() const {
        return ctx.version();
    }

    const ModType* GIMISteps::Run::modType() const {
        return ctx.modType();
    }

    void GIMISteps::Run::keepAlive(std::shared_ptr<void> object) {
        fixer.keepAlive(std::move(object));
    }


    template <typename T>
    T* GIMISteps::keep(Run& run, std::unique_ptr<T> object) {
        T* raw = object.get();
        run.fixer.keepAlive(std::shared_ptr<T>(std::move(object)));
        return raw;
    }


    IniFixBuilder::Factory GIMISteps::fixer(std::function<Steps(Run& run)> steps, std::vector<std::string> hiddenObjs,
                                            std::string copyPreamble) {
        return [steps = std::move(steps), hiddenObjs = std::move(hiddenObjs), copyPreamble = std::move(copyPreamble)](
                   BaseIniParser<>* parser, const std::string& toModName, std::optional<int> modTypeId) {
            auto fixer = std::make_shared<TemplateFixer>(parser, toModName, modTypeId);
            for (const std::string& obj : hiddenObjs) {
                fixer->hiddenModObjs.insert(objOf(obj));
            }
            fixer->copyPreamble = copyPreamble;

            // on the heap and owned by the fixer: a step that builds its edits per group does so when the fix runs
            auto run = std::make_shared<Run>(*fixer, IniFileFixContext(parser != nullptr ? parser->getIniFile() : nullptr,
                                                                       modTypeId), toModName);
            fixer->keepAlive(run);
            fixer->setList(steps(*run));
            return std::shared_ptr<BaseIniFixer<>>(fixer);
        };
    }


    GIMISteps::Splits GIMISteps::oneToOne(const std::vector<std::string>& drawnObjs) {
        Splits splits;
        for (const std::string& obj : drawnObjs) {
            splits.emplace_back(obj, std::vector<std::string>{obj});
        }
        return splits;
    }


    std::vector<std::string> GIMISteps::targetsOf(const Splits& splits) {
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


    GIMISteps::Step* GIMISteps::split(Run& run, const Splits& splits) {
        const std::vector<Claim> claims = claimsOf(splits);
        const std::size_t groups = groupCountOf(claims);

        ObjGroupRemap::RemapList remap;
        for (const auto& [src, targets] : splits) {
            std::vector<ObjGroupRemap::RemapTarget> to;
            for (const std::string& tgt : targets) {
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
        auto step = std::make_unique<ObjGroupRemap>(std::move(remap));
        step->name = "split";
        return keep(run, std::move(step));
    }


    GIMISteps::Step* GIMISteps::blendRemap(Run& run) {
        auto* filter = keep(run, std::make_unique<ObjFilter>(run.ctx.modTypeHashes(), run.ctx.modTypeIndices(),
                                                             ObjFilter::KeySet{IbHashKey}, run.ctx.version()));
        auto step = std::make_unique<EachGroup>([&run, filter](std::size_t group, EachGroup::GraphGroups&) {
            const GraphId blend(group, "", "blend");
            auto* replace = keep(run, std::make_unique<VGRemapBlendReplace<>>(
                GraphId(group, "", "blendRemapBlend"), TemplateFixer::resEditConfig(), run.ctx.modType(),
                run.ctx.version(), run.toVersion()));
            auto collect = std::make_unique<Collector>();
            collect->srcRegs = {{blend, IniKeywords::Vb1}};
            collect->resEdits = {{IniKeywords::Blend, replace}};
            collect->partPredicates = {{blend, filter->hashTypeParts(BlendHashKey)}};
            collect->trackKeysIsGlobal = false;
            collect->trackKeys = {{blend, true}};
            collect->keysToTrack = {{blend, std::unordered_set<std::string>{IniKeywords::Hash}}};
            EachGroup::GroupEdits edits;
            edits.borrowed.push_back(keep(run, std::move(collect)));
            return edits;
        });
        step->name = "blendRemap";
        return keep(run, std::move(step));
    }


    GIMISteps::Step* GIMISteps::declareDownloads(Run& run) {
        // read when the step runs: the parser has filed them by then
        auto step = std::make_unique<EachGroup>([&run](std::size_t group, EachGroup::GraphGroups&) {
            EachGroup::GroupEdits edits;
            const auto* parser = run.fixer.getParser();
            const auto* downloads = parser == nullptr ? nullptr
                                  : parser->parseData().variables().find<std::vector<Download>>(DownloadsVar);
            if (group != 0 || parser == nullptr) {
                return edits;
            }

            for (const Download& download : downloads == nullptr ? std::vector<Download>{} : *downloads) {
                FileDownloadCreate<>::File file;
                file.keys = download.keys;
                file.file = download.file;
                file.url = download.url;
                auto* create = keep(run, std::make_unique<FileDownloadCreate<>>(
                    GraphId(0, IniGraphModObjKeywords::Download, download.name),
                    std::unordered_map<std::string, FileDownloadCreate<>::File>{{download.resource, std::move(file)}},
                    TemplateFixer::resEditConfig()));

                const GraphId src(0, download.obj.first, download.obj.second);
                auto collect = std::make_unique<Collector>();
                collect->srcRegs = {{src, download.reg}};
                collect->resEdits = {{"download", create}};
                collect->resPredicates[src] = [resource = download.resource](const std::string&, const std::string& val,
                                                                             const Collector::IterData&) {
                    return StringTools::strip(val) == resource;
                };
                edits.borrowed.push_back(keep(run, std::move(collect)));
            }

            // then the mod's own files the parser bound and no section declares
            const auto* refs = parser->parseData().variables().find<std::vector<Ref>>(RefsVar);
            for (const Ref& ref : refs == nullptr ? std::vector<Ref>{} : *refs) {
                TemplateFixer::Section* section = keep(run, TemplateFixer::makeSection(ref.name, ref.keys));
                auto create = std::make_unique<GraphCreate<>>(GraphId(0, IniGraphModObjKeywords::Download, ref.name), nullptr);
                create->runConfig = TemplateFixer::sectionRunConfig();
                create->sectionsOf = [section](std::size_t group) {
                    return group == 0 ? std::vector<TemplateFixer::Section*>{section} : std::vector<TemplateFixer::Section*>{};
                };
                edits.borrowed.push_back(keep(run, std::move(create)));
            }
            return edits;
        });
        step->name = "declareDownloads";
        return keep(run, std::move(step));
    }


    GIMISteps::Step* GIMISteps::carryToggles(Run& run) {
        // read when the step runs: the parser has filed them by then, and every group exists
        auto step = std::make_unique<EachGroup>([&run](std::size_t group, EachGroup::GraphGroups&) {
            EachGroup::GroupEdits edits;
            const auto* parser = run.fixer.getParser();
            if (group != 0 || parser == nullptr) {
                return edits;
            }

            const auto* carried = parser->parseData().variables().find<std::vector<Ref>>(CarriedVar);
            std::size_t ind = 0;
            for (const Ref& ref : carried == nullptr ? std::vector<Ref>{} : *carried) {
                TemplateFixer::Section* section = keep(run, TemplateFixer::makeSection(ref.name, ref.keys));
                auto create = std::make_unique<GraphCreate<>>(
                    GraphId(0, "", "carriedRemap" + std::to_string(ind++)), nullptr);
                create->runConfig = TemplateFixer::sectionRunConfig();
                create->sectionsOf = [section](std::size_t) { return std::vector<TemplateFixer::Section*>{section}; };
                edits.borrowed.push_back(keep(run, std::move(create)));
            }
            return edits;
        });
        step->name = "carryToggles";
        return keep(run, std::move(step));
    }


    std::optional<std::vector<std::pair<std::string, std::string>>> GIMISteps::parsedResource(
            const IniParseData& data, const std::string& resource) {
        if (const auto* downloads = data.variables().find<std::vector<Download>>(DownloadsVar)) {
            for (const Download& download : *downloads) {
                if (download.resource == resource) {
                    std::vector<std::pair<std::string, std::string>> keys{{IniKeywords::Filename, download.file}};
                    keys.insert(keys.end(), download.keys.begin(), download.keys.end());
                    return keys;
                }
            }
        }
        if (const auto* refs = data.variables().find<std::vector<Ref>>(RefsVar)) {
            for (const Ref& ref : *refs) {
                if (ref.name == resource) {
                    return ref.keys;
                }
            }
        }
        return std::nullopt;
    }


    GIMISteps::Step* GIMISteps::positionEdit(Run& run, BufFile::Filter filter) {
        auto step = std::make_unique<EachGroup>([&run, filter = std::move(filter)](std::size_t group, EachGroup::GraphGroups&) {
            auto* replace = keep(run, std::make_unique<PositionEditReplace<>>(
                GraphId(group, "", "positionRemapPosition"), TemplateFixer::resEditConfig(), filter));
            auto collect = std::make_unique<Collector>();
            collect->srcRegs = {{GraphId(group, "", "position"), IniKeywords::Vb0}};
            collect->resEdits = {{IniKeywords::Position, replace}};
            EachGroup::GroupEdits edits;
            edits.borrowed.push_back(keep(run, std::move(collect)));
            return edits;
        });
        step->name = "positionEdit";
        return keep(run, std::move(step));
    }


    GIMISteps::Step* GIMISteps::texEdit(Run& run, const Splits& splits, TexEdit edit) {
        const std::vector<Claim> claims = claimsOf(splits);
        auto step = std::make_unique<EachGroup>([&run, claims, edit = std::move(edit)](std::size_t group, EachGroup::GraphGroups&) {
            EachGroup::GroupEdits edits;
            if (!edit.srcObj.empty() && std::none_of(claims.begin(), claims.end(), [&](const Claim& claim) {
                    return claim.group == group && claim.tgt == edit.obj && claim.src == edit.srcObj; })) {
                return edits;
            }
            const GraphId src(group, "", edit.obj);
            auto* replace = keep(run, std::make_unique<TexReplace<>>(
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
            edits.borrowed.push_back(keep(run, std::move(collect)));
            return edits;
        });
        step->name = "texEdit";
        return keep(run, std::move(step));
    }


    GIMISteps::Step* GIMISteps::firstIndex(Run& run, const Splits& splits) {
        auto* filter = keep(run, std::make_unique<ObjFilter>(run.ctx.modTypeHashes(), run.ctx.modTypeIndices(),
                                                             ObjFilter::KeySet{IbHashKey}, run.ctx.version()));
        Indices* indices = run.ctx.modTypeIndices();
        const std::vector<Claim> claims = claimsOf(splits);

        std::vector<ObjGroupEdit::IniEdits> perGroup(groupCountOf(claims));
        for (const Claim& claim : claims) {
            const std::optional<std::string> index = indices == nullptr ? std::nullopt
                : indices->get({run.toModName, "", claim.tgt}, run.toVersion(), false);
            if (!index.has_value()) {
                continue;
            }
            auto* edit = keep(run, std::make_unique<RegNewVals<>>(std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>>{
                {IniKeywords::MatchFirstIndex, RegNewVals<>::NewValSpec(RegNewVals<>::NewVal(*index))}}));
            ObjGroupEdit::IniEdits& edits = perGroup[claim.group];
            edits.edits[objOf(claim.tgt)] = {keep(run, std::make_unique<RegPartEdit<>>(edit))};
            edits.keyFilters[objOf(claim.tgt)] = {filter->filter(objOf(claim.src))};
            edits.keysToTrack[objOf(claim.tgt)] = filter->keysToTrack();
            edits.trackKeys[objOf(claim.tgt)] = true;
        }
        return keep(run, perGroupStep("firstIndex", std::move(perGroup)));
    }


    GIMISteps::Step* GIMISteps::removeRegs(Run& run, const ObjRegs& objRegs) {
        ObjGroupEdit::IniEdits edits;
        for (const auto& [obj, regs] : objRegs) {
            auto* edit = keep(run, std::make_unique<RegRemove<>>(removeKeysOf(regs)));
            edits.edits[objOf(obj)] = {keep(run, std::make_unique<RegPartEdit<>>(edit))};
            edits.trackKeys[objOf(obj)] = false;
        }
        return keep(run, everyGroupStep("removeRegs", std::move(edits)));
    }


    GIMISteps::Step* GIMISteps::srcRemoveRegs(Run& run, const Splits& splits, const ObjRegs& srcObjRegs) {
        const std::vector<Claim> claims = claimsOf(splits);
        std::vector<ObjGroupEdit::IniEdits> perGroup(groupCountOf(claims));
        for (const auto& [src, regs] : srcObjRegs) {
            for (const Claim& claim : claims) {
                if (claim.src != src) {
                    continue;
                }
                auto* edit = keep(run, std::make_unique<RegRemove<>>(removeKeysOf(regs)));
                perGroup[claim.group].edits[objOf(claim.tgt)] = {keep(run, std::make_unique<RegPartEdit<>>(edit))};
                perGroup[claim.group].trackKeys[objOf(claim.tgt)] = false;
            }
        }
        return keep(run, perGroupStep("srcRemoveRegs", std::move(perGroup)));
    }


    GIMISteps::Step* GIMISteps::removeFixCalls(Run& run, const Splits& splits, bool libraries,
                                               std::vector<std::string> paths, std::vector<std::string> folders) {
        auto* edit = keep(run, RegRemove<>::of(IniKeywords::Run, RegRemove<>::RemoveKeyCheck(
            [libraries, paths = std::move(paths), folders = std::move(folders)](long long, const std::string& value) {
                if (libraries && TemplateFixer::isFixLibraryCall(value)) {
                    return true;
                }
                if (std::find(paths.begin(), paths.end(), value) != paths.end()) {
                    return true;
                }
                return std::any_of(folders.begin(), folders.end(),
                                   [&value](const std::string& folder) { return StringTools::startsWith(value, folder); });
            })));
        PartEdit* part = keep(run, std::make_unique<RegPartEdit<>>(edit));

        ObjGroupEdit::IniEdits edits;
        for (const std::string& obj : targetsOf(splits)) {
            edits.edits[objOf(obj)] = {part};
            edits.trackKeys[objOf(obj)] = false;
        }
        return keep(run, everyGroupStep("removeFixCalls", std::move(edits)));
    }


    GIMISteps::Step* GIMISteps::remapRegs(Run& run, const ObjRemaps& objRemaps) {
        ObjGroupEdit::IniEdits edits;
        for (const auto& [obj, rules] : objRemaps) {
            auto* edit = keep(run, std::make_unique<RegRemap<>>(remapRulesOf(rules)));
            edits.edits[objOf(obj)] = {keep(run, std::make_unique<RegPartEdit<>>(edit))};
            edits.trackKeys[objOf(obj)] = false;
        }
        return keep(run, everyGroupStep("remapRegs", std::move(edits)));
    }


    GIMISteps::Step* GIMISteps::srcRemapRegs(Run& run, const Splits& splits, const ObjRemaps& srcObjRemaps) {
        const std::vector<Claim> claims = claimsOf(splits);
        std::vector<ObjGroupEdit::IniEdits> perGroup(groupCountOf(claims));
        for (const auto& [src, rules] : srcObjRemaps) {
            for (const Claim& claim : claims) {
                if (claim.src != src) {
                    continue;
                }
                auto* edit = keep(run, std::make_unique<RegRemap<>>(remapRulesOf(rules)));
                perGroup[claim.group].edits[objOf(claim.tgt)] = {keep(run, std::make_unique<RegPartEdit<>>(edit))};
                perGroup[claim.group].trackKeys[objOf(claim.tgt)] = false;
            }
        }
        return keep(run, perGroupStep("srcRemapRegs", std::move(perGroup)));
    }


    GIMISteps::Step* GIMISteps::rename(Run& run, const std::vector<std::string>& drawnObjs) {
        const auto renamer = [&run](std::function<std::string(const std::string&, const std::string&)> name) {
            auto* edit = keep(run, std::make_unique<GraphRename<>>(
                [name = std::move(name), toModName = run.toModName](const std::string& old) { return name(old, toModName); }));
            return keep(run, std::make_unique<GraphPartEdit<>>(edit));
        };
        PartEdit* fixName = renamer(&IniNamingTools::getRemapFixName);

        ObjGroupEdit::IniEdits edits;
        for (const std::string& obj : drawnObjs) {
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
        return keep(run, everyGroupStep("rename", std::move(edits)));
    }


    GIMISteps::Step* GIMISteps::moveDrawIndexed(Run& run, const Splits& splits) {
        auto* fill = keep(run, std::make_unique<RegFillMissing<>>(
            IniKeywords::DrawIndexed, RegFillMissing<>::makeFillMissing(IniKeywords::DrawIndexed, "auto")));
        fill->skipWhen = std::make_pair(IniKeywords::Handling, std::string("skip"));
        PartEdit* fillPart = keep(run, std::make_unique<GraphPartEdit<>>(fill));
        auto* remove = keep(run, RegRemove<>::of(IniKeywords::DrawIndexed));

        ObjGroupEdit::IniEdits edits;
        for (const std::string& obj : targetsOf(splits)) {
            edits.edits[objOf(obj)] = {fillPart};
            edits.trackKeys[objOf(obj)] = false;
        }
        edits.edits[objOf("ib")] = {keep(run, std::make_unique<RegPartEdit<>>(remove))};
        edits.trackKeys[objOf("ib")] = false;
        return keep(run, everyGroupStep("moveDrawIndexed", std::move(edits)));
    }


    GIMISteps::Step* GIMISteps::fixCalls(Run& run, const Splits& splits, const ObjPaths& objPaths) {
        ObjGroupEdit::IniEdits edits;
        for (const std::string& obj : targetsOf(splits)) {
            std::vector<std::string> paths = {IniKeywords::NNFixPath};
            for (const auto& [named, namedPaths] : objPaths) {
                if (named == obj) {
                    paths = namedPaths;
                }
            }

            std::vector<PartEdit*> parts;
            for (const std::string& path : paths) {
                if (StringTools::startsWith(path, IniKeywords::TexFxFolder)) {
                    auto* add = keep(run, std::make_unique<RegSurroundedAdd<>>(
                        RegSurroundedAdd<>::Additions{{IniKeywords::Run, path}}, RegSurroundedAdd<>::RegMap{},
                        RegSurroundedAdd<>::RegMap{}, false,
                        RegSurroundedAdd<>::RegMap{{IniKeywords::PsT69, {}}, {IniKeywords::PsT70, {}}}));
                    parts.push_back(keep(run, std::make_unique<GraphPartEdit<>>(add)));
                    continue;
                }
                auto* add = keep(run, std::make_unique<RegDelimitedAdd<>>(
                    RegDelimitedAdd<>::Additions{{IniKeywords::Run, path}},
                    RegDelimitedAdd<>::RegMap{{IniKeywords::DrawIndexed, {}}},
                    /*pathEndOnlyWhenUndelimited*/ true, RegDelimitedAddMode::PerPath));
                parts.push_back(keep(run, std::make_unique<GraphPartEdit<>>(add)));
            }
            if (parts.empty()) {
                continue;
            }
            edits.edits[objOf(obj)] = std::move(parts);
            edits.trackKeys[objOf(obj)] = false;
        }
        return keep(run, everyGroupStep("fixCalls", std::move(edits)));
    }


    GIMISteps::Step* GIMISteps::remapHashes(Run& run, const Splits& splits) {
        const auto hashes = [&run](std::optional<std::string> notFound) {
            auto* edit = keep(run, std::make_unique<RegAssetRemap<>>(
                std::vector<std::pair<std::string, RegAssetRemap<>::AssetSpec>>{
                    {IniKeywords::Hash, RegAssetRemap<>::AssetSpec(run.ctx.modTypeHashes(), std::move(notFound))}},
                run.toModName, run.fromModName(), run.ctx.version(), run.toVersion()));
            return keep(run, std::make_unique<RegPartEdit<>>(edit));
        };
        PartEdit* remap = hashes(IniKeywords::HashNotFound);

        ObjGroupEdit::IniEdits edits;
        for (const std::string& obj : targetsOf(splits)) {
            edits.edits[objOf(obj)] = {remap};
        }
        for (const std::string& obj : {"ib", "blend", "position", "texcoord", "other"}) {
            edits.edits[objOf(obj)] = {remap};
        }
        // the face, and each texture override: a texture the target has no counterpart of keeps its hash
        PartEdit* keepUnmatched = hashes(std::nullopt);
        edits.edits[objOf("face")] = {keepUnmatched};
        for (const std::string& obj : textureObjsOf(run)) {
            edits.edits[objOf(obj)] = {keepUnmatched};
        }
        for (const auto& entry : edits.edits) {
            edits.trackKeys[entry.first] = false;
        }
        return keep(run, everyGroupStep("remapHashes", std::move(edits)));
    }


    GIMISteps::Step* GIMISteps::newVals(Run& run, const ObjVals& objVals) {
        ObjGroupEdit::IniEdits edits;
        for (const auto& [obj, vals] : objVals) {
            std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>> specs;
            for (const auto& [reg, val] : vals) {
                specs.emplace_back(reg, RegNewVals<>::NewValSpec(RegNewVals<>::NewVal(val)));
            }
            auto* edit = keep(run, std::make_unique<RegNewVals<>>(std::move(specs)));
            edits.edits[objOf(obj)] = {keep(run, std::make_unique<RegPartEdit<>>(edit))};
            edits.trackKeys[objOf(obj)] = false;
        }
        return keep(run, everyGroupStep("newVals", std::move(edits)));
    }


    GIMISteps::Step* GIMISteps::faceSwap(Run& run, const std::string& diffuseReg, const std::string& lightMapReg) {
        using RemapTo = RemapList<std::string, std::string>;
        auto* edit = keep(run, std::make_unique<RegRemap<>>(std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>>{
            {diffuseReg, RegRemap<>::KeyRemapValue(RemapTo{lightMapReg})},
            {lightMapReg, RegRemap<>::KeyRemapValue(RemapTo{diffuseReg})}}));

        ObjGroupEdit::IniEdits edits;
        edits.edits[objOf("face")] = {keep(run, std::make_unique<RegPartEdit<>>(edit))};
        edits.trackKeys[objOf("face")] = false;
        return keep(run, everyGroupStep("faceSwap", std::move(edits)));
    }


    GIMISteps::Step* GIMISteps::texAdd(Run& run, TexAdd add) {
        auto step = std::make_unique<EachGroup>([&run, add = std::move(add)](std::size_t group, EachGroup::GraphGroups&) {
            auto* create = keep(run, std::make_unique<TexCreate<>>(
                GraphId(group, "", add.obj + "RemapTexAdd"), add.name, std::make_shared<TexCreator>(add.creator),
                TemplateFixer::resEditConfig()));
            auto collect = std::make_unique<Collector>();
            collect->srcRegs = {{GraphId(group, "", add.obj), add.reg}};
            collect->resEdits = {{add.obj, create}};
            EachGroup::GroupEdits edits;
            edits.borrowed.push_back(keep(run, std::move(collect)));
            return edits;
        });
        step->name = "texAdd";
        return keep(run, std::move(step));
    }
}
