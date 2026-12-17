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

#include "AGRemapCore/tools/z3/LogicTools.h"

#include <optional>
#include <stdexcept>

#include "AGRemapCore/model/iftemplate/IfPredPart.h"


namespace AGRemapCore {

    Z3Predicate LogicTools::conditionOf(const std::vector<const Row*>& rows, Z3Context& z3Ctx) {
        std::optional<Z3Predicate> held;
        for (const Row* row : rows) {
            if (!row->condition.has_value()) {
                return Z3Predicate::trueValue(z3Ctx);
            }

            std::optional<Z3Predicate> condition = row->condition;
            if (!condition->belongsTo(z3Ctx)) {
                condition = IfPredPart::reparent(*row->condition, z3Ctx);
                if (!condition.has_value()) {
                    throw std::invalid_argument("Failed to reparent a row's condition into the target Z3Context.");
                }
            }
            held = held.has_value() ? (*held | *condition) : *condition;
        }

        return held.has_value() ? *held : Z3Predicate::falseValue(z3Ctx);
    }


    Z3Predicate LogicTools::conditionOf(const std::vector<Row>& rows, Z3Context& z3Ctx) {
        std::vector<const Row*> pointers;
        pointers.reserve(rows.size());
        for (const Row& row : rows) {
            pointers.push_back(&row);
        }
        return conditionOf(pointers, z3Ctx);
    }


    bool LogicTools::sometimes(const Z3Predicate& predicate) {
        return predicate.isSatisfiable();
    }


    bool LogicTools::always(const Z3Predicate& predicate) {
        return !(!predicate).isSatisfiable();
    }


    bool LogicTools::never(const Z3Predicate& predicate) {
        return !predicate.isSatisfiable();
    }
}
