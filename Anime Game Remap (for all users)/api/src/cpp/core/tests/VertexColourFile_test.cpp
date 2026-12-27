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

// -----------------------------------------------------------------------------
// Standalone test for AGRemapCore::VertexColourFile (model/files/VertexColourFile.h)
//
// Reads the vertices a draw range uses and the channels they agree on: a channel one character's game mesh holds at one value on a
// component, which the other's slot mostly holds too, is written over a mod's colours on that component -- and
// nothing is written when nothing changes
// -----------------------------------------------------------------------------

#include <cstdio>
#include <cstdlib>

#include "AGRemapCore/model/files/VertexColourFile.h"

using AGRemapCore::VertexColourFile;

static int failures = 0;

#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL line %d: %s\n", __LINE__, #cond); ++failures; } } while (0)

int main() {
    // the vertices of draws: each once, sorted; a range is cut at the list's end
    const std::vector<long long> indices = {4, 1, 2, 2, 1, 0, 3, 3, 3};
    CHECK((VertexColourFile::verticesOf(indices, {{3, 0}}) == std::vector<std::size_t>{1, 2, 4}));
    CHECK((VertexColourFile::verticesOf(indices, {{3, 3}, {30, 6}}) == std::vector<std::size_t>{0, 1, 2, 3}));
    CHECK(VertexColourFile::verticesOf(indices, {}).empty());

    // four vertices, RGBA each
    const std::vector<std::uint8_t> colours = {
        255, 10, 0, 255,
        255, 20, 0, 255,
        255, 20, 0, 0,
        0, 20, 255, 7};
    const VertexColourFile::Channels held = VertexColourFile::constantChannels(colours, {0, 1, 2});
    CHECK(held[0] == 255);
    CHECK(!held[1].has_value());
    CHECK(held[2] == 0);
    CHECK(!held[3].has_value());
    CHECK(!VertexColourFile::constantChannels(colours, {}).at(0).has_value());
    CHECK(VertexColourFile::constantChannels(colours, {0, 99}).at(0) == 255);      // past the end: skipped

    const VertexColourFile::Channels common = VertexColourFile::commonChannels(colours, {0, 1, 2, 3});
    CHECK(common[0] == 255);
    CHECK(common[1] == 20);
    CHECK(common[2] == 0);
    CHECK(common[3] == 255);        // a tie of 255 against 0 and 7: 255 holds two
    CHECK(VertexColourFile::commonChannels(colours, {2, 3}).at(3) == 0);   // a tie: the lowest

    // agreed: held and common give the same value
    VertexColourFile::Channels other = {std::uint8_t(255), std::uint8_t(20), std::uint8_t(52), std::nullopt};
    const VertexColourFile::Channels agreed = VertexColourFile::agreed(held, other);
    CHECK(agreed[0] == 255);
    CHECK(!agreed[1].has_value());      // the first does not hold it
    CHECK(!agreed[2].has_value());      // they disagree
    CHECK(!agreed[3].has_value());

    // overwritten: only what changes, else none
    const auto changed = VertexColourFile::overwritten(colours, {{{3, 99}, {std::nullopt, std::nullopt, std::uint8_t(0), std::nullopt}}});
    CHECK(changed.has_value());
    CHECK(changed->at(3 * 4 + 2) == 0);
    CHECK(changed->at(3 * 4 + 0) == 0 && changed->at(3 * 4 + 3) == 7);
    for (std::size_t i = 0; i < 12; ++i) {
        CHECK(changed->at(i) == colours[i]);
    }
    CHECK(!VertexColourFile::overwritten(colours, {{{0, 1, 2}, {std::uint8_t(255), std::nullopt, std::uint8_t(0), std::nullopt}}}).has_value());
    CHECK(!VertexColourFile::overwritten(colours, {}).has_value());

    if (failures == 0) {
        std::printf("VertexColourFile_test: all passed\n");
    }
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
