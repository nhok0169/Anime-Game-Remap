#ifndef AGRemapCore_NeuvilletteFixer_H
#define AGRemapCore_NeuvilletteFixer_H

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
     Neuvillette's own ``.ini`` fixers -- onto NeuvilletteMelusent, a skin of FOUR components whose main
     mesh is unnamed :raw-html:`<br />` :raw-html:`<br />`
     NeuvilletteMelusent (6.3) is a main mesh (component ``""``, three draw slots), a ``Coat``, a ``Bang``
     and an ``Eye``, and Neuvillette is fixed onto them by ONE fixer, :cpp:func:`GIMIClassicFixer::fixer` over
     a table with :cpp:member:`GIMIClassicFixer::Table::splitInto` -- see
     ``data/IniFixData/Neuvillette/NeuvilletteFixer.cpp`` for his own choices. Pair it with
     :cpp:class:`NeuvilletteParser`
     @endrst
     */
    class NeuvilletteFixer {
        public:
            NeuvilletteFixer() = delete;

            /**
             * @brief The fixer onto NeuvilletteMelusent -- what :cpp:func:`IniFixBuilderFuncs::neuvilletteMelusent6_3` returns
             */
            static IniFixBuilder::Factory neuvilletteMelusent6_3();
    };
}

#endif
