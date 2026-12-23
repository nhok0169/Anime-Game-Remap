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


#ifndef MORNYE_PLUSH_OUTLINE_SHADER_40_H
#define MORNYE_PLUSH_OUTLINE_SHADER_40_H

#include "AGRemapCore/data/GameShaderCode.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     Mornye's outline pixel shader at Wuthering Waves 4.0 (``9b4b2d7158e99785``), which leaves out the fur cards of MornyePlush, as
     her own outline shader does: a vertex whose colour's alpha is under a third, read off the fourth UV set's first value
     (Mornye's vertex shader passes no vertex colour on). The ``GameShaders`` row ``MornyePlushOutline`` at 4.0
     @endrst
     */
    GameShaderCode mornyePlushOutlineShader40();
}

#endif
