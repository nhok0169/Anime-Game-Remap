#ifndef AGRemapCore_CoolGlowFilter_H
#define AGRemapCore_CoolGlowFilter_H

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

#include "AGRemapCore/model/strategies/texEditors/texFilters/BaseTexFilter.h"

namespace AGRemapCore {

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`BaseTexFilter`

     Turns each GLOW painted in a COOL colour into an ordinary lit texel: its alpha is cleared and the brightness the glow
     gave it is baked into its colour :raw-html:`<br />` :raw-html:`<br />`

     For a diffuse whose alpha a GI shader reads as a glow (an alpha above #glowAlpha), moved onto a shader that tints
     every glow a warm colour of its own -- where a blue glow would come out green or dark red, and a warm one barely
     changes. A texel is a cool glow when its alpha is above #glowAlpha and either it is brighter than #brightPeak
     (its largest channel) with blue above red, or brighter than #darkFloor and distinctly blue: blue at least
     #darkMargin above both red and green. A texel no brighter than #darkFloor is black whatever its hue, and keeps its
     alpha :raw-html:`<br />` :raw-html:`<br />`

     A cleared texel's colour is multiplied by a gain that is #gain on a texel whose largest channel is at most
     #gainFull and tapers linearly to 1 at #gainTop and above -- a bright blue multiplied clips to cyan. Results are
     rounded and clamped to 0-255
     @endrst
     */
    class CoolGlowFilter: public BaseTexFilter {
        public:
            int glowAlpha = 200;        //!< a texel whose alpha is above this is a glow. **Default**: 200
            int brightPeak = 60;        //!< a glow whose largest channel is above this is cool when blue is above red. **Default**: 60
            int darkFloor = 10;         //!< a glow whose largest channel is at most this is black, whatever its hue. **Default**: 10
            int darkMargin = 12;        //!< a darker glow is cool when blue is this far above both red and green. **Default**: 12
            double gain = 2.2;          //!< the gain on a cleared texel at most #gainFull bright. **Default**: 2.2
            double gainFull = 64.0;     //!< a cleared texel this bright (its largest channel) or darker takes the whole #gain. **Default**: 64
            double gainTop = 192.0;     //!< a cleared texel this bright or brighter takes no gain. **Default**: 192

            void transform(TextureFile &texFile) override;
    };
}

#endif
