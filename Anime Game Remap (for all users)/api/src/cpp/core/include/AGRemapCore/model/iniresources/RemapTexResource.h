#ifndef AGRemapCore_RemapTexResource_H
#define AGRemapCore_RemapTexResource_H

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
#include <string>

#include <memory>

#include "AGRemapCore/model/files/TexCache.h"
#include "AGRemapCore/model/iniresources/RemapIniResource.h"
#include "AGRemapCore/model/strategies/texEditors/BaseTexEditor.h"
#include "AGRemapCore/model/strategies/texEditors/TexCreator.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/BaseTexFilter.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`AGRemapCore::RemapIniResource`

     Class for adding a brand new texture file used by the overall remap process
     :raw-html:`<br />` :raw-html:`<br />`

     .. note::
        #_fix returns ``true`` on success
     @endrst
     */
    class RemapTexAddResource: public RemapIniResource {
        public:

            /**
             * @brief Constructs a new texture-add resource
             *
             * @param iniFolderPath The path to the folder of the .ini file
             * @param srcPath The file path to the resource
             * @param texCreator The texture creator used to create the ``.dds`` file if it's missing
             * @param type The name for the type of resource
             * @param fixFunc Custom function for fixing the resource, overriding #_fix if given
             */
            RemapTexAddResource(const std::string& iniFolderPath, const std::string& srcPath, std::shared_ptr<BaseTexEditor> texCreator,
                                 std::string type = "resourceRemapTexAdd", std::function<bool(RemapTexAddResource&)> fixFunc = nullptr);

            /**
             * @brief
             @rst
             The texture creator used to create the ``.dds`` file if it's missing -- held through its base, so
             a subclass's :cpp:func:`BaseTexEditor::fix` (a `Python`_ one included) is the one that runs, and
             shared with whoever handed it over. ``nullptr`` creates nothing
             @endrst
             */
            std::shared_ptr<BaseTexEditor> texCreator;

            /**
             * @brief
             @rst
             Whether the created texture may be written compressed. ``false`` runs \ref texCreator with its
             compression off -- when it is a :cpp:class:`TexCreator` -- and puts its own setting back afterwards,
             so a creator shared with other resources is left as it was. **Default**: ``true``
             @endrst
             */
            bool compressAllowed = true;

            /**
             * @brief
             @rst
             The run's texture cache, or ``nullptr`` for none -- handed over by
             :cpp:class:`AGRemapCore::RemapService` exactly where a download is handed its
             :cpp:class:`AGRemapCore::DownloadCache`. Not owned
             @endrst
             */
            TexCache* texCache = nullptr;

            /**
             * @brief Custom function for fixing the resource, overriding #_fix if set
             */
            std::function<bool(RemapTexAddResource&)> fixFunc;

            bool srcEncounteredError(const RemapStats& stats) const override;
            bool srcIsFixed(const RemapStats& stats) const override;

            /**
             * @brief Same as #srcEncounteredError for this class (there's no separate fixed-file path -- #srcPath is both the source and the destination)
             */
            bool fixEncounteredError(const RemapStats& stats) const override;

            /**
             * @brief Same as #srcIsFixed for this class (there's no separate fixed-file path -- #srcPath is both the source and the destination)
             */
            bool fixIsFixed(const RemapStats& stats) const override;

            /**
             * @brief Determines whether the resource already exists on disk at #srcPath
             */
            bool fixExists(const RemapStats& stats) const override;

            /**
             * @brief Fixes the resource -- calls #fixFunc if set, otherwise #_fix
             *
             * @return Whether the resource was fixed
             */
            bool fix();

        protected:

            /**
             * @brief Creates the texture file at #srcPath via #texCreator, if it doesn't already exist
             *
             * @return Whether the resource was fixed
             */
            virtual bool _fix();
    };

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`AGRemapCore::RemapIniFixResource`

     Class for editing a texture file used by the overall remap process :raw-html:`<br />`
     :raw-html:`<br />`

     The texture counterpart to :cpp:class:`AGRemapCore::RemapBlendResource`, and shaped like it rather than
     like :cpp:class:`AGRemapCore::RemapTexAddResource`: an **edit** reads one file and writes another, so it
     needs the ``srcPath``/``fixedPath`` pair :cpp:class:`AGRemapCore::RemapIniFixResource` carries. An *add*
     has only the one path, which is why that class sits on :cpp:class:`AGRemapCore::RemapIniResource` instead
     :raw-html:`<br />` :raw-html:`<br />`

     .. note::
        #fixExists is not overridden here -- :cpp:func:`RemapIniFixResource::fixExists` already
        asks the right question for an edit ("is the fixed file on disk at #fixedPath"), exactly as
        :cpp:class:`AGRemapCore::RemapBlendResource` relies on
     @endrst
     */
    class RemapTexEditResource: public RemapIniFixResource {
        public:

            /**
             * @brief Constructs a new texture-edit resource
             *
             * @param iniFolderPath The path to the folder of the .ini file
             * @param srcPath The file path to the resource
             * @param fixedPath The file path to the fixed resource
             * @param texEditor The texture editor used to edit the ``.dds`` file
             * @param type The name for the type of resource
             * @param fixFunc Custom function for fixing the resource, overriding #_fix if given
             */
            RemapTexEditResource(const std::string& iniFolderPath, const std::string& srcPath,
                                  const std::string& fixedPath, std::shared_ptr<BaseTexEditor> texEditor,
                                  std::string type = "resourceRemapTexEdit",
                                  std::function<bool(RemapTexEditResource&)> fixFunc = nullptr);

            /**
             * @brief
             @rst
             The texture editor used to edit the ``.dds`` file -- held through its base, so a subclass's
             :cpp:func:`BaseTexEditor::fix` (a `Python`_ one included) is the one that runs, and shared with
             whoever handed it over. ``nullptr`` edits nothing
             @endrst
             */
            std::shared_ptr<BaseTexEditor> texEditor;

            /**
             * @brief
             @rst
             Whether the edited texture may be written compressed. ``false`` runs \ref texEditor with its
             compression off -- when it is a :cpp:class:`TexEditor` -- and puts its own setting back afterwards,
             so an editor shared with other resources is left as it was. **Default**: ``true``
             @endrst
             */
            bool compressAllowed = true;

            /**
             * @brief
             @rst
             The run's texture cache, or ``nullptr`` for none -- handed over by
             :cpp:class:`AGRemapCore::RemapService` exactly where a download is handed its
             :cpp:class:`AGRemapCore::DownloadCache`. Not owned
             @endrst
             */
            TexCache* texCache = nullptr;

            /**
             * @brief Custom function for fixing the resource, overriding #_fix if set
             */
            std::function<bool(RemapTexEditResource&)> fixFunc;

            bool srcEncounteredError(const RemapStats& stats) const override;
            bool srcIsFixed(const RemapStats& stats) const override;
            bool fixEncounteredError(const RemapStats& stats) const override;
            bool fixIsFixed(const RemapStats& stats) const override;

            /**
             * @brief Fixes the resource -- calls #fixFunc if set, otherwise #_fix
             *
             * @return Whether the resource was fixed
             */
            bool fix();

        protected:

            /**
             * @brief Edits the texture at #srcPath and writes the result to #fixedPath
             *
             * @return Whether the resource was fixed
             */
            virtual bool _fix();
    };

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`AGRemapCore::RemapIniGroupedResource`

     A group of textures where one GUIDES the edit of the others: its member of #guideType -- eg. a slot's diffuse, read as
     an input (:cpp:member:`ResGroupCollect::inputResTypes`) -- is handed to every filter in #filters as its guide
     (:cpp:func:`BaseTexFilter::setGuide`), and then every texture edit among its members (a
     :cpp:class:`RemapTexEditResource`) is fixed. A light map's bands gated by the diffuse beside it is the case. A member
     several groups share (:cpp:member:`ResGroupCollect::perFileResTypes`) is written by the first group to fix it
     (#fixIsFixed)
     @endrst
     */
    class TexGuideGroupResource: public RemapIniGroupedResource {
        public:
            /**
             * @brief Constructs a new group
             *
             * @param name The name of the group
             * @param guideType The :cpp:member:`IniResource::type` of the member that guides
             * @param filters The filters the guide is handed to
             * @param isBuilt Whether the group is ready to be fixed. **Default**: ``true``
             */
            TexGuideGroupResource(std::string name, std::string guideType, std::vector<std::shared_ptr<BaseTexFilter>> filters,
                                  bool isBuilt = true);

            /**
             * @brief The :cpp:member:`IniResource::type` of the member that guides
             */
            std::string guideType;

            /**
             * @brief The filters the guide is handed to
             */
            std::vector<std::shared_ptr<BaseTexFilter>> filters;

            /**
             * @brief Hands the file of the first of 'members' of 'guideType' (none: no file) to every filter of 'filters', then
             *        fixes every texture edit of 'members'
             *
             * @param members The group's members
             * @param guideType The :cpp:member:`IniResource::type` of the member that guides
             * @param filters The filters the guide is handed to
             * @return Whether every texture edit was fixed
             */
            static bool fixGuided(const std::vector<IniResource*>& members, const std::string& guideType,
                                  const std::vector<BaseTexFilter*>& filters);

            /**
             * @brief Whether 'members' have a texture edit and every one is fixed in this run already -- by another group
             *        sharing it
             *
             * @param members The group's members
             * @param stats The run's statistics
             * @return Whether a texture edit exists and all are fixed
             */
            static bool editsFixed(const std::vector<IniResource*>& members, const RemapStats& stats);

            /**
             * @brief Whether every texture edit among 'members' has its fixed file already -- what #fixExists asks of the group
             *
             * @param members The group's members
             * @param stats The run's stats
             * @return Whether every :cpp:class:`RemapTexEditResource` member's fix exists
             */
            static bool editsExist(const std::vector<IniResource*>& members, const RemapStats& stats);

            /**
             * @brief Whether every texture edit of the group is fixed in this run already -- see #editsFixed
             *
             * @param stats The run's statistics
             * @return Whether every texture edit is fixed
             */
            bool fixIsFixed(const RemapStats& stats) const override;

            /**
             * @brief Whether every texture edit of the group is written
             *
             * @param stats The run's statistics
             * @return Whether every texture edit's file exists
             */
            bool fixExists(const RemapStats& stats) const override;

        protected:
            /**
             * @brief Edits the group's texture edits against its guide -- see #fixGuided
             *
             * @return Whether every texture edit was fixed
             */
            bool _fix() override;
    };
}

#endif
