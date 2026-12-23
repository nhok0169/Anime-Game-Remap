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


#ifndef JINHSI_BANGS_SHADER_38_H
#define JINHSI_BANGS_SHADER_38_H

#include "AGRemapCore/data/GameShaderCode.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     Jinhsi's bangs' main pixel shader at Wuthering Waves 3.8 (``50cb1327d6f93afe``) and the material constants that draw reads at
     ``ps-cb4`` :raw-html:`<br />` :raw-html:`<br />`

     The ``GameShaders`` row ``JinhsiBangs`` at 3.8. It reads its textures at the registers her own 3.8 draw binds them
     (her ``TextureRegisters`` rows at 3.8), and carries RabbitFX's routing and glow (RabbitFX patches only the game's
     own shaders)
     @endrst
     */
    GameShaderCode jinhsiBangsShader38();
}

#endif
