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

#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphVarFilter.h"

#include <stdexcept>
#include <utility>

#include "AGRemapCore/model/strategies/iniParsers/IniParseData.h"


namespace AGRemapCore {
    GraphVarFilter::GraphVarFilter(std::string variable, std::vector<std::string> filterInputs, Keep keep):
        GraphVarApply({}, nullptr, variable), variable(std::move(variable)), filterInputs(std::move(filterInputs)),
        keep(std::move(keep)) {
        inputs.push_back(this->variable);
        inputs.insert(inputs.end(), this->filterInputs.begin(), this->filterInputs.end());
    }

    GraphVarFilter::GraphVarFilter(GraphEditVariables& variables, std::string variable, std::vector<std::string> filterInputs,
                                   Keep keep):
        GraphVarFilter(std::move(variable), std::move(filterInputs), std::move(keep)) {
        this->variables = &variables;
    }

    void GraphVarFilter::filterIn(GraphEditVariables& vars) const {
        if (!keep) {
            return;
        }

        std::vector<std::string> names{variable};
        names.insert(names.end(), filterInputs.begin(), filterInputs.end());
        const std::string& name = variable;
        const Keep& test = keep;
        vars.apply(names, [&name, &test](const std::vector<const GraphEditVariables::Value*>& values)
                -> std::optional<GraphEditVariables::Value> {
            const GraphEditVariables::Value* list = values.front();
            if (list == nullptr) {
                return std::nullopt;
            }
            const auto* items = list->as<std::vector<GraphEditVariables::Value>>();
            if (items == nullptr) {
                throw std::invalid_argument("GraphVarFilter: the variable '" + name + "' does not hold a list");
            }

            const std::vector<const GraphEditVariables::Value*> rest(values.begin() + 1, values.end());
            std::vector<GraphEditVariables::Value> kept;
            for (const GraphEditVariables::Value& item : *items) {
                if (test(item, rest)) {
                    kept.push_back(item);
                }
            }
            return GraphEditVariables::Value::of<std::vector<GraphEditVariables::Value>>(std::move(kept));
        }, variable);
    }

    GraphVarFilter::GraphGroups& GraphVarFilter::edit(GraphGroups& graphGroups, const ModType*, const std::string&) {
        if (variables != nullptr) {
            filterIn(*variables);
        }
        return graphGroups;
    }

    void GraphVarFilter::fileInto(IniParseData& data) const {
        // a filter over variables of its own has already run there (edit)
        if (variables == nullptr) {
            filterIn(data.variables());
        }
    }
}
