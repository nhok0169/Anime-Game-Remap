#ifndef AGRemapCore_GraphVarApply_H
#define AGRemapCore_GraphVarApply_H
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

#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "AGRemapCore/model/strategies/iniFixers/GraphEditVariables.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/BaseIniGraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniParsers/IParseResult.h"


namespace AGRemapCore {
    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`BaseIniGraphGroupEdit` and :cpp:class:`IParseResult`

     Makes a variable of the parse from others: when the parser files it, the variables named #inputs of the parser's
     :cpp:func:`IniParseData::variables` are handed to #fn, and what it returns replaces the variable #into -- see
     :cpp:func:`GraphEditVariables::apply` :raw-html:`<br />` :raw-html:`<br />`

     Put it in :cpp:member:`MigotoParser::commandEdits` after the edits
     that file its inputs (a :cpp:class:`GraphCollect` files its rows in the variable named after it). It changes no
     graph; it reads only variables, so anything a graph says is collected into one first.

     In a FIXER's list, give it the fixer's own :cpp:class:`GraphEditVariables` (#variables): the function then runs
     when the edit does, over those variables, so a decision of the fix is a step of its list that the edits after it
     read
     @endrst
     */
    class GraphVarApply: public BaseIniGraphGroupEdit<>, public IParseResult {
        public:
            /**
             * @brief Constructs the edit
             *
             * @param inputs See #inputs
             * @param fn See #fn
             * @param into See #into
             */
            GraphVarApply(std::vector<std::string> inputs, GraphEditVariables::Apply fn, std::string into);

            /**
             * @brief Constructs the edit for a fixer's list, over 'variables'
             * @param variables See #variables
             * @param inputs See #inputs
             * @param fn See #fn
             * @param into See #into
             */
            GraphVarApply(GraphEditVariables& variables, std::vector<std::string> inputs, GraphEditVariables::Apply fn,
                          std::string into);

            /**
             * @brief
             @rst
             The variables a fixer's list keeps, which the edit applies #fn over when it runs; ``nullptr`` (the
             default) for a parser's, where the parser files it (:cpp:func:`fileInto`)
             @endrst
             */
            GraphEditVariables* variables = nullptr;

            /**
             * @brief The names of the variables read, in the order #fn is given them
             */
            std::vector<std::string> inputs;

            /**
             * @brief The function making the new value of #into -- see :cpp:type:`GraphEditVariables::Apply`
             */
            GraphEditVariables::Apply fn;

            /**
             * @brief The name of the variable written
             */
            std::string into;

            /**
             * @brief Changes no graph: applies #fn over #variables, when there are any
             *
             * @param graphGroups The groups of graphs
             * @param modType Unused
             * @param modName Unused
             *
             * @return 'graphGroups', unchanged
             */
            GraphGroups& edit(GraphGroups& graphGroups, const ModType* modType, const std::string& modName = "") override;

            /**
             * @brief Applies #fn to the variables of 'data' -- see this class's own description. Nothing when the edit has
             *    #variables of its own, where #edit has applied it
             *
             * @param data The parser's data
             */
            void fileInto(IniParseData& data) const override;

            /**
             * @brief
             @rst
             The edit for a function of TYPED inputs: each variable of 'inputs' reaches 'fn' as the type of its
             parameter (``In...``, in order) -- a missing variable, or one of another type, as a default-made one -- and
             what 'fn' returns is #into's new value; a ``std::optional`` result of ``std::nullopt`` leaves #into as it was.
             What :cpp:type:`GraphEditVariables::Apply` asks, without unpacking each input by hand
             @endrst
             *
             * @tparam In The inputs' types, in the order of 'inputs'
             * @param inputs See #inputs
             * @param fn The function of the inputs
             * @param into See #into
             *
             * @return The edit
             */
            template <typename... In, typename Fn>
            static std::unique_ptr<GraphVarApply> of(std::vector<std::string> inputs, Fn fn, std::string into) {
                GraphEditVariables::Apply apply = [fn = std::move(fn)](const std::vector<const GraphEditVariables::Value*>& values) {
                    return result(applied<In...>(fn, values, std::index_sequence_for<In...>{}));
                };
                return std::make_unique<GraphVarApply>(std::move(inputs), std::move(apply), std::move(into));
            }

        private:
            template <typename T>
            static const T& input(const std::vector<const GraphEditVariables::Value*>& values, std::size_t i) {
                static const T none{};
                const T* found = i < values.size() && values[i] != nullptr ? values[i]->template as<T>() : nullptr;
                return found == nullptr ? none : *found;
            }

            template <typename... In, typename Fn, std::size_t... I>
            static auto applied(const Fn& fn, const std::vector<const GraphEditVariables::Value*>& values, std::index_sequence<I...>) {
                return fn(input<In>(values, I)...);
            }

            template <typename T>
            static std::optional<GraphEditVariables::Value> result(std::optional<T> value) {
                return value.has_value() ? std::optional<GraphEditVariables::Value>(GraphEditVariables::Value::of<T>(std::move(*value))) : std::nullopt;
            }

            template <typename T>
            static std::optional<GraphEditVariables::Value> result(T value) {
                return GraphEditVariables::Value::of<T>(std::move(value));
            }
    };
}

#endif
