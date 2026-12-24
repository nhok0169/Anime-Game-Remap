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
#include <tuple>

#include "AGRemapCore/model/strategies/texEditors/texFilters/ChannelMapFilter.h"


namespace AGRemapCore {
    namespace {
        using L = WWMIList;

        // the top of the band both characters' body diffuses fill -- no table yet
        constexpr int AlphaMax = 111;

        std::function<void(TextureFile&)> run(ChannelMapFilter filter) {
            return [filter](TextureFile& tex) mutable { filter.transform(tex); };
        }

        // a code map's filter: 'rule' gives a texel's new code from its old one
        std::function<void(TextureFile&)> codeMap(const std::function<long long(long long)>& rule) {
            ChannelMapFilter filter;
            filter.data = true;
            filter.channels[0].source = 0;
            for (long long v = 0; v < 256; ++v) {
                filter.channels[0].table.push_back(static_cast<std::uint8_t>(rule(v)));
            }
            return run(filter);
        }

        // her upper body's code map, on the skin's cloth:
        //   - a cloth texel (her cloth is the skin's fur), or one of a material she has not
        //   - a skin texel: the mask tells skin on both, while the skin's shader warms cloth of its skin code, which a mod's
        //     all-0 map gives
        // the codes between her cloth and her metal keep their number; no flags, which mean other effects on the skin
        std::function<void(TextureFile&)> upperCodes(const L::FixerRun& fix) {
            const auto code = [&fix](const std::string& part) {
                return fix.source->required(&ModType::getMaterialCode, "getMaterialCode", "component3", "upperDetail.material" + part, fix.from); };
            const long long bits = code(""), skin = code(".skin"), cloth = code(".cloth"), metal = code(".metal");
            const long long targetCloth = fix.target->required(&ModType::getMaterialCode, "getMaterialCode", "component3", "upperDetail.material.cloth", fix.to);
            return codeMap([=](long long v) {
                const long long material = v & bits;
                return material == skin || material == cloth || material > metal ? targetCloth : material;
            });
        }

        // her coat's: whatever is not metal is the skin's cloth (her plain cloth is the skin's leather); her metals keep their number, no flags
        std::function<void(TextureFile&)> coatCodes(const L::FixerRun& fix) {
            const auto code = [&fix](const std::string& part) {
                return fix.source->required(&ModType::getMaterialCode, "getMaterialCode", "component5", "lowerDetail.material" + part, fix.from); };
            const long long bits = code(""), metal = code(".metal"), darkMetal = code(".darkMetal");
            const long long cloth = fix.target->required(&ModType::getMaterialCode, "getMaterialCode", "component5", "coatDetail.material.cloth", fix.to);
            return codeMap([=](long long v) {
                const long long material = v & bits;
                return material == metal || material == darkMetal ? material : cloth;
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
        while (channel < 3 && std::abs(ownSkin[channel] - ownCloth[channel]) != 255) {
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

        // bangs, hair, face, body and eyes are the same parts on both; her skirt goes onto the skin's coat slot, her veil and, as a
        // second section, her see-through accessories onto the skin's stockings slot. The skin's boots and gloves take nothing
        t.slots = {{"component0", "component0"}, {"component1", "component1"}, {"component2", "component2"}, {"component3", "component3"},
                   {"component4", "component6"}, {"component5", "component5"}, {"component6", "component7"}, {"component7", "component6"}};
        t.sameFile = {"component7"};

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
                  {"component7", {T, "component6", {{"propsNormal", "stockingNormal"}, {"propsMask", "stockingMask"}, {"propsDiffuse", "stockingDiffuse"}, "matcap",
                                                    {"NoSnow", "stockingSnow"}}}}};
        // the outline pass (other; the eyes' is their highlight), the face's shadow pass (other2); a see-through slot's velocity
        // pass (other) and its depth and light passes (other2)
        t.other = {{"component0", {{"other", {"bangsDiffuse"}}}},
                   {"component1", {{"other", {"hairDiffuse"}}}},
                   {"component2", {{"other2", {"faceShadow"}}}},
                   {"component3", {{"other", {"upperDiffuse"}}}},
                   {"component4", {{"other", {{"veilDiffuse", "stockingDiffuse"}}},
                                   {"other2", {{"veilNormal", "stockingNormal"}, {"veilMask", "stockingMask"}, {"veilDiffuse", "stockingDiffuse"}, "matcap"}}}},
                   {"component5", {{"other", {{"lowerDiffuse", "coatDiffuse"}}}}},
                   {"component6", {{"other", {"eyeHighlight"}}}},
                   {"component7", {{"other", {{"propsDiffuse", "stockingDiffuse"}}},
                                   {"other2", {{"propsNormal", "stockingNormal"}, {"propsMask", "stockingMask"}, {"propsDiffuse", "stockingDiffuse"}, "matcap"}}}}};
        t.created = {{"NoSnow", {16, 16, "component6", "stockingSnow.none"}},     // her veil's and accessories' UVs are not the stockings'
                     {"NoGlow", {16, 16, "component5", "coatGlow.none"}}};        // her own shader lights her coat's glow map only in a state of hers, the skin's always
        // the same textures on both characters
        t.gameLeft = {"bangsMask", "bangsRamp", "hairShadeRamp", "bangsStrand", "matcap", "eyeIris", "eyeDiffuse", "eyeHighlight", "faceShadow"};
        // her diffuses' alpha glows on the skin past her normal band, where Mornye's own shaders glow only where her glow map says so
        t.texEdits = {{"faceMask", {"FaceMaskRepack", [](const L::FixerRun& fix) { return faceMaskRepack(fix); }}},
                      {"upperDetail", {"MaterialCodes", upperCodes}}, {"lowerDetail", {"CoatCodes", coatCodes}},
                      {"upperDiffuse", {"AlphaClamp", alphaClamp}}, {"veilDiffuse", {"AlphaClamp", alphaClamp}}, {"propsDiffuse", {"AlphaClamp", alphaClamp}}};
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
