#ifndef AGRemapCore_GameShaderCode_H
#define AGRemapCore_GameShaderCode_H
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

#include <cstdint>
#include <map>
#include <string>
#include <vector>


namespace AGRemapCore {
    /**
     * @brief
     @rst
     A pixel shader captured from the game: its decompiled HLSL and the constant buffers its draw read -- what the
     :cpp:class:`GameShaders` table holds for one shader (``<name>`` and ``<name>.ps-cbN`` rows)
     @endrst
     */
    struct GameShaderCode {
        /**
         * @brief The shader's name in the table, eg. ``LynaeBangs``
         */
        std::string name;

        /**
         * @brief The decompiled pixel shader (3DMigoto's HLSL)
         */
        std::string ps;

        /**
         * @brief
         @rst
         Each constant buffer the draw read, by register (eg. ``ps-cb4``): its 32-bit words
         @endrst
         */
        std::map<std::string, std::vector<std::uint32_t>> constantBuffers;
    };
}

#endif
