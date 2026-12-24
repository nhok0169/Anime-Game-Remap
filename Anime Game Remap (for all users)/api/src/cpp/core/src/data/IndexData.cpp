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

#include "AGRemapCore/data/IndexData.h"

#include "AGRemapCore/constants/ModTypeId.h"

// See IndexData.h's class-level note: mechanically generated from the real, live
// pure-Python IndexData dict, verified row-for-row identical before being committed --
// not hand-transcribed. Grouped/commented by version, then mod name, then component,
// mirroring the pre-migration Python dict's own visual structure. Future index updates
// edit the literal below directly.

namespace AGRemapCore {
namespace Data {

const std::vector<std::pair<std::vector<std::string>, std::string>>& getIndexDataRows() {
    static const std::vector<std::pair<std::vector<std::string>, std::string>> rows = {
        // ===== version 4.0 =====
        // Amber
        {{"4.0", "Amber", "", "head"}, "0"},
        {{"4.0", "Amber", "", "body"}, "5670"},
        // AmberCN
        {{"4.0", "AmberCN", "", "head"}, "0"},
        {{"4.0", "AmberCN", "", "body"}, "5670"},
        // Ayaka
        {{"4.0", "Ayaka", "", "head"}, "0"},
        {{"4.0", "Ayaka", "", "body"}, "11565"},
        {{"4.0", "Ayaka", "", "dress"}, "58209"},
        // AyakaSpringBloom
        {{"4.0", "AyakaSpringBloom", "", "head"}, "0"},
        {{"4.0", "AyakaSpringBloom", "", "body"}, "56223"},
        {{"4.0", "AyakaSpringBloom", "", "dress"}, "69603"},
        // Barbara
        {{"4.0", "Barbara", "", "head"}, "0"},
        {{"4.0", "Barbara", "", "body"}, "12015"},
        {{"4.0", "Barbara", "", "dress"}, "46248"},
        // BarbaraSummertime
        {{"4.0", "BarbaraSummertime", "", "head"}, "0"},
        {{"4.0", "BarbaraSummertime", "", "body"}, "11943"},
        {{"4.0", "BarbaraSummertime", "", "dress"}, "45333"},
        // Diluc
        {{"4.0", "Diluc", "", "head"}, "0"},
        {{"4.0", "Diluc", "", "body"}, "10896"},
        // DilucFlamme
        {{"4.0", "DilucFlamme", "", "head"}, "0"},
        {{"4.0", "DilucFlamme", "", "body"}, "38061"},
        {{"4.0", "DilucFlamme", "", "dress"}, "56010"},
        // Fischl
        {{"4.0", "Fischl", "", "head"}, "0"},
        {{"4.0", "Fischl", "", "body"}, "11535"},
        {{"4.0", "Fischl", "", "dress"}, "42471"},
        // FischlHighness
        {{"4.0", "FischlHighness", "", "head"}, "0"},
        {{"4.0", "FischlHighness", "", "body"}, "23091"},
        // Ganyu
        {{"4.0", "Ganyu", "", "head"}, "0"},
        {{"4.0", "Ganyu", "", "body"}, "12822"},
        {{"4.0", "Ganyu", "", "dress"}, "47160"},
        // HuTao
        {{"4.0", "HuTao", "", "head"}, "0"},
        {{"4.0", "HuTao", "", "body"}, "16509"},
        // Jean
        {{"4.0", "Jean", "", "head"}, "0"},
        {{"4.0", "Jean", "", "body"}, "7779"},
        // JeanCN
        {{"4.0", "JeanCN", "", "head"}, "0"},
        {{"4.0", "JeanCN", "", "body"}, "7779"},
        // JeanSea
        {{"4.0", "JeanSea", "", "head"}, "0"},
        {{"4.0", "JeanSea", "", "body"}, "7662"},
        {{"4.0", "JeanSea", "", "dress"}, "52542"},
        // Kaeya
        {{"4.0", "Kaeya", "", "head"}, "0"},
        {{"4.0", "Kaeya", "", "body"}, "7596"},
        {{"4.0", "Kaeya", "", "dress"}, "47349"},
        {{"4.0", "Kaeya", "", "extra"}, "47727"},
        // KaeyaSailwind
        {{"4.0", "KaeyaSailwind", "", "head"}, "0"},
        {{"4.0", "KaeyaSailwind", "", "body"}, "23109"},
        {{"4.0", "KaeyaSailwind", "", "dress"}, "76839"},
        // Keqing
        {{"4.0", "Keqing", "", "head"}, "0"},
        {{"4.0", "Keqing", "", "body"}, "10824"},
        {{"4.0", "Keqing", "", "dress"}, "48216"},
        // KeqingOpulent
        {{"4.0", "KeqingOpulent", "", "head"}, "0"},
        {{"4.0", "KeqingOpulent", "", "body"}, "19623"},
        // Kirara
        {{"4.0", "Kirara", "", "head"}, "0"},
        {{"4.0", "Kirara", "", "body"}, "37128"},
        {{"4.0", "Kirara", "", "dress"}, "75234"},
        // Klee
        {{"4.0", "Klee", "", "head"}, "0"},
        {{"4.0", "Klee", "", "body"}, "8436"},
        // KleeBlossomingStarlight
        {{"4.0", "KleeBlossomingStarlight", "", "head"}, "0"},
        {{"4.0", "KleeBlossomingStarlight", "", "body"}, "32553"},
        {{"4.0", "KleeBlossomingStarlight", "", "dress"}, "82101"},
        // Lisa
        {{"4.0", "Lisa", "", "head"}, "0"},
        {{"4.0", "Lisa", "", "body"}, "16815"},
        {{"4.0", "Lisa", "", "dress"}, "45873"},
        // LisaStudent
        {{"4.0", "LisaStudent", "", "head"}, "0"},
        {{"4.0", "LisaStudent", "", "body"}, "29730"},
        // Mona
        {{"4.0", "Mona", "", "head"}, "0"},
        {{"4.0", "Mona", "", "body"}, "17688"},
        // MonaCN
        {{"4.0", "MonaCN", "", "head"}, "0"},
        {{"4.0", "MonaCN", "", "body"}, "17688"},
        // Nilou
        {{"4.0", "Nilou", "", "head"}, "0"},
        {{"4.0", "Nilou", "", "body"}, "44844"},
        {{"4.0", "Nilou", "", "dress"}, "64080"},
        // Ningguang
        {{"4.0", "Ningguang", "", "head"}, "0"},
        {{"4.0", "Ningguang", "", "body"}, "12384"},
        {{"4.0", "Ningguang", "", "dress"}, "47157"},
        // NingguangOrchid
        {{"4.0", "NingguangOrchid", "", "head"}, "0"},
        {{"4.0", "NingguangOrchid", "", "body"}, "43539"},
        {{"4.0", "NingguangOrchid", "", "dress"}, "56124"},
        // Raiden
        {{"4.0", "Raiden", "", "head"}, "0"},
        {{"4.0", "Raiden", "", "body"}, "17769"},
        {{"4.0", "Raiden", "", "dress"}, "52473"},
        // Rosaria
        {{"4.0", "Rosaria", "", "head"}, "0"},
        {{"4.0", "Rosaria", "", "body"}, "11139"},
        {{"4.0", "Rosaria", "", "dress"}, "44088"},
        {{"4.0", "Rosaria", "", "extra"}, "45990"},
        // RosariaCN
        {{"4.0", "RosariaCN", "", "head"}, "0"},
        {{"4.0", "RosariaCN", "", "body"}, "11025"},
        {{"4.0", "RosariaCN", "", "dress"}, "46539"},
        {{"4.0", "RosariaCN", "", "extra"}, "48441"},
        // Shenhe
        {{"4.0", "Shenhe", "", "head"}, "0"},
        {{"4.0", "Shenhe", "", "body"}, "14385"},
        {{"4.0", "Shenhe", "", "dress"}, "48753"},
        // Xiangling
        {{"4.0", "Xiangling", "", "head"}, "0"},
        {{"4.0", "Xiangling", "", "body"}, "11964"},
        {{"4.0", "Xiangling", "", "dress"}, "48120"},
        // Xingqiu
        {{"4.0", "Xingqiu", "", "head"}, "0"},
        {{"4.0", "Xingqiu", "", "body"}, "6132"},

        // ===== version 4.4 =====
        // ShenheFrostFlower
        {{"4.4", "ShenheFrostFlower", "", "head"}, "0"},
        {{"4.4", "ShenheFrostFlower", "", "body"}, "31326"},
        {{"4.4", "ShenheFrostFlower", "", "dress"}, "66588"},
        {{"4.4", "ShenheFrostFlower", "", "extra"}, "70068"},
        // GanyuTwilight
        {{"4.4", "GanyuTwilight", "", "head"}, "0"},
        {{"4.4", "GanyuTwilight", "", "body"}, "50817"},
        {{"4.4", "GanyuTwilight", "", "dress"}, "74235"},
        // XingqiuBamboo
        {{"4.4", "XingqiuBamboo", "", "head"}, "0"},
        {{"4.4", "XingqiuBamboo", "", "body"}, "32508"},
        {{"4.4", "XingqiuBamboo", "", "dress"}, "62103"},

        // ===== version 4.6 =====
        // Arlecchino
        {{"4.6", "Arlecchino", "", "head"}, "0"},
        {{"4.6", "Arlecchino", "", "body"}, "40179"},
        {{"4.6", "Arlecchino", "", "dress"}, "74412"},
        // ArlecchinoBoss
        {{"4.6", "ArlecchinoBoss", "", "head"}, "0"},
        {{"4.6", "ArlecchinoBoss", "", "body"}, "40179"},
        {{"4.6", "ArlecchinoBoss", "", "dress"}, "74412"},

        // ===== version 4.8 =====
        // NilouBreeze
        {{"4.8", "NilouBreeze", "", "head"}, "0"},
        {{"4.8", "NilouBreeze", "", "body"}, "44538"},
        {{"4.8", "NilouBreeze", "", "dress"}, "73644"},
        // KiraraBoots
        {{"4.8", "KiraraBoots", "", "head"}, "0"},
        {{"4.8", "KiraraBoots", "", "body"}, "36804"},
        {{"4.8", "KiraraBoots", "", "dress"}, "80295"},

        // ===== Yelan (2026-09-12) =====
        // Yelan's four objects, unchanged through every hash update in the assets repo's history.
        //
        // NO rows for YelanTranquil's components, ON PURPOSE. Their draw slots' indices (Body A 0 /
        // B 53631 / C 67374, Bang A 0, Eye A 0) live in the fixer's config
        // (GIMIClassicFixer::SplitComponent::index) instead, because of how the REVERSE
        // lookup resolves: ModMappedAssets::getKey buckets every row holding a value by version,
        // takes the newest bucket at or below the version asked, and searches only inside it. A
        // "0" filed at 5.7 would make the 5.7 bucket THE bucket for "0", and every classic
        // character's head -- index 0, filed at 4.0 -- would then reverse-resolve to a slot named
        // "A" and fall out of its parser as an unclassified section. Measured on the identity
        // mod's own head before the rows were pulled.
        {{"4.0", "Yelan", "", "head"}, "0"},
        {{"4.0", "Yelan", "", "body"}, "20913"},
        {{"4.0", "Yelan", "", "dress"}, "51759"},
        {{"4.0", "Yelan", "", "extra"}, "54042"},

        // ===== Bennett (2026-09-14) =====
        // Bennett's two objects, unchanged through every hash update in the assets repo's history.
        //
        // NO rows for BennettAdventure's components, ON PURPOSE -- the same reasoning as Yelan's
        // above: their draw slots' indices (Body A 0 / B 44334, Bang A 0, Eye A 0) belong in the
        // fixer's config, because a "0" filed at 5.7 would capture the reverse lookup's "0" bucket
        // away from every 4.0-era character's head.
        {{"4.0", "Bennett", "", "head"}, "0"},
        {{"4.0", "Bennett", "", "body"}, "9879"},

        // ===== version 5.3 =====
        // CherryHuTao
        {{"5.3", "CherryHuTao", "", "head"}, "0"},
        {{"5.3", "CherryHuTao", "", "body"}, "43968"},
        {{"5.3", "CherryHuTao", "", "dress"}, "77301"},
        {{"5.3", "CherryHuTao", "", "extra"}, "86808"},
        // XianglingCheer
        {{"5.3", "XianglingCheer", "", "head"}, "0"},
        {{"5.3", "XianglingCheer", "", "body"}, "46374"},
        // Citlali (2026-09-21), unchanged in a 6.7 frame dump. NO rows for CitlaliWhisperofStars's
        // components, on purpose -- the same reasoning as Yelan's and Bennett's: their slot indices
        // (Body A 0 / B 60888 / C 111096 / D 122916, Bangs A 0, Eyes A 0) belong in the fixer's config.
        {{"5.3", "Citlali", "", "head"}, "0"},
        {{"5.3", "Citlali", "", "body"}, "27393"},
        // Charlotte (2026-09-23): unchanged across every commit of her hash.json. NO rows for
        // CharlotteHurlock's components, on purpose -- the same reasoning as Citlali's: their slot
        // indices (Body A 0 / B 53529 / C 99756 / D 103914 / E 104172; Bangs, Eyes and Camera A 0)
        // belong in the fixer's config.
        {{"4.0", "Charlotte", "", "head"}, "0"},
        {{"4.0", "Charlotte", "", "body"}, "23271"},

        // Neuvillette (2026-09-24): unchanged across every commit of his hash.json. NO rows for
        // NeuvilletteMelusent's components, as for Charlotte's: their slot indices (main Head 0 / Body
        // 46620 / Dress 71025; Coat, Bang and Eye A 0) belong in the fixer's config.
        {{"4.0", "Neuvillette", "", "head"}, "0"},
        {{"4.0", "Neuvillette", "", "body"}, "33879"},
        {{"4.0", "Neuvillette", "", "dress"}, "79377"},

        // Yaoyao (2026-09-27): unchanged across every commit of her hash.json, and in a 6.3 frame dump. NO rows
        // for YaoyaoBamboo's components, as for Neuvillette's: their slot indices (main Head 0 / Body 43092;
        // Bang and Eye A 0) belong in the fixer's config.
        {{"4.0", "Yaoyao", "", "head"}, "0"},
        {{"4.0", "Yaoyao", "", "body"}, "21678"},

        // Lumine (2026-09-29): unchanged across every commit of TravelerGirl's hash.json, and in a 6.x frame dump. NO
        // rows for LumineHeaven's components, as for Yaoyao's: their slot indices (main Head 0 / Body 57141; Bang and
        // Eye A 0) belong in the fixer's config.
        {{"4.0", "Lumine", "", "head"}, "0"},
        {{"4.0", "Lumine", "", "body"}, "6915"},
        {{"4.0", "Lumine", "", "dress"}, "40413"},

        // Aether (2026-10-24): unchanged across every commit of TravelerBoy's hash.json, and in a 6.x frame dump. NO
        // rows for AetherHeaven's components, as for LumineHeaven's: their slot indices (main Head 0 / Body 31407; Bang
        // and Eye A 0) belong in the fixer's config.
        {{"4.0", "Aether", "", "head"}, "0"},
        {{"4.0", "Aether", "", "body"}, "8874"},

        // ===== WuWa: Sanhua and SanhuaExorcist (2026-09-19) =====
        // The match_first_index of every draw slot -- a WWMI character's 'components' in
        // Metadata.json, filed as component0, component1, ... under the empty component column,
        // since its slots share ONE merged skeleton. The slot's match_index_count, vg_offset and
        // vg_count are the same rows in IndexCountData, VGOffsetData and VGCountData.
        // Sanhua (2.5): 7 draw slots, from WWMI-Assets' Metadata.json
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component0"}, "0"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component1"}, "8199"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component2"}, "15357"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component3"}, "25041"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component4"}, "36369"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component5"}, "97047"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component6"}, "142869"},
        // SanhuaExorcist (2.5): 6 draw slots, from WWMI-Assets' Metadata.json
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component0"}, "0"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component1"}, "9495"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component2"}, "23115"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component3"}, "32799"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component4"}, "130959"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component5"}, "174075"},

        // Chisa (2.8): 7 draw slots, from the frame dump's Metadata.json
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component0"}, "0"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component1"}, "13566"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component2"}, "50400"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component3"}, "63894"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component4"}, "172596"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component5"}, "278394"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component6"}, "285996"},
        // ChisaParfait (3.5): 8 draw slots, from the frame dump's Metadata.json
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component0"}, "0"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component1"}, "13602"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component2"}, "77826"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component3"}, "91320"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component4"}, "178755"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component5"}, "250398"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component6"}, "278574"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component7"}, "279936"},

        // Lynae (3.6): 8 draw slots, from the frame dump's Metadata.json (match_first_index)
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component0"}, "0"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component1"}, "17970"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component2"}, "63606"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component3"}, "75930"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component4"}, "173856"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component5"}, "274170"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component6"}, "301470"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component7"}, "308814"},
        // LynaePeppermint (3.7): 8 draw slots, from the frame dump's Metadata.json (match_first_index)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component0"}, "0"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component1"}, "17550"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component2"}, "61002"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component3"}, "73326"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component4"}, "171297"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component5"}, "254433"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component6"}, "262944"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component7"}, "299937"},

        // Changli (1.1): 8 draw slots (match_first_index): the 1.3 Metadata.json, which the 1.1 mesh shares
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component0"}, "0"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component1"}, "40269"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component2"}, "58926"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component3"}, "70830"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component4"}, "152343"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component5"}, "198855"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component6"}, "283461"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component7"}, "285489"},
        // Changli (1.4): from Metadata.json; component 3 grew, so slots 4-7 moved
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "", "component0"}, "0"},
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "", "component1"}, "40269"},
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "", "component2"}, "58926"},
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "", "component3"}, "70830"},
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "", "component4"}, "153363"},
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "", "component5"}, "199875"},
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "", "component6"}, "284481"},
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "", "component7"}, "286509"},
        // ChangliNymph (2.4): from Metadata.json (match_first_index)
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component0"}, "0"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component1"}, "40269"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component2"}, "58926"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component3"}, "70830"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component4"}, "85788"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component5"}, "211971"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component6"}, "241923"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component7"}, "243951"},

        // ===== WuWa: Jinhsi and JinhsiBlossom (2026-10-27) =====
        // Jinhsi (1.1 on): from Metadata.json; WWMI-Assets' 1.3, 2.2, 2.3 and current files and the 3.7 frame dump all agree
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component0"}, "0"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component1"}, "5790"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component2"}, "33234"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component3"}, "45324"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component4"}, "133689"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component5"}, "167649"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component6"}, "169197"},
        // JinhsiBlossom (2.1, vb0 493ff3b9): known from mods only (JinhsiBlossom5 / 6); component 3 is 6999 indices and 7 bones narrower, which moves slots 4-7
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component0"}, "0"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component1"}, "7518"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component2"}, "60972"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component3"}, "73062"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component4"}, "121599"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component5"}, "215265"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component6"}, "216813"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component7"}, "217041"},
        // JinhsiBlossom (2.2 on, vb0 35f167aa then 8a382bf1): from Metadata.json; unchanged since, and the 3.7 frame dump binds exactly this mesh
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component0"}, "0"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component1"}, "7518"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component2"}, "60972"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component3"}, "73062"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component4"}, "128598"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component5"}, "222492"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component6"}, "224040"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component7"}, "224268"},

        // ===== WuWa: Mornye and MornyePlush (2026-12-23) =====
        // Mornye (3.0 on): from MornyeMetadata.json (a WuWa 4.0 frame dump); mods made from January 2026 on carry the same hashes and windows, so she has had one mesh
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component0"}, "0"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component1"}, "19719"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component2"}, "63561"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component3"}, "76869"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component4"}, "160851"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component5"}, "173493"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component6"}, "251097"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component7"}, "252693"},
        // MornyePlush (4.0): from MornyePlushMetadata.json (a WuWa 4.0 frame dump)
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component0"}, "0"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component1"}, "19635"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component2"}, "70851"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component3"}, "84159"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component4"}, "143475"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component5"}, "230733"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component6"}, "287487"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component7"}, "296055"},
    };
    return rows;
}

}
}
