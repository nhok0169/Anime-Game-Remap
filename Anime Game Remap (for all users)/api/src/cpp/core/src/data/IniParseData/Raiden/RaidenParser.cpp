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

#include "AGRemapCore/data/IniParseData/Raiden/RaidenParser.h"

#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "AGRemapCore/data/IniFixData/GIMISteps.h"
#include "AGRemapCore/data/IniParseBuilderData.h"
#include "AGRemapCore/data/IniParseData/GIMIParser.h"
#include "AGRemapCore/model/strategies/iniParsers/GIMISectionClassifier.h"
#include "AGRemapCore/model/strategies/iniParsers/MigotoParser.h"


namespace AGRemapCore {
    namespace {
        using Classifier = GIMIParser::Classifier;
        using ModObj = GIMIParser::ModObj;
        using Section = GIMIParser::Section;
        using ContentPart = GIMIParser::ContentPart;

        // Raiden's drawn objects (one ib, three index windows), her blend and her face
        const std::vector<ModObj> Drawn = {{"", "head"}, {"", "body"}, {"", "dress"}};
        const ModObj Blend{"", GIMISteps::BlendObj};
        const ModObj Face{"", GIMISteps::FaceObj};
        const std::string BlendHashKey = "blend_vb";
    }


    /*
     * Raiden's parser (the same as Tools/Misc/Prototypes/raidenList.py's): a GIMIParser whose classifier files a section by
     * her ib's index windows (head, body, dress), her blend's hash and her face diffuse's hash, and no command edits. One
     * section may name several objects (disjointModObjs is off): a mod drawing her whole ib in one section is all three
     */
    IniParseBuilder::Factory IniParseBuilderFuncs::raiden6_1() {
        return [](IniFile* iniFile, std::optional<int> modTypeId) {
            std::vector<ModObj> objs = Drawn;
            objs.push_back(Blend);
            objs.push_back(Face);

            auto parser = std::make_shared<GIMIParser>(iniFile, modTypeId, objs);
            parser->disjointModObjs = false;

            Classifier::IndexModObjs windows;
            for (const ModObj& obj : Drawn) {
                windows.emplace(Classifier::IndexKey(obj.first, obj.second), obj);
            }
            IniParseContext<>* ctx = parser->ctx();
            Classifier* classifier = &parser->ownClassifier(std::make_unique<Classifier>(
                std::unordered_map<std::string, ModObj>{{BlendHashKey, Blend}, {GIMIParser::faceDiffuseHashKey(), Face}},
                ctx->modTypeHashes(),
                std::unordered_map<std::string, Classifier::IndexModObjs>{{GIMIParser::ibHashKey(), std::move(windows)}},
                ctx->modTypeIndices(), ctx->version()));
            parser->objTargetFuncs.emplace_back([classifier](MigotoParser<>&, const std::string& name, Section* section, bool,
                                                             ContentPart*, const GIMIParser::Colouring* kvps) {
                return kvps == nullptr ? std::vector<ModObj>() : classifier->classify(name, section, *kvps);
            });
            return std::shared_ptr<BaseIniParser<>>(parser);
        };
    }


    IniParseBuilder::Factory RaidenParser::v6_1() {
        return IniParseBuilderFuncs::raiden6_1();
    }
}
