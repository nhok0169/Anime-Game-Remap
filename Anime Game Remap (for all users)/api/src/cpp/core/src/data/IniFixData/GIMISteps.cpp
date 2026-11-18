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

#include "AGRemapCore/data/IniFixData/GIMISteps.h"

#include <algorithm>
#include <map>
#include <optional>
#include <tuple>
#include <unordered_set>

#include "AGRemapCore/constants/IniGraphModObjKeywords.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/constants/RegDelimitedAddMode.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/strategies/ModType.h"
#include "AGRemapCore/model/strategies/iniFixers/GIMIObjPartFilter.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/GraphRename.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegDelimitedAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegFillMissing.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegSurroundedAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCreate.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupPartEdits.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/IterGraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/ResRegCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/FileDownloadEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/PositionEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/TexEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/VGRemapBlendEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegAssetRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegNewVals.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegRemove.h"
#include "AGRemapCore/model/strategies/iniParsers/BaseIniParser.h"
#include "AGRemapCore/model/strategies/iniParsers/GIMIParser.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseData.h"
#include "AGRemapCore/tools/StringTools.h"


namespace AGRemapCore {
    namespace {
        using Collector = ResRegCollect<>;
        using EachGroup = IterGraphGroupEdit<>;
        using GraphId = BaseIniGraphGroupEdit<>::GraphId;

        // an edit the step borrows, owned by the fixer
        template <typename T>
        T* keep(TemplateFixer& fixer, std::unique_ptr<T> object) {
            T* raw = object.get();
            fixer.keepAlive(std::shared_ptr<T>(std::move(object)));
            return raw;
        }
    }


    GIMISteps::Step* GIMISteps::declareDownloads(TemplateFixer& fixer) {
        // read when the step runs: the parser has filed them by then
        auto step = std::make_unique<EachGroup>([&fixer](std::size_t group, EachGroup::GraphGroups&) {
            EachGroup::GroupEdits edits;
            const auto* parser = fixer.getParser();
            const auto* downloads = parser == nullptr ? nullptr
                                  : parser->parseData().variables().find<std::vector<Download>>(DownloadsVar);
            if (group != 0 || parser == nullptr) {
                return edits;
            }

            for (const Download& download : downloads == nullptr ? std::vector<Download>{} : *downloads) {
                FileDownloadCreate<>::File file;
                file.keys = download.keys;
                file.file = download.file;
                file.url = download.url;
                auto* create = keep(fixer, std::make_unique<FileDownloadCreate<>>(
                    GraphId(0, IniGraphModObjKeywords::Download, download.name),
                    std::unordered_map<std::string, FileDownloadCreate<>::File>{{download.resource, std::move(file)}},
                    TemplateFixer::resEditConfig()));

                const GraphId src(0, download.obj.first, download.obj.second);
                auto collect = std::make_unique<Collector>();
                collect->srcRegs = {{src, download.reg}};
                collect->resEdits = {{"download", create}};
                collect->resPredicates[src] = [resource = download.resource](const std::string&, const std::string& val,
                                                                             const Collector::IterData&) {
                    return StringTools::strip(val) == resource;
                };
                edits.borrowed.push_back(keep(fixer, std::move(collect)));
            }

            // then the mod's own files the parser bound and no section declares
            const auto* refs = parser->parseData().variables().find<std::vector<Ref>>(RefsVar);
            for (const Ref& ref : refs == nullptr ? std::vector<Ref>{} : *refs) {
                TemplateFixer::Section* section = keep(fixer, TemplateFixer::makeSection(ref.name, ref.keys));
                auto create = std::make_unique<GraphCreate<>>(GraphId(0, IniGraphModObjKeywords::Download, ref.name), nullptr);
                create->runConfig = TemplateFixer::sectionRunConfig();
                create->sectionsOf = [section](std::size_t group) {
                    return group == 0 ? std::vector<TemplateFixer::Section*>{section} : std::vector<TemplateFixer::Section*>{};
                };
                edits.borrowed.push_back(keep(fixer, std::move(create)));
            }
            return edits;
        });
        step->name = "declareDownloads";
        return keep(fixer, std::move(step));
    }



    std::optional<std::vector<std::pair<std::string, std::string>>> GIMISteps::parsedResource(
            const IniParseData& data, const std::string& resource) {
        if (const auto* downloads = data.variables().find<std::vector<Download>>(DownloadsVar)) {
            for (const Download& download : *downloads) {
                if (download.resource == resource) {
                    std::vector<std::pair<std::string, std::string>> keys{{IniKeywords::Filename, download.file}};
                    keys.insert(keys.end(), download.keys.begin(), download.keys.end());
                    return keys;
                }
            }
        }
        if (const auto* refs = data.variables().find<std::vector<Ref>>(RefsVar)) {
            for (const Ref& ref : *refs) {
                if (ref.name == resource) {
                    return ref.keys;
                }
            }
        }
        return std::nullopt;
    }
}
