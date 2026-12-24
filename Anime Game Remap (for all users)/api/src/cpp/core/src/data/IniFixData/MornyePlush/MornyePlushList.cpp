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

#include "AGRemapCore/data/IniFixData/MornyePlush/MornyePlushList.h"

#include <array>
#include <optional>
#include <set>
#include <unordered_map>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/data/IniFixData/Mornye/MornyeList.h"
#include "AGRemapCore/model/buffers/BufUnorm.h"
#include "AGRemapCore/model/files/IbFile.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/files/TexcoordFile.h"
#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphVarApply.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/FileAddEdit.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseData.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseRows.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/ChannelMapFilter.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/GuidedScaleFilter.h"
#include "AGRemapCore/tools/StringTools.h"


namespace AGRemapCore {
    namespace {
        using L = WWMIList;
        using K = IniKeywords;
        using Files = std::unordered_map<std::string, FileAddCreate<>::File>;

        long long code(const ModType* mod, const std::string& name, const std::optional<Version>& version) {
            return mod->required(&ModType::getMaterialCode, "getMaterialCode", "component5", name, version);
        }

        // the number on Mornye of each of her coat's 16 materials: her cloth is Mornye's plain cloth. Every other number stays
        std::vector<std::uint8_t> coatMaterials(const L::FixerRun& fix) {
            const long long cloth = code(fix.source, "coatDetail.material.cloth", fix.from), plain = code(fix.target, "lowerDetail.material.cloth", fix.to);
            std::vector<std::uint8_t> table;
            for (long long material = 0; material < 16; ++material) {
                table.push_back(static_cast<std::uint8_t>(material == cloth ? plain : material));
            }
            return table;
        }

        std::function<void(TextureFile&)> coatCodes(const L::FixerRun& fix) {
            return [filter = ChannelMapFilter::codeMap(coatMaterials(fix))](TextureFile& tex) mutable { filter.transform(tex); };
        }

        std::function<void(TextureFile&)> coatMetalness(const L::FixerRun& fix) {
            return fix.carryMetalness("component5", "coatMask", "coatDetail", coatMaterials(fix));
        }

        std::function<void(TextureFile&)> coatRoughness(const L::FixerRun& fix) {
            return fix.carryRoughness("component5", "coatNormal", "coatMask", "coatDetail", coatMaterials(fix));
        }

        // her coat's shader warms its leather by a colour overlaid on the diffuse, stronger to its edges, which Mornye's does not:
        // the overlay's average goes into the colour. Every channel of it is over a half, where an overlay is a screen
        std::function<void(TextureFile&)> coatWarmth(const L::FixerRun& fix) {
            const long long leather = code(fix.source, "coatDetail.material.leather", fix.from);
            const auto [r, g, b, a] = fix.source->required(&ModType::getMaterialColour, "getMaterialColour", "component5", "coatDiffuse.leather", fix.from).getTuple();
            const std::array<double, 3> screened{2 * r / 255.0 - 1, 2 * g / 255.0 - 1, 2 * b / 255.0 - 1};
            GuidedScaleFilter filter;
            filter.read = ChannelMapFilter::Read::ShaderCode;
            filter.linear = true;
            for (int v = 0; v < 256; ++v) {
                const auto [x, y, z] = (v & 15) == leather ? screened : std::array<double, 3>{0, 0, 0};
                filter.factors.push_back({1 - x, 1 - y, 1 - z});
                filter.offsets.push_back({255 * x, 255 * y, 255 * z, 0});
            }
            return [filter, codesOf = fix.besides("component5", "coatDiffuse", "coatDetail")](TextureFile& tex) mutable {
                filter.guide = codesOf(tex.getSrc());
                filter.transform(tex);
            };
        }

        // Mornye's coat shader shades cloth mid grey where hers shades it dark brown: the row of her ramp it reads darkens it
        std::function<void(TextureFile&)> coatRamp(const L::FixerRun& fix) {
            const long long leather = code(fix.source, "coatDetail.material.leather", fix.from);
            return fix.carryShade("component5", "coatDetail", leather, coatMaterials(fix).at(static_cast<std::size_t>(leather)));
        }

        // the value of the fourth UV set the cut outlines read, which nothing else that draws those parts does
        constexpr std::size_t ColourAlphaValue = 6;

        // 'files' (the cleaned texcoords, if the clean changed any) with each vertex colour's alpha of the parts whose outline
        // her own shader cuts: Mornye's vertex shader passes no colour on. A mod without colours keeps every outline
        Files withColourAlpha(const L::FixerRun& fix, Files files) {
            IniFile* iniFile = fix.iniFile;
            const std::optional<std::string> path = L::existing(iniFile, K::WWMITexcoordBuffer), index = L::existing(iniFile, K::WWMIIndexBuffer);
            if (!path.has_value() || !index.has_value()) {
                return files;
            }
            const IniParseData& data = fix.parser->parseData();
            const auto declared = [&data](const std::string& key, const std::string& otherwise) {
                const auto* row = data.firstCollected(IniParseRows::Declared, K::WWMITexcoordBuffer, key);
                return row == nullptr ? otherwise : std::string(StringTools::strip(row->value));
            };
            const std::string stride = declared(K::Stride, "16");

            const std::vector<long long> indices = IbFile(*index).getIndices();
            std::set<std::size_t> cards;
            for (const auto& [c, slot] : fix.table->slots) {
                if (!fix.source->getDrawPass(c, "other.gameShader", fix.from).has_value()) {
                    continue;
                }
                for (const auto* row : GraphCollect<>::rowsOf(data.collected(IniParseRows::Objs), L::ModObj("", c), K::DrawIndexed)) {
                    const std::optional<IniParseData::DrawRange> range = IniParseData::drawRangeOf(std::string(StringTools::strip(row->value)));
                    for (long long i = 0; range.has_value() && i < range->first && range->second + i < static_cast<long long>(indices.size()); ++i) {
                        cards.insert(static_cast<std::size_t>(indices[static_cast<std::size_t>(range->second + i)]));
                    }
                }
            }

            const auto cleaned = files.find(fix.names->texcoord);
            TexcoordFile texcoord(cleaned == files.end() ? BinarySrc(*path) : BinarySrc(cleaned->second.bytes), TexcoordFile::halfElements(std::stoul(stride)));
            std::vector<double> alphas = texcoord.column(TexcoordFile::UVKey, ColourAlphaValue);
            if (alphas.empty() || cards.empty()) {
                return files;
            }
            std::vector<double> colours;
            if (const std::optional<std::string> colour = L::existing(iniFile, K::WWMIColorBuffer)) {
                std::vector<std::unique_ptr<BufElementType>> elements;
                elements.push_back(BufElementType::repeated("COLOR", 4, [] { return std::make_unique<BufUnorm>("UNorm8", 1); }));
                colours = BufFile(*colour, std::move(elements)).column("COLOR", 3);
            }
            for (const std::size_t v : cards) {
                if (v < alphas.size()) {
                    alphas[v] = v < colours.size() ? colours[v] : 1.0;
                }
            }
            std::vector<BufFile::BufColumnData> columns = texcoord.decodeAll();
            for (BufFile::BufColumnData& column : columns) {
                if (column.elementKey == TexcoordFile::UVKey && column.valueInd == ColourAlphaValue) {
                    column.values = alphas;
                }
            }
            texcoord.encodeAll(columns);

            FileAddCreate<>::File file;
            file.keys = {{K::Type, K::Buffer}, {K::Format, declared(K::Format, K::FormatR16G16Float)}, {K::Stride, stride}};
            file.file = (fix.meshFolder.empty() ? "" : fix.meshFolder + "/") + fix.names->target + K::Remap + "Texcoord.buf";
            file.bytes = texcoord.read();
            files[fix.names->texcoord] = std::move(file);
            return files;
        }
    }


    WWMIList::Table MornyePlushList::table() {
        L::Table t;
        t.source = ModTypeId::MornyePlush;
        t.target = ModTypeId::Mornye;

        // bangs, hair, face, body and eyes are the same parts on both; her coat goes onto Mornye's skirt slot, her stockings onto
        // Mornye's veil slot, and her boots and gloves are a second section on Mornye's body slot. Mornye's see-through accessories
        // take nothing
        t.slots = {{"component0", "component0"}, {"component1", "component1"}, {"component2", "component2"}, {"component3", "component3"},
                   {"component4", "component3"}, {"component5", "component5"}, {"component6", "component4"}, {"component7", "component6"}};
        t.sameFile = {"component4"};

        const std::string T = "Mornye";
        t.main = {{"component0", {T, "component0", {"bangsMask", "bangsDiffuse", "bangsRamp", "hairShadeRamp", "bangsStrand"}}},
                  {"component1", {T, "component1", {"hairMask", "hairDiffuse", "hairRamp", "hairShadeRamp", "hairStrand"}}},
                  {"component2", {T, "component2", {"faceMask", "faceDiffuse", "ramp"}}},
                  {"component3", {T, "component3", {"upperNormal", "upperMask", "upperDetail", "upperDiffuse", "matcap", "ramp"}}},
                  {"component4", {T, "component3", {{"lowerNormal", "upperNormal"}, {"lowerMask", "upperMask"}, {"lowerDetail", "upperDetail"},
                                                    {"lowerDiffuse", "upperDiffuse"}, "matcap", "ramp"}}},
                  {"component5", {T, "component5", {{"coatNormal", "lowerNormal"}, {"coatMask", "lowerMask"}, {"coatDetail", "lowerDetail"},
                                                    {"coatDiffuse", "lowerDiffuse"}, "matcap", {"coatGlow", "lowerGlow"}, "ramp"}}},
                  {"component6", {T, "component4", {{"stockingNormal", "veilNormal"}, {"stockingMask", "veilMask"}, {"stockingDiffuse", "veilDiffuse"}, "matcap"}}},
                  {"component7", {T, "component6", {"eyeIris", "eyeMask", "eyeDiffuse"}}}};
        // the outline pass (other; the eyes' is their highlight), the face's shadow pass (other2); a see-through slot's velocity
        // pass (other) and its depth and light passes (other2)
        t.other = {{"component0", {{"other", {"bangsDiffuse"}}}},
                   {"component1", {{"other", {"hairDiffuse"}}}},
                   {"component2", {{"other2", {"faceShadow"}}}},
                   {"component3", {{"other", {"upperDiffuse"}}}},
                   {"component4", {{"other", {{"lowerDiffuse", "upperDiffuse"}}}}},
                   {"component5", {{"other", {{"coatDiffuse", "lowerDiffuse"}}}}},
                   {"component6", {{"other", {{"stockingDiffuse", "veilDiffuse"}}},
                                   {"other2", {{"stockingNormal", "veilNormal"}, {"stockingMask", "veilMask"}, {"stockingDiffuse", "veilDiffuse"}, "matcap"}}}},
                   {"component7", {{"other", {"eyeHighlight"}}}}};
        // her body and her boots and gloves are drawn by her own shaders (her DrawPasses' `main.gameShader`): their fur is loose cards
        // those cut into strands, and their gold glows. What Mornye's slot has no register for is bound at hers
        t.overlayRoles = {{"component3", {"sparkle", "foil", "upperFur", "sheerNoise"}}, {"component4", {"lowerCells", "lowerFlow", "lowerCloud", "sheerNoise"}}};
        // the same textures on both characters
        t.gameLeft = {"bangsMask", "bangsRamp", "hairShadeRamp", "bangsStrand", "matcap", "eyeIris", "eyeDiffuse", "eyeHighlight", "faceShadow"};
        t.texEdits = {{"faceMask", {"FaceMaskRepack", MornyeList::faceMaskRepack}},
                      {"coatDetail", {"CoatCodes", coatCodes}},
                      {"coatMask", {"CoatMetalness", coatMetalness}},
                      {"coatNormal", {"CoatRoughness", coatRoughness}},
                      {"coatDiffuse", {"CoatWarmth", coatWarmth}},
                      {"ramp", {"CoatRamp", coatRamp, "component5"}}};
        t.shapeKeysReordered = true;
        // the influences a vertex Mornye's draws read (both write 8) -- no table yet
        t.influences = 8;
        t.currentPoseInCb3Only = true;
        t.extraPoseWhereMarked = true;
        t.targetLabels = {{"component0", "bangs"}, {"component1", "hair"}, {"component2", "face"}, {"component3", "body"}, {"component4", "veil"},
                          {"component5", "skirt"}, {"component6", "eyes"}, {"component7", "see-through accessories"}};
        return t;
    }


    WWMIList::Own MornyePlushList::own() {
        L::Own own;
        own.fixer = [](L::FixerRun& run) {
            L::FixerHooks hooks;
            hooks.files = [&run](L::Steps& steps) {
                steps.push_back(run.named("outlineAlpha", GraphVarApply::of<Files>({"texcoordFile"},
                    [&run](const Files& files) { return withColourAlpha(run, files); }, "texcoordFile")));
            };
            return hooks;
        };
        return own;
    }


    IniParseBuilder::Factory MornyePlushList::parser() {
        return L::parser(table(), own());
    }


    IniFixBuilder::Factory MornyePlushList::fixer() {
        return L::fixer(table(), own());
    }
}
