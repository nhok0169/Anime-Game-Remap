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

#include "AGRemapCore/tools/files/FileService.h"
#include "AGRemapCore/model/strategies/iniFixers/IniFileFixContext.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <utility>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/strategies/ModType.h"
#include "AGRemapCore/model/strategies/iniFixers/MigotoFixer.h"
#include "AGRemapCore/model/strategies/iniParsers/MigotoParser.h"


namespace AGRemapCore {
    namespace {

        // Taken from the *parser's* defaults, not the fixer's: MigotoFixer::FixerConfig carries only a
        // section renderer, and the graphs a fixer's groups hold are copies of ones a parser built,
        // so they have to follow the same "run =" edges those did.
        IfTemplateRunConfig<std::string, std::string> fixRunConfig() {
            return MigotoParser<>::defaultConfig().runConfig;
        }
    }


    IniFileFixContext::IniFileFixContext(IniFile* iniFile, std::optional<int> modTypeId,
                                          std::optional<std::string> header, std::optional<std::string> footer):
        RemapIniFixContext<std::string, std::string>(std::move(header), std::move(footer)),
        iniFile_(iniFile), modTypeId_(std::move(modTypeId)) {}


    IniFile* IniFileFixContext::getIniFile() const {
        return iniFile_;
    }


    const std::optional<int>& IniFileFixContext::getModTypeId() const {
        return modTypeId_;
    }


    void IniFileFixContext::setModTypeId(std::optional<int> modTypeId) {
        modTypeId_ = std::move(modTypeId);
    }


    const std::vector<std::string>& IniFileFixContext::getLogs() const {
        return logs_;
    }


    const ModType* IniFileFixContext::modType() const {
        if (!hasIni() || !modTypeId_.has_value()) {
            return nullptr;
        }

        const tsl::ordered_map<int, ModType>& modTypes = iniFile_->getModTypes();
        auto it = modTypes.find(*modTypeId_);

        if (it == modTypes.end()) {
            return nullptr;
        }

        return &it->second;
    }



    Hashes* IniFileFixContext::modTypeHashes() const {
        const ModType* type = modType();
        if (type == nullptr) {
            return nullptr;
        }

        return type->hashes.get();
    }


    Indices* IniFileFixContext::modTypeIndices() const {
        const ModType* type = modType();
        if (type == nullptr) {
            return nullptr;
        }

        return type->indices.get();
    }


    std::optional<Version> IniFileFixContext::version() const {
        if (!hasIni()) {
            return std::nullopt;
        }

        return iniFile_->fromVersion;
    }

    std::optional<std::string> IniFileFixContext::modTypeName() const {
        const ModType* type = modType();
        if (type == nullptr) {
            return std::nullopt;
        }

        return type->name;
    }


    bool IniFileFixContext::hasIni() const {
        return iniFile_ != nullptr;
    }


    std::vector<std::string> IniFileFixContext::modsToFix() const {
        // Empty, and not a stub: this is the equivalent of the original's
        // "ini.availableType.getModsToFix()", which reads ModMappedAssets.fixTo -- a set the
        // pure-Python original declares and never populates anywhere, so it is always empty there
        // too (see PyModMappedAssets' own note on it). A caller that knows better sets
        // MigotoFixer::modsToFix explicitly, which is what IniFile::fix's own fixers do.
        return {};
    }


    std::optional<std::string> IniFileFixContext::fixedFilePath(std::size_t groupInd) const {
        if (!hasIni() || !iniFile_->getFile().has_value()) {
            return std::nullopt;
        }

        std::filesystem::path path = FileService::strToPath(*iniFile_->getFile());
        if (groupInd == 0) {
            return FileService::pathToStr(path);
        }

        // Group 0 is the .ini file's own path; every later group is a copy, named by appending the
        // RemapFix suffix and the index to the base name -- the equivalent of the pure-Python
        // original mutating a deep copy of its FilePath's baseName as it walks the groups.
        //
        // FileService::strToPath around the new name, never `parent_path() / std::string`: on
        // Windows `operator/` reads a narrow string as the ACTIVE CODE PAGE, so a UTF-8 name goes
        // in and a DIFFERENT file comes out -- strToPath's own danger note, and a site the
        // 2026-09-11 sweep missed because it is spelled as a join rather than as a conversion.
        //
        // What it cost: a mod whose .ini is named `mod-自动生成.ini` (a real ChisaParfait mod) got
        // its copy written as `mod-è‡ªåŠ¨ç”ŸæˆRemapFix1.ini`, which RemapService::_origIniPath then
        // could not map back to the .ini it belongs to, so the copy SURVIVED EVERY UNDO -- still
        // carrying remapped sections, so the mod went on drawing on the target with no fix
        // installed. A non-Latin FOLDER name was already covered; the file's own name was not.
        const std::string copyName = FileService::pathToStr(path.stem()) + IniKeywords::RemapFix
            + std::to_string(groupInd) + FileService::pathToStr(path.extension());
        std::filesystem::path copy = path.parent_path() / FileService::strToPath(copyName);

        return FileService::pathToStr(copy);
    }


    bool IniFileFixContext::fixedFileExists() const {
        if (!hasIni() || !iniFile_->getFile().has_value()) {
            return false;
        }

        std::error_code err;
        bool result = std::filesystem::exists(FileService::strToPath(*iniFile_->getFile()), err);
        return result && !err;
    }


    std::string IniFileFixContext::fileTxt() const {
        if (!hasIni()) {
            return "";
        }

        return iniFile_->getFileTxt();
    }


    void IniFileFixContext::setFileTxt(std::string txt) {
        if (!hasIni()) {
            return;
        }

        iniFile_->setFileTxt(std::move(txt));
    }


    void IniFileFixContext::disableIni() {
        if (!hasIni()) {
            return;
        }

        iniFile_->disableIni();
    }


    void IniFileFixContext::log(const std::string& message) {
        // Still kept -- MultiModFixer reads these back through getLogs, so the buffer is not just a
        // fallback. But an AGRemapCore::IniFile DOES have somewhere to print to now (its own
        // optional logger), so a line goes to both rather than only being stored.
        logs_.push_back(message);

        if (hasIni() && iniFile_->logger != nullptr) {
            iniFile_->logger->log(message);
        }
    }


    void IniFileFixContext::writeFixedFile(const std::string& path, const std::string& content) {
        // Binary mode and an explicit truncate, matching IniFile::write's own -- the newline
        // handling is this codebase's own business rather than the OS's, so it behaves identically
        // on every platform.
        //
        // And, like IniFile::write, the SOURCE .ini file's own line ending is restored here. Every
        // generated file goes out through this method rather than through IniFile::write, so
        // leaving it out meant the fix rewrote a CRLF mod as LF even once IniFile::write itself
        // preserved it -- the undo that came afterwards then faithfully preserved the LF it was
        // handed. A generated copy takes its ending from the file it was generated from, which is
        // the only sensible answer for a file that has no prior ending of its own.
        // strToPath, NOT the raw std::string. Handing a narrow string to std::ofstream makes
        // Windows decode it in the ACTIVE CODE PAGE, while every path in this codebase is UTF-8 --
        // so a mod folder named in Korean resolved to a path that does not exist and every .ini
        // file under it was skipped. Reported from a real AyakaSpringBloom mod (2026-09-11).
        std::ofstream out(FileService::strToPath(path), std::ios::binary | std::ios::trunc);
        if (!out) {
            throw std::runtime_error("Unable to open file for writing: " + path);
        }

        const std::string lineEnding = (iniFile_ != nullptr) ? iniFile_->lineEnding() : std::string("\n");
        if (lineEnding != "\n") {
            std::string converted;
            converted.reserve(content.size() + content.size() / 8);

            for (char c : content) {
                if (c == '\n') {
                    converted += lineEnding;
                } else {
                    converted.push_back(c);
                }
            }

            out.write(converted.data(), static_cast<std::streamsize>(converted.size()));
            out.close();
            return;
        }

        out.write(content.data(), static_cast<std::streamsize>(content.size()));
    }


    void IniFileFixContext::setIsFixed(bool isFixed) {
        // Deliberately nothing, exactly as IniFileRemoveContext::setIsFixed does and for the same
        // reason: IniFile::isFixed is protected and owned by IniFile::classify. See
        // IniFixContext::setIsFixed's own note, which says an implementation is free to do nothing.
        (void)isFixed;
    }


    std::unique_ptr<IniFileFixContext::GraphGroups> IniFileFixContext::makeGraphGroups() {
        groupStorages_.push_back(std::make_unique<std::vector<IniGraphGroup<std::string, std::string>>>());
        return std::make_unique<Groups>(*groupStorages_.back(), fixRunConfig());
    }
}
