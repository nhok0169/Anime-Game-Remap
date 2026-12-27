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

#include "AGRemapCore/data/HashData.h"

#include "AGRemapCore/constants/ModTypeId.h"

// See HashData.h's class-level note: mechanically generated from the real, live pure-Python
// HashData dict, verified row-for-row identical before being committed -- not hand-transcribed.
//
// ===== THE POLICY FOR THIS TABLE: FOLLOW THE ASSETS REPO, EVEN WHERE IT IS WRONG =====
//
// Carried over by hand (2026-09-11) because the mechanical generation brought the VALUES across
// and left the reasoning behind, in a pre-migration file that now survives only inside a git
// worktree. The maintainer's own notes on three rows, verbatim:
//
//   LisaStudent's ib row:
//     "Which mf classified ps-t0 as diffuse, in actuality, this a normal map"
//
//   ShenheFrostFlower's head/dress normal maps:
//     "Seriously, which son of a gun added normal maps for ShenheFrostFlower. She has no normal
//      maps. Im just going to follow what GIMI assets has even though I know it is wrong"
//
//   ShenheFrostFlower's tex_dress_shadowramp, whose value is the STRING "000050-ps-t3":
//     "is the hash for tex_dress_shadowramp even valid?", linking
//     github.com/SilentNightSound/GI-Model-Importer-Assets/commit/79d40a4d4708500f44035ade5a6be6c5d6cb0285
//
// So: do NOT 'correct' a row that looks wrong. It is probably wrong on purpose, matching an
// upstream dump. What IS in bounds is following that repo to a NEWER state of the same file --
// see Kirara's face rows below, where the assets themselves were later re-dumped.
//
// ONE CARVE-OUT, and it is narrow: a value that could not have come from any dump at all.
// A hash is eight hex digits; `29cf09   14` is not a hash that happens to be wrong, it is a
// TYPO, and it matches nothing whatsoever. Two of those were found and repaired on
// 2026-09-11 (Nilou and GanyuTwilight, both `tex_dress_lightmap`) -- see the notes at those
// rows for why each replacement value is evidenced rather than guessed. Everything else in
// this table stays as upstream has it. The sweep that found them is worth repeating after
// any bulk edit: every value should match ^[0-9a-f]{8}$, and today the only intended
// exceptions are ShenheFrostFlower's two `000050-ps-t3` shadow ramps above.
// Grouped/commented by version, then by mod name, mirroring the pre-migration Python dict's own
// visual structure. Future hash updates edit the literal below directly.

namespace AGRemapCore {
namespace Data {

const std::vector<std::pair<std::vector<std::string>, std::string>>& getHashDataRows() {
    static const std::vector<std::pair<std::vector<std::string>, std::string>> rows = {
        // ===== version 1.0 =====
        // Barbara
        {{"1.0", "Barbara", "draw_vb"}, "f41c47cf"},
        {{"1.0", "Barbara", "position_vb"}, "85282151"},
        {{"1.0", "Barbara", "blend_vb"}, "02089582"},
        {{"1.0", "Barbara", "texcoord_vb"}, "0f18519e"},
        {{"1.0", "Barbara", "ib"}, "231723d2"},
        {{"1.0", "Barbara", "tex_head_diffuse"}, "d9d24fbf"},
        {{"1.0", "Barbara", "tex_head_lightmap"}, "f89f1ed6"},
        {{"1.0", "Barbara", "tex_head_metalmap"}, "b0e08915"},
        {{"1.0", "Barbara", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"1.0", "Barbara", "tex_body_diffuse"}, "d5fd9da6"},
        {{"1.0", "Barbara", "tex_body_lightmap"}, "0c0ce0ef"},
        {{"1.0", "Barbara", "tex_body_metalmap"}, "b0e08915"},
        {{"1.0", "Barbara", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"1.0", "Barbara", "tex_dress_diffuse"}, "d5fd9da6"},
        {{"1.0", "Barbara", "tex_dress_lightmap"}, "0c0ce0ef"},
        {{"1.0", "Barbara", "tex_dress_metalmap"}, "b0e08915"},
        {{"1.0", "Barbara", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"1.0", "Barbara", "tex_face_diffuse"}, "d9f80241"},
        {{"1.0", "Barbara", "tex_face_lightmap"}, "4e3376db"},
        {{"1.0", "Barbara", "tex_face_shadow"}, "3f396398"},
        {{"1.0", "Barbara", "tex_face_shadowramp"}, "7eb5b84e"},

        // ===== version 3.7 =====
        // Lisa
        {{"3.7", "Lisa", "draw_vb"}, "6f4a034a"},
        {{"3.7", "Lisa", "position_vb"}, "7d8a4e0f"},
        {{"3.7", "Lisa", "blend_vb"}, "de1311ae"},
        {{"3.7", "Lisa", "texcoord_vb"}, "50ae5602"},
        {{"3.7", "Lisa", "ib"}, "695e029f"},
        // HER FACE DIFFUSE, which this table did not have (added 2026-09-12). Confirmed against
        // GI-Model-Importer-Assets/PlayerCharacterData/Lisa, whose Face component reads
        // Diffuse = 66bea1c9. Without it a Lisa mod's own face section does not classify as the
        // face at all, so the fix leaves it alone and emits a download instead -- the same
        // failure AyakaSpringbloom had before her row was added.
        {{"3.7", "Lisa", "tex_face_diffuse"}, "66bea1c9"},
        {{"3.7", "Lisa", "tex_head_diffuse"}, "b542085f"},
        {{"3.7", "Lisa", "tex_head_lightmap"}, "f69e017e"},
        {{"3.7", "Lisa", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"3.7", "Lisa", "tex_body_diffuse"}, "2014031e"},
        {{"3.7", "Lisa", "tex_body_lightmap"}, "aa3b4074"},
        {{"3.7", "Lisa", "tex_body_metalmap"}, "b0e08915"},
        {{"3.7", "Lisa", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"3.7", "Lisa", "tex_dress_diffuse"}, "2014031e"},
        {{"3.7", "Lisa", "tex_dress_lightmap"}, "aa3b4074"},
        {{"3.7", "Lisa", "tex_dress_shadowramp"}, "7eb5b84e"},

        // ===== version 4.0 =====
        // Amber
        {{"4.0", "Amber", "draw_vb"}, "870a7499"},
        {{"4.0", "Amber", "position_vb"}, "caddc4c6"},
        {{"4.0", "Amber", "blend_vb"}, "ca5bd26e"},
        {{"4.0", "Amber", "texcoord_vb"}, "e3047676"},
        {{"4.0", "Amber", "ib"}, "9976d124"},
        {{"4.0", "Amber", "tex_head_diffuse"}, "ae27902d"},
        {{"4.0", "Amber", "tex_head_lightmap"}, "29b001ba"},
        {{"4.0", "Amber", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Amber", "tex_body_diffuse"}, "bc86882f"},
        {{"4.0", "Amber", "tex_body_lightmap"}, "9e1294dd"},
        {{"4.0", "Amber", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "Amber", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Amber", "tex_face_diffuse"}, "1d064079"},
        {{"4.0", "Amber", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "Amber", "tex_face_shadow"}, "3f396398"},
        {{"4.0", "Amber", "tex_face_shadowramp"}, "7eb5b84e"},
        // AmberCN
        {{"4.0", "AmberCN", "draw_vb"}, "da0adf2f"},
        {{"4.0", "AmberCN", "position_vb"}, "7f94e8da"},
        {{"4.0", "AmberCN", "blend_vb"}, "f35340d5"},
        {{"4.0", "AmberCN", "texcoord_vb"}, "dbc594b6"},
        {{"4.0", "AmberCN", "ib"}, "8cc9274b"},
        {{"4.0", "AmberCN", "tex_head_diffuse"}, "ae27902d"},
        {{"4.0", "AmberCN", "tex_head_lightmap"}, "29b001ba"},
        {{"4.0", "AmberCN", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "AmberCN", "tex_body_diffuse"}, "f683bcac"},
        {{"4.0", "AmberCN", "tex_body_lightmap"}, "69b6e698"},
        {{"4.0", "AmberCN", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "AmberCN", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "AmberCN", "tex_face_diffuse"}, "1d064079"},
        {{"4.0", "AmberCN", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "AmberCN", "tex_face_shadow"}, "3f396398"},
        {{"4.0", "AmberCN", "tex_face_shadowramp"}, "7eb5b84e"},
        // Ayaka
        {{"4.0", "Ayaka", "draw_vb"}, "14c9337a"},
        {{"4.0", "Ayaka", "position_vb"}, "0107925f"},
        {{"4.0", "Ayaka", "blend_vb"}, "3d534190"},
        {{"4.0", "Ayaka", "texcoord_vb"}, "0c7e5f66"},
        {{"4.0", "Ayaka", "ib"}, "347bb8f8"},
        {{"4.0", "Ayaka", "tex_head_diffuse"}, "b017ea8d"},
        {{"4.0", "Ayaka", "tex_head_lightmap"}, "6922f755"},
        {{"4.0", "Ayaka", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Ayaka", "tex_body_diffuse"}, "2991152b"},
        {{"4.0", "Ayaka", "tex_body_lightmap"}, "9e7eb1bf"},
        {{"4.0", "Ayaka", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "Ayaka", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Ayaka", "tex_dress_diffuse"}, "2991152b"},
        {{"4.0", "Ayaka", "tex_dress_lightmap"}, "9e7eb1bf"},
        {{"4.0", "Ayaka", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Ayaka", "tex_face_diffuse"}, "146097c4"},
        {{"4.0", "Ayaka", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "Ayaka", "tex_face_shadow"}, "3f396398"},
        {{"4.0", "Ayaka", "tex_face_shadowramp"}, "7eb5b84e"},
        // AyakaSpringBloom
        {{"4.0", "AyakaSpringBloom", "draw_vb"}, "8d173084"},
        {{"4.0", "AyakaSpringBloom", "position_vb"}, "cf78a1d0"},
        {{"4.0", "AyakaSpringBloom", "blend_vb"}, "f47a5c08"},
        {{"4.0", "AyakaSpringBloom", "texcoord_vb"}, "3990db1d"},
        {{"4.0", "AyakaSpringBloom", "ib"}, "bb6ced0e"},
        {{"4.0", "AyakaSpringBloom", "tex_head_normalmap"}, "379f92ff"},
        {{"4.0", "AyakaSpringBloom", "tex_head_diffuse"}, "1df6a5a7"},
        {{"4.0", "AyakaSpringBloom", "tex_head_lightmap"}, "e4ce0e6b"},
        {{"4.0", "AyakaSpringBloom", "tex_head_metalmap"}, "b0e08915"},
        {{"4.0", "AyakaSpringBloom", "tex_body_normalmap"}, "2aca60d3"},
        {{"4.0", "AyakaSpringBloom", "tex_body_diffuse"}, "b3fc0184"},
        {{"4.0", "AyakaSpringBloom", "tex_body_lightmap"}, "f2f67036"},
        {{"4.0", "AyakaSpringBloom", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "AyakaSpringBloom", "tex_dress_diffuse"}, "b3fc0184"},
        {{"4.0", "AyakaSpringBloom", "tex_dress_lightmap"}, "f2f67036"},
        {{"4.0", "AyakaSpringBloom", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"4.0", "AyakaSpringBloom", "tex_dress_metalmap"}, "b0e08915"},

        // HER FACE DIFFUSE, which this table did not have (added 2026-09-11). Confirmed against
        // GI-Model-Importer-Assets/PlayerCharacterData/AyakaSpringbloom, whose Face component reads
        // Diffuse = 146097c4 -- the SAME value Ayaka carries, which is the ordinary thing for a
        // base/skin pair (Amber/AmberCN share 1d064079, Mona/MonaCN share 8e116301).
        //
        // What its absence did: a mod's own face section did not classify as the face at all, so
        // the fix left it alone and instead emitted a [Resource...FaceDiffuseRemapDL] download --
        // which 404s, because no such file was ever uploaded. One dangling reference per mod.
        //
        // NilouBreeze and KiraraBoots had the same gap. Both are now filled in, on evidence of
        // two different strengths, and the difference is recorded at each row rather than here:
        // KiraraBoots has a real mod DECLARING her hash, while NilouBreeze's value rests on the
        // base/skin pattern alone. What made the weaker one acceptable is that its value turns
        // out not to reach the output in the direction that can be tested -- see her row for the
        // probe that showed it.
        {{"4.0", "AyakaSpringBloom", "tex_face_diffuse"}, "146097c4"},
        // Barbara
        {{"4.0", "Barbara", "blend_vb"}, "22a31278"},
        // BarbaraSummertime
        {{"4.0", "BarbaraSummertime", "draw_vb"}, "60fcbabe"},
        {{"4.0", "BarbaraSummertime", "position_vb"}, "8b9e7c22"},
        {{"4.0", "BarbaraSummertime", "blend_vb"}, "639d62b6"},
        {{"4.0", "BarbaraSummertime", "texcoord_vb"}, "27057f58"},
        {{"4.0", "BarbaraSummertime", "ib"}, "a411cfbc"},
        {{"4.0", "BarbaraSummertime", "tex_head_diffuse"}, "fa94dcc6"},
        {{"4.0", "BarbaraSummertime", "tex_head_lightmap"}, "07b96e90"},
        {{"4.0", "BarbaraSummertime", "tex_head_metalmap"}, "b0e08915"},
        {{"4.0", "BarbaraSummertime", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "BarbaraSummertime", "tex_body_diffuse"}, "fa78e66c"},
        {{"4.0", "BarbaraSummertime", "tex_body_lightmap"}, "a8eec489"},
        {{"4.0", "BarbaraSummertime", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "BarbaraSummertime", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "BarbaraSummertime", "tex_dress_diffuse"}, "fa78e66c"},
        {{"4.0", "BarbaraSummertime", "tex_dress_lightmap"}, "a8eec489"},
        {{"4.0", "BarbaraSummertime", "tex_dress_metalmap"}, "b0e08915"},
        {{"4.0", "BarbaraSummertime", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"4.0", "BarbaraSummertime", "tex_face_diffuse"}, "72a0dee8"},
        {{"4.0", "BarbaraSummertime", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "BarbaraSummertime", "tex_face_shadow"}, "3f396398"},
        {{"4.0", "BarbaraSummertime", "tex_face_shadowramp"}, "7eb5b84e"},
        // Diluc
        {{"4.0", "Diluc", "draw_vb"}, "56159d74"},
        {{"4.0", "Diluc", "position_vb"}, "6fdb0963"},
        {{"4.0", "Diluc", "blend_vb"}, "6fd20cc4"},
        {{"4.0", "Diluc", "texcoord_vb"}, "aee0755a"},
        {{"4.0", "Diluc", "ib"}, "d1ac0687"},
        {{"4.0", "Diluc", "tex_head_diffuse"}, "575af152"},
        {{"4.0", "Diluc", "tex_head_lightmap"}, "7112b952"},
        {{"4.0", "Diluc", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Diluc", "tex_body_diffuse"}, "6e2d28e9"},
        {{"4.0", "Diluc", "tex_body_lightmap"}, "deff7a87"},
        {{"4.0", "Diluc", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "Diluc", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Diluc", "tex_face_diffuse"}, "8b50c50f"},
        {{"4.0", "Diluc", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "Diluc", "tex_face_shadow"}, "f596208e"},
        {{"4.0", "Diluc", "tex_face_shadowramp"}, "7eb5b84e"},
        // DilucFlamme
        {{"4.0", "DilucFlamme", "draw_vb"}, "aeab733d"},
        {{"4.0", "DilucFlamme", "position_vb"}, "a2d909c8"},
        {{"4.0", "DilucFlamme", "blend_vb"}, "105887c0"},
        {{"4.0", "DilucFlamme", "texcoord_vb"}, "16350d1b"},
        {{"4.0", "DilucFlamme", "ib"}, "9de6528c"},
        {{"4.0", "DilucFlamme", "tex_head_diffuse"}, "a8af7297"},
        {{"4.0", "DilucFlamme", "tex_head_lightmap"}, "2e936e4a"},
        {{"4.0", "DilucFlamme", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "DilucFlamme", "tex_body_diffuse"}, "d8f0b883"},
        {{"4.0", "DilucFlamme", "tex_body_lightmap"}, "05a1b11e"},
        {{"4.0", "DilucFlamme", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "DilucFlamme", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "DilucFlamme", "tex_dress_diffuse"}, "d8f0b883"},
        {{"4.0", "DilucFlamme", "tex_dress_lightmap"}, "05a1b11e"},
        {{"4.0", "DilucFlamme", "tex_dress_metalmap"}, "b0e08915"},
        {{"4.0", "DilucFlamme", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"4.0", "DilucFlamme", "tex_face_diffuse"}, "8b50c50f"},
        {{"4.0", "DilucFlamme", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "DilucFlamme", "tex_face_shadow"}, "f596208e"},
        {{"4.0", "DilucFlamme", "tex_face_shadowramp"}, "7eb5b84e"},
        // Fischl
        {{"4.0", "Fischl", "draw_vb"}, "6c491d3b"},
        {{"4.0", "Fischl", "position_vb"}, "9838aedf"},
        {{"4.0", "Fischl", "blend_vb"}, "0d1c1932"},
        {{"4.0", "Fischl", "texcoord_vb"}, "d451d8d8"},
        {{"4.0", "Fischl", "ib"}, "5cfc7a92"},
        {{"4.0", "Fischl", "tex_head_diffuse"}, "8b7f4637"},
        {{"4.0", "Fischl", "tex_head_lightmap"}, "3b8e30d7"},
        {{"4.0", "Fischl", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Fischl", "tex_body_diffuse"}, "9f758879"},
        {{"4.0", "Fischl", "tex_body_lightmap"}, "3c5e7327"},
        {{"4.0", "Fischl", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "Fischl", "tex_body_shadowramp"}, "59cd2559"},
        {{"4.0", "Fischl", "tex_dress_diffuse"}, "9f758879"},
        {{"4.0", "Fischl", "tex_dress_lightmap"}, "3c5e7327"},
        {{"4.0", "Fischl", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Fischl", "tex_face_diffuse"}, "0cd456af"},
        {{"4.0", "Fischl", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "Fischl", "tex_face_shadow"}, "3f396398"},
        // FischlHighness
        {{"4.0", "FischlHighness", "draw_vb"}, "3cc8f82b"},
        {{"4.0", "FischlHighness", "position_vb"}, "8f473224"},
        {{"4.0", "FischlHighness", "blend_vb"}, "dbd6a5c3"},
        {{"4.0", "FischlHighness", "texcoord_vb"}, "a800a294"},
        {{"4.0", "FischlHighness", "ib"}, "95bf8d7e"},
        {{"4.0", "FischlHighness", "tex_head_diffuse"}, "de37696a"},
        {{"4.0", "FischlHighness", "tex_head_lightmap"}, "2f2f6932"},
        {{"4.0", "FischlHighness", "tex_head_metalmap"}, "b0e08915"},
        {{"4.0", "FischlHighness", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "FischlHighness", "tex_body_diffuse"}, "a132243b"},
        {{"4.0", "FischlHighness", "tex_body_lightmap"}, "61c02f66"},
        {{"4.0", "FischlHighness", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "FischlHighness", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "FischlHighness", "tex_face_diffuse"}, "0cd456af"},
        {{"4.0", "FischlHighness", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "FischlHighness", "tex_face_shadow"}, "3f396398"},
        {{"4.0", "FischlHighness", "tex_face_shadowramp"}, "7eb5b84e"},
        // Ganyu
        {{"4.0", "Ganyu", "draw_vb"}, "721ca964"},
        {{"4.0", "Ganyu", "position_vb"}, "a5169f1d"},
        {{"4.0", "Ganyu", "blend_vb"}, "6f47a39d"},
        {{"4.0", "Ganyu", "texcoord_vb"}, "cf27251f"},
        {{"4.0", "Ganyu", "ib"}, "2da186bc"},
        {{"4.0", "Ganyu", "tex_head_diffuse"}, "6d78ac96"},
        {{"4.0", "Ganyu", "tex_head_lightmap"}, "9b0d2126"},
        {{"4.0", "Ganyu", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Ganyu", "tex_body_diffuse"}, "8a151913"},
        {{"4.0", "Ganyu", "tex_body_lightmap"}, "dbcf1d72"},
        {{"4.0", "Ganyu", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "Ganyu", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Ganyu", "tex_dress_diffuse"}, "8a151913"},
        {{"4.0", "Ganyu", "tex_dress_lightmap"}, "dbcf1d72"},
        {{"4.0", "Ganyu", "tex_dress_metalmap"}, "b0e08915"},
        {{"4.0", "Ganyu", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Ganyu", "tex_face_diffuse"}, "b2657593"},
        {{"4.0", "Ganyu", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "Ganyu", "tex_face_shadow"}, "3f396398"},
        {{"4.0", "Ganyu", "tex_face_shadowramp"}, "7eb5b84e"},
        // HuTao
        {{"4.0", "HuTao", "draw_vb"}, "60345291"},
        {{"4.0", "HuTao", "position_vb"}, "dd16576c"},
        {{"4.0", "HuTao", "blend_vb"}, "153dba3f"},
        {{"4.0", "HuTao", "texcoord_vb"}, "51afdfcf"},
        {{"4.0", "HuTao", "ib"}, "0535853d"},
        {{"4.0", "HuTao", "tex_head_diffuse"}, "565beee6"},
        {{"4.0", "HuTao", "tex_head_lightmap"}, "245dac60"},
        {{"4.0", "HuTao", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "HuTao", "tex_body_diffuse"}, "e72dc049"},
        {{"4.0", "HuTao", "tex_body_lightmap"}, "ddfeb6b9"},
        {{"4.0", "HuTao", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "HuTao", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "HuTao", "tex_face_diffuse"}, "d00bb0ef"},
        {{"4.0", "HuTao", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "HuTao", "tex_face_shadow"}, "3f396398"},
        {{"4.0", "HuTao", "tex_face_shadowramp"}, "7eb5b84e"},
        // Jean
        {{"4.0", "Jean", "draw_vb"}, "e6055135"},
        {{"4.0", "Jean", "position_vb"}, "191af650"},
        {{"4.0", "Jean", "blend_vb"}, "3cb8153c"},
        {{"4.0", "Jean", "texcoord_vb"}, "1722136c"},
        {{"4.0", "Jean", "ib"}, "29835d20"},
        {{"4.0", "Jean", "tex_head_diffuse"}, "dba2791d"},
        {{"4.0", "Jean", "tex_head_lightmap"}, "0bd77e81"},
        {{"4.0", "Jean", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Jean", "tex_body_diffuse"}, "d1ae8efe"},
        {{"4.0", "Jean", "tex_body_lightmap"}, "cee17ba5"},
        {{"4.0", "Jean", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "Jean", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Jean", "tex_face_diffuse"}, "c2d1a57e"},
        {{"4.0", "Jean", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "Jean", "tex_face_shadow"}, "bf9fccca"},
        {{"4.0", "Jean", "tex_face_shadowramp"}, "7eb5b84e"},
        // JeanCN
        {{"4.0", "JeanCN", "draw_vb"}, "2a29e333"},
        {{"4.0", "JeanCN", "position_vb"}, "93bb2522"},
        {{"4.0", "JeanCN", "blend_vb"}, "d159bf31"},
        {{"4.0", "JeanCN", "texcoord_vb"}, "0ffefb98"},
        {{"4.0", "JeanCN", "ib"}, "920c0b3f"},
        {{"4.0", "JeanCN", "tex_head_diffuse"}, "6eca0f93"},
        {{"4.0", "JeanCN", "tex_head_lightmap"}, "92ed604c"},
        {{"4.0", "JeanCN", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "JeanCN", "tex_body_diffuse"}, "0f9c7705"},
        {{"4.0", "JeanCN", "tex_body_lightmap"}, "617c45a0"},
        {{"4.0", "JeanCN", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "JeanCN", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "JeanCN", "tex_face_diffuse"}, "c2d1a57e"},
        {{"4.0", "JeanCN", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "JeanCN", "tex_face_shadow"}, "bf9fccca"},
        {{"4.0", "JeanCN", "tex_face_shadowramp"}, "7eb5b84e"},
        // JeanSea
        {{"4.0", "JeanSea", "draw_vb"}, "972d56ee"},
        {{"4.0", "JeanSea", "position_vb"}, "16fef1eb"},
        {{"4.0", "JeanSea", "blend_vb"}, "ac801371"},
        {{"4.0", "JeanSea", "texcoord_vb"}, "3ffb0363"},
        {{"4.0", "JeanSea", "ib"}, "5114a891"},
        {{"4.0", "JeanSea", "tex_head_diffuse"}, "3b4efe72"},
        {{"4.0", "JeanSea", "tex_head_lightmap"}, "4b8a3da9"},
        {{"4.0", "JeanSea", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "JeanSea", "tex_body_diffuse"}, "e555db10"},
        {{"4.0", "JeanSea", "tex_body_lightmap"}, "15671abb"},
        {{"4.0", "JeanSea", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "JeanSea", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "JeanSea", "tex_dress_diffuse"}, "e555db10"},
        {{"4.0", "JeanSea", "tex_dress_lightmap"}, "15671abb"},
        {{"4.0", "JeanSea", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"4.0", "JeanSea", "tex_face_diffuse"}, "c2d1a57e"},
        {{"4.0", "JeanSea", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "JeanSea", "tex_face_shadow"}, "bf9fccca"},
        {{"4.0", "JeanSea", "tex_face_shadowramp"}, "7eb5b84e"},
        // Kaeya
        {{"4.0", "Kaeya", "draw_vb"}, "4b0aa762"},
        {{"4.0", "Kaeya", "position_vb"}, "8a081f34"},
        {{"4.0", "Kaeya", "blend_vb"}, "763b60b9"},
        {{"4.0", "Kaeya", "texcoord_vb"}, "fb2eff2a"},
        {{"4.0", "Kaeya", "ib"}, "13eb3d85"},
        {{"4.0", "Kaeya", "tex_head_diffuse"}, "0fbefdbe"},
        {{"4.0", "Kaeya", "tex_head_lightmap"}, "34e0c421"},
        {{"4.0", "Kaeya", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Kaeya", "tex_body_diffuse"}, "80a44a1a"},
        {{"4.0", "Kaeya", "tex_body_lightmap"}, "5d9ff9ba"},
        {{"4.0", "Kaeya", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "Kaeya", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Kaeya", "tex_dress_diffuse"}, "80a44a1a"},
        {{"4.0", "Kaeya", "tex_dress_lightmap"}, "5d9ff9ba"},
        {{"4.0", "Kaeya", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Kaeya", "tex_face_diffuse"}, "6d5856da"},
        {{"4.0", "Kaeya", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "Kaeya", "tex_face_shadow"}, "f596208e"},
        {{"4.0", "Kaeya", "tex_face_shadowramp"}, "7eb5b84e"},
        // KaeyaSailwind
        {{"4.0", "KaeyaSailwind", "draw_vb"}, "bdb6e3b7"},
        {{"4.0", "KaeyaSailwind", "position_vb"}, "b9b77eff"},
        {{"4.0", "KaeyaSailwind", "blend_vb"}, "e026c9ae"},
        {{"4.0", "KaeyaSailwind", "texcoord_vb"}, "74dce34a"},
        {{"4.0", "KaeyaSailwind", "ib"}, "59f2a0f2"},
        {{"4.0", "KaeyaSailwind", "tex_head_diffuse"}, "8bdd311f"},
        {{"4.0", "KaeyaSailwind", "tex_head_lightmap"}, "d0f3065c"},
        {{"4.0", "KaeyaSailwind", "tex_head_metalmap"}, "b0e08915"},
        {{"4.0", "KaeyaSailwind", "tex_head_shadowramp"}, "58d2635b"},
        {{"4.0", "KaeyaSailwind", "tex_body_normalmap"}, "1077694d"},
        {{"4.0", "KaeyaSailwind", "tex_body_diffuse"}, "a48a72a3"},
        {{"4.0", "KaeyaSailwind", "tex_body_lightmap"}, "1f8619fc"},
        {{"4.0", "KaeyaSailwind", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "KaeyaSailwind", "tex_dress_diffuse"}, "8bdd311f"},
        {{"4.0", "KaeyaSailwind", "tex_dress_lightmap"}, "d0f3065c"},
        {{"4.0", "KaeyaSailwind", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"4.0", "KaeyaSailwind", "tex_dress_metalmap"}, "b0e08915"},
        {{"4.0", "KaeyaSailwind", "tex_face_diffuse"}, "4e6a8e9d"},
        {{"4.0", "KaeyaSailwind", "tex_face_lightmap"}, "830046fd"},
        {{"4.0", "KaeyaSailwind", "tex_face_shadow"}, "5a1dc9f0"},
        {{"4.0", "KaeyaSailwind", "tex_face_shadowramp"}, "58d2635b"},
        // Keqing
        {{"4.0", "Keqing", "draw_vb"}, "4526145e"},
        {{"4.0", "Keqing", "position_vb"}, "3aaf3e94"},
        {{"4.0", "Keqing", "blend_vb"}, "0bf8e621"},
        {{"4.0", "Keqing", "texcoord_vb"}, "723848fe"},
        {{"4.0", "Keqing", "ib"}, "f325e394"},
        {{"4.0", "Keqing", "tex_head_diffuse"}, "58de714b"},
        {{"4.0", "Keqing", "tex_head_lightmap"}, "da3e4a28"},
        {{"4.0", "Keqing", "tex_head_metalmap"}, "b0e08915"},
        {{"4.0", "Keqing", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Keqing", "tex_body_diffuse"}, "874b8c0b"},
        {{"4.0", "Keqing", "tex_body_lightmap"}, "0695efb7"},
        {{"4.0", "Keqing", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "Keqing", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Keqing", "tex_dress_diffuse"}, "874b8c0b"},
        {{"4.0", "Keqing", "tex_dress_lightmap"}, "0695efb7"},
        {{"4.0", "Keqing", "tex_dress_metalmap"}, "b0e08915"},
        {{"4.0", "Keqing", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Keqing", "tex_face_diffuse"}, "d8c9c399"},
        {{"4.0", "Keqing", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "Keqing", "tex_face_shadow"}, "3f396398"},
        {{"4.0", "Keqing", "tex_face_shadowramp"}, "7eb5b84e"},
        // KeqingOpulent
        {{"4.0", "KeqingOpulent", "draw_vb"}, "efcc8769"},
        {{"4.0", "KeqingOpulent", "position_vb"}, "0d7e3cc5"},
        {{"4.0", "KeqingOpulent", "blend_vb"}, "6f010b58"},
        {{"4.0", "KeqingOpulent", "texcoord_vb"}, "52f78cb7"},
        {{"4.0", "KeqingOpulent", "ib"}, "44bba21c"},
        {{"4.0", "KeqingOpulent", "tex_head_diffuse"}, "e2d7ae66"},
        {{"4.0", "KeqingOpulent", "tex_head_lightmap"}, "13e2b0ab"},
        {{"4.0", "KeqingOpulent", "tex_head_metalmap"}, "b0e08915"},
        {{"4.0", "KeqingOpulent", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "KeqingOpulent", "tex_body_diffuse"}, "2af5bf71"},
        {{"4.0", "KeqingOpulent", "tex_body_lightmap"}, "195af53a"},
        {{"4.0", "KeqingOpulent", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "KeqingOpulent", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "KeqingOpulent", "tex_face_diffuse"}, "c2b17f84"},
        {{"4.0", "KeqingOpulent", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "KeqingOpulent", "tex_face_shadow"}, "3f396398"},
        {{"4.0", "KeqingOpulent", "tex_face_shadowramp"}, "7eb5b84e"},
        // Kirara
        {{"4.0", "Kirara", "draw_vb"}, "e656b9fd"},
        {{"4.0", "Kirara", "position_vb"}, "cc833025"},
        {{"4.0", "Kirara", "blend_vb"}, "01d54938"},
        {{"4.0", "Kirara", "texcoord_vb"}, "33b3d6e5"},
        {{"4.0", "Kirara", "ib"}, "ce3dc5a2"},
        {{"4.0", "Kirara", "tex_head_normalmap"}, "6006d89d"},
        {{"4.0", "Kirara", "tex_head_diffuse"}, "0998fcda"},
        {{"4.0", "Kirara", "tex_head_lightmap"}, "c90298cc"},
        {{"4.0", "Kirara", "tex_head_metalmap"}, "b0e08915"},
        {{"4.0", "Kirara", "tex_body_normalmap"}, "acf97111"},
        {{"4.0", "Kirara", "tex_body_diffuse"}, "9feba8b9"},
        {{"4.0", "Kirara", "tex_body_lightmap"}, "2fadf527"},
        {{"4.0", "Kirara", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "Kirara", "tex_dress_normalmap"}, "acf97111"},
        {{"4.0", "Kirara", "tex_dress_diffuse"}, "9feba8b9"},
        {{"4.0", "Kirara", "tex_dress_lightmap"}, "2fadf527"},
        {{"4.0", "Kirara", "tex_dress_metalmap"}, "b0e08915"},
        // KIRARA'S FACE: ONE TEXTURE, AND IT IS THE DIFFUSE (corrected 2026-09-11).
        //
        // This used to read
        //
        //     tex_face_normalmap  6eb20522
        //     tex_face_diffuse    4e3376db
        //     tex_face_lightmap   30180763
        //
        // which was a FAITHFUL copy of what GI-Model-Importer-Assets said at the time -- its 4.3
        // and 4.4 dumps really do list all three under Kirara's Face component. The assets repo
        // then corrected itself in its "Characters re-dump" commit, and has said this ever since:
        //
        //     Face -> [["Diffuse", ".dds", "6eb20522"]]
        //
        // One texture. The NormalMap and LightMap entries were phantoms, and 6eb20522 -- the hash
        // that never changed -- was simply MISLABELLED. So this is a label correction rather than a
        // hash update, which is why the 4.0 row moves too: the game's texture did not change, only
        // the dump's opinion of what it was.
        //
        // Two reasons the two dropped rows are dropped rather than left alone. tex_face_normalmap
        // was the ONLY such row in this entire table -- no other character has one, because faces
        // do not carry a normal map -- and keeping it alongside the corrected diffuse would give
        // Kirara two rows with the same hash, which is the shared-hash reverse-lookup trap where
        // RegAssetRemap is free to land on either.
        //
        // The symptom while it was wrong: a Kirara mod's real face section (hash 6eb20522) did not
        // classify as the face at all, so the fix left it alone and separately downloaded a face
        // diffuse the mod already had.
        //
        // NOTE ON POLICY, because this looks like it contradicts one and does not. The maintainer's
        // rule for this table is to FOLLOW the assets repo even where it is known to be wrong and
        // record the doubt -- see the pure-Python HashData.py's own notes on LisaStudent's
        // ps-t0 ("in actuality, this a normal map"), ShenheFrostFlower's invented normal maps ("Im
        // just going to follow what GIMI assets has even though I know it is wrong") and a
        // tex_dress_shadowramp whose value is the string "000050-ps-t3". This change does not
        // depart from that rule; it follows the assets repo to a NEWER state of the same file.
        {{"4.0", "Kirara", "tex_face_diffuse"}, "6eb20522"},
        // Klee
        {{"4.0", "Klee", "draw_vb"}, "52469e36"},
        {{"4.0", "Klee", "position_vb"}, "dcd74904"},
        {{"4.0", "Klee", "blend_vb"}, "aec1d55e"},
        {{"4.0", "Klee", "texcoord_vb"}, "c3448489"},
        {{"4.0", "Klee", "ib"}, "3fe81b2a"},
        {{"4.0", "Klee", "tex_head_diffuse"}, "76672fcd"},
        {{"4.0", "Klee", "tex_head_lightmap"}, "5f5c4d6e"},
        {{"4.0", "Klee", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Klee", "tex_body_diffuse"}, "20530946"},
        {{"4.0", "Klee", "tex_body_lightmap"}, "a0d91469"},
        {{"4.0", "Klee", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "Klee", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Klee", "tex_face_diffuse"}, "7fccd783"},
        {{"4.0", "Klee", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "Klee", "tex_face_shadow"}, "380a1467"},
        {{"4.0", "Klee", "tex_face_shadowramp"}, "7eb5b84e"},
        // KleeBlossomingStarlight
        {{"4.0", "KleeBlossomingStarlight", "draw_vb"}, "6234ae22"},
        {{"4.0", "KleeBlossomingStarlight", "position_vb"}, "0f5fedb4"},
        {{"4.0", "KleeBlossomingStarlight", "blend_vb"}, "652497c2"},
        {{"4.0", "KleeBlossomingStarlight", "texcoord_vb"}, "4d6c496b"},
        {{"4.0", "KleeBlossomingStarlight", "ib"}, "742c4ed5"},
        {{"4.0", "KleeBlossomingStarlight", "tex_head_diffuse"}, "b0929218"},
        {{"4.0", "KleeBlossomingStarlight", "tex_head_lightmap"}, "db315fa4"},
        {{"4.0", "KleeBlossomingStarlight", "tex_head_metalmap"}, "b0e08915"},
        {{"4.0", "KleeBlossomingStarlight", "tex_head_shadowramp"}, "58d2635b"},
        {{"4.0", "KleeBlossomingStarlight", "tex_body_diffuse"}, "27a8989a"},
        {{"4.0", "KleeBlossomingStarlight", "tex_body_lightmap"}, "c085a587"},
        {{"4.0", "KleeBlossomingStarlight", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "KleeBlossomingStarlight", "tex_body_shadowramp"}, "58d2635b"},
        {{"4.0", "KleeBlossomingStarlight", "tex_dress_diffuse"}, "b0929218"},
        {{"4.0", "KleeBlossomingStarlight", "tex_dress_lightmap"}, "db315fa4"},
        {{"4.0", "KleeBlossomingStarlight", "tex_dress_metalmap"}, "b0e08915"},
        {{"4.0", "KleeBlossomingStarlight", "tex_dress_shadowramp"}, "58d2635b"},
        // Lisa
        {{"4.0", "Lisa", "position_vb"}, "2a557add"},
        {{"4.0", "Lisa", "blend_vb"}, "8bfa989d"},
        {{"4.0", "Lisa", "texcoord_vb"}, "92b87c71"},
        // LisaStudent
        // HER FACE DIFFUSE, likewise missing and likewise confirmed upstream:
        // GI-Model-Importer-Assets/PlayerCharacterData/LisaStudent gives Face Diffuse = 95cb454c.
        //
        // KleeBlossomingStarlight, in this same batch, is the one that stays empty: she has NO
        // Face component in the assets repo at all, so there is nothing to confirm against and
        // inferring one from Klee is the guess this table's policy forbids. Her generated face
        // section therefore still carries a register and no hash -- see NilouBreeze's row for the
        // probe showing what that does and does not cost.
        {{"4.0", "LisaStudent", "tex_face_diffuse"}, "95cb454c"},
        {{"4.0", "LisaStudent", "draw_vb"}, "362fb2b3"},
        {{"4.0", "LisaStudent", "position_vb"}, "37c70461"},
        {{"4.0", "LisaStudent", "blend_vb"}, "5db2f8f4"},
        {{"4.0", "LisaStudent", "texcoord_vb"}, "d77ffc4f"},
        {{"4.0", "LisaStudent", "ib"}, "cbda8639"},
        {{"4.0", "LisaStudent", "tex_head_normalmap"}, "438c9349"},
        {{"4.0", "LisaStudent", "tex_head_diffuse"}, "f7a42411"},
        {{"4.0", "LisaStudent", "tex_head_lightmap"}, "040d3ada"},
        {{"4.0", "LisaStudent", "tex_head_metalmap"}, "b0e08915"},
        {{"4.0", "LisaStudent", "tex_body_normalmap"}, "35136f7b"},
        {{"4.0", "LisaStudent", "tex_body_diffuse"}, "02cb9df7"},
        {{"4.0", "LisaStudent", "tex_body_lightmap"}, "cbf77c41"},
        {{"4.0", "LisaStudent", "tex_body_metalmap"}, "b0e08915"},
        // Mona
        {{"4.0", "Mona", "draw_vb"}, "00741928"},
        {{"4.0", "Mona", "position_vb"}, "20d0bfab"},
        {{"4.0", "Mona", "blend_vb"}, "52f0e9a0"},
        {{"4.0", "Mona", "texcoord_vb"}, "a8191396"},
        {{"4.0", "Mona", "ib"}, "ef876207"},
        {{"4.0", "Mona", "tex_head_diffuse"}, "b518c5a5"},
        {{"4.0", "Mona", "tex_head_lightmap"}, "0c679d22"},
        {{"4.0", "Mona", "tex_head_metalmap"}, "b0e08915"},
        {{"4.0", "Mona", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Mona", "tex_body_diffuse"}, "5f873d89"},
        {{"4.0", "Mona", "tex_body_lightmap"}, "29d50a21"},
        {{"4.0", "Mona", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "Mona", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Mona", "tex_face_diffuse"}, "8e116301"},
        {{"4.0", "Mona", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "Mona", "tex_face_shadow"}, "bf9fccca"},
        {{"4.0", "Mona", "tex_face_shadowramp"}, "7eb5b84e"},
        // MonaCN
        {{"4.0", "MonaCN", "draw_vb"}, "41f18240"},
        {{"4.0", "MonaCN", "position_vb"}, "ee5ed1dc"},
        {{"4.0", "MonaCN", "blend_vb"}, "bad2731b"},
        {{"4.0", "MonaCN", "texcoord_vb"}, "e543af5d"},
        {{"4.0", "MonaCN", "ib"}, "ed79ea5b"},
        {{"4.0", "MonaCN", "tex_head_diffuse"}, "0320a4d2"},
        {{"4.0", "MonaCN", "tex_head_lightmap"}, "df0f8b90"},
        {{"4.0", "MonaCN", "tex_head_metalmap"}, "b0e08915"},
        {{"4.0", "MonaCN", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "MonaCN", "tex_body_diffuse"}, "c043f913"},
        {{"4.0", "MonaCN", "tex_body_lightmap"}, "a3369d08"},
        {{"4.0", "MonaCN", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "MonaCN", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "MonaCN", "tex_face_diffuse"}, "8e116301"},
        {{"4.0", "MonaCN", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "MonaCN", "tex_face_shadow"}, "bf9fccca"},
        {{"4.0", "MonaCN", "tex_face_shadowramp"}, "7eb5b84e"},
        // Nilou
        {{"4.0", "Nilou", "draw_vb"}, "2f95abf6"},
        {{"4.0", "Nilou", "position_vb"}, "b2acc1df"},
        {{"4.0", "Nilou", "blend_vb"}, "fda8e783"},
        {{"4.0", "Nilou", "texcoord_vb"}, "583fba29"},
        {{"4.0", "Nilou", "ib"}, "265e34e3"},
        {{"4.0", "Nilou", "tex_head_normalmap"}, "6f0680d3"},
        {{"4.0", "Nilou", "tex_head_diffuse"}, "9caa70ad"},
        {{"4.0", "Nilou", "tex_head_lightmap"}, "b2501b97"},
        {{"4.0", "Nilou", "tex_head_metalmap"}, "b0e08915"},
        {{"4.0", "Nilou", "tex_body_normalmap"}, "a87ce1c0"},
        {{"4.0", "Nilou", "tex_body_diffuse"}, "91cb97a8"},
        {{"4.0", "Nilou", "tex_body_lightmap"}, "29cf0914"},
        {{"4.0", "Nilou", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "Nilou", "tex_dress_normalmap"}, "a87ce1c0"},
        {{"4.0", "Nilou", "tex_dress_diffuse"}, "91cb97a8"},

        // WAS "29cf09   14" -- three spaces inside the hex, so it matched no resource and Nilou's
        // dress lightmap was silently never remapped (repaired 2026-09-11). The same typo is in the
        // pure-Python source this table was generated from (FixRaidenBoss6.py line 4992), so we
        // carried it faithfully, which is exactly why an A/B could never report it: both scripts
        // agreed, and both did nothing.
        //
        // The replacement is not a guess. GI-Model-Importer-Assets/PlayerCharacterData/Nilou's
        // hash.json gives the Dress component LightMap = 29cf0914, and Nilou's own tex_body_lightmap
        // two lines up is already 29cf0914 -- her body and dress share every other texture too.
        {{"4.0", "Nilou", "tex_dress_lightmap"}, "29cf0914"},
        {{"4.0", "Nilou", "tex_dress_metalmap"}, "b0e08915"},
        {{"4.0", "Nilou", "tex_face_diffuse"}, "0957b10f"},
        {{"4.0", "Nilou", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "Nilou", "tex_face_shadow"}, "3f396398"},
        {{"4.0", "Nilou", "tex_face_metalmap"}, "b0e08915"},
        // Ningguang
        {{"4.0", "Ningguang", "draw_vb"}, "e4fc5902"},
        {{"4.0", "Ningguang", "position_vb"}, "55b43e99"},
        {{"4.0", "Ningguang", "blend_vb"}, "9f7dc19c"},
        {{"4.0", "Ningguang", "texcoord_vb"}, "906ad233"},
        {{"4.0", "Ningguang", "ib"}, "93085db7"},
        {{"4.0", "Ningguang", "tex_head_diffuse"}, "e0789f0d"},
        {{"4.0", "Ningguang", "tex_head_lightmap"}, "5d182ae7"},
        {{"4.0", "Ningguang", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Ningguang", "tex_body_diffuse"}, "5ffe95c2"},
        {{"4.0", "Ningguang", "tex_body_lightmap"}, "64e6b893"},
        {{"4.0", "Ningguang", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "Ningguang", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Ningguang", "tex_dress_diffuse"}, "5ffe95c2"},
        {{"4.0", "Ningguang", "tex_dress_lightmap"}, "64e6b893"},
        {{"4.0", "Ningguang", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Ningguang", "tex_face_diffuse"}, "4cc85338"},
        {{"4.0", "Ningguang", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "Ningguang", "tex_face_shadow"}, "bf9fccca"},
        {{"4.0", "Ningguang", "tex_face_shadowramp"}, "7eb5b84e"},
        // NingguangOrchid
        {{"4.0", "NingguangOrchid", "draw_vb"}, "10de9c78"},
        {{"4.0", "NingguangOrchid", "position_vb"}, "db37b198"},
        {{"4.0", "NingguangOrchid", "blend_vb"}, "a8246d4a"},
        {{"4.0", "NingguangOrchid", "texcoord_vb"}, "396aa3ec"},
        {{"4.0", "NingguangOrchid", "ib"}, "f1d09b47"},
        {{"4.0", "NingguangOrchid", "tex_head_diffuse"}, "b68d7488"},
        {{"4.0", "NingguangOrchid", "tex_head_lightmap"}, "bc1034dd"},
        {{"4.0", "NingguangOrchid", "tex_head_metalmap"}, "b0e08915"},
        {{"4.0", "NingguangOrchid", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "NingguangOrchid", "tex_body_diffuse"}, "a4597b85"},
        {{"4.0", "NingguangOrchid", "tex_body_lightmap"}, "0e26784e"},
        {{"4.0", "NingguangOrchid", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "NingguangOrchid", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "NingguangOrchid", "tex_dress_diffuse"}, "a4597b85"},
        {{"4.0", "NingguangOrchid", "tex_dress_lightmap"}, "0e26784e"},
        {{"4.0", "NingguangOrchid", "tex_dress_metalmap"}, "b0e08915"},
        {{"4.0", "NingguangOrchid", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"4.0", "NingguangOrchid", "tex_face_diffuse"}, "4cc85338"},
        {{"4.0", "NingguangOrchid", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "NingguangOrchid", "tex_face_shadow"}, "bf9fccca"},
        {{"4.0", "NingguangOrchid", "tex_face_shadowramp"}, "7eb5b84e"},
        // Raiden
        {{"4.0", "Raiden", "draw_vb"}, "a05e7bec"},
        {{"4.0", "Raiden", "position_vb"}, "e48c61f3"},
        {{"4.0", "Raiden", "blend_vb"}, "1a495487"},
        {{"4.0", "Raiden", "texcoord_vb"}, "0c37fc86"},
        {{"4.0", "Raiden", "ib"}, "428c56cd"},
        {{"4.0", "Raiden", "tex_head_diffuse"}, "877ea73c"},
        {{"4.0", "Raiden", "tex_head_lightmap"}, "90ffd990"},
        {{"4.0", "Raiden", "tex_head_metalmap"}, "b0e08915"},
        {{"4.0", "Raiden", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Raiden", "tex_body_diffuse"}, "9b5d87e0"},
        {{"4.0", "Raiden", "tex_body_lightmap"}, "452e0279"},
        {{"4.0", "Raiden", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "Raiden", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Raiden", "tex_dress_diffuse"}, "9b5d87e0"},
        {{"4.0", "Raiden", "tex_dress_lightmap"}, "452e0279"},
        {{"4.0", "Raiden", "tex_dress_metalmap"}, "b0e08915"},
        {{"4.0", "Raiden", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Raiden", "tex_face_diffuse"}, "20174ee8"},
        {{"4.0", "Raiden", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "Raiden", "tex_face_shadow"}, "bf9fccca"},
        {{"4.0", "Raiden", "tex_face_shadowramp"}, "7eb5b84e"},
        // RaidenBoss
        {{"4.0", "RaidenBoss", "blend_vb"}, "fe5c0180"},
        // Rosaria
        {{"4.0", "Rosaria", "draw_vb"}, "9e1868d9"},
        {{"4.0", "Rosaria", "position_vb"}, "748f40a5"},
        {{"4.0", "Rosaria", "blend_vb"}, "4de959bd"},
        {{"4.0", "Rosaria", "texcoord_vb"}, "06b8fbf5"},
        {{"4.0", "Rosaria", "ib"}, "5d18b9d6"},
        {{"4.0", "Rosaria", "tex_head_diffuse"}, "81b2d0ca"},
        {{"4.0", "Rosaria", "tex_head_lightmap"}, "2f19c547"},
        {{"4.0", "Rosaria", "tex_head_metalmap"}, "b0e08915"},
        {{"4.0", "Rosaria", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Rosaria", "tex_body_diffuse"}, "9abde85f"},
        {{"4.0", "Rosaria", "tex_body_lightmap"}, "743ffc09"},
        {{"4.0", "Rosaria", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "Rosaria", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Rosaria", "tex_dress_diffuse"}, "81b2d0ca"},
        {{"4.0", "Rosaria", "tex_dress_lightmap"}, "2f19c547"},
        {{"4.0", "Rosaria", "tex_dress_metalmap"}, "b0e08915"},
        {{"4.0", "Rosaria", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Rosaria", "tex_extra_diffuse"}, "9abde85f"},
        {{"4.0", "Rosaria", "tex_extra_lightmap"}, "743ffc09"},
        {{"4.0", "Rosaria", "tex_extra_metalmap"}, "b0e08915"},
        {{"4.0", "Rosaria", "tex_extra_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Rosaria", "tex_face_diffuse"}, "2abd61ee"},
        {{"4.0", "Rosaria", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "Rosaria", "tex_face_shadow"}, "bf9fccca"},
        {{"4.0", "Rosaria", "tex_face_shadowramp"}, "7eb5b84e"},
        // RosariaCN
        {{"4.0", "RosariaCN", "draw_vb"}, "f3d4a01a"},
        {{"4.0", "RosariaCN", "position_vb"}, "59a1f8b1"},
        {{"4.0", "RosariaCN", "blend_vb"}, "a7bee046"},
        {{"4.0", "RosariaCN", "texcoord_vb"}, "86e0d16b"},
        {{"4.0", "RosariaCN", "ib"}, "851e4de1"},
        {{"4.0", "RosariaCN", "tex_head_diffuse"}, "55280cb0"},
        {{"4.0", "RosariaCN", "tex_head_lightmap"}, "825c32a0"},
        {{"4.0", "RosariaCN", "tex_head_metalmap"}, "b0e08915"},
        {{"4.0", "RosariaCN", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "RosariaCN", "tex_body_diffuse"}, "bd6fcf34"},
        {{"4.0", "RosariaCN", "tex_body_lightmap"}, "cf7b6deb"},
        {{"4.0", "RosariaCN", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "RosariaCN", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "RosariaCN", "tex_dress_diffuse"}, "55280cb0"},
        {{"4.0", "RosariaCN", "tex_dress_lightmap"}, "825c32a0"},
        {{"4.0", "RosariaCN", "tex_dress_metalmap"}, "b0e08915"},
        {{"4.0", "RosariaCN", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"4.0", "RosariaCN", "tex_extra_diffuse"}, "bd6fcf34"},
        {{"4.0", "RosariaCN", "tex_extra_lightmap"}, "cf7b6deb"},
        {{"4.0", "RosariaCN", "tex_extra_metalmap"}, "b0e08915"},
        {{"4.0", "RosariaCN", "tex_extra_shadowramp"}, "7eb5b84e"},
        {{"4.0", "RosariaCN", "tex_face_diffuse"}, "2abd61ee"},
        {{"4.0", "RosariaCN", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "RosariaCN", "tex_face_shadow"}, "bf9fccca"},
        {{"4.0", "RosariaCN", "tex_face_shadowramp"}, "7eb5b84e"},
        // Shenhe
        {{"4.0", "Shenhe", "draw_vb"}, "fde191d7"},
        {{"4.0", "Shenhe", "position_vb"}, "e44b58b5"},
        {{"4.0", "Shenhe", "blend_vb"}, "541cf273"},
        {{"4.0", "Shenhe", "texcoord_vb"}, "86c4f5ec"},
        {{"4.0", "Shenhe", "ib"}, "0b7d4e4d"},
        {{"4.0", "Shenhe", "tex_head_diffuse"}, "7da9c07b"},
        {{"4.0", "Shenhe", "tex_head_lightmap"}, "e134c758"},
        {{"4.0", "Shenhe", "tex_head_metalmap"}, "b0e08915"},
        {{"4.0", "Shenhe", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Shenhe", "tex_body_diffuse"}, "cba1d6ec"},
        {{"4.0", "Shenhe", "tex_body_lightmap"}, "ce5176af"},
        {{"4.0", "Shenhe", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "Shenhe", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Shenhe", "tex_dress_diffuse"}, "cba1d6ec"},
        {{"4.0", "Shenhe", "tex_dress_lightmap"}, "ce5176af"},
        {{"4.0", "Shenhe", "tex_dress_metalmap"}, "b0e08915"},
        {{"4.0", "Shenhe", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Shenhe", "tex_face_diffuse"}, "f5f393cb"},
        {{"4.0", "Shenhe", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "Shenhe", "tex_face_shadow"}, "bf9fccca"},
        {{"4.0", "Shenhe", "tex_face_shadowramp"}, "7eb5b84e"},
        // Xiangling
        {{"4.0", "Xiangling", "draw_vb"}, "94523bab"},
        {{"4.0", "Xiangling", "position_vb"}, "9427917d"},
        {{"4.0", "Xiangling", "blend_vb"}, "2b663556"},
        {{"4.0", "Xiangling", "texcoord_vb"}, "29744879"},
        {{"4.0", "Xiangling", "ib"}, "5363ff5d"},
        {{"4.0", "Xiangling", "tex_head_diffuse"}, "499e89bf"},
        {{"4.0", "Xiangling", "tex_head_lightmap"}, "ba6a810c"},
        {{"4.0", "Xiangling", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Xiangling", "tex_body_diffuse"}, "abd3a28e"},
        {{"4.0", "Xiangling", "tex_body_lightmap"}, "7e12708e"},
        {{"4.0", "Xiangling", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "Xiangling", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Xiangling", "tex_dress_diffuse"}, "abd3a28e"},
        {{"4.0", "Xiangling", "tex_dress_lightmap"}, "7e12708e"},
        {{"4.0", "Xiangling", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Xiangling", "tex_face_diffuse"}, "1d353f0b"},
        {{"4.0", "Xiangling", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "Xiangling", "tex_face_shadow"}, "3f396398"},
        {{"4.0", "Xiangling", "tex_face_shadowramp"}, "7eb5b84e"},
        // Xingqiu
        {{"4.0", "Xingqiu", "draw_vb"}, "f9caefa2"},
        {{"4.0", "Xingqiu", "position_vb"}, "25aed172"},
        {{"4.0", "Xingqiu", "blend_vb"}, "8f0e9948"},
        {{"4.0", "Xingqiu", "texcoord_vb"}, "4c25bd5f"},
        {{"4.0", "Xingqiu", "ib"}, "ba1d11c3"},
        {{"4.0", "Xingqiu", "tex_head_diffuse"}, "d8e82984"},
        {{"4.0", "Xingqiu", "tex_head_lightmap"}, "69866236"},
        {{"4.0", "Xingqiu", "tex_head_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Xingqiu", "tex_body_diffuse"}, "5423a093"},
        {{"4.0", "Xingqiu", "tex_body_lightmap"}, "0f394cb6"},
        {{"4.0", "Xingqiu", "tex_body_metalmap"}, "b0e08915"},
        {{"4.0", "Xingqiu", "tex_body_shadowramp"}, "7eb5b84e"},
        {{"4.0", "Xingqiu", "tex_face_diffuse"}, "e35f8bf8"},
        {{"4.0", "Xingqiu", "tex_face_lightmap"}, "4e3376db"},
        {{"4.0", "Xingqiu", "tex_face_shadow"}, "59df7508"},
        {{"4.0", "Xingqiu", "tex_face_shadowramp"}, "7eb5b84e"},

        // ===== version 4.1 =====
        // Amber
        {{"4.1", "Amber", "draw_vb"}, "0eef5bbe"},
        // AmberCN
        {{"4.1", "AmberCN", "draw_vb"}, "53eff008"},
        // Ayaka
        {{"4.1", "Ayaka", "draw_vb"}, "9d2c1c5d"},
        // AyakaSpringBloom
        {{"4.1", "AyakaSpringBloom", "draw_vb"}, "04f21fa3"},
        // Barbara
        {{"4.1", "Barbara", "draw_vb"}, "7df968e8"},
        // BarbaraSummertime
        {{"4.1", "BarbaraSummertime", "draw_vb"}, "e9199599"},
        // Diluc
        {{"4.1", "Diluc", "draw_vb"}, "dff0b253"},
        // DilucFlamme
        {{"4.1", "DilucFlamme", "draw_vb"}, "274e5c1a"},
        // Fischl
        {{"4.1", "Fischl", "draw_vb"}, "e5ac321c"},
        // FischlHighness
        {{"4.1", "FischlHighness", "draw_vb"}, "b52dd70c"},
        // Ganyu
        {{"4.1", "Ganyu", "draw_vb"}, "fbf98643"},
        // HuTao
        {{"4.1", "HuTao", "draw_vb"}, "e9d17db6"},
        // Jean
        {{"4.1", "Jean", "draw_vb"}, "6fe07e12"},
        // JeanCN
        {{"4.1", "JeanCN", "draw_vb"}, "a3cccc14"},
        // JeanSea
        {{"4.1", "JeanSea", "draw_vb"}, "1ec879c9"},
        // Kaeya
        {{"4.1", "Kaeya", "draw_vb"}, "c2ef8845"},
        // Keqing
        {{"4.1", "Keqing", "draw_vb"}, "ccc33b79"},
        // KeqingOpulent
        {{"4.1", "KeqingOpulent", "draw_vb"}, "6629a84e"},
        // Kirara
        {{"4.1", "Kirara", "draw_vb"}, "6fb396da"},
        // Klee
        {{"4.1", "Klee", "draw_vb"}, "dba3b111"},
        // KleeBlossomingStarlight
        {{"4.1", "KleeBlossomingStarlight", "draw_vb"}, "ebd18105"},
        // Lisa
        {{"4.1", "Lisa", "draw_vb"}, "e6af2c6d"},
        // LisaStudent
        {{"4.1", "LisaStudent", "draw_vb"}, "bfca9d94"},
        // Mona
        {{"4.1", "Mona", "draw_vb"}, "8991360f"},
        // MonaCN
        {{"4.1", "MonaCN", "draw_vb"}, "c814ad67"},
        // Nilou
        {{"4.1", "Nilou", "draw_vb"}, "a67084d1"},
        // Ningguang
        {{"4.1", "Ningguang", "draw_vb"}, "6d197625"},
        // NingguangOrchid
        {{"4.1", "NingguangOrchid", "draw_vb"}, "993bb35f"},
        // Raiden
        {{"4.1", "Raiden", "draw_vb"}, "29bb54cb"},
        // Rosaria
        {{"4.1", "Rosaria", "draw_vb"}, "17fd47fe"},
        // RosariaCN
        {{"4.1", "RosariaCN", "draw_vb"}, "7a318f3d"},
        // Shenhe
        {{"4.1", "Shenhe", "draw_vb"}, "7404bef0"},
        // Xingqiu
        {{"4.1", "Xingqiu", "draw_vb"}, "702fc085"},
        // Xiangling
        {{"4.1", "Xiangling", "draw_vb"}, "1db7148c"},

        // ===== version 4.3 =====
        // Amber
        {{"4.3", "Amber", "ib"}, "a1a2bbfb"},
        // AmberCN
        {{"4.3", "AmberCN", "ib"}, "b41d4d94"},
        // Ayaka
        {{"4.3", "Ayaka", "ib"}, "0cafd227"},
        // Barbara
        {{"4.3", "Barbara", "ib"}, "1bc3490d"},
        // BarbaraSummertime
        {{"4.3", "BarbaraSummertime", "ib"}, "9cc5a563"},
        // Diluc
        {{"4.3", "Diluc", "ib"}, "e9786c58"},
        // DilucFlamme
        {{"4.3", "DilucFlamme", "ib"}, "a5323853"},
        // Fischl
        {{"4.3", "Fischl", "ib"}, "6428104d"},
        // FischlHighness
        {{"4.3", "FischlHighness", "ib"}, "ad6be7a1"},
        // Ganyu
        {{"4.3", "Ganyu", "ib"}, "1575ec63"},
        // HuTao
        {{"4.3", "HuTao", "ib"}, "3de1efe2"},
        // Jean
        {{"4.3", "Jean", "ib"}, "115737ff"},
        // JeanCN
        {{"4.3", "JeanCN", "ib"}, "aad861e0"},
        // JeanSea
        {{"4.3", "JeanSea", "ib"}, "69c0c24e"},
        // Kaeya
        {{"4.3", "Kaeya", "ib"}, "2b3f575a"},
        // Keqing
        {{"4.3", "Keqing", "ib"}, "cbf1894b"},
        // KeqingOpulent
        {{"4.3", "KeqingOpulent", "ib"}, "7c6fc8c3"},
        // Kirara
        {{"4.3", "Kirara", "ib"}, "f6e9af7d"},
        // Klee
        {{"4.3", "Klee", "ib"}, "073c71f5"},
        // KleeBlossomingStarlight
        {{"4.3", "KleeBlossomingStarlight", "ib"}, "4cf8240a"},
        // Lisa
        {{"4.3", "Lisa", "ib"}, "518a6840"},
        // LisaStudent
        {{"4.3", "LisaStudent", "ib"}, "f30eece6"},
        // Mona
        {{"4.3", "Mona", "ib"}, "d75308d8"},
        // MonaCN
        {{"4.3", "MonaCN", "ib"}, "d5ad8084"},
        // Nilou
        {{"4.3", "Nilou", "ib"}, "1e8a5e3c"},
        // Ningguang
        {{"4.3", "Ningguang", "ib"}, "abdc3768"},
        // NingguangOrchid
        {{"4.3", "NingguangOrchid", "ib"}, "c904f198"},
        // Raiden
        {{"4.3", "Raiden", "ib"}, "7a583c12"},
        // Rosaria
        {{"4.3", "Rosaria", "ib"}, "65ccd309"},
        // RosariaCN
        {{"4.3", "RosariaCN", "ib"}, "bdca273e"},
        // Shenhe
        {{"4.3", "Shenhe", "ib"}, "33a92492"},
        // Xingqiu
        {{"4.3", "Xingqiu", "ib"}, "82c97b1c"},
        // Xiangling
        {{"4.3", "Xiangling", "ib"}, "6bb79582"},

        // ===== version 4.4 =====
        // Amber
        {{"4.4", "Amber", "position_vb"}, "a2ea4b2d"},
        {{"4.4", "Amber", "blend_vb"}, "36d20a67"},
        {{"4.4", "Amber", "texcoord_vb"}, "81b777ca"},
        {{"4.4", "Amber", "ib"}, "b03c7e30"},
        // AmberCN
        {{"4.4", "AmberCN", "position_vb"}, "557b2eff"},
        // Diluc
        {{"4.4", "Diluc", "draw_vb"}, "5b0cb984"},
        {{"4.4", "Diluc", "position_vb"}, "71625c4d"},
        {{"4.4", "Diluc", "blend_vb"}, "afb527f6"},
        {{"4.4", "Diluc", "texcoord_vb"}, "6d0e22f0"},
        {{"4.4", "Diluc", "ib"}, "e16fa548"},
        // Fischl
        {{"4.4", "Fischl", "position_vb"}, "bf6aef4d"},
        // Mona
        {{"4.4", "Mona", "position_vb"}, "7a1dc890"},
        {{"4.4", "Mona", "blend_vb"}, "b043715a"},
        // MonaCN
        {{"4.4", "MonaCN", "position_vb"}, "515f3ce6"},
        // Ningguang
        {{"4.4", "Ningguang", "draw_vb"}, "4c2f9a0a"},
        {{"4.4", "Ningguang", "position_vb"}, "f9e1b52b"},
        {{"4.4", "Ningguang", "blend_vb"}, "735eaea4"},
        {{"4.4", "Ningguang", "texcoord_vb"}, "1f0ab400"},
        {{"4.4", "Ningguang", "ib"}, "ad75352c"},
        // ShenheFrostFlower
        {{"4.4", "ShenheFrostFlower", "draw_vb"}, "6102c3ef"},
        {{"4.4", "ShenheFrostFlower", "position_vb"}, "ee0980eb"},
        {{"4.4", "ShenheFrostFlower", "blend_vb"}, "263019b8"},
        {{"4.4", "ShenheFrostFlower", "texcoord_vb"}, "d36f368d"},
        {{"4.4", "ShenheFrostFlower", "ib"}, "83a9116d"},
        {{"4.4", "ShenheFrostFlower", "tex_head_normalmap"}, "4e5d638d"},
        {{"4.4", "ShenheFrostFlower", "tex_head_diffuse"}, "1ab2f510"},
        {{"4.4", "ShenheFrostFlower", "tex_head_lightmap"}, "b0e08915"},
        {{"4.4", "ShenheFrostFlower", "tex_head_shadowramp"}, "58d2635b"},
        {{"4.4", "ShenheFrostFlower", "tex_body_normalmap"}, "625d0bb4"},
        {{"4.4", "ShenheFrostFlower", "tex_body_diffuse"}, "51529edd"},
        {{"4.4", "ShenheFrostFlower", "tex_body_lightmap"}, "b0e08915"},
        {{"4.4", "ShenheFrostFlower", "tex_body_shadowramp"}, "58d2635b"},
        {{"4.4", "ShenheFrostFlower", "tex_dress_normalmap"}, "4e5d638d"},
        {{"4.4", "ShenheFrostFlower", "tex_dress_diffuse"}, "1ab2f510"},
        {{"4.4", "ShenheFrostFlower", "tex_dress_lightmap"}, "7eb5b84e"},
        {{"4.4", "ShenheFrostFlower", "tex_dress_shadowramp"}, "000050-ps-t3"},
        {{"4.4", "ShenheFrostFlower", "tex_extra_normalmap"}, "625d0bb4"},
        {{"4.4", "ShenheFrostFlower", "tex_extra_diffuse"}, "51529edd"},
        {{"4.4", "ShenheFrostFlower", "tex_extra_lightmap"}, "7eb5b84e"},
        {{"4.4", "ShenheFrostFlower", "tex_extra_shadowramp"}, "000049-ps-t3"},
        // GanyuTwilight
        {{"4.4", "GanyuTwilight", "draw_vb"}, "1ad9c181"},
        {{"4.4", "GanyuTwilight", "position_vb"}, "9b3f356e"},
        {{"4.4", "GanyuTwilight", "blend_vb"}, "9a5c01d2"},
        {{"4.4", "GanyuTwilight", "texcoord_vb"}, "5ff2f1d1"},
        {{"4.4", "GanyuTwilight", "ib"}, "cb283c86"},
        {{"4.4", "GanyuTwilight", "tex_head_normalmap"}, "f8aa8a9d"},
        {{"4.4", "GanyuTwilight", "tex_head_diffuse"}, "ad1ed796"},
        {{"4.4", "GanyuTwilight", "tex_head_lightmap"}, "191ebe05"},
        {{"4.4", "GanyuTwilight", "tex_head_metalmap"}, "b0e08915"},
        {{"4.4", "GanyuTwilight", "tex_body_normalmap"}, "e304bdcf"},
        {{"4.4", "GanyuTwilight", "tex_body_diffuse"}, "13fa0b53"},
        {{"4.4", "GanyuTwilight", "tex_body_lightmap"}, "b0e08915"},
        {{"4.4", "GanyuTwilight", "tex_body_shadowramp"}, "58d2635b"},
        {{"4.4", "GanyuTwilight", "tex_dress_normalmap"}, "e304bdcf"},
        {{"4.4", "GanyuTwilight", "tex_dress_diffuse"}, "13fa0b53"},

        // WAS "b0e089    15" -- the same class of typo as Nilou's above, four spaces this time,
        // and likewise present in the pure-Python original (FixRaidenBoss6.py line 5122).
        //
        // The value looks wrong even repaired, because b0e08915 is the metalmap hash half this table
        // shares. It is not ours to argue with: GI-Model-Importer-Assets/PlayerCharacterData/
        // GanyuTwilight's hash.json really does list LightMap = b0e08915 for BOTH her body and her
        // dress, and her tex_body_lightmap four lines up already carries it. This is precisely the
        // "follow the assets repo even where it is known to be wrong" case from the header -- the
        // typo is ours to fix, the oddity is not.
        {{"4.4", "GanyuTwilight", "tex_dress_lightmap"}, "b0e08915"},
        {{"4.4", "GanyuTwilight", "tex_dress_shadowramp"}, "58d2635b"},
        // Kirara
        {{"4.4", "Kirara", "position_vb"}, "b57d7fe2"},
        // XingqiuBamboo
        {{"4.4", "XingqiuBamboo", "draw_vb"}, "3944dfbd"},
        {{"4.4", "XingqiuBamboo", "position_vb"}, "cc158a1e"},
        {{"4.4", "XingqiuBamboo", "blend_vb"}, "07c7c5b6"},
        {{"4.4", "XingqiuBamboo", "texcoord_vb"}, "41426386"},
        {{"4.4", "XingqiuBamboo", "ib"}, "76df4025"},
        {{"4.4", "XingqiuBamboo", "tex_head_diffuse"}, "520d5504"},
        {{"4.4", "XingqiuBamboo", "tex_head_lightmap"}, "045244a0"},
        {{"4.4", "XingqiuBamboo", "tex_head_metalmap"}, "b0e08915"},
        {{"4.4", "XingqiuBamboo", "tex_head_shadowramp"}, "58d2635b"},
        {{"4.4", "XingqiuBamboo", "tex_body_diffuse"}, "fe820a09"},
        {{"4.4", "XingqiuBamboo", "tex_body_lightmap"}, "65bb84d8"},
        {{"4.4", "XingqiuBamboo", "tex_body_metalmap"}, "b0e08915"},
        {{"4.4", "XingqiuBamboo", "tex_body_shadowramp"}, "58d2635b"},
        {{"4.4", "XingqiuBamboo", "tex_dress_diffuse"}, "fe820a09"},
        {{"4.4", "XingqiuBamboo", "tex_dress_lightmap"}, "65bb84d8"},
        {{"4.4", "XingqiuBamboo", "tex_dress_metalmap"}, "b0e08915"},
        {{"4.4", "XingqiuBamboo", "tex_dress_shadowramp"}, "58d2635b"},

        // ===== version 4.6 =====
        // Arlecchino
        {{"4.6", "Arlecchino", "draw_vb"}, "44e3487a"},
        {{"4.6", "Arlecchino", "position_vb"}, "6895f405"},
        {{"4.6", "Arlecchino", "blend_vb"}, "e211de60"},
        {{"4.6", "Arlecchino", "texcoord_vb"}, "8b17a419"},
        {{"4.6", "Arlecchino", "ib"}, "e811d2a1"},
        // ArlecchinoBoss
        {{"4.6", "ArlecchinoBoss", "draw_vb"}, "970e7336"},
        {{"4.6", "ArlecchinoBoss", "position_vb"}, "cf66bef6"},
        {{"4.6", "ArlecchinoBoss", "blend_vb"}, "5227c79e"},
        {{"4.6", "ArlecchinoBoss", "texcoord_vb"}, "a75e7052"},
        {{"4.6", "ArlecchinoBoss", "ib"}, "480f1267"},

        // ===== version 4.8 =====
        // NilouBreeze
        {{"4.8", "NilouBreeze", "draw_vb"}, "3f79fabb"},
        {{"4.8", "NilouBreeze", "position_vb"}, "7d53d78f"},
        {{"4.8", "NilouBreeze", "blend_vb"}, "49bede49"},
        {{"4.8", "NilouBreeze", "texcoord_vb"}, "b976b848"},
        {{"4.8", "NilouBreeze", "ib"}, "00439fbb"},
        {{"4.8", "NilouBreeze", "tex_head_diffuse"}, "2593dea6"},
        {{"4.8", "NilouBreeze", "tex_head_lightmap"}, "3f78afbf"},
        {{"4.8", "NilouBreeze", "tex_head_metalmap"}, "b0e08915"},
        {{"4.8", "NilouBreeze", "tex_head_shadowramp"}, "58d2635b"},
        {{"4.8", "NilouBreeze", "tex_body_diffuse"}, "9f7e392b"},
        {{"4.8", "NilouBreeze", "tex_body_lightmap"}, "e3e73b29"},
        {{"4.8", "NilouBreeze", "tex_body_metalmap"}, "b0e08915"},
        {{"4.8", "NilouBreeze", "tex_body_shadowramp"}, "58d2635b"},
        {{"4.8", "NilouBreeze", "tex_dress_diffuse"}, "9f7e392b"},
        {{"4.8", "NilouBreeze", "tex_dress_lightmap"}, "e3e73b29"},
        {{"4.8", "NilouBreeze", "tex_dress_metalmap"}, "b0e08915"},
        {{"4.8", "NilouBreeze", "tex_dress_shadowramp"}, "58d2635b"},

        // HER FACE DIFFUSE, and the one row in this table whose value is NOT evidenced (added
        // 2026-09-11). There is no GI-Model-Importer-Assets folder for NilouBreeze, the
        // pure-Python table has no row, and the NilouBreeze mod on hand has no face section to
        // read one off. 0957b10f is Nilou's own, on the pattern that seven of the eight base/skin
        // pairs carrying both rows share a face diffuse -- a hint, not a source, and
        // Keqing/KeqingOpulent (d8c9c399 vs c2b17f84) are the eighth.
        //
        // HOW MUCH THAT UNCERTAINTY COSTS IS ASYMMETRIC, and it was measured rather than
        // reasoned. Setting this row to "deadbeef" and running NilouBreeze -> Nilou emits
        //
        //     [TextureOverrideNilouBreezeFaceNilouRemapFix]
        //     hash = 0957b10f
        //
        // -- Nilou's real hash, not the nonsense. The source row is only a SEED: the invented
        // section is given the source's value so RegAssetRemap has something to replace, and what
        // reaches the .ini is always the target's. So in this direction the row only has to
        // EXIST, and without one there was nothing to seed, nothing to replace, and a face
        // section with a register and no hash that matched no draw call at all.
        //
        // The value itself only reaches output in the OTHER direction, Nilou -> NilouBreeze, where
        // it is the target. That direction is unconfirmed -- no NilouBreeze mod here to test it,
        // and no dump to check it against. If her face ever renders wrong that way round, this
        // row is the first thing to doubt.
        {{"4.8", "NilouBreeze", "tex_face_diffuse"}, "0957b10f"},
        // KiraraBoots
        {{"4.8", "KiraraBoots", "draw_vb"}, "4955fc99"},
        {{"4.8", "KiraraBoots", "position_vb"}, "f8013ba9"},
        {{"4.8", "KiraraBoots", "blend_vb"}, "53a2502b"},
        {{"4.8", "KiraraBoots", "texcoord_vb"}, "596e8fe0"},
        {{"4.8", "KiraraBoots", "ib"}, "846979e2"},
        {{"4.8", "KiraraBoots", "tex_head_normalmap"}, "c715bcf7"},
        {{"4.8", "KiraraBoots", "tex_head_diffuse"}, "16fbe9b0"},
        {{"4.8", "KiraraBoots", "tex_head_lightmap"}, "f74f093d"},
        {{"4.8", "KiraraBoots", "tex_head_metalmap"}, "b0e08915"},
        {{"4.8", "KiraraBoots", "tex_body_normalmap"}, "89a118ba"},
        {{"4.8", "KiraraBoots", "tex_body_diffuse"}, "e3a21e6f"},
        {{"4.8", "KiraraBoots", "tex_body_lightmap"}, "8ca27fd3"},
        {{"4.8", "KiraraBoots", "tex_body_metalmap"}, "b0e08915"},
        {{"4.8", "KiraraBoots", "tex_dress_diffuse"}, "e3a21e6f"},
        {{"4.8", "KiraraBoots", "tex_dress_lightmap"}, "8ca27fd3"},
        {{"4.8", "KiraraBoots", "tex_dress_shadowramp"}, "7eb5b84e"},
        {{"4.8", "KiraraBoots", "tex_dress_metalmap"}, "b0e08915"},

        // HER FACE DIFFUSE, which neither this table nor the pure-Python one it came from had
        // (added 2026-09-11). GI-Model-Importer-Assets has no KiraraBoots folder to confirm
        // against, so the evidence is a real mod instead: `KPM CAT KiraraBoots Bikini V1` binds
        //
        //     [TextureOverrideKiraraBootsFaceHeadNormalMap]
        //     hash = 6eb20522
        //
        // which is Kirara's own face diffuse. That is a mod author DECLARING the hash, not us
        // inferring it from the base character, which is the distinction that makes this row
        // allowed where NilouBreeze's is not (see the note by AyakaSpringBloom above).
        //
        // Source and target hold the same value, so this changes nothing for a mod that already
        // has a face section -- re-A/B'd both directions to confirm exactly that. What it fixes is
        // the OTHER path: a KiraraBoots mod with no face section at all gets one INVENTED to hang
        // the download off, and an invented section seeds the source's hash. With no row there was
        // nothing to seed, so the section matched no draw call and the downloaded face was never
        // sampled -- silently, which is how the same bug survived on Kirara until it was seen in
        // game. NilouBreeze still has that failure today, visibly: her generated
        // [TextureOverrideNilouBreezeFaceNilouRemapFix] carries a ps-t1 and no hash.
        {{"4.8", "KiraraBoots", "tex_face_diffuse"}, "6eb20522"},

        // ===== version 5.2 =====
        // Diluc
        {{"5.2", "Diluc", "tex_face_diffuse"}, "e698735e"},
        // Lisa
        {{"5.2", "Lisa", "tex_head_diffuse"}, "b8ed7d4b"},

        // ===== version 5.3 =====
        // CherryHuTao
        {{"5.3", "CherryHuTao", "draw_vb"}, "6715905e"},
        {{"5.3", "CherryHuTao", "position_vb"}, "a78db232"},
        {{"5.3", "CherryHuTao", "blend_vb"}, "6e718139"},
        {{"5.3", "CherryHuTao", "texcoord_vb"}, "4b14b10e"},
        {{"5.3", "CherryHuTao", "ib"}, "92fce51e"},
        {{"5.3", "CherryHuTao", "tex_head_normalmap"}, "efe5e3ed"},
        {{"5.3", "CherryHuTao", "tex_head_diffuse"}, "99a26018"},
        {{"5.3", "CherryHuTao", "tex_head_lightmap"}, "d6089bf8"},
        {{"5.3", "CherryHuTao", "tex_body_diffuse"}, "b932cd65"},
        {{"5.3", "CherryHuTao", "tex_body_lightmap"}, "dd90b43c"},
        {{"5.3", "CherryHuTao", "tex_dress_normalmap"}, "e66b5b37"},
        {{"5.3", "CherryHuTao", "tex_dress_diffuse"}, "b932cd65"},
        {{"5.3", "CherryHuTao", "tex_dress_lightmap"}, "dd90b43c"},
        {{"5.3", "CherryHuTao", "tex_extra_diffuse"}, "99a26018"},
        // XianglingCheer
        {{"5.3", "XianglingCheer", "draw_vb"}, "e71f5012"},
        {{"5.3", "XianglingCheer", "position_vb"}, "05a65c3f"},
        {{"5.3", "XianglingCheer", "blend_vb"}, "bd659168"},
        {{"5.3", "XianglingCheer", "texcoord_vb"}, "c679abfe"},
        {{"5.3", "XianglingCheer", "ib"}, "cc7a4851"},
        {{"5.3", "XianglingCheer", "tex_head_normalmap"}, "2725cfa6"},
        {{"5.3", "XianglingCheer", "tex_head_diffuse"}, "7866ddd9"},
        {{"5.3", "XianglingCheer", "tex_head_lightmap"}, "16a7176a"},
        {{"5.3", "XianglingCheer", "tex_body_normalmap"}, "25260201"},
        {{"5.3", "XianglingCheer", "tex_body_diffuse"}, "a1ef63e6"},
        {{"5.3", "XianglingCheer", "tex_body_lightmap"}, "17c172d2"},

        // ===== Yelan and YelanTranquil (2026-09-12) =====
        //
        // Grouped here rather than spliced into the version blocks above: the first character
        // added by hand since the mechanical generation, and the first whose target is a skin of
        // SEVERAL components. Yelan's own rows follow the assets repo's history of her hash.json
        // (post-3.4 model at 4.0, the 4.1 draw_vb fix, the 4.3 ib fix -- the same shape as
        // Raiden's); a mod may still carry the 4.0 draw_vb section, and the classifier resolves
        // the version it is asked at.
        //
        // YelanTranquil (5.7) is a Body, a Bang and an Eye, each with its own buffers and so its
        // own hashes, and each a fix TARGET of its own (ModTypeId::YelanTranquilBody etc.): the
        // rows are filed under the component's name. All three share the skin's face diffuse.
        // Read off the 5.7 frame analysis. The slots' texture hashes follow the Eye's rows.
        {{"4.0", "Yelan", "draw_vb"}, "589fed34"},
        {{"4.0", "Yelan", "position_vb"}, "c58c76f9"},
        {{"4.0", "Yelan", "blend_vb"}, "f6e01e3c"},
        {{"4.0", "Yelan", "texcoord_vb"}, "428b836c"},
        {{"4.0", "Yelan", "ib"}, "ba35247d"},
        {{"4.0", "Yelan", "tex_head_diffuse"}, "3f3fd885"},
        {{"4.0", "Yelan", "tex_head_lightmap"}, "2fe63083"},
        {{"4.0", "Yelan", "tex_body_diffuse"}, "df127976"},
        {{"4.0", "Yelan", "tex_body_lightmap"}, "0f384b65"},
        {{"4.0", "Yelan", "tex_dress_diffuse"}, "df127976"},
        {{"4.0", "Yelan", "tex_dress_lightmap"}, "0f384b65"},
        {{"4.0", "Yelan", "tex_extra_diffuse"}, "3f3fd885"},
        {{"4.0", "Yelan", "tex_extra_lightmap"}, "2fe63083"},
        {{"4.0", "Yelan", "tex_face_diffuse"}, "d3c0b54a"},
        {{"4.1", "Yelan", "draw_vb"}, "d17ac213"},
        {{"4.3", "Yelan", "ib"}, "82e14ea2"},

        {{"5.7", "YelanTranquilBody", "draw_vb"}, "3a7b10bb"},
        {{"5.7", "YelanTranquilBody", "position_vb"}, "02c325ef"},
        {{"5.7", "YelanTranquilBody", "blend_vb"}, "244a4b2f"},
        {{"5.7", "YelanTranquilBody", "texcoord_vb"}, "c772811d"},
        {{"5.7", "YelanTranquilBody", "ib"}, "611d6168"},
        {{"5.7", "YelanTranquilBody", "tex_face_diffuse"}, "e8ad6095"},
        {{"5.7", "YelanTranquilBang", "draw_vb"}, "11b90d23"},
        {{"5.7", "YelanTranquilBang", "position_vb"}, "c0dc5c2f"},
        {{"5.7", "YelanTranquilBang", "blend_vb"}, "5d532cca"},
        {{"5.7", "YelanTranquilBang", "texcoord_vb"}, "d5db917d"},
        {{"5.7", "YelanTranquilBang", "ib"}, "648d61dd"},
        {{"5.7", "YelanTranquilBang", "tex_face_diffuse"}, "e8ad6095"},
        {{"5.7", "YelanTranquilEye", "draw_vb"}, "61b441bd"},
        {{"5.7", "YelanTranquilEye", "position_vb"}, "6bc61bb3"},
        {{"5.7", "YelanTranquilEye", "blend_vb"}, "10056b37"},
        {{"5.7", "YelanTranquilEye", "texcoord_vb"}, "e23e5a53"},
        {{"5.7", "YelanTranquilEye", "ib"}, "54bc082e"},
        {{"5.7", "YelanTranquilEye", "tex_face_diffuse"}, "e8ad6095"},

        // THE SLOTS' OWN TEXTURES (2026-10-07), keyed tex_<slot>_<role> as CharlotteHurlock's are, for
        // a mod that recolours the skin by texture hash alone (`this = ...`). Off her hash.json (a copy
        // is Tools/Misc/YelanExperiments/YelanTranquil_hash.json) and confirmed against the 5.7 frame
        // dump. Slot C draws with slot B's textures, so it is filed under both.
        {{"5.7", "YelanTranquilBody", "tex_a_normalmap"}, "183ca818"},
        {{"5.7", "YelanTranquilBody", "tex_a_diffuse"}, "f5cc10b7"},
        {{"5.7", "YelanTranquilBody", "tex_a_lightmap"}, "fe0fd573"},
        {{"5.7", "YelanTranquilBody", "tex_b_normalmap"}, "67653907"},
        {{"5.7", "YelanTranquilBody", "tex_b_diffuse"}, "54c8e09c"},
        {{"5.7", "YelanTranquilBody", "tex_b_lightmap"}, "f0536867"},
        {{"5.7", "YelanTranquilBody", "tex_c_diffuse"}, "54c8e09c"},
        {{"5.7", "YelanTranquilBody", "tex_c_lightmap"}, "f0536867"},

        // ===== Bennett and BennettAdventure (2026-09-14) =====
        //
        // Bennett's rows follow the assets repo's history of his hash.json, the same shape as
        // Yelan's and Raiden's: the state before "THE GREAT 4.1 HASH FIX" is the 4.0 row, and each
        // later fix commit is a row of its own. Three of his five geometry hashes moved --
        // draw_vb at 4.1, ib at 4.3, position_vb at 4.4 -- while blend_vb, texcoord_vb, his object
        // indices and every texture hash are unchanged from the 2.8 dump to today's. A mod may
        // still carry any of the older sections, and the classifier resolves the version it is
        // asked at.
        {{"4.0", "Bennett", "draw_vb"}, "8b2a1582"},
        {{"4.0", "Bennett", "position_vb"}, "993d1661"},
        {{"4.0", "Bennett", "blend_vb"}, "d4acf3f7"},
        {{"4.0", "Bennett", "texcoord_vb"}, "acde80a4"},
        {{"4.0", "Bennett", "ib"}, "f51209fc"},
        {{"4.0", "Bennett", "tex_head_diffuse"}, "49d07d1f"},
        {{"4.0", "Bennett", "tex_head_lightmap"}, "7d266803"},
        {{"4.0", "Bennett", "tex_body_diffuse"}, "156dc5d5"},
        {{"4.0", "Bennett", "tex_body_lightmap"}, "ce3129ff"},
        {{"4.0", "Bennett", "tex_face_diffuse"}, "50f7dc9a"},
        {{"4.1", "Bennett", "draw_vb"}, "02cf3aa5"},
        {{"4.3", "Bennett", "ib"}, "cdc66323"},
        {{"4.4", "Bennett", "position_vb"}, "6cff51b4"},

        // BennettAdventure (5.7) is a Body (draw slots A and B), a Bang and an Eye, each with its
        // own buffers and so its own hashes, and each a fix TARGET of its own
        // (ModTypeId::BennettAdventureBody etc.): the rows are filed under the component's name,
        // exactly as YelanTranquil's are. All three share the skin's face diffuse.
        //
        // Read off the skin's own dump. Its slots' texture hashes follow the Eye's rows, keyed by
        // slot as YelanTranquil's are.
        {{"5.7", "BennettAdventureBody", "draw_vb"}, "bc87167b"},
        {{"5.7", "BennettAdventureBody", "position_vb"}, "14efbc45"},
        {{"5.7", "BennettAdventureBody", "blend_vb"}, "09b92379"},
        {{"5.7", "BennettAdventureBody", "texcoord_vb"}, "51dd19aa"},
        {{"5.7", "BennettAdventureBody", "ib"}, "022a9ccd"},
        {{"5.7", "BennettAdventureBody", "tex_face_diffuse"}, "2b1b2edf"},
        {{"5.7", "BennettAdventureBang", "draw_vb"}, "2f953b46"},
        {{"5.7", "BennettAdventureBang", "position_vb"}, "a8a0adb9"},
        {{"5.7", "BennettAdventureBang", "blend_vb"}, "d2bb6147"},
        {{"5.7", "BennettAdventureBang", "texcoord_vb"}, "5a79eaa8"},
        {{"5.7", "BennettAdventureBang", "ib"}, "43ad99d1"},
        {{"5.7", "BennettAdventureBang", "tex_face_diffuse"}, "2b1b2edf"},
        {{"5.7", "BennettAdventureEye", "draw_vb"}, "feb0e532"},
        {{"5.7", "BennettAdventureEye", "position_vb"}, "f5dd3d9e"},
        {{"5.7", "BennettAdventureEye", "blend_vb"}, "89827a3f"},
        {{"5.7", "BennettAdventureEye", "texcoord_vb"}, "941adcbf"},
        {{"5.7", "BennettAdventureEye", "ib"}, "91b4d5dd"},
        {{"5.7", "BennettAdventureEye", "tex_face_diffuse"}, "2b1b2edf"},

        // THE SLOTS' OWN TEXTURES (2026-10-07), for a recolour by texture hash -- see YelanTranquil's.
        // No asset repo has the skin, so these are read off FrameAnalysis-BennettAdventure-2026-09-14
        // through giDrawTable.py: its character pass (ps 6546504e) binds light map / normal map /
        // diffuse at ps-t0/1/2, exactly YelanTranquil's layout on the same shader, and its first pass
        // (ps e39077b7) binds the same diffuse and light map at ps-t0/1.
        {{"5.7", "BennettAdventureBody", "tex_a_normalmap"}, "c3e39ad5"},
        {{"5.7", "BennettAdventureBody", "tex_a_diffuse"}, "bfa7fe04"},
        {{"5.7", "BennettAdventureBody", "tex_a_lightmap"}, "04cd73c6"},
        {{"5.7", "BennettAdventureBody", "tex_b_normalmap"}, "c2ea1b8a"},
        {{"5.7", "BennettAdventureBody", "tex_b_diffuse"}, "87a8783e"},
        {{"5.7", "BennettAdventureBody", "tex_b_lightmap"}, "4e3500ad"},

        // ===== Citlali and CitlaliWhisperofStars (2026-09-21) =====
        //
        // Citlali (5.3) is one mesh, Head + Body. Her hash.json has not changed since it was added
        // ("ADD Citlali 5.3"; the only later commit renames files), and a 6.7 frame dump binds every
        // one of these unchanged, so all of them are the 5.3 row. Her NatlanFx head diffuse
        // (601a55c8, the Nightsoul effect) has no tex_<object>_<kind> slot here and is not filed.
        {{"5.3", "Citlali", "draw_vb"}, "eec92f64"},
        {{"5.3", "Citlali", "position_vb"}, "362dc30c"},
        {{"5.3", "Citlali", "blend_vb"}, "3e939d2e"},
        {{"5.3", "Citlali", "texcoord_vb"}, "3421fed9"},
        {{"5.3", "Citlali", "ib"}, "f81f893c"},
        {{"5.3", "Citlali", "tex_head_normalmap"}, "d63936b6"},
        {{"5.3", "Citlali", "tex_head_diffuse"}, "96902217"},
        {{"5.3", "Citlali", "tex_head_lightmap"}, "b5c167bf"},
        {{"5.3", "Citlali", "tex_body_normalmap"}, "6982aefe"},
        {{"5.3", "Citlali", "tex_body_diffuse"}, "88febfce"},
        {{"5.3", "Citlali", "tex_body_lightmap"}, "fee43ce6"},
        {{"5.3", "Citlali", "tex_face_diffuse"}, "9fb78572"},

        // CitlaliWhisperofStars (6.7) draws a Body (slots A-D), a Bangs and an Eyes, each skinned and
        // with its own buffers, filed under the component's name as BennettAdventure's are. All three
        // share the skin's face diffuse. Read off the skin's asset dump and confirmed against a 6.7
        // frame dump.
        //
        // Deliberately NOT here: the skin's Face / Mouth / Eyebrows meshes (ib 31a94d8f / 375658e4 /
        // 4f74de14). They are unskinned, and the frame dumps show base Citlali drawing the very same
        // meshes by the very same hashes -- filing them under either name would make one hash
        // identify two characters, which the classifier's uniqueness invariant forbids.
        {{"6.7", "CitlaliWhisperofStarsBody", "draw_vb"}, "2da4e7cf"},
        {{"6.7", "CitlaliWhisperofStarsBody", "position_vb"}, "43a45ed1"},
        {{"6.7", "CitlaliWhisperofStarsBody", "blend_vb"}, "209b5952"},
        {{"6.7", "CitlaliWhisperofStarsBody", "texcoord_vb"}, "0e50caed"},
        {{"6.7", "CitlaliWhisperofStarsBody", "ib"}, "f117984b"},
        {{"6.7", "CitlaliWhisperofStarsBody", "tex_face_diffuse"}, "5783625d"},
        {{"6.7", "CitlaliWhisperofStarsBangs", "draw_vb"}, "59d2fb7c"},
        {{"6.7", "CitlaliWhisperofStarsBangs", "position_vb"}, "902a9ef2"},
        {{"6.7", "CitlaliWhisperofStarsBangs", "blend_vb"}, "5cebe332"},
        {{"6.7", "CitlaliWhisperofStarsBangs", "texcoord_vb"}, "502e7a13"},
        {{"6.7", "CitlaliWhisperofStarsBangs", "ib"}, "d44b2c85"},
        {{"6.7", "CitlaliWhisperofStarsBangs", "tex_face_diffuse"}, "5783625d"},
        {{"6.7", "CitlaliWhisperofStarsEyes", "draw_vb"}, "4e827f53"},
        {{"6.7", "CitlaliWhisperofStarsEyes", "position_vb"}, "b95d494c"},
        {{"6.7", "CitlaliWhisperofStarsEyes", "blend_vb"}, "89585621"},
        {{"6.7", "CitlaliWhisperofStarsEyes", "texcoord_vb"}, "b8b31d33"},
        {{"6.7", "CitlaliWhisperofStarsEyes", "ib"}, "f4cca9ef"},
        {{"6.7", "CitlaliWhisperofStarsEyes", "tex_face_diffuse"}, "5783625d"},

        // THE SLOTS' OWN TEXTURES (2026-10-07), for a recolour by texture hash -- see YelanTranquil's.
        // Read off the skin's 6.7 frame dump (FrameAnalysis-CitlaliWhisperofWinds-2026-09-21, which
        // draws ib f117984b) through giDrawTable.py, every value seen in two passes of different
        // register layouts. Slot C draws with slot B's textures and slot D with slot A's diffuse and
        // light map, so each is filed under both slots.
        {{"6.7", "CitlaliWhisperofStarsBody", "tex_a_normalmap"}, "8f0a3b77"},
        {{"6.7", "CitlaliWhisperofStarsBody", "tex_a_diffuse"}, "f485d1ea"},
        {{"6.7", "CitlaliWhisperofStarsBody", "tex_a_lightmap"}, "ee37b5cf"},
        {{"6.7", "CitlaliWhisperofStarsBody", "tex_b_normalmap"}, "1ac70a05"},
        {{"6.7", "CitlaliWhisperofStarsBody", "tex_b_diffuse"}, "15d6b4ea"},
        {{"6.7", "CitlaliWhisperofStarsBody", "tex_b_lightmap"}, "47e5fb56"},
        {{"6.7", "CitlaliWhisperofStarsBody", "tex_c_normalmap"}, "1ac70a05"},
        {{"6.7", "CitlaliWhisperofStarsBody", "tex_c_diffuse"}, "15d6b4ea"},
        {{"6.7", "CitlaliWhisperofStarsBody", "tex_c_lightmap"}, "47e5fb56"},
        {{"6.7", "CitlaliWhisperofStarsBody", "tex_d_diffuse"}, "f485d1ea"},
        {{"6.7", "CitlaliWhisperofStarsBody", "tex_d_lightmap"}, "ee37b5cf"},

        // ===== Charlotte and CharlotteHurlock (2026-09-23) =====
        //
        // Charlotte's rows follow the assets repo's history of her hash.json, the Bennett way: the state
        // before "THE GREAT 4.1 HASH FIX" is the 4.0 row ("adding charlotte", 2023-05-25), and each later
        // commit that moved a value is a row of its own -- draw_vb at 4.1, ib at "GREAT 4.3 Hash fix",
        // and two textures at "Characters re-dump" (2024-12-14, filed at 5.2, the version live that day),
        // whose .dds files changed bytes with them. Position, blend and texcoord, the object indices and
        // the other textures have not moved since the first dump.
        //
        // The face diffuse 58d9859b is filed at 4.0 although the first dump labelled it a NormalMap: it is
        // Kirara's case (see her rows above) -- a label the re-dump corrected, not a texture that changed.
        // Her MetalMap b0e08915 is the shared asset every character lists and is not filed.
        {{"4.0", "Charlotte", "draw_vb"}, "c11fcbde"},
        {{"4.0", "Charlotte", "position_vb"}, "c5a6d98e"},
        {{"4.0", "Charlotte", "blend_vb"}, "c195ab20"},
        {{"4.0", "Charlotte", "texcoord_vb"}, "54841c9b"},
        {{"4.0", "Charlotte", "ib"}, "c7812015"},
        {{"4.0", "Charlotte", "tex_head_normalmap"}, "263df356"},
        {{"4.0", "Charlotte", "tex_head_diffuse"}, "5579adce"},
        {{"4.0", "Charlotte", "tex_head_lightmap"}, "2da0b1d3"},
        {{"4.0", "Charlotte", "tex_body_normalmap"}, "32554d73"},
        {{"4.0", "Charlotte", "tex_body_diffuse"}, "9c1dcc05"},
        {{"4.0", "Charlotte", "tex_body_lightmap"}, "48fb8348"},
        {{"4.0", "Charlotte", "tex_face_diffuse"}, "58d9859b"},
        {{"4.1", "Charlotte", "draw_vb"}, "48fae4f9"},
        {{"4.3", "Charlotte", "ib"}, "ff554aca"},
        {{"5.2", "Charlotte", "tex_head_lightmap"}, "bb72c96f"},
        {{"5.2", "Charlotte", "tex_body_diffuse"}, "69b8ca31"},

        // CharlotteHurlock (6.7) draws a Body (slots A-E), a Bangs, an Eyes and a Camera, each skinned and
        // with its own buffers, filed under the component's name as CitlaliWhisperofStars's are. Read off
        // the skin's own asset dump (hash.json). Her face diffuse is Charlotte's own 58d9859b: the face is
        // drawn from the same texture on both, and tex_face_diffuse is not an identifying hash type, so
        // filing it under both names is what every CN skin sharing its base's face already does.
        //
        // ONE value here is not unique: the Eyes draw_vb 61b441bd is also YelanTranquilEye's (and, in the
        // assets repo, Jahoda's eyes'). It is filed anyway, as YelanTranquil's was, because the forward
        // fix rewrites Charlotte's VertexLimitRaise onto each target component's draw_vb and the Eyes one
        // would otherwise come out as HashNotFound. Every other hash of either skin still identifies it.
        {{"6.7", "CharlotteHurlockBody", "draw_vb"}, "f45bbdaf"},
        {{"6.7", "CharlotteHurlockBody", "position_vb"}, "e35ce2c4"},
        {{"6.7", "CharlotteHurlockBody", "blend_vb"}, "d3a63a25"},
        {{"6.7", "CharlotteHurlockBody", "texcoord_vb"}, "637e74a3"},
        {{"6.7", "CharlotteHurlockBody", "ib"}, "5d42c20a"},
        {{"6.7", "CharlotteHurlockBody", "tex_face_diffuse"}, "58d9859b"},

        // THE SLOTS' OWN TEXTURES, off the asset's hash.json (2026-09-24), keyed
        // tex_<slot>_<role>. Here for a mod that recolours the skin by texture hash alone (`this = ...`),
        // which the classifier also knows the skin by (a texture hash one character alone claims
        // identifies it, see GlobalIniClassifiers) -- see
        // GIMIClassicParser::Table, whose parser binds such an override in place of the
        // download for that slot.
        {{"6.7", "CharlotteHurlockBody", "tex_a_diffuse"}, "ef84e3a2"},
        {{"6.7", "CharlotteHurlockBody", "tex_a_lightmap"}, "568b4633"},
        {{"6.7", "CharlotteHurlockBody", "tex_a_normalmap"}, "7f17929f"},
        {{"6.7", "CharlotteHurlockBody", "tex_b_diffuse"}, "de63ec65"},
        {{"6.7", "CharlotteHurlockBody", "tex_b_lightmap"}, "fe270fd4"},
        {{"6.7", "CharlotteHurlockBody", "tex_b_normalmap"}, "b7fb158e"},
        {{"6.7", "CharlotteHurlockBangs", "draw_vb"}, "270e0ffd"},
        {{"6.7", "CharlotteHurlockBangs", "position_vb"}, "53d723bf"},
        {{"6.7", "CharlotteHurlockBangs", "blend_vb"}, "88e539c7"},
        {{"6.7", "CharlotteHurlockBangs", "texcoord_vb"}, "78468110"},
        {{"6.7", "CharlotteHurlockBangs", "ib"}, "60af405e"},
        {{"6.7", "CharlotteHurlockBangs", "tex_face_diffuse"}, "58d9859b"},
        {{"6.7", "CharlotteHurlockEyes", "draw_vb"}, "61b441bd"},
        {{"6.7", "CharlotteHurlockEyes", "position_vb"}, "c813722b"},
        {{"6.7", "CharlotteHurlockEyes", "blend_vb"}, "bd6d3bcd"},
        {{"6.7", "CharlotteHurlockEyes", "texcoord_vb"}, "c37b323a"},
        {{"6.7", "CharlotteHurlockEyes", "ib"}, "a64cdb3d"},
        {{"6.7", "CharlotteHurlockEyes", "tex_face_diffuse"}, "58d9859b"},
        {{"6.7", "CharlotteHurlockCamera", "draw_vb"}, "127d2fe8"},
        {{"6.7", "CharlotteHurlockCamera", "position_vb"}, "1ec056e4"},
        {{"6.7", "CharlotteHurlockCamera", "blend_vb"}, "c1923b49"},
        {{"6.7", "CharlotteHurlockCamera", "texcoord_vb"}, "18514e5e"},
        {{"6.7", "CharlotteHurlockCamera", "ib"}, "f7f00837"},
        {{"6.7", "CharlotteHurlockCamera", "tex_face_diffuse"}, "58d9859b"},

        // ===== Neuvillette and NeuvilletteMelusent (2026-09-24) =====
        //
        // Neuvillette's rows follow the assets repo's history of his hash.json, the Charlotte way: the
        // first dump ("Neuvillette added", 2023-09-27) is the 4.0 row, and the ib moved at "GREAT 4.3 Hash
        // fix". Nothing else has moved since, and a 6.x frame dump of his base outfit
        // (FrameAnalysis-Neuvillette-2026-09-24-205101) draws every one of these hashes today.
        // His head draws on the PLAIN shader (no normal map); his body reads one. The MetalMap /
        // ShadowRamp hashes the early dumps list are shared assets and are not filed.
        {{"4.0", "Neuvillette", "draw_vb"}, "550c9ae1"},
        {{"4.0", "Neuvillette", "position_vb"}, "cad3a022"},
        {{"4.0", "Neuvillette", "blend_vb"}, "f060f732"},
        {{"4.0", "Neuvillette", "texcoord_vb"}, "ea5c17ee"},
        {{"4.0", "Neuvillette", "ib"}, "c8818002"},
        {{"4.0", "Neuvillette", "tex_head_diffuse"}, "359d45a8"},
        {{"4.0", "Neuvillette", "tex_head_lightmap"}, "88a634b5"},
        {{"4.0", "Neuvillette", "tex_body_normalmap"}, "29bdadcf"},
        {{"4.0", "Neuvillette", "tex_body_diffuse"}, "48c325bb"},
        {{"4.0", "Neuvillette", "tex_body_lightmap"}, "da40b605"},
        {{"4.0", "Neuvillette", "tex_dress_diffuse"}, "48c325bb"},
        {{"4.0", "Neuvillette", "tex_dress_lightmap"}, "da40b605"},
        {{"4.0", "Neuvillette", "tex_face_diffuse"}, "81e80510"},
        {{"4.3", "Neuvillette", "ib"}, "f055eadd"},

        // His SIDE MESHES -- his own unskinned draws that are no mod object -- for a mod that hides one by
        // hash (Neuvillette9's mask: `ib = null` on each). See GIMIClassicFixer::Table::sideMeshes. Read
        // off FrameAnalysis-Neuvillette-2026-09-24-205101: the face (6996 indices), the head-upper (3648)
        // and the eyebrows, which the skin draws under the SAME hash (f151ddf7) and so are not filed.
        {{"4.0", "Neuvillette", "ib_face"}, "24f8b383"},
        {{"4.0", "Neuvillette", "ib_headupper"}, "8559c8e2"},

        // NeuvilletteMelusent (6.3, "Melusent Gift") draws an UNNAMED main mesh (Head / Body / Dress on one
        // index buffer -- filed under NeuvilletteMelusentMain), a Coat, a Bang and an Eye, each skinned and
        // with its own buffers. No asset repo has it: every value here was read off a frame dump of the
        // skin's shop preview (FrameAnalysis-NeuvilletteMelusent-2026-09-24-204316, through giDrawTable.py)
        // and matches the one real mod of it (NeuvilletteMelusent1). The main mesh's slot textures are
        // filed as tex_<slot>_<role> for a texture-only recolour (see CharlotteHurlockBody's); its Dress,
        // the Coat, the Bang and the Eye draw with the Head's or the Body's, and file none of their own.
        // The face diffuse 6dab6f0e is the skin's own (Neuvillette's is 81e80510), drawn on the unskinned
        // face meshes both characters share; like Charlotte's it is filed under every component.
        {{"6.3", "NeuvilletteMelusentMain", "draw_vb"}, "ffa97f00"},
        {{"6.3", "NeuvilletteMelusentMain", "position_vb"}, "102faf04"},
        {{"6.3", "NeuvilletteMelusentMain", "blend_vb"}, "9382866e"},
        {{"6.3", "NeuvilletteMelusentMain", "texcoord_vb"}, "9a8d48d3"},
        {{"6.3", "NeuvilletteMelusentMain", "ib"}, "e6c3cde1"},
        {{"6.3", "NeuvilletteMelusentMain", "tex_head_diffuse"}, "f9635e58"},
        {{"6.3", "NeuvilletteMelusentMain", "tex_head_lightmap"}, "1a459a0b"},
        {{"6.3", "NeuvilletteMelusentMain", "tex_head_normalmap"}, "77b4f04a"},
        {{"6.3", "NeuvilletteMelusentMain", "tex_body_diffuse"}, "aa75c82e"},
        {{"6.3", "NeuvilletteMelusentMain", "tex_body_lightmap"}, "41c1c725"},
        {{"6.3", "NeuvilletteMelusentMain", "tex_body_normalmap"}, "a8c0d859"},
        {{"6.3", "NeuvilletteMelusentMain", "tex_face_diffuse"}, "6dab6f0e"},
        {{"6.3", "NeuvilletteMelusentCoat", "draw_vb"}, "2d6bc773"},
        {{"6.3", "NeuvilletteMelusentCoat", "position_vb"}, "f9220539"},
        {{"6.3", "NeuvilletteMelusentCoat", "blend_vb"}, "d20c0406"},
        {{"6.3", "NeuvilletteMelusentCoat", "texcoord_vb"}, "a94b7f74"},
        {{"6.3", "NeuvilletteMelusentCoat", "ib"}, "5084b153"},
        {{"6.3", "NeuvilletteMelusentCoat", "tex_face_diffuse"}, "6dab6f0e"},
        {{"6.3", "NeuvilletteMelusentBang", "draw_vb"}, "d6f09ecc"},
        {{"6.3", "NeuvilletteMelusentBang", "position_vb"}, "48ebf5d3"},
        {{"6.3", "NeuvilletteMelusentBang", "blend_vb"}, "2341c41c"},
        {{"6.3", "NeuvilletteMelusentBang", "texcoord_vb"}, "7e91f197"},
        {{"6.3", "NeuvilletteMelusentBang", "ib"}, "d39a7138"},
        {{"6.3", "NeuvilletteMelusentBang", "tex_face_diffuse"}, "6dab6f0e"},
        {{"6.3", "NeuvilletteMelusentEye", "draw_vb"}, "fbf6a372"},
        {{"6.3", "NeuvilletteMelusentEye", "position_vb"}, "c2b92f2e"},
        {{"6.3", "NeuvilletteMelusentEye", "blend_vb"}, "bd570b78"},
        {{"6.3", "NeuvilletteMelusentEye", "texcoord_vb"}, "b48884e6"},
        {{"6.3", "NeuvilletteMelusentEye", "ib"}, "9181b82c"},
        {{"6.3", "NeuvilletteMelusentEye", "tex_face_diffuse"}, "6dab6f0e"},

        // The skin's own side meshes, filed under the skin as a whole (no component draws them) -- see
        // Neuvillette's above. Drawn with his face's shaders beside the shared eyebrows in the skin's dump:
        // the face at the same 6996 indices, the head-upper at 3714.
        {{"6.3", "NeuvilletteMelusent", "ib_face"}, "97cd1620"},
        {{"6.3", "NeuvilletteMelusent", "ib_headupper"}, "81780578"},

        // ===== Yaoyao and YaoyaoBamboo (2026-09-27) =====
        //
        // Yaoyao's rows follow the assets repo's history of her hash.json, the Neuvillette way: the first dumps
        // (2023-04 / -09) are the 4.0 row, the draw_vb moved at "THE GREAT 4.1 HASH FIX" and the ib at "GREAT 4.3
        // Hash fix". Nothing has moved since, and a frame dump of her base outfit in the shop preview
        // (FrameAnalysis-Yaoyao-2026-09-27-093623) draws every one of these hashes today. Her head AND body draw on
        // the PLAIN shader (no normal map): the '0fa35364' the repo's 5.4 hash.json lists as her NormalMap is a
        // global texture bound at ps-t6 on every draw of that dump, the face's included, and is not filed; nor are
        // the older 43b608b3 / 51c301d3 it replaced, which no draw of today's client binds.
        {{"4.0", "Yaoyao", "draw_vb"}, "cf68b0bd"},
        {{"4.0", "Yaoyao", "position_vb"}, "293449d6"},
        {{"4.0", "Yaoyao", "blend_vb"}, "139a19fb"},
        {{"4.0", "Yaoyao", "texcoord_vb"}, "bea7a2f7"},
        {{"4.0", "Yaoyao", "ib"}, "54c0b1e8"},
        {{"4.0", "Yaoyao", "tex_head_diffuse"}, "b3e065c5"},
        {{"4.0", "Yaoyao", "tex_head_lightmap"}, "bebfcd2b"},
        {{"4.0", "Yaoyao", "tex_body_diffuse"}, "78671236"},
        {{"4.0", "Yaoyao", "tex_body_lightmap"}, "f7e1436e"},
        {{"4.0", "Yaoyao", "tex_face_diffuse"}, "c70ae897"},
        {{"4.1", "Yaoyao", "draw_vb"}, "468d9f9a"},
        {{"4.3", "Yaoyao", "ib"}, "6c14db37"},

        // YaoyaoBamboo (6.3, "Rainlit Bamboo Reverie") draws an UNNAMED main mesh (Head / Body on one index
        // buffer -- filed under YaoyaoBambooMain), a Bang and an Eye, each skinned and with its own buffers. No
        // asset repo has it: every value here was read off a frame dump of the skin's shop preview
        // (FrameAnalysis-YaoyaoBamboo-2026-09-27-093332, through giDrawTable.py) and matches the one real mod of it
        // (YaoyaoBamboo1). Unlike Yaoyao, both of the main mesh's objects draw on the NORMAL-MAP shader (light map,
        // normal map, diffuse at ps-t0..2). Its slot textures are filed as tex_<slot>_<role> for a texture-only
        // recolour (see CharlotteHurlockBody's); the Bang and the Eye draw with the Head's and file none of their
        // own. The face diffuse is c70ae897 -- the SAME texture as Yaoyao's, on the unskinned face meshes both
        // characters draw under the same hashes -- and is filed under every component, as Charlotte's is.
        {{"6.3", "YaoyaoBambooMain", "draw_vb"}, "dae33700"},
        {{"6.3", "YaoyaoBambooMain", "position_vb"}, "726158c2"},
        {{"6.3", "YaoyaoBambooMain", "blend_vb"}, "48a21bd5"},
        {{"6.3", "YaoyaoBambooMain", "texcoord_vb"}, "e7be5a21"},
        {{"6.3", "YaoyaoBambooMain", "ib"}, "50fa0372"},
        {{"6.3", "YaoyaoBambooMain", "tex_head_diffuse"}, "3133e7a5"},
        {{"6.3", "YaoyaoBambooMain", "tex_head_lightmap"}, "1ce0145e"},
        {{"6.3", "YaoyaoBambooMain", "tex_head_normalmap"}, "e4065fe9"},
        {{"6.3", "YaoyaoBambooMain", "tex_body_diffuse"}, "3b95c36c"},
        {{"6.3", "YaoyaoBambooMain", "tex_body_lightmap"}, "44143cb3"},
        {{"6.3", "YaoyaoBambooMain", "tex_body_normalmap"}, "d9c1bb0b"},
        {{"6.3", "YaoyaoBambooMain", "tex_face_diffuse"}, "c70ae897"},
        {{"6.3", "YaoyaoBambooBang", "draw_vb"}, "ddca7979"},
        {{"6.3", "YaoyaoBambooBang", "position_vb"}, "e40297a2"},
        {{"6.3", "YaoyaoBambooBang", "blend_vb"}, "3c2375f6"},
        {{"6.3", "YaoyaoBambooBang", "texcoord_vb"}, "481b3117"},
        {{"6.3", "YaoyaoBambooBang", "ib"}, "a7e1ee80"},
        {{"6.3", "YaoyaoBambooBang", "tex_face_diffuse"}, "c70ae897"},
        {{"6.3", "YaoyaoBambooEye", "draw_vb"}, "4c215c73"},
        {{"6.3", "YaoyaoBambooEye", "position_vb"}, "5842068b"},
        {{"6.3", "YaoyaoBambooEye", "blend_vb"}, "a3127362"},
        {{"6.3", "YaoyaoBambooEye", "texcoord_vb"}, "2eddb6c7"},
        {{"6.3", "YaoyaoBambooEye", "ib"}, "34e4bace"},
        {{"6.3", "YaoyaoBambooEye", "tex_face_diffuse"}, "c70ae897"},

        // ===== Lumine and LumineHeaven (2026-09-29) =====
        //
        // Lumine's rows follow the assets repo's history of TravelerGirl's hash.json, the Yaoyao way: the first dump
        // (2022-07) is the 4.0 row, the draw_vb moved at "THE GREAT 4.1 HASH FIX" and the ib at "GREAT 4.3 Hash fix". A
        // frame dump of her default outfit in the overworld (FrameAnalysis-Lumine-2026-09-29-185919) draws every
        // geometry hash here today, but ONE texture has moved since the repo's last dump (2024-12): the body / dress
        // light map it binds is d298f0bc, not 015fadf5 -- the same image with its ALPHA bands redrawn on ~7% of the
        // pixels. When it moved is not recorded anywhere this checkout can see, so it is filed at 6.3, the earliest
        // version the dump vouches for (the skin exists). Her head and body draw on the PLAIN shader; the MetalMap /
        // ShadowRamp hashes her hash.json lists are shared assets and are not filed. Her Dress draws with the Body's
        // textures.
        {{"4.0", "Lumine", "draw_vb"}, "0d8adebb"},
        {{"4.0", "Lumine", "position_vb"}, "8239be13"},
        {{"4.0", "Lumine", "blend_vb"}, "8772fa81"},
        {{"4.0", "Lumine", "texcoord_vb"}, "8d2c7c7c"},
        {{"4.0", "Lumine", "ib"}, "dfb54407"},
        {{"4.0", "Lumine", "tex_head_diffuse"}, "dae4b580"},
        {{"4.0", "Lumine", "tex_head_lightmap"}, "390f357b"},
        {{"4.0", "Lumine", "tex_body_diffuse"}, "c4c881a9"},
        {{"4.0", "Lumine", "tex_body_lightmap"}, "015fadf5"},
        {{"4.0", "Lumine", "tex_dress_diffuse"}, "c4c881a9"},
        {{"4.0", "Lumine", "tex_dress_lightmap"}, "015fadf5"},
        {{"4.0", "Lumine", "tex_face_diffuse"}, "cdabcf6f"},
        {{"4.1", "Lumine", "draw_vb"}, "846ff19c"},
        {{"4.3", "Lumine", "ib"}, "e7612ed8"},
        {{"6.3", "Lumine", "tex_body_lightmap"}, "d298f0bc"},
        {{"6.3", "Lumine", "tex_dress_lightmap"}, "d298f0bc"},

        // Her SIDE MESHES -- unskinned draws that are no mod object -- for a mod that hides one by hash (see
        // GIMIClassicFixer::Table::sideMeshes). Read off the same dump: the face (4014 indices, binding the face
        // diffuse) and the head-upper (4290); the eyebrows (b33b1c97) the skin draws under the SAME hash, so they are
        // not filed.
        {{"4.0", "Lumine", "ib_face"}, "3049e662"},
        {{"4.0", "Lumine", "ib_headupper"}, "92af2d49"},

        // LumineHeaven (6.3, "As Heaven and Earth Are Made Anew") draws an UNNAMED main mesh (Head / Body on one
        // index buffer -- filed under LumineHeavenMain), a Bang and an Eye, each skinned and with its own buffers. No
        // asset repo has it: every value here was read off a frame dump of the skin's preview in the character menu's
        // Dressing Room (FrameAnalysis-LumineHeaven-2026-09-29-190651, through giDrawTable.py) and matches the three real
        // mods of it (LumineHeaven1-3). Both of the main mesh's objects draw on the NORMAL-MAP shader (light map,
        // normal map, diffuse at ps-t0..2), filed as tex_<slot>_<role> for a texture-only recolour. The Bang draws with
        // the Head's textures; the Eye has its own shader and textures (47b6d152 / bde4c76a), which have no
        // tex_<object>_<kind> slot here and are not filed. The face diffuse 1e92b57a is the skin's own (Lumine's is
        // cdabcf6f), drawn on face meshes of its own; like Charlotte's it is filed under every component.
        {{"6.3", "LumineHeavenMain", "draw_vb"}, "e3050e5d"},
        {{"6.3", "LumineHeavenMain", "position_vb"}, "f44024e8"},
        {{"6.3", "LumineHeavenMain", "blend_vb"}, "9d21697f"},
        {{"6.3", "LumineHeavenMain", "texcoord_vb"}, "3c73d0f8"},
        {{"6.3", "LumineHeavenMain", "ib"}, "9634fc3d"},
        {{"6.3", "LumineHeavenMain", "tex_head_diffuse"}, "0c6f8065"},
        {{"6.3", "LumineHeavenMain", "tex_head_lightmap"}, "be447210"},
        {{"6.3", "LumineHeavenMain", "tex_head_normalmap"}, "6047c273"},
        {{"6.3", "LumineHeavenMain", "tex_body_diffuse"}, "f07f0f1e"},
        {{"6.3", "LumineHeavenMain", "tex_body_lightmap"}, "d243092e"},
        {{"6.3", "LumineHeavenMain", "tex_body_normalmap"}, "c8a81cc8"},
        {{"6.3", "LumineHeavenMain", "tex_face_diffuse"}, "1e92b57a"},
        {{"6.3", "LumineHeavenBang", "draw_vb"}, "6eedab0d"},
        {{"6.3", "LumineHeavenBang", "position_vb"}, "c04f6a33"},
        {{"6.3", "LumineHeavenBang", "blend_vb"}, "d64f34de"},
        {{"6.3", "LumineHeavenBang", "texcoord_vb"}, "eb066bfa"},
        {{"6.3", "LumineHeavenBang", "ib"}, "e4e2950f"},
        {{"6.3", "LumineHeavenBang", "tex_face_diffuse"}, "1e92b57a"},
        {{"6.3", "LumineHeavenEye", "draw_vb"}, "cf21b035"},
        {{"6.3", "LumineHeavenEye", "position_vb"}, "f02928e4"},
        {{"6.3", "LumineHeavenEye", "blend_vb"}, "55f71eef"},
        {{"6.3", "LumineHeavenEye", "texcoord_vb"}, "2f19fb2a"},
        {{"6.3", "LumineHeavenEye", "ib"}, "36f018fc"},
        {{"6.3", "LumineHeavenEye", "tex_face_diffuse"}, "1e92b57a"},

        // The skin's own side meshes, filed under the skin as a whole (no component draws them): the face (6552
        // indices, same extent as Lumine's) and the head-upper (3690), beside the shared eyebrows.
        {{"6.3", "LumineHeaven", "ib_face"}, "15825079"},
        {{"6.3", "LumineHeaven", "ib_headupper"}, "82d9b411"},

        // ===== Aether and AetherHeaven (2026-10-24) =====
        //
        // Aether's rows follow the assets repo's history of TravelerBoy's hash.json, exactly Lumine's: the first dump
        // (2022-07) is the 4.0 row, the draw_vb moved at "THE GREAT 4.1 HASH FIX" and the ib at "GREAT 4.3 Hash fix",
        // and no texture ever moved. A frame dump of his default outfit in the character menu's Dressing Room
        // (FrameAnalysis-Aether-2026-10-24-164115) draws every hash here, and its buffers and textures are
        // byte-identical to the asset folder's. Head and body draw on the PLAIN shader; the MetalMap / ShadowRamp
        // hashes his hash.json lists are shared assets and are not filed.
        {{"4.0", "Aether", "draw_vb"}, "609d4578"},
        {{"4.0", "Aether", "position_vb"}, "c77e380b"},
        {{"4.0", "Aether", "blend_vb"}, "4dfdf2be"},
        {{"4.0", "Aether", "texcoord_vb"}, "517e5e7e"},
        {{"4.0", "Aether", "ib"}, "b603af2f"},
        {{"4.0", "Aether", "tex_head_diffuse"}, "cab5aa1f"},
        {{"4.0", "Aether", "tex_head_lightmap"}, "74453385"},
        {{"4.0", "Aether", "tex_body_diffuse"}, "1f7b5c39"},
        {{"4.0", "Aether", "tex_body_lightmap"}, "104c1472"},
        {{"4.0", "Aether", "tex_face_diffuse"}, "50c169e8"},
        {{"4.1", "Aether", "draw_vb"}, "e9786a5f"},
        {{"4.3", "Aether", "ib"}, "8ed7c5f0"},

        // His SIDE MESHES -- unskinned draws that are no mod object -- for a mod that hides one by hash (see
        // GIMIClassicFixer::Table::sideMeshes). Read off the same dump: the face (4416 indices, the jaw-to-brow mesh)
        // and the head-upper (2814). The 48-vertex eyebrows share one vertex buffer (2cfd04ad) with the skin's own, under
        // a different ib (3fc06416 here, a5a65960 there); nothing reads an eyebrow row, so neither is filed.
        {{"4.0", "Aether", "ib_face"}, "3e0837e2"},
        {{"4.0", "Aether", "ib_headupper"}, "3ff23b6d"},

        // AetherHeaven (6.3, "As Heaven and Earth Are Made Anew") draws an UNNAMED main mesh (Head / Body on one index
        // buffer -- filed under AetherHeavenMain), a Bang and an Eye, each skinned and with its own buffers: the
        // LumineHeaven shape. No asset repo has it: every value here was read off a frame dump of the skin's preview in
        // the character menu's Dressing Room (FrameAnalysis-AetherHeaven-2026-10-24-164142), and matches both real mods
        // of it (AetherHeaven1-2). Both of the main mesh's objects draw on the NORMAL-MAP shader (light map, normal
        // map, diffuse at ps-t0..2), filed as tex_<slot>_<role> for a texture-only recolour. The Bang draws with the
        // Head's textures; the Eye has its own shader and textures (47b6d152 light map / a35f0697 diffuse), which have
        // no tex_<object>_<kind> slot here and are not filed. The face diffuse b921d262 is the skin's own (Aether's is
        // 50c169e8), drawn on face meshes of its own; as LumineHeaven's it is filed under every component.
        {{"6.3", "AetherHeavenMain", "draw_vb"}, "6e146318"},
        {{"6.3", "AetherHeavenMain", "position_vb"}, "fdc93092"},
        {{"6.3", "AetherHeavenMain", "blend_vb"}, "f120aef4"},
        {{"6.3", "AetherHeavenMain", "texcoord_vb"}, "be7e7751"},
        {{"6.3", "AetherHeavenMain", "ib"}, "0f0ec0e1"},
        {{"6.3", "AetherHeavenMain", "tex_head_diffuse"}, "f1e5a10f"},
        {{"6.3", "AetherHeavenMain", "tex_head_lightmap"}, "8783ca4b"},
        {{"6.3", "AetherHeavenMain", "tex_head_normalmap"}, "ec0f27a8"},
        {{"6.3", "AetherHeavenMain", "tex_body_diffuse"}, "25876a2b"},
        {{"6.3", "AetherHeavenMain", "tex_body_lightmap"}, "e28395c3"},
        {{"6.3", "AetherHeavenMain", "tex_body_normalmap"}, "6429c2d8"},
        {{"6.3", "AetherHeavenMain", "tex_face_diffuse"}, "b921d262"},
        {{"6.3", "AetherHeavenBang", "draw_vb"}, "43436212"},
        {{"6.3", "AetherHeavenBang", "position_vb"}, "e20142c0"},
        {{"6.3", "AetherHeavenBang", "blend_vb"}, "fbccccec"},
        {{"6.3", "AetherHeavenBang", "texcoord_vb"}, "0b64d1c0"},
        {{"6.3", "AetherHeavenBang", "ib"}, "7653eed7"},
        {{"6.3", "AetherHeavenBang", "tex_face_diffuse"}, "b921d262"},
        {{"6.3", "AetherHeavenEye", "draw_vb"}, "87bc97df"},
        {{"6.3", "AetherHeavenEye", "position_vb"}, "d35f7205"},
        {{"6.3", "AetherHeavenEye", "blend_vb"}, "21e796a3"},
        {{"6.3", "AetherHeavenEye", "texcoord_vb"}, "9dfc88d8"},
        {{"6.3", "AetherHeavenEye", "ib"}, "1f5715d9"},
        {{"6.3", "AetherHeavenEye", "tex_face_diffuse"}, "b921d262"},

        // The skin's own side meshes, filed under the skin as a whole (no component draws them): the face (6210
        // indices) and the head-upper (3888).
        {{"6.3", "AetherHeaven", "ib_face"}, "013d13f1"},
        {{"6.3", "AetherHeaven", "ib_headupper"}, "3d359360"},

        // ===== version 5.4 =====
        // LisaStudent
        {{"5.4", "LisaStudent", "tex_head_normalmap"}, "a64a57de"},
        {{"5.4", "LisaStudent", "tex_head_diffuse"}, "438c9349"},
        {{"5.4", "LisaStudent", "tex_head_lightmap"}, "f7a42411"},
        {{"5.4", "LisaStudent", "tex_body_normalmap"}, "a64a57de"},
        {{"5.4", "LisaStudent", "tex_body_diffuse"}, "02cb9df7"},
        {{"5.4", "LisaStudent", "tex_body_lightmap"}, "cbf77c41"},


        // ===== WuWa: Sanhua and SanhuaExorcist (2026-09-19) =====
        // Sanhua (2.5), from WWMI-Assets' Metadata.json: vb0 is the one vertex buffer every slot section matches on and the hash that identifies the character; cb4 is the bone-data constant buffer (shared by every WuWa character); the two shape-key hashes are what the ShapeKeyOffsets / ShapeKeyScale overrides match
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "vb0"}, "33e4890f"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "cb4"}, "f02baf77"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "shapekey_offsets"}, "a80e0e2b"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "shapekey_scale"}, "bf231a78"},
        // SanhuaExorcist (2.5), from WWMI-Assets' Metadata.json: vb0 is the one vertex buffer every slot section matches on and the hash that identifies the character; cb4 is the bone-data constant buffer (shared by every WuWa character); the two shape-key hashes are what the ShapeKeyOffsets / ShapeKeyScale overrides match
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "vb0"}, "b101dcf3"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "cb4"}, "f02baf77"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "shapekey_offsets"}, "d709b169"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "shapekey_scale"}, "c0bf5479"},

        // SANHUA'S AND SANHUAEXORCIST'S OLDER TEXTURE GENERATIONS (2026-10-05), the same shape as
        //   ChisaParfait's below and for the same reason: a mod carries whatever hash its author
        //   dumped, `WWMIFixerConfig::roles` is one generation, and a role that resolves to nothing
        //   downloads the GAME's texture over the mod's art. Their current (2.5 asset) and live
        //   (Ultra High, re-measured at 3.7) hashes are filed with every character's at the end of
        //   this table.
        //
        //   Hash-level evidence only: each pair correlates 1.00 with the current texture of that
        //   role (Data/Mod Downloads/WuWa/<Name>/<Name>HashLineage.json). Left out: `3cd03f60`, the
        //   iris BOTH characters bind (it stays in both configs), and the four lineage hashes whose
        //   role no table measures (28708ab8, d78ad0f5, 43dc9bdf and the shared-pass textures).
        //
        //   The version key is documentation; the fixer's lookup is versionless. Sanhua's are
        //   PLACEHOLDERS inside her life (no source dates them): 2.0 is the generation four of the
        //   maintainer's mods were exported with, 1.0 the one older skirt diffuse a fifth carries
        //   (`b222ae08`, which the lineage chains to 2.0's `2c0c2728`). SanhuaExorcist's are dated by
        //   WWMI-Assets' own history ("2.2" / "2.4" diff commits).
        {{"1.0", ModTypeIdTools::getName(ModTypeId::Sanhua), "skirtDiffuse"}, "b222ae08"},
        {{"2.0", ModTypeIdTools::getName(ModTypeId::Sanhua), "bangsDiffuse"}, "48616ac9"},
        {{"2.0", ModTypeIdTools::getName(ModTypeId::Sanhua), "bangsMask"}, "345368c9"},
        {{"2.0", ModTypeIdTools::getName(ModTypeId::Sanhua), "bodiceDiffuse"}, "ebeeda8c"},
        {{"2.0", ModTypeIdTools::getName(ModTypeId::Sanhua), "bodiceMask"}, "5efe7892"},
        {{"2.0", ModTypeIdTools::getName(ModTypeId::Sanhua), "bodiceNormal"}, "0521977a"},
        {{"2.0", ModTypeIdTools::getName(ModTypeId::Sanhua), "faceDiffuse"}, "aa70ef15"},
        {{"2.0", ModTypeIdTools::getName(ModTypeId::Sanhua), "hairDiffuse"}, "98b9635b"},
        {{"2.0", ModTypeIdTools::getName(ModTypeId::Sanhua), "hairNormal"}, "2584190a"},
        {{"2.0", ModTypeIdTools::getName(ModTypeId::Sanhua), "skinDiffuse"}, "4b6d52b9"},
        {{"2.0", ModTypeIdTools::getName(ModTypeId::Sanhua), "skinNormal"}, "03d9850b"},
        {{"2.0", ModTypeIdTools::getName(ModTypeId::Sanhua), "skirtDiffuse"}, "2c0c2728"},
        {{"2.0", ModTypeIdTools::getName(ModTypeId::Sanhua), "skirtMask"}, "11b9cadd"},
        {{"2.0", ModTypeIdTools::getName(ModTypeId::Sanhua), "skirtNormal"}, "16695017"},
        {{"2.0", ModTypeIdTools::getName(ModTypeId::Sanhua), "t5Ramp"}, "1bdd0987"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "bangsDiffuse"}, "31a5f36a"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "bangsMask"}, "d153e37f"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "faceDiffuse"}, "464256d1"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "hairDiffuse"}, "9522bbc7"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "hairNormal"}, "a0cf932f"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "lowerDiffuse"}, "fd078186"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "lowerNormal"}, "d96aa9b8"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "t5Ramp"}, "f22348f0"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "torsoDiffuse"}, "168462a9"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "torsoNormal"}, "d5a089c8"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "torsoNormal"}, "6a10c291"},


        // ===== WuWa: Chisa and ChisaParfait (2026-09-20) =====
        // The same four types, but read from the FRAME DUMPS the download folders were built from
        // (Tools/Misc/Prototypes/wwmiExtractDump.py), since WWMI-Assets has neither character. The
        // vb0 hashes are what GlobalIniClassifiers identifies each of them by.
        // Chisa (2.8)
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "vb0"}, "afa1587c"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "cb4"}, "f02baf77"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "shapekey_offsets"}, "e9b69bed"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "shapekey_scale"}, "a01e7b59"},
        // CHISA'S TEXTURES, TYPED BY THE ROLE EACH PLAYS (2026-09-22), so `hashes.getKey(<hash>, <version>)`
        //   names the role of any file a mod binds under one of them. WuWa rehashes a texture between game
        //   versions and a mod carries whatever hash its author dumped, so a fix that knows only today's
        //   hashes cannot say what a mod's `Components-3 t=2970cef1.dds` is -- and guessing it from the
        //   picture put Chisa8's qipao diffuse on the NORMAL slot and Chisa's vanilla diffuse on her body.
        //
        //   3.6 is the current generation, off the frame dumps the 2_8 download folder was built from.
        //   3.0 / 3.1 / 3.2 are OLDER generations. Nothing records which version any of them belongs to:
        //   WWMI-Assets has no Chisa and the community hash maps stop at 2.3. So the versions are
        //   PLACEHOLDERS inside her life (2.8 .. 3.6) and the order within a role is arbitrary (sorted) --
        //   one generation per version because a key is (version, name, type) and same-role hashes at one
        //   version overwrite each other. A caller walks the versions newest-first.
        //
        //   The older rows are built from the mods themselves by Tools/Misc/Diagnostics/wwmiHashHistory.py,
        //   which keeps a hash only on hash-level evidence: a mod ships it UNMODIFIED (pixels identical to
        //   the current texture of that role, and the role's component in the file's `Components-<list>`),
        //   a mod ships a frame-dump file naming the register it was bound to, or it is byte-identical to
        //   one so identified. Evidence per row: Data/Mod Downloads/WuWa/Chisa/2_8/ChisaHashLineage.json.
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "accessoryDiffuse"}, "019c268e"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "accessoryNormal"}, "40528957"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "accessorySheen"}, "4eaa9816"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "bodySheen"}, "bb73967a"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "faceDiffuse"}, "d030af95"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "faceMask"}, "6ae8dd10"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "frontHairDiffuse"}, "f2646d21"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "frontHairMask"}, "d3b9ba76"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "frontHairNormal"}, "9ccd7ea7"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "hairDiffuse"}, "cbab5910"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "hairMask"}, "a842d51f"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "hairNormal"}, "e921181d"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "hairRamp"}, "232c2dbc"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "hairTipRamp"}, "2b16c5ac"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "irisDiffuse"}, "226b31fc"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "lowerDiffuse"}, "f642139e"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "lowerMask"}, "3f0e6f21"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "lowerNormal"}, "2b6f8bcb"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "skinRamp"}, "06790f7e"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "upperDiffuse"}, "165f3a1b"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "upperMask"}, "90196068"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "upperNormal"}, "526b9ed0"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "accessoryDiffuse"}, "cd006f06"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "accessoryNormal"}, "0cc6f756"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "bodySheen"}, "f47bc395"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "faceDiffuse"}, "11105c28"},
        {{"3.1", ModTypeIdTools::getName(ModTypeId::Chisa), "faceDiffuse"}, "7b7f1a19"},
        {{"3.2", ModTypeIdTools::getName(ModTypeId::Chisa), "faceDiffuse"}, "a620843e"},
        // THE EYE DIFFUSE'S OLDER GENERATIONS (2026-10-01). `cc6e7ae6` is Chisa6's, shipped
        //   unmodified and correlating +1.0000 with the current `8224e584`. `1131e4c1` rests on
        //   structural evidence instead: Chisa4, Chisa7 and Chisa12 all bind it in `Components-6`
        //   under an eyes toggle, and Chisa6 binds it to the SAME resource pair as `cc6e7ae6`. Its
        //   own file is a REPAINT (+0.45 at best), so its pixels do not vote -- the rule in
        //   Tools/Misc/Diagnostics/wwmiHashHistory.py's header.
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "eyeDiffuse"}, "cc6e7ae6"},
        {{"3.1", ModTypeIdTools::getName(ModTypeId::Chisa), "eyeDiffuse"}, "1131e4c1"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "faceMask"}, "f1c2e889"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "frontHairDiffuse"}, "15cddd7c"},
        {{"3.1", ModTypeIdTools::getName(ModTypeId::Chisa), "frontHairDiffuse"}, "37250244"},
        {{"3.2", ModTypeIdTools::getName(ModTypeId::Chisa), "frontHairDiffuse"}, "ea7a9c63"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "frontHairMask"}, "0aaef5a6"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "frontHairNormal"}, "d0d2cc80"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "hairDiffuse"}, "23b680fe"},
        {{"3.1", ModTypeIdTools::getName(ModTypeId::Chisa), "hairDiffuse"}, "d6d66a07"},
        {{"3.2", ModTypeIdTools::getName(ModTypeId::Chisa), "hairDiffuse"}, "fee91ed9"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "hairMask"}, "130a3d58"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "hairNormal"}, "d8ed7611"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "irisDiffuse"}, "ac45f0a7"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "lowerDiffuse"}, "bb49600b"},
        {{"3.1", ModTypeIdTools::getName(ModTypeId::Chisa), "lowerDiffuse"}, "e783ca72"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "lowerMask"}, "403595f8"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "lowerNormal"}, "9b396b0d"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "upperDiffuse"}, "2970cef1"},
        {{"3.1", ModTypeIdTools::getName(ModTypeId::Chisa), "upperDiffuse"}, "662f126a"},
        {{"3.2", ModTypeIdTools::getName(ModTypeId::Chisa), "upperDiffuse"}, "9121c3f8"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "upperMask"}, "118a1a1f"},
        {{"3.1", ModTypeIdTools::getName(ModTypeId::Chisa), "upperMask"}, "a83a8906"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Chisa), "upperNormal"}, "31f77ebc"},
        {{"3.1", ModTypeIdTools::getName(ModTypeId::Chisa), "upperNormal"}, "d2bc37bc"},
        {{"3.2", ModTypeIdTools::getName(ModTypeId::Chisa), "upperNormal"}, "eca8e09b"},
        // ChisaParfait (3.5)
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "vb0"}, "e611d493"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "cb4"}, "f02baf77"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "shapekey_offsets"}, "57bb099f"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "shapekey_scale"}, "9c738856"},
        // ChisaParfait (3.7): ONE row, because 3.7 moved ONE of her hashes (2026-09-30). The game
        //   updated its model system at 3.7 and every WuWa mod stopped matching, which reads as a
        //   rehash of everything -- it is not. Re-dumped and rebuilt, Chisa, Sanhua and
        //   SanhuaExorcist are byte-identical to their shipped download folders, hashes included,
        //   and of ChisaParfait's own data only Position / Texcoord / Color / ShapeKeyVertexOffset
        //   carry small edits. Her vb0 is the hash OF the position buffer, which is why it alone
        //   moved; cb4, both shape key hashes, every texture hash and every index offset, count and
        //   vg window are unchanged, so they resolve here from the 3.5 bucket by the inclusive floor
        //   and need no row of their own.
        //
        //   The 3.5 row STAYS. Every ChisaParfait mod that exists was exported before 3.7 and
        //   declares `e611d493`; GlobalIniClassifiers registers every version's vb0 for exactly that
        //   reason, and a `-fv 3.5` run still reads one. Evidence for the move:
        //   Data/Mod Downloads/WuWa/README.md's 3.7 table, and the folder 3_7 beside 3_5.
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "vb0"}, "95ecef77"},

        //   Her OLDER texture generation, the same shape as Chisa's rows above and for the same
        //   reason: `WWMIFixerConfig::roles` is written from ONE generation, a mod carries whatever
        //   hash its author dumped, and a role that resolves to nothing downloads the GAME's texture
        //   over the mod's own art. Of her three mods on the internet, ChisaParfait1 is such an
        //   export -- 19 of its 19 texture hashes were unknown to the config (2026-09-28).
        //
        //   Her CURRENT hashes are filed with every character's at the end of this table.
        //
        //   Only hash-level evidence, via Tools/Misc/Diagnostics/wwmiHashHistory.py -- each of these
        //   is a file ChisaParfait1 ships UNMODIFIED, its pixels correlating >= 0.998 with the
        //   current texture of that role and with the role's component named in the file's own
        //   `Components-<list>`. Evidence per row, with the correlation:
        //   Data/Mod Downloads/WuWa/ChisaParfait/3_5/ChisaParfaitHashLineage.json.
        //
        //   The version key is documentation: the fixer's lookup is VERSIONLESS (see
        //   WWMIFixer's roleOfHash), because a hash's buckets are its own generations. 3.5 is her
        //   release, where these were seen; the current set belongs to the 3.6-era dumps.
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "frontHairDiffuse"}, "15fbfc67"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "frontHairMask"}, "c8ebbc6a"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "hairDiffuse"}, "64e5d5ae"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "lowerDiffuse"}, "e3b7d114"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "lowerMask"}, "9a92af7f"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "lowerNormal"}, "2550774e"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "panelDiffuse"}, "24a6057d"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "upperDiffuse"}, "f72c0f87"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "upperMask"}, "405bb5b1"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "upperNormal"}, "f1ecfeb6"},


        // ===== WuWa: Lynae and LynaePeppermint (2026-10-05) =====
        // From the frame dumps Data/Mod Downloads/WuWa/<Name>/3_7 were built from, since
        // WWMI-Assets has neither character. The vb0 hashes are what GlobalIniClassifiers
        // identifies each of them by, and it registers every version's.
        // Lynae (3.6): her vb0 as every mod exported before 3.7 declares it (9 of the 14 mods
        //   on hand). Every index window of those mods equals the 3.7 dump's, and so do cb4 and
        //   both shape-key hashes, which therefore resolve from this bucket at 3.7 too.
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "vb0"}, "0c33d628"},
        // her black long-sleeved top, a mesh of its own she draws in the overworld only (LynaePeppermint -> Lynae's hiddenMeshes)
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "blackShirt"}, "34c0d81d"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "cb4"}, "f02baf77"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "shapekey_offsets"}, "50e226d7"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "shapekey_scale"}, "3ed03673"},
        // Lynae (3.7): ONE row -- 3.7 moved her vb0 and nothing else that a table holds
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "vb0"}, "7e400733"},
        // LynaePeppermint (3.7)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "vb0"}, "ebbfa346"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "cb4"}, "f02baf77"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "shapekey_offsets"}, "44a7eaed"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "shapekey_scale"}, "f4d1692b"},
        // LynaePeppermint (4.0): one vertex fewer and a renumbered skeleton; her cb4, windows and textures are 3.7's
        {{"4.0", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "vb0"}, "67364e36"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "shapekey_offsets"}, "12e1d5da"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "shapekey_scale"}, "16368ef1"},

        // ===== WuWa: Changli and ChangliNymph (2026-10-20) =====
        // Changli carries THREE mesh generations, each a mod may still declare (the lineage is the
        // community wwmi_fix_23 hash_maps.json's old_vs_new / old_vs_new14, the values WWMI-Assets'
        // Metadata.json at 1.3 and now). 1.1: her launch mesh, known from mods only
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "vb0"}, "77975500"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "cb4"}, "f02baf77"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "shapekey_offsets"}, "d8decbca"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "shapekey_scale"}, "fd9483ca"},
        // Her blindfold, a mesh of its own that several mods hide (WWMIFixerConfig::meshCounterparts). Filed at
        // her first version because the fix has always matched it whatever the mod's version; when it was
        // first drawn on this hash is not recorded
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "blindfoldMesh"}, "baaa6262"},
        // Changli (1.2): rehashed, one bone fewer in component 5 (WWMI-Assets' 1.3 Metadata.json)
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "vb0"}, "5f8aac45"},
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "shapekey_offsets"}, "1ccb8008"},
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "shapekey_scale"}, "060f5303"},
        // Changli (1.4): component 3 grew by 1020 indices; unchanged since, and the 3.7.1 frame dump
        // binds exactly this mesh
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "vb0"}, "d14bed8b"},
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "shapekey_offsets"}, "59f24b66"},
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "shapekey_scale"}, "277e18c9"},
        // CHANGLI'S OLDER TEXTURES, TYPED BY THE ROLE EACH PLAYS (2026-10-20), so a mod exported before her
        //   2.6 update -- most of hers -- binds its own art rather than a download of the game's (Changli1's
        //   whole outfit drew vanilla before these). Her CURRENT and live hashes stay in the fixer config.
        //   2.5 is the generation WWMI-Assets carried from 1.3 to 2.5, each row a rename git records at its
        //   "2.6 diff" (83-99% similar) whose old register in that commit's TextureUsage.json is the one its
        //   successor's role reads today. Its two outline successors are current, so they are in the config.
        //   Not filed: 92c11772 (a ramp every component shares), c235c6a7 (an effect ramp 27 characters
        //   share), 8a125464 (a 2.0 upper-body input no current shader has). Evidence: Data/Mod Downloads/WuWa/Changli/ChangliHashLineage.json.
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "bangsDiffuse"}, "d6f4003a"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "bangsMap"}, "8094e3ca"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "bangsOutline"}, "30017835"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "bangsStrand"}, "5fff67ee"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "coatDiffuse"}, "c02dbf56"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "coatNormal"}, "f98c7e7c"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "coatOutline"}, "2782d638"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "eyeDiffuse"}, "eb70f116"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "faceDiffuse"}, "225aad5a"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "hairDiffuse"}, "b54a043e"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "hairMap"}, "6f7a2dab"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "hairOutline"}, "e0b2f0d3"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "hairStrand"}, "1d3ad29f"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "lowerDiffuse"}, "a45bfe26"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "lowerMask"}, "998bc53c"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "lowerNormal"}, "00e5703f"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "upperDiffuse"}, "a260e7f7"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "upperMask"}, "dfe134cd"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Changli), "upperNormal"}, "f23483e3"},
        // ChangliNymph (2.4, the version WWMI-Assets added ChangliSkin1; unchanged since)
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "vb0"}, "acbfcfec"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "cb4"}, "f02baf77"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "shapekey_offsets"}, "a90413a7"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "shapekey_scale"}, "05d2029d"},
        // the skin's blindfold, her own mesh as Changli's is (WWMIFixerConfig::meshCounterparts)
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "blindfoldMesh"}, "646aa163"},
        // ChisaParfait's hair ribbon, a mesh of its own beside her slots (the Chisa -> ChisaParfait fix's sharedMeshes)
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "hairRibbon"}, "b00403dc"},
        // CHANGLINYMPH'S OLDER TEXTURES, TYPED BY THE ROLE EACH PLAYS (2026-10-20): WWMI-Assets' ChangliSkin1
        //   generation from 2.4 to 2.5, each row a rename git records at its "2.6 diff" whose old register in that
        //   commit's TextureUsage.json is the one its successor's role reads today (wwmiAssetLineage.py). Not
        //   filed: c235c6a7 (an effect ramp 27 characters share) and 92c11772 (a ramp every component shares).
        //   Evidence: Data/Mod Downloads/WuWa/ChangliNymph/ChangliNymphHashLineage.json.
        {{"2.5", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "bangsDiffuse"}, "529d2b99"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "bangsMap"}, "7f7c7b9c"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "bangsStrand"}, "e6947b37"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "eyeDiffuse"}, "eb70f116"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "faceDiffuse"}, "6804b3ae"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "hairDiffuse"}, "bfc103ef"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "hairMap"}, "6f7a2dab"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "hairStrand"}, "91eab4e8"},

        // ===== Miyabi and MiyabiBlossom (ZZZ 3.2, 2026-10-27) =====
        // The first ZZZ characters. Every component skins from its own bone palette, so -- as for
        // YelanTranquil -- each component's rows are filed under the COMPONENT's name. Read off frame dumps of
        // the Agents menu's outfit preview (Data/Mod Downloads/ZZZ/<Name>/3_2/<Name>Hash.json); ZZZ has no asset
        // repo here. The two outfits draw the SAME face (every Face row is filed under both), Blossom's hair
        // uses Miyabi's hair textures, and one normal map HASH (ebac056e) covers every main-shader object -- a
        // streamed texture, hashed by size and format alone, so the hash is shared and the pictures are not: a hash
        // both characters claim identifies neither (GlobalIniClassifiers' unambiguous()). Objects A / B / C
        // are the ib's ranges in first-index order, as ZZMI's match_first_index sections name them.
        {{"3.2", "MiyabiBody", "draw_vb"}, "6201dd9e"},
        {{"3.2", "MiyabiBody", "position_vb"}, "8ecb10b3"},
        {{"3.2", "MiyabiBody", "blend_vb"}, "9a4227c8"},
        {{"3.2", "MiyabiBody", "texcoord_vb"}, "303fb1b6"},
        {{"3.2", "MiyabiBody", "ib"}, "981c1a1e"},
        {{"3.2", "MiyabiBody", "tex_a_diffuse"}, "09a2bbd1"},
        {{"3.2", "MiyabiBody", "tex_a_normalmap"}, "ebac056e"},
        {{"3.2", "MiyabiBody", "tex_a_lightmap"}, "fd289380"},
        {{"3.2", "MiyabiBody", "tex_a_materialmap"}, "450770fd"},
        // The sword: its index buffers are shared by both outfits and its textures are not, so a weapon
        // mod's recolour has to move onto the skin's. Filed with the outfit (Body / Dress), whose fixer
        // carries them; Miyabi alone draws these, so they also classify a weapon-only .ini.
        {{"3.2", "MiyabiBody", "tex_weapon_diffuse"}, "718d7915"},
        {{"3.2", "MiyabiBody", "tex_weapon_lightmap"}, "b73ed7e7"},
        {{"3.2", "MiyabiBody", "tex_weapon_materialmap"}, "e1603ca5"},
        {{"3.2", "MiyabiHair", "draw_vb"}, "5a8d28f4"},
        {{"3.2", "MiyabiHair", "position_vb"}, "f9b9b064"},
        {{"3.2", "MiyabiHair", "blend_vb"}, "8b2eeb77"},
        {{"3.2", "MiyabiHair", "texcoord_vb"}, "b6530b86"},
        {{"3.2", "MiyabiHair", "ib"}, "4faabaac"},
        {{"3.2", "MiyabiHair", "tex_a_diffuse"}, "012e84e9"},
        {{"3.2", "MiyabiHair", "tex_a_normalmap"}, "ebac056e"},
        {{"3.2", "MiyabiHair", "tex_a_lightmap"}, "a6ea6d83"},
        {{"3.2", "MiyabiHair", "tex_a_materialmap"}, "d5462e37"},
        {{"3.2", "MiyabiHair", "tex_b_diffuse"}, "012e84e9"},
        {{"3.2", "MiyabiHair", "tex_b_normalmap"}, "ebac056e"},
        {{"3.2", "MiyabiHair", "tex_b_lightmap"}, "a6ea6d83"},
        {{"3.2", "MiyabiHair", "tex_b_materialmap"}, "d5462e37"},
        {{"3.2", "MiyabiLegs", "draw_vb"}, "8336ded4"},
        {{"3.2", "MiyabiLegs", "position_vb"}, "e71bbd08"},
        {{"3.2", "MiyabiLegs", "blend_vb"}, "bc586fd9"},
        {{"3.2", "MiyabiLegs", "texcoord_vb"}, "fb94d66c"},
        {{"3.2", "MiyabiLegs", "ib"}, "d8003df3"},
        {{"3.2", "MiyabiLegs", "tex_a_diffuse"}, "012e84e9"},
        {{"3.2", "MiyabiLegs", "tex_a_normalmap"}, "ebac056e"},
        {{"3.2", "MiyabiLegs", "tex_a_lightmap"}, "a6ea6d83"},
        {{"3.2", "MiyabiLegs", "tex_a_materialmap"}, "d5462e37"},
        {{"3.2", "MiyabiFace", "draw_vb"}, "0dbd45ea"},
        {{"3.2", "MiyabiFace", "position_vb"}, "37afd6ad"},
        {{"3.2", "MiyabiFace", "blend_vb"}, "d7781c46"},
        {{"3.2", "MiyabiFace", "texcoord_vb"}, "60732ab5"},
        {{"3.2", "MiyabiFace", "ib"}, "dbd59d30"},
        {{"3.2", "MiyabiFace", "tex_a_diffuse"}, "1d487fd5"},
        {{"3.2", "MiyabiFace", "tex_b_diffuse"}, "1d487fd5"},
        {{"3.2", "MiyabiFace", "tex_c_diffuse"}, "1d487fd5"},
        {{"3.2", "MiyabiHairShadow", "draw_vb"}, "e8082f3c"},
        {{"3.2", "MiyabiHairShadow", "position_vb"}, "a10b08d2"},
        {{"3.2", "MiyabiHairShadow", "blend_vb"}, "9c3d5e1f"},
        {{"3.2", "MiyabiHairShadow", "texcoord_vb"}, "70717c93"},
        {{"3.2", "MiyabiHairShadow", "ib"}, "acff032e"},
        {{"3.2", "MiyabiHairShadow", "tex_a_diffuse"}, "012e84e9"},
        {{"3.2", "MiyabiHairShadow", "tex_a_lightmap"}, "a6ea6d83"},
        {{"3.2", "MiyabiHairShadow", "tex_a_materialmap"}, "d5462e37"},
        {{"3.2", "MiyabiBlossomBody", "draw_vb"}, "a4a705f6"},
        {{"3.2", "MiyabiBlossomBody", "position_vb"}, "6567066b"},
        {{"3.2", "MiyabiBlossomBody", "blend_vb"}, "5121459b"},
        {{"3.2", "MiyabiBlossomBody", "texcoord_vb"}, "01c36f40"},
        {{"3.2", "MiyabiBlossomBody", "ib"}, "a913e9a9"},
        {{"3.2", "MiyabiBlossomBody", "tex_a_diffuse"}, "18299e4d"},
        {{"3.2", "MiyabiBlossomBody", "tex_a_normalmap"}, "ebac056e"},
        {{"3.2", "MiyabiBlossomBody", "tex_a_lightmap"}, "6b59bc2d"},
        {{"3.2", "MiyabiBlossomBody", "tex_a_materialmap"}, "93d7173c"},
        {{"3.2", "MiyabiBlossomDress", "draw_vb"}, "467f402c"},
        {{"3.2", "MiyabiBlossomDress", "position_vb"}, "c2b0eca3"},
        {{"3.2", "MiyabiBlossomDress", "blend_vb"}, "958db681"},
        {{"3.2", "MiyabiBlossomDress", "texcoord_vb"}, "6eb82b02"},
        {{"3.2", "MiyabiBlossomDress", "ib"}, "fbb18630"},
        {{"3.2", "MiyabiBlossomDress", "tex_a_diffuse"}, "4e6c90bd"},
        {{"3.2", "MiyabiBlossomDress", "tex_a_normalmap"}, "ebac056e"},
        {{"3.2", "MiyabiBlossomDress", "tex_a_lightmap"}, "7b8eb437"},
        {{"3.2", "MiyabiBlossomDress", "tex_a_materialmap"}, "30590865"},
        {{"3.2", "MiyabiBlossomDress", "tex_weapon_diffuse"}, "e1215530"},
        {{"3.2", "MiyabiBlossomDress", "tex_weapon_lightmap"}, "9d2adcc5"},
        {{"3.2", "MiyabiBlossomDress", "tex_weapon_materialmap"}, "4659445f"},
        {{"3.2", "MiyabiBlossomHair", "draw_vb"}, "d011ed6c"},
        {{"3.2", "MiyabiBlossomHair", "position_vb"}, "e49def56"},
        {{"3.2", "MiyabiBlossomHair", "blend_vb"}, "28a01b2c"},
        {{"3.2", "MiyabiBlossomHair", "texcoord_vb"}, "b8cb383f"},
        {{"3.2", "MiyabiBlossomHair", "ib"}, "ecaf558f"},
        {{"3.2", "MiyabiBlossomHair", "tex_a_diffuse"}, "012e84e9"},
        {{"3.2", "MiyabiBlossomHair", "tex_a_normalmap"}, "ebac056e"},
        {{"3.2", "MiyabiBlossomHair", "tex_a_lightmap"}, "a6ea6d83"},
        {{"3.2", "MiyabiBlossomHair", "tex_a_materialmap"}, "d5462e37"},
        {{"3.2", "MiyabiBlossomHair", "tex_b_diffuse"}, "012e84e9"},
        {{"3.2", "MiyabiBlossomHair", "tex_b_normalmap"}, "ebac056e"},
        {{"3.2", "MiyabiBlossomHair", "tex_b_lightmap"}, "a6ea6d83"},
        {{"3.2", "MiyabiBlossomHair", "tex_b_materialmap"}, "d5462e37"},
        {{"3.2", "MiyabiBlossomFace", "draw_vb"}, "0dbd45ea"},
        {{"3.2", "MiyabiBlossomFace", "position_vb"}, "37afd6ad"},
        {{"3.2", "MiyabiBlossomFace", "blend_vb"}, "d7781c46"},
        {{"3.2", "MiyabiBlossomFace", "texcoord_vb"}, "60732ab5"},
        {{"3.2", "MiyabiBlossomFace", "ib"}, "dbd59d30"},
        {{"3.2", "MiyabiBlossomFace", "tex_a_diffuse"}, "1d487fd5"},
        {{"3.2", "MiyabiBlossomFace", "tex_b_diffuse"}, "1d487fd5"},
        {{"3.2", "MiyabiBlossomFace", "tex_c_diffuse"}, "1d487fd5"},
        {{"3.2", "MiyabiBlossomHairShadow", "draw_vb"}, "e8082f3c"},
        {{"3.2", "MiyabiBlossomHairShadow", "position_vb"}, "f6b04928"},
        {{"3.2", "MiyabiBlossomHairShadow", "blend_vb"}, "ce2b1e3e"},
        {{"3.2", "MiyabiBlossomHairShadow", "texcoord_vb"}, "35f2cdb1"},
        {{"3.2", "MiyabiBlossomHairShadow", "ib"}, "244eb75a"},
        {{"3.2", "MiyabiBlossomHairShadow", "tex_a_diffuse"}, "012e84e9"},
        {{"3.2", "MiyabiBlossomHairShadow", "tex_a_lightmap"}, "a6ea6d83"},
        {{"3.2", "MiyabiBlossomHairShadow", "tex_a_materialmap"}, "d5462e37"},

        // ===== WuWa: EVERY TEXTURE HASH OF A CHARACTER'S ROLE TABLE, TYPED BY ITS ROLE (2026-10-28) =====
        //   So the parser's section classifier places a mod's texture override in its role's graph
        //   (WWMIParser: `("tex", <role>)`), whatever generation of the texture its author dumped --
        //   the same lookup that places a slot section by its vb0. Each row is one of the
        //   character's `WWMITextureFacts::roles` that the older-generation rows above do not
        //   already file:
        //
        //   * `<role>`: the current asset hash (WWMI-Assets / the download folder), at the version
        //     the character's download folder was taken at.
        //   * `<role>Live`: the hash the game binds with texture quality at its maximum, where
        //     3DMigoto rehashes a texture as its mips stream in (`<Name>LiveHashes.json`). The same
        //     texture as `<role>` at the same version, so it needs a type of its own.
        //   * `<role>Old`, `<role>Old2`: an older generation a mod was found carrying, which no
        //     source dates. Filed at the current version, as Sanhua's undated generations are filed
        //     at placeholders: the classifier's lookup reads the newest version a value is filed at.
        //
        //   Nothing remaps these: the fix's `hash` remap runs over the slot sections it moves, which
        //   match on vb0, and a texture override is copied into the fix with its match keys dropped.
        // Sanhua
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "eyeMask"}, "c88cc1fc"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "bangsDiffuse"}, "ae6e9014"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "irisDiffuse"}, "1dcc0f1d"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "t5Ramp"}, "1035197c"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "bangsMask"}, "1c0c8b91"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "hairDiffuse"}, "68ca7071"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "hairNormal"}, "cef6494f"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "faceMask"}, "46177147"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "faceDiffuse"}, "881c236d"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "skinNormal"}, "e39835c7"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "skinDiffuse"}, "fde0f298"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "bodiceNormal"}, "efb25eb3"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "bodiceMask"}, "89ba19a1"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "bodiceDiffuse"}, "abda232b"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "skirtNormal"}, "f3b217ab"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "skirtMask"}, "f0713dc7"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "skirtDiffuse"}, "c689a8ee"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "irisDiffuseOld"}, "3cd03f60"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "bangsDiffuseLive"}, "b0828323"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "bangsMaskLive"}, "332a6aac"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "hairDiffuseLive"}, "07f0a2ea"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "hairNormalLive"}, "466478e4"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "faceMaskLive"}, "bf16c0c7"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "faceDiffuseLive"}, "d2765954"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "skinNormalLive"}, "7aee2f16"},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Sanhua), "skinNormalLive"}, "634e2c1d"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "skinDiffuseLive"}, "fa792b59"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "t5RampLive"}, "091a8707"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "bodiceNormalLive"}, "8141e933"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "bodiceMaskLive"}, "02746d45"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "bodiceDiffuseLive"}, "fcecfdcb"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "skirtNormalLive"}, "01ef7c05"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "skirtMaskLive"}, "0b5be4da"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "skirtDiffuseLive"}, "1cd3181e"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "irisDiffuseLive"}, "5764478b"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "eyeMaskLive"}, "d0524bfb"},
        // SanhuaExorcist
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "bangsDiffuse"}, "f8d5c991"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "bangsMask"}, "63c807fe"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "t5Ramp"}, "4478285f"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "hairDiffuse"}, "11171f1c"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "hairNormal"}, "9febd992"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "faceMask"}, "46177147"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "faceDiffuse"}, "c98e83cd"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "torsoNormal"}, "72739d6e"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "torsoMask"}, "e0c15187"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "torsoDiffuse"}, "52f35e6d"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "lowerNormal"}, "221b8ad6"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "lowerDiffuse"}, "8e5306a9"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "eyeMask"}, "c88cc1fc"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "irisDiffuse"}, "1dcc0f1d"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "irisDiffuseOld"}, "3cd03f60"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "bangsDiffuseLive"}, "af3ba241"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "bangsMaskLive"}, "0442ed26"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "t5RampLive"}, "38074c14"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "hairDiffuseLive"}, "10980f87"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "hairNormalLive"}, "77a480f9"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "faceMaskLive"}, "bf16c0c7"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "faceDiffuseLive"}, "280300b0"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "torsoNormalLive"}, "773ed913"},
        // (4.0: the game redrew this normal map, whose alpha now carries skin detail)
        {{"4.0", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "torsoNormalLive"}, "80f85429"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "torsoMaskLive"}, "bc4f430b"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "torsoDiffuseLive"}, "2dad4dfe"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "lowerNormalLive"}, "83b34054"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "lowerDiffuseLive"}, "dfd02e32"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "eyeMaskLive"}, "d0524bfb"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "irisDiffuseLive"}, "5764478b"},
        // Chisa
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Chisa), "eyeDiffuse"}, "8224e584"},
        // ChisaParfait
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "frontHairMask"}, "d3b9ba76"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "frontHairDiffuse"}, "f2646d21"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "frontHairNormal"}, "9ccd7ea7"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "irisDiffuse"}, "226b31fc"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "eyeDiffuse"}, "8224e584"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "hairMask"}, "3f433212"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "hairDiffuse"}, "a94ee44f"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "hairRamp"}, "81f48e54"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "hairTipRamp"}, "57aa5a71"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "hairNormal"}, "d547f3c6"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "faceMask"}, "226d9bc4"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "faceDiffuse"}, "53e96488"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "upperNormal"}, "3c4279a9"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "upperMask"}, "6b7ae743"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "upperDiffuse"}, "4c420ea9"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "lowerNormal"}, "b9a888ec"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "lowerMask"}, "4668fce8"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "lowerDiffuse"}, "1d79fc96"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "lowerSheen"}, "74a761f5"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "bodySheen"}, "4bee4070"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "panelMask"}, "2f911db8"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "panelNormal"}, "56e725c4"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "panelDiffuse"}, "1e1b7bbc"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "panelMatcap"}, "00e3f13b"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "propMask"}, "2c990f51"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "propDiffuse"}, "71a6e63f"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "propNormal"}, "e4463fca"},
        // Changli
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "bangsDiffuse"}, "89da6405"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "bangsMap"}, "25e6decf"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "bangsOutline"}, "fcec9218"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "bangsStrand"}, "7eb470fc"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "coatDiffuse"}, "258c919f"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "coatNormal"}, "59b52b44"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "coatOutline"}, "e047ea9c"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "eyeDiffuse"}, "1bc98900"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "eyeMask"}, "8383cbbf"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "faceDiffuse"}, "a97f587b"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "faceMask"}, "05187cd9"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "glow"}, "21f813ba"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "hairDiffuse"}, "9a3f146d"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "hairMap"}, "0484ab73"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "hairOutline"}, "c0f0b1e1"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "hairStrand"}, "fde34d42"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "lowerDiffuse"}, "3e6d3c8e"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "lowerMask"}, "4da65048"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "lowerNormal"}, "ee867ac2"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "upperDetail"}, "5ed7e436"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "upperDiffuse"}, "8407b021"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "upperMask"}, "3ff7cad2"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "upperNormal"}, "69994531"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "bangsDiffuseLive"}, "259c280f"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "bangsMapLive"}, "96177e42"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "bangsOutlineLive"}, "dc8bd99e"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "bangsStrandLive"}, "06fbc0a7"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "coatDiffuseLive"}, "2d7babdb"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "coatNormalLive"}, "1061f8d7"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "coatOutlineLive"}, "5a9f3650"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "eyeDiffuseLive"}, "f0536df1"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "eyeHighlight"}, "dd9d28ce"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "eyeIris"}, "6bf7a371"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "eyeMaskLive"}, "a506a70d"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "faceDiffuseLive"}, "eefe376d"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "faceMaskLive"}, "e0fa653e"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "glowLive"}, "742c5c7b"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "hairDiffuseLive"}, "3800a5cc"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "hairMapLive"}, "fcf01372"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "hairOutlineLive"}, "48e4d268"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "hairStrandLive"}, "8b0bbdb6"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "lowerDiffuseLive"}, "0a1ba232"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "lowerMaskLive"}, "f3245be3"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "lowerNormalLive"}, "7f609046"},
        // (4.0: the game redrew this normal map, whose alpha now carries skin detail)
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Changli), "lowerNormalLive"}, "9ff8ebdf"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "upperDetailLive"}, "cce7a5fa"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "upperDiffuseLive"}, "90aaf120"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "upperMaskLive"}, "9e3e0ad8"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "upperNormalLive"}, "f27be670"},
        // (4.0: the game redrew this normal map, whose alpha now carries skin detail)
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Changli), "upperNormalLive"}, "48b4d2f5"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::Changli), "upperRamp"}, "2ce995ee"},
        // ChangliNymph
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "bangsDiffuse"}, "45938ff1"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "bangsMap"}, "edd1df6c"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "bangsStrand"}, "b7ea5559"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "bodyDiffuse"}, "12638aa6"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "bodyNormal"}, "1b670385"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "eyeDiffuse"}, "1bc98900"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "eyeMask"}, "8383cbbf"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "faceDiffuse"}, "8c983968"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "faceMask"}, "85e460ab"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "glow"}, "21f813ba"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "hairDiffuse"}, "e5a02d0a"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "hairMap"}, "0484ab73"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "hairStrand"}, "0a785985"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "shawlDiffuse"}, "f938eae9"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "shawlNormal"}, "97de9831"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "sheerDiffuse"}, "014b4c3f"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "sheerNormal"}, "46328db0"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "skirtDiffuse"}, "ccc37f56"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "skirtNormal"}, "8c630ed4"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "bangsDiffuseLive"}, "f87e0c3a"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "bangsMapLive"}, "16c9c42e"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "bangsStrandLive"}, "bb990db0"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "bodyDiffuseLive"}, "b5b89c82"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "bodyMask"}, "b4ef021f"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "bodyMaskOld"}, "c4daa4c2"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "bodyNormalLive"}, "4caadf2f"},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "bodyNormalLive"}, "1676c989"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "eyeDiffuseLive"}, "f0536df1"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "eyeHighlight"}, "a32859fe"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "eyeIris"}, "6bf7a371"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "eyeMaskLive"}, "a506a70d"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "faceDiffuseLive"}, "72755a8c"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "faceMaskLive"}, "5c87d498"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "glowLive"}, "742c5c7b"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "hairDiffuseLive"}, "fc040420"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "hairMapLive"}, "fcf01372"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "hairStrandLive"}, "a5ad8491"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "shawlDiffuseLive"}, "97d924c4"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "shawlNormalLive"}, "7dad54b2"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "sheerDiffuseLive"}, "c6b79d57"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "sheerNormalLive"}, "a880532e"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "skirtDiffuseLive"}, "c4285f2c"},
        {{"2.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "skirtNormalLive"}, "7d2cc3fd"},
        // Lynae
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "jacketNormal"}, "0eacd18a"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "faceDiffuse"}, "0f19cf16"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "lowerNormal"}, "0f5d6c08"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "upperDiffuse"}, "179ec8b9"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "lowerDiffuse"}, "1998df83"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "hairDiffuse"}, "265d844d"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "bangsStrand"}, "48947f0c"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "propsMask"}, "4f1d5285"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "hairRamp"}, "694d3d7f"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "eyeIris"}, "6bf7a371"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "jacketDetail"}, "6d5f71f9"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "upperNormal"}, "739ef6e9"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "bangsDiffuse"}, "7d044e58"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "lowerMask"}, "94d7281e"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "lowerDetail"}, "950acc22"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "bangsMask"}, "997e0a9a"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "eyeDiffuse"}, "a004a399"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "eyeMask"}, "a506a70d"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "hairStrand"}, "b2ef1928"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "hairMask"}, "bfa33038"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "propsDiffuse"}, "c3375aee"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "propsDetail"}, "c49bec43"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "upperDetail"}, "c5784ddf"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "propsNormal"}, "cecc13eb"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "jacketMask"}, "d2ef0438"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "upperMask"}, "d5dfa096"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "lowerSheer"}, "d63a624a"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "hairShadeRamp"}, "d7c56e9e"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "faceMask"}, "e28662e9"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "jacketDiffuse"}, "f94bbcf4"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "jacketMaskOld"}, "10c8713e"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "bangsStrandOld"}, "1261dcbc"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "hairStrandOld"}, "17372a89"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "propsDiffuseOld"}, "211e50f4"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "lowerDiffuseOld"}, "23d9b128"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "faceDiffuseOld"}, "2e60ca6c"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "upperNormalOld"}, "2fd59f3a"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "bangsMaskOld"}, "347a41a2"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "jacketNormalOld"}, "358f8d1e"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "propsDiffuseOld2"}, "37cdf366"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "upperMaskOld"}, "38686e88"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "propsNormalOld"}, "391a7fde"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "hairMaskOld"}, "47df9d42"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "bangsStrandOld2"}, "513eace9"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "upperDiffuseOld"}, "60caec0b"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "lowerNormalOld"}, "6c09d0d7"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "hairDiffuseOld"}, "7065b0be"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "jacketDiffuseOld"}, "70ee685f"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "propsMaskOld"}, "7aa57b2c"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "lowerSheerOld"}, "7f91ca3e"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "eyeMaskOld"}, "8383cbbf"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "jacketDiffuseOld2"}, "879f275e"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "bangsMaskOld2"}, "8e20c909"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "jacketNormalOld2"}, "a8e46264"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "bangsDiffuseOld"}, "b0e8646a"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "hairStrandOld2"}, "b5453395"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "propsNormalOld2"}, "ba2b09a1"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "eyeDiffuseOld"}, "c84b599c"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "eyeDiffuseOld2"}, "cb04a3d7"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "lowerMaskOld"}, "dd5dceaa"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "propsMaskOld2"}, "e45c9797"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "lowerNormalOld2"}, "ec6b0edc"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "hairMaskOld2"}, "f45cea79"},
        // LynaePeppermint
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "lowerDetail"}, "0fa3ab67"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "upperNormal"}, "14b3b873"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "pouchDetail"}, "15f5a1c4"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "lowerDiffuse"}, "16e48d10"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "bangsDiffuse"}, "180c8e8a"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "bangsStrand"}, "1dbd2313"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "hairMask"}, "34926f91"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "hairShadeRamp"}, "4644dbe8"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "pouchDiffuse"}, "46bb3c2d"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "upperMask"}, "4f2871af"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "bangsMask"}, "59324a0f"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "hairRamp"}, "5a750238"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "faceDiffuse"}, "6bc6b4c8"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "eyeIris"}, "6bf7a371"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "pouchNormal"}, "6f56f1a3"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "upperDetail"}, "7003edde"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "faceMask"}, "701b1015"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "jacketNormal"}, "9617b922"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "eyeDiffuse"}, "a004a399"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "jacketDetail"}, "a1fa0024"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "hairStrand"}, "a299690c"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "eyeMask"}, "a506a70d"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "lowerNormal"}, "b66b4c2a"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "faceMap"}, "bf5c5233"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "hairDiffuse"}, "c56aa503"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "jacketMask"}, "ca537274"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "jacketDiffuse"}, "cb051033"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "upperDiffuse"}, "e546902d"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "pouchMask"}, "ee1f2bc0"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "lowerMask"}, "fef651e2"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "pouchFoil"}, "00e3f13b"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "jacketFoil"}, "4bee4070"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "jacketNoise"}, "99527ecc"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "upperFoil"}, "9934ca23"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "lowerDiffuseOld"}, "2b8fb2f2"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "jacketMaskOld"}, "33594042"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "jacketDiffuseOld"}, "561382b1"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "upperMaskOld"}, "68a0988e"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "bangsDiffuseOld"}, "6b7842d9"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "lowerNormalOld"}, "73975da7"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "upperNormalOld"}, "a37e527f"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "upperDiffuseOld"}, "ad3621fc"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "hairDiffuseOld"}, "b7820acf"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "lowerMaskOld"}, "e3466a1e"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "jacketNormalOld"}, "fa1f94a9"},

        // ===== downloaded role hashes (kept by hand) =====
        // Lynae's filmFoil (a game texture the fix downloads)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "filmFoil"}, "74a761f5"},
        // Lynae's ramp (a game texture the fix downloads)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "ramp"}, "3a40da92"},
        // LynaePeppermint's ramp (a game texture the fix downloads)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "ramp"}, "82550cee"},
        // Changli's tattooFlow (a game texture the fix downloads)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Changli), "tattooFlow"}, "7a9915c5"},
        // Changli's tattooNoise (a game texture the fix downloads)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Changli), "tattooNoise"}, "30bf03f4"},
        // Changli's upperShared (a game texture the fix downloads)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Changli), "upperShared"}, "bb73967a"},
        // Changli's upperSubsurface (a game texture the fix downloads)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Changli), "upperSubsurface"}, "5c290276"},
        // ChangliNymph's sheerDetail (a game texture the fix downloads)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "sheerDetail"}, "24d13e57"},
        // ChangliNymph's sheerNoise (a game texture the fix downloads)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "sheerNoise"}, "308e6e5e"},
        // ChangliNymph's sheerRamp (a game texture the fix downloads)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "sheerRamp"}, "5c290276"},
        // ===== END: downloaded role hashes =====
        // ===== WuWa: Jinhsi and JinhsiBlossom (2026-10-27) =====
        // Jinhsi has ONE mesh generation (WWMI-Assets' Metadata.json identical from 1.3 on, and the 3.7 dump)
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "vb0"}, "243b7e59"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "cb4"}, "f02baf77"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "shapekey_offsets"}, "8fb7baf7"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "shapekey_scale"}, "4ae0a358"},
        // her waist pouch, a mesh of its own she draws in the overworld only (JinhsiBlossom -> Jinhsi's hiddenMeshes; read off the
        // 3.8 overworld dump, her model's hashes unmoved since 1.1)
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "waistPouch"}, "4570b426"},
        // JinhsiBlossom carries THREE (the lineage is the community wwmi_fix_23 hash_maps.json). 2.1: known from
        // mods only (JinhsiBlossom5 / 6), a narrower component 3
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "vb0"}, "493ff3b9"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "cb4"}, "f02baf77"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "shapekey_offsets"}, "2ebd42ac"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "shapekey_scale"}, "1f3fe8c7"},
        // JinhsiBlossom (2.2): WWMI-Assets' first JinshiSkin1, today's windows
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "vb0"}, "35f167aa"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "shapekey_offsets"}, "5c9d8190"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "shapekey_scale"}, "cbe0b3ad"},
        // JinhsiBlossom (2.3 on): rehashed, the same windows and shape-key hashes; the 3.7 frame dump binds it
        {{"2.3", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "vb0"}, "8a382bf1"},
        // Jinhsi's textures (WWMI-Assets' 2.7 hashes, the download folder Jinhsi/3_7): each role's asset hash, the hash the game
        // binds at Ultra High texture quality (<role>Live, JinhsiLiveHashes.json) and her older hashes most of her mods carry
        // (<role>Old..., JinhsiHashLineage.json; d7611a2e, a face mask several mods name, placed by its component tag and look)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "bangsDiffuse"}, "9d12b710"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "bangsStrand"}, "188f9150"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "bodyDiffuse"}, "88aafbc0"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "bodyMask"}, "ad5acbc4"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "bodyNormal"}, "5b14639e"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "eyeDiffuse"}, "439ed7f4"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "eyeHighlight"}, "2c771f75"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "eyeIris"}, "6bf7a371"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "eyeMask"}, "8383cbbf"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "faceDiffuse"}, "7031d19e"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "faceMask"}, "efd704d1"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "faceShadow"}, "6bf22197"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "hairDiffuse"}, "95034a03"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "hairMap"}, "d00f99ad"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "hairOutline"}, "d2715d43"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "hairStrand"}, "81bc8818"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "napeGlow"}, "913631e7"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "ramp"}, "e030eb83"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "skirtDiffuse"}, "e51f0115"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "skirtNormal"}, "829180c8"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "bangsDiffuseLive"}, "b0bedb6b"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "bangsStrandLive"}, "ea3281f1"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "bodyDiffuseLive"}, "c435fc2b"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "bodyMaskLive"}, "5b48c9c5"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "bodyNormalLive"}, "fee2b7db"},
        // (4.0: the game redrew this normal map, whose alpha now carries skin detail)
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Jinhsi), "bodyNormalLive"}, "0c35e2c5"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "eyeDiffuseLive"}, "8cf0eb6f"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "eyeMaskLive"}, "a506a70d"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "faceDiffuseLive"}, "b499688d"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "faceMaskLive"}, "df86edd8"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "hairDiffuseLive"}, "4314173b"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "hairMapLive"}, "0e679840"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "hairOutlineLive"}, "46715aa7"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "hairStrandLive"}, "401813e0"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "napeGlowLive"}, "ab9067bf"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "skirtDiffuseLive"}, "e4025b5f"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "skirtNormalLive"}, "323acfe7"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "bangsDiffuseOld"}, "4296f0e8"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "bangsStrandOld"}, "14ecacf3"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "bodyDiffuseOld"}, "911dca0f"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "bodyNormalOld"}, "21828bbd"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "bodyNormalOld2"}, "27036b65"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "eyeDiffuseOld"}, "354569e8"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "faceDiffuseOld"}, "3943dca3"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "faceMaskOld"}, "d7611a2e"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "hairDiffuseOld"}, "27f4ef91"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "hairMapOld"}, "e7191b19"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "hairOutlineOld"}, "7f025346"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "hairStrandOld"}, "e51cf6a4"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "napeGlowOld"}, "c864a274"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "skirtDiffuseOld"}, "64bbdb18"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Jinhsi), "skirtNormalOld"}, "70b95d89"},
        // JinhsiBlossom's textures (WWMI-Assets' 2.7 hashes, the download folder JinhsiBlossom/3_7): each role's asset hash, the
        // hash the game binds at Ultra High texture quality (<role>Live, JinhsiBlossomLiveHashes.json) and her older hashes
        // her mods carry (<role>Old: WWMI-Assets' renames, wwmiAssetLineage.py --folder JinshiSkin1; <role>Old2: a 2.1 mod's
        // file pixel-identical to today's, wwmiTextureFix.py on JinhsiBlossom5). The eye mask, the iris and the nape mark's
        // glow are Jinhsi's textures too
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "bangsDiffuse"}, "420bc474"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "bangsStrand"}, "83b787db"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "bodyDiffuse"}, "11c042bc"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "bodyMask"}, "3db825ca"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "bodyNormal"}, "94e015b4"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "dressDiffuse"}, "3973960b"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "dressNormal"}, "67787504"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "eyeDiffuse"}, "ec8277c1"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "eyeHighlight"}, "d3f918c9"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "eyeIris"}, "6bf7a371"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "eyeMask"}, "8383cbbf"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "faceDiffuse"}, "301efc44"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "faceMask"}, "697a05d5"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "faceShadow"}, "05c4ee5b"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "hairDiffuse"}, "2eb74e79"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "hairStrand"}, "44a33623"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "napeGlow"}, "913631e7"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "ramp"}, "bdfd2bb4"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "sheerDiffuse"}, "0cf861f8"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "sheerNormal"}, "35fc907b"},
        // the game's sheer noise her sheer skirt's shader dithers with (the same texture as ChangliNymph's)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "sheerNoise"}, "308e6e5e"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "bangsDiffuseLive"}, "e20f864a"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "bangsStrandLive"}, "08d30ea7"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "bodyDiffuseLive"}, "4d19d516"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "bodyMaskLive"}, "eac2c53a"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "bodyNormalLive"}, "c84c7caf"},
        // (4.0: the game redrew this normal map, whose alpha now carries skin detail)
        {{"4.0", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "bodyNormalLive"}, "d676f9a8"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "dressDiffuseLive"}, "98c553cf"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "dressNormalLive"}, "4909768a"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "eyeDiffuseLive"}, "1ddc1957"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "eyeMaskLive"}, "a506a70d"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "faceDiffuseLive"}, "13074157"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "faceMaskLive"}, "f73d7577"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "hairDiffuseLive"}, "52f8d8c1"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "hairStrandLive"}, "8a791cab"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "napeGlowLive"}, "ab9067bf"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "sheerDiffuseLive"}, "8a915c62"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "sheerNormalLive"}, "61645b16"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "bangsDiffuseOld"}, "ef3cbf99"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "bangsStrandOld"}, "f08bbd4e"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "bodyDiffuseOld"}, "5523c61b"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "bodyNormalOld"}, "d7753a6c"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "dressDiffuseOld"}, "ffe3eb56"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "dressNormalOld"}, "7fd16705"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "eyeDiffuseOld"}, "5a2462f9"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "faceDiffuseOld"}, "43d2d155"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "hairDiffuseOld"}, "1ccb4d01"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "hairStrandOld"}, "a12dd42b"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "napeGlowOld"}, "c864a274"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "sheerDiffuseOld"}, "9d116cf8"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "sheerNormalOld"}, "2fa7e169"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "bodyDiffuseOld2"}, "17f46e6f"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "bodyNormalOld2"}, "ec98aed8"},

        // ===== WuWa: Mornye and MornyePlush (2026-12-23) =====
        // Mornye (3.0 on): from MornyeMetadata.json (a WuWa 4.0 frame dump); mods made from January 2026 on carry the same hashes and windows, so she has had one mesh
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "vb0"}, "691e4f5f"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "cb4"}, "f02baf77"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "shapekey_offsets"}, "fd462f84"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "shapekey_scale"}, "fbbbfeab"},
        // MornyePlush (4.0): from MornyePlushMetadata.json (a WuWa 4.0 frame dump)
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "vb0"}, "ba8bd56f"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "cb4"}, "f02baf77"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "shapekey_offsets"}, "de81638d"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "shapekey_scale"}, "21678d01"},
        // Mornye's textures: the hashes the game binds at Ultra High texture quality (the 4.0 dump, the download folder Mornye/4_0), and the older
        // hashes her mods carry (<role>Old...), each placed by a mod's file pixel-identical to today's, or by its component and its author's file name
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsMask"}, "8702c624"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsDiffuse"}, "4ea9b46d"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsRamp"}, "9dd0b17b"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairNoise"}, "3d333e3d"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairShadeRamp"}, "ad56bec3"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsStrand"}, "8c40d6f2"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "ramp"}, "a8a53eb5"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairMask"}, "b58c000f"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairDiffuse"}, "de341944"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairRamp"}, "b9582d03"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairStrand"}, "422561fe"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "faceMask"}, "b2519abe"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "faceDiffuse"}, "e8e3da77"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "faceShadow"}, "03d1294f"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperNormal"}, "0bb1e433"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperMask"}, "73f1de8a"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperDetail"}, "fb7a0fd2"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperDiffuse"}, "76b6fe88"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "matcap"}, "4bee4070"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperGlow"}, "2dd3d65d"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperLines"}, "6e51f9dc"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilNormal"}, "e9ac4474"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilMask"}, "47708382"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilDiffuse"}, "89a5a60b"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "iridescence"}, "742c5c7b"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerNormal"}, "701f7bac"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerMask"}, "ccd4b666"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerDetail"}, "61d64305"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerDiffuse"}, "ad78bb96"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerGlow"}, "1c8c931e"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerFacets"}, "27216df6"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "sheerNoise"}, "308e6e5e"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "eyeIris"}, "c3b2fd1a"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "eyeMask"}, "20bb1b79"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "eyeShape"}, "a506a70d"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "eyeDiffuse"}, "80ee93bc"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "eyeHighlight"}, "3b7bb80a"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsNormal"}, "0d3ee66e"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsMask"}, "190d9e78"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsDetail"}, "f46e3fe6"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsDiffuse"}, "a2b39668"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsLines"}, "284cbc10"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsMaskOld"}, "435cc2ca"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsMaskOld2"}, "242b3c97"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsMaskOld3"}, "01540320"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsMaskOld4"}, "78cc5c56"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsMaskOld5"}, "d2d1925e"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsMaskOld6"}, "24cb5732"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsMaskOld7"}, "5487575a"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsDiffuseOld"}, "350db74d"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsDiffuseOld2"}, "448e8475"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsDiffuseOld3"}, "99d11a52"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsDiffuseOld4"}, "e861b34f"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsDiffuseOld5"}, "93f62a4a"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsDiffuseOld6"}, "babe8a04"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsDiffuseOld7"}, "7a74f7a7"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsStrandOld"}, "dc90fe92"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "bangsStrandOld2"}, "5a92790e"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairMaskOld"}, "7e69cd36"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairMaskOld2"}, "4249bbc8"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairMaskOld3"}, "33dac50b"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairMaskOld4"}, "ce711a61"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairMaskOld5"}, "9f7de295"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairDiffuseOld"}, "69fb6d9d"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairDiffuseOld2"}, "e5aaf214"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairDiffuseOld3"}, "38f56c33"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairDiffuseOld4"}, "c3da1acf"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairDiffuseOld5"}, "036b8763"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairDiffuseOld6"}, "600b0f77"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairDiffuseOld7"}, "26822d77"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairStrandOld"}, "ec17ddf3"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "hairNoiseOld"}, "4a490e85"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "faceMaskOld"}, "e9ec3443"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "faceDiffuseOld"}, "4d520209"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "faceDiffuseOld2"}, "82e6ec0c"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "faceDiffuseOld3"}, "6a39b823"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "faceDiffuseOld4"}, "fa58ac9c"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "faceDiffuseOld5"}, "f81f66ee"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "faceDiffuseOld6"}, "022b42e3"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "faceDiffuseOld7"}, "7ac504ba"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "faceDiffuseOld8"}, "dc6ff2be"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperNormalOld"}, "b864a3fa"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperNormalOld2"}, "37971681"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperNormalOld3"}, "653b3ddd"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperNormalOld4"}, "9a57d403"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperNormalOld5"}, "24ff0077"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperNormalOld6"}, "d6ee7a14"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperNormalOld7"}, "78ee566b"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperMaskOld"}, "05ad6976"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperMaskOld2"}, "169fb56c"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperMaskOld3"}, "d8f2f751"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperMaskOld4"}, "072842e1"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperMaskOld5"}, "aeae40ad"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperMaskOld6"}, "4ad4299c"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperDiffuseOld"}, "201f9795"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperDiffuseOld2"}, "ddc1d33d"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperDiffuseOld3"}, "fd4009b2"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperDiffuseOld4"}, "d4b685ff"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperDiffuseOld5"}, "12d2245a"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperDiffuseOld6"}, "abe960af"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperDiffuseOld7"}, "9bcfc515"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperDetailOld"}, "1596428b"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperDetailOld2"}, "262591f5"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperGlowOld"}, "75ce0c21"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperGlowOld2"}, "a8919206"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperGlowOld3"}, "b0692024"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperGlowOld4"}, "d3992a2a"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperGlowOld5"}, "f08c487a"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "upperLinesOld"}, "01ddcc63"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilNormalOld"}, "4979c5b0"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilNormalOld2"}, "75f3ce40"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilNormalOld3"}, "44eb0a02"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilNormalOld4"}, "deeb26e2"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilNormalOld5"}, "d6cdd4cf"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilNormalOld6"}, "7b8a9ab9"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilNormalOld7"}, "cc5e32f6"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilMaskOld"}, "078d4b06"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilMaskOld2"}, "08185ef1"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilMaskOld3"}, "483747da"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilMaskOld4"}, "da119917"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilMaskOld5"}, "aa17ec66"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilMaskOld6"}, "d5565d4f"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilDiffuseOld"}, "4b7131f7"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilDiffuseOld2"}, "adb701fd"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilDiffuseOld3"}, "2bc4326d"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilDiffuseOld4"}, "d98f27f4"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilDiffuseOld5"}, "4ba9f939"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilDiffuseOld6"}, "1110df65"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "veilDiffuseOld7"}, "1b8378c6"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerNormalOld"}, "1557244b"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerNormalOld2"}, "f2768109"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerNormalOld3"}, "6d7798f8"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerNormalOld4"}, "c808ba6c"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerNormalOld5"}, "4e32c219"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerNormalOld6"}, "ad40e58b"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerMaskOld"}, "2bf9506c"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerMaskOld2"}, "2a6aa36b"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerMaskOld3"}, "cf04c438"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerMaskOld4"}, "f6a6ce4b"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerMaskOld5"}, "118b2841"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerMaskOld6"}, "23db69a5"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerDiffuseOld"}, "d5e47035"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerDiffuseOld2"}, "3ea68ef7"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerDiffuseOld3"}, "08bbee12"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerDiffuseOld4"}, "bba349e7"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerDiffuseOld5"}, "0ba56ddf"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerDiffuseOld6"}, "702725b1"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerGlowOld"}, "afacbd93"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerGlowOld2"}, "1e7c100d"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "lowerFacetsOld"}, "c64dda5f"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "eyeIrisOld"}, "8e65d75a"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "eyeIrisOld2"}, "345146b8"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "eyeMaskOld"}, "ee161660"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "eyeShapeOld"}, "8383cbbf"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "eyeDiffuseOld"}, "84a341b4"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "eyeDiffuseOld2"}, "2d26a8fe"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "eyeDiffuseOld3"}, "58117cf1"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "eyeDiffuseOld4"}, "9ba94d87"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "eyeDiffuseOld5"}, "ca37a23c"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "eyeDiffuseOld6"}, "cbda015e"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsNormalOld"}, "21da94eb"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsNormalOld2"}, "1b14a741"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsNormalOld3"}, "5fc86ae3"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsNormalOld4"}, "fc850acc"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsNormalOld5"}, "8e14be18"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsNormalOld6"}, "d0617849"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsMaskOld"}, "5bd6d2d0"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsMaskOld2"}, "86894cf7"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsMaskOld3"}, "afbe6b7a"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsMaskOld4"}, "b00ffd73"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsMaskOld5"}, "c452005f"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsDetailOld"}, "2931a1c1"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsDetailOld2"}, "ec6993a9"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsDiffuseOld"}, "45658d90"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsDiffuseOld2"}, "492ed778"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsDiffuseOld3"}, "9081fb54"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsDiffuseOld4"}, "983a13b7"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsDiffuseOld5"}, "3cac1ec4"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsDiffuseOld6"}, "7fec084f"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "propsDiffuseOld7"}, "7b258721"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "matcapOld"}, "1320a071"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "matcapOld2"}, "e5df00a8"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "iridescenceOld"}, "21f813ba"},
        // MornyePlush's textures (the 4.0 dump, the download folder MornyePlush/4_0)
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "bangsMask"}, "8702c624"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "bangsDiffuse"}, "163a8b2d"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "bangsRamp"}, "9dd0b17b"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "hairNoise"}, "3d333e3d"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "hairShadeRamp"}, "ad56bec3"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "bangsStrand"}, "8c40d6f2"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "hairRowRamp"}, "a8a53eb5"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "hairMask"}, "2ee8a839"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "hairDiffuse"}, "b91fa3b9"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "hairRamp"}, "e3565f5a"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "hairStrand"}, "5d1b01b0"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "faceMask"}, "a4e47c5a"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "faceDiffuse"}, "3a89e9be"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "ramp"}, "840a78d6"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "faceShadow"}, "03d1294f"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "upperDetail"}, "2c49df5b"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "upperMask"}, "588dab8e"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "sparkle"}, "7a3b35a7"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "foil"}, "d134b2cc"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "upperNormal"}, "d61bef68"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "upperDiffuse"}, "e1ee87e6"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "matcap"}, "4bee4070"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "upperFur"}, "2a41ff4b"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "sheerNoise"}, "308e6e5e"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "lowerDetail"}, "ab5b6718"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "lowerMask"}, "c814f835"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "lowerCells"}, "29fbcb4d"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "lowerFlow"}, "128b501b"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "lowerNormal"}, "c395d43d"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "lowerDiffuse"}, "4f125bfb"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "lowerCloud"}, "dc10a079"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "coatDetail"}, "b9b7bb25"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "coatMask"}, "00b3213c"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "coatNormal"}, "ca60e636"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "coatDiffuse"}, "014d8c64"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "coatNoise"}, "5d2a33f1"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "coatGlow"}, "c56e3342"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "stockingNormal"}, "a5b1ae8f"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "stockingMask"}, "6833b08e"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "stockingDiffuse"}, "dc43aacb"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "iridescence"}, "742c5c7b"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "stockingSnow"}, "d606ece2"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "eyeIris"}, "c3b2fd1a"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "eyeMask"}, "6bf7a371"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "eyeShape"}, "a506a70d"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "eyeDiffuse"}, "80ee93bc"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "eyeHighlight"}, "3b7bb80a"},
    };
    return rows;
}

}
}
