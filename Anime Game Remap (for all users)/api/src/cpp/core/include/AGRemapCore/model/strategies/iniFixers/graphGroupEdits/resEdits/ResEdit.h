#ifndef AGRemapCore_ResEdit_H
#define AGRemapCore_ResEdit_H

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

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <tsl/ordered_map.h>

#include "AGRemapCore/constants/IniGraphReplaceMode.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/BaseIniGraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/IniResEditContext.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     Base class to construct the necessary parts for a particular resource in a ``.ini`` file
     @endrst
     *
     * @tparam K The type of the keys stored in a referenced :cpp:class:`IfContentPart`
     * @tparam V The type of the values stored in a referenced :cpp:class:`IfContentPart`
     * @tparam KeyHash A hasher for ``K``. Defaults to ``std::hash<K>``
     * @tparam KeyEqual An equality comparator for ``K``. Defaults to ``std::equal_to<K>``
     */
    template <typename K = std::string, typename V = std::string, typename KeyHash = std::hash<K>, typename KeyEqual = std::equal_to<K>>
    class BaseResEdit {
        public:

            /**
             * @brief The group of graphs a resource's graph is added to
             */
            using GraphGroups = IIniGraphGroups<K, V, KeyHash, KeyEqual>;

            /**
             * @copydoc BaseIniGraphGroupEdit::Graph
             */
            using Graph = typename GraphGroups::Graph;

            /**
             * @copydoc IIniGraphGroups::Section
             */
            using Section = typename GraphGroups::Section;

            /**
             * @brief The type of part a resource reference lives in
             */
            using ContentPart = IfContentPart<K, V, KeyHash, KeyEqual>;

            /**
             * @copydoc BaseIniGraphGroupEdit::GraphId
             */
            using GraphId = typename BaseIniGraphGroupEdit<K, V, KeyHash, KeyEqual>::GraphId;

            /**
             * @brief The ``.ini`` file this builds resources for
             */
            using Context = IniResEditContext<K, V, KeyHash, KeyEqual>;

            /**
             * @brief
             @rst
             The target `sections`_ that reference the resource -- old `section`_ name mapped to its
             fixed name. Insertion-ordered, because this order decides the built graph's target
             order
             @endrst
             */
            using CollectedSections = tsl::ordered_map<std::string, std::string>;

            /**
             * @brief
             @rst
             A predicate deciding which files to build a resource for -- takes the source file and
             its assigned id (see \ref getFileId). An empty ``std::function`` accepts everything
             @endrst
             */
            using ResourceFilter = std::function<bool(const std::string&, const std::string&)>;

            /**
             * @brief
             @rst
             The domain customization points a resource edit needs, in the same spirit as
             :cpp:class:`IfTemplateRunConfig` :raw-html:`<br />` :raw-html:`<br />`

             A ``.ini`` file's ``filename =`` `KVP`_ is a plain string in a plain C++ caller and a
             ``py::str`` in the `pybind11`_ layer, so neither the key nor the ``V`` <-> file-path
             conversion can be hardcoded here
             @endrst
             */
            struct ResEditConfig {
                /**
                 * @brief The ``.ini`` ``filename`` register key, as a ``K``
                 */
                K filenameKey;


                /**
                 * @brief Converts a ``filename =`` `KVP`_'s value into the file path it names
                 */
                std::function<std::string(const V&)> fileOf;

                /**
                 * @brief The inverse of #fileOf -- builds a ``filename =`` `KVP`_ value from a file path
                 */
                std::function<V(const std::string&)> valOfFile;

                /**
                 * @brief
                 @rst
                 Extra `KVP`_\ s to force onto the generated resource section, replacing the copied
                 value where the key is already there and adding it where it is not
                 :raw-html:`<br />` :raw-html:`<br />`

                 A generated resource section is a COPY of the one the mod wrote, so every key
                 except the filename comes across as the MOD had it. That is right for most of them
                 and wrong for any that describes the file being replaced: a ``stride`` copied from
                 a 12-byte Texcoord still says 12 after the buffer has been written at the target's
                 20, and the buffer is then read 8 bytes short per vertex.

                 Applied only to a part whose filename was actually rewritten, so it reaches the
                 generated resource section and nothing else in the graph
                 @endrst
                 */
                std::vector<std::pair<K, V>> extraKVPs;

                /**
                 * @brief
                 @rst
                 Whether two `section`_\ s naming the SAME source file are each given their own fixed
                 file, rather than both writing one :raw-html:`<br />` :raw-html:`<br />`

                 A replacement's output usually depends on the file alone, so one fixed file for
                 every section naming it is right and saves a copy. A member of a resource GROUP is
                 different: its output depends on the other members too. A merged master whose two
                 variants bind the same ``.ib`` through two sections (``ResourceHead.0`` and
                 ``ResourceHead.1``) over two different blends needs two split index buffers -- each
                 variant keeps a different set of vertices -- and with one shared name the second
                 variant's write would land on the first's file, drawing variant 2 with variant 1's
                 indices.

                 The first section to name a file keeps the plain fixed name, so nothing moves where
                 no file is shared; a later one adds a short hash of its own section name.
                 **Default**: ``false``
                 @endrst
                 */
                bool filePerSection = false;
            };

            /**
             * @brief The name of the type of resource
             */
            std::string resType;

            /**
             * @brief The domain customization points this instance uses
             */
            ResEditConfig config;

            /**
             * @brief
             @rst
             The variables of the list the collect building this edit's resources runs in (handed over by
             :cpp:class:`ResRegCollect`, :cpp:member:`BaseIniPartEdit::runVariables`), for a field naming a variable -- eg.
             :cpp:member:`FileAddCreate::filesVariable`. ``nullptr`` outside a list
             @endrst
             */
            const GraphEditVariables* runVariables = nullptr;

            /**
             * @brief
             @rst
             The mod object to hold the newly created :cpp:class:`IniSectionGraph` for the resource
             @endrst
             */
            GraphId resModObj;

            /**
             * @brief
             @rst
             What to do when the corresponding :cpp:class:`IniSectionGraph` to construct already
             exists
             @endrst
             */
            IniGraphReplaceMode graphReplaceMode;

            /**
             * @brief Constructs a new resource edit
             *
             * @param resType The name of the type of resource
             * @param resModObj The mod object to hold the newly created graph for the resource
             * @param config The domain customization points this instance uses (see #ResEditConfig)
             * @param graphReplaceMode What to do when that graph already exists. **Default**: ``Ignore``
             */
            BaseResEdit(std::string resType, GraphId resModObj, ResEditConfig config,
                         IniGraphReplaceMode graphReplaceMode = IniGraphReplaceMode::Ignore);

            virtual ~BaseResEdit() = default;

            /**
             * @brief Clears any saved state information. No-op by default
             */
            virtual void clear();

            /**
             * @brief
             @rst
             Retrieves a unique id for a file within a single ``.ini`` file :raw-html:`<br />`
             :raw-html:`<br />`

             .. note::
                The value is an opaque within-one-run dictionary key -- never written to a file,
                never persisted, never compared against a previously stored value (the hash that
                *does* reach a filename is the separate ``graphId`` one, which hashes a plain
                string)
             @endrst
             *
             * @param modObj The mod object holding the graph for the resource
             * @param sectionName The name of the `section`_
             * @param partId The id of the part where the file belongs to
             * @param orderInd The specific order index where the file occurs in the part
             * @param file The path for the file
             *
             * @return The unique id for the file
             */
            virtual std::string getFileId(const GraphId& modObj, const std::string& sectionName, std::size_t partId,
                                           long long orderInd, const std::string& file) const;

            /**
             * @brief
             @rst
             Collects the name of the fixed resource `section`_ (used for the ``collectedSections``
             argument of \ref buildResGraph)
             @endrst
             *
             * @param oldResourceName The old name of the resource `section`_
             * @param newResourceName The fixed name for the resource `section`_
             *
             * @return ``(old resource name, new resource name)``
             */
            virtual std::pair<std::string, std::string> collectResourceName(const std::string& oldResourceName,
                                                                            const std::string& newResourceName) const;

            /**
             * @brief Retrieves the name of the fixed resource `section`_
             *
             * @param resource The name of the original resource `section`_
             * @param modName The name of the mod to fix to. **Default**: ``""``
             *
             * @return
             @rst
             The `section`_ name of the fixed resource, or ``std::nullopt`` to indicate there is no
             name change between the original resource
             and the fixed resource
             @endrst
             */
            virtual std::optional<std::string> getFixResourceName(const std::string& resource, const std::string& modName = "") const;

            /**
             * @brief
             @rst
             Adds the unique id for the :cpp:class:`IniSectionGraph` of the resource to the name of
             the file
             @endrst
             *
             * @param file The path to the file to add the id to
             * @param graphId The id to add. **Default**: ``""``
             *
             * @return The file with the id added
             */
            static std::string fileAddGraphId(const std::string& file, const std::string& graphId = "");

            /**
             * @brief Retrieves the file path to the fixed resource
             *
             * @param file The file path to the original resource
             * @param modName The name of the mod to fix to. **Default**: ``""``
             * @param graphId The unique id for the graph of the resource. **Default**: ``""``
             *
             * @return The file path to the fixed resource
             */
            virtual std::string getFixFile(const std::string& file, const std::string& modName = "",
                                            const std::string& graphId = "") const;

            /**
             * @brief
             @rst
             Builds the model for one resource **and stores it** :raw-html:`<br />`
             :raw-html:`<br />`

             The one place the concrete resource-edit classes genuinely differ: each builds a
             different kind of :cpp:class:`IniResource`. Storing is part of the same call rather than
             a separate step, because a built model is opaque to this class -- it is never read back
             :raw-html:`<br />` :raw-html:`<br />`

             The default builds a plain :cpp:class:`IniResource` from 'srcPath', ignoring 'fixedPath'
             @endrst
             *
             * @param resType The name for the type of resource
             * @param srcPath The file path to the original resource
             * @param fixedPath The file path to the fixed resource. Empty for an edit that has no separate fixed path
             * @param modName The name of the mod to fix to
             * @param fileKey The assigned id for the source file (see \ref getFileId)
             * @param ctx The .ini file the resource is being built for
             */
            virtual void buildResModel(const std::string& resType, const std::string& srcPath, const std::string& fixedPath,
                                        const std::string& modName, const std::string& fileKey, Context& ctx);

            /**
             * @brief
             @rst
             Builds and saves the resources, given the :cpp:class:`IniSectionGraph` for a resource
             @endrst
             *
             * @param graph The graph for the particular resource
             * @param ctx The .ini file to build the resource for
             * @param modName The name of the mod to fix to. **Default**: ``""``
             * @param resourceFilter Which files to build the resource for -- empty accepts everything. **Default**: empty
             * @param graphId The unique id for the graph of the resource. **Default**: ``""``
             * @param resModObj The mod object used to create the unique id for the resources, or ``nullptr`` for \ref resModObj. **Default**: ``nullptr``
             */
            virtual void buildResModels(Graph& graph, Context& ctx, const std::string& modName = "",
                                         const ResourceFilter& resourceFilter = {}, const std::string& graphId = "",
                                         const GraphId* resModObj = nullptr);

            /**
             * @brief
             @rst
             The name a `section`_ that was *not* collected gets renamed to -- \ref
             getFixResourceName, or the `section`_'s own name when that reports no change
             @endrst
             *
             * @param sectionName The name of the `section`_
             * @param modName The name of the mod to fix to. **Default**: ``""``
             */
            virtual std::string renameUncollectedSection(const std::string& sectionName, const std::string& modName = "") const;

            /**
             * @brief
             @rst
             The `sections`_ a resource's graph is built from: the .ini file's own, plus any of
             'targetSectionNames' the file does not declare and a graph in 'graphGroups' holds
             :raw-html:`<br />` :raw-html:`<br />`

             What it is for: a resource a FIX declares, as a section of one of its own graphs rather
             than of the .ini file (a download the fix adds, say). Without it the resource's graph is
             given a target it has no section for, the edited copy is never built, and the
             references collected to it are repointed at a name nothing declares. The .ini file's
             own section wins over a graph's of the same name
             @endrst
             *
             * @param ctx The associated original .ini file being fixed
             * @param graphGroups The group of graphs for each .ini file
             * @param targetSectionNames The resources' `sections`_
             */
            std::unordered_map<std::string, Section*> sourceSections(Context& ctx, GraphGroups& graphGroups,
                                                                    const std::vector<std::string>& targetSectionNames) const;

            /**
             * @brief
             @rst
             Retrieves the particular :cpp:class:`IniSectionGraph` for the resource
             @endrst
             *
             * @param collectedSections The target `sections`_ that reference the resource
             * @param ctx The associated original .ini file being fixed
             * @param graphGroups The group of graphs for each .ini file
             * @param modName The name of the mod to fix to. **Default**: ``""``
             * @param rename Whether to rename the `sections`_ for the graph. **Default**: ``true``
             * @param copySections Whether to make a deep copy of the `sections`_ referenced by the graph. **Default**: ``false``
             *
             * @return The retrieved graph, or ``nullptr``
             */
            virtual Graph* getResGraph(const CollectedSections& collectedSections, Context& ctx, GraphGroups& graphGroups,
                                        const std::string& modName = "", bool rename = true, bool copySections = false);

            /**
             * @brief
             @rst
             Builds the :cpp:class:`IniSectionGraph` and the corresponding models for the resources
             @endrst
             *
             * @param collectedSections The target `sections`_ that reference the resource
             * @param ctx The associated original .ini file being fixed
             * @param graphGroups The group of graphs to edit for each .ini file
             * @param modName The name of the mod to fix to. **Default**: ``""``
             * @param resourceFilter Which files to build the resource for. **Default**: empty
             * @param copySections Whether to deep-copy the `sections`_ referenced by the graph. **Default**: ``false``
             *
             * @return
             @rst
             The same groups that were passed in, now including the newly created graph for the
             resource (reachable via \ref resModObj)
             @endrst
             */
            virtual GraphGroups& buildResources(const CollectedSections& collectedSections, Context& ctx, GraphGroups& graphGroups,
                                                 const std::string& modName = "", const ResourceFilter& resourceFilter = {},
                                                 bool copySections = false);
    };


    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`BaseResEdit`

     Class to only build the :cpp:class:`IniSectionGraph` for the original collected resource
     @endrst
     *
     * @tparam K The type of the keys stored in a referenced :cpp:class:`IfContentPart`
     * @tparam V The type of the values stored in a referenced :cpp:class:`IfContentPart`
     * @tparam KeyHash A hasher for ``K``. Defaults to ``std::hash<K>``
     * @tparam KeyEqual An equality comparator for ``K``. Defaults to ``std::equal_to<K>``
     */
    template <typename K = std::string, typename V = std::string, typename KeyHash = std::hash<K>, typename KeyEqual = std::equal_to<K>>
    class ResIdentity: public BaseResEdit<K, V, KeyHash, KeyEqual> {
        public:
            using Base = BaseResEdit<K, V, KeyHash, KeyEqual>;
            using Graph = typename Base::Graph;
            using GraphId = typename Base::GraphId;
            using Context = typename Base::Context;
            using ResourceFilter = typename Base::ResourceFilter;

            /**
             * @brief Whether to build the models for the resources
             */
            bool createResModel;

            /**
             * @brief Constructs a new identity resource edit
             *
             * @param resModObj The mod object to hold the newly created graph for the resource
             * @param config The domain customization points this instance uses
             * @param createResModel Whether to build the models for the resources. **Default**: ``true``
             */
            ResIdentity(GraphId resModObj, typename Base::ResEditConfig config, bool createResModel = true);

            /**
             * @brief
             @rst
             Always ``std::nullopt`` -- an identity edit never renames the resource `section`_
             @endrst
             *
             * @param resource The name of the original resource `section`_. Unused
             * @param modName The name of the mod to fix to. Unused. **Default**: ``""``
             */
            std::optional<std::string> getFixResourceName(const std::string& resource, const std::string& modName = "") const override;

            /**
             * @brief Builds the resource models, unless \ref createResModel is ``false``
             *
             * @param graph The graph for the particular resource
             * @param ctx The .ini file to build the resource for
             * @param modName The name of the mod to fix to. **Default**: ``""``
             * @param resourceFilter Which files to build the resource for. **Default**: empty
             * @param graphId The unique id for the graph of the resource. **Default**: ``""``
             * @param resModObj The mod object used to create the unique id for the resources. **Default**: ``nullptr``
             */
            void buildResModels(Graph& graph, Context& ctx, const std::string& modName = "",
                                 const ResourceFilter& resourceFilter = {}, const std::string& graphId = "",
                                 const GraphId* resModObj = nullptr) override;
    };


    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`BaseResEdit`

     Class that creates the necessary parts for a fixed resource by building upon the existing
     :cpp:class:`IniSectionGraph` of the original resource
     @endrst
     *
     * @tparam K The type of the keys stored in a referenced :cpp:class:`IfContentPart`
     * @tparam V The type of the values stored in a referenced :cpp:class:`IfContentPart`
     * @tparam KeyHash A hasher for ``K``. Defaults to ``std::hash<K>``
     * @tparam KeyEqual An equality comparator for ``K``. Defaults to ``std::equal_to<K>``
     */
    template <typename K = std::string, typename V = std::string, typename KeyHash = std::hash<K>, typename KeyEqual = std::equal_to<K>>
    class ResReplace: public BaseResEdit<K, V, KeyHash, KeyEqual> {
        public:
            using Base = BaseResEdit<K, V, KeyHash, KeyEqual>;
            using Graph = typename Base::Graph;
            using GraphId = typename Base::GraphId;
            using Context = typename Base::Context;
            using ResourceFilter = typename Base::ResourceFilter;
            using CollectedSections = typename Base::CollectedSections;
            using GraphGroups = typename Base::GraphGroups;

            using Base::Base;

            /**
             * @brief
             @rst
             Builds and saves the resources, renaming every referenced file to its fixed path along
             the way (unlike :cpp:func:`BaseResEdit::buildResModels`, which only ever appends a
             graph id)
             @endrst
             *
             * @param graph The graph for the particular resource
             * @param ctx The .ini file to build the resource for
             * @param modName The name of the mod to fix to. **Default**: ``""``
             * @param resourceFilter Which files to build the resource for. **Default**: empty
             * @param graphId The unique id for the graph of the resource. **Default**: ``""``
             * @param resModObj The mod object used to create the unique id for the resources. **Default**: ``nullptr``
             */
            void buildResModels(Graph& graph, Context& ctx, const std::string& modName = "",
                                 const ResourceFilter& resourceFilter = {}, const std::string& graphId = "",
                                 const GraphId* resModObj = nullptr) override;

            /**
             * @brief Builds an :cpp:class:`IniFixResource` (which carries both paths), and stores it
             *
             * @param resType The name for the type of resource
             * @param srcPath The file path to the original resource
             * @param fixedPath The file path to the fixed resource
             * @param modName The name of the mod to fix to. Unused by this edit
             * @param fileKey The assigned id for the source file
             * @param ctx The .ini file the resource is being built for
             */
            void buildResModel(const std::string& resType, const std::string& srcPath, const std::string& fixedPath,
                                const std::string& modName, const std::string& fileKey, Context& ctx) override;

        protected:
            /**
             * @brief
             @rst
             The `KVPs`_ written into a resource `section`_ whose file this edit has just replaced, about that file
             rather than about the mod :raw-html:`<br />` :raw-html:`<br />`

             **Default**: :cpp:member:`ResEditConfig::extraKVPs`
             @endrst
             *
             * @param srcPath The absolute file path to the original resource
             *
             * @return The `KVPs`_
             */
            virtual std::vector<std::pair<K, V>> fileKVPs(const std::string& srcPath) const;
    };


    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`BaseResEdit`

     Class that creates the necessary parts for a brand-new fixed resource, building its
     `sections`_ from scratch rather than from the ``.ini`` file's existing ones
     @endrst
     *
     * @tparam K The type of the keys stored in a referenced :cpp:class:`IfContentPart`
     * @tparam V The type of the values stored in a referenced :cpp:class:`IfContentPart`
     * @tparam KeyHash A hasher for ``K``. Defaults to ``std::hash<K>``
     * @tparam KeyEqual An equality comparator for ``K``. Defaults to ``std::equal_to<K>``
     */
    template <typename K = std::string, typename V = std::string, typename KeyHash = std::hash<K>, typename KeyEqual = std::equal_to<K>>
    class ResCreate: public BaseResEdit<K, V, KeyHash, KeyEqual> {
        public:
            using Base = BaseResEdit<K, V, KeyHash, KeyEqual>;
            using Graph = typename Base::Graph;
            using Section = typename Base::Section;
            using GraphId = typename Base::GraphId;
            using Context = typename Base::Context;
            using CollectedSections = typename Base::CollectedSections;
            using GraphGroups = typename Base::GraphGroups;

            using Base::Base;

            /**
             * @brief
             @rst
             Builds a `section`_ for the resource :raw-html:`<br />` :raw-html:`<br />`

             **The implementation keeps ownership** of whatever it returns, for as long as the graph
             built from it lives -- the graph only borrows its `sections`_ unless it was asked to
             copy them (see :cpp:class:`IniSectionGraph`'s own note)
             @endrst
             *
             * @param sectionName The name for the `section`_
             * @param modName The name of the mod to fix to
             *
             * @return The generated `section`_, or ``nullptr`` to skip it
             */
            virtual Section* buildSection(const std::string& sectionName, const std::string& modName) = 0;

            /**
             * @brief
             @rst
             ``(new name, new name)`` -- a created resource has no "old" name to collect, so both
             halves are the fixed one
             @endrst
             *
             * @param oldResourceName The old name of the resource `section`_. Unused
             * @param newResourceName The fixed name for the resource `section`_
             */
            std::pair<std::string, std::string> collectResourceName(const std::string& oldResourceName,
                                                                     const std::string& newResourceName) const override;

            /**
             * @brief
             @rst
             Retrieves the resource's graph, building its `sections`_ from scratch via \ref
             buildSection rather than from the ``.ini`` file's existing ones
             @endrst
             *
             * @param collectedSections The target `sections`_ that reference the resource
             * @param ctx The associated original .ini file being fixed
             * @param graphGroups The group of graphs for each .ini file
             * @param modName The name of the mod to fix to. **Default**: ``""``
             * @param rename Ignored -- a created graph's `sections`_ are already built under their fixed names. **Default**: ``true``
             * @param copySections Whether to deep-copy the built `sections`_. **Default**: ``false``
             *
             * @return The retrieved graph, or ``nullptr``
             */
            Graph* getResGraph(const CollectedSections& collectedSections, Context& ctx, GraphGroups& graphGroups,
                                const std::string& modName = "", bool rename = true, bool copySections = false) override;
    };
}

#include "ResEdit.tpp"

namespace AGRemapCore {
    // note: every translation unit that uses these with <std::string, std::string> would otherwise
    //   instantiate all of their member bodies itself; they are compiled once, in
    //   src/model/strategies/iniFixers/graphGroupEdits/resEdits/ResEditInstantiation.cpp, instead. Any other instantiation still happens implicitly.
    extern template class BaseResEdit<std::string, std::string>;
    extern template class ResReplace<std::string, std::string>;
    extern template class ResIdentity<std::string, std::string>;
    extern template class ResCreate<std::string, std::string>;
}

#endif
