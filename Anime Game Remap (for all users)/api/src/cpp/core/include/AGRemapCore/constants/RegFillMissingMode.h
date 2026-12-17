#ifndef AGRemapCore_RegFillMissingMode_H
#define AGRemapCore_RegFillMissingMode_H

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
     Different modes for handling :cpp:class:`IfContentPart`\s with missing registers
     @endrst
     */
    enum class RegFillMissingMode {
        /**
         * @brief
         @rst
         Finds all :cpp:class:`IfContentPart`\s missing the desired register and fills those parts
         with the register
         @endrst
         */
        FillMissing,

        /**
         * @brief
         @rst
         Determines whether the caller/callee graph (:cpp:class:`IniSectionGraph`) contains an
         :cpp:class:`IfContentPart` missing the desired register, then adds the register to the
         roots of the graph to cover for the missing registers
         @endrst
         */
        TopdownCover,

        /**
         * @brief
         @rst
         Like :cpp:enumerator:`TopdownCover`, but the register is added at the **bottom** of each root
         -- a fresh last :cpp:class:`IfContentPart` -- so it runs after everything the root sets up
         :raw-html:`<br />` :raw-html:`<br />`

         The mode for a draw call. :cpp:enumerator:`FillMissing` fills the FIRST content part of a
         section that lacks the register, which is the whole section while it is one part -- and the
         wrong end once something has split it (a :cpp:class:`ResGroupCollect` splicing a collected
         register into an ``if`` block does), where the draw would then run before the ``ib`` and
         the textures it depends on
         @endrst
         */
        BottomCover,

        /**
         * @brief
         @rst
         Like :cpp:enumerator:`FillMissing`, after first giving an ``else`` to every ``if`` chain that has none and
         sets the register in one of its branches -- so the path through none of the branches gets the register too
         :raw-html:`<br />` :raw-html:`<br />`

         The mode for a default that holds only where the `section`_'s own bindings do not: a merged master whose
         variant has no copy of a component (``if $swapvar == 0 ... endif``, no ``else``) gets the default in that
         variant alone. A cover cannot do it -- it puts the register at the top of the root, under no condition, where
         a :cpp:class:`ResGroupCollect` sees it beside every branch's own binding
         @endrst
         */
        FillMissingElse
    };
}

#endif
