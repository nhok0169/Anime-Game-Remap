#ifndef AGRemapCore_WWMIParser_H
#define AGRemapCore_WWMIParser_H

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

#include "AGRemapCore/data/IniParseData/TemplateParser.h"


namespace AGRemapCore {
    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`~AGRemapCore::TemplateParser`

     The parser of a Wuthering Waves (WWMI) mod: a :cpp:class:`~AGRemapCore::TemplateParser` -- its objects, classifier and
     list of edits -- with what only a WWMI mod has to answer: whether a ``run =`` calls into WWMI itself (#isWWMICall),
     and which of a component's buffers WWMI's shared resources hand it (#bypassableBuffers). It holds WWMI's facts, as
     :cpp:class:`GIMIParser` holds GI's; every rule is a step of the list it runs
     @endrst
     */
    class WWMIParser: public TemplateParser {
        public:
            using TemplateParser::TemplateParser;

            /**
             * @brief
             @rst
             Whether a ``run =`` value calls a command list of WWMI's own namespace (:cpp:member:`IniKeywords::WWMINamespace`,
             ``CommandList\WWMIv1\...``), matched without regard to case, as 3DMigoto matches a command list's path
             @endrst
             *
             * @param value The ``run =`` value
             *
             * @return Whether it calls WWMI
             */
            static bool isWWMICall(const std::string& value);

            /**
             * @brief
             @rst
             The buffers a component's draw reads that WWMI's ``CommandListOverrideSharedResources`` may set for it: the
             ``ib`` and ``vb1`` .. ``vb9`` (``vb0`` a mod parks itself)
             @endrst
             *
             * @return The registers, in that order
             */
            static const std::vector<std::string>& bypassableBuffers();

            /**
             * @brief
             @rst
             The number a slot's mod object names under 'prefix': ``("", <prefix><n>)`` is ``n``, for digits only -- with
             :cpp:member:`WWMINames::SlotPrefix`, the slot a ``componentN`` object is
             @endrst
             *
             * @param obj The mod object
             * @param prefix The slot prefix, eg. ``component``
             *
             * @return The number, or ``std::nullopt`` for any other mod object
             */
            static std::optional<int> slotWithPrefix(const std::pair<std::string, std::string>& obj, const std::string& prefix);

            /**
             * @brief
             @rst
             The side of the thumbprint a mod's texture is compared to the game's at (:cpp:func:`TexThumbprint::identifyFile`,
             over the character's :cpp:class:`TextureThumbprints` rows), in pixels
             @endrst
             */
            static inline constexpr int ThumbprintSize = 16;

            /**
             * @brief
             @rst
             The least score a mod's texture needs against a game texture's thumbprint to BE that texture
             (:cpp:func:`TexThumbprint::identifyFile`'s ``minScore``)
             @endrst
             */
            static inline constexpr double IdentityMin = 0.97;

            /**
             * @brief
             @rst
             The highest score the runner-up may have for the best match to stand
             (:cpp:func:`TexThumbprint::identifyFile`'s ``maxRunnerUp``)
             @endrst
             */
            static inline constexpr double IdentityGap = 0.90;
    };

    /**
     * @brief
     @rst
     The mod objects a WWMI parser (:cpp:class:`WWMISectionClassifier`) places sections in besides the draw slots, the
     hash-only objects and the texture roles
     @endrst
     */
    struct WWMIParseObjs {
        /**
         * @brief
         @rst
         ``("", "watch")``: a `section`_ that only WATCHES the character -- it matches her
         :cpp:member:`IniKeywords::Vb0` hash at any version, and has no ``match_first_index``, so it
         draws nothing and is there to set a variable while she is on screen (a help overlay, a key menu)
         @endrst
         */
        static inline const std::string Watch = "watch";
    };
}

#endif
