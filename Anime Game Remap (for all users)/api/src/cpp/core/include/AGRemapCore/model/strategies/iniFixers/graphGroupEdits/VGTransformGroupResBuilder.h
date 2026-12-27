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

#ifndef AGRemapCore_VGTransformGroupResBuilder_H
#define AGRemapCore_VGTransformGroupResBuilder_H

#include <memory>
#include <string>
#include <vector>

#include "AGRemapCore/model/iniresources/VGTransformGroupResource.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/ResGroupCollect.h"


namespace AGRemapCore {

    class IniFile;

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`ResGroupCollect::GroupedResBuilder`

     The plain-C++ builder of an :cpp:class:`VGTransformGroupResource` for a :cpp:class:`ResGroupCollect` -- a mesh's
     positions moved by the vertex groups of the same state of the mod -- the same three steps as :cpp:class:`TexGuideGroupResBuilder`:
     :cpp:func:`build` makes a fresh, not-yet-built group, :cpp:func:`addResource` files each member the collect built into
     it, and :cpp:func:`store` hands the finished group to the ``.ini`` file's :cpp:func:`IniFile::getGroupedResources`
     :raw-html:`<br />` :raw-html:`<br />`

     .. note::
        **The member is COPIED into the group**, for the reason :cpp:class:`VGSplitGroupResBuilder`'s note gives: the
        collect's member lives only as long as the edit. The position buffer the group writes is copied as an
        :cpp:class:`IniFixResource`, an input it only reads as a plain :cpp:class:`IniResource` of its type and path
     @endrst
     */
    class VGTransformGroupResBuilder: public ResGroupCollect<>::GroupedResBuilder {
        public:
            using GraphId = ResGroupCollect<>::GraphId;

            /**
             * @brief Constructs a builder of moved position buffers
             *
             * @param name What every built group is called
             * @param config How each group moves its vertices (see :cpp:class:`VGTransformGroupResource`)
             * @param iniFile The ``.ini`` file the built groups are stored into -- borrowed, may be ``nullptr`` (then nothing is stored)
             */
            VGTransformGroupResBuilder(std::string name, VGTransformConfig config, IniFile* iniFile);

            IniGroupedResource* build() override;
            void store(IniGroupedResource& resource) override;
            void addResource(IniGroupedResource& group, const GraphId& resType, IniResource& resource) override;

            /**
             * @brief The groups built so far -- owned here, shared with the ``.ini`` file once stored
             */
            const std::vector<std::shared_ptr<VGTransformGroupResource>>& groups() const;

        private:
            std::string name_;
            VGTransformConfig config_;
            IniFile* iniFile_;
            std::vector<std::shared_ptr<VGTransformGroupResource>> groups_;
    };
}

#endif
