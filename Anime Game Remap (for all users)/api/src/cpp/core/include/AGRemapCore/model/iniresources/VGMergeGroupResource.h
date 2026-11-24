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

#ifndef AGRemapCore_VGMergeGroupResource_H
#define AGRemapCore_VGMergeGroupResource_H

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "AGRemapCore/model/buffers/BufValue.h"
#include "AGRemapCore/model/buffers/VGComponentMerge.h"
#include "AGRemapCore/model/iniresources/VGSplitGroupResource.h"
#include "AGRemapCore/model/iniresources/RemapIniResource.h"

namespace AGRemapCore {
    class BaseLogger;

    /**
     * @brief
     @rst
     One source component's files, as a :cpp:class:`AGRemapCore::VGMergeGroupResource` finds them on disk
     @endrst
     */
    struct VGMergeComponentFiles {
        /**
         * @brief The component and its own vertex group row
         */
        VGMergeComponentSpec spec;

        /**
         * @brief This component's ``Blend.buf``
         */
        std::string blendPath;

        /**
         * @brief This component's ``Position.buf``
         */
        std::string positionPath;

        /**
         * @brief This component's ``Texcoord.buf``
         */
        std::string texcoordPath;

        /**
         * @brief
         @rst
         The component's vertex count when its ``Blend.buf`` is not on disk yet -- a game file downloaded only when the
         resources are fixed, after the ``.ini`` file is written (see :cpp:func:`VGMergeGroupConfig::vertexCount`). ``0``
         (the default) when unknown
         @endrst
         */
        long long vertexCount = 0;

        /**
         * @brief
         @rst
         Applied to every line of this component's ``Position.buf`` as it is read, or empty -- eg. the
         Eye moved to the target's eye height (:cpp:member:`GIMIMergeFixerConfig::Component::positionOffset`)
         @endrst
         */
        std::function<ByteVec(const ByteVec&)> positionLineEdit;

        /**
         * @brief
         @rst
         Pushes of this component's vertices by their weight share on the pushes' SOURCE groups, read off this
         component's own blend and positions before :cpp:member:`positionLineEdit` -- see
         :cpp:member:`GIMIMergeFixerConfig::Component::pushAway`. Empty by default
         @endrst
         */
        std::vector<VGPushAway> pushAway;
    };

    /**
     * @brief
     @rst
     One object of the TARGET, and the source objects drawn through it
     @endrst
     */
    struct VGMergeObject {
        /**
         * @brief
         @rst
         The source ``.ib`` this object's group member was collected from -- the representative,
         which is :cpp:member:`members`' first entry. The member resource is matched by this path
         @endrst
         */
        std::string srcPath;

        /**
         * @brief
         @rst
         The source objects this target object draws, as ``(component, .ib path)``, in draw order.
         More than one means a MERGE into a single draw -- YelanTranquil's ``Bang`` and ``Eye`` both
         land on Yelan's head -- which is what saves the second ``.ini`` file a collision would
         otherwise cost
         @endrst
         */
        std::vector<std::pair<std::string, std::string>> members;
    };

    /**
     * @brief
     @rst
     Where one member of a :cpp:struct:`VGMergeObject` sits in the merged index buffer: the range a
     ``drawindexed = <count>, <start>, 0`` draws it with
     @endrst
     */
    struct VGMergeDraw {
        /**
         * @brief The member's source component
         */
        std::string component;

        /**
         * @brief The member's source ``.ib``
         */
        std::string path;

        /**
         * @brief How many indices it draws
         */
        long long count = 0;

        /**
         * @brief The index it starts at: every member before it, one after another
         */
        long long start = 0;
    };

    /**
     * @brief
     @rst
     What a :cpp:class:`AGRemapCore::VGMergeGroupResource` needs beyond its members: every component of the
     SOURCE (the merge is joint -- an index buffer's offset is the sum of the vertices before its
     component) and which source objects each target object draws
     @endrst
     */
    struct VGMergeGroupConfig {
        /**
         * @brief
         @rst
         Every component of the source, in merge order. The first takes offset 0, so its index
         buffers pass through unchanged -- worth putting the biggest there
         @endrst
         */
        std::vector<VGMergeComponentFiles> components;

        /**
         * @brief The target's drawn objects
         */
        std::vector<VGMergeObject> objects;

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
         * @brief
         @rst
         The TARGET's texcoord stride, the floor of the merged buffer's -- see
         :cpp:func:`VGComponentMerge::VGComponentMerge`. ``0`` (the default) is the widest component's
         @endrst
         */
        std::size_t texcoordStride = 0;

        /**
         * @brief
         @rst
         Where a widened texcoord line's padding is copied from -- see
         :cpp:func:`VGComponentMerge::padLines`. ``-1`` (the default) pads with zeros
         @endrst
         */
        long long texcoordPadFrom = -1;

        /**
         * @brief
         @rst
         The index count of a source ``.ib`` that is not on disk yet, keyed by its path -- a game file
         that is downloaded only when the resources are fixed, after the ``.ini`` file that draws it is
         written. A path on disk is measured instead (see :cpp:func:`indexCountOf`)
         @endrst
         */
        std::unordered_map<std::string, long long> indexCounts;

        /**
         * @brief
         @rst
         How many indices a source ``.ib`` holds: its size at its declared width
         (:cpp:member:`ibBytesPerIndex`), else its :cpp:member:`indexCounts` entry, else ``0``
         @endrst
         *
         * @param path The source ``.ib``
         * @return The index count, ``0`` when it is unknown
         */
        long long indexCountOf(const std::string& path) const;

        /**
         * @brief
         @rst
         The range each member of an object draws in the merged index buffer, in draw order: the
         members' index buffers are concatenated, so each starts where the ones before it end. A
         member whose path is empty (``ib = null`` in this state of the mod) draws nothing and takes no
         room. **Empty** when any member's count is unknown -- a guessed count would draw whatever sits
         at that offset, and every member after it too
         @endrst
         *
         * @param object The target object
         * @return Each member's range
         */
        std::vector<VGMergeDraw> drawsOf(const VGMergeObject& object) const;

        /**
         * @brief
         @rst
         Takes a member a collect found (:cpp:func:`ResGroupCollect::GroupedResBuilder::addResource`) as 'component''s
         file, so a group's config need not name its files: a component whose ``blend``, ``position`` or ``texcoord``
         path is empty takes the member of that :cpp:member:`IniResource::type`, and an index buffer (type ``buf``) not
         yet an object's becomes an object of its own, drawn from 'component' -- 2 bytes an index when its `section`_
         declares ``DXGI_FORMAT_R16_UINT`` (:cpp:member:`IniResource::keys`). A path the config already gives is kept
         @endrst
         *
         * @param component The source component the member belongs to -- the first name of the member's resource type
         * @param resource The member
         */
        void addMember(const std::string& component, const IniResource& resource);

        /**
         * @brief
         @rst
         How many vertices the merged buffers hold: the sum over the components with a ``Blend.buf`` of its vertex
         count, read off the file, else the component's :cpp:member:`VGMergeComponentFiles::vertexCount`
         @endrst
         */
        long long vertexCount() const;
    };

    /**
     * @brief
     @rst
     Merges a multi-component mod's buffers onto a single-component target, as a fix over a group of
     resources -- the inverse of :cpp:func:`fixVGSplitGroup` :raw-html:`<br />` :raw-html:`<br />`

     The buffers cannot be fixed one at a time: every component's index buffer shifts by the vertices
     of the components before it, so an index buffer written without knowing the others is wrong. So
     the members are fixed together, from the one :cpp:class:`AGRemapCore::VGComponentMerge` :raw-html:`<br />`
     :raw-html:`<br />`

     Members are told apart by :cpp:member:`IniResource::type`, exactly as the split does it:
     ``blend``, ``position`` and ``texcoord`` (at most one each -- the merged buffer is bound to the
     target's single hash) and ``buf`` (the index buffers, matched to
     :cpp:member:`VGMergeObject::srcPath`). A target object whose component sits at offset 0 and
     draws one source object needs no member at all: its index buffer is already right
     @endrst
     *
     * @param group The group of resources
     * @param config The source's components and the target's objects
     * @param logger Where to narrate, or ``nullptr``
     *
     * @throw std::invalid_argument If the group has no blend member, or a member's source path is not one of the objects'
     *
     * @return Whether anything was written
     */
    bool fixVGMergeGroup(IniGroupedResource& group, const VGMergeGroupConfig& config, BaseLogger* logger);

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`AGRemapCore::RemapIniGroupedResource`

     A group of one mod's buffers, fixed by :cpp:func:`fixVGMergeGroup` -- see there
     @endrst
     */
    class VGMergeGroupResource: public RemapIniGroupedResource {
        public:
            /**
             * @brief Constructs a new group
             *
             * @param name The name of the group
             * @param resources The group's members, keyed by resource type
             * @param config The source's components and the target's objects
             * @param fixFunc Custom function for fixing the group, overriding #_fix if given
             * @param isBuilt Whether the group is ready to be fixed
             */
            VGMergeGroupResource(std::string name, std::unordered_map<std::string, std::unique_ptr<IniResource>> resources,
                                  VGMergeGroupConfig config, std::function<bool(IniGroupedResource&)> fixFunc = nullptr,
                                  bool isBuilt = true);

            VGMergeGroupConfig config;

        protected:
            bool _fix() override;
    };
}

#endif
