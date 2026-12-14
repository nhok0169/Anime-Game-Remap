#ifndef AGRemapCore_RegFillMissing_H
#define AGRemapCore_RegFillMissing_H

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
#include <cstddef>
#include <optional>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/RegFillMissingMode.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/BaseIniGraphEdit.h"
#include "AGRemapCore/tools/z3/Z3Predicate.h"


namespace AGRemapCore {

    class IniFile;
    class ModType;

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`BaseIniGraphEdit`

     Fills the :cpp:class:`IfContentPart`\\s of some caller/callee graph that are missing a
     particular register
     @endrst
     *
     * @tparam K The type of the keys stored in a referenced :cpp:class:`IfContentPart`
     * @tparam V The type of the values stored in a referenced :cpp:class:`IfContentPart`
     * @tparam KeyHash A hasher for ``K``. Defaults to ``std::hash<K>``
     * @tparam KeyEqual An equality comparator for ``K``. Defaults to ``std::equal_to<K>``
     */
    template <typename K = std::string, typename V = std::string, typename KeyHash = std::hash<K>, typename KeyEqual = std::equal_to<K>>
    class RegFillMissing: public BaseIniGraphEdit<K, V, KeyHash, KeyEqual> {
        public:

            /**
             * @brief The base class this edit derives from
             */
            using Base = BaseIniGraphEdit<K, V, KeyHash, KeyEqual>;

            /**
             * @copydoc BaseIniGraphEdit::Graph
             */
            using Graph = typename Base::Graph;

            /**
             * @copydoc BaseIniGraphEdit::PartFilter
             */
            using PartFilter = typename Base::PartFilter;

            /**
             * @copydoc BaseIniGraphEdit::IterData
             */
            using IterData = typename Base::IterData;

            /**
             * @copydoc BaseIniGraphEdit::OrderRanges
             */
            using OrderRanges = typename Base::OrderRanges;

            /**
             * @brief The `sections`_ this edit walks over
             */
            using Section = typename Graph::Section;

            /**
             * @brief The parts this edit fills
             */
            using ContentPart = typename Graph::ContentPart;

            /**
             * @brief
             @rst
             The running `KVP`_ state a \ref PartSelection::partFilter can inspect, when
             \ref trackKeys is on
             @endrst
             */
            using Colouring = typename Graph::Colouring;

            /**
             * @copydoc BaseIniGraphEdit::KeySet
             */
            using KeySet = typename Base::KeySet;

            /**
             * @brief
             @rst
             How to fill one :cpp:class:`IfContentPart` that is missing \ref reg :raw-html:`<br />`
             :raw-html:`<br />`

             .. note::
                Whether new `KVPs`_ land at the front or the back of a part is **already baked into
                the function** by the time one of these exists -- see \ref makeFillMissing's
                ``toFront``. A caller who reassigns \ref fillMode after construction has to rebuild \ref fillMissing to match
                (which is exactly what the `pybind11`_ layer does, on every single ``edit`` call)
             @endrst
             */
            using FillMissingFunc = std::function<void(ContentPart&)>;

            /**
             * @brief
             @rst
             Which parts a fill is allowed to touch, and the state a filter gets to decide that from
             :raw-html:`<br />` :raw-html:`<br />`

             A default-constructed instance (an empty \ref partFilter, no tracking) accepts every
             part, which is what makes the whole selection feature opt-in: \ref fillMissingGraph and
             \ref addCover then behave exactly as they did before it existed, and skip the graph walk
             entirely
             @endrst
             */
            struct PartSelection {
                /**
                 * @brief
                 @rst
                 Decides whether one part may be filled: an **empty** :cpp:class:`Ranges` result
                 skips that part, any non-empty result accepts it :raw-html:`<br />`
                 :raw-html:`<br />`

                 This is the same convention -- and the same
                 :cpp:type:`BaseIniGraphEdit::PartFilter` type -- that
                 :cpp:class:`GraphGroupEdit` already applies to its register edits
                 (``if (keyRanges.isEmpty()) continue;``). Only which *parts* get filled is
                 decided here; a non-empty result's actual ranges are **not** consulted, since
                 filling a part appends a whole `KVP`_ rather than editing occurrences at
                 particular order indices :raw-html:`<br />` :raw-html:`<br />`

                 An empty ``std::function`` accepts every part
                 @endrst
                 */
                PartFilter partFilter;

                /**
                 * @brief The type of mod to fix, handed straight to \ref partFilter. **Nullable**
                 */
                const ModType* modType = nullptr;

                /**
                 * @brief The associated .ini file, handed straight to \ref partFilter. **Nullable**
                 */
                IniFile* ini = nullptr;

                /**
                 * @brief
                 @rst
                 Whether to give \ref partFilter a populated
                 :cpp:member:`SectionIterData::colouring` -- the running state of the `KVPs`_ seen
                 on the path reaching each part :raw-html:`<br />` :raw-html:`<br />`

                 When ``false``, ``colouring`` is ``nullptr`` and a filter can only discriminate on
                 the part/`section`_ itself
                 @endrst
                 */
                bool trackKeys = false;

                /**
                 * @brief
                 @rst
                 Which keys \ref trackKeys should colour, or ``std::nullopt`` for **every** key --
                 the same convention :cpp:func:`IfContentPartColouring::updateColouring` and
                 :cpp:class:`GraphGroupEdit` already use
                 @endrst
                 */
                std::optional<KeySet> keysToTrack;
            };

            /**
             * @brief The register to search for
             */
            K reg;

            /**
             * @brief
             @rst
             How to fill :cpp:class:`IfContentPart`\\s that are missing \ref reg -- see
             #FillMissingFunc. An empty function makes every mode a no-op
             @endrst
             */
            FillMissingFunc fillMissing;

            /**
             * @brief
             @rst
             The name of a variable whose value, as text (:cpp:func:`GraphEditVariables::text`), is what the edit fills:
             ``<reg> = <the variable>``, read from the list the edit runs in (:cpp:member:`BaseIniPartEdit::runVariables`)
             in place of \ref fillMissing. Empty (the default), or a variable that does not exist, fills with \ref fillMissing
             @endrst
             */
            std::string valueVariable;

            /**
             * @brief
             @rst
             Under :cpp:enumerator:`RegFillMissingMode::FillMissingElse`, the name of a variable holding a
             :cpp:class:`Z3Predicate` -- the states the mod draws in -- read from the list the edit runs in
             (:cpp:member:`BaseIniPartEdit::runVariables`): an ``else`` is added only where it can run in one of them (the
             'where' of \ref addMissingElses). Empty (the default), or a variable that does not exist, adds an ``else`` to
             every chain that needs one
             @endrst
             */
            std::string elseWhereVariable;

            /**
             * @brief
             @rst
             What mode is used to search for and fill the missing register :raw-html:`<br />`
             :raw-html:`<br />`

             **Default**: :cpp:enumerator:`RegFillMissingMode::FillMissing`
             @endrst
             */
            RegFillMissingMode fillMode = RegFillMissingMode::FillMissing;

            /**
             * @brief
             @rst
             Whether a COVER (:cpp:enumerator:`RegFillMissingMode::TopdownCover` /
             :cpp:enumerator:`RegFillMissingMode::BottomCover`) fills a root only when **no** part reachable
             from it -- the root and every section it ``run``\s -- has \ref reg at all :raw-html:`<br />` :raw-html:`<br />`

             A cover is added unconditionally at a root whenever SOME path through the graph lacks the
             register, so on a section that draws as an ``if`` / ``else if`` chain with no ``else`` (a mod's own
             toggle between variants of one object) the covering ``drawindexed = auto`` runs on EVERY path,
             each variant's own ranges included, and every variant draws at once (eg. a mod's three
             toggleable hairstyles all drawn together). With this on, a root that already draws on some path is left as its
             author wrote it -- the path that draws nothing drew nothing on the mod's own character too --
             and only a root with no draw anywhere below it is covered. :cpp:enumerator:`RegFillMissingMode::FillMissing`
             is not affected :raw-html:`<br />` :raw-html:`<br />`

             Asked PER ROOT, and only of the parts the edit's part filter accepts: a graph of two roots
             where one draws still covers the other, and a ``run =`` list several objects share does not
             count another object's draw as this one's :raw-html:`<br />` :raw-html:`<br />`

             .. note::
                A draw the fix itself rewrites away before this edit runs (eg. a see-through range turned
                into a ``run = CustomShader...`` line) is not a draw here, so such a root is covered again

             **Default**: ``false``
             @endrst
             */
            bool onlyWhenAbsent = false;

            /**
             * @brief
             @rst
             Whether a COVER (:cpp:enumerator:`RegFillMissingMode::TopdownCover` /
             :cpp:enumerator:`RegFillMissingMode::BottomCover`) fills only the roots that do not bind \ref reg on every
             path through them :raw-html:`<br />` :raw-html:`<br />`

             A cover otherwise fills EVERY root once some root lacks the register. With this on, a root that already
             binds it on every path is left as it is -- eg. the fallback for a file a mod leaves out, referenced only
             from the `sections`_ that do not bring their own. :cpp:enumerator:`RegFillMissingMode::FillMissing` is not
             affected. **Default**: ``false``
             @endrst
             */
            bool coverOnlyUncovered = false;

            /**
             * @brief
             @rst
             Whether :cpp:enumerator:`RegFillMissingMode::FillMissing` fills EVERY part that lacks \ref reg itself,
             each in place, rather than only the parts the fill bubbles up to. **Default**: ``false``
             :raw-html:`<br />` :raw-html:`<br />`

             By default a fill that every branch of a section needs is placed once, in the part that holds those
             branches, and a part of matching settings followed by one guarded branch is filled at the end of that
             branch. With this on, each part :cpp:func:`IniSectionGraph::getKeyMissingParts` reports gets its own
             line where it is -- eg. a game file referenced from the `section`_ and from each branch of the
             ``CommandList`` it runs. Covers are not affected
             @endrst
             */
            bool everyMissingPart = false;

            /**
             * @brief
             @rst
             Other registers ANY of which, bound on every path through a root, count as binding \ref reg there too --
             for a COVER only. **Default**: empty, only \ref reg counts :raw-html:`<br />` :raw-html:`<br />`

             For a register whose role the mods of one character write at different registers: a texture bound at
             either layout's register means the mod brings its own, and the fallback is not wanted
             @endrst
             */
            std::vector<K> coverRegs;

            /**
             * @brief
             @rst
             Whether a COVER (:cpp:enumerator:`RegFillMissingMode::TopdownCover` /
             :cpp:enumerator:`RegFillMissingMode::BottomCover`) also counts an ``if`` / ``else if``
             chain with no ``else`` as leaving a path without \ref reg -- the path where none of its
             conditions holds (see :cpp:func:`IniSectionGraph::isKeyFullyCover`). Without it, a root
             whose chain binds the register on every branch it writes is taken as covered, and a
             toggle that binds a texture only while it is on gets no default while it is off.
             :cpp:enumerator:`RegFillMissingMode::FillMissing` is not affected :raw-html:`<br />` :raw-html:`<br />`

             **Default**: ``false``
             @endrst
             */
            bool countMissingElse = false;

            /**
             * @brief
             @rst
             A `KVP`_ that keeps a part from being filled: a part already carrying this key with this
             value is left as it is, in every \ref fillMode :raw-html:`<br />` :raw-html:`<br />`

             The usual one is ``handling = skip``: a part that tells 3dmigoto to skip the draw draws nothing
             on the mod's own character, so it is given no ``drawindexed`` either. For ``std::string``
             values the part's value is compared stripped of whitespace and case-insensitively, as
             3dmigoto reads it; any other ``V`` is compared with ``==`` :raw-html:`<br />` :raw-html:`<br />`

             **Default**: ``std::nullopt``, every missing part is filled
             @endrst
             */
            std::optional<std::pair<K, V>> skipWhen;

            /**
             * @brief
             @rst
             A key a binding has to come BEFORE to cover a root -- for a COVER only. **Default**: ``std::nullopt``, a
             binding anywhere on a path covers it :raw-html:`<br />` :raw-html:`<br />`

             The usual one is ``drawindexed``: a `section`_ that DRAWS before it binds a texture draws with whatever
             was bound before it, so for that draw the texture is missing however the section continues. With this
             set, a root whose first part holding either key has this key first (or this key and no binding) counts as
             uncovered, and the cover lands at its top, where the section's own binding still overrides it for the
             draws after it. Read off each root's own `section`_, part by part, as \ref coverRegs are
             @endrst
             */
            std::optional<K> bindBefore;

            /**
             * @brief
             @rst
             Whether 'section' reaches 'key' before it binds 'reg' -- the test \ref bindBefore makes: in the first of
             its parts holding either, 'key' comes first (within the part too)
             @endrst
             *
             * @param section The `section`_ to walk
             * @param reg The register
             * @param key The key the binding has to come before
             *
             * @return Whether 'key' comes before the binding
             */
            static bool reachesBefore(const Section& section, const K& reg, const K& key);

            /**
             * @brief
             @rst
             Whether 'part' carries 'kvp' -- the test \ref skipWhen makes: its key with a value equal to
             the `KVP`_'s, stripped and case-insensitively for ``std::string`` values
             @endrst
             *
             * @param part The part to inspect
             * @param kvp The key and value to look for
             *
             * @return Whether the part carries the `KVP`_
             */
            static bool partHasKVP(const ContentPart& part, const std::pair<K, V>& kvp);

            /**
             * @brief
             @rst
             Whether the editing is dependent on :cpp:member:`IniFile::downloadMode` -- see
             \ref editFromIni :raw-html:`<br />` :raw-html:`<br />`

             **Default**: ``false``
             @endrst
             */
            bool dependOnDownload = false;

            /**
             * @brief
             @rst
             Whether to track the `KVPs`_ seen so far for colouring while walking the graph, so the
             ``partFilter`` handed to \ref edit gets a populated
             :cpp:member:`SectionIterData::colouring` to decide from -- see
             \ref PartSelection::trackKeys :raw-html:`<br />` :raw-html:`<br />`

             .. note::
                This is **combined with**, not replaced by, the ``trackKeys`` \ref edit is handed by
                its caller (:cpp:class:`GraphGroupEdit` passes its own down). Either side asking for
                tracking is enough -- see \ref effectiveTrackKeys
             @endrst
             *
             * **Default**: ``false``
             */
            bool trackKeys = false;

            /**
             * @brief
             @rst
             Which keys \ref trackKeys should colour, or ``std::nullopt`` for **every** key -- see
             \ref PartSelection::keysToTrack :raw-html:`<br />` :raw-html:`<br />`

             .. note::
                When this is set it **overrides** the ``keysToTrack`` \ref edit is handed by its
                caller; when it is ``std::nullopt`` the caller's is inherited instead -- see
                \ref effectiveKeysToTrack
             @endrst
             *
             * **Default**: ``std::nullopt``
             */
            std::optional<KeySet> keysToTrack;

            /**
             * @brief Constructs a new missing-register-filling edit
             *
             * @param reg The register to search for
             * @param fillMissing How to fill the parts missing 'reg' -- see #FillMissingFunc
             * @param fillMode What mode used to search and fill the missing register. **Default**: ``RegFillMissingMode::FillMissing``
             * @param dependOnDownload Whether the editing is dependent on the .ini file's download mode. **Default**: ``false``
             * @param trackKeys Whether to track `KVPs`_ for colouring while walking the graph. **Default**: ``false``
             * @param keysToTrack Which keys to track, or ``std::nullopt`` for all of them. **Default**: ``std::nullopt``
             * @param coverOnlyUncovered See \ref coverOnlyUncovered. **Default**: ``false``
             * @param everyMissingPart See \ref everyMissingPart. **Default**: ``false``
             * @param skipWhen See \ref skipWhen. **Default**: ``std::nullopt``
             * @param bindBefore See \ref bindBefore. **Default**: ``std::nullopt``
             * @param coverRegs See \ref coverRegs. **Default**: empty
             * @param onlyWhenAbsent See \ref onlyWhenAbsent. **Default**: ``false``
             * @param countMissingElse See \ref countMissingElse. **Default**: ``false``
             */
            explicit RegFillMissing(K reg = K(), FillMissingFunc fillMissing = {},
                                     RegFillMissingMode fillMode = RegFillMissingMode::FillMissing,
                                     bool dependOnDownload = false, bool trackKeys = false,
                                     std::optional<KeySet> keysToTrack = std::nullopt,
                                     bool coverOnlyUncovered = false, bool everyMissingPart = false,
                                     std::optional<std::pair<K, V>> skipWhen = std::nullopt,
                                     std::optional<K> bindBefore = std::nullopt,
                                     std::vector<K> coverRegs = {}, bool onlyWhenAbsent = false,
                                     bool countMissingElse = false);

            /**
             * @brief
             @rst
             Builds a #FillMissingFunc adding the single `KVP`_ ``reg = value`` to a part
             @endrst
             *
             * @param reg The register to add
             * @param value The value to add for 'reg'
             * @param toFront Whether the `KVP`_ is added to the front of the part instead of the back. **Default**: ``false``
             *
             * @return The filler
             */
            static FillMissingFunc makeFillMissing(K reg, V value, bool toFront = false);

            /**
             * @brief
             @rst
             The roots of 'graph' from which some :cpp:class:`IfContentPart` has 'reg' -- the root
             itself or any section reachable from it through ``run =`` -- counting only the parts
             'selection''s ``partFilter`` accepts, when it has one. What \ref onlyWhenAbsent asks
             @endrst
             *
             * @param graph The graph to search
             * @param reg The register to search for
             * @param selection The edit's part selection
             *
             * @return The names of the roots that reach 'reg'
             */
            static std::unordered_set<std::string> rootsWithReg(const Graph& graph, const K& reg,
                                                                const PartSelection& selection = {});

            /**
             * @brief
             @rst
             Builds a #FillMissingFunc adding every `KVP`_ in 'kvps' to a part
             @endrst
             *
             * @param kvps The `KVPs`_ to add
             * @param toFront Whether the `KVPs`_ are added to the front of the part instead of the back. **Default**: ``false``
             *
             * @return The filler
             */
            static FillMissingFunc makeFillMissing(std::vector<std::pair<K, V>> kvps, bool toFront = false);

            /**
             * @brief
             @rst
             Combines this edit's own \ref trackKeys with the one its caller handed down
             :raw-html:`<br />` :raw-html:`<br />`

             Either side asking for tracking is enough (a plain ``||``). A populated colouring is
             strictly more information for a ``partFilter`` than none, and this edit's own
             ``trackKeys`` is a plain ``bool`` whose ``false`` cannot be told apart from "not set" --
             so there is deliberately no way to opt *out* of a caller's tracking. Turning it off is
             only ever a performance choice; it never changes which parts get filled
             @endrst
             *
             * @param callerTrackKeys The key-tracking default handed down by the caller
             *
             * @return Whether to track keys for this edit
             */
            bool effectiveTrackKeys(bool callerTrackKeys) const;

            /**
             * @brief
             @rst
             Picks between this edit's own \ref keysToTrack and the one its caller handed down
             :raw-html:`<br />` :raw-html:`<br />`

             This edit's own set wins when it has one; otherwise the caller's is inherited. Note that
             ``std::nullopt`` on **both** sides still means "every key" once tracking is on -- this
             resolves *which* set to use, not whether the result is narrowing
             @endrst
             *
             * @param callerKeysToTrack The key-tracking key set handed down by the caller
             *
             * @return The key set to colour with
             */
            const std::optional<KeySet>& effectiveKeysToTrack(const std::optional<KeySet>& callerKeysToTrack) const;

            /**
             * @brief
             @rst
             Fills the :cpp:class:`IfContentPart`\\s from 'graph' that are missing 'reg'
             :raw-html:`<br />` :raw-html:`<br />`

             A part reachable from more than one `section`_ is filled exactly once :raw-html:`<br />`
             :raw-html:`<br />`

             .. note::
                'selection' narrows *which* of the missing parts actually get filled. A
                default-constructed 'selection' accepts all of them and skips the graph walk
                entirely, so the no-selection case costs exactly what it did before this parameter
                existed
             @endrst
             *
             * @param graph The graph to search, modified in place
             * @param reg The register to search
             * @param fillMissing The function to modify the parts that are missing the desired register
             * @param selection Which of the missing parts may be filled. **Default**: accept every part
             * @param everyPart Whether every part missing 'reg' is filled in place -- see \ref everyMissingPart. **Default**: ``false``
             *
             * @return The same graph that was passed in, with its missing parts filled
             */
            static Graph& fillMissingGraph(Graph& graph, const K& reg, const FillMissingFunc& fillMissing,
                                            const PartSelection& selection = {}, bool everyPart = false);

            /**
             * @brief
             @rst
             Where a fill of 'part' belongs when 'section' is a namespace-merged mod's guarded
             section -- a root part of matching settings only, then one ``if ... endif`` with no
             ``else`` -- namely the end of that guarded branch; 'part' itself otherwise
             @endrst
             *
             * @param section The `section`_ 'part' was reported missing in, or ``nullptr``
             * @param part The part getKeyMissingParts reported
             *
             * @return The part to fill
             */
            static ContentPart* guardedBranchEnd(Section* section, ContentPart* part);

            /**
             * @brief
             @rst
             For a namespace-merged mod's guarded `section`_ -- a root part of matching settings
             only (``hash`` / ``match_first_index`` / ``match_priority``), then one ``if ... endif``
             that closes last, with no ``else`` / ``elif`` of its own -- the index of that closing
             ``endif`` in the section's parts, which is where a part added at the BOTTOM of the
             section belongs: the section's own depth is outside the guard, so a part added there
             runs for every variant of the merge. Empty for any other `section`_
             @endrst
             *
             * @param section The `section`_ to inspect
             *
             * @return The index of the guard's closing ``endif``, if the `section`_ has that shape
             */
            static std::optional<std::size_t> guardEndIndex(const Section& section);

            /**
             * @brief
             @rst
             Adds a new part at the bottom of 'section' -- inside its guard when it is a guarded
             `section`_ (see :cpp:func:`guardEndIndex`), at the section's own depth otherwise, which
             is ``addBottomContentPart``'s placement
             @endrst
             *
             * @param section The `section`_ to add the part to
             *
             * @return The new part, or ``nullptr`` if none could be added
             */
            static ContentPart* addBottomPart(Section& section);

            /**
             * @brief
             @rst
             Gives an empty ``else`` to every ``if`` chain, in every `section`_ of 'graph', that has no ``else`` and sets
             'reg' in one of its branches (in the branch's own lines, or in a nested chain that sets it) -- the step
             :cpp:enumerator:`RegFillMissingMode::FillMissingElse` takes before filling :raw-html:`<br />`
             :raw-html:`<br />`

             A chain that never sets 'reg' gets nothing, and neither does a chain whose `section`_ only sets 'reg' in a
             ``run =`` callee: what a callee binds is the callee's to default :raw-html:`<br />` :raw-html:`<br />`

             With 'where', a chain gets its ``else`` only if the ``else`` can run in a state 'where' holds in: the ``else``'s
             own condition (no branch of its chain taken, inside the branches around the chain in the same `section`_) and
             'where' must be satisfiable together. A chain covering every state 'where' allows (``$swapvar`` 0 to 11 on a
             mod whose key cycles 0 to 11) or keyed on states 'where' rules out (a namespace-merged member's
             ``if $\Master\swapvar == 0``, the rest being other members') gets none. The conditions of a caller's ``run =``
             are not in the ``else``'s condition, so a chain called under a condition is judged by its own lines
             @endrst
             *
             * @param graph The graph whose `sections`_ are edited in place
             * @param reg The register a branch must set
             * @param where
             @rst
             The states an ``else`` must be able to run in, or ``std::nullopt`` for any. Any :cpp:class:`Z3Context`: it is
             rebuilt in the graph's (:cpp:func:`IfPredPart::reparent`) where the two differ :raw-html:`<br />`
             :raw-html:`<br />`

             **Default**: ``std::nullopt``
             @endrst
             *
             * @return Whether any ``else`` was added
             */
            static bool addMissingElses(Graph& graph, const K& reg, const std::optional<Z3Predicate>& where = std::nullopt);

            /**
             * @brief
             @rst
             Fills a fresh top :cpp:class:`IfContentPart` at each of 'graph''s roots, if 'reg' is
             missing in some :cpp:class:`IfContentPart` of 'graph' :raw-html:`<br />`
             :raw-html:`<br />`

             Nothing is added at all when every root already fully covers 'reg' :raw-html:`<br />`
             :raw-html:`<br />`

             .. note::
                'selection' narrows *which roots* get covered. Its ``partFilter`` is asked once per
                root, against that root's own first :cpp:class:`IfContentPart` (the part
                :cpp:func:`IfTemplate::addTopContentPart` would reuse or insert before) -- a root
                with no :cpp:class:`IfContentPart` at all is accepted, there being nothing to
                discriminate on. The colouring handed over is **empty by construction**: nothing
                precedes a root, so ``sectionName``/``section`` are the useful discriminators here,
                not the tracked `KVPs`_
             @endrst
             *
             * @param graph The graph to search, modified in place
             * @param reg The register to search
             * @param fillMissing The function to modify the parts that are missing the desired register
             * @param selection Which roots may be covered. **Default**: accept every root
             *
             * @param skipRoots Roots never to cover, eg. \ref rootsWithReg for \ref onlyWhenAbsent. **Default**: ``nullptr``, none
             * @param countMissingElse See \ref countMissingElse. **Default**: ``false``
             * @param coverDecided Whether the caller has already decided which roots the register leaves
             *        uncovered (\ref coverOnlyUncovered, \ref coverRegs, \ref bindBefore) and passed the covered
             *        ones as 'skipRoots': the cover then fills every other root, without testing the register
             *        again. **Default**: ``false``
             *
             * @return The same graph that was passed in, with its roots covered
             */
            static Graph& addCover(Graph& graph, const K& reg, const FillMissingFunc& fillMissing,
                                    const PartSelection& selection = {},
                                    const std::unordered_set<std::string>* skipRoots = nullptr,
                                    bool countMissingElse = false,
                                    bool coverDecided = false);

            /**
             * @brief
             @rst
             Fills a fresh **bottom** :cpp:class:`IfContentPart` at each of 'graph''s roots, if 'reg'
             is missing in some :cpp:class:`IfContentPart` of 'graph' -- :cpp:func:`addCover`'s
             mirror image, for a register that has to run AFTER everything the root sets up (a draw
             call) :raw-html:`<br />` :raw-html:`<br />`

             Nothing is added at all when every root already fully covers 'reg' :raw-html:`<br />`
             :raw-html:`<br />`

             .. note::
                'selection' narrows *which roots* get covered. Its ``partFilter`` is asked once per
                root, against that root's own last :cpp:class:`IfContentPart` (the part
                :cpp:func:`IfTemplate::addBottomContentPart` would reuse or insert after) -- a root
                with no :cpp:class:`IfContentPart` at all is accepted. The colouring handed over is
                empty, as in :cpp:func:`addCover`
             @endrst
             *
             * @param graph The graph to search, modified in place
             * @param reg The register to search
             * @param fillMissing The function to modify the parts that are missing the desired register
             * @param selection Which roots may be covered. **Default**: accept every root
             *
             * @param skipRoots Roots never to cover, eg. \ref rootsWithReg for \ref onlyWhenAbsent. **Default**: ``nullptr``, none
             * @param countMissingElse See \ref countMissingElse. **Default**: ``false``
             * @param coverDecided Whether the caller has already decided which roots the register leaves
             *        uncovered (\ref coverOnlyUncovered, \ref coverRegs, \ref bindBefore) and passed the covered
             *        ones as 'skipRoots': the cover then fills every other root, without testing the register
             *        again. **Default**: ``false``
             *
             * @return The same graph that was passed in, with its roots covered
             */
            static Graph& addBottomCover(Graph& graph, const K& reg, const FillMissingFunc& fillMissing,
                                          const PartSelection& selection = {},
                                          const std::unordered_set<std::string>* skipRoots = nullptr,
                                          bool countMissingElse = false,
                                          bool coverDecided = false);

            /**
             * @brief
             @rst
             Fills the parts of 'graph' missing \ref reg, honouring
             :cpp:member:`IniFile::downloadMode` when \ref dependOnDownload is set :raw-html:`<br />`
             :raw-html:`<br />`

             With \ref dependOnDownload unset this is just \ref edit. Otherwise
             :cpp:enumerator:`DownloadMode::Disabled` skips the edit entirely, and
             :cpp:enumerator:`DownloadMode::Always` normalizes the graph's branching structure
             first, so that a part missing the register on *some* branch is guaranteed to be its own
             :cpp:class:`IfContentPart` :raw-html:`<br />` :raw-html:`<br />`

             A ``nullptr`` 'ini' reads as :cpp:enumerator:`DownloadMode::Normal` -- the mode that
             adds no download-specific behaviour of its own :raw-html:`<br />` :raw-html:`<br />`

             .. note::
                This **forwards** 'partFilter' to \ref edit. Dropping it would silently disable the whole part-selection feature
                for exactly the callers that supply a filter: :cpp:class:`GraphGroupEdit` routes
                through ``editFromIni`` (not ``edit``) whenever it has an ``.ini`` file
             @endrst
             *
             * @param graph The graph to edit, modified in place
             * @param ini The associated .ini file, read for its own download mode, and handed to 'partFilter'. **Nullable**
             * @param modType The type of mod to fix. **Nullable**. Only handed to 'partFilter'
             * @param modName The name of the mod to fix to. Unused by this edit. **Default**: ``""``
             * @param partFilter Which parts may be filled -- empty accepts every part. **Default**: empty
             * @param trackKeys The caller's key-tracking default -- combined with \ref trackKeys. **Default**: ``false``
             * @param keysToTrack The caller's key-tracking key set -- overridden by \ref keysToTrack when set. **Default**: ``std::nullopt``
             *
             * @return The same graph that was passed in, after editing
             */
            Graph& editFromIni(Graph& graph, IniFile* ini, const ModType* modType,
                                const std::string& modName = "", const PartFilter& partFilter = {},
                                bool trackKeys = false, const std::optional<KeySet>& keysToTrack = std::nullopt) override;

            /**
             * @brief
             @rst
             Fills the parts of 'graph' missing \ref reg, by whichever strategy \ref fillMode names
             -- \ref fillMissingGraph for :cpp:enumerator:`RegFillMissingMode::FillMissing`,
             \ref addCover for :cpp:enumerator:`RegFillMissingMode::TopdownCover`,
             \ref addBottomCover for :cpp:enumerator:`RegFillMissingMode::BottomCover`, \ref addMissingElses then
             \ref fillMissingGraph for :cpp:enumerator:`RegFillMissingMode::FillMissingElse` :raw-html:`<br />`
             :raw-html:`<br />`

             'partFilter' restricts *which* parts (or, under either cover mode, which roots) are
             filled -- an empty
             :cpp:class:`Ranges` result skips that one. Together with \ref trackKeys /
             \ref keysToTrack it forms the \ref PartSelection this hands down :raw-html:`<br />`
             :raw-html:`<br />`

             .. note::
                An omitted/empty filter fills every missing part
             @endrst
             *
             * @param graph The graph to edit, modified in place
             * @param modType The type of mod to fix -- not read here, only handed to 'partFilter'
             * @param modName The name of the mod to fix to. Unused by this edit. **Default**: ``""``
             * @param partFilter Which parts may be filled -- empty accepts every part. **Default**: empty
             * @param trackKeys The caller's key-tracking default -- combined with \ref trackKeys via \ref effectiveTrackKeys. **Default**: ``false``
             * @param keysToTrack The caller's key-tracking key set -- resolved by \ref effectiveKeysToTrack. **Default**: ``std::nullopt``
             *
             * @return The same graph that was passed in, after editing
             */
            Graph& edit(Graph& graph, const ModType* modType,
                         const std::string& modName = "", const PartFilter& partFilter = {},
                         bool trackKeys = false, const std::optional<KeySet>& keysToTrack = std::nullopt) override;

        private:

            /**
             * @brief
             @rst
             The shared body of \ref edit and \ref editFromIni :raw-html:`<br />` :raw-html:`<br />`

             Exists so a ``partFilter`` reached through \ref editFromIni is handed the **real**
             ``.ini`` file rather than ``nullptr``: \ref edit's own signature (inherited from
             :cpp:class:`BaseIniGraphEdit`) has nowhere to carry one, so routing both entry points
             through here is what lets the ``.ini``-aware caller keep it
             @endrst
             *
             * @param graph The graph to edit, modified in place
             * @param ini The associated .ini file, handed to 'partFilter'. **Nullable**
             * @param modType The type of mod to fix, handed to 'partFilter'. **Nullable**
             * @param modName The name of the mod to fix to. Unused
             * @param partFilter Which parts may be filled -- empty accepts every part
             * @param trackKeys The caller's key-tracking default, combined with this edit's own via \ref effectiveTrackKeys
             * @param keysToTrack The caller's key-tracking key set, resolved against this edit's own via \ref effectiveKeysToTrack
             *
             * @return The same graph that was passed in, after editing
             */
            Graph& editImpl(Graph& graph, IniFile* ini, const ModType* modType,
                             const std::string& modName, const PartFilter& partFilter,
                             bool trackKeys, const std::optional<KeySet>& keysToTrack);
    };
}

#include "RegFillMissing.tpp"

namespace AGRemapCore {
    // note: every translation unit that uses these with <std::string, std::string> would otherwise
    //   instantiate all of their member bodies itself; they are compiled once, in
    //   src/model/strategies/iniFixers/graphEdits/RegFillMissingInstantiation.cpp, instead. Any other instantiation still happens implicitly.
    extern template class RegFillMissing<std::string, std::string>;
}

#endif
