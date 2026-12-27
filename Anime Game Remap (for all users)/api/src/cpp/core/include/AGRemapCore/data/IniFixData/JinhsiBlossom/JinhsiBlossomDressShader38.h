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


#ifndef JINHSI_BLOSSOM_DRESS_SHADER_38_H
#define JINHSI_BLOSSOM_DRESS_SHADER_38_H

#include "AGRemapCore/data/GameShaderCode.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     JinhsiBlossom's dress pixel shader at Wuthering Waves 3.8 (``51423b6981cf967e``) and the material constants its draw reads at
     ``ps-cb4``: the ``GameShaders`` row ``JinhsiBlossomDress`` at 3.8. It carries RabbitFX's routing and glow
     (RabbitFX patches only the game's own shaders)
     @endrst
     */
    GameShaderCode jinhsiBlossomDressShader38();
}

#endif
