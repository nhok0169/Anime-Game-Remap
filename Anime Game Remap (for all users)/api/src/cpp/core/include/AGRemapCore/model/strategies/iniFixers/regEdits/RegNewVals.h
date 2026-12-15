#ifndef AGRemapCore_RegNewVals_H
#define AGRemapCore_RegNewVals_H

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
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "AGRemapCore/model/strategies/iniFixers/regEdits/BaseRegEdit.h"


namespace AGRemapCore {

    class ModType;

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`BaseRegEdit`

     Assigns new values to specific registers for some :cpp:class:`IfContentPart`
     @endrst
     *
     * @tparam K The type of the keys stored in the parts this edits
     * @tparam V The type of the values stored in the parts this edits
     * @tparam KeyHash A hasher for ``K``. Defaults to ``std::hash<K>``
     * @tparam KeyEqual An equality comparator for ``K``. Defaults to ``std::equal_to<K>``
     */
    template <typename K = std::string, typename V = std::string, typename KeyHash = std::hash<K>, typename KeyEqual = std::equal_to<K>>
    class RegNewVals: public BaseRegEdit<K, V, KeyHash, KeyEqual> {
        public:

            /**
             * @brief The base class this edit derives from
             */
            using Base = BaseRegEdit<K, V, KeyHash, KeyEqual>;

            /**
             * @copydoc BaseRegEdit::ContentPart
             */
            using ContentPart = typename Base::ContentPart;

            /**
             * @copydoc BaseRegEdit::OrderRanges
             */
            using OrderRanges = typename Base::OrderRanges;

            #ifdef AGREMAPCORE_DOCS_PARSE
            #define ModTypePredicate std::function<bool(const V&, const ModType*)>
            #define ValProducer std::function<V(const ModType*)>
            #define OldValProducer std::function<V(const V&, const ModType*)>
            #define NewVal std::variant<V, std::function<V(const ModType*)>, std::function<V(const V&, const ModType*)>>
            #define NewValSpec std::variant<NewVal, std::vector<NewVal>, std::pair<NewVal, std::function<bool(const V&, const ModType*)>>>
            #else
            /**
             * @brief
             @rst
             The conditional-replacement predicate :raw-html:`<br />` :raw-html:`<br />`

             **Deliberately one argument wider than**
             :cpp:type:`IfContentPart::Predicate`, which takes only the old value: a register
             edit always knows which :cpp:class:`ModType` it is running for, and deciding whether
             to replace a register based on that is the whole point of this class living in the
             fixer layer rather than being a plain
             :cpp:func:`IfContentPart::replaceVals` call. ``modType`` is whatever was handed to
             \ref edit, and may be ``nullptr``
             @endrst
             */
            using ModTypePredicate = std::function<bool(const V&, const ModType*)>;

            /**
             * @brief
             @rst
             A new register value that is computed rather than fixed -- takes the
             :cpp:class:`ModType` being fixed (whatever was handed to \ref edit, and may be
             ``nullptr``) and returns the value to write :raw-html:`<br />` :raw-html:`<br />`

             This is the "which value" counterpart to \ref ModTypePredicate's "whether to
             replace": both exist because a register edit always knows the :cpp:class:`ModType`
             it is running for, which is the whole point of this class living in the fixer layer
             rather than being a plain :cpp:func:`IfContentPart::replaceVals` call
             @endrst
             */
            using ValProducer = std::function<V(const ModType*)>;

            /**
             * @brief
             @rst
             A new register value computed from the value ALREADY THERE -- takes the old value and
             the :cpp:class:`ModType` being fixed (whatever was handed to \ref edit, and may be
             ``nullptr``), and returns the value to write
             :raw-html:`<br />` :raw-html:`<br />`

             \ref ValProducer one argument wider, for the same reason \ref ModTypePredicate is one
             wider than :cpp:type:`IfContentPart::Predicate`. Nothing else in this family can write
             a value derived from the old one: :cpp:class:`RegRemap` moves the KEY (its
             :cpp:class:`RemappedKeyData` may *test* the value and cannot change it), and
             :cpp:class:`RegAssetRemap` maps a value through :cpp:class:`ModMappedAssets`, which is
             the right answer for a hash or an index and no help for anything else
             :raw-html:`<br />` :raw-html:`<br />`

             .. note::
                A \ref OldValProducer has nothing to read when the key is absent, so \ref
                addNewKVPs does not apply to one -- an absent key stays absent
             @endrst
             */
            using OldValProducer = std::function<V(const V&, const ModType*)>;

            /**
             * @brief
             @rst
             A single new value -- the value itself, a \ref ValProducer that computes it from the
             :cpp:class:`ModType` being fixed, or a \ref OldValProducer that computes it from that
             and the value already there :raw-html:`<br />` :raw-html:`<br />`

             Every place :cpp:func:`IfContentPart::replaceVals` accepts a bare ``V``, \ref
             NewValSpec accepts one of these instead
             @endrst
             */
            using NewVal = std::variant<V, ValProducer, OldValProducer>;

            /**
             * @brief
             @rst
             The per-key replacement rule -- the same three alternatives
             :cpp:func:`IfContentPart::replaceVals` takes (a bare replacement value, a positional
             list of values, or a conditional (value, predicate) pair), except that

             * every value slot is a \ref NewVal rather than a bare ``V``, so any of them may be
               computed from the :cpp:class:`ModType` at \ref edit time, and
             * the conditional form uses \ref ModTypePredicate rather than
               :cpp:type:`IfContentPart::Predicate`
             @endrst
             */
            using NewValSpec = std::variant<NewVal, std::vector<NewVal>, std::pair<NewVal, ModTypePredicate>>;
            #endif

            /**
             * @brief
             @rst
             Defines which registers will have their values changed, as (register name, new
             value) pairs :raw-html:`<br />` :raw-html:`<br />`

             See :cpp:func:`IfContentPart::replaceVals` for the full semantics of each spec,
             bearing in mind this class's own wider predicate (\ref ModTypePredicate) and that
             every value slot is a \ref NewVal, which may be a \ref ValProducer instead of a
             plain value
             @endrst
             */
            std::vector<std::pair<K, NewValSpec>> vals;

            /**
             * @brief
             @rst
             Whether to add new `KVPs`_ if the register keys do not exist in the
             :cpp:class:`IfContentPart`
             @endrst
             */
            bool addNewKVPs;

            /**
             * @brief
             @rst
             Keys whose new value is the variable of the given name, as text (:cpp:func:`GraphEditVariables::text`), read
             from the list the edit runs in (:cpp:member:`BaseIniPartEdit::runVariables`) -- in place of, or besides, the
             key's entry in \ref vals. A variable that does not exist leaves its key to \ref vals. **Default**: empty
             @endrst
             */
            std::vector<std::pair<K, std::string>> fromVariables;

            /**
             * @brief Constructs a new value-assigning register edit
             *
             * @param vals The registers to change, paired with their new values
             * @param addNewKVPs
             @rst
             Whether to add new `KVPs`_ if the register keys do not exist in the
             :cpp:class:`IfContentPart` :raw-html:`<br />` :raw-html:`<br />`

             **Default**: ``false``
             @endrst
             */
            explicit RegNewVals(std::vector<std::pair<K, NewValSpec>> vals = {}, bool addNewKVPs = false,
                                std::vector<std::pair<K, std::string>> fromVariables = {});

            /**
             * @brief
             @rst
             Assigns the new values in \ref vals to 'part', by forwarding to
             :cpp:func:`IfContentPart::replaceVals` :raw-html:`<br />` :raw-html:`<br />`

             Every \ref ValProducer is called with 'modType' to get the value to write, and every
             conditional spec's \ref ModTypePredicate is bound against 'modType' to produce the
             plain single-argument :cpp:type:`IfContentPart::Predicate`
             :cpp:func:`IfContentPart::replaceVals` expects -- which is why this class keeps its
             own spec type instead of reusing :cpp:type:`IfContentPart::ReplaceSpec` directly
             :raw-html:`<br />` :raw-html:`<br />`

             A key whose spec holds a \ref OldValProducer cannot be handed over at all, since the
             value to write is not known until the occurrence is in hand. Those keys are written
             here instead, occurrence by occurrence, under exactly
             :cpp:func:`IfContentPart::replaceVals`' own rules: a bare spec writes every occurrence,
             a list writes the i-th occurrence from the i-th entry and ignores any entry past the
             end, and a conditional writes the occurrences its predicate accepts
             @endrst
             *
             * @param part The part of the `IfTemplate` being edited, modified in place
             * @param sectionName The name of the `section`_ being edited. Unused by this edit
             * @param modType The type of mod to fix, or ``nullptr``. Passed to every \ref ValProducer and \ref ModTypePredicate in \ref vals. **Default**: ``nullptr``
             * @param modName The name of the mod to fix to. Unused by this edit. **Default**: ``""``
             * @param partRanges The valid order indices to process for 'part', or ``nullptr`` for all of them. **Default**: ``nullptr``
             *
             * @return The same part that was passed in, after editing
             */
            ContentPart& edit(ContentPart& part, const std::string& sectionName, const ModType* modType = nullptr,
                              const std::string& modName = "", const OrderRanges* partRanges = nullptr) override;
    };
}

#include "RegNewVals.tpp"

#endif
