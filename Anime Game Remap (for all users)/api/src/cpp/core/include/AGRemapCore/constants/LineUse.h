#ifndef AGRemapCore_LineUse_H
#define AGRemapCore_LineUse_H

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


namespace AGRemapCore {

    /**
     * @brief
     @rst
     What a line of a `section`_ is to :cpp:func:`IniSectionGraph::uncoveredWhere`: where the state of the keys
     before it is read
     @endrst
     */
    enum class LineUse {
        /**
         * @brief The line reads nothing
         */
        Unused,

        /**
         * @brief The line reads the state of the keys at the line itself, as a ``drawindexed`` does
         */
        Here,

        /**
         * @brief
         @rst
         The line marks a read that happens when the walk is over, in the states the line runs in (eg. an ``ib =`` in a
         ``TextureOverride``: the game draws once the `section`_ has run)
         @endrst
         */
        AtEnd,

        /**
         * @brief
         @rst
         The line stops the game's own draw, as a ``handling = skip`` does: in the states the line runs in, the read at the
         end of the walk (an :cpp:enumerator:`LineUse::AtEnd` line's, and the one ``endIfUnused`` makes) does not happen
         @endrst
         */
        Skip
    };
}

#endif
