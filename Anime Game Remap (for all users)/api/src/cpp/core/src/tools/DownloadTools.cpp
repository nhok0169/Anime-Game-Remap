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

#include "AGRemapCore/tools/DownloadTools.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <utility>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/data/VertexCountData.h"
#include "AGRemapCore/model/iftemplate/IfTemplate.h"
#include "AGRemapCore/tools/files/FileDownload.h"
#include "AGRemapCore/tools/files/FileService.h"


namespace AGRemapCore {

    const std::string& DownloadTools::downloadFolder() {
        // AGREMAP_DOWNLOAD_FOLDER replaces the published location for the whole run -- a file:// url
        // to a checkout's Data/Mod Downloads tests a download file before it is merged into master,
        // where every fetch of a new file would otherwise 404
        static const std::string folder = []() -> std::string {
            const char* value = std::getenv("AGREMAP_DOWNLOAD_FOLDER");
            if (value != nullptr && *value != '\0') {
                return value;
            }
            return "https://github.com/nhok0169/Anime-Game-Remap/raw/master/Data/Mod%20Downloads";
        }();
        return folder;
    }


    long long DownloadTools::vertexCountOf(const std::string& version, const std::string& modName,
                                            const std::string& component) {
        for (const auto& row : Data::getVertexCountDataRows()) {
            if (row.first.size() == 3 && row.first[0] == version && row.first[1] == modName
                    && row.first[2] == component) {
                return row.second;
            }
        }

        return 0;
    }


    DownloadTools::Download::DownloadConfig DownloadTools::makeConfig() {
        Download::DownloadConfig config{};
        config.filenameKey = IniKeywords::Filename;
        config.valOfPath = [](const std::string& path) { return path; };
        config.runConfig = IfTemplateRunConfig<std::string, std::string>{
            IniKeywords::Run,
            [](const std::string& val) { return val; },
            [](const std::string& name) { return name; }
        };

        return config;
    }


    std::unique_ptr<DownloadTools::Download> DownloadTools::make(const std::string& name, const std::string& urlPath,
                                                                  const std::string& fixedName, KVPs resourceKVPs,
                                                                  KVPs downloadRefKVPs, bool refToSection) {
        return std::make_unique<Download>(
            name,
            std::make_unique<FileDownload>(downloadFolder() + "/" + urlPath, fixedName),
            makeConfig(),
            refToSection,
            std::move(downloadRefKVPs),
            std::move(resourceKVPs));
    }


    std::string DownloadTools::fixedFileName(const std::string& prefix, const std::string& kind,
                                              const std::string& ext) {
        return prefix + kind + IniKeywords::RemapDL + ext;
    }


    std::string DownloadTools::perIniName(const std::string& modName, const std::string& thing, const std::string& iniFile) {
        std::string stem;
        for (char ch : FileService::pathToStr(FileService::strToPath(iniFile).stem())) {
            const unsigned char byte = static_cast<unsigned char>(ch);
            if (byte >= 0x80 || std::isalnum(byte) || ch == '_') {
                stem += ch;
            }
        }
        return modName + IniKeywords::RemapDL + thing + stem;
    }


    std::string DownloadTools::versionFolder(const Version& version) {
        std::string folder = version.toString();
        std::replace(folder.begin(), folder.end(), '.', '_');
        return folder;
    }


    std::string DownloadTools::urlPath(const std::string& charFolder, const std::string& versionFolder,
                                        const std::string& prefix, const std::string& kind,
                                        const std::string& ext) {
        return urlPath("GI", charFolder, versionFolder, prefix, kind, ext);
    }


    std::string DownloadTools::urlPath(const std::string& game, const std::string& charFolder,
                                        const std::string& versionFolder, const std::string& prefix,
                                        const std::string& kind, const std::string& ext) {
        return game + "/" + charFolder + "/" + versionFolder + "/" + prefix + kind + ext;
    }

    std::string DownloadTools::url(const std::string& game, const std::string& charFolder,
                                   const std::string& versionFolder, const std::string& prefix,
                                   const std::string& kind, const std::string& ext) {
        return downloadFolder() + "/" + urlPath(game, charFolder, versionFolder, prefix, kind, ext);
    }


    DownloadTools::KVPs DownloadTools::bufResourceKVPs(int stride) {
        return {{"type", "Buffer"}, {"stride", std::to_string(stride)}};
    }


    DownloadTools::KVPs DownloadTools::ibResourceKVPs() {
        return {{"type", "Buffer"}, {"format", "DXGI_FORMAT_R32_UINT"}};
    }


    void DownloadStore::add(Downloads& downloads, const ModObj& modObj, const std::string& reg,
                             std::unique_ptr<Download> download) {
        downloads[modObj][reg] = download.get();
        owned_.push_back(std::move(download));
    }
}
