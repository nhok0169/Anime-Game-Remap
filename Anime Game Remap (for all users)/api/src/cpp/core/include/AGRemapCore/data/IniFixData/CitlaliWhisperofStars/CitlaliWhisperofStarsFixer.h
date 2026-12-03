#ifndef AGRemapCore_CitlaliWhisperofStarsFixer_H
#define AGRemapCore_CitlaliWhisperofStarsFixer_H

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
     CitlaliWhisperofStars' own fixers :raw-html:`<br />` :raw-html:`<br />`

     The THIRD remap of a skin of SEVERAL components onto a target of ONE, and the inverse of
     :cpp:class:`CitlaliFixer`'s direction. See :cpp:func:`GIMIClassicFixer::fixer` over its ``components``. Pair this with
     :cpp:class:`CitlaliWhisperofStarsParser` :raw-html:`<br />` :raw-html:`<br />`

     Her shader reads three registers under ``ORFix``, where Yelan's and Bennett's read two under ``NNFix``, and the
     skin's mods are written in the GAME's register order, which their resource names say
     (:cpp:member:`GIMIClassicParser::Table::targetNormalMap`, and bindings by name on every skin); and the skin's dress slots are drawn only outside her outline pass
     (:cpp:member:`GIMIClassicFixer::Table::notOutlined`)
     @endrst
     */
    class CitlaliWhisperofStarsFixer {
        public:

            CitlaliWhisperofStarsFixer() = delete;

            /**
             * @brief The fix onto Citlali -- what :cpp:func:`IniFixBuilderFuncs::citlaliWhisperofStarsToCitlali6_7` returns
             */
            static IniFixBuilder::Factory toCitlali6_7();
    };
}

#endif
