#ifndef AGRemapCore_TexGuideGroupResBuilder_H
#define AGRemapCore_TexGuideGroupResBuilder_H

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

#include <memory>
#include <string>
#include <vector>

#include "AGRemapCore/model/iniresources/RemapTexResource.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/ResGroupCollect.h"


namespace AGRemapCore {
    class IniFile;
    class BaseTexFilter;

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`ResGroupCollect::GroupedResBuilder`

     The plain-C++ builder of a :cpp:class:`TexGuideGroupResource` for a :cpp:class:`ResGroupCollect` -- a texture edit
     guided by another texture of the same state of the mod (eg. a light map's bands moved where the diffuse beside it says
     so), the same three steps as :cpp:class:`VGMergeGroupResBuilder`: :cpp:func:`build` makes a fresh, not-yet-built
     group, :cpp:func:`addResource` files each member the collect built into it, and :cpp:func:`store` hands the finished
     group to the ``.ini`` file's :cpp:func:`IniFile::getGroupedResources` :raw-html:`<br />` :raw-html:`<br />`

     .. note::
        **The member is COPIED into the group**, for the reason :cpp:class:`VGSplitGroupResBuilder`'s note gives: the
        collect's member lives only as long as the edit. A :cpp:class:`RemapTexEditResource` is copied whole (its editor
        is shared, so every group's copy edits through the same filters); any other member (the guide) is copied as a
        plain :cpp:class:`IniResource` of its type and path, which is all a guide is read for
     @endrst
     */
    class TexGuideGroupResBuilder: public ResGroupCollect<>::GroupedResBuilder {
        public:
            using GraphId = ResGroupCollect<>::GraphId;

            /**
             * @brief Constructs a builder of guided texture edits
             *
             * @param name What every built group is called
             * @param guideType The :cpp:member:`IniResource::type` of the member that guides (see :cpp:class:`TexGuideGroupResource`)
             * @param filters The filters each group points at its guide before its edits run -- shared by every group
             * @param iniFile The ``.ini`` file the built groups are stored into -- borrowed, may be ``nullptr`` (then nothing is stored)
             */
            TexGuideGroupResBuilder(std::string name, std::string guideType, std::vector<std::shared_ptr<BaseTexFilter>> filters,
                                    IniFile* iniFile);

            IniGroupedResource* build() override;
            void store(IniGroupedResource& resource) override;
            void addResource(IniGroupedResource& group, const GraphId& resType, IniResource& resource) override;

            /**
             * @brief The groups built so far -- owned here, shared with the ``.ini`` file once stored
             */
            const std::vector<std::shared_ptr<TexGuideGroupResource>>& groups() const;

        private:
            std::string name_;
            std::string guideType_;
            std::vector<std::shared_ptr<BaseTexFilter>> filters_;
            IniFile* iniFile_;
            std::vector<std::shared_ptr<TexGuideGroupResource>> groups_;
    };
}

#endif
