#ifndef AGRemapCore_GraphVarFilter_H
#define AGRemapCore_GraphVarFilter_H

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

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "AGRemapCore/model/strategies/iniFixers/GraphEditVariables.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphVarApply.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`GraphVarApply`

     Keeps the items of a list variable that pass a test: the variable #variable holds a list
     (``std::vector<GraphEditVariables::Value>``), and each item is handed to #keep with the values of the variables named
     #filterInputs; the items it keeps, in order, replace the variable :raw-html:`<br />` :raw-html:`<br />`

     A rule of a parse is then one visible step: "a file the mod already binds on the object is not downloaded" is a
     filter of the files variable over the collected rows. A variable that does not exist is left as it is; one that
     holds something other than a list throws when the filter runs. Like :cpp:class:`GraphVarApply`, it runs over a
     parser's variables when the parser files it, or over a fixer's own (#variables) when the edit runs
     @endrst
     */
    class GraphVarFilter: public GraphVarApply {
        public:
            /**
             * @brief
             @rst
             The test of one item: given the item and the values of #filterInputs, in order (``nullptr`` for a variable
             that does not exist), whether the item is kept
             @endrst
             */
            using Keep = std::function<bool(const GraphEditVariables::Value& item, const std::vector<const GraphEditVariables::Value*>& inputs)>;

            /**
             * @brief
             @rst
             A filter over a parser's variables
             @endrst
             *
             * @param variable The name of the list variable filtered
             * @param filterInputs The names of the variables #keep reads, in order
             * @param keep The test of each item
             */
            GraphVarFilter(std::string variable, std::vector<std::string> filterInputs, Keep keep);

            /**
             * @brief
             @rst
             A filter over a fixer's variables, run when the edit runs
             @endrst
             *
             * @param variables The fixer's variables
             * @param variable The name of the list variable filtered
             * @param filterInputs The names of the variables #keep reads, in order
             * @param keep The test of each item
             */
            GraphVarFilter(GraphEditVariables& variables, std::string variable, std::vector<std::string> filterInputs, Keep keep);

            GraphVarFilter(const GraphVarFilter&) = delete;
            GraphVarFilter& operator=(const GraphVarFilter&) = delete;

            /**
             * @brief The name of the list variable filtered (and written)
             */
            std::string variable;

            /**
             * @brief The names of the variables #keep reads, in the order it is given them
             */
            std::vector<std::string> filterInputs;

            /**
             * @brief The test of each item
             */
            Keep keep;

            /**
             * @brief
             @rst
             Filters #variable of the fixer's #variables, when they are given
             @endrst
             */
            GraphGroups& edit(GraphGroups& graphGroups, const ModType* modType, const std::string& modName = "") override;

            /**
             * @brief
             @rst
             Filters #variable of the parse's :cpp:func:`IniParseData::variables`, when no #variables are given
             @endrst
             */
            void fileInto(IniParseData& data) const override;

        private:
            // the filter over 'vars', reading #variable, #filterInputs and #keep as they are when it runs
            void filterIn(GraphEditVariables& vars) const;
    };
}

#endif
