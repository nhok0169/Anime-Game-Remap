#ifndef AGRemapCore_Z3Predicate_H
#define AGRemapCore_Z3Predicate_H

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
#include <string>

#include "AGRemapCore/tools/Ranges.h"
#include "AGRemapCore/tools/z3/Z3Context.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     An opaque wrapper around a boolean-sorted `Z3`_ expression (``z3::expr``) :raw-html:`<br />`
     :raw-html:`<br />`

     Produced by :cpp:func:`IfPredZ3Generator::generate`. Like :cpp:class:`Z3Context`, this class
     never exposes any `Z3`_ type in its own header -- the real ``z3::expr`` lives behind a pimpl
     (:cpp:class:`Impl`, defined only in this class's own ``.cpp``)
     @endrst
     */
    class Z3Predicate {
        public:

            ~Z3Predicate();

            Z3Predicate(const Z3Predicate&);
            Z3Predicate& operator=(const Z3Predicate&);

            Z3Predicate(Z3Predicate&&) noexcept;
            Z3Predicate& operator=(Z3Predicate&&) noexcept;

            /**
             * @brief The predicate rendered as a `Z3`_ SMT-LIB2 expression string (the same text
             *      ``z3::expr::to_string()`` would produce)
             *
             * @return The string form of the predicate
             */
            std::string toString() const;

            /**
             * @brief
             @rst
             Logical AND with another predicate :raw-html:`<br />` :raw-html:`<br />`

             Both predicates must belong to the same :cpp:class:`Z3Context` (see #belongsTo) --
             combining predicates from two different contexts is a `Z3`_-level precondition
             violation (only checked via ``assert`` in `Z3`_'s own C++ API, so it is **not**
             guaranteed to throw in a release build -- callers that cannot already guarantee a
             shared context must check #belongsTo/#sameContext first, or reparent one side via
             :cpp:func:`IfPredPart::reparent`)
             @endrst
             *
             * @param other The predicate to combine with
             *
             * @return The combined predicate, in this predicate's own context. A side that is literally ``true``
             *      is left out, and a side that is literally ``false`` is the result -- so an ``else`` branch's
             *      condition, the earlier branches negated AND the ``else``'s own ``true``, is the negation alone
             */
            Z3Predicate operator&(const Z3Predicate& other) const;

            /**
             * @brief
             @rst
             Logical OR with another predicate -- see #operator& for the same-context precondition
             @endrst
             *
             * @param other The predicate to combine with
             *
             * @return The combined predicate, in this predicate's own context. A side that is literally ``false``
             *      is left out, and a side that is literally ``true`` is the result
             */
            Z3Predicate operator|(const Z3Predicate& other) const;

            /**
             * @brief Logical negation of this predicate
             *
             * @return The negated predicate, in this predicate's own context
             */
            Z3Predicate operator!() const;

            /**
             * @brief
             @rst
             A simplified, logically-equivalent form of this predicate (`Z3`_'s own
             ``z3::expr::simplify()``) :raw-html:`<br />` :raw-html:`<br />`
             @endrst
             *
             * @return The simplified predicate
             */
            Z3Predicate simplify() const;

            /**
             * @brief
             @rst
             A simplified, logically-equivalent form of this predicate that a PERSON has to read --
             `Z3`_'s ``propagate-values`` followed by ``ctx-solver-simplify`` :raw-html:`<br />`
             :raw-html:`<br />`

             \\ref simplify is a local rewriter and leaves an ``if``/``else if`` chain's accumulated
             condition exactly as it found it: branch *n* of such a chain reads
             ``x != 0 AND x != 1 AND ... AND x == n``, and a merged mod with two hundred variants
             writes a hundred and ninety-nine negations into the ``.ini`` for its last one. This one
             answers ``x == n`` -- propagating the equality evaluates the negations away in one
             rewriting pass, with no solver call and in well under a second at that size.

             .. note::
                ``ctx-solver-simplify`` on its own does NOT do this, which is worth knowing before
                reaching for the name that sounds right: it drops ONE of the eleven negations of a
                twelve-way chain. It runs here as the second step, for what propagation cannot reach

             .. note::
                Deliberately not ``solve-eqs``, which eliminates the variable instead of simplifying
                around it and answers ``x == 11`` with an empty goal. Sound for asking whether
                something is satisfiable, useless for writing a condition back into a mod
             @endrst
             *
             * @return The simplified predicate
             */
            Z3Predicate solverSimplify() const;

            /**
             * @rst
             * This predicate with 'variable' set to 'value', simplified :raw-html:`<br />` :raw-html:`<br />`
             *
             * What a condition says in the one state where the variable holds that value: eg. a mod binds a texture under
             * ``if vs == 1718.3``, its own ``filter_index`` on the shader of a pass, and a fix that draws that part on another
             * character's pass asks what the binding's condition is on that pass -- ``vs`` set to ``1718.3``. A predicate that
             * does not read the variable comes back as it is (simplified)
             * @endrst
             *
             * @param variable The variable, spelled as a condition spells it (``vs``, ``$swapvar``: `Z3`_ names are
             *      case-sensitive)
             *
             * @param value The value, as an ``.ini`` writes a number (``1718.3``, ``2``)
             *
             * @return The predicate
             */
            Z3Predicate withValue(const std::string& variable, const std::string& value) const;

            /**
             * @brief
             @rst
             Whether this predicate is satisfiable -- ie. whether some assignment of its free
             variables makes it evaluate to ``true``, checked via a real ``z3::solver`` :raw-html:`<br />`
             :raw-html:`<br />`
             @endrst
             *
             * @return Whether this predicate is satisfiable
             */
            bool isSatisfiable() const;

            /**
             * @brief
             @rst
             Whether 'other' belongs to the same :cpp:class:`Z3Context` as this predicate (a plain
             identity check on the underlying ``z3::context``, not a check of logical equivalence)
             @endrst
             *
             * @param other The predicate to compare against
             *
             * @return Whether both predicates share the same underlying `Z3`_ context
             */
            bool sameContext(const Z3Predicate& other) const;

            /**
             * @brief
             @rst
             Whether this predicate belongs to 'ctx' (a plain identity check on the underlying
             ``z3::context``)
             @endrst
             *
             * @param ctx The context to compare against
             *
             * @return Whether this predicate belongs to 'ctx'
             */
            bool belongsTo(const Z3Context& ctx) const;

            /**
             * @brief The literal ``true`` predicate, in the given `Z3`_ context
             *
             * @param ctx The context the returned predicate will belong to
             *
             * @return The literal ``true`` predicate
             */
            static Z3Predicate trueValue(Z3Context& ctx);

            /**
             * @brief The literal ``false`` predicate, in the given `Z3`_ context
             *
             * @param ctx The context the returned predicate will belong to
             *
             * @return The literal ``false`` predicate
             */
            static Z3Predicate falseValue(Z3Context& ctx);

            /**
             * @brief
             @rst
             That 'variable' holds one of 'values', with the fewest comparisons :raw-html:`<br />` :raw-html:`<br />`

             'values' is read as its runs of consecutive integers. A run of three or more values is a range,
             ``variable >= a && variable <= b``; a run of one or two is its equalities (``variable == a``, two
             comparisons either way); the runs are ORed. A `Z3`_ variable of an ``.ini`` condition is a real number,
             so a predicate with any range also says the variable is an integer -- without that, ``0 <= $x <= 11``
             would let ``$x`` be ``0.5``, a value none of the equalities of an ``if`` chain covers. A run unbounded on
             one side is ``variable >= a`` (or ``<= b``).

             ``{0, 1, 2, 3}`` is ``0 <= $x <= 3``; ``{0, 1, 2, 5, 6, 7}`` is ``(0 <= $x <= 2) || (5 <= $x <= 7)``;
             ``{0, 2, 4, 6, 8}`` is five equalities. No values is ``false``; every value is ``true``
             @endrst
             *
             * @param ctx The context the returned predicate will belong to
             *
             * @param variable The variable, spelled as a condition spells it (``$swapvar``: `Z3`_ names are
             *      case-sensitive, so ``$SwapVar`` is another variable)
             *
             * @param values The values
             *
             * @return The predicate
             */
            static Z3Predicate valuesOf(Z3Context& ctx, const std::string& variable, const Ranges<long long>& values);

            /**
             * @brief The real, hidden implementation for this class (holds the actual, boolean-sorted
             *      ``z3::expr``) -- only ever defined/accessed from within the small set of ``.cpp``
             *      files that are allowed to know about `Z3`_ directly (this class's own ``.cpp``,
             *      :cpp:class:`IfPredZ3Generator`'s/:cpp:class:`Z3IfPredGenerator`'s, and
             *      :cpp:class:`IfPredPart`'s)
             */
            class Impl;

        private:
            explicit Z3Predicate(std::unique_ptr<Impl> impl);

            std::unique_ptr<Impl> impl_;

            Impl& impl();
            const Impl& impl() const;

            friend class IfPredZ3Generator;
            friend class Z3IfPredGenerator;

            // IfPredPart needs to build a literal 'true' Z3Predicate directly for
            // IfPredPartType::Else (no parse tree to run through IfPredZ3Generator for that
            // trivial case).
            friend class IfPredPart;

            // Test/debug-only construction hook, defined in the private (never-installed)
            // Z3Internal.h -- lets a core/tests/ verification harness hand-build a Z3Predicate
            // directly from an arbitrary already-boolean expr (wrapped in an Impl, so this
            // declaration itself still never needs to name any real Z3 type), without opening up
            // the constructor to any real (non-test) caller. See Z3Internal.h's own comment.
            friend Z3Predicate makeZ3PredicateForTesting(std::unique_ptr<Impl> impl);

            // Test/debug-only access hook -- lets a core/tests/ verification harness reach the
            // real z3::expr (eg. to build a z3::solver directly for a semantic-equivalence
            // check), without opening up #impl to any real (non-test) caller.
            friend const Impl& getZ3PredicateImplForTesting(const Z3Predicate& predicate);
    };
}

#endif
