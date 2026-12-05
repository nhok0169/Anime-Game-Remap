#ifndef AGRemapCore_AetherFixer_H
#define AGRemapCore_AetherFixer_H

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
     Aether's own ``.ini`` fixers -- onto AetherHeaven, a skin of THREE components whose main mesh is unnamed
     :raw-html:`<br />` :raw-html:`<br />`

     AetherHeaven (6.3) is a main mesh (component ``""``), a ``Bang`` and an ``Eye``, and Aether is fixed onto them by ONE
     fixer, :cpp:func:`GIMIClassicFixer::fixer` over a table with :cpp:member:`GIMIClassicFixer::Table::splitInto` --
     see ``data/IniFixData/Aether/AetherFixer.cpp`` for the choices of the pair. Pair it with :cpp:class:`AetherParser`
     @endrst
     */
    class AetherFixer {
        public:

            AetherFixer() = delete;

            /**
             * @brief The fixer onto AetherHeaven -- what :cpp:func:`IniFixBuilderFuncs::aetherHeaven6_3` returns
             */
            static IniFixBuilder::Factory aetherHeaven6_3();
    };
}

#endif
