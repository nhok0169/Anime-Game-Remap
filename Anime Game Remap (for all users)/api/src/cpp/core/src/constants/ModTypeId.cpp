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

#include "AGRemapCore/constants/ModTypeId.h"

#include "AGRemapCore/tools/StringTools.h"


namespace AGRemapCore {

    std::optional<ModTypeId> ModTypeIdTools::getEnum(int value) {
        switch (value) {
            case static_cast<int>(ModTypeId::Aether):
                return ModTypeId::Aether;

            case static_cast<int>(ModTypeId::AetherHeaven):
                return ModTypeId::AetherHeaven;

            case static_cast<int>(ModTypeId::AetherHeavenMain):
                return ModTypeId::AetherHeavenMain;

            case static_cast<int>(ModTypeId::AetherHeavenBang):
                return ModTypeId::AetherHeavenBang;

            case static_cast<int>(ModTypeId::AetherHeavenEye):
                return ModTypeId::AetherHeavenEye;

            case static_cast<int>(ModTypeId::Amber):
                return ModTypeId::Amber;

            case static_cast<int>(ModTypeId::AmberCN):
                return ModTypeId::AmberCN;

            case static_cast<int>(ModTypeId::Ayaka):
                return ModTypeId::Ayaka;

            case static_cast<int>(ModTypeId::AyakaSpringbloom):
                return ModTypeId::AyakaSpringbloom;

            case static_cast<int>(ModTypeId::Arlecchino):
                return ModTypeId::Arlecchino;

            case static_cast<int>(ModTypeId::ArlecchinoBoss):
                return ModTypeId::ArlecchinoBoss;

            case static_cast<int>(ModTypeId::Barbara):
                return ModTypeId::Barbara;

            case static_cast<int>(ModTypeId::BarbaraSummertime):
                return ModTypeId::BarbaraSummertime;

            case static_cast<int>(ModTypeId::Bennett):
                return ModTypeId::Bennett;

            case static_cast<int>(ModTypeId::BennettAdventure):
                return ModTypeId::BennettAdventure;

            case static_cast<int>(ModTypeId::BennettAdventureBody):
                return ModTypeId::BennettAdventureBody;

            case static_cast<int>(ModTypeId::BennettAdventureBang):
                return ModTypeId::BennettAdventureBang;

            case static_cast<int>(ModTypeId::BennettAdventureEye):
                return ModTypeId::BennettAdventureEye;

            case static_cast<int>(ModTypeId::Charlotte):
                return ModTypeId::Charlotte;

            case static_cast<int>(ModTypeId::CharlotteHurlock):
                return ModTypeId::CharlotteHurlock;

            case static_cast<int>(ModTypeId::CharlotteHurlockBody):
                return ModTypeId::CharlotteHurlockBody;

            case static_cast<int>(ModTypeId::CharlotteHurlockBangs):
                return ModTypeId::CharlotteHurlockBangs;

            case static_cast<int>(ModTypeId::CharlotteHurlockEyes):
                return ModTypeId::CharlotteHurlockEyes;

            case static_cast<int>(ModTypeId::CharlotteHurlockCamera):
                return ModTypeId::CharlotteHurlockCamera;

            case static_cast<int>(ModTypeId::CherryHuTao):
                return ModTypeId::CherryHuTao;

            case static_cast<int>(ModTypeId::Citlali):
                return ModTypeId::Citlali;

            case static_cast<int>(ModTypeId::CitlaliWhisperofStars):
                return ModTypeId::CitlaliWhisperofStars;

            case static_cast<int>(ModTypeId::CitlaliWhisperofStarsBody):
                return ModTypeId::CitlaliWhisperofStarsBody;

            case static_cast<int>(ModTypeId::CitlaliWhisperofStarsBangs):
                return ModTypeId::CitlaliWhisperofStarsBangs;

            case static_cast<int>(ModTypeId::CitlaliWhisperofStarsEyes):
                return ModTypeId::CitlaliWhisperofStarsEyes;

            case static_cast<int>(ModTypeId::Diluc):
                return ModTypeId::Diluc;

            case static_cast<int>(ModTypeId::DilucFlamme):
                return ModTypeId::DilucFlamme;

            case static_cast<int>(ModTypeId::Fischl):
                return ModTypeId::Fischl;

            case static_cast<int>(ModTypeId::FischlHighness):
                return ModTypeId::FischlHighness;

            case static_cast<int>(ModTypeId::Ganyu):
                return ModTypeId::Ganyu;

            case static_cast<int>(ModTypeId::GanyuTwilight):
                return ModTypeId::GanyuTwilight;

            case static_cast<int>(ModTypeId::HuTao):
                return ModTypeId::HuTao;

            case static_cast<int>(ModTypeId::Jean):
                return ModTypeId::Jean;

            case static_cast<int>(ModTypeId::JeanCN):
                return ModTypeId::JeanCN;

            case static_cast<int>(ModTypeId::JeanSea):
                return ModTypeId::JeanSea;

            case static_cast<int>(ModTypeId::Kaeya):
                return ModTypeId::Kaeya;

            case static_cast<int>(ModTypeId::KaeyaSailwind):
                return ModTypeId::KaeyaSailwind;

            case static_cast<int>(ModTypeId::Keqing):
                return ModTypeId::Keqing;

            case static_cast<int>(ModTypeId::KeqingOpulent):
                return ModTypeId::KeqingOpulent;

            case static_cast<int>(ModTypeId::Kirara):
                return ModTypeId::Kirara;

            case static_cast<int>(ModTypeId::KiraraBoots):
                return ModTypeId::KiraraBoots;

            case static_cast<int>(ModTypeId::Klee):
                return ModTypeId::Klee;

            case static_cast<int>(ModTypeId::KleeBlossomingStarlight):
                return ModTypeId::KleeBlossomingStarlight;

            case static_cast<int>(ModTypeId::Lisa):
                return ModTypeId::Lisa;

            case static_cast<int>(ModTypeId::LisaStudent):
                return ModTypeId::LisaStudent;

            case static_cast<int>(ModTypeId::Lumine):
                return ModTypeId::Lumine;

            case static_cast<int>(ModTypeId::LumineHeaven):
                return ModTypeId::LumineHeaven;

            case static_cast<int>(ModTypeId::LumineHeavenMain):
                return ModTypeId::LumineHeavenMain;

            case static_cast<int>(ModTypeId::LumineHeavenBang):
                return ModTypeId::LumineHeavenBang;

            case static_cast<int>(ModTypeId::LumineHeavenEye):
                return ModTypeId::LumineHeavenEye;

            case static_cast<int>(ModTypeId::Mona):
                return ModTypeId::Mona;

            case static_cast<int>(ModTypeId::MonaCN):
                return ModTypeId::MonaCN;

            case static_cast<int>(ModTypeId::Neuvillette):
                return ModTypeId::Neuvillette;

            case static_cast<int>(ModTypeId::NeuvilletteMelusent):
                return ModTypeId::NeuvilletteMelusent;

            case static_cast<int>(ModTypeId::NeuvilletteMelusentMain):
                return ModTypeId::NeuvilletteMelusentMain;

            case static_cast<int>(ModTypeId::NeuvilletteMelusentCoat):
                return ModTypeId::NeuvilletteMelusentCoat;

            case static_cast<int>(ModTypeId::NeuvilletteMelusentBang):
                return ModTypeId::NeuvilletteMelusentBang;

            case static_cast<int>(ModTypeId::NeuvilletteMelusentEye):
                return ModTypeId::NeuvilletteMelusentEye;

            case static_cast<int>(ModTypeId::Nilou):
                return ModTypeId::Nilou;

            case static_cast<int>(ModTypeId::NilouBreeze):
                return ModTypeId::NilouBreeze;

            case static_cast<int>(ModTypeId::Ningguang):
                return ModTypeId::Ningguang;

            case static_cast<int>(ModTypeId::NingguangOrchid):
                return ModTypeId::NingguangOrchid;

            case static_cast<int>(ModTypeId::Raiden):
                return ModTypeId::Raiden;

            case static_cast<int>(ModTypeId::RaidenBoss):
                return ModTypeId::RaidenBoss;

            case static_cast<int>(ModTypeId::Rosaria):
                return ModTypeId::Rosaria;

            case static_cast<int>(ModTypeId::RosariaCN):
                return ModTypeId::RosariaCN;

            case static_cast<int>(ModTypeId::Shenhe):
                return ModTypeId::Shenhe;

            case static_cast<int>(ModTypeId::ShenheFrostFlower):
                return ModTypeId::ShenheFrostFlower;

            case static_cast<int>(ModTypeId::Xiangling):
                return ModTypeId::Xiangling;

            case static_cast<int>(ModTypeId::XianglingCheer):
                return ModTypeId::XianglingCheer;

            case static_cast<int>(ModTypeId::Xingqiu):
                return ModTypeId::Xingqiu;

            case static_cast<int>(ModTypeId::XingqiuBamboo):
                return ModTypeId::XingqiuBamboo;

            case static_cast<int>(ModTypeId::Yaoyao):
                return ModTypeId::Yaoyao;

            case static_cast<int>(ModTypeId::YaoyaoBamboo):
                return ModTypeId::YaoyaoBamboo;

            case static_cast<int>(ModTypeId::YaoyaoBambooMain):
                return ModTypeId::YaoyaoBambooMain;

            case static_cast<int>(ModTypeId::YaoyaoBambooBang):
                return ModTypeId::YaoyaoBambooBang;

            case static_cast<int>(ModTypeId::YaoyaoBambooEye):
                return ModTypeId::YaoyaoBambooEye;

            case static_cast<int>(ModTypeId::Yelan):
                return ModTypeId::Yelan;

            case static_cast<int>(ModTypeId::YelanTranquil):
                return ModTypeId::YelanTranquil;

            case static_cast<int>(ModTypeId::YelanTranquilBody):
                return ModTypeId::YelanTranquilBody;

            case static_cast<int>(ModTypeId::YelanTranquilBang):
                return ModTypeId::YelanTranquilBang;

            case static_cast<int>(ModTypeId::YelanTranquilEye):
                return ModTypeId::YelanTranquilEye;

            case static_cast<int>(ModTypeId::Sanhua):
                return ModTypeId::Sanhua;

            case static_cast<int>(ModTypeId::SanhuaExorcist):
                return ModTypeId::SanhuaExorcist;

            case static_cast<int>(ModTypeId::Chisa):
                return ModTypeId::Chisa;

            case static_cast<int>(ModTypeId::ChisaParfait):
                return ModTypeId::ChisaParfait;

            case static_cast<int>(ModTypeId::Lynae):
                return ModTypeId::Lynae;

            case static_cast<int>(ModTypeId::LynaePeppermint):
                return ModTypeId::LynaePeppermint;

            case static_cast<int>(ModTypeId::Changli):
                return ModTypeId::Changli;

            case static_cast<int>(ModTypeId::ChangliNymph):
                return ModTypeId::ChangliNymph;

            case static_cast<int>(ModTypeId::Miyabi):
                return ModTypeId::Miyabi;

            case static_cast<int>(ModTypeId::MiyabiBody):
                return ModTypeId::MiyabiBody;

            case static_cast<int>(ModTypeId::MiyabiHair):
                return ModTypeId::MiyabiHair;

            case static_cast<int>(ModTypeId::MiyabiLegs):
                return ModTypeId::MiyabiLegs;

            case static_cast<int>(ModTypeId::MiyabiFace):
                return ModTypeId::MiyabiFace;

            case static_cast<int>(ModTypeId::MiyabiHairShadow):
                return ModTypeId::MiyabiHairShadow;

            case static_cast<int>(ModTypeId::MiyabiBlossom):
                return ModTypeId::MiyabiBlossom;

            case static_cast<int>(ModTypeId::MiyabiBlossomBody):
                return ModTypeId::MiyabiBlossomBody;

            case static_cast<int>(ModTypeId::MiyabiBlossomDress):
                return ModTypeId::MiyabiBlossomDress;

            case static_cast<int>(ModTypeId::MiyabiBlossomHair):
                return ModTypeId::MiyabiBlossomHair;

            case static_cast<int>(ModTypeId::MiyabiBlossomFace):
                return ModTypeId::MiyabiBlossomFace;

            case static_cast<int>(ModTypeId::MiyabiBlossomHairShadow):
                return ModTypeId::MiyabiBlossomHairShadow;
            case static_cast<int>(ModTypeId::Jinhsi):
                return ModTypeId::Jinhsi;

            case static_cast<int>(ModTypeId::JinhsiBlossom):
                return ModTypeId::JinhsiBlossom;

            case static_cast<int>(ModTypeId::Mornye):
                return ModTypeId::Mornye;

            case static_cast<int>(ModTypeId::MornyePlush):
                return ModTypeId::MornyePlush;

            default:
                return std::nullopt;
        }
    }

    std::string ModTypeIdTools::getName(ModTypeId value) {
        switch (value) {
            case ModTypeId::Aether:
                return "Aether";

            case ModTypeId::AetherHeaven:
                return "AetherHeaven";

            case ModTypeId::AetherHeavenMain:
                return "AetherHeavenMain";

            case ModTypeId::AetherHeavenBang:
                return "AetherHeavenBang";

            case ModTypeId::AetherHeavenEye:
                return "AetherHeavenEye";

            case ModTypeId::Amber:
                return "Amber";

            case ModTypeId::AmberCN:
                return "AmberCN";

            case ModTypeId::Ayaka:
                return "Ayaka";

            // note: the value differs from the enumerator's own name ("AyakaSpringbloom") --
            // the capital-B spelling is the name this mod type has always had
            case ModTypeId::AyakaSpringbloom:
                return "AyakaSpringBloom";

            case ModTypeId::Arlecchino:
                return "Arlecchino";

            case ModTypeId::ArlecchinoBoss:
                return "ArlecchinoBoss";

            case ModTypeId::Barbara:
                return "Barbara";

            case ModTypeId::BarbaraSummertime:
                return "BarbaraSummertime";

            case ModTypeId::Bennett:
                return "Bennett";

            case ModTypeId::BennettAdventure:
                return "BennettAdventure";

            case ModTypeId::BennettAdventureBody:
                return "BennettAdventureBody";

            case ModTypeId::BennettAdventureBang:
                return "BennettAdventureBang";

            case ModTypeId::BennettAdventureEye:
                return "BennettAdventureEye";

            case ModTypeId::Charlotte:
                return "Charlotte";

            case ModTypeId::CharlotteHurlock:
                return "CharlotteHurlock";

            case ModTypeId::CharlotteHurlockBody:
                return "CharlotteHurlockBody";

            case ModTypeId::CharlotteHurlockBangs:
                return "CharlotteHurlockBangs";

            case ModTypeId::CharlotteHurlockEyes:
                return "CharlotteHurlockEyes";

            case ModTypeId::CharlotteHurlockCamera:
                return "CharlotteHurlockCamera";

            case ModTypeId::CherryHuTao:
                return "CherryHuTao";

            case ModTypeId::Citlali:
                return "Citlali";

            case ModTypeId::CitlaliWhisperofStars:
                return "CitlaliWhisperofStars";

            case ModTypeId::CitlaliWhisperofStarsBody:
                return "CitlaliWhisperofStarsBody";

            case ModTypeId::CitlaliWhisperofStarsBangs:
                return "CitlaliWhisperofStarsBangs";

            case ModTypeId::CitlaliWhisperofStarsEyes:
                return "CitlaliWhisperofStarsEyes";

            case ModTypeId::Diluc:
                return "Diluc";

            case ModTypeId::DilucFlamme:
                return "DilucFlamme";

            case ModTypeId::Fischl:
                return "Fischl";

            case ModTypeId::FischlHighness:
                return "FischlHighness";

            case ModTypeId::Ganyu:
                return "Ganyu";

            case ModTypeId::GanyuTwilight:
                return "GanyuTwilight";

            case ModTypeId::HuTao:
                return "HuTao";

            case ModTypeId::Jean:
                return "Jean";

            case ModTypeId::JeanCN:
                return "JeanCN";

            case ModTypeId::JeanSea:
                return "JeanSea";

            case ModTypeId::Kaeya:
                return "Kaeya";

            case ModTypeId::KaeyaSailwind:
                return "KaeyaSailwind";

            case ModTypeId::Keqing:
                return "Keqing";

            case ModTypeId::KeqingOpulent:
                return "KeqingOpulent";

            case ModTypeId::Kirara:
                return "Kirara";

            case ModTypeId::KiraraBoots:
                return "KiraraBoots";

            case ModTypeId::Klee:
                return "Klee";

            case ModTypeId::KleeBlossomingStarlight:
                return "KleeBlossomingStarlight";

            case ModTypeId::Lisa:
                return "Lisa";

            case ModTypeId::LisaStudent:
                return "LisaStudent";

            case ModTypeId::Lumine:
                return "Lumine";

            case ModTypeId::LumineHeaven:
                return "LumineHeaven";

            case ModTypeId::LumineHeavenMain:
                return "LumineHeavenMain";

            case ModTypeId::LumineHeavenBang:
                return "LumineHeavenBang";

            case ModTypeId::LumineHeavenEye:
                return "LumineHeavenEye";

            case ModTypeId::Mona:
                return "Mona";

            case ModTypeId::MonaCN:
                return "MonaCN";

            case ModTypeId::Neuvillette:
                return "Neuvillette";

            case ModTypeId::NeuvilletteMelusent:
                return "NeuvilletteMelusent";

            case ModTypeId::NeuvilletteMelusentMain:
                return "NeuvilletteMelusentMain";

            case ModTypeId::NeuvilletteMelusentCoat:
                return "NeuvilletteMelusentCoat";

            case ModTypeId::NeuvilletteMelusentBang:
                return "NeuvilletteMelusentBang";

            case ModTypeId::NeuvilletteMelusentEye:
                return "NeuvilletteMelusentEye";

            case ModTypeId::Nilou:
                return "Nilou";

            case ModTypeId::NilouBreeze:
                return "NilouBreeze";

            case ModTypeId::Ningguang:
                return "Ningguang";

            case ModTypeId::NingguangOrchid:
                return "NingguangOrchid";

            case ModTypeId::Raiden:
                return "Raiden";

            case ModTypeId::RaidenBoss:
                return "RaidenBoss";

            case ModTypeId::Rosaria:
                return "Rosaria";

            case ModTypeId::RosariaCN:
                return "RosariaCN";

            case ModTypeId::Shenhe:
                return "Shenhe";

            case ModTypeId::ShenheFrostFlower:
                return "ShenheFrostFlower";

            case ModTypeId::Xiangling:
                return "Xiangling";

            case ModTypeId::XianglingCheer:
                return "XianglingCheer";

            case ModTypeId::Xingqiu:
                return "Xingqiu";

            case ModTypeId::XingqiuBamboo:
                return "XingqiuBamboo";

            case ModTypeId::Yaoyao:
                return "Yaoyao";

            case ModTypeId::YaoyaoBamboo:
                return "YaoyaoBamboo";

            case ModTypeId::YaoyaoBambooMain:
                return "YaoyaoBambooMain";

            case ModTypeId::YaoyaoBambooBang:
                return "YaoyaoBambooBang";

            case ModTypeId::YaoyaoBambooEye:
                return "YaoyaoBambooEye";

            case ModTypeId::Yelan:
                return "Yelan";

            case ModTypeId::YelanTranquil:
                return "YelanTranquil";

            case ModTypeId::YelanTranquilBody:
                return "YelanTranquilBody";

            case ModTypeId::YelanTranquilBang:
                return "YelanTranquilBang";

            case ModTypeId::YelanTranquilEye:
                return "YelanTranquilEye";

            case ModTypeId::Sanhua:
                return "Sanhua";

            case ModTypeId::SanhuaExorcist:
                return "SanhuaExorcist";

            case ModTypeId::Chisa:
                return "Chisa";

            case ModTypeId::ChisaParfait:
                return "ChisaParfait";

            case ModTypeId::Lynae:
                return "Lynae";

            case ModTypeId::LynaePeppermint:
                return "LynaePeppermint";

            case ModTypeId::Changli:
                return "Changli";

            case ModTypeId::ChangliNymph:
                return "ChangliNymph";

            case ModTypeId::Miyabi:
                return "Miyabi";

            case ModTypeId::MiyabiBody:
                return "MiyabiBody";

            case ModTypeId::MiyabiHair:
                return "MiyabiHair";

            case ModTypeId::MiyabiLegs:
                return "MiyabiLegs";

            case ModTypeId::MiyabiFace:
                return "MiyabiFace";

            case ModTypeId::MiyabiHairShadow:
                return "MiyabiHairShadow";

            case ModTypeId::MiyabiBlossom:
                return "MiyabiBlossom";

            case ModTypeId::MiyabiBlossomBody:
                return "MiyabiBlossomBody";

            case ModTypeId::MiyabiBlossomDress:
                return "MiyabiBlossomDress";

            case ModTypeId::MiyabiBlossomHair:
                return "MiyabiBlossomHair";

            case ModTypeId::MiyabiBlossomFace:
                return "MiyabiBlossomFace";

            case ModTypeId::MiyabiBlossomHairShadow:
                return "MiyabiBlossomHairShadow";
            case ModTypeId::Jinhsi:
                return "Jinhsi";

            case ModTypeId::JinhsiBlossom:
                return "JinhsiBlossom";

            case ModTypeId::Mornye:
                return "Mornye";

            case ModTypeId::MornyePlush:
                return "MornyePlush";

            default:
                return "";
        }
    }

    std::unordered_map<int, ModType> ModTypeIdTools::_modTypes;
    unsigned long long ModTypeIdTools::_generation = 1;
    BaseAhoCorasickDFA<std::unordered_set<int>> ModTypeIdTools::_nameDFA;
    std::unordered_map<std::string, std::unordered_set<int>> ModTypeIdTools::_nameGameTypeIds;

    // '_nameDFA' needs the same duplicate-merging behavior IniClassifier sets up for its own
    // 'sectionKeywordsDFA' (see IniClassifier's constructor) -- two different registered ModTypes
    // can legitimately share the same name/alias, and the default add() behavior would otherwise
    // let the second registration's ModTypeId set silently overwrite the first's instead of
    // merging. There's no constructor to do this setup in for a static-method-only "Tools" class,
    // so '_nameDFAInitialized's own initializer triggers it exactly once, right after '_nameDFA'
    // itself is constructed above (namespace-scope variables in one translation unit are
    // initialized in declaration order, so this ordering is well-defined).
    bool ModTypeIdTools::_setupNameDFA() {
        BaseAhoCorasickDFA<std::unordered_set<int>>::DupHandler combineModTypeIdSets =
            [](std::string_view keyword, const std::unordered_set<int>& existingSet, const std::unordered_set<int>& newSet) -> std::unordered_set<int> {
                std::unordered_set<int> combined = existingSet;
                for (int modTypeId : newSet) {
                    combined.insert(modTypeId);
                }
                return combined;
            };
        _nameDFA.setHandleDuplicate(combineModTypeIdSets);
        return true;
    }

    bool ModTypeIdTools::_nameDFAInitialized = ModTypeIdTools::_setupNameDFA();

    std::optional<ModType> ModTypeIdTools::getModType(int modTypeId) {
        auto it = _modTypes.find(modTypeId);
        if (it == _modTypes.end()) {
            return std::nullopt;
        }

        return it->second;
    }

    std::vector<ModTypeId> ModTypeIdTools::getHashRemapTargets(ModTypeId value) {
        // Transcribed mechanically from the pure-Python GIBuilder's 43 per-character
        // "Hashes(map = {...})" arguments, not retyped by hand -- see
        // core/tests/ModTypeRemaps_test.cpp, which pins every row.
        //
        // A switch rather than a static map so that adding a ModTypeId and forgetting its targets
        // is at least visible here in one place, next to getName's own switch over the same enum.
        switch (value) {
            // As Lumine: the targets are the skin's three COMPONENT ids, not the skin itself.
            // AetherHeaven remaps back onto plain Aether, who is one mesh.
            case ModTypeId::Aether:
                return {ModTypeId::AetherHeavenMain, ModTypeId::AetherHeavenBang, ModTypeId::AetherHeavenEye};

            case ModTypeId::AetherHeaven:
                return {ModTypeId::Aether};

            case ModTypeId::Amber:
                return {ModTypeId::AmberCN};

            case ModTypeId::AmberCN:
                return {ModTypeId::Amber};

            case ModTypeId::Arlecchino:
                return {ModTypeId::ArlecchinoBoss};

            case ModTypeId::Ayaka:
                return {ModTypeId::AyakaSpringbloom};

            case ModTypeId::AyakaSpringbloom:
                return {ModTypeId::Ayaka};

            case ModTypeId::Barbara:
                return {ModTypeId::BarbaraSummertime};

            case ModTypeId::BarbaraSummertime:
                return {ModTypeId::Barbara};

            // As Yelan below: the targets are the skin's three COMPONENT ids, not the skin itself,
            // because a fixer is built per component and IniFixBuilderData is keyed by the target's
            // name. BennettAdventure remaps back onto plain Bennett, who is one mesh.
            case ModTypeId::Bennett:
                return {ModTypeId::BennettAdventureBody, ModTypeId::BennettAdventureBang, ModTypeId::BennettAdventureEye};

            case ModTypeId::BennettAdventure:
                return {ModTypeId::Bennett};

            // As Bennett and Citlali: the targets are the skin's four COMPONENT ids, not the skin itself.
            // CharlotteHurlock remaps back onto plain Charlotte, who is one mesh. The skin's Camera is a
            // component of its own (a prop at her hip); Charlotte has none, so the forward fix hides it.
            case ModTypeId::Charlotte:
                return {ModTypeId::CharlotteHurlockBody, ModTypeId::CharlotteHurlockBangs, ModTypeId::CharlotteHurlockEyes, ModTypeId::CharlotteHurlockCamera};

            case ModTypeId::CharlotteHurlock:
                return {ModTypeId::Charlotte};

            case ModTypeId::CherryHuTao:
                return {ModTypeId::HuTao};

            // As Bennett above: the targets are the skin's three COMPONENT ids, not the skin itself.
            // CitlaliWhisperofStars remaps back onto plain Citlali, who is one mesh. The skin's
            // unskinned Face / Mouth / Eyebrows meshes are not components here: both characters draw
            // them from the SAME hashes (6.7 frame dumps), so there is nothing to remap.
            case ModTypeId::Citlali:
                return {ModTypeId::CitlaliWhisperofStarsBody, ModTypeId::CitlaliWhisperofStarsBangs, ModTypeId::CitlaliWhisperofStarsEyes};

            case ModTypeId::CitlaliWhisperofStars:
                return {ModTypeId::Citlali};

            case ModTypeId::Diluc:
                return {ModTypeId::DilucFlamme};

            case ModTypeId::DilucFlamme:
                return {ModTypeId::Diluc};

            case ModTypeId::Fischl:
                return {ModTypeId::FischlHighness};

            case ModTypeId::FischlHighness:
                return {ModTypeId::Fischl};

            case ModTypeId::Ganyu:
                return {ModTypeId::GanyuTwilight};

            case ModTypeId::GanyuTwilight:
                return {ModTypeId::Ganyu};

            case ModTypeId::HuTao:
                return {ModTypeId::CherryHuTao};

            case ModTypeId::Jean:
                return {ModTypeId::JeanCN, ModTypeId::JeanSea};

            case ModTypeId::JeanCN:
                return {ModTypeId::Jean, ModTypeId::JeanSea};

            case ModTypeId::JeanSea:
                return {ModTypeId::Jean, ModTypeId::JeanCN};

            case ModTypeId::Kaeya:
                return {ModTypeId::KaeyaSailwind};

            case ModTypeId::KaeyaSailwind:
                return {ModTypeId::Kaeya};

            case ModTypeId::Keqing:
                return {ModTypeId::KeqingOpulent};

            case ModTypeId::KeqingOpulent:
                return {ModTypeId::Keqing};

            case ModTypeId::Kirara:
                return {ModTypeId::KiraraBoots};

            case ModTypeId::KiraraBoots:
                return {ModTypeId::Kirara};

            case ModTypeId::Klee:
                return {ModTypeId::KleeBlossomingStarlight};

            case ModTypeId::KleeBlossomingStarlight:
                return {ModTypeId::Klee};

            case ModTypeId::Lisa:
                return {ModTypeId::LisaStudent};

            case ModTypeId::LisaStudent:
                return {ModTypeId::Lisa};

            // As Yaoyao: the targets are the skin's three COMPONENT ids, not the skin itself.
            // LumineHeaven remaps back onto plain Lumine, who is one mesh.
            case ModTypeId::Lumine:
                return {ModTypeId::LumineHeavenMain, ModTypeId::LumineHeavenBang, ModTypeId::LumineHeavenEye};

            case ModTypeId::LumineHeaven:
                return {ModTypeId::Lumine};

            case ModTypeId::Mona:
                return {ModTypeId::MonaCN};

            case ModTypeId::MonaCN:
                return {ModTypeId::Mona};

            // As Charlotte: the targets are the skin's four COMPONENT ids, not the skin itself.
            // NeuvilletteMelusent remaps back onto plain Neuvillette, who is one mesh.
            case ModTypeId::Neuvillette:
                return {ModTypeId::NeuvilletteMelusentMain, ModTypeId::NeuvilletteMelusentCoat, ModTypeId::NeuvilletteMelusentBang, ModTypeId::NeuvilletteMelusentEye};

            case ModTypeId::NeuvilletteMelusent:
                return {ModTypeId::Neuvillette};

            case ModTypeId::Nilou:
                return {ModTypeId::NilouBreeze};

            case ModTypeId::NilouBreeze:
                return {ModTypeId::Nilou};

            case ModTypeId::Ningguang:
                return {ModTypeId::NingguangOrchid};

            case ModTypeId::NingguangOrchid:
                return {ModTypeId::Ningguang};

            case ModTypeId::Raiden:
                return {ModTypeId::RaidenBoss};

            case ModTypeId::Rosaria:
                return {ModTypeId::RosariaCN};

            case ModTypeId::RosariaCN:
                return {ModTypeId::Rosaria};

            case ModTypeId::Shenhe:
                return {ModTypeId::ShenheFrostFlower};

            case ModTypeId::ShenheFrostFlower:
                return {ModTypeId::Shenhe};

            case ModTypeId::Xiangling:
                return {ModTypeId::XianglingCheer};

            case ModTypeId::XianglingCheer:
                return {ModTypeId::Xiangling};

            case ModTypeId::Xingqiu:
                return {ModTypeId::XingqiuBamboo};

            case ModTypeId::XingqiuBamboo:
                return {ModTypeId::Xingqiu};

            // As Neuvillette: the targets are the skin's three COMPONENT ids, not the skin itself.
            // YaoyaoBamboo remaps back onto plain Yaoyao, who is one mesh.
            case ModTypeId::Yaoyao:
                return {ModTypeId::YaoyaoBambooMain, ModTypeId::YaoyaoBambooBang, ModTypeId::YaoyaoBambooEye};

            case ModTypeId::YaoyaoBamboo:
                return {ModTypeId::Yaoyao};

            // A skin of several components is remapped onto per COMPONENT -- one fixer, one set
            // of hash and index rows each -- so the targets are the component ids, not the skin's.
            case ModTypeId::Yelan:
                return {ModTypeId::YelanTranquilBody, ModTypeId::YelanTranquilBang, ModTypeId::YelanTranquilEye};

            case ModTypeId::YelanTranquil:
                return {ModTypeId::Yelan};

            // WuWa (2026-09-19): one skin each way, both remapped in the merged skeleton.
            case ModTypeId::Sanhua:
                return {ModTypeId::SanhuaExorcist};

            case ModTypeId::SanhuaExorcist:
                return {ModTypeId::Sanhua};

            // WuWa (2026-09-20): the second pair, the same shape as Sanhua's.
            case ModTypeId::Chisa:
                return {ModTypeId::ChisaParfait};

            case ModTypeId::ChisaParfait:
                return {ModTypeId::Chisa};

            case ModTypeId::Lynae:
                return {ModTypeId::LynaePeppermint};

            case ModTypeId::LynaePeppermint:
                return {ModTypeId::Lynae};

            case ModTypeId::Changli:
                return {ModTypeId::ChangliNymph};

            case ModTypeId::ChangliNymph:
                return {ModTypeId::Changli};

            // ZZZ (2026-10-27): BOTH characters are several components, each skinned from its own bone palette,
            // so each remaps onto the OTHER's component ids -- and is a remap source under its own component
            // names too (see ZZMIBuilder's makeRemapMap).
            case ModTypeId::Miyabi:
                return {ModTypeId::MiyabiBlossomBody, ModTypeId::MiyabiBlossomDress, ModTypeId::MiyabiBlossomHair, ModTypeId::MiyabiBlossomFace, ModTypeId::MiyabiBlossomHairShadow};

            case ModTypeId::MiyabiBlossom:
                return {ModTypeId::MiyabiBody, ModTypeId::MiyabiHair, ModTypeId::MiyabiLegs, ModTypeId::MiyabiFace, ModTypeId::MiyabiHairShadow};
            case ModTypeId::Jinhsi:
                return {ModTypeId::JinhsiBlossom};

            case ModTypeId::JinhsiBlossom:
                return {ModTypeId::Jinhsi};

            case ModTypeId::Mornye:
                return {ModTypeId::MornyePlush};

            case ModTypeId::MornyePlush:
                return {ModTypeId::Mornye};
            // Every remaining ModTypeId remaps onto nothing. That covers the two boss ids
            // (RaidenBoss, ArlecchinoBoss), which are only ever remap *targets* -- GIBuilder has
            // no factory for either.
            default:
                return {};
        }
    }


    std::vector<ModTypeId> ModTypeIdTools::getComponentIds(ModTypeId value) {
        switch (value) {
            case ModTypeId::BennettAdventure:
                return {ModTypeId::BennettAdventureBody, ModTypeId::BennettAdventureBang, ModTypeId::BennettAdventureEye};

            case ModTypeId::YelanTranquil:
                return {ModTypeId::YelanTranquilBody, ModTypeId::YelanTranquilBang, ModTypeId::YelanTranquilEye};

            case ModTypeId::CitlaliWhisperofStars:
                return {ModTypeId::CitlaliWhisperofStarsBody, ModTypeId::CitlaliWhisperofStarsBangs, ModTypeId::CitlaliWhisperofStarsEyes};

            case ModTypeId::CharlotteHurlock:
                return {ModTypeId::CharlotteHurlockBody, ModTypeId::CharlotteHurlockBangs, ModTypeId::CharlotteHurlockEyes, ModTypeId::CharlotteHurlockCamera};

            case ModTypeId::NeuvilletteMelusent:
                return {ModTypeId::NeuvilletteMelusentMain, ModTypeId::NeuvilletteMelusentCoat, ModTypeId::NeuvilletteMelusentBang, ModTypeId::NeuvilletteMelusentEye};

            case ModTypeId::AetherHeaven:
                return {ModTypeId::AetherHeavenMain, ModTypeId::AetherHeavenBang, ModTypeId::AetherHeavenEye};

            case ModTypeId::LumineHeaven:
                return {ModTypeId::LumineHeavenMain, ModTypeId::LumineHeavenBang, ModTypeId::LumineHeavenEye};

            case ModTypeId::YaoyaoBamboo:
                return {ModTypeId::YaoyaoBambooMain, ModTypeId::YaoyaoBambooBang, ModTypeId::YaoyaoBambooEye};

            case ModTypeId::Miyabi:
                return {ModTypeId::MiyabiBody, ModTypeId::MiyabiHair, ModTypeId::MiyabiLegs, ModTypeId::MiyabiFace, ModTypeId::MiyabiHairShadow};

            case ModTypeId::MiyabiBlossom:
                return {ModTypeId::MiyabiBlossomBody, ModTypeId::MiyabiBlossomDress, ModTypeId::MiyabiBlossomHair, ModTypeId::MiyabiBlossomFace, ModTypeId::MiyabiBlossomHairShadow};

            // Every other mod type is one mesh. The component ids themselves included -- a
            // component has no components of its own.
            default:
                return {};
        }
    }


    std::vector<ModTypeId> ModTypeIdTools::getIndexRemapTargets(ModTypeId value) {
        // Identical to the hash targets for all but one mod type: Raiden remaps by hash only. Its
        // pure-Python factory passes a bare "Indices()" with no map at all, where every other
        // factory passes the same map to both -- verified against the live Python runtime rather
        // than read off the source, since a missing map and an empty one look alike in a diff.
        if (value == ModTypeId::Raiden) {
            return {};
        }

        return getHashRemapTargets(value);
    }


    std::vector<std::string> ModTypeIdTools::getSectionKeywords(ModTypeId value) {
        // Transcribed mechanically from the pure-Python IniClassifierBuilderOld's 43
        // addGIModType(...) calls -- specifically the KEYS of each call's keyword dict. The
        // regexes those keys map to are deliberately not carried over: they exist to disambiguate
        // overlapping names ("amber" must not match "ambercn"), and IniClassifier's own maximal
        // match already does that. See core/tests/IniClassifierPopulation_test.cpp.
        switch (value) {
            // His mods name their sections after the asset repo's 'TravelerBoy' as often as after him
            case ModTypeId::Aether:
                return {"aether", "travelerboy"};

            // The skin's mods in hand (AetherHeaven1-2) name their sections 'AetherSkin...' and
            // 'AetherHeavenEarthAnew...'
            case ModTypeId::AetherHeaven:
                return {"aetherheaven", "aetherskin"};

            case ModTypeId::Amber:
                return {"amber"};

            case ModTypeId::AmberCN:
                return {"ambercn"};

            case ModTypeId::Arlecchino:
                return {"arlecchino"};

            case ModTypeId::Ayaka:
                return {"ayaka"};

            case ModTypeId::AyakaSpringbloom:
                return {"ayakaspringbloom"};

            case ModTypeId::Barbara:
                return {"barbara"};

            case ModTypeId::BarbaraSummertime:
                return {"barbarasummertime"};

            case ModTypeId::Bennett:
                return {"bennett"};

            case ModTypeId::BennettAdventure:
                return {"bennettadventure"};

            case ModTypeId::Charlotte:
                return {"charlotte"};

            case ModTypeId::CharlotteHurlock:
                return {"charlottehurlock"};

            case ModTypeId::CherryHuTao:
                return {"cherryhutao", "hutaocherry"};

            case ModTypeId::Citlali:
                return {"citlali"};

            case ModTypeId::CitlaliWhisperofStars:
                return {"citlaliwhisperofstars"};

            case ModTypeId::Diluc:
                return {"diluc"};

            case ModTypeId::DilucFlamme:
                return {"dilucflamme"};

            case ModTypeId::Fischl:
                return {"fischl"};

            case ModTypeId::FischlHighness:
                return {"fischlhighness"};

            case ModTypeId::Ganyu:
                return {"ganyu"};

            case ModTypeId::GanyuTwilight:
                return {"ganyutwilight"};

            case ModTypeId::HuTao:
                return {"hutao"};

            case ModTypeId::Jean:
                return {"jean"};

            case ModTypeId::JeanCN:
                return {"jeancn"};

            case ModTypeId::JeanSea:
                return {"jeansea"};

            case ModTypeId::Kaeya:
                return {"kaeya"};

            case ModTypeId::KaeyaSailwind:
                return {"kaeyasailwind"};

            case ModTypeId::Keqing:
                return {"keqing"};

            case ModTypeId::KeqingOpulent:
                return {"keqingopulent"};

            case ModTypeId::Kirara:
                return {"kirara"};

            case ModTypeId::KiraraBoots:
                return {"kiraraboots"};

            case ModTypeId::Klee:
                return {"klee"};

            case ModTypeId::KleeBlossomingStarlight:
                return {"kleeblossomingstarlight"};

            case ModTypeId::Lisa:
                return {"lisa"};

            case ModTypeId::LisaStudent:
                return {"lisastudent"};

            // Her mods name their sections after the asset repo's 'TravelerGirl' as often as after her
            case ModTypeId::Lumine:
                return {"lumine", "travelergirl"};

            // The skin's mods in hand (LumineHeaven1-3) name their sections 'LumineSkin...'
            case ModTypeId::LumineHeaven:
                return {"lumineheaven", "lumineskin"};

            case ModTypeId::Mona:
                return {"mona"};

            case ModTypeId::MonaCN:
                return {"monacn"};

            case ModTypeId::Neuvillette:
                return {"neuvillette"};

            case ModTypeId::NeuvilletteMelusent:
                return {"neuvillettemelusent"};

            case ModTypeId::Nilou:
                return {"nilou"};

            case ModTypeId::NilouBreeze:
                return {"niloubreeze"};

            case ModTypeId::Ningguang:
                return {"ningguang"};

            case ModTypeId::NingguangOrchid:
                return {"ningguangorchid"};

            case ModTypeId::Raiden:
                return {"raiden", "shogun"};

            case ModTypeId::Rosaria:
                return {"rosaria"};

            case ModTypeId::RosariaCN:
                return {"rosariacn"};

            case ModTypeId::Shenhe:
                return {"shenhe"};

            case ModTypeId::ShenheFrostFlower:
                return {"shenhefrostflower"};

            case ModTypeId::Xiangling:
                return {"xiangling"};

            case ModTypeId::XianglingCheer:
                return {"xianglingcheer", "xianglingnewyear"};

            case ModTypeId::Xingqiu:
                return {"xingqiu"};

            case ModTypeId::XingqiuBamboo:
                return {"xingqiubamboo"};

            case ModTypeId::Yaoyao:
                return {"yaoyao"};

            // The skin's one mod in hand (YaoyaoBamboo1) names its sections 'YaoYaoRainlit...', after the
            // outfit's in-game name "Rainlit Bamboo Reverie"
            case ModTypeId::YaoyaoBamboo:
                return {"yaoyaobamboo", "yaoyaorainlit"};

            case ModTypeId::Yelan:
                return {"yelan"};

            case ModTypeId::YelanTranquil:
                return {"yelantranquil"};

            // ZZZ (2026-10-27). A ZZMI .ini names its sections after the character, as a GIMI one does.
            case ModTypeId::Miyabi:
                return {"miyabi"};

            // The skin's mods in hand (MiyabiBlossom3-4) name their sections 'MiyabiSkin...'
            case ModTypeId::MiyabiBlossom:
                return {"miyabiblossom", "miyabiskin"};

            // The WuWa ids (Sanhua, SanhuaExorcist) have no keywords EITHER, on purpose: a WWMI
            // .ini names its sections [TextureOverrideComponentN], never after the character, so
            // a section keyword could never classify one. The WuWa half of the classifier goes by
            // the character's vb0 hash under the $\WWMIv1 marker instead (addWuWaModType, fed by
            // GlobalIniClassifiers), which is why its population branch does not ask for keywords.
            // The two target-only ids (RaidenBoss, ArlecchinoBoss) have no keywords: nothing
            // classifies a .ini file AS them, they are only ever what a mod is remapped ONTO.
            default:
                return {};
        }
    }


    void ModTypeIdTools::registerModType(const ModType &modType) {
        // Deliberately the one-element case of the batch below rather than its own copy of the
        // filing rules: the two differ only in how many times the name automaton is rebuilt, and
        // keeping one implementation is what stops them drifting apart.
        registerModTypes({modType});
    }

    void ModTypeIdTools::registerModTypes(const std::vector<ModType> &modTypes) {
        // Accumulated and handed over in one go, because '_nameDFA.add' reconstructs the entire
        // automaton from every name already filed -- see registerModTypes' own doc comment.
        std::unordered_map<std::string, std::unordered_set<int>> names;

        for (const ModType &modType : modTypes) {
            _modTypes.insert_or_assign(modType.modTypeId, modType);

            // Filed in lowercase, and findByName lowercases what it is asked, so a name or alias
            // resolves whatever case it is typed in. The pure-Python 'ModTypes' this mirrors does
            // exactly this -- it builds its DFA from 'modType.name.lower()' and searches with
            // 'txt.lower()' -- and its own --help text promises it: "The names/aliases for the mod
            // types are not case sensitive".
            //
            // Nothing loses the original casing by this: getName and getModType both answer out of
            // '_modTypes', which is keyed by id and holds the ModType as it was registered. The DFA
            // is only ever a lookup FROM text.
            const std::string lowerName = StringTools::toLower(modType.name);
            names[lowerName].insert(modType.modTypeId);
            _nameGameTypeIds[lowerName].insert(modType.gameTypeId);

            for (const std::string &alias : modType.aliases) {
                const std::string lowerAlias = StringTools::toLower(alias);
                names[lowerAlias].insert(modType.modTypeId);
                _nameGameTypeIds[lowerAlias].insert(modType.gameTypeId);
            }
        }

        // Two mod types sharing a name land in one set here, which is the same thing the DFA's own
        // duplicate handler would have produced had they been added one after the other.
        _nameDFA.addMany(names);
    }

    std::optional<ModTypeId> ModTypeIdTools::findByName(const std::string &name, std::optional<GameTypeId> gameTypeId) {
        std::optional<BaseAhoCorasickDFA<std::unordered_set<int>>::KeywordPredicate> pred = std::nullopt;

        if (gameTypeId.has_value()) {
            int gameTypeIdInt = static_cast<int>(*gameTypeId);
            pred = [gameTypeIdInt](const std::string& keyword) -> bool {
                auto it = _nameGameTypeIds.find(keyword);
                return it != _nameGameTypeIds.end() && it->second.count(gameTypeIdInt) == 1;
            };
        }

        // Lowercased and trimmed to match how registerModType filed the keys, and to match the
        // pure-Python 'ModTypes.search(txt.lower().strip())' this stands in for.
        const std::string normalizedName = StringTools::toLower(StringTools::strip(name));

        auto [matchedNamePtr, matchedModTypeIdsPtr] = _nameDFA.getMaximalPtr(normalizedName, pred);

        if (matchedNamePtr == nullptr) {
            return std::nullopt;
        }

        // The DFA's own value is a flat, game-agnostic set of every ModTypeId sharing this
        // name/alias -- narrow it down to the ones whose own registered gameTypeId actually
        // matches (when a filter was given) by cross-referencing '_modTypes'. If more than one
        // ModTypeId still remains, the match is ambiguous -- don't guess.
        std::optional<int> resultModTypeId = std::nullopt;

        for (int candidateModTypeId : *matchedModTypeIdsPtr) {
            if (gameTypeId.has_value()) {
                auto modTypeIt = _modTypes.find(candidateModTypeId);
                if (modTypeIt == _modTypes.end() || modTypeIt->second.gameTypeId != static_cast<int>(*gameTypeId)) {
                    continue;
                }
            }

            if (resultModTypeId.has_value()) {
                return std::nullopt;
            }

            resultModTypeId = candidateModTypeId;
        }

        if (!resultModTypeId.has_value()) {
            return std::nullopt;
        }

        return getEnum(*resultModTypeId);
    }

    void ModTypeIdTools::clear() {
        _modTypes.clear();
        _nameDFA.clear();
        _nameGameTypeIds.clear();

        // Last, so a reader that sees the new generation also sees an already-empty registry.
        ++_generation;
    }


    unsigned long long ModTypeIdTools::generation() {
        return _generation;
    }

}
