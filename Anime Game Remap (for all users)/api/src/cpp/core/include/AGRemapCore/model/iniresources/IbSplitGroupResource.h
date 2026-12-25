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

#ifndef AGRemapCore_IbSplitGroupResource_H
#define AGRemapCore_IbSplitGroupResource_H

#include <array>
#include <cstdint>
#include <string>
#include <optional>
#include <set>
#include <utility>
#include <vector>

#include "AGRemapCore/model/iniresources/RemapIniResource.h"


namespace AGRemapCore {

    /**
     * @brief How an :cpp:class:`IbSplitGroupResource` splits an index buffer
     */
    struct IbSplitConfig {
        /**
         * @brief Whether the group writes the triangles the test TAKES (``true``) or the ones it leaves. **Default**: ``true``
         */
        bool taken = true;

        /**
         * @brief The :cpp:member:`IniResource::type` of the member the UVs are read from: the mesh's texcoord buffer
         */
        std::string texcoordType = "texcoord";

        /**
         * @brief The :cpp:member:`IniResource::type` of the member whose texels are tested: a texture at those UVs
         */
        std::string textureType = "texture";

        /**
         * @brief
         @rst
         The texcoord buffer's elements in order, each ``(semantic name, DXGI format name)`` (:cpp:func:`VbFile::parseFormatName`),
         eg. GIMI's ``{{"COLOR", "R8G8B8A8_UNORM"}, {"TEXCOORD", "R32G32_FLOAT"}}``
         @endrst
         */
        std::vector<std::pair<std::string, std::string>> texcoordLayout;

        /**
         * @brief The element of #texcoordLayout holding the UVs, U first. **Default**: ``"TEXCOORD"``
         */
        std::string uvElement = "TEXCOORD";

        /**
         * @brief The texture channel tested: ``0`` red, ``1`` green, ``2`` blue, ``3`` alpha. **Default**: ``3``
         */
        int channel = 3;

        /**
         * @brief The channel's values, each an inclusive range, that TAKE a triangle
         */
        std::vector<std::pair<std::uint8_t, std::uint8_t>> ranges;

        /**
         * @brief
         @rst
         The vertex groups that TAKE a triangle, when given: one with any corner weighted to any of them, by more than
         :cpp:member:`minWeight`, in the member of :cpp:member:`blendType`. No texture is read then. **Default**: none, which
         tests the texture
         @endrst
         */
        std::set<long long> groups;

        /**
         * @brief The :cpp:member:`IniResource::type` of the member #groups are looked up in: the mesh's blend. **Default**: ``"blend"``
         */
        std::string blendType = "blend";

        /**
         * @brief The weight a corner's #groups have to exceed together. **Default**: ``0.001``
         */
        double minWeight = 0.001;
    };

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`AGRemapCore::RemapIniGroupedResource`

     A group that SPLITS an index buffer, by a texture or by vertex groups. By vertex groups (:cpp:member:`IbSplitConfig::groups`),
     a triangle is TAKEN when any of its corners is weighted to one of them -- so a corner both halves share carries none of
     their weight, and stays where it is in both. A part of a mesh on a bone its target's skeleton lacks is the case: Miyabi's
     hats and masks ride her head, a bone only another draw of MiyabiBlossom has :raw-html:`<br />` :raw-html:`<br />`

     By a texture, a triangle is TAKEN when its centroid's UV lands on a texel whose
     :cpp:member:`IbSplitConfig::channel` is in one of :cpp:member:`IbSplitConfig::ranges`, and the group writes its index buffer
     member with only the taken triangles (:cpp:member:`IbSplitConfig::taken`), or only the others, drawn -- the member the fix writes (an
     :cpp:class:`IniFixResource` with a :cpp:member:`IniFixResource::fixedPath`), read from its
     :cpp:member:`IniResource::srcPath` and written at 32 bits an index whatever the source's width (its ``format``). A split
     is two groups over one index buffer, one writing each half: one slot of a skin drawn as two surfaces the target shades in
     different draws is the case -- LumineHeaven's ``Head`` holds her back hair and her sleeves, told apart by the light map
     band under them :raw-html:`<br />` :raw-html:`<br />`

     Every triangle keeps its place: one the group does not write is written DEGENERATE (its first index three times, which
     draws nothing), so each half holds as many indices as the source and a draw range written over the source --
     ``drawindexed = <count>, <first>, 0``, a mod's toggled part -- draws that half's triangles of the same range
     :raw-html:`<br />` :raw-html:`<br />`

     The UVs are the first of :cpp:member:`IbSplitConfig::uvElement` in the member of :cpp:member:`IbSplitConfig::texcoordType`,
     read through :cpp:member:`IbSplitConfig::texcoordLayout`, and the texels those of the member of
     :cpp:member:`IbSplitConfig::textureType` -- both inputs (:cpp:member:`ResGroupCollect::inputResTypes`), collected in the
     same state of the mod as the index buffer. A group whose texture or texcoord (or blend) cannot be read, or whose triangle reaches past
     its vertices, leaves that triangle (or every triangle) to the rest
     @endrst
     */
    class IbSplitGroupResource: public RemapIniGroupedResource {
        public:
            /**
             * @brief Constructs a new group
             *
             * @param name The name of the group
             * @param config How it splits
             * @param isBuilt Whether the group is ready to be fixed. **Default**: ``true``
             */
            IbSplitGroupResource(std::string name, IbSplitConfig config, bool isBuilt = true);

            /**
             * @brief How it splits
             */
            IbSplitConfig config;

            /**
             * @brief
             @rst
             Splits the source index buffer of 'members' by 'config' -- see :cpp:class:`IbSplitGroupResource`
             @endrst
             *
             * @param members The group's members
             * @param config How it splits
             *
             * @return ``(taken, rest)``: how many triangles the test took and left -- ``(0, 0)`` for an index buffer with no
             *     triangles, which is written empty. None when the index buffer cannot be read, and nothing is written
             */
            static std::optional<std::pair<std::size_t, std::size_t>> split(const std::vector<IniResource*>& members, const IbSplitConfig& config);

        protected:
            /**
             * @brief Splits the index buffer -- see #split
             *
             * @return Whether it wrote the half: ``false`` only for an index buffer it cannot read
             */
            bool _fix() override;
    };
}

#endif
