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

#ifndef AGRemapCore_VGTransformGroupResource_H
#define AGRemapCore_VGTransformGroupResource_H

#include <array>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "AGRemapCore/model/iniresources/RemapIniResource.h"


namespace AGRemapCore {

    /**
     * @brief A rigid transform of a mesh's rest pose: a turn, then a move
     */
    struct VGTransform {
        /**
         * @brief The turn, a 3 x 3 rotation matrix by rows. **Default**: none
         */
        std::array<std::array<double, 3>, 3> rotation = {{{1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}}};

        /**
         * @brief The move after the turn, in the units of the position buffer. **Default**: none
         */
        std::array<double, 3> translation = {0.0, 0.0, 0.0};

        /**
         * @brief The pose of the bone the group goes to, at one moment: a 3 x 4 matrix by rows, all groups' in one space. **Default**: the identity
         *
         * Only the poses of the groups a vertex shares matter, and only against each other: with every pose the same, a shared vertex
         * takes the weighted mean of its transforms
         */
        std::array<std::array<double, 4>, 3> pose = {{{1.0, 0.0, 0.0, 0.0}, {0.0, 1.0, 0.0, 0.0}, {0.0, 0.0, 1.0, 0.0}}};
    };

    /**
     * @brief How a :cpp:class:`VGTransformGroupResource` moves the vertices of a mesh
     */
    struct VGTransformConfig {
        /**
         * @brief Each vertex group's transform, by the group's index in the blend member
         */
        std::map<long long, VGTransform> transforms;

        /**
         * @brief The :cpp:member:`IniResource::type` of the member that is written: the mesh's position buffer. **Default**: ``"position"``
         */
        std::string positionType = "position";

        /**
         * @brief The :cpp:member:`IniResource::type` of the member the vertex groups are read from: the mesh's blend. **Default**: ``"blend"``
         */
        std::string blendType = "blend";
    };

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`AGRemapCore::RemapIniGroupedResource`

     A group that moves the vertices of chosen vertex groups in a mesh's REST pose. It is for a part whose bone has no
     counterpart in the target's skeleton that holds it in place: on a bone that turns with the part, but rests turned from it,
     the part is right once its rest pose is turned by the same amount. Miyabi's elbow guard is the case: the bone of
     MiyabiBlossom at the same spot is scaled to under half on one axis, and the forearm's rests turned 42 degrees from the guard
     :raw-html:`<br />` :raw-html:`<br />`

     Each vertex moves by its :cpp:member:`VGTransformConfig::transforms`, each in proportion to the vertex's weight on that
     group, and its normal and tangent turn with it, keeping their lengths. Every other vertex is written as it was
     :raw-html:`<br />` :raw-html:`<br />`

     A vertex several groups share is skinned by the mean of their bones' poses, so the mean of their transforms alone leaves it
     off its place, by more the further those transforms differ. With the bones' :cpp:member:`VGTransform::pose`, the vertex is
     put where, at that moment, it lands on the mean of where each group on its own would carry it
     :raw-html:`<br />` :raw-html:`<br />`

     The position member (:cpp:member:`VGTransformConfig::positionType`) is the one the fix writes, an
     :cpp:class:`IniFixResource` with a :cpp:member:`IniFixResource::fixedPath`. The blend member
     (:cpp:member:`VGTransformConfig::blendType`) is an input (:cpp:member:`ResGroupCollect::inputResTypes`), collected in the
     same state of the mod: the blend BEFORE any vertex group remap. With a blend that cannot be read, the positions are
     written as they were
     @endrst
     */
    class VGTransformGroupResource: public RemapIniGroupedResource {
        public:
            /**
             * @brief Constructs a new group
             *
             * @param name The name of the group
             * @param config How it moves the vertices
             * @param isBuilt Whether the group is ready to be fixed. **Default**: ``true``
             */
            VGTransformGroupResource(std::string name, VGTransformConfig config, bool isBuilt = true);

            /**
             * @brief How it moves the vertices
             */
            VGTransformConfig config;

            /**
             * @brief
             @rst
             Writes the position member of 'members' moved by 'config' -- see :cpp:class:`VGTransformGroupResource`
             @endrst
             *
             * @param members The group's members
             * @param config How it moves the vertices
             *
             * @return How many vertices moved. None when the position buffer cannot be read, and nothing is written
             */
            static std::optional<std::size_t> transform(const std::vector<IniResource*>& members, const VGTransformConfig& config);

        protected:
            /**
             * @brief Moves the vertices -- see #transform
             *
             * @return Whether it wrote the position buffer: ``false`` only for one it cannot read
             */
            bool _fix() override;
    };
}

#endif
