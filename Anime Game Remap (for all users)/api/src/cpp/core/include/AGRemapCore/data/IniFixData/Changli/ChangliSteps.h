#ifndef AG_REMAP_CHANGLI_STEPS_H
#define AG_REMAP_CHANGLI_STEPS_H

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
#include <vector>

#include "AGRemapCore/data/IniFixData/WWMIList.h"


namespace AGRemapCore {
    /**
     * @brief
     @rst
     The own steps both Changli directions (:cpp:class:`ChangliList`, :cpp:class:`ChangliNymphList`) add to the shared
     :cpp:class:`WWMIList`, over each direction's own data: her parts drawn with her own game shaders (in place of the
     target's draw, or over it), parts kept off the slot's other pass, the target's own meshes given a texture of hers, a
     component drawn from a mesh of its own, what linked ``.ini`` files set on a component's draws (RabbitFX's glow map,
     a role's register under a condition), and the shape keys in the target's order
     @endrst
     */
    class ChangliSteps {
        public:
            /**
             * @brief A draw of a shader of hers: the draw's name, her game shader (``GameShaders``) and its state
             */
            struct Drawn {
                std::string name;
                std::string game;
                std::vector<std::pair<std::string, std::string>> state;
            };

            /**
             * @brief A direction's own data
             */
            struct Data {
                WWMIList::Ordered<Drawn> ownShaders;        //!< parts drawn with her own shader in place of the target's draw
                WWMIList::Ordered<Drawn> overlays;          //!< parts drawn over the target's draw, by her shader
                std::vector<std::string> offOther;          //!< parts kept off the slot's other pass
                WWMIList::Ordered<std::vector<std::string>> sharedMeshes;  //!< the target's own meshes, each given textures of hers
                std::vector<std::string> counterparts;      //!< her meshes whose sections go onto the target's counterpart
            };

            /**
             * @brief The own steps over 'data'
             */
            static WWMIList::Own own(Data data);
    };
}

#endif
