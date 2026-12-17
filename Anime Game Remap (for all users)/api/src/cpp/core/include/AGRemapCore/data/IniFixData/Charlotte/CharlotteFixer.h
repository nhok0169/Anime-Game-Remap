#ifndef AGRemapCore_CharlotteFixer_H
#define AGRemapCore_CharlotteFixer_H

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
     Charlotte's own ``.ini`` fixers -- the fourth remap onto a skin of SEVERAL COMPONENTS
     :raw-html:`<br />` :raw-html:`<br />`

     CharlotteHurlock (6.7) is a ``Body``, a ``Bangs``, an ``Eyes`` and a ``Camera``. Charlotte is
     fixed onto the ``Body`` and the ``Eyes`` by ONE fixer, :cpp:func:`GIMIClassicFixer::fixer` over a table
     with :cpp:member:`GIMIClassicFixer::Table::splitInto` -- see ``data/IniFixData/Charlotte/CharlotteFixer.cpp`` for Charlotte's own choices. Pair it with
     :cpp:class:`CharlotteParser`
     @endrst
     */
    class CharlotteFixer {
        public:

            CharlotteFixer() = delete;

            /**
             * @brief The fixer onto CharlotteHurlock -- what :cpp:func:`IniFixBuilderFuncs::charlotteHurlock6_7` returns
             */
            static IniFixBuilder::Factory charlotteHurlock6_7();
    };
}

#endif
