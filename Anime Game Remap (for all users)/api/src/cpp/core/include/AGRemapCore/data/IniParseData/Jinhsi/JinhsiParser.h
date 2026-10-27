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

#ifndef JINHSI_PARSER_H
#define JINHSI_PARSER_H

#include "AGRemapCore/model/strategies/iniParsers/IniParseBuilder.h"


namespace AGRemapCore {
    /**
     * @brief
     @rst
     Jinhsi's own ``.ini`` parsers, through :cpp:func:`makeWWMIParser`: seven draw slots on her ``vb0``
     hash, the bone-data override and the two shape-key overrides by their own hashes. Pair this with
     :cpp:class:`JinhsiFixer`
     @endrst
     */
    class JinhsiParser {
        public:
            JinhsiParser() = delete;

            /**
             * @brief The 1.1 parser -- see :cpp:func:`IniParseBuilderFuncs::jinhsi1_1`
             */
            static IniParseBuilder::Factory v1_1();
    };
}

#endif
