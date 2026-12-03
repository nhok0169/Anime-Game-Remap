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

#include "AGRemapCore/data/IniFixData/Keqing/KeqingFixer.h"

#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMIClassicFixer.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"


namespace AGRemapCore {
    namespace {
        // Fully opaque. The pure-Python row spells this out twice -- once for the dress diffuse and
        // once for the head diffuse -- as two classmethods with identical bodies.
        const int Opaque = 255;


        /**
         * Why the diffuse is forced opaque on the way over: Keqing's own head and dress diffuses
         * carry an alpha channel her shader reads as a mask. KeqingOpulent's does not, so a
         * partially transparent texel that was a masked-out region on Keqing becomes a see-through
         * hole on the skin.
         */
        void makeOpaque(TextureFile& texFile) {
            TexEditor::setTransparency(texFile, Opaque);
        }
    }


    IniFixBuilder::Factory IniFixBuilderFuncs::keqing4_0() {
        using S = GIMIClassicFixer;
        // THE 4.0 FIX for Keqing -> KeqingOpulent. Kept for the historical record: the game cannot be
        // rolled back, so an A/B against the old script at --version 4.0 --fromVersion 4.0 is
        // the whole of its verification.
        // THE MERGE: her dress and her head both land on KeqingOpulent's head.
        //
        // The BODY is the doubled one here, not the head: keqing4_0's map is
        // {"head": ["dress", "head"]}, so the body is the object it omits, and an omitted
        // object goes into every generated file. See fischl4_0.
        S::Table t{};
        t.splits = {{"dress", {"head"}}, {"head", {"head"}}, {"body", {"body", "body"}}};

        t.copyPreamble = IniComments::GIMIObjMergerPreamble;
        // BOTH sources' diffuses are made opaque, each on its own ps-t0 -- the pure-Python row
        // names them separately (OpaqueDressDiffuse and OpaqueHeadDiffuse) precisely because a
        // merge has two sources landing on one target, so the edit is keyed by srcObj.
        t.texEdits.push_back({"head", "ps-t0", "OpaqueDressDiffuse", &makeOpaque, true, "dress"});
        t.texEdits.push_back({"head", "ps-t0", "OpaqueHeadDiffuse", &makeOpaque, true, "head"});
        // ... and the same edits on a recolour of those textures (`hash = <her texture>` / `this = ...`)
        t.texEdits.push_back({"tex_dress_diffuse", IniKeywords::This, "OpaqueDressDiffuse", &makeOpaque, true});
        t.texEdits.push_back({"tex_head_diffuse", IniKeywords::This, "OpaqueHeadDiffuse", &makeOpaque, true});
        // Nothing in this row's pure-Python body removes the mod's own ORFix/NNFix calls, and
        // nothing re-issues them, so both halves of that machinery stay off. Leaving the removal
        // on would delete the modder's call with nothing putting it back.
        // (the mod's own fix calls are kept)
        // ...and the default NNFix re-issue. An objFixCalls entry REPLACES the default
        // for its target, including with an empty list, and it is keyed by TARGET -- a
        // split's second copy is its own target and needs its own entry.
        t.fixCalls = {{"head", std::vector<std::string>{}},
                     {"body", std::vector<std::string>{}}};
        // ---- the three 6.1-era defaults this row predates ----
        //
        // The face register swap corrects something GI 6.x did to the shader; at 4.0 the diffuse
        // still belongs on TemplateFixer::faceLightMapReg (ps-t0), where a 6.x face binds its light map.
        // (no face swap)
        return TemplateFixer::withList(S::fixer(t), S::without({"removeFixCalls", "moveDrawIndexed", "faceSwap"}));
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::keqing6_1() {
        using S = GIMIClassicFixer;
        // Remapped onto KeqingOpulent -- and this is the direction that MERGES, the exact mirror of
        // keqingOpulent6_1's split.
        //
        // Keqing draws head, body and dress. KeqingOpulent draws head and body only: her Lantern
        // Rite outfit is one mesh, and there is no third object for Keqing's dress to land on. So
        // the dress and the head both become the target's head, which is a merge -- and a merge is
        // the one thing here that produces MORE THAN ONE .ini file, since two sources cannot share
        // one section name.
        // ORDER IS LOAD-BEARING, and this is the one line to get right. The first claimant of a
        // target keeps the mod's OWN .ini file and later ones go to generated copies, so listing
        // 'dress' first is what puts the dress in the file a reader opens and the head in
        // <name>RemapFix1.ini -- which is the way round the pure-Python row has it
        // ({"head": ["dress", "head"]}, its list read left to right).
        //
        // 'body' maps to itself and is listed anyway: objSplits is all-or-nothing, and an object
        // left out of it is dropped from the remap entirely. It claims only the first group, so the
        // generated copy carries no body at all -- exactly as the old script's own output does.
        S::Table t{};
        t.splits = {{"dress", {"head"}}, {"head", {"head"}}, {"body", {"body"}}};

        // moveDrawIndexed stays false: the pure-Python row carries none of the Ib* entries that
        // switch it on.
        t.copyPreamble = IniComments::GIMIObjMergerPreamble;
        // ONE edit, not the pure-Python row's two. It names the TARGET's object, and after the
        // merge both of the source's graphs are sitting under the target's 'head' -- so an entry
        // per source object is not expressible, and would not buy anything if it were: the two
        // classmethods it would name have byte-identical bodies.
        //
        // The collectors are built per group, so this fires once in the mod's own file (over the
        // graph that arrived as the dress) and once in the generated copy (over the head).
        t.texEdits.push_back({"head", "ps-t0", "OpaqueDiffuse", &makeOpaque});
        // ... and the same edits on a recolour of those textures (`hash = <her texture>` / `this = ...`)
        t.texEdits.push_back({"tex_head_diffuse", IniKeywords::This, "OpaqueDiffuse", &makeOpaque});
        return TemplateFixer::withList(S::fixer(t), S::without({"moveDrawIndexed"}));
    }


    IniFixBuilder::Factory KeqingFixer::v6_1() {
        return IniFixBuilderFuncs::keqing6_1();
    }
}
