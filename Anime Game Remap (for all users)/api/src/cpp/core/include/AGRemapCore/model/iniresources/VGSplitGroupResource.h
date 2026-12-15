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

#ifndef AGRemapCore_VGSplitGroupResource_H
#define AGRemapCore_VGSplitGroupResource_H

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "AGRemapCore/model/buffers/BufValue.h"
#include "AGRemapCore/model/buffers/InnerLayerOutline.h"
#include "AGRemapCore/model/buffers/VGComponentSplit.h"
#include "AGRemapCore/model/iniresources/RemapIniResource.h"

namespace AGRemapCore {
    class IniFile;
}

namespace AGRemapCore {
    class BaseLogger;

    /**
     * @brief
     @rst
     What a :cpp:class:`AGRemapCore::VGSplitGroupResource` needs to know beyond its members: which component of
     the target it writes, every component of the target (the split is joint -- which triangles a
     cut component gets depends on what the negative-index components keep), and which of the mod's
     index buffers take part
     @endrst
     */
    struct VGPushAway {
        /**
         * @brief The SOURCE vertex groups whose vertices are pushed
         */
        std::vector<long long> groups;

        /**
         * @brief The point pushed away from, in model units; only its horizontal (x, z) position counts
         */
        std::array<float, 3> from{0.0f, 0.0f, 0.0f};

        /**
         * @brief How far a vertex wholly on :cpp:member:`groups` moves, in model units -- negative pulls it TOWARDS
         *      :cpp:member:`from` instead (eg. cloth modelled wider than the target lets it hang, pulled in towards the body's axis)
         */
        float distance = 0.0f;

        /**
         * @brief
         @rst
         Only vertices on this side of x = 0: ``1`` for x > 0, ``-1`` for x < 0, ``0`` both
         @endrst
         */
        int side = 0;

        /**
         * @brief
         @rst
         The heights between which the push FADES OUT, as ``{full, none}`` -- a vertex at or below
         ``[0]`` takes the whole push, one at or above ``[1]`` takes none, and it ramps linearly
         between. ``[1] <= [0]`` disables the fade and every vertex takes its full share
         :raw-html:`<br />` :raw-html:`<br />`

         A push is weighted by a vertex's SHARE of :cpp:member:`groups`, and a share tapers upwards
         into whatever the part grows out of -- so a push sized for the bottom of a lock still moves
         its top by a centimetre or two. Where the part runs alongside something else up there, that
         is enough to drive it through: Citlali's braid passes her own fringe with 4 mm to spare, and
         a 11 cm push over the groups that clear her shoulder closed that to 1 mm. The fade lets the
         push stop before it reaches the parting, with no cost to what it was sized for.

         .. note::
            Set ``[0]`` above the top of what the push must clear and ``[1]`` below whatever it must
            not disturb; a few cm between them keeps the bend smooth
         @endrst
         */
        std::array<float, 2> fade = {0.0f, 0.0f};

        /**
         * @brief
         @rst
         How far this push moves ONE vertex: ``{dx, 0, dz}`` for a vertex at 'pos' with the four bone weights and
         SOURCE group indices of its blend line -- :cpp:member:`side`, :cpp:member:`fade` and the vertex's share of
         :cpp:member:`groups` applied. ``{0, 0, 0}`` for a vertex the push does not reach
         @endrst
         */
        std::array<float, 3> displacement(const float pos[3], const std::array<double, 4>& weights,
                                          const std::array<long long, 4>& indices) const;
    };

    struct VGSplitGroupConfig {
        /**
         * @brief A per-line edit of a vertex buffer, applied before the lines are filtered
         */
        using LineEdit = std::function<ByteVec(const ByteVec&)>;

        /**
         * @brief The component this group's files are written for
         */
        std::string component;

        /**
         * @brief Every component of the target
         */
        std::vector<VGComponentSpec> specs;

        /**
         * @brief
         @rst
         The source ``.ib`` of every drawn object, in draw order. The split needs all of them even
         when this group holds only one: a cut component's vertex set is the union over every
         object's kept triangles, so a group that saw one object would write a blend the other
         object's index buffer cannot index. Empty: the group's own ``ib`` members, in member order
         @endrst
         */
        std::vector<std::string> ibPaths;

        /**
         * @brief
         @rst
         How many bytes one index takes, keyed by the source ``.ib`` path -- 2 for a buffer its
         ``.ini`` declares ``DXGI_FORMAT_R16_UINT``. A path that is not here is 4, which is every
         mod that does not say otherwise.

         The width is carried rather than inferred because it CANNOT be inferred: a 16-bit buffer
         whose byte count divides by 12 reads as 32-bit without complaint, at half the index count
         and with values past the end of the mesh. See :cpp:class:`AGRemapCore::IbFile`
         @endrst
         */
        std::unordered_map<std::string, std::size_t> ibBytesPerIndex;

        /**
         * @brief Applied to every line of the ``Texcoord.buf`` before filtering, or empty
         */
        LineEdit texcoordLineEdit;

        /**
         * @brief Applied to every line of the ``Position.buf`` before filtering, or empty
         */
        LineEdit positionLineEdit;

        /**
         * @brief
         @rst
         Applied, after filtering, to the ``Position.buf`` lines of the vertices the split MIRRORED
         (:cpp:member:`VGComponentBuffers::mirrored`), or empty -- see
         :cpp:func:`VGComponentSplit::mirrorPositionLine`
         @endrst
         */
        LineEdit mirrorLineEdit;

        /**
         * @brief
         @rst
         The inward offset :cpp:member:`mirrorLineEdit` applies, so a copy with a smaller
         :cpp:member:`VGComponentBuffers::mirrorLimits` entry is mirrored at that instead
         (:cpp:func:`VGComponentSplit::mirrorPositionLine`). **Default**: ``0``, limits unused
         @endrst
         */
        float mirrorOffset = 0.0f;

        /**
         * @brief
         @rst
         Whether a MIRRORED copy (:cpp:member:`VGComponentBuffers::mirrored`) takes the source's SECOND UV set
         (``TEXCOORD1``, bytes 12-19 of a 20-byte ``Texcoord.buf`` line) as its first, wherever that set is not zero
         :raw-html:`<br />` :raw-html:`<br />`

         A two-sided cloth shader textures a BACK face through ``TEXCOORD1`` (eg. a dress or skirt lining mapped into
         its own region of the atlas). The mirrored layer stands in
         for those back faces on a one-sided target, so it has to read what they read -- with the front UVs it shows the
         outside's texture instead. **Default**: ``false``
         @endrst
         */
        bool mirrorBackUV = false;

        /**
         * @brief
         @rst
         Pushes applied to the written ``Position.buf`` -- each kept vertex (and its mirrored copy) moves
         HORIZONTALLY away from a push's :cpp:member:`VGPushAway::from` by :cpp:member:`VGPushAway::distance`
         times its weight share on the push's groups, read off the SOURCE blend :raw-html:`<br />`
         :raw-html:`<br />`

         For cloth that clips a limb the target moves differently -- eg. a side coat flap whose chain rides the
         target's pelvis, so the stepping thigh goes through it. Pushed
         outward, it hangs clear. Empty by default
         @endrst
         */
        std::vector<VGPushAway> pushAway;

        /**
         * @brief
         @rst
         When set, the written ``Texcoord.buf`` draws NO OUTLINE (vertex colour alpha 0) on the inner layers of
         the index buffers in :cpp:member:`innerOutlineIbs` -- see :cpp:class:`AGRemapCore::InnerLayerOutline`. Decided on the
         SOURCE mesh, every one of :cpp:member:`ibPaths` covering, so a layer another component's part covers is
         found too; needs the group's ``Position.buf``. Unset by default
         @endrst
         */
        std::optional<InnerLayerOutline> innerOutline;

        /**
         * @brief
         @rst
         Which of :cpp:member:`ibPaths`, by position, :cpp:member:`innerOutline` asks about. Empty: all of them
         @endrst
         */
        std::vector<std::size_t> innerOutlineIbs;
    };

    /**
     * @brief
     @rst
     Splits a mod's buffers for one component of a multi-component target, as a fix over a group of
     resources -- the resource-group counterpart of :cpp:class:`AGRemapCore::RemapBlendResource` :raw-html:`<br />`
     :raw-html:`<br />`

     A mod's ``Blend.buf``, ``Position.buf``, ``Texcoord.buf`` and ``.ib`` files cannot be fixed one
     at a time here: the blend decides which vertices a component keeps, the index buffers decide
     which triangles, and every vertex buffer then has to follow the same vertex set, renumbered the
     same way (issue #190). So the members are fixed together, from the one :cpp:class:`AGRemapCore::VGComponentSplit`
     :raw-html:`<br />` :raw-html:`<br />`

     Members are told apart by :cpp:member:`IniResource::type`: ``blend`` (exactly one), ``position``
     and ``texcoord`` (at most one each) and ``buf`` (the index buffers, any number, matched to
     :cpp:member:`VGSplitGroupConfig::ibPaths` by source path). Every member is an
     :cpp:class:`AGRemapCore::IniFixResource`, read from its ``srcPath`` and written to its ``fixedPath``
     @endrst
     *
     * @param group The group of resources
     * @param config What to split and for which component
     * @param logger Where to narrate, or ``nullptr``
     *
     * @throw std::invalid_argument If the group has no blend member, or a vertex buffer's size is not a whole number of lines
     *
     * @return Whether anything was written
     */
    bool fixVGSplitGroup(IniGroupedResource& group, const VGSplitGroupConfig& config, BaseLogger* logger);

    /**
     * @brief
     @rst
     The split :cpp:func:`fixVGSplitGroup` makes for the config's component, computed without writing anything: the
     group's ``Blend.buf`` member over the index buffers it is given (the config's ``ibPaths``, else its ``ib`` members),
     at their declared widths -- eg. how many vertices the component keeps (``stats.keptVertices``) and which source
     triangles each of its index buffers keeps (``keptTriangleIds``, for moving a draw range onto the split buffer:
     :cpp:func:`IbFile::remapDrawRange`). None when the group has no blend member or its file is not on disk yet (eg. a
     game file downloaded only when the resources are fixed). The config's line edits do not change what it holds
     @endrst
     *
     * @param group The group of resources
     * @param config What to split and for which component
     *
     * @return The component's split buffers, or none
     */
    std::optional<VGComponentBuffers> vgSplitOf(const IniGroupedResource& group, const VGSplitGroupConfig& config);

    /**
     * @brief
     @rst
     What makes a group of resources a split group: the config its fix splits with. Every class whose group is fixed by
     :cpp:func:`fixVGSplitGroup` carries it, so :cpp:func:`VGSplitGroupResource::keptVertices` and
     :cpp:func:`VGSplitGroupResource::remapDrawRange` find each of a file's split groups, whichever class built it
     @endrst
     */
    class VGSplitGroupMixin {
        public:
            virtual ~VGSplitGroupMixin() = default;

            /**
             * @brief What the group splits and for which component
             */
            virtual const VGSplitGroupConfig& splitConfig() const = 0;
    };

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`AGRemapCore::RemapIniGroupedResource` and :cpp:class:`AGRemapCore::VGSplitGroupMixin`

     A group of one mod's buffers, fixed by :cpp:func:`fixVGSplitGroup` -- see there
     @endrst
     */
    class VGSplitGroupResource: public RemapIniGroupedResource, public VGSplitGroupMixin {
        public:
            /**
             * @brief Constructs a new group
             *
             * @param name The name of the group
             * @param resources The group's members, keyed by resource type
             * @param config What to split and for which component
             * @param fixFunc Custom function for fixing the group, overriding #_fix if given
             * @param isBuilt Whether the group is ready to be fixed
             */
            VGSplitGroupResource(std::string name, std::unordered_map<std::string, std::unique_ptr<IniResource>> resources,
                                  VGSplitGroupConfig config, std::function<bool(IniGroupedResource&)> fixFunc = nullptr,
                                  bool isBuilt = true);

            VGSplitGroupConfig config;

            const VGSplitGroupConfig& splitConfig() const override;

            /**
             * @brief
             @rst
             The split this group's fix writes, computed without writing it -- see :cpp:func:`vgSplitOf`
             @endrst
             */
            std::optional<VGComponentBuffers> split() const;

            /**
             * @brief
             @rst
             How many vertices a component keeps: the most any of the file's split groups for it keeps
             (:cpp:func:`IniFile::getGroupedResources`, each a :cpp:class:`VGSplitGroupMixin`, its split computed without
             writing it -- :cpp:func:`vgSplitOf`). None when the
             file has no such group, or none of them can be split yet (eg. its blend is a download not fetched yet)
             @endrst
             *
             * @param iniFile The `.ini` file whose groups are read
             * @param component The component split for
             *
             * @return The number of vertices, or none
             */
            static std::optional<std::size_t> keptVertices(IniFile& iniFile, const std::string& component);

            /**
             * @brief
             @rst
             A numbered draw of the mod's (``drawindexed = <count>, <first>, ...``, eg. a toggled part) moved onto a
             component's split index buffer: the first of the file's split groups for the component that splits the
             index buffer 'ibPath' gives the triangles it keeps (:cpp:func:`IbFile::remapDrawRange`). Every field after
             the first two is kept as written. Returned unchanged when 'value' is no numbered draw (eg. ``auto``) or no
             group splits that index buffer
             @endrst
             *
             * @param iniFile The `.ini` file whose groups are read
             * @param component The component split for
             * @param ibPath The absolute path of the index buffer the draw reads, eg. from :cpp:func:`IniFile::resourcePath`
             * @param value The value of the ``drawindexed``
             *
             * @return The draw's value on the split index buffer
             */
            static std::string remapDrawRange(IniFile& iniFile, const std::string& component, const std::string& ibPath,
                                              const std::string& value);

        protected:
            bool _fix() override;
    };
}

#endif
