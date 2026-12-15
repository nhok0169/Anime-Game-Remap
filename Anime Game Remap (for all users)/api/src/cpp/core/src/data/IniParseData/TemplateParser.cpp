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

#include "AGRemapCore/data/IniParseData/TemplateParser.h"

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCreate.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphRemove.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/ResRegCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/ResEdit.h"
#include "AGRemapCore/tools/StringTools.h"

#include <utility>


namespace AGRemapCore {
    TemplateParser::TemplateParser(IniFile* iniFile, std::optional<int> modTypeId, std::vector<ModObj> modObjs):
        MigotoParser<>(nullptr, std::move(modObjs)), ctx_(iniFile, modTypeId) {
        // The context is a member, so it can only be handed to the base after that base is built
        this->setCtx(&ctx_);
        this->setIniFile(iniFile);
    }

    TemplateParser::Classifier& TemplateParser::ownClassifier(std::unique_ptr<Classifier> classifier) {
        classifiers_.push_back(std::move(classifier));
        return *classifiers_.back();
    }

    TemplateParser::GroupEdit& TemplateParser::ownStep(std::unique_ptr<GroupEdit> step) {
        steps_.push_back(std::move(step));
        return *steps_.back();
    }

    BaseResEdit<>& TemplateParser::ownResEdit(std::unique_ptr<BaseResEdit<>> edit) {
        resEdits_.push_back(std::move(edit));
        return *resEdits_.back();
    }

    void TemplateParser::keepAlive(std::shared_ptr<void> object) {
        kept_.push_back(std::move(object));
    }

    TemplateParser::GroupEdit& TemplateParser::addCommandEdit(std::unique_ptr<GroupEdit> step) {
        GroupEdit& owned = ownStep(std::move(step));
        this->commandEdits.push_back(&owned);
        return owned;
    }


    std::vector<std::pair<std::string, GraphCollectRow<>>> TemplateParser::textureOverrides(IniFile& ini) {
        std::vector<std::pair<std::string, GraphCollectRow<>>> result;
        for (const auto& entry : ini.getIfTemplates()) {
            if (entry.second == nullptr) {
                continue;
            }
            const std::optional<std::string> hash = entry.second->firstVal(IniKeywords::Hash);
            if (!hash.has_value()) {
                continue;
            }

            auto graph = ini.sectionGraph(entry.first);
            for (GraphCollectRow<>& row : GraphCollect<>::rowsOf(graph, IniKeywords::This)) {
                if (row.section == entry.first) {
                    result.emplace_back(StringTools::toLower(*hash), std::move(row));
                    break;
                }
            }
        }
        return result;
    }
}
