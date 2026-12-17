#ifndef AGRemapCore_ShapeKeyDispatchSizeData_H
#define AGRemapCore_ShapeKeyDispatchSizeData_H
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

#include <string>
#include <utility>
#include <vector>


namespace AGRemapCore {
    namespace Data {
        /**
         * @brief
         @rst
         The data table backing :cpp:class:`ShapeKeyDispatchSizes`: the height WWMI dispatches a character's shape keys with, per game version :raw-html:`<br />` :raw-html:`<br />`

         Rows are ``({version, name, component, type}, value)`` rows -- the shape :cpp:func:`getIndexDataRows` has :raw-html:`<br />` :raw-html:`<br />`

         .. danger::
            Kept by hand: a new character's rows are added by editing the literal in the ``.cpp`` -- read off frame
            dumps (``Tools/Misc/Diagnostics/wwmiUpdateRows.py`` derives most of them), with ``ModTypeIdTools::getName``
            for the name so a registry rename cannot desync it
         @endrst
         */
        const std::vector<std::pair<std::vector<std::string>, std::string>>& getShapeKeyDispatchSizeDataRows();
    }
}

#endif
