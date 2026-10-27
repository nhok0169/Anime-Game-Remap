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

#ifndef JINHSI_FIXER_H
#define JINHSI_FIXER_H

#include "AGRemapCore/model/strategies/iniFixers/IniFixBuilder.h"


namespace AGRemapCore {
    /**
     * @brief
     @rst
     Jinhsi's own ``.ini`` fixers, through :cpp:func:`makeWWMIFixer`. Pair this with
     :cpp:class:`JinhsiParser`

     Her Peach Blossom skin shades her hair, like every part, through a per-character 512 x 25 colour
     ramp that the two characters' draws bind themselves; the two ramps differ only in the hair rows
     (blue on hers, pale pink on the skin's), so every remapped draw binds HER ramp, a fallback download
     @endrst
     */
    class JinhsiFixer {
        public:
            JinhsiFixer() = delete;

            /**
             * @brief ``Jinhsi -> JinhsiBlossom`` at game version ``2.3`` -- see
             *        :cpp:func:`IniFixBuilderFuncs::jinhsiBlossom2_3`
             */
            static IniFixBuilder::Factory blossom2_3();
    };
}

#endif
