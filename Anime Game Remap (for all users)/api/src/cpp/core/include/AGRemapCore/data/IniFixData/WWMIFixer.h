#ifndef AGRemapCore_WWMIFixer_H
#define AGRemapCore_WWMIFixer_H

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

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/data/IniFixData/TemplateFixer.h"
#include "AGRemapCore/model/Version.h"


namespace AGRemapCore {
    class ModType;

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`~AGRemapCore::TemplateFixer`

     The fixer of a Wuthering Waves (WWMI) mod: a :cpp:class:`~AGRemapCore::TemplateFixer` -- its list of edits over the
     parser's graphs -- with what only WWMI asks of a fix: the ``if`` test that a draw is one of a slot's passes
     (#passGuard), the hash and tag of every pass shader (#passOverrides) and the lines a remapped section drops
     (#removedLines). It holds WWMI's facts, read from the versioned asset tables, as :cpp:class:`GIMIFixer` holds GI's;
     every rule is a step of the list it runs
     @endrst
     */
    class WWMIFixer: public TemplateFixer {
        public:
            using TemplateFixer::TemplateFixer;

            /**
             * @brief
             @rst
             A line a remapped section drops (:cpp:func:`removedLines`): a key, and the start of the values it is dropped
             for
             @endrst
             */
            struct RegRemoval {
                /**
                 * @brief The register or key, eg. ``"ResourceBlendBufferOverride"`` or ``"run"``
                 */
                std::string reg;

                /**
                 * @brief
                 @rst
                 Drop it only when its value begins with this, ignoring case and leading space. Empty (the default) drops
                 every value
                 @endrst
                 */
                std::string valuePrefix;
            };

            /**
             * @brief
             @rst
             The ``if`` test that a draw is one of a slot's passes: ``vs == <tag> || ...`` over the ``filter_index`` tags of
             the slot's passes of one kind (:cpp:func:`ModType::getDrawPassNames`, :cpp:func:`ModType::getDrawPassTags`),
             each tag once -- or, 'off', that it is none of them: ``vs != <tag> && ...``
             @endrst
             *
             * @param modType The character
             * @param slot The slot, eg. ``component0``
             * @param kind The kind of pass, ``main`` or ``other``
             * @param version The game version of the tables, or ``std::nullopt`` for the newest
             * @param off Whether the test is that the draw is NONE of the passes
             *
             * @return The test, or empty when the slot has no pass of that kind
             */
            static std::string passGuard(const ModType& modType, const std::string& slot, const std::string& kind,
                                         const std::optional<Version>& version = std::nullopt, bool off = false);

            /**
             * @brief
             @rst
             Every pass shader of a character and its ``filter_index`` tag: the ``main`` passes, then the ``other``, of
             each slot (:cpp:member:`WWMINames::SlotPrefix` ``0`` .. :cpp:func:`ModType::getComponentCount`), one entry per
             shader -- the shader's first place, its last tag
             @endrst
             *
             * @param modType The character
             * @param version The game version of the tables, or ``std::nullopt`` for the newest
             *
             * @return The vertex shader hashes and their tags
             */
            static std::vector<std::pair<std::string, std::string>> passOverrides(const ModType& modType,
                                                                                  const std::optional<Version>& version = std::nullopt);

            /**
             * @brief
             @rst
             The lines a remapped section drops: the three ``Resource{BlendBuffer,MergedSkeleton,ExtraMergedSkeleton}Override = ref ...``
             of a source past 256 bones -- which point the draw at WWMI's blend remap of the SOURCE, the inverse of the fix --
             and the mod's own merge list (:cpp:member:`WWMINames::MergeSkeletonList`) and merged-skeleton bindings, which the
             fix's merged skeleton replaces
             @endrst
             *
             * @return The lines, each a key and the start of the value it is dropped for (empty: every value)
             */
            static std::vector<RegRemoval> removedLines();

            /**
             * @brief
             @rst
             The size of a merged skeleton for 'bones' bones, in float4 slots: three a bone, rounded up to WWMI Tools' steps
             (:cpp:member:`WWMINames::MergedSkeletonStep`)
             @endrst
             *
             * @param bones The bones, eg. the target's :cpp:func:`ModType::getMergedBoneCount`
             *
             * @return The slots
             */
            static int mergedSkeletonSlotsFor(long long bones);
    };
}

#endif
