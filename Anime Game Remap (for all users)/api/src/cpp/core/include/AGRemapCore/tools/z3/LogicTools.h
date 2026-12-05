#ifndef AGRemapCore_LogicTools_H
#define AGRemapCore_LogicTools_H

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

#include <string>
#include <vector>

#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollectRow.h"
#include "AGRemapCore/tools/z3/Z3Context.h"
#include "AGRemapCore/tools/z3/Z3Predicate.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     Predicates over the conditions an .ini's lines hold under: when a set of rows holds (#conditionOf), and whether a
     condition can hold (#sometimes), must hold (#always) or cannot hold (#never) over every state of the .ini's variables
     :raw-html:`<br />` :raw-html:`<br />`

     A row a collect filed with conditions (:cpp:class:`GraphCollect`'s ``withConditions``) carries the condition its
     part runs under. So "does the mod ever bind a diffuse on its body" is
     ``sometimes(conditionOf(GraphCollect::rowsOf(rows, body, "ps-t0"), z3))``, and "does its body always skip the game's
     draw" is ``always(conditionOf(GraphCollect::rowsOf(rows, body, "handling", "skip"), z3))``
     @endrst
     */
    class LogicTools {
        public:
            using Row = GraphCollectRow<std::string, std::string>;

            /**
             * @brief
             @rst
             When some row of 'rows' holds: the OR of their conditions, in 'z3Ctx' (a condition of another context is
             reparented into it). ``true`` when a row has no condition -- it always holds -- and ``false`` when
             'rows' is empty
             @endrst
             *
             * @param rows The rows, eg. what :cpp:func:`GraphCollect::rowsOf` keeps of a collect's rows
             * @param z3Ctx The context the condition is built in
             *
             * @throws std::invalid_argument If a condition cannot be reparented into 'z3Ctx'
             *
             * @return The condition
             */
            static Z3Predicate conditionOf(const std::vector<const Row*>& rows, Z3Context& z3Ctx);

            /**
             * @brief
             @rst
             When some row of 'rows' holds -- see the overload taking pointers
             @endrst
             */
            static Z3Predicate conditionOf(const std::vector<Row>& rows, Z3Context& z3Ctx);

            /**
             * @brief Whether 'predicate' holds in SOME state of its variables (it is satisfiable)
             */
            static bool sometimes(const Z3Predicate& predicate);

            /**
             * @brief Whether 'predicate' holds in EVERY state of its variables (its negation is not satisfiable)
             */
            static bool always(const Z3Predicate& predicate);

            /**
             * @brief Whether 'predicate' holds in NO state of its variables (it is not satisfiable)
             */
            static bool never(const Z3Predicate& predicate);
    };
}

#endif
