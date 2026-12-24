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

#include "AGRemapCore/data/IniFixData/Mornye/MornyeList.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollect.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/ChannelMapFilter.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/GuidedScaleFilter.h"
#include "AGRemapCore/tools/files/FileService.h"


namespace AGRemapCore {
    namespace {
        using L = WWMIList;

        // the top of the band both characters' body diffuses fill -- no table yet
        constexpr int AlphaMax = 111;

        std::function<void(TextureFile&)> run(ChannelMapFilter filter) {
            return [filter](TextureFile& tex) mutable { filter.transform(tex); };
        }

        // a material's number on the skin, from its number on her
        using Renumber = std::function<long long(long long)>;

        // a code map's filter: both of a texel's materials renumbered
        std::function<void(TextureFile&)> codeMap(const Renumber& rule) {
            std::vector<std::uint8_t> table;
            for (long long material = 0; material < 16; ++material) {
                table.push_back(static_cast<std::uint8_t>(rule(material)));
            }
            return run(ChannelMapFilter::codeMap(std::move(table)));
        }

        // her upper body's code map, on the skin's cloth:
        //   - a cloth texel (her cloth is the skin's fur)
        //   - every texel of a map with no material but skin: its author marked nothing, and the skin's shader warms cloth of its
        //     skin code. Any other map keeps its skin: as cloth, skin shines where the mod's normal map is smooth
        // every other material keeps its number: one neither character has gets no highlight from either shader, so it stays matte
        std::function<void(TextureFile&)> upperCodes(const L::FixerRun& fix) {
            const auto code = [&fix](const std::string& part) {
                return fix.source->required(&ModType::getMaterialCode, "getMaterialCode", "component3", "upperDetail.material" + part, fix.from); };
            const long long skin = code(".skin"), cloth = code(".cloth");
            const long long targetCloth = fix.target->required(&ModType::getMaterialCode, "getMaterialCode", "component3", "upperDetail.material.cloth", fix.to);
            const auto unmarked = codeMap([=](long long) { return targetCloth; });
            const auto marked = codeMap([=](long long material) { return material == cloth ? targetCloth : material; });
            return [=](TextureFile& tex) {
                const std::vector<std::uint8_t> codes = tex.shaderChannel(0);
                (std::all_of(codes.begin(), codes.end(), [=](std::uint8_t code) { return code == skin; }) ? unmarked : marked)(tex);
            };
        }

        // her coat's: her cloths, every number below her metal, reflect the matcap's rainbow, where the skin's coat reflects the
        // matcap's grey for each number it has: they take one it has not. Every other number stays
        Renumber coatMaterials(const L::FixerRun& fix) {
            const auto code = [&fix](const std::string& part) {
                return fix.source->required(&ModType::getMaterialCode, "getMaterialCode", "component5", "lowerDetail.material" + part, fix.from); };
            const long long metal = code(".metal");
            const long long plain = fix.target->required(&ModType::getMaterialCode, "getMaterialCode", "component5", "coatDetail.material.plain", fix.to);
            return [=](long long material) { return material < metal ? plain : material; };
        }

        std::function<void(TextureFile&)> coatCodes(const L::FixerRun& fix) {
            return codeMap(coatMaterials(fix));
        }

        // a mask's metalness (green), by the materials of the code map the mod binds beside it: what her shader adds to it for
        // each, less what the skin's adds for the material's new number. A texel is its second material where the mask's alpha says so
        std::function<void(TextureFile&)> metalness(const L::FixerRun& fix, const std::string& component, const std::string& mask, const std::string& codes,
                                                    const std::string& onSkin, const Renumber& renumber) {
            GuidedScaleFilter filter;
            filter.read = ChannelMapFilter::Read::ShaderCode;
            std::array<double, 16> added{};
            for (long long material = 0; material < 16; ++material) {
                added[material] = static_cast<double>(fix.source->getMaterialCode(component, codes + ".metalness." + std::to_string(material), fix.from).value_or(0)
                    - fix.target->getMaterialCode(component, onSkin + ".metalness." + std::to_string(renumber(material)), fix.to).value_or(0));
            }
            for (int code = 0; code < 256; ++code) {
                const int second = code >> 4;
                filter.offsets.push_back({0, added[code & 15], 0, 0});
                filter.opaqueOffsets.push_back({0, added[second == 0 ? code & 15 : second], 0, 0});
            }

            // each mask file's code map: the one bound under the mask's own condition
            const auto& bindings = fix.found<L::Bindings>("bindings");
            std::map<std::string, std::string> codesOf;
            for (const L::Row& row : bindings.at({component, mask})) {
                const auto file = fix.iniFile->resourcePath(row.value);
                const auto guide = fix.iniFile->resourcePath(GraphCollect<>::valueUnder(bindings.at({component, codes}), "", row.condition, fix.z3));
                if (file.has_value() && guide.has_value()) {
                    codesOf.emplace(FileService::pathKey(*file), *guide);
                }
            }
            return [filter, codesOf](TextureFile& tex) mutable {
                const auto guide = codesOf.find(FileService::pathKey(tex.getSrc()));
                filter.guide = guide == codesOf.end() ? "" : guide->second;
                filter.transform(tex);
            };
        }

        std::function<void(TextureFile&)> coatMetalness(const L::FixerRun& fix) {
            return metalness(fix, "component5", "lowerMask", "lowerDetail", "coatDetail", coatMaterials(fix));
        }

        // her cloth's new number (and an unmarked map's) adds nothing on the skin, as its old one
        std::function<void(TextureFile&)> upperMetalness(const L::FixerRun& fix) {
            return metalness(fix, "component3", "upperMask", "upperDetail", "upperDetail", [](long long material) { return material; });
        }

        // her accessories', on the skin's boots: her gold and silver are its metal, a number past her last material is kept (matte
        // on both, as on her coat), whatever else is its cloth
        std::function<void(TextureFile&)> propsCodes(const L::FixerRun& fix) {
            const auto code = [&fix](const std::string& part) {
                return fix.source->required(&ModType::getMaterialCode, "getMaterialCode", "component7", "propsDetail.material" + part, fix.from); };
            const auto onSkin = [&fix](const std::string& part) {
                return fix.target->required(&ModType::getMaterialCode, "getMaterialCode", "component4", "lowerDetail.material" + part, fix.to); };
            const long long gold = code(".gold"), silver = code(".silver"), last = code(".last"), metal = onSkin(".metal"), cloth = onSkin(".cloth");
            return codeMap([=](long long material) {
                return material == gold || material == silver ? metal : material > last ? material : cloth;
            });
        }

        std::function<void(TextureFile&)> alphaClamp(const L::FixerRun&) {
            ChannelMapFilter filter;
            filter.channels[3].source = 3;
            for (int v = 0; v < 256; ++v) {
                filter.channels[3].table.push_back(static_cast<std::uint8_t>(std::min(v, AlphaMax)));
            }
            return run(filter);
        }
    }


    std::function<void(TextureFile&)> MornyeList::faceMaskRepack(const WWMIList::FixerRun& fix) {
        const auto colour = [](const ModType& mod, const std::string& part, const std::optional<Version>& version) {
            const auto [r, g, b, a] = mod.required(&ModType::getMaterialColour, "getMaterialColour", "component2", "faceMask." + part, version).getTuple();
            return std::array<int, 4>{r, g, b, a};
        };
        const std::array<int, 4> skin = colour(*fix.target, "skin", fix.to), cloth = colour(*fix.target, "cloth", fix.to);
        const std::array<int, 4> ownSkin = colour(*fix.source, "skin", fix.from), ownCloth = colour(*fix.source, "cloth", fix.from);
        // the channel the source's mask tells skin from cloth in: from nothing to full
        int channel = 0;
        while (std::abs(ownSkin.at(channel) - ownCloth.at(channel)) != 255) {     // none: the table row is wrong, and at() throws
            ++channel;
        }
        ChannelMapFilter filter;
        filter.data = true;
        for (std::size_t i = 0; i < 4; ++i) {
            filter.channels[i].source = channel;
            for (int v = 0; v < 256; ++v) {
                filter.channels[i].table.push_back(static_cast<std::uint8_t>(std::nearbyint(cloth[i] + (skin[i] - cloth[i]) * v / 255.0)));
            }
        }
        return run(filter);
    }


    WWMIList::Table MornyeList::table() {
        L::Table t;
        t.source = ModTypeId::Mornye;
        t.target = ModTypeId::MornyePlush;

        // bangs, hair, face, body and eyes are the same parts on both; her skirt goes onto the skin's coat slot, her veil onto its
        // stockings slot, and her accessories onto its boots and gloves: a slot that reads a code map, as hers does (her metals)
        t.slots = {{"component0", "component0"}, {"component1", "component1"}, {"component2", "component2"}, {"component3", "component3"},
                   {"component4", "component6"}, {"component5", "component5"}, {"component6", "component7"}, {"component7", "component4"}};

        const std::string T = "MornyePlush";
        t.main = {{"component0", {T, "component0", {"bangsMask", "bangsDiffuse", "bangsRamp", "hairShadeRamp", "bangsStrand"}}},
                  {"component1", {T, "component1", {"hairMask", "hairDiffuse", "hairRamp", "hairShadeRamp", "hairStrand"}}},
                  {"component2", {T, "component2", {"faceMask", "faceDiffuse", "ramp"}}},
                  {"component3", {T, "component3", {"upperNormal", "upperMask", "upperDetail", "upperDiffuse", "matcap", "ramp"}}},
                  {"component4", {T, "component6", {{"veilNormal", "stockingNormal"}, {"veilMask", "stockingMask"}, {"veilDiffuse", "stockingDiffuse"}, "matcap",
                                                    {"NoSnow", "stockingSnow"}}}},
                  {"component5", {T, "component5", {{"lowerNormal", "coatNormal"}, {"lowerMask", "coatMask"}, {"lowerDetail", "coatDetail"},
                                                    {"lowerDiffuse", "coatDiffuse"}, "matcap", {"NoGlow", "coatGlow"}, "ramp"}}},
                  {"component6", {T, "component7", {"eyeIris", "eyeMask", "eyeDiffuse"}}},
                  {"component7", {T, "component4", {{"propsNormal", "lowerNormal"}, {"propsMask", "lowerMask"}, {"propsDetail", "lowerDetail"},
                                                    {"propsDiffuse", "lowerDiffuse"}, "matcap", "ramp"}}}};
        // the outline pass (other; the eyes' is their highlight), the face's shadow pass (other2); the see-through
        // slot's velocity pass (other) and its depth and light passes (other2)
        t.other = {{"component0", {{"other", {"bangsDiffuse"}}}},
                   {"component1", {{"other", {"hairDiffuse"}}}},
                   {"component2", {{"other2", {"faceShadow"}}}},
                   {"component3", {{"other", {"upperDiffuse"}}}},
                   {"component4", {{"other", {{"veilDiffuse", "stockingDiffuse"}}},
                                   {"other2", {{"veilNormal", "stockingNormal"}, {"veilMask", "stockingMask"}, {"veilDiffuse", "stockingDiffuse"}, "matcap"}}}},
                   {"component5", {{"other", {{"lowerDiffuse", "coatDiffuse"}}}}},
                   {"component6", {{"other", {"eyeHighlight"}}}},
                   {"component7", {{"other", {{"propsDiffuse", "lowerDiffuse"}}}}}};
        t.created = {{"NoSnow", {16, 16, "component6", "stockingSnow.none"}},     // her veil's UVs are not the stockings'
                     {"NoGlow", {16, 16, "component5", "coatGlow.none"}}};        // her own shader lights her coat's glow map only in a state of hers, the skin's always
        // the same textures on both characters
        t.gameLeft = {"bangsMask", "bangsRamp", "hairShadeRamp", "bangsStrand", "matcap", "eyeIris", "eyeDiffuse", "eyeHighlight", "faceShadow"};
        // her diffuses' alpha glows on the skin past her normal band, where Mornye's own shaders glow only where her glow map says so
        // -- but not on its coat, and her veil's alpha means the same on both
        t.texEdits = {{"faceMask", {"FaceMaskRepack", faceMaskRepack}},
                      {"upperDetail", {"MaterialCodes", upperCodes}}, {"lowerDetail", {"CoatCodes", coatCodes}},
                      {"propsDetail", {"PropsCodes", propsCodes}},
                      {"upperMask", {"UpperMetalness", upperMetalness}}, {"lowerMask", {"CoatMetalness", coatMetalness}},
                      {"upperDiffuse", {"AlphaClamp", alphaClamp}}, {"propsDiffuse", {"AlphaClamp", alphaClamp}}};
        t.shapeKeysReordered = true;
        // the influences a vertex the skin's draws read (both write 8) -- no table yet
        t.influences = 8;
        t.currentPoseInCb3Only = true;
        t.extraPoseWhereMarked = true;
        t.targetLabels = {{"component0", "bangs"}, {"component1", "hair"}, {"component2", "face"}, {"component3", "upper body"}, {"component4", "boots and gloves"},
                          {"component5", "coat"}, {"component6", "stockings"}, {"component7", "eyes"}};
        return t;
    }


    IniParseBuilder::Factory MornyeList::parser() {
        return L::parser(table());
    }


    IniFixBuilder::Factory MornyeList::fixer() {
        return L::fixer(table());
    }
}
