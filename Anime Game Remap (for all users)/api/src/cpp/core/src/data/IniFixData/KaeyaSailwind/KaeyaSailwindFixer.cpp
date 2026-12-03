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

#include "AGRemapCore/data/IniFixData/KaeyaSailwind/KaeyaSailwindFixer.h"

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMIClassicFixer.h"


namespace AGRemapCore {


    IniFixBuilder::Factory IniFixBuilderFuncs::kaeyaSailwind4_0() {
        using S = GIMIClassicFixer;
        std::vector<GIMIClassicFixer::RegRef> bodyRem = {"ps-t0"};
        // THE 4.0 FIX for KaeyaSailwind -> Kaeya, verified only against the old script at
        // --version 4.0 --fromVersion 4.0 -- the game cannot be rolled back to play it.
        // THE SPLIT into four: his dress becomes Kaeya's dress AND his extra.
        S::Table t{};
        t.splits = {{"head", {"head"}}, {"body", {"body"}}, {"dress", {"dress", "extra"}}};

        t.removeRegs = {{"body", bodyRem}};
        //   ^ its removal set carries ORFixCompleteRemoval, inside Reflection*Remove.
        t.remapRegs = {{"body", {{"ps-t1", {{"ps-t0"}}, true}, {"ps-t2", {{"ps-t1"}}, true},
                      {"ps-t3", {{"ps-t2"}}, true}}}};
        // ---- what this row does with the 6.1-era defaults ----
        // (no face swap)
        return TemplateFixer::withList(S::fixer(t), S::without({"moveDrawIndexed", "faceSwap"}));
    }
    IniFixBuilder::Factory IniFixBuilderFuncs::kaeyaSailwind5_0() {
        using S = GIMIClassicFixer;
        std::vector<GIMIClassicFixer::RegRef> bodyRem = {"ps-t0"};
        // THE 5.0 FIX, and it is kaeyaSailwind4_0 with ONE change: TexFx renamed its
        // transparency sub-commands at 5.0, T.0/T.1 becoming the Natlan TN.0/TN.1. That
        // rename is the entire difference between the pure-Python rows' ...4_0 and ...5_0
        // value-rename constants, and issuing the wrong one names a sub-command that
        // version of the library does not have -- which shows up as an effect that
        // quietly does nothing.
        //
        // kaeyaSailwind5_0 and kaeyaSailwind4_0 are otherwise character-for-character identical.
        //
        // Originally for KaeyaSailwind -> Kaeya, verified only against the old script at
        // --version 4.0 --fromVersion 4.0 -- the game cannot be rolled back to play it.
        // THE SPLIT into four: his dress becomes Kaeya's dress AND his extra.
        S::Table t{};
        t.splits = {{"head", {"head"}}, {"body", {"body"}}, {"dress", {"dress", "extra"}}};

        t.removeRegs = {{"body", bodyRem}};
        //   ^ its removal set carries ORFixCompleteRemoval, inside Reflection*Remove.
        t.remapRegs = {{"body", {{"ps-t1", {{"ps-t0"}}, true}, {"ps-t2", {{"ps-t1"}}, true},
                      {"ps-t3", {{"ps-t2"}}, true}}}};
        // ---- what this row does with the 6.1-era defaults ----
        // (no face swap)
        return TemplateFixer::withList(S::fixer(t), S::without({"moveDrawIndexed", "faceSwap"}));
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::kaeyaSailwind6_1ToKaeya() {
        using S = GIMIClassicFixer;
        // THE SPLIT, into FOUR target objects. Kaeya's model has an 'extra' -- IndexData gives it
        // 47727 -- that no Kaeya .ini file declares and that KaeyaSailwind has no geometry for, so
        // her DRESS graph is emitted twice, once under each index. The first split in the repo whose
        // target draws more objects than either character's parser lists.
        S::Table t{};
        t.splits = {{"head", {"head"}}, {"body", {"body"}}, {"dress", {"dress", "extra"}}};

        // (kaeyaSailwind6_1's Reflection<Obj>Remove sets are the list's `reflectionKeys` step, on every object -- the
        // pure-Python row left its extra copy out)
        t.removeFixCallPaths = {IniKeywords::TexFxTransparency0};
        // The body shifts DOWN a slot, the exact mirror of kaeya6_1 shifting it up: her ps-t0 normal
        // map is dropped by being overwritten rather than removed (ps-t1 lands on it), so there is
        // no ps-t0 removal. kaeyaSailwind4_0 DID remove it explicitly and 5_0
        // and 6_1 do not -- the later rows rely on the overwrite.
        t.remapRegs = {{"body", {{"ps-t1", {"ps-t0"}}, {"ps-t2", {"ps-t1"}},
                      {"ps-t3", {"ps-t2"}}}}};
        // TexFx alongside NNFix on the body, naming ps-t0 as the diffuse's home now that the shift
        // has put it back there (TN.0). The mirror of kaeya6_1's TN.1.
        t.fixCalls = {{"body", {IniKeywords::NNFixPath, IniKeywords::TexFxTransparency0}}};
        return TemplateFixer::withList(S::fixer(t), S::without({"moveDrawIndexed"}));
    }


    IniFixBuilder::Factory KaeyaSailwindFixer::v6_1ToKaeya() {
        return IniFixBuilderFuncs::kaeyaSailwind6_1ToKaeya();
    }
}
