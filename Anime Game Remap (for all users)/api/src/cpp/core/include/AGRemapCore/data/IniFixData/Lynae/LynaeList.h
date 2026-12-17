#ifndef AG_REMAP_LYNAE_LIST_H
#define AG_REMAP_LYNAE_LIST_H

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

#include "AGRemapCore/data/IniFixData/WWMIList.h"


namespace AGRemapCore {
    /**
     * @brief
     @rst
     Lynae -> LynaePeppermint (WuWa) as the shared :cpp:class:`WWMIList` over her table, with her own steps: her parts
     drawn with her OWN game shaders, the draw reroutes (her tights, her jacket's and props' film), RabbitFX pinned to her
     routing, the stash of the hidden slot's game textures, her props' code map on the pouch and the shape keys in the
     skin's order. ``Tools/Misc/Prototypes/lynaeListTarget.py`` is the same in Python
     @endrst
     */
    class LynaeList {
        public:
            /**
             * @brief Her table: what the pair decides
             */
            static WWMIList::Table table();

            /**
             * @brief Her own steps
             */
            static WWMIList::Own own();

            /**
             * @brief Her parser: the shared list over her table, with her own steps
             */
            static IniParseBuilder::Factory parser();

            /**
             * @brief Her fixer: the shared list over her table, with her own steps
             */
            static IniFixBuilder::Factory fixer();
    };
}

#endif
