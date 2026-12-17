#ifndef AGRemapCore_LumineFixer_H
#define AGRemapCore_LumineFixer_H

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
     Lumine's own ``.ini`` fixers -- onto LumineHeaven, a skin of THREE components whose main mesh is unnamed
     :raw-html:`<br />` :raw-html:`<br />`

     LumineHeaven (6.3) is a main mesh (component ``""``), a ``Bang`` and an ``Eye``, and Lumine is fixed onto them by ONE
     fixer, :cpp:func:`GIMIClassicFixer::fixer` over a table with :cpp:member:`GIMIClassicFixer::Table::splitInto` --
     see ``data/IniFixData/Lumine/LumineFixer.cpp`` for the choices of the pair. Pair it with :cpp:class:`LumineParser`
     @endrst
     */
    class LumineFixer {
        public:

            LumineFixer() = delete;

            /**
             * @brief The fixer onto LumineHeaven -- what :cpp:func:`IniFixBuilderFuncs::lumineHeaven6_3` returns
             */
            static IniFixBuilder::Factory lumineHeaven6_3();
    };
}

#endif
