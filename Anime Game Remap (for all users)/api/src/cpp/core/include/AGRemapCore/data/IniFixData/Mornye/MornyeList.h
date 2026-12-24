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
             * @brief A filter for a mask of the pair's body shaders (green is metalness): each texel gets what the source's shader
             * adds to it for its material (``<codes>.metalness.<material>``), less what the target's adds for the material's new number
             * @param run The fix's run
             * @param component The source's component
             * @param mask The mask's role
             * @param codes The role of the code map drawn beside it
             * @param slot The target's slot it goes to
             * @param onTarget The role of the code map there
             * @param renumber A material's number on the target, from its number on the source
             * @return The filter
             */
            static std::function<void(TextureFile&)> metalness(const WWMIList::FixerRun& run, const std::string& component, const std::string& mask, const std::string& codes,
                                                               const std::string& slot, const std::string& onTarget, const std::function<long long(long long)>& renumber);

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
