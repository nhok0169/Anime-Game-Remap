#ifndef AGRemapCore_RegDelimitedAdd_H
#define AGRemapCore_RegDelimitedAdd_H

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
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/RegDelimitedAddMode.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/BaseIniGraphEdit.h"


namespace AGRemapCore {

    class IniFile;
    class ModType;

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`BaseIniGraphEdit`

     Adds a `KVP`_ into some caller/callee graph of :cpp:class:`IniSectionGraph` **exactly once
     per delimiter-free stretch of every execution path** -- or, in
     :cpp:enumerator:`RegDelimitedAddMode::PerPath`, at most once per execution path (and once on
     every path, except the shapes listed at the end)
     :raw-html:`<br />` :raw-html:`<br />`

     Read :cpp:enum:`RegDelimitedAddMode` before choosing: an addition whose effect ACCUMULATES
     (GIMI's ``NNFix`` / ``ORFix``, which re-slot the ``ps-t`` registers and so undo themselves when
     called twice) needs ``PerPath``, and the segment rule below silently renders every second draw
     of a multi-draw `section`_ unfixed :raw-html:`<br />` :raw-html:`<br />`

     The rest of this description is the ``PerSegment`` rule; ``PerPath``'s is at the end
     :raw-html:`<br />` :raw-html:`<br />`

     Cut every execution path through the graph at each accepted occurence of a register in
     \ref delimiterRegs. That leaves `segments`: from the start of the path to its first
     delimiter, from each delimiter to the next, and from the last delimiter to the end of the
     path. This edit places \ref additions so that **every segment of every path contains it
     exactly once, as late as possible**, which it does with two placement rules:

     1. immediately before every accepted delimiter occurence, in every part, and
     2. at the end of every `path-terminal` part -- a part after which nothing more executes on
        its path (its :cpp:func:`CallGraph::exitNodeOf` node has no successor: a part a path through
        a `section`_ no other section ``run``\\s can end at -- its last part, or one an ``if`` with no
        ``else`` at its end can be skipped from)

     Both are exact by construction. A pre-delimiter insertion is followed on every path by its
     own delimiter, so it can only ever sit in a segment that ends at that delimiter; a path-end
     insertion has nothing after it, so a path crosses at most one, and every path crosses exactly
     one. No `fixpoint iteration`_, no once-per-window claiming: the whole edit is one walk
     :raw-html:`<br />` :raw-html:`<br />`

     The motivating case is a texture fix (``NNFix``/``ORFix``) that must be issued right before
     every ``drawindexed`` it applies to, and issued once more -- but never twice in a row -- at the
     end of a path that renders nothing:

     .. code-block:: ini

        a = 1
        if $x == 2
           insertion = NNFix      ; before the draw
           drawindexed = a
        else
          foo = 2                 ; nothing here -- the shared end below covers this path
        endif
        b = 3
        insertion = NNFix         ; once, at the end of both paths

     .. note::
        Do not reach for :cpp:class:`RegSurroundedAdd` for this rule -- that edit inserts once per
        `surrounded` **window** across the graph, so two delimiters in sequence get a single
        insertion before the last of them, and no combination of its options reproduces the
        per-segment invariant above

     .. note::
        ``run =`` is modeled as `call-with-return`_: the end of a called `section`_ is not a path
        end, its caller continues afterwards, so the trailing insertion lands in the caller. The
        one case this cannot get exactly right is a `section`_ that is **both** a root and a
        ``run`` target: its end is a path end when reached directly but not when called, and a
        single physical position cannot serve both. Such a section gets **no** trailing insertion
        -- by choice, this edit never doubles the addition, at the cost of missing it on that
        section's direct path. Real mods do not ``run`` their hash-triggered sections, so this does
        not arise in practice

     A \ref BaseIniGraphEdit::PartFilter given to \ref edit gates each candidate position on its
     own (a position the filter's ranges do not contain is simply skipped, never relocated), so a
     filter that excludes the only valid position of a segment breaks the invariant for that
     segment -- the filter is the caller's statement that the part must not be touched there
     :raw-html:`<br />` :raw-html:`<br />`

     **The** ``PerPath`` **rule.** Only the FIRST segment of each path is given the addition, so a
     path receives it once however many times it delimits. The position is still as late as
     possible, which is the frontier of the region no delimiter can have executed before. The unit
     is a STEP of a part: a part that ``run``\\s `section`_\\s IN the graph is split at each such call,
     its steps run in order with each callee in between (the step before a call leads into the
     callee, the callee's last parts return into the step after it); a ``run`` to a list outside the
     graph, or to one no path through which delimits (a list that only binds), splits nothing -- it
     is a plain line of its part.

     1. a step that can be reached with nothing delimited yet, **on every path that reaches it**, is
        a candidate -- the candidates form a prefix of the graph, and every path leaves that prefix
        exactly once;
     2. a candidate holding a delimiter takes the addition immediately before its FIRST one;
     3. a candidate holding none takes it at its END (for a step before a call, just before that
        ``run``), but only when it has to -- when it is a path end, or when a way on is NOT a
        candidate and either some path through it still delimits or the candidate has no way on that
        IS one (a way on made dirty only by OTHER paths joining it, with a clean way on beside it,
        needs nothing here);
     4. otherwise it defers to what follows, and once a step has taken the addition everything
        reachable from it is covered: a step that SOME path reaches with the addition already placed
        takes none, and hands it back to each step leading into it that no path has served yet, which
        takes it at its end (a list called from inside one root's skippable ``if``, which that root's
        header serves, and from a second root, which takes it just before its ``run``). A step the
        part filter refuses takes none, and a path whose only serving position the filter refuses
        takes none either: the addition is never moved past it.

     Rule 3 places by draws, not bindings: a part before an ``if`` with no ``else`` whose branch
     binds and draws, followed by a draw after the ``endif``, serves both paths and takes the
     addition -- before the branch's binding. That holds inline in a `section`_ and in a called list
     whose first part runs on every path. Only the step before a call into a list a path can run
     NONE of (the list starts with the ``if``) is refused: there the branches take the addition
     after their own bindings, which is what every merged master's ``CommandList`` needs, and the
     path that skips the list is the first limit below.

     So a draw between two calls takes the addition when the list before it drew nothing, the
     second of two lists that both draw takes none, a list a part calls twice is served once,
     before the first call (and so before the list's own binding: this mode reads no bindings), and
     a list that only binds, called before a draw, leaves the addition right before the draw.

     This edit never doubles the addition -- except on a ``run`` cycle through lists that delimit
     nothing, which recurses without end, so an addition on it runs once a pass -- and these shapes
     get NONE on some path, each because no single position serves that path without serving
     another twice or before its binding:

     - a callee a path can run none of (an ``if`` chain with no ``else``), followed by a delimiter in
       the caller -- or a root `section`_'s leading ``if`` followed by one: the skipping path's only
       position is before the ``run`` (or the ``if``), which on the branch's path is before the
       branch's binding and before the addition the branch takes;
     - a root `section`_ that is also a ``run`` target: on the path that calls it a delimiter has
       already executed, so its draw is not in the clean region of every path reaching it, and its
       direct path gets none;
     - a list that calls itself (or lists that call each other) before it delimits, entered from no
       step outside the cycle: a position a path reaches twice runs once per pass (a caller outside
       the cycle takes the addition before its ``run``, by rule 4);
     - a path whose only serving position the part filter refuses (rule 4).

     Rule 3 is what a `section`_ whose draws are all inside INDEPENDENT ``if`` blocks needs -- there
     is no position inside the blocks that serves the paths through the other blocks, so the
     addition lands at the end of the header content, which is exactly where a mod author writes it
     by hand. Rule 4 is what stops that same `section`_ from also taking one inside each block
     :raw-html:`<br />` :raw-html:`<br />`

     \ref pathEndOnlyWhenUndelimited is IGNORED in this mode: "once at the end of a path that never
     delimits" is what rules 1-3 already do
     @endrst
     */
    template <typename K = std::string, typename V = std::string, typename KeyHash = std::hash<K>, typename KeyEqual = std::equal_to<K>>
    class RegDelimitedAdd: public BaseIniGraphEdit<K, V, KeyHash, KeyEqual> {
        public:

            using Base = BaseIniGraphEdit<K, V, KeyHash, KeyEqual>;

            using Graph = typename Base::Graph;

            using PartFilter = typename Base::PartFilter;

            using IterData = typename Base::IterData;

            using OrderRanges = typename Base::OrderRanges;

            using KeySet = typename Base::KeySet;

            using ContentPart = typename Graph::ContentPart;

            using CallGraphType = typename Graph::CallGraphType;

            using Node = typename CallGraphType::Node;

            /**
             * @brief Hasher for \ref Node
             */
            using NodeHash = typename CallGraphType::NodeHash;

            /**
             * @brief
             @rst
             The predicate for which particular occurence of a delimiter register to accept, taking
             in the value of the occurence -- an **empty** function accepts any value (the same
             convention as :cpp:type:`RegSurroundedAdd::Predicate`)
             @endrst
             */
            using Predicate = std::function<bool(const V&)>;

            /**
             * @brief
             @rst
             The registers that delimit the segments -- the keys are register names, the values
             are their \ref Predicate (empty accepts any value); same format as
             :cpp:type:`RegSurroundedAdd::RegMap`
             @endrst
             */
            using RegMap = std::unordered_map<K, Predicate, KeyHash, KeyEqual>;

            /**
             * @brief The list of `KVP`_ entries an edit adds -- same shape as :cpp:type:`RegSurroundedAdd::Additions`
             */
            using Additions = std::vector<std::pair<K, V>>;

            /**
             * @brief
             @rst
             The `KVP`_ entries to add. All of them land together at each chosen position, as
             consecutive lines in this order -- an empty list makes the edit a no-op
             @endrst
             */
            Additions additions;

            /**
             * @brief
             @rst
             The registers whose accepted occurences cut every execution path into the segments
             \ref additions is added exactly once into (eg. ``drawindexed`` and
             ``drawindexedinstanced``, each with an empty \ref Predicate) :raw-html:`<br />`
             :raw-html:`<br />`

             Empty is allowed and means every path is a single segment: \ref additions is added
             once at the end of every path and nowhere else
             @endrst
             */
            RegMap delimiterRegs;

            /**
             * @brief
             @rst
             The registers whose accepted occurences START A NEW GENERATION -- only read in
             :cpp:enumerator:`RegDelimitedAddMode::PerBindingGeneration` :raw-html:`<br />`
             :raw-html:`<br />`

             The addition covers everything from one of these until the next delimiter consumes it;
             another occurence after that delimiter is a new generation needing its own addition.
             For the fix libraries these are the texture registers (``ps-t0``, ``ps-t1``, ...),
             because re-binding one is what makes an earlier ``NNFix`` / ``ORFix`` no longer apply
             :raw-html:`<br />` :raw-html:`<br />`

             Empty means one generation per path, which makes
             :cpp:enumerator:`RegDelimitedAddMode::PerBindingGeneration` behave as
             :cpp:enumerator:`RegDelimitedAddMode::PerPath`
             @endrst
             */
            RegMap invalidatorRegs;

            /**
             * @brief
             @rst
             The registers whose accepted occurences mean the current generation ALREADY HAS the
             addition -- only read in
             :cpp:enumerator:`RegDelimitedAddMode::PerBindingGeneration` :raw-html:`<br />`
             :raw-html:`<br />`

             What a mod wrote for itself. A `section`_ carried from a mod may already call the fix
             library over its own bindings, and that call is the author's placement: keeping it and
             adding none is right, adding one beside it is the double call this mode exists to
             avoid. Occurences of \ref additions' own keys are NOT treated this way automatically,
             since an addition is not always something a mod can supply
             @endrst
             */
            RegMap coveredRegs;

            /**
             * @brief
             @rst
             Whether the end-of-path addition is made only when the path never delimits at all
             :raw-html:`<br />` :raw-html:`<br />`

             ``false`` (the default) is the plain segment rule: every delimiter-free segment holds
             the addition, the last one -- from the final delimiter to the end of the path --
             included.

             ``true`` drops that final segment, giving "before every delimiter, **or** once at the
             end if there is no delimiter anywhere on the path". That is what the mandatory fix
             libraries want: NNFix and ORFix belong immediately before each draw, and a call after
             the last draw is a surplus one that ORFix would use to swap the diffuse and lightmap
             registers back. A graph with no draw call at all still gets its single addition, which
             is what places NNFix on a character whose fix does not move the draw call.
             A part's end has delimited when SOME path reaching it delimited: a branch that runs a list
             which draws has delimited, and the ``else`` beside it that only rebinds has not, so it still
             takes its addition at its end -- but a part after the two branches rejoin counts as
             delimited, and takes none. A list called from several paths counts as delimited for all of
             them once one of them has delimited before calling it :raw-html:`<br />` :raw-html:`<br />`

             **Default**: ``false``
             @endrst
             */
            bool pathEndOnlyWhenUndelimited = false;

            /**
             * @brief
             @rst
             How many times one execution path gets \ref additions -- see
             :cpp:enum:`RegDelimitedAddMode`, and prefer
             :cpp:enumerator:`RegDelimitedAddMode::PerPath` for any addition whose effect
             accumulates :raw-html:`<br />` :raw-html:`<br />`

             **Default**: :cpp:enumerator:`RegDelimitedAddMode::PerSegment`
             @endrst
             */
            RegDelimitedAddMode mode = RegDelimitedAddMode::PerSegment;

            /**
             * @brief Constructs a new delimiter-keyed adding edit
             *
             * @param additions The `KVP`_ entries to add, in order
             * @param delimiterRegs The registers that delimit the segments
             * @param pathEndOnlyWhenUndelimited
             @rst
             Whether to make the end-of-path addition only on a path that never delimits -- see
             \ref pathEndOnlyWhenUndelimited. Ignored when 'mode' is
             :cpp:enumerator:`RegDelimitedAddMode::PerPath` :raw-html:`<br />` :raw-html:`<br />`

             **Default**: ``false``
             @endrst
             * @param mode
             @rst
             How many times one execution path gets the addition -- see \ref mode
             :raw-html:`<br />` :raw-html:`<br />`

             **Default**: :cpp:enumerator:`RegDelimitedAddMode::PerSegment`
             @endrst
             * @param invalidatorRegs
             @rst
             The registers that START A NEW GENERATION -- see \ref invalidatorRegs. Only read when
             'mode' is :cpp:enumerator:`RegDelimitedAddMode::PerBindingGeneration`
             :raw-html:`<br />` :raw-html:`<br />`

             **Default**: none, which makes that mode behave as
             :cpp:enumerator:`RegDelimitedAddMode::PerPath`
             @endrst
             * @param coveredRegs
             @rst
             The registers whose occurence means a generation already HAS the addition -- see
             \ref coveredRegs. Only read when 'mode' is
             :cpp:enumerator:`RegDelimitedAddMode::PerBindingGeneration` :raw-html:`<br />`
             :raw-html:`<br />`

             **Default**: none, so nothing a mod wrote is taken for the addition
             @endrst
             */
            explicit RegDelimitedAdd(Additions additions = {}, RegMap delimiterRegs = {},
                                      bool pathEndOnlyWhenUndelimited = false,
                                      RegDelimitedAddMode mode = RegDelimitedAddMode::PerSegment,
                                      RegMap invalidatorRegs = {}, RegMap coveredRegs = {});

            /**
             * @brief
             @rst
             Retrieves the insertion order indices of 'part' that sit **immediately before** each
             accepted occurence of a register in \ref delimiterRegs, ascending and without
             duplicates :raw-html:`<br />` :raw-html:`<br />`

             An insertion index ``i`` means "insert before the `KVP`_ currently at order index
             ``i``", so this is simply the order index of each accepted occurence
             @endrst
             *
             * @param part The part to inspect
             */
            std::vector<long long> getDelimiterInds(const ContentPart& part) const;

            /**
             * @brief
             @rst
             Checks whether 'part' is `path-terminal`: nothing more executes after it on its path
             -- its :cpp:func:`CallGraph::exitNodeOf` node has no successor in 'callGraph'
             @endrst
             *
             * @param callGraph The call graph of the graph being edited
             * @param part The part to check
             */
            static bool isPathEnd(const CallGraphType& callGraph, ContentPart* part);

        private:

            /**
             * @brief
             @rst
             The :cpp:enumerator:`RegDelimitedAddMode::PerPath` half of \ref edit -- see this
             class's description for the four placement rules it implements
             @endrst
             *
             * @param graph The graph being edited
             * @param callGraph Its call graph, already built (this mode reads only its roots)
             * @param modType The mod type passed to \ref edit, handed to 'partFilter'
             * @param partFilter The filter passed to \ref edit
             */
            void editPerPath(Graph& graph, const CallGraphType& callGraph, const ModType* modType,
                              const PartFilter& partFilter);

            /**
             * @brief
             @rst
             The :cpp:enumerator:`RegDelimitedAddMode::PerBindingGeneration` half of \ref edit
             :raw-html:`<br />` :raw-html:`<br />`

             One pass of \ref invalidatorRegs / \ref coveredRegs / \ref delimiterRegs **in
             insertion order within each part**, which is what lets one part hold several
             generations, plus a fixpoint over the `call graph`_ carrying "a generation is live and
             uncovered here" between parts -- a MUST analysis, like
             :cpp:func:`editPerPath`'s, so a generation only counts as live when every path agrees
             @endrst
             *
             * @param graph The graph being edited
             * @param callGraph Its call graph, already built (its roots and edges)
             * @param modType The mod type passed to \ref edit, handed to 'partFilter'
             * @param partFilter The filter passed to \ref edit
             * @param delimited The parts some path has delimited on by their end (\ref delimitedParts) -- for \ref pathEndOnlyWhenUndelimited
             */
            void editPerGeneration(Graph& graph, const CallGraphType& callGraph, const ModType* modType,
                                    const PartFilter& partFilter, const std::unordered_set<ContentPart*>& delimited);

            /**
             * @brief
             @rst
             The parts at whose end some path through the `call graph`_ has delimited: the part itself, a list one of its
             `run =` lines calls (directly or through the lists that one calls), or a part before it on the path -- the
             MAY analysis \ref pathEndOnlyWhenUndelimited reads, per path rather than per section
             @endrst
             *
             * @param graph The graph being edited
             * @param callGraph Its call graph, already built (its edges)
             */
            std::unordered_set<ContentPart*> delimitedParts(Graph& graph, const CallGraphType& callGraph) const;

        public:

            // Inserts every entry of 'additions' at 'index' of 'part', keeping their order -- the
            // whole list lands together, as consecutive lines
            void addAdditionsAt(ContentPart& part, long long index) const;

            /**
             * @brief
             @rst
             Adds \ref additions into 'graph' by \ref mode's rule: exactly once into every
             delimiter-free segment of every execution path, as late as possible (``PerSegment``),
             at most once per path (``PerPath``) or once per binding generation
             (``PerBindingGeneration``) -- see the class description and
             :cpp:enum:`RegDelimitedAddMode` :raw-html:`<br />` :raw-html:`<br />`

             .. note::
                'modName'/'trackKeys'/'keysToTrack' are the caller's defaults, handed down by
                :cpp:class:`BaseIniGraphEdit`'s contract (:cpp:class:`GraphGroupEdit` passes its
                own). This edit reads its delimiters straight off each part and never colours the
                graph, so it has no use for them -- they are accepted only so the shared call
                convention keeps working
             @endrst
             */
            Graph& edit(Graph& graph, const ModType* modType,
                         const std::string& modName = "", const PartFilter& partFilter = {},
                         bool trackKeys = false, const std::optional<KeySet>& keysToTrack = std::nullopt) override;
    };
}

#include "RegDelimitedAdd.tpp"

namespace AGRemapCore {
    // note: every translation unit that uses these with <std::string, std::string> would otherwise
    //   instantiate all of their member bodies itself; they are compiled once, in
    //   src/model/strategies/iniFixers/graphEdits/RegDelimitedAddInstantiation.cpp, instead. Any other instantiation still happens implicitly.
    extern template class RegDelimitedAdd<std::string, std::string>;
}

#endif
