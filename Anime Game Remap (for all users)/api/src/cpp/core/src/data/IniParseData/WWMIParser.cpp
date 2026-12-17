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

#include "AGRemapCore/data/IniParseData/WWMIParser.h"

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/tools/StringTools.h"


namespace AGRemapCore {
    bool WWMIParser::isWWMICall(const std::string& value) {
        // "$\WWMIv1" -> "\wwmiv1\": a command list of WWMI's own namespace
        static const std::string marker = "\\" + StringTools::toLower(IniKeywords::WWMINamespace.substr(2)) + "\\";
        return StringTools::toLower(value).find(marker) != std::string::npos;
    }


    const std::vector<std::string>& WWMIParser::bypassableBuffers() {
        static const std::vector<std::string> buffers = [] {
            std::vector<std::string> result{IniKeywords::Ib};
            for (int n = 1; n <= 9; ++n) {
                result.push_back("vb" + std::to_string(n));
            }
            return result;
        }();
        return buffers;
    }


    std::optional<int> WWMIParser::slotWithPrefix(const std::pair<std::string, std::string>& obj, const std::string& prefix) {
        if (!obj.first.empty() || !StringTools::startsWith(obj.second, prefix)) {
            return std::nullopt;
        }
        const std::string digits = obj.second.substr(prefix.size());
        if (digits.empty() || digits.size() > 9 || digits.find_first_not_of("0123456789") != std::string::npos) {
            return std::nullopt;
        }
        return std::stoi(digits);
    }
}
