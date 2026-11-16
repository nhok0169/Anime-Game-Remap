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

#include "AGRemapCore/data/IniFixData/AyakaSpringbloom/AyakaSpringbloomFixer.h"

#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"
#include "AGRemapCore/data/IniFixData/RegValChecks.h"
#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/ColourReplaceFilter.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/TransparencyAdjustFilter.h"
#include "AGRemapCore/constants/Colours.h"
#include "AGRemapCore/model/textures/Colour.h"
#include "AGRemapCore/model/textures/ColourRange.h"


namespace AGRemapCore {

    namespace {
        // The green a lightmap uses to mark an ordinary, non-emissive surface.

        // 1, not 0 -- see XianglingFixer's note.
        const int NearlyTransparent = 1;

        // Fully opaque, as an ADJUSTMENT (clamped) rather than a set, which is what
        // TransparencyAdjustFilter takes.
        const int Opaque = 255;


        // The band the green lightmap occupies, Colours.LightMapGreenMin..Max in the pure-Python
        // table. Alpha spans the whole range here, unlike CherryHuTao's emissive bands.
        ColourOrRangeSet greenBand() {
            return ColourOrRangeSet{ColourRanges::LightMapGreen};
        }


        /**
         * Ayaka's head shade lightmap, in two passes.
         *
         * The skin marks its shaded areas with a green that Ayaka's own shader reads differently, so
         * the fully-opaque band is flattened to a near-zero alpha first and the partly-transparent
         * remainder (including a black band) is then pulled back to the ordinary lightmap green.
         * Both passes come straight from the pure-Python row; the bands are hers, not derived.
         */
        void editHeadShadeLightMap(TextureFile& texFile) {
            ColourReplaceFilter opaqueBand(
                Colour(0, 128, 0, 1),
                ColourOrRangeSet{ColourRange(Colour(0, 125, 0, 255), Colour(50, 160, 50, 255))});
            opaqueBand.transform(texFile);

            ColourReplaceFilter partialBands(
                Colours::LightMapGreen,
                ColourOrRangeSet{ColourRange(Colour(0, 125, 0, 100), Colour(50, 160, 50, 254)),
                                 ColourRange(Colour(0, 0, 0, 100), Colour(0, 0, 0, 200))});
            partialBands.transform(texFile);
        }


        void makeBodyDiffuseTransparent(TextureFile& texFile) {
            TexEditor::setTransparency(texFile, NearlyTransparent);
        }


        void makeGreenOpaque(TextureFile& texFile) {
            TransparencyAdjustFilter filter(Opaque, greenBand());
            filter.transform(texFile);
        }


        std::vector<GIMISteps::RegRef> reflectionKeys(const std::string& obj) {
            return {"ResourceRef" + obj + "Diffuse", "ResourceRef" + obj + "LightMap", "$CharacterIB"};
        }
    }


    IniFixBuilder::Factory IniFixBuilderFuncs::ayakaSpringbloom5_7() {
        using S = GIMISteps;
        std::vector<GIMISteps::RegRef> headRem = reflectionKeys("Head");
        headRem.push_back({"ps-t3"});
        std::vector<GIMISteps::RegRef> dressRem = reflectionKeys("Dress");
        dressRem.push_back({"ps-t3"});
        // THE 5.7 FIX for AyakaSpringbloom -> Ayaka, verified only against the old script at
        // --version 5.7 --fromVersion 5.7 -- the game cannot be rolled back to play it.
        // THE HEAD/BODY SWAP again, and the same inversion care as ayakaSpringbloom5_6: target
        // head is fed by source body TWICE, so source body has three targets.
        const S::Splits objs = {{"body", {"head", "head", "body"}}, {"head", {"body"}},
                                 {"dress", {"dress", "dress"}}};

        return S::fixer([=](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::split(run, objs),
                S::blendRemap(run),
                S::firstIndex(run, objs),
                // NO ps-t0 REMOVAL and no shift, unlike 5.6.
                S::removeRegs(run, {{"head", headRem}, {"body", reflectionKeys("Body")},
                                   {"dress", dressRem}}),
                S::removeFixCalls(run, objs),
                S::rename(run, {}),                         // the split renamed the drawn objects
                S::moveDrawIndexed(run, objs),
                S::fixCalls(run, objs, {{"head", {IniKeywords::ORFixPath}},
                                       {"body", {IniKeywords::ORFixPath}},
                                       {"dress", std::vector<std::string>{}}}),
                S::remapHashes(run, objs),
                S::newVals(run, {{"head", {{"ib", "null"}}}}),
                S::carryToggles(run)
                // ---- the 6.1-era defaults ----
                // (no face swap)
            };
        }, {"face"}, IniComments::GIMIObjMergerPreamble);
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::ayakaSpringbloom5_6() {
        using S = GIMISteps;
        std::vector<GIMISteps::RegRef> headRem = reflectionKeys("Head");
        headRem.push_back({"ps-t0"});
        headRem.push_back({"ps-t3"});
        std::vector<GIMISteps::RegRef> bodyRem = reflectionKeys("Body");
        bodyRem.push_back({"ps-t0"});
        std::vector<GIMISteps::RegRef> dressRem = reflectionKeys("Dress");
        dressRem.push_back({"ps-t3"});
        // THE 5.6 FIX for AyakaSpringbloom -> Ayaka, verified only against the old script at
        // --version 5.6 --fromVersion 5.6 -- the game cannot be rolled back to play it.
        // THE MERGE, and it is the one that SWAPS head and body: AyakaSpringbloom's body feeds
        // Ayaka's head, her head and body both feed the body. Read TARGET <- sources.
        // Its map is {"head": ["body", "body"], "body": ["head", "body"], "dress": ["dress",
        // "dress"]} -- TARGET <- sources. Target head is fed by source body TWICE, so inverting to
        // this source-keyed form gives source body three targets, not two. Dropping the repeat is
        // what leaves the head's RemapFix out of the merge's second file.
        const S::Splits objs = {{"body", {"head", "head", "body"}}, {"head", {"body"}},
                                 {"dress", {"dress", "dress"}}};

        return S::fixer([=](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::split(run, objs),
                S::blendRemap(run),
                S::firstIndex(run, objs),
                S::removeRegs(run, {{"head", headRem}, {"body", bodyRem}, {"dress", dressRem}}),
                S::removeFixCalls(run, objs, true, {IniKeywords::TexFxTransparency0}),
                S::remapRegs(run, {{"head", {{"ps-t1", {{"ps-t0"}}, true}, {"ps-t2", {{"ps-t1"}}, true}}},
                                  {"body", {{"ps-t1", {{"ps-t0"}}, true}, {"ps-t2", {{"ps-t1"}}, true},
                                            {"ps-t3", {{"ps-t2"}}, true}}}}),
                S::rename(run, {}),                         // the split renamed the drawn objects
                S::fixCalls(run, objs, {{"head", {IniKeywords::TexFxTransparency0}},
                                       {"body", {IniKeywords::TexFxTransparency0}},
                                       {"dress", std::vector<std::string>{}}}),
                S::remapHashes(run, objs),
                S::carryToggles(run)
                // ---- the 6.1-era defaults, and 5.x's own draw-call move ----
                // (no face swap)
            };
        }, {"face"}, IniComments::GIMIObjMergerPreamble);
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::ayakaSpringbloom4_0() {
        using S = GIMISteps;
        std::vector<GIMISteps::RegRef> headRem = reflectionKeys("Head");
        headRem.push_back({"ps-t0"});
        headRem.push_back({"ps-t3"});
        std::vector<GIMISteps::RegRef> bodyRem = reflectionKeys("Body");
        bodyRem.push_back({"ps-t0"});
        bodyRem.push_back({"ResourceRefBodyDiffuse"});
        std::vector<GIMISteps::RegRef> dressRem = reflectionKeys("Dress");
        dressRem.push_back({"ps-t3"});
        dressRem.push_back({"ResourceRefDressDiffuse"});
        // THE 4.0 FIX for AyakaSpringbloom -> Ayaka, verified only against the old script at
        // --version 4.0 --fromVersion 4.0 -- the game cannot be rolled back to play it.
        const S::Splits objs = S::oneToOne({"head", "body", "dress"});

        return S::fixer([=](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::blendRemap(run),
                S::firstIndex(run, objs),
                S::removeRegs(run, {{"head", headRem}, {"body", bodyRem}, {"dress", dressRem}}),
                //   ^ its removal set carries ORFixCompleteRemoval, inside Reflection*Remove.
                S::removeFixCalls(run, objs),
                // Head and body shift up into the gap ps-t0 left. The DRESS does not -- its row has no
                // RegRemap entry at all, which is easy to add by symmetry and wrong.
                S::remapRegs(run, {{"head", {{"ps-t1", {{"ps-t0"}}, true}, {"ps-t2", {{"ps-t1"}}, true}}},
                                  {"body", {{"ps-t1", {{"ps-t0"}}, true}, {"ps-t2", {{"ps-t1"}}, true},
                                            {"ps-t3", {{"ps-t2"}}, true}}}}),
                S::rename(run, S::targetsOf(objs)),
                S::fixCalls(run, objs),
                S::remapHashes(run, objs),
                S::carryToggles(run)
                // ---- what this row does with the 6.1-era defaults ----
                // (no face swap)
            };
        }, {"face"});
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::ayakaSpringbloom6_1() {
        using S = GIMISteps;
        // ---- what each target stops binding ----
        std::vector<GIMISteps::RegRef> headRemovals = reflectionKeys("Head");
        headRemovals.push_back("ps-t3");
        std::vector<GIMISteps::RegRef> dressRemovals = reflectionKeys("Dress");
        dressRemovals.push_back("ps-t3");
        // ---- six texture edits, every one of them CONDITIONAL ----
        //
        // Each comes in a pair -- one for the register layout the mod is in, one "Alt" for the other
        // -- and the check on the register's VALUE is what picks between them. That is the
        // already-hand-fixed case RegValChecks exists for: a mod whose author swapped these
        // registers themselves has its shade lightmap a slot away from where this row expects it,
        // and editing whatever happens to be sitting there instead would wreck it.
        //
        // TRANSCRIBED AS WRITTEN, including the two that look wrong: "BodyTransparentDiffuse" and
        // "BodyAltTransparentDiffuse" are gated on isLightMap, not isDiffuse. That is what the
        // pure-Python row says, and porting it faithfully is the rule -- if it is a mistake it is
        // one this fix has always had, and the A/B against the old script is what would show it.
        // EVERY ONE IS PINNED TO ITS SOURCE OBJECT, and on this character that is the difference
        // between working and not.
        //
        // The edit NAMES come from the pure-Python PARSER row, where they are declared against the
        // object they belong to BEFORE any merge: "HeadShadeLightMap" is the skin's head. But
        // TexEdit::obj is the TARGET object, and this merge SWAPS the two -- Ayaka's head is drawn
        // from the skin's body. Keyed by target alone, every edit here lands on the wrong texture:
        // the head's shade lightmap edit was applied to the BODY's shadow map, and the neck (which
        // is what that lightmap shades) rendered pale and flat in game.
        //
        // So obj says where the copy ENDS UP and srcObj says whose texture it IS. The skin's head
        // goes to Ayaka's body; its body goes to her head and her body, which is why the
        // body-sourced edits need an entry for each.
        const std::string Head = "head";
        const std::string Body = "body";
        // Remapped onto Ayaka -- a MERGE, and the only one in this batch. Two of the skin's objects
        // land on one of Ayaka's, so the targets collide and the fix writes TWO .ini files which the
        // importer overlaps. See GIMISteps and CreatingRemaps' "The merge".
        // ---- the transpose, and it SWAPS head and body ----
        //
        // The pure-Python row is written {target: [sources]}:
        //
        //     {"head": ["body", "body"], "body": ["head", "body"], "dress": ["dress", "dress"]}
        //
        // read as "Ayaka's head is drawn from the skin's body in BOTH groups; her body from the
        // skin's head in group 0 and from its body in group 1; her dress from the skin's dress in
        // both". objSplits is the same fact the other way round, {source: [targets]}.
        //
        // ORDER IS CLAIM ORDER for a shared target, so 'head' is listed before 'body': it is what
        // puts the skin's head into Ayaka's BODY in the file a reader opens, and the body-sourced
        // copy in RemapFix1. Backwards still works and just hides the main object in a generated
        // file -- see CreatingRemaps.
        const S::Splits objs = {{"head", {"body"}},
                                 {"body", {"head", "head", "body"}},
                                 {"dress", {"dress", "dress"}}};

        return S::fixer([=](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::split(run, objs),
                S::blendRemap(run),
                S::texEdit(run, objs, // the skin's HEAD -> Ayaka's body
                                      {Body, "ps-t2", "HeadShadeLightMap", &editHeadShadeLightMap, true, Head, "", &RegValChecks::isShadow}),
                S::texEdit(run, objs, {Body, "ps-t1", "HeadAltShadeLightMap", &editHeadShadeLightMap, true, Head, "", &RegValChecks::isShadow}),
                S::texEdit(run, objs, // the skin's BODY -> Ayaka's head AND her body
                                      {Head, "ps-t1", "BodyTransparentDiffuse", &makeBodyDiffuseTransparent, true, Body, "", &RegValChecks::isLightMap}),
                S::texEdit(run, objs, {Body, "ps-t1", "BodyTransparentDiffuse", &makeBodyDiffuseTransparent, true, Body, "", &RegValChecks::isLightMap}),
                S::texEdit(run, objs, {Head, "ps-t0", "BodyAltTransparentDiffuse", &makeBodyDiffuseTransparent, true, Body, "", &RegValChecks::isLightMap}),
                S::texEdit(run, objs, {Body, "ps-t0", "BodyAltTransparentDiffuse", &makeBodyDiffuseTransparent, true, Body, "", &RegValChecks::isLightMap}),
                S::texEdit(run, objs, {Head, "ps-t2", "BodyOpaqueGreenLightMap", &makeGreenOpaque, true, Body, "", &RegValChecks::isShadow}),
                S::texEdit(run, objs, {Body, "ps-t2", "BodyOpaqueGreenLightMap", &makeGreenOpaque, true, Body, "", &RegValChecks::isShadow}),
                S::texEdit(run, objs, {Head, "ps-t1", "BodyAltOpaqueGreenLightMap", &makeGreenOpaque, true, Body, "", &RegValChecks::isShadow}),
                S::texEdit(run, objs, {Body, "ps-t1", "BodyAltOpaqueGreenLightMap", &makeGreenOpaque, true, Body, "", &RegValChecks::isShadow}),
                S::firstIndex(run, objs),
                S::removeRegs(run, {{"head", headRemovals},
                                   {"body", reflectionKeys("Body")},
                                   {"dress", dressRemovals}}),
                S::removeFixCalls(run, objs),
                S::rename(run, {}),                         // the split renamed the drawn objects
                // The row's IbRemapData / IbDrawIndexedRename / IbTempToDrawIndexed plus its per-file
                // drawindexed removal (iniPostModelRegEditFilters, one entry per .ini file) are together
                // what this flag does.
                S::moveDrawIndexed(run, objs),
                // ---- which external library each object re-issues ----
                //
                // ORFix for the head and body, NNFix for the dress -- the dress's is the default, named here
                // only so all three read together.
                S::fixCalls(run, objs, {{"head", {IniKeywords::ORFixPath}},
                                       {"body", {IniKeywords::ORFixPath}},
                                       {"dress", {IniKeywords::NNFixPath}}}),
                S::remapHashes(run, objs),
                // Ayaka's head index would otherwise draw the skin's head mesh a second time, on top of the
                // copy her body draw call already puts there.
                S::newVals(run, {{"head", {{IniKeywords::Ib, "null"}}}}),
                S::faceSwap(run),
                S::carryToggles(run)
            };
        }, {"face"}, IniComments::GIMIObjMergerPreamble);
    }


    IniFixBuilder::Factory AyakaSpringbloomFixer::v6_1() {
        return IniFixBuilderFuncs::ayakaSpringbloom6_1();
    }
}
