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

#include "AGRemapCore/data/IniFixData/JinhsiBlossom/JinhsiBlossomList.h"

#include "AGRemapCore/data/IniFixData/TemplateFixer.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupPartEdits.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/ResRegCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/TexEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegNewVals.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/ChannelMapFilter.h"


namespace AGRemapCore {
    WWMIList::Table JinhsiBlossomList::table() {
        WWMIList::Table t;
        t.source = ModTypeId::JinhsiBlossom;
        t.target = ModTypeId::Jinhsi;

        // the same parts as Jinhsi -> JinhsiBlossom, the other way round: the skin's dress onto Jinhsi's skirt slot, her body onto
        // Jinhsi's body slot. Her sheer skirt, which Jinhsi has no part for, is drawn as a second section on Jinhsi's skirt slot
        t.slots = {{"component0", "component0"}, {"component1", "component1"}, {"component2", "component2"}, {"component3", "component4"},
                   {"component4", "component3"}, {"component5", "component5"}, {"component6", "component6"}, {"component7", "component4"}};
        t.sameFile = {"component7"};

        // each character shades through her OWN 512 x 25 colour ramp, and the two differ in the hair rows (pale pink on the skin's,
        // blue on Jinhsi's): every main draw that reads one binds the skin's ramp where Jinhsi's own draw binds hers. Jinhsi's hair map at t0 has
        // no counterpart on the skin and is left to the game
        const std::string T = "Jinhsi";
        t.main = {{"component0", {T, "component0", {"bangsDiffuse", "bangsStrand", "ramp"}}},
                  {"component1", {T, "component1", {"hairDiffuse", "hairStrand", "ramp"}}},
                  {"component2", {T, "component2", {"faceMask", "faceDiffuse", "ramp"}}},
                  {"component3", {T, "component4", {{"dressNormal", "skirtNormal"}, {"dressDiffuse", "skirtDiffuse"}, "ramp"}}},
                  {"component4", {T, "component3", {"bodyNormal", "bodyMask", "bodyDiffuse", "ramp"}}},
                  {"component5", {T, "component5", {"eyeIris", "eyeMask", "eyeDiffuse"}}},
                  {"component6", {T, "component6", {"napeGlow"}}},
                  {"component7", {T, "component4", {{"sheerNormal", "skirtNormal"}, {"sheerDiffuse", "skirtDiffuse"}, "ramp"}}}};
        // Jinhsi's outline pass (other) reads a diffuse (her hair's own outline map), her face's shadow pass (other2) its shadow
        // map and her eyes' highlight pass the mask and the highlight. Jinhsi's bangs' last draw
        // sets no texture, and their eye-highlight pass (other2) reads the shadow map her face's draw left bound: left to the game
        t.other = {{"component1", {{"other", {{"hairDiffuse", "hairOutline"}}}}},
                   {"component2", {{"other", {"faceDiffuse"}}, {"other2", {"faceShadow"}}}},
                   {"component3", {{"other", {{"dressDiffuse", "skirtDiffuse"}}}}},
                   {"component4", {{"other", {"bodyDiffuse"}}}},
                   {"component5", {{"other", {"eyeMask", "eyeHighlight"}}}},
                   {"component7", {{"other", {{"sheerDiffuse", "skirtDiffuse"}}}}}};
        // her sheer skirt is drawn by her own see-through shader (her DrawPasses' `main.gameShader`), which dithers with the
        // game's sheer noise: Jinhsi's skirt has no register for it, so it is bound at hers, her game texture
        t.overlayRoles = {{"component7", {"sheerNoise"}}};
        // the eye mask, the iris and the nape mark's glow are the same textures on both skins
        t.gameLeft = {"eyeMask", "eyeIris", "napeGlow"};
        // Jinhsi's waist pouch, drawn in the overworld only: the skin has none
        t.hiddenMeshes = {"waistPouch"};
        // the influences a vertex Jinhsi's draws read (both write 4) -- no table yet
        t.influences = 4;
        t.targetLabels = {{"component0", "bangs"}, {"component1", "hair"}, {"component2", "face"}, {"component3", "body"}, {"component4", "skirt"},
                          {"component5", "eyes"}, {"component6", "nape mark"}};
        return t;
    }


    // Jinhsi's face shader mixes her colour ramp into the face by the mask's green, which on the skin's mask is the code of a part:
    // the codes from `faceMask.line` up, her brows, lashes and lip line, come out lilac. They become 0, no ramp; her face keeps its own
    WWMIList::Own JinhsiBlossomList::own() {
        using L = WWMIList;
        L::Own own;
        own.fixer = [](L::FixerRun& run) {
            const L::GraphId EDIT(0, "", "texEditFaceMask");
            run.fixGraphs.push_back(EDIT);

            L::FixerHooks hooks;
            hooks.resources = [EDIT, &run](L::Steps& steps) {
                const long long line = run.source->required(&ModType::getMaterialCode, "getMaterialCode", "component2", "faceMask.line", run.from);
                ChannelMapFilter filter;
                filter.data = true;
                for (long long code = 0; code < 256; ++code) {
                    filter.channels[1].table.push_back(static_cast<std::uint8_t>(code < line ? code : 0));
                }
                filter.channels[1].source = 1;
                auto editor = std::make_shared<TexEditor>(std::vector<TexEditor::Filter>{[filter](TextureFile& tex) mutable { filter.transform(tex); }});
                auto* replace = run.keep(std::make_unique<TexReplace<>>(EDIT, editor, TemplateFixer::resEditConfig(), "resourceRemapTexEdit", "FaceMaskUntinted"));

                auto edit = std::make_unique<ResRegCollect<>>(ResRegCollect<>::ByGraph<std::string>{}, tsl::ordered_map<std::string, ResRegCollect<>::ResEdit*>{{"texEdit", replace}});
                for (const auto& [section, kind, reg, role] : run.found<L::LineRegs>("lines")) {
                    if (role == "faceMask") {
                        const L::GraphId list(0, "list" + kind, section);
                        edit->extraSrcRegs[list].push_back(reg);
                        edit->resPredicates[list] = ResRegCollect<>::skipsKeywords();
                    }
                }
                // ...and where the mod's own lines bind a file there, by `ref` or not: a line that puts back what it saved names none
                const auto namesFile = [iniFile = run.iniFile](const std::string& value) { return iniFile->resourcePath(iniFile->resourceNamed(value)).has_value(); };
                GraphGroupEdit<>::IniEdits unref;
                for (const auto& [c, regs] : run.found<L::SourceRegs>("sourceRegs")) {
                    for (const auto& [reg, role] : regs) {
                        if (role == "faceMask" && run.move.at(c).count(reg)) {
                            const L::GraphId own(0, "", c);
                            edit->extraSrcRegs[own].push_back(reg);
                            edit->resPredicates[own] = [namesFile](const std::string&, const std::string& value, const auto&) { return namesFile(value); };
                            unref.edits[{"", c}].push_back(run.keep(std::make_unique<RegPartEdit<>>(run.keep(std::make_unique<RegNewVals<>>(
                                std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>>{{reg, RegNewVals<>::NewVal(RegNewVals<>::OldValProducer(
                                    [namesFile, iniFile = run.iniFile](const std::string& old, const ModType*) { return namesFile(old) ? iniFile->resourceNamed(old) : old; }))}})))));
                        }
                    }
                }
                steps.push_back(run.named("ownMaskLines", std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(unref)})));
                steps.push_back(run.named("texEdits", std::move(edit)));
            };
            return hooks;
        };
        return own;
    }


    IniParseBuilder::Factory JinhsiBlossomList::parser() {
        return WWMIList::parser(table(), own());
    }


    IniFixBuilder::Factory JinhsiBlossomList::fixer() {
        return WWMIList::fixer(table(), own());
    }
}
