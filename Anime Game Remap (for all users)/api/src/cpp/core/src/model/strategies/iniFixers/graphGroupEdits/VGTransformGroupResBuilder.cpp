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

#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/VGTransformGroupResBuilder.h"

#include <utility>

#include "AGRemapCore/model/files/IniFile.h"


namespace AGRemapCore {

    VGTransformGroupResBuilder::VGTransformGroupResBuilder(std::string name, VGTransformConfig config, IniFile* iniFile):
        name_(std::move(name)), config_(std::move(config)), iniFile_(iniFile) {}


    IniGroupedResource* VGTransformGroupResBuilder::build() {
        auto group = std::make_shared<VGTransformGroupResource>(name_, config_, /*isBuilt*/ false);
        groups_.push_back(group);
        return group.get();
    }


    void VGTransformGroupResBuilder::store(IniGroupedResource& resource) {
        if (iniFile_ == nullptr) {
            return;
        }

        for (const std::shared_ptr<VGTransformGroupResource>& group : groups_) {
            if (group.get() == &resource) {
                iniFile_->getGroupedResources().push_back(group);
                return;
            }
        }
    }


    void VGTransformGroupResBuilder::addResource(IniGroupedResource& group, const GraphId& resType, IniResource& resource) {
        // A copy -- see the class's own note. An input the collect only reads (a ResIdentity's plain IniResource) stays one:
        // an IniFixResource made of it would resolve its empty fixed path to the mod's folder
        const std::string folder = iniFile_ == nullptr ? "" : iniFile_->getFolder();
        std::unique_ptr<IniResource> member;
        if (const auto* fixResource = dynamic_cast<const IniFixResource*>(&resource)) {
            member = std::make_unique<IniFixResource>(resource.type, folder, resource.srcPath, fixResource->fixedPath);
        } else {
            member = std::make_unique<IniResource>(resource.type, folder, resource.srcPath);
        }
        member->logger = resource.logger;
        member->keys = resource.keys;

        // Keyed by the resource's whole mod object -- one entry per member, and the string form is only a map key nothing
        // reads back
        const std::string key = std::to_string(resType.iniIndex) + ";" + resType.modObj.first + ";" + resType.modObj.second;
        group.addResource(key, std::move(member));
    }


    const std::vector<std::shared_ptr<VGTransformGroupResource>>& VGTransformGroupResBuilder::groups() const {
        return groups_;
    }
}
