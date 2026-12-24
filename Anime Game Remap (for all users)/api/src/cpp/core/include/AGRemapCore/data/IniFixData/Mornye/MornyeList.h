#ifndef AG_REMAP_MORNYE_LIST_H
#define AG_REMAP_MORNYE_LIST_H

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
#include <functional>
#include <string>


namespace AGRemapCore {
    class TextureFile;

    /**
     * @brief
     @rst
     Mornye -> MornyePlush (WuWa) as the shared :cpp:class:`WWMIList` over her table: her veil goes on the skin's
     stockings slot, and her accessories on its boots and gloves slot. ``Tools/Misc/Prototypes/mornyeListTarget.py`` is the same in Python
     @endrst
     */
    class MornyeList {
        public:
            /**
             * @brief Her table: what the pair decides
             */
            static WWMIList::Table table();

            /**
             * @brief A filter repacking the source's face mask the target's way: each character's face shader reads which texels
             * are skin off a channel of its own, the one its ``faceMask.skin`` and ``faceMask.cloth`` colours differ by 255 in
             * @param run The fix's run
             * @return The filter
             */
            static std::function<void(TextureFile&)> faceMaskRepack(const WWMIList::FixerRun& run);

            /**
             * @brief Her parser: the shared list over her table
             */
            static IniParseBuilder::Factory parser();

            /**
             * @brief Her fixer: the shared list over her table
             */
            static IniFixBuilder::Factory fixer();
    };
}

#endif
