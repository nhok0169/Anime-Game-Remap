#ifndef AGRemapCore_ShapeKeyRemapData_H
#define AGRemapCore_ShapeKeyRemapData_H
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
         The data table backing :cpp:class:`ShapeKeyRemaps`: per pair of characters and versions, the source shape
         key each of the target's slots takes, comma-separated (``-1`` for none) :raw-html:`<br />` :raw-html:`<br />`

         Rows are ``({fromVersion, fromChar, fromComp, toVersion, toChar, toComp}, value)``, the shape
         :cpp:func:`getVGRemapDataRows` has :raw-html:`<br />` :raw-html:`<br />`

         .. danger::
            Kept by hand; an order itself
            comes from ``Tools/Misc/Diagnostics/wwmiShapeKeyOrder.py``
         @endrst
         */
        const std::vector<std::pair<std::vector<std::string>, std::string>>& getShapeKeyRemapDataRows();
    }
}

#endif
