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
#include <functional>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/ChannelMapFilter.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/GuidedScaleFilter.h"


namespace AGRemapCore {
    namespace {
        using L = WWMIList;

        // the top of the band both characters' body diffuses fill -- no table yet
        constexpr int AlphaMax = 111;

        std::function<void(TextureFile&)> run(ChannelMapFilter filter) {
            return [filter](TextureFile& tex) mutable { filter.transform(tex); };
        }

        // a character's code of a material of a code map, by part ("upperDetail.material" + ".metal")
        long long code(const ModType* mod, const std::string& component, const std::string& name, const std::optional<Version>& version) {
            return mod->required(&ModType::getMaterialCode, "getMaterialCode", component, name, version);
        }

        // the number on the skin of each of a code map's 16 materials, from its number on her
        std::vector<std::uint8_t> numbers(const std::function<long long(long long)>& rule) {
            std::vector<std::uint8_t> table;
            for (long long material = 0; material < 16; ++material) {
                table.push_back(static_cast<std::uint8_t>(rule(material)));
            }
            return table;
        }

        // her upper body's: her skin keeps its number; every other material is the skin's plain cloth, whose shade upperRamp makes hers
        std::vector<std::uint8_t> upperMaterials(const L::FixerRun& fix) {
            const long long skin = code(fix.source, "component3", "upperDetail.material.skin", fix.from), cloth = code(fix.target, "component3", "upperDetail.material.cloth", fix.to);
            return numbers([=](long long material) { return material == skin ? material : cloth; });
        }

        // a map with no material but skin is all cloth: its author marked nothing, and the skin's shader warms cloth of its
        // skin code
        std::vector<std::uint8_t> allCloth(const L::FixerRun& fix) {
            return numbers([cloth = code(fix.target, "component3", "upperDetail.material.cloth", fix.to)](long long) { return cloth; });
        }

        std::function<bool(TextureFile&)> unmarkedMap(const L::FixerRun& fix) {
            return [skin = code(fix.source, "component3", "upperDetail.material.skin", fix.from)](TextureFile& tex) {
                const std::vector<std::uint8_t> codes = tex.shaderChannel(0);
                return std::all_of(codes.begin(), codes.end(), [skin](std::uint8_t code) { return code == skin; });
            };
        }

        std::function<void(TextureFile&)> upperCodes(const L::FixerRun& fix) {
            const auto unmarked = run(ChannelMapFilter::codeMap(allCloth(fix)));
            const auto marked = run(ChannelMapFilter::codeMap(upperMaterials(fix)));
            return [=, isUnmarked = unmarkedMap(fix)](TextureFile& tex) { (isUnmarked(tex) ? unmarked : marked)(tex); };
        }

        // her coat's: her cloths, every number below her metal, are the skin's (its 0 is leather). Every other number stays
        std::vector<std::uint8_t> coatMaterials(const L::FixerRun& fix) {
            const long long metal = code(fix.source, "component5", "lowerDetail.material.metal", fix.from), cloth = code(fix.target, "component5", "coatDetail.material.cloth", fix.to);
            return numbers([=](long long material) { return material < metal ? cloth : material; });
        }

        // the skin's shaders shade cloth dark brown, lightened by its own ramp, where hers shade it near white: the row of her ramp
        // they read is made what shades it as hers do
        std::function<void(TextureFile&)> upperRamp(const L::FixerRun& fix) {
            const long long cloth = code(fix.source, "component3", "upperDetail.material.cloth", fix.from);
            return fix.carryShade("component3", "upperDetail", cloth, code(fix.target, "component3", "upperDetail.material.cloth", fix.to));
        }

        std::function<void(TextureFile&)> coatRamp(const L::FixerRun& fix) {
            const long long cloth = code(fix.source, "component5", "lowerDetail.material.cloth", fix.from);
            return fix.carryShade("component5", "lowerDetail", cloth, code(fix.target, "component5", "coatDetail.material.cloth", fix.to));
        }

        std::function<void(TextureFile&)> coatCodes(const L::FixerRun& fix) {
            return run(ChannelMapFilter::codeMap(coatMaterials(fix)));
        }

        std::function<void(TextureFile&)> coatMetalness(const L::FixerRun& fix) {
            return fix.carryMetalness("component5", "lowerMask", "lowerDetail", coatMaterials(fix));
        }

        // (a map upperCodes finds unmarked is all skin here: her shader adds nothing to skin, nor the skin's to cloth)
        std::function<void(TextureFile&)> upperMetalness(const L::FixerRun& fix) {
            return fix.carryMetalness("component3", "upperMask", "upperDetail", upperMaterials(fix));
        }

        // her body shaders make cloth matte by material where the skin's do not, and an unmarked map's cloth too
        std::function<void(TextureFile&)> upperRoughness(const L::FixerRun& fix) {
            const auto carried = [&fix](const std::vector<std::uint8_t>& numbers) { return fix.carryRoughness("component3", "upperNormal", "upperMask", "upperDetail", numbers); };
            return [marked = carried(upperMaterials(fix)), unmarked = carried(allCloth(fix)), isUnmarked = unmarkedMap(fix),
                    codesOf = fix.besides("component3", "upperNormal", "upperDetail")](TextureFile& tex) {
                TextureFile codes(codesOf(tex.getSrc()));
                codes.open();
                (codes.hasImage() && isUnmarked(codes) ? unmarked : marked)(tex);
            };
        }

        std::function<void(TextureFile&)> coatRoughness(const L::FixerRun& fix) {
            return fix.carryRoughness("component5", "lowerNormal", "lowerMask", "lowerDetail", coatMaterials(fix));
        }

        // her coat's shader adds a violet glow where its diffuse's alpha is near full, which the skin's does not: it goes into the colour
        std::function<void(TextureFile&)> coatGlow(const L::FixerRun& fix) {
            const auto [r, g, b, a] = fix.source->required(&ModType::getMaterialColour, "getMaterialColour", "component5", "lowerDiffuse.glow", fix.from).getTuple();
            const double from = static_cast<double>(code(fix.source, "component5", "lowerDiffuse.glow.from", fix.from));
            const double strength = code(fix.source, "component5", "lowerDiffuse.glow.percent", fix.from) / 100.0 / 255.0;
            GuidedScaleFilter filter;
            filter.channel = 3;
            filter.linear = true;
            for (int alpha = 0; alpha < 256; ++alpha) {
                const double lit = strength * std::max(0.0, (alpha - from) / (255 - from));
                filter.factors.push_back({1 + lit * r, 1 + lit * g, 1 + lit * b});
            }
            return [filter](TextureFile& tex) mutable {
                filter.guide = tex.getSrc();
                filter.transform(tex);
            };
        }

        // her accessories', on the skin's boots: her gold and silver are its metal, a number past her last material is kept (matte
        // on both, as on her coat), whatever else is its cloth
        std::function<void(TextureFile&)> propsCodes(const L::FixerRun& fix) {
            const auto hers = [&fix](const std::string& part) { return code(fix.source, "component7", "propsDetail.material" + part, fix.from); };
            const long long gold = hers(".gold"), silver = hers(".silver"), last = hers(".last");
            const long long metal = code(fix.target, "component4", "lowerDetail.material.metal", fix.to), cloth = code(fix.target, "component4", "lowerDetail.material.cloth", fix.to);
            return run(ChannelMapFilter::codeMap(numbers([=](long long material) {
                return material == gold || material == silver ? metal : material > last ? material : cloth;
            })));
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
                                                    {"propsDiffuse", "lowerDiffuse"}, "matcap"}}}};     // the boots' own shade ramp stays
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
                      {"upperMask", {"UpperMetalness", upperMetalness}}, {"lowerMask", {"CoatMetalness", coatMetalness}}, {"lowerDiffuse", {"CoatGlow", coatGlow}},
                      {"upperNormal", {"UpperRoughness", upperRoughness}}, {"lowerNormal", {"CoatRoughness", coatRoughness}},
                      {"upperDiffuse", {"AlphaClamp", alphaClamp}}, {"propsDiffuse", {"AlphaClamp", alphaClamp}},
                      {"ramp", {"UpperRamp", upperRamp, "component3"}}, {"ramp", {"CoatRamp", coatRamp, "component5"}}};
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
