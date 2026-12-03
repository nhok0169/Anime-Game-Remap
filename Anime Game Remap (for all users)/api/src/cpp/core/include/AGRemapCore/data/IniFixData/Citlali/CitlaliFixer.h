#ifndef AGRemapCore_CitlaliFixer_H
#define AGRemapCore_CitlaliFixer_H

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

#include "AGRemapCore/model/strategies/iniFixers/IniFixBuilder.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     Citlali's own ``.ini`` fixers -- the third remap onto a skin of SEVERAL COMPONENTS
     :raw-html:`<br />` :raw-html:`<br />`

     CitlaliWhisperofStars (6.7) is a ``Body``, a ``Bangs`` and an ``Eyes``, and Citlali is fixed onto
     them by ONE fixer, :cpp:func:`GIMIClassicFixer::fixer` over a table with
     :cpp:member:`GIMIClassicFixer::Table::splitInto` -- see
     ``data/IniFixData/Citlali/CitlaliFixer.cpp`` for Citlali's own choices. Pair it with
     :cpp:class:`CitlaliParser`
     @endrst
     */
    class CitlaliFixer {
        public:

            CitlaliFixer() = delete;

            /**
             * @brief The fixer onto CitlaliWhisperofStars -- what :cpp:func:`IniFixBuilderFuncs::citlaliWhisperofStars6_7` returns
             */
            static IniFixBuilder::Factory citlaliWhisperofStars6_7();
    };
}

#endif
