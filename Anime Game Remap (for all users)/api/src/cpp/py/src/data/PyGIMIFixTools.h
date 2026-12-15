#ifndef PyGIMIFixTools_H
#define PyGIMIFixTools_H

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

#include <pybind11/pybind11.h>


/**
 * @brief
 @rst
 Registers what the GIMI fixers share with a Python list of edits: :cpp:class:`TexFxLayout` (TexFx's per-layout
 calls) and :cpp:class:`SideMeshes` (a mod's sections on the source's side meshes)
 @endrst
 *
 * @param m The module to register into
 */
void initCppGIMIFixTools(pybind11::module_ &m);

#endif
