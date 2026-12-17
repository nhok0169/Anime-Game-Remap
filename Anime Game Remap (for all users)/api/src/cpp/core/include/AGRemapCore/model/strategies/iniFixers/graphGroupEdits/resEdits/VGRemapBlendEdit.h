#ifndef AGRemapCore_VGRemapBlendEdit_H
#define AGRemapCore_VGRemapBlendEdit_H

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

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/model/VGRemap.h"
#include "AGRemapCore/model/Version.h"
#include "AGRemapCore/model/buffers/BufElementType.h"
#include "AGRemapCore/model/buffers/WWMIBlend.h"
#include "AGRemapCore/model/iniresources/RemapBlendResource.h"
#include "AGRemapCore/model/strategies/ModType.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/BlendEdit.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`RemapBlendReplace`

     A ``Blend.buf`` replacement that actually **remaps the vertex groups** :raw-html:`<br />`
     :raw-html:`<br />`

     :cpp:class:`RemapBlendReplace` deliberately does not, for a plain C++ caller: its own class
     note says it inherits :cpp:func:`ResReplace::buildResModel`, which builds a plain
     :cpp:class:`IniFixResource` -- a straight **copy** of the ``Blend.buf``, with the source mod's
     vertex-group weights left exactly as they were. Only the `pybind11`_ layer overrides it, and it
     does so by reading the remap off a *`Python`_* ``ModType``, which a C++ caller has nothing to
     hand it. This class is that missing override, done against
     :cpp:func:`ModType::getVGRemap` :raw-html:`<br />` :raw-html:`<br />`

     **Every fix that touches a** ``Blend.buf`` **wants this one, not the base.** The inherited
     behaviour is not a milder version of the same thing -- it is the bug it looks like in game. The
     boss reads the character's blend weights against its own skeleton, every vertex binds to a bone
     that means something else on the target rig, and the mesh scatters into loose polygons. A
     remapped ``.ini``
     pointing at an unremapped ``.buf`` is *worse* than emitting nothing, because every observable
     signal -- the section names, the file on disk, the fix's own summary line -- says it worked

     :raw-html:`<br />`

     .. note::
        The :cpp:class:`ModType` and both versions are handed in at construction rather than read
        from the :cpp:class:`IniResEditContext` that :cpp:func:`buildResModel` receives, which
        exposes neither. A fixer that owns its own :cpp:class:`IniFileFixContext` has all three to
        hand (:cpp:func:`IniFileFixContext::modType`, :cpp:func:`IniFileFixContext::version`, and
        the ``.ini`` file's own ``toVersion``)

     .. note::
        When the :cpp:class:`ModType` has no remap for this pair of mods, this falls back to the
        base rather than writing a plain copy under a remapped name. A missing remap is a real
        answer -- some pairs genuinely share a skeleton -- but it is not the same as *having*
        applied one, and the two should not be indistinguishable on disk
     @endrst
     *
     * @tparam K The type of the keys stored in a referenced :cpp:class:`IfContentPart`
     * @tparam V The type of the values stored in a referenced :cpp:class:`IfContentPart`
     * @tparam KeyHash A hasher for ``K``. Defaults to ``std::hash<K>``
     * @tparam KeyEqual An equality comparator for ``K``. Defaults to ``std::equal_to<K>``
     */
    template <typename K = std::string, typename V = std::string, typename KeyHash = std::hash<K>, typename KeyEqual = std::equal_to<K>>
    class VGRemapBlendReplace: public RemapBlendReplace<K, V, KeyHash, KeyEqual> {
        public:

            /**
             * @brief The base class this edit derives from
             */
            using Base = RemapBlendReplace<K, V, KeyHash, KeyEqual>;

            /**
             * @copydoc BaseResEdit::GraphId
             */
            using GraphId = typename Base::GraphId;

            /**
             * @copydoc BaseResEdit::ResEditConfig
             */
            using ResEditConfig = typename Base::ResEditConfig;

            /**
             * @copydoc BaseResEdit::Context
             */
            using Context = typename Base::Context;

            /**
             * @brief Constructs a new vertex-group-remapping ``Blend.buf`` replacement
             *
             * @param resModObj The mod object to hold the newly created graph for the resource
             * @param config The domain customization points this instance uses
             * @param modType
             @rst
             The mod type being fixed **from** -- where the vertex group remap comes from.
             **Borrowed**, and a ``nullptr`` falls back to the base
             @endrst
             * @param fromVersion The version of the ``.ini`` file being fixed. **Default**: ``std::nullopt``
             * @param toVersion The version being fixed to. **Default**: ``std::nullopt``
             * @param resType
             @rst
             The name of the type of resource :raw-html:`<br />` :raw-html:`<br />`

             **Default**: ``"blend"``, **not** :cpp:class:`RemapBlendReplace`'s own
             ``"resourceRemapBlend"``. This string becomes :cpp:member:`IniResource::type`, which is
             what :cpp:func:`RemapStats::get` looks the resource up by -- and that only knows the
             short kind names (``blend``/``position``/``texcoord``/...). Anything else resolves to
             ``nullptr``, and the resource is then fixed correctly but counted nowhere: the summary
             reports ``0 Blend.buf files`` while the files sit on disk
             @endrst
             * @param resSubType The name of the subtype of the resource. **Default**: none
             * @param fromComp The specific component to remap from. **Default**: none
             * @param toComp The specific component to remap to. **Default**: none
             */
            VGRemapBlendReplace(GraphId resModObj, ResEditConfig config, const ModType* modType,
                                 std::optional<Version> fromVersion = std::nullopt,
                                 std::optional<Version> toVersion = std::nullopt,
                                 std::string resType = "blend",
                                 std::optional<std::string> resSubType = std::nullopt,
                                 std::optional<std::string> fromComp = std::nullopt,
                                 std::optional<std::string> toComp = std::nullopt);

            /**
             * @brief The mod type the vertex group remap comes from -- borrowed, may be ``nullptr``
             */
            const ModType* modType;

            /**
             * @brief
             @rst
             The mod name the vertex group row is looked up under, in place of the mod being fixed to
             :raw-html:`<br />` :raw-html:`<br />`

             A fixer whose target is ONE COMPONENT of a skin fixes to that component's own mod type (eg.
             ``MiyabiBlossomDress``), while the skin's rows are filed under the skin with a component
             column (``MiyabiBlossom``, ``Dress``) -- :cpp:member:`toComp` names the component, this the
             skin. **Default**: ``std::nullopt``, the mod being fixed to
             @endrst
             */
            std::optional<std::string> rowModName;

            /**
             * @brief
             @rst
             The vertex group row given outright, used in place of looking one up in :cpp:member:`modType`'s
             asset tables -- a table the caller built, eg. a row composed with another map. **Default**:
             ``std::nullopt``, the row is looked up
             @endrst
             */
            std::optional<VGRemap> row;

            /**
             * @brief The version of the ``.ini`` file being fixed
             */
            std::optional<Version> fromVersion;

            /**
             * @brief The version being fixed to
             */
            std::optional<Version> toVersion;

            /**
             * @brief
             @rst
             What fixes the built resource in place of :cpp:class:`RemapBlendResource`'s own remap -- eg. a
             blend whose true bone ids live in another buffer. It is handed the resource, and returns whether
             the fixed file was written :raw-html:`<br />` :raw-html:`<br />`

             **Default**: an empty function, the resource's own remap
             @endrst
             */
            std::function<bool(RemapBlendResource&)> fixFunc;

            /**
             * @brief
             @rst
             A variable of the list this edit runs in (:cpp:member:`BaseResEdit::runVariables`) holding a
             :cpp:struct:`WWMIBlend::RemapInputs`: the blend is then remapped over them, in place of \ref fixFunc -- by
             :cpp:func:`WWMIBlend::writeRemap` (the blend remap of a target past 256 bones) where they name remap files, else by
             :cpp:func:`WWMIBlend::remapThroughVertexVG` where the mod has its own ``BlendRemapVertexVG.buf``, else by
             :cpp:func:`WWMIBlend::liftLegacy` where they carry a legacy lift -- the inputs decided by a step of the list for
             the mod being fixed. A variable that does not exist, holds something else, or asks for none of the three leaves
             \ref fixFunc. **Default**: empty
             @endrst
             */
            std::string remapInputs;

            /**
             * @brief
             @rst
             Vertex groups that move as one part: each key is a ROOT group of the source, and every group
             in its list is remapped to whatever the root is remapped to -- a chain the target has no
             counterpart for, pinned to the bone it hangs from. A root the remap has no entry for leaves its
             chain as the remap has it :raw-html:`<br />` :raw-html:`<br />`

             **Default**: empty
             @endrst
             */
            std::map<long long, std::vector<long long>> anchorChains;

            /**
             * @brief
             @rst
             The line layout of the source ``Blend.buf``, decided from its path -- eg. a layout whose
             number of bone influences per vertex is read off the file's size. Given the source file's
             path :raw-html:`<br />` :raw-html:`<br />`

             **Default**: an empty function, :cpp:class:`BlendFile`'s default layout
             @endrst
             */
            std::function<std::vector<std::unique_ptr<BufElementType>>(const std::string& srcPath)> elements;

            /**
             * @brief
             @rst
             A buffer of bone ids beside the fixed ``Blend.buf`` that names the bones for it, and keeps the same
             slots when \ref influences changes the blend's width
             @endrst
             */
            struct PairedIds {
                /**
                 * @brief The path to the buffer
                 */
                std::string path;

                /**
                 * @brief The bytes of one id
                 */
                std::size_t idBytes = 2;
            };

            /**
             * @brief
             @rst
             How many (weight, index) slots each vertex of the fixed ``Blend.buf`` carries -- the width the target's
             draws read -- or 0 to keep the source's :raw-html:`<br />` :raw-html:`<br />`

             After the blend is remapped (by \ref fixFunc or the resource's own remap) it is made this wide with
             :cpp:func:`BlendFile::setInfluences`, the buffers \ref pairedIds names keep the same slots
             (:cpp:func:`BlendFile::keepSlots`), and the generated resource `section`_ declares the new ``stride``. A
             source already this wide is left alone, and its section gets no ``stride`` :raw-html:`<br />`
             :raw-html:`<br />`

             **Default**: ``0``
             @endrst
             */
            std::size_t influences = 0;

            /**
             * @brief
             @rst
             The id buffers beside the fixed ``Blend.buf`` that follow its slots when \ref influences changes its
             width, given the source file's path. The first names the bones the blend's slots are merged by
             :raw-html:`<br />` :raw-html:`<br />`

             **Default**: an empty function, none
             @endrst
             */
            std::function<std::vector<PairedIds>(const std::string& srcPath)> pairedIds;

            /**
             * @brief
             @rst
             Builds a real :cpp:class:`RemapBlendResource`, carrying the vertex group remap
             :cpp:func:`ModType::getVGRemap` gives for this pair of mods (with \\ref anchorChains pinned),
             \\ref fixFunc and the line layout \\ref elements gives :raw-html:`<br />`
             :raw-html:`<br />`

             The resource's ``type`` is this edit's own ``resType``, not the 'resType' argument --
             the same as the `pybind11`_ override
             @endrst
             *
             * @param resType The name for the type of resource. Unused -- see above
             * @param srcPath The file path to the original resource
             * @param fixedPath The file path to the fixed resource
             * @param modName The name of the mod to fix to
             * @param fileKey The assigned id for the source file
             * @param ctx The .ini file the resource is being built for
             */
            void buildResModel(const std::string& resType, const std::string& srcPath, const std::string& fixedPath,
                                const std::string& modName, const std::string& fileKey, Context& ctx) override;

        protected:
            /**
             * @brief
             @rst
             :cpp:member:`ResEditConfig::extraKVPs`, and the new ``stride`` when \ref influences changes the width of
             the file at 'srcPath'
             @endrst
             *
             * @param srcPath The absolute file path to the original resource
             *
             * @return The `KVPs`_
             */
            std::vector<std::pair<K, V>> fileKVPs(const std::string& srcPath) const override;

        private:
            // The source's width and the fixed line's bytes at \ref influences, from \ref elements
            std::pair<std::size_t, std::size_t> widths(const std::string& srcPath) const;
    };
}

#include "VGRemapBlendEdit.tpp"

#endif
