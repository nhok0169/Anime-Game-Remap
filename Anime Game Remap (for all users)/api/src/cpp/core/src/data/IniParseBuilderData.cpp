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

#include "AGRemapCore/data/IniParseBuilderData.h"

#include <string>
#include <vector>

#include <optional>

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/model/Version.h"
#include "AGRemapCore/model/assets/Row.h"
#include "AGRemapCore/data/IniFixData/Sanhua/SanhuaList.h"
#include "AGRemapCore/data/IniFixData/SanhuaExorcist/SanhuaExorcistList.h"
#include "AGRemapCore/data/IniFixData/Chisa/ChisaList.h"
#include "AGRemapCore/data/IniFixData/ChisaParfait/ChisaParfaitList.h"
#include "AGRemapCore/data/IniFixData/Lynae/LynaeList.h"
#include "AGRemapCore/data/IniFixData/LynaePeppermint/LynaePeppermintList.h"
#include "AGRemapCore/data/IniFixData/Changli/ChangliList.h"
#include "AGRemapCore/data/IniFixData/Jinhsi/JinhsiList.h"
#include "AGRemapCore/data/IniFixData/JinhsiBlossom/JinhsiBlossomList.h"
#include "AGRemapCore/data/IniFixData/Mornye/MornyeList.h"
#include "AGRemapCore/data/IniFixData/MornyePlush/MornyePlushList.h"
#include "AGRemapCore/data/IniFixData/ChangliNymph/ChangliNymphList.h"


namespace AGRemapCore {
    // Every generator is a stub for now -- see IniParseBuilderFuncs' own warning. They are
    // written out one-per-method rather than collapsed into a single shared stub so that each
    // can be filled in independently, and so the table below reads exactly like the
    // pure-Python original's.

    IniParseBuilder::Factory IniParseBuilderFuncs::giDefault() {
        // THE FALLBACK PARSE ROW, and like its fix-side twin it needs no config: its
        // pure-Python body is (MigotoParser, [], {}) -- a plain GIMI parser with no object
        // awareness -- and IniParseBuilder::defaultFactory already builds exactly that.
        //
        // So this was never a stub either. It is the last line in either table that LOOKS
        // like one, which is the whole reason to say so here.
        return IniParseBuilder::defaultFactory();
    }

    IniParseBuilder::Factory IniParseBuilderFuncs::wwmiStub() {
        // A REAL stub, unlike giDefault above: a plain BaseIniParser knows nothing of a WWMI
        // .ini's shape. The prototype it will be transcribed from is
        // Tools/Misc/Prototypes/sanhuaExorcistFix.py.
        return IniParseBuilder::defaultFactory();
    }

    namespace {
        // The version index sits at position 0 and the mod name at position 1, matching the
        // pure-Python ModAssets' own ["version", "name"] index order.
        std::vector<Row<std::string, IniParseBuilder::Factory>> buildRows() {
            return {
                // ===== 4.0 =====
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Amber)}, IniParseBuilderFuncs::amber4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::AmberCN)}, IniParseBuilderFuncs::amberCN4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Ayaka)}, IniParseBuilderFuncs::ayaka4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::AyakaSpringbloom)}, IniParseBuilderFuncs::ayakaSpringbloom4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Barbara)}, IniParseBuilderFuncs::barbara4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::BarbaraSummertime)}, IniParseBuilderFuncs::barbaraSummertime4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Diluc)}, IniParseBuilderFuncs::diluc4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::DilucFlamme)}, IniParseBuilderFuncs::dilucFlamme4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Fischl)}, IniParseBuilderFuncs::fischl4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::FischlHighness)}, IniParseBuilderFuncs::fischlHighness4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Ganyu)}, IniParseBuilderFuncs::ganyu4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::HuTao)}, IniParseBuilderFuncs::hutao4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Jean)}, IniParseBuilderFuncs::jean4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::JeanCN)}, IniParseBuilderFuncs::jeanCN4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::JeanSea)}, IniParseBuilderFuncs::jeanSea4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Kaeya)}, IniParseBuilderFuncs::kaeya4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::KaeyaSailwind)}, IniParseBuilderFuncs::kaeyaSailwind4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Keqing)}, IniParseBuilderFuncs::keqing4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::KeqingOpulent)}, IniParseBuilderFuncs::keqingOpulent4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Kirara)}, IniParseBuilderFuncs::kirara4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Klee)}, IniParseBuilderFuncs::klee4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::KleeBlossomingStarlight)}, IniParseBuilderFuncs::kleeBlossomingStarlight4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Lisa)}, IniParseBuilderFuncs::lisa4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::LisaStudent)}, IniParseBuilderFuncs::lisaStudent4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Mona)}, IniParseBuilderFuncs::mona4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::MonaCN)}, IniParseBuilderFuncs::monaCN4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Nilou)}, IniParseBuilderFuncs::nilou4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Ningguang)}, IniParseBuilderFuncs::ningguang4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::NingguangOrchid)}, IniParseBuilderFuncs::ningguangOrchid4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Raiden)}, IniParseBuilderFuncs::giDefault()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Rosaria)}, IniParseBuilderFuncs::rosaria4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::RosariaCN)}, IniParseBuilderFuncs::rosariaCN4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Shenhe)}, IniParseBuilderFuncs::shenhe4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Xiangling)}, IniParseBuilderFuncs::xiangling4_0()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Xingqiu)}, IniParseBuilderFuncs::xingqiu4_0()},

                // ===== 4.4 =====
                {{"4.4", ModTypeIdTools::getName(ModTypeId::GanyuTwilight)}, IniParseBuilderFuncs::ganyuTwilight4_4()},
                {{"4.4", ModTypeIdTools::getName(ModTypeId::ShenheFrostFlower)}, IniParseBuilderFuncs::shenheFrostFlower4_4()},
                {{"4.4", ModTypeIdTools::getName(ModTypeId::XingqiuBamboo)}, IniParseBuilderFuncs::xingqiuBamboo4_4()},

                // ===== 4.6 =====
                {{"4.6", ModTypeIdTools::getName(ModTypeId::Arlecchino)}, IniParseBuilderFuncs::giDefault()},

                // ===== 4.8 =====
                {{"4.8", ModTypeIdTools::getName(ModTypeId::KiraraBoots)}, IniParseBuilderFuncs::kiraraBoots4_8()},
                {{"4.8", ModTypeIdTools::getName(ModTypeId::NilouBreeze)}, IniParseBuilderFuncs::nilouBreeze4_8()},

                // ===== 5.3 =====
                {{"5.3", ModTypeIdTools::getName(ModTypeId::CherryHuTao)}, IniParseBuilderFuncs::cherryHutao5_3()},
                {{"5.3", ModTypeIdTools::getName(ModTypeId::XianglingCheer)}, IniParseBuilderFuncs::xianglingCheer5_3()},

                // ===== 5.4 =====
                {{"5.4", ModTypeIdTools::getName(ModTypeId::Arlecchino)}, IniParseBuilderFuncs::arlecchino5_4()},
                {{"5.4", ModTypeIdTools::getName(ModTypeId::LisaStudent)}, IniParseBuilderFuncs::lisaStudent5_4()},

                // ===== 5.5 =====
                {{"5.5", ModTypeIdTools::getName(ModTypeId::Jean)}, IniParseBuilderFuncs::jean5_5()},
                {{"5.5", ModTypeIdTools::getName(ModTypeId::JeanCN)}, IniParseBuilderFuncs::jeanCN5_5()},

                // ===== 5.6 =====
                {{"5.6", ModTypeIdTools::getName(ModTypeId::AyakaSpringbloom)}, IniParseBuilderFuncs::ayakaSpringbloom5_6()},

                // ===== 5.7 =====
                {{"5.7", ModTypeIdTools::getName(ModTypeId::AyakaSpringbloom)}, IniParseBuilderFuncs::ayakaSpringbloom5_7()},
                {{"5.7", ModTypeIdTools::getName(ModTypeId::GanyuTwilight)}, IniParseBuilderFuncs::ganyuTwilight5_7()},
                {{"5.7", ModTypeIdTools::getName(ModTypeId::Kirara)}, IniParseBuilderFuncs::kirara5_7()},
                {{"5.7", ModTypeIdTools::getName(ModTypeId::KiraraBoots)}, IniParseBuilderFuncs::kiraraBoots5_7()},
                {{"5.7", ModTypeIdTools::getName(ModTypeId::LisaStudent)}, IniParseBuilderFuncs::lisaStudent5_7()},
                {{"5.7", ModTypeIdTools::getName(ModTypeId::Nilou)}, IniParseBuilderFuncs::nilou5_7()},

                // ===== 6.1 =====
                {{"6.1", ModTypeIdTools::getName(ModTypeId::Raiden)}, IniParseBuilderFuncs::raiden6_1()},

                // ===== Yelan (2026-09-12) =====
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Yelan)}, IniParseBuilderFuncs::yelan4_0()},

                // ===== YelanTranquil (2026-09-14) =====
                // The first row built by GIMIClassicParser::componentParser rather than GIMIClassicParser::parser: a
                // mod OF a skin that is several components. Her components' hashes are filed under
                // their own mod type names, which is why that parser builds one classifier each.
                {{"5.7", ModTypeIdTools::getName(ModTypeId::YelanTranquil)}, IniParseBuilderFuncs::yelanTranquil5_7()},

                // ===== WuWa: Sanhua and SanhuaExorcist (2026-09-19) =====
                // Each WuWa character is parsed by the list of the direction she is the source of
                // (data/IniFixData/<Name>/<Name>List.cpp): the fixer of that list reads its own parser's
                // variables, so a character's parse row and her fix row are the same list.
                {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua)}, SanhuaList::parser()},
                {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist)}, SanhuaExorcistList::parser()},

                // ===== Chisa and ChisaParfait (2026-09-20) =====
                {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa)}, ChisaList::parser()},
                {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait)}, ChisaParfaitList::parser()},

                // ===== Lynae and LynaePeppermint (2026-10-05) =====
                {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae)}, LynaeList::parser()},
                {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint)}, LynaePeppermintList::parser()},

                // ===== Changli and ChangliNymph (2026-10-20) =====
                // Changli sits at 1.1, her oldest mesh generation, so a mod of any of her three classifies
                // and parses.
                {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli)}, ChangliList::parser()},
                {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph)}, ChangliNymphList::parser()},

                // ===== Miyabi (2026-10-27), the first ZZZ character =====
                // The shared ZZMIList over her table (data/IniFixData/Miyabi/MiyabiList.cpp).
                {{"3.2", ModTypeIdTools::getName(ModTypeId::Miyabi)}, IniParseBuilderFuncs::miyabi3_2()},

                // ===== Jinhsi and JinhsiBlossom (2026-10-27) =====
                // Jinhsi's is JinhsiList's, JinhsiBlossom's JinhsiBlossomList's.
                // JinhsiBlossom sits at 2.1, her oldest mesh generation, so a mod of any of her three
                // classifies and parses.
                {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi)}, JinhsiList::parser()},
                {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom)}, JinhsiBlossomList::parser()},

                // ===== Mornye and MornyePlush (2026-12-23) =====
                {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye)}, MornyeList::parser()},
                {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush)}, MornyePlushList::parser()},

                // ===== Bennett (2026-09-15) =====
                // Two drawn objects, where every character above has three or four, and a
                // Texcoord of stride 12.
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Bennett)}, IniParseBuilderFuncs::bennett4_0()},

                // ===== BennettAdventure (2026-09-15) =====
                // The second row built by GIMIClassicParser::componentParser: a Body of two draw slots, a
                // Bang and an Eye. Her Bang and Eye have no textures of their own and borrow
                // Body slot A's, which is what their parse-row donors say.
                {{"5.7", ModTypeIdTools::getName(ModTypeId::BennettAdventure)}, IniParseBuilderFuncs::bennettAdventure5_7()},

                // ===== Citlali (2026-09-21) =====
                // Two drawn objects on the normal-map layout.
                {{"5.3", ModTypeIdTools::getName(ModTypeId::Citlali)}, IniParseBuilderFuncs::citlali5_3()},

                // ===== Charlotte (2026-09-23) =====
                // Two drawn objects on the normal-map layout. At 4.0, where her downloads are.
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Charlotte)}, IniParseBuilderFuncs::charlotte4_0()},

                // ===== CitlaliWhisperofStars (2026-09-22) =====
                // The third row built by GIMIClassicParser::componentParser, and the reverse of the three
                // Citlali rows. Filed at 6.7, where her assets are -- not at Citlali's own 5.3.
                {{"6.7", ModTypeIdTools::getName(ModTypeId::CitlaliWhisperofStars)},
                 IniParseBuilderFuncs::citlaliWhisperofStars6_7()},

                // ===== CharlotteHurlock (2026-09-24) =====
                // Filed at 6.7, where the skin's assets are.
                {{"6.7", ModTypeIdTools::getName(ModTypeId::CharlotteHurlock)},
                 IniParseBuilderFuncs::charlotteHurlock6_7()},

                // ===== Neuvillette (2026-09-25) =====
                // Three drawn objects off one mesh, head and dress plain, body on the normal-map layout.
                // At 4.0, where his downloads are.
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Neuvillette)}, IniParseBuilderFuncs::neuvillette4_0()},

                // ===== Yaoyao (2026-09-27) =====
                // Two drawn objects off one mesh, both plain. At 4.0, where her downloads are.
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Yaoyao)}, IniParseBuilderFuncs::yaoyao4_0()},

                // ===== NeuvilletteMelusent (2026-09-25) =====
                // The fifth row built by GIMIClassicParser::componentParser, the reverse of the four Neuvillette rows. At 6.3,
                // where the skin's assets are.
                {{"6.3", ModTypeIdTools::getName(ModTypeId::NeuvilletteMelusent)},
                 IniParseBuilderFuncs::neuvilletteMelusent6_3()},

                // ===== YaoyaoBamboo (2026-09-27) =====
                // The sixth row built by GIMIClassicParser::componentParser, the reverse of the three Yaoyao rows. At 6.3,
                // where the skin's assets are.
                {{"6.3", ModTypeIdTools::getName(ModTypeId::YaoyaoBamboo)},
                 IniParseBuilderFuncs::yaoyaoBamboo6_3()},

                // ===== Lumine (2026-09-29) =====
                // Three drawn objects off one mesh, all plain. At 4.0, where her downloads are.
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Lumine)}, IniParseBuilderFuncs::lumine4_0()},

                // ===== Aether (2026-10-24) =====
                // Two drawn objects off one mesh, both plain. At 4.0, where his downloads are.
                {{"4.0", ModTypeIdTools::getName(ModTypeId::Aether)}, IniParseBuilderFuncs::aether4_0()},

                // ===== LumineHeaven (2026-09-29) =====
                // The seventh row built by GIMIClassicParser::componentParser, the reverse of the three Lumine rows. At 6.3,
                // where the skin's assets are.
                {{"6.3", ModTypeIdTools::getName(ModTypeId::LumineHeaven)},
                 IniParseBuilderFuncs::lumineHeaven6_3()},

                // ===== AetherHeaven (2026-10-24) =====
                // Built by GIMIClassicParser::componentParser, the reverse of the three Aether rows. At 6.3, where the skin's
                // assets are.
                {{"6.3", ModTypeIdTools::getName(ModTypeId::AetherHeaven)},
                 IniParseBuilderFuncs::aetherHeaven6_3()},
            };
        }
    }

    const std::shared_ptr<const IniParseBuilder::ArgsRepo>& IniParseBuilderData::repo() {
        // Function-local static: built once, on first use, thread-safely -- and crucially after
        // ModTypeIdTools' own registry is ready, which the row keys depend on.
        static const std::shared_ptr<const IniParseBuilder::ArgsRepo> table =
            std::make_shared<const IniParseBuilder::ArgsRepo>(
                /*totalIndices*/ 2, /*versionIndexPos*/ 0,
                [](const std::string& raw) { return Version::parse(raw); },
                buildRows());

        return table;
    }
}
