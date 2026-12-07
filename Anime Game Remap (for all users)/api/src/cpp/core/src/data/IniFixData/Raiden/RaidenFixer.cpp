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

#include "AGRemapCore/data/IniFixData/Raiden/RaidenFixer.h"

#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMIFixer.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"
#include "AGRemapCore/data/IniFixData/TemplateFixer.h"
#include "AGRemapCore/data/IniParseData/GIMIParser.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/strategies/iniFixers/GIMIObjPartFilter.h"
#include "AGRemapCore/model/strategies/iniFixers/IniFileFixContext.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/GraphRename.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegDelimitedAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupPartEdits.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/ResRegCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/VGRemapBlendEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegAssetRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegRemove.h"
#include "AGRemapCore/model/strategies/iniParsers/BaseIniParser.h"


namespace AGRemapCore {
    namespace {
        using Step = BaseIniGraphGroupEdit<std::string, std::string>;
        using ObjGroupEdit = GraphGroupEdit<>;
        using ModObj = ObjGroupEdit::ModObj;
        using PartEdit = ObjGroupEdit::PartEdit;
        using GraphId = Step::GraphId;
        using Collector = ResRegCollect<>;
        using ObjFilter = GIMIObjPartFilter<>;

        // Raiden's drawn objects (one ib, three index windows), her blend and her face -- the objects RaidenParser classifies
        const std::vector<ModObj> Drawn = {{"", "head"}, {"", "body"}, {"", "dress"}};
        const ModObj Blend{"", GIMISteps::BlendObj};
        const ModObj Face{"", GIMISteps::FaceObj};
        const std::string BlendHashKey = "blend_vb";
    }


    /*
     * Raiden -> RaidenBoss, a list of named edits (the same list as Tools/Misc/Prototypes/raidenList.py). The boss draws
     * Raiden's own geometry, so every hash but the blend's is kept and the mod's sections are renamed in place, the
     * originals hidden:
     *
     *  blendRemap      the blend buffer (vb1 of the section carrying a blend_vb hash) onto the boss's vertex groups
     *  renames         each object's sections renamed as the fix's (the blend's as the fix's blend)
     *  removeFixCalls  the mod's own run = calls of ORFix / NNFix, on each drawn object
     *  fixCalls        NNFix before each drawindexed of each drawn object
     *  remapHashes     the blend's hash, the boss's (HashNotFound where she has none)
     *  faceSwap        the face's diffuse and light map registers swapped, into GI 6.x's order
     */
    IniFixBuilder::Factory IniFixBuilderFuncs::raiden6_1() {
        return [](BaseIniParser<>* parser, const std::string& toModName, std::optional<int> modTypeId) {
            auto fixer = std::make_shared<GIMIFixer>(parser, toModName, modTypeId);
            fixer->hiddenModObjs.insert(Drawn.begin(), Drawn.end());
            fixer->hiddenModObjs.insert(Face);

            auto ctx = std::make_shared<IniFileFixContext>(parser != nullptr ? parser->getIniFile() : nullptr, modTypeId);
            fixer->keepAlive(ctx);
            const IniFile* iniFile = ctx->getIniFile();
            const std::optional<Version> fromVersion = ctx->version();
            const std::optional<Version> toVersion = iniFile == nullptr ? std::nullopt : iniFile->toVersion;
            const std::string fromModName = ctx->modTypeName().value_or("");

            // an edit the list borrows, owned by the fixer
            auto keep = [&fixer](auto object) {
                auto* raw = object.get();
                fixer->keepAlive(std::shared_ptr<typename decltype(object)::element_type>(std::move(object)));
                return raw;
            };
            auto step = [&keep](const std::string& name, ObjGroupEdit::IniEdits edits) -> Step* {
                return Step::named(name, keep(std::make_unique<ObjGroupEdit>(std::vector<ObjGroupEdit::IniEdits>{std::move(edits)}, false)));
            };
            auto reg = [&keep](auto edit) -> PartEdit* {
                return keep(std::make_unique<RegPartEdit<>>(keep(std::move(edit))));
            };
            auto graph = [&keep](auto edit) -> PartEdit* {
                return keep(std::make_unique<GraphPartEdit<>>(keep(std::move(edit))));
            };

            auto* window = keep(std::make_unique<ObjFilter>(ctx->modTypeHashes(), ctx->modTypeIndices(),
                                                            ObjFilter::KeySet{GIMIParser::ibHashKey()}, fromVersion));
            std::vector<Step*> steps;

            // blendRemap: the blend buffer (vb1 of the section carrying a blend_vb hash) onto the boss's vertex groups
            {
                const GraphId blend(0, Blend.first, Blend.second);
                auto collect = std::make_unique<Collector>();
                collect->srcRegs = {{blend, IniKeywords::Vb1}};
                collect->resEdits = {{IniKeywords::Blend, keep(std::make_unique<VGRemapBlendReplace<>>(
                    GraphId(0, Blend.first, Blend.second + "RemapBlend"), TemplateFixer::resEditConfig(), ctx->modType(),
                    fromVersion, toVersion))}};
                collect->partPredicates = {{blend, window->hashTypeParts(BlendHashKey)}};
                collect->trackKeysIsGlobal = false;
                collect->trackKeys = {{blend, true}};
                collect->keysToTrack = {{blend, std::unordered_set<std::string>{IniKeywords::Hash}}};
                steps.push_back(Step::named("blendRemap", keep(std::move(collect))));
            }

            // renames: each object's sections renamed as the fix's, the blend's as the fix's blend
            {
                PartEdit* rename = graph(std::make_unique<GraphRename<>>([toModName](const std::string& section) {
                    return IniNamingTools::getRemapFixName(section, toModName);
                }));
                ObjGroupEdit::IniEdits edits;
                for (const ModObj& obj : Drawn) {
                    edits.edits[obj] = {rename};
                }
                edits.edits[Face] = {rename};
                edits.edits[Blend] = {graph(std::make_unique<GraphRename<>>([toModName](const std::string& section) {
                    return IniNamingTools::getRemapBlendName(section, toModName);
                }))};
                steps.push_back(step("renames", std::move(edits)));
            }

            // removeFixCalls: the mod's own run = calls of ORFix / NNFix, on each drawn object
            {
                PartEdit* remove = reg(RegRemove<>::of(IniKeywords::Run, RegRemove<>::RemoveKeyCheck(
                    [](long long, const std::string& value) { return GIMIFixer::isFixLibraryCall(value); })));
                ObjGroupEdit::IniEdits edits;
                for (const ModObj& obj : Drawn) {
                    edits.edits[obj] = {remove};
                }
                steps.push_back(step("removeFixCalls", std::move(edits)));
            }

            // fixCalls: NNFix before each drawindexed of each drawn object
            {
                PartEdit* add = graph(std::make_unique<RegDelimitedAdd<>>(
                    RegDelimitedAdd<>::Additions{{IniKeywords::Run, IniKeywords::NNFixPath}},
                    RegDelimitedAdd<>::RegMap{{IniKeywords::DrawIndexed, {}}}));
                ObjGroupEdit::IniEdits edits;
                for (const ModObj& obj : Drawn) {
                    edits.edits[obj] = {add};
                }
                steps.push_back(step("fixCalls", std::move(edits)));
            }

            // remapHashes: the blend's hash, the boss's (HashNotFound where she has none)
            {
                ObjGroupEdit::IniEdits edits;
                edits.edits[Blend] = {reg(std::make_unique<RegAssetRemap<>>(
                    std::vector<std::pair<std::string, RegAssetRemap<>::AssetSpec>>{
                        {IniKeywords::Hash, RegAssetRemap<>::AssetSpec(ctx->modTypeHashes(), IniKeywords::HashNotFound)}},
                    toModName, fromModName, fromVersion, toVersion))};
                steps.push_back(step("remapHashes", std::move(edits)));
            }

            // faceSwap: the face's diffuse and light map registers swapped, into GI 6.x's order
            {
                const std::string diffuse = GIMIFixer::faceDiffuseReg();
                const std::string lightMap = GIMIFixer::faceLightMapReg();
                ObjGroupEdit::IniEdits edits;
                edits.edits[Face] = {reg(std::make_unique<RegRemap<>>(std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>>{
                    RegRemap<>::renameRule(diffuse, {lightMap}), RegRemap<>::renameRule(lightMap, {diffuse})}))};
                steps.push_back(step("faceSwap", std::move(edits)));
            }

            fixer->setList(std::move(steps));
            return std::shared_ptr<BaseIniFixer<>>(fixer);
        };
    }


    IniFixBuilder::Factory RaidenFixer::v6_1() {
        return IniFixBuilderFuncs::raiden6_1();
    }
}
