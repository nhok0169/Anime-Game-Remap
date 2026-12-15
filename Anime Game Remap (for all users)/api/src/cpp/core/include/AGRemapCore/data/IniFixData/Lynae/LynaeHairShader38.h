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


#ifndef LYNAE_HAIR_SHADER_38_H
#define LYNAE_HAIR_SHADER_38_H

#include "AGRemapCore/data/IniFixData/WWMIFixer.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     Lynae's hair pixel shader at Wuthering Waves 3.8 (``ed349d8fd3518868``) and the material constants her hair's draw reads at
     ``ps-cb4``, with RabbitFX's sample sites carried in :raw-html:`<br />` :raw-html:`<br />`

     The ``GameShaders`` row ``LynaeHair`` at 3.8. It reads its textures at the registers her own 3.8 draw binds them
     (her ``TextureRegisters`` rows at 3.8)
     @endrst
     */
    WWMIFixerConfig::Shader lynaeHairShader38();
}

#endif
