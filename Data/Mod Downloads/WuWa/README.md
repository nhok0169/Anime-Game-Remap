# Mod Downloads: Wuthering Waves

The download assets of the Wuthering Waves characters, one folder per character and one subfolder
per game version, the same arrangement as [`../GI`](../GI) --- but a WWMI character is one mesh with
per-component draw ranges rather than one buffer set per object, so the files differ in shape:

| file | what it is |
| --- | --- |
| `<Name>Index.buf` | the whole mesh's index buffer, `R32_UINT`, stride 12; each component is a range of it (`<Name>Metadata.json`'s `index_offset` / `index_count`, the library's `Indices` / `IndexCounts`) |
| `<Name>Position.buf` | positions, `R32G32B32_FLOAT`, stride 12 |
| `<Name>Blend.buf` | the merged-skeleton blend: four `R8` bone indices then four `R8` weights, 8 bytes a vertex, in the space every component's `vg_map` maps into (see the VGRemaps guide's WuWa section) |
| `<Name>Vector.buf` | normal + tangent, `R8G8B8A8_SNORM` x 2, stride 8 |
| `<Name>Color.buf` | vertex colour, `R8G8B8A8_UNORM`, stride 4 |
| `<Name>Texcoord.buf` | four `R16G16_FLOAT` UV sets, stride 16 |
| `<Name>ShapeKeyOffset.buf`, `...VertexId.buf`, `...VertexOffset.buf` | the sparse shape keys, rebuilt from the dump (`wwmiIdentityMod.py`) |
| `<Name>BlendRemapVertexVG.buf`, `...Forward.buf`, `...Reverse.buf` | only for a character whose merged skeleton passes 256 bones (Chisa: 420), which the 8-bit `Blend.buf` cannot index: every vertex's full bone ids as `R16_UINT`, and per remapped component 512 `uint16` local -> merged / merged -> local -- WWMI's blend remap, exactly as WWMI Tools writes it; `Blend.buf` then holds the ids truncated to 8 bits. A character with eight weights a vertex (Chisa, Augusta) has a 16-byte `Blend.buf` |
| `<Name>Texture<hash>.dds` | every texture the asset ships, named by the hash the game binds it under -- which is how a WWMI mod names them too (`Components-0-1 t=<hash>.dds`) and how the prototype's role table keys them |
| `<Name>/<Name>HashLineage.json` (beside the version folders) | the character's OLDER texture hashes -> the hash the game binds today, each pair measured by pixels (Sanhua's from mods, SanhuaExorcist's out of WWMI-Assets' git history). What `wwmiTextureFix.py --maps` and the remap prototypes' role tables read to place a REPAINTED texture of a mod exported for an older game version, which no pixel match can |
| `<Name>Metadata.json`, `<Name>TextureUsage.json` | the asset's own manifests: the components, their windows, `vg_offset` / `vg_count` / `vg_map`, the shape-key hashes and checksum; and per component, per `ps-t` slot, which texture hash the dump saw bound and under which shaders |

The buffers are the character's **identity mod** (`Tools/Misc/Prototypes/wwmiIdentityMod.py` over
`WWMI-Assets/PlayerCharacterData/<Name>`), byte for byte: the same files shown in game as
`WWMI/SanhuaIdentity` (clean on Sanhua, 2026-09-19). There is no golden to rebuild here as there is
for the GI folders; the proof of a new folder is that its identity mod renders on its own character.
`Tools/Misc/Prototypes/wwmiDownloadFolder.py` writes a folder from an asset folder, and `--check`
compares against a shipped one (both Sanhua folders reproduce exactly).

`Chisa/2_8` and `ChisaParfait/3_5` (2026-09-20) are the first folders built this way, and Chisa is
the first character here whose merged skeleton (420 bones) needs the blend remap buffers.

**WUTHERING WAVES 3.7 MOVED ONE OF THE FOUR, AND THE OTHER THREE ARE UNTOUCHED (2026-09-30).** The
game updated its model system at 3.7 and every mod stopped matching, which reads like a rehash of
everything. Re-dumped and rebuilt, it is not:

| character | at 3.7 |
| --- | --- |
| `Chisa` | **unchanged**. All 12 buffers, `Metadata.json` and every texture byte-identical to `2_8`; `vb0` still `afa1587c` |
| `Sanhua` | **unchanged**. All 9 buffers and `Metadata.json` byte-identical to `2_5`; `vb0` still `33e4890f` |
| `SanhuaExorcist` | **unchanged**. All 9 buffers and `Metadata.json` byte-identical to `2_5`; `vb0` still `b101dcf3` |
| `ChisaParfait` | **moved**: `vb0` `e611d493` -> `95ecef77`, and `Position` / `Texcoord` / `Color` / `ShapeKeyVertexOffset` carry small edits (0.2 - 1.4% of their bytes, every count and offset the same). `Index`, `Blend`, `Vector`, `ShapeKeyOffset` and `ShapeKeyVertexId` are byte-identical, all 27 of her textures are byte-identical under the SAME hashes, and `cb4`, `shapekey_offsets` (`57bb099f`) and `shapekey_scale` (`9c738856`) are unchanged too -- so exactly one hash row moves. `ChisaParfait/3_7` is that folder, with six more textures the 3.5 dump never caught (`327bfd4a`, `50bb611a`, `90adf0cf`, `bb73967a`, `c7c8e963`, `eac20ee2` -- the face, eye and prop passes' `ps-t0`-`ps-t4`) |

Three shipped folders reproduced byte for byte from fresh 3.7 dumps is a stronger proof of the
pipeline than the usual one-character `--check`, and it is what makes `3_7` trustworthy. `3_7` was
then verified a SECOND way, against the dump's own bytes rather than the extractor that built it
(Creating Remaps' "Proving a NEW download folder"): 3DMigoto writes each bound buffer whole, and
`Position`, `Vector`, `Color`, `Texcoord` and `Index` are byte-identical to the slots the 27 draws
of `vb0=95ecef77` bound (`vb0`, `vb1=d3e7581e`, `vb3=ee32541e`, `vb2=c21e0513`, `ib=65023833`).
`Blend.buf` is deliberately not one of them -- the extractor rewrites each component's local bone
ids into the merged skeleton, so 47.7% of its bytes differ from the raw `vb4` -- and the three shape
key buffers are rebuilt sparse. No `HashLineage.json` is written beside `3_7`: every texture hash it
would record is the one `3_5`'s already does, and `HashData.cpp`'s 3.5 rows still cite that file.

**A character WWMI-Assets does not have** (Chisa, ChisaParfait, 2026-09-19) gets its asset folder
from a frame dump: `Tools/Misc/Prototypes/wwmiExtractDump.py` runs WWMI Tools' own extractor on it.
The geometry that comes out is exact -- run on the Sanhua and SanhuaExorcist dumps it reproduces
WWMI-Assets and both shipped folders' buffers byte for byte, and the Chisa and ChisaParfait identity
mods built from their dumps render correctly in game (Chisa through the blend remap). **The textures are not**: a dump holds
each texture in whatever streaming state it was drawn in, and 3DMigoto rehashes a texture as its mips
load, so the dump's hashes are the partly-loaded ones. **Dump with the game's LOD bias at its
MAXIMUM** (`ImageDetail` in `Client/Saved/LocalStorage/LocalStorage.db`, set from the in-game menu --
the launcher's own switch is overwritten by the game at startup): at the default `0` every character
texture is 512 x 512 however close the camera is. **The top of that scale is not a fixed number**:
it was `3` ("Ultra High") on 2026-09-20 and is `2` ("High") at 3.7, where the menu's right arrow
greys out -- so read the value the menu will actually accept rather than looking for a named option,
and confirm by the extracted sizes (at `2`, ChisaParfait's set comes out 19 x 2048, 3 x 1024,
12 x 512, matching every size `3_5` shipped). **And take the dump from the CHARACTER MENU, not the
overworld** -- see the Game View guide: an overworld dump of one character at 3.7 was 36857 files and
9.8 GB, Unreal's watchdog killed the game, and WWMI Tools' extractor aborted on an unrelated NPC
whose skeleton buffer was short, naming neither the object nor its hash. Check the extracted `.dds` sizes before shipping
them, and read the extractor's warnings -- a dump whose `cb4_hash` comes back empty has bone counts
that are not the character's. **Take every mod of that character out of `Mods` before dumping**: with
her own identity mod installed, ChisaParfait extracted as a 929-slot skeleton (against 264) with the
MOD's textures under the mod's hashes, every time, and nothing reported an error. See the VGRemaps
guide.

**`Lynae/3_7` and `LynaePeppermint/3_7` (2026-10-04)** come from two character-menu dumps at 3.7 with
LOD bias `2` (High, the menu's maximum), no Lynae mod installed: `FrameAnalysis-Lynae-2026-10-04-232242`
(original outfit) and `FrameAnalysis-LynaePeppermint-2026-10-04-232459` (the Peppermint outfit's
preview in Resonator Outfits, which works for an outfit the account does not own).

| character | `vb0` | components | merged skeleton | blend remap | textures |
| --- | --- | --- | --- | --- | --- |
| `Lynae` | `7e400733` (`ib` `27e35645`) | 8, 75828 vertices | 401 slots, highest bone 366 | components 4, 5, 6 | 26: 17 x 2048, 3 x 1024, 6 x 512 |
| `LynaePeppermint` | `ebbfa346` (`ib` `b41c509e`) | 8, 71603 vertices | 315 slots, highest bone 310 | components 4, 6 | 27: 13 x 2048, 7 x 1024, 7 x 512 |

Both are eight-weight characters (16-byte `Blend.buf`), and both shape-key checksums match their
`Metadata.json` (2020 and 4892). **Lynae's extraction needed `wwmiExtractDump.py --only`**: the addon
aborted with `components CB4 hash mismatch for object 7e400733`, because her component 6 (indices
301470+) is drawn twice in a pass that binds the SCENE's `vs-cb4` (`4785ce09`) as well as four times
with her own (`f02baf77`), and the addon keeps one draw per component. `--only` drops a kept object's
draws that bind a minority `cb4` (calls `000045`, `000046` here) and every other object's draws. It was
proved by re-extracting `ChisaParfait/3_7` from its own 3.7 dump with `--only 95ecef77`: `--check`
reports 44 identical, 0 differ. Both new folders were then verified against the dumps' own bytes by
`wwmiCheckDownload.py`: `Position`, `Vector`, `Color`, `Texcoord` and `Index` are byte-identical to
the slots their draws bound (Lynae `vb1=086b1dc5`, `vb2=5b48efca`, `vb3=483b3ebd`; LynaePeppermint
`vb1=41d28b52`, `vb2=25beb1d7`, `vb3=cfc48cd0`), 0 unexplained.

**Fourteen textures were added on 2026-10-05**, because the addon keeps only the textures it can read
out of the dump and 3DMigoto's default `jps_dds` writes an uncompressed texture as a lossy `.jpg`
preview. Every one of them is a texture a draw of the character SETS, and the fix needs it as a
fallback download: the clothing passes' `ps-t2` detail / id maps (`R8_UNORM`, a small integer code per
texel -- a `.jpg` moves the codes), the hair passes' ramps, the face pass's own maps. Taken from two
more character-menu dumps with `analyse_options = dump_tex dds` (`FrameAnalysis-LynaeTexDDS-2026-10-05-160356`,
`FrameAnalysis-LynaePeppermintTexDDS-2026-10-05-160859`, about 14 GB each), each file a byte copy of
the dump's `.dds` like the 53 before it (`179ec8b9` checked identical across the two dumps):

| character | added | what |
| --- | --- | --- |
| `Lynae` | `c5784ddf`, `950acc22`, `6d5f71f9`, `c49bec43` | `ps-t2` detail maps of components 3, 4, 5, 6 (`R8_UNORM`) |
| | `694d3d7f`, `d7c56e9e` | the hair pass's `ps-t2` and `ps-t4` ramps |
| | `e28662e9` | the face pass's `ps-t0` mask |
| `LynaePeppermint` | `7003edde`, `0fa3ab67`, `15f5a1c4` | `ps-t2` detail maps of slots 3, 4, 5 (`R8_UNORM`) |
| | `a1fa0024` | slot 6's detail map, which its shader reads at `ps-t3` |
| | `5a750238`, `4644dbe8` | the hair pass's `ps-t2` and `ps-t4` ramps |
| | `bf5c5233` | the face pass's `ps-t1` map (`R8_UNORM`) |

The `R8_UNORM` ones are legacy 8-bit luminance `.dds` files, which `TextureFile` cannot decode yet
(`hasImage` stays false). A fix only fetches and binds them, so nothing here needs the decode.

**`LynaePeppermint/4_0` (2026-12-22)** is her model since WuWa 4.0, the only one of the ten characters' that update moved
(every other `vb0`, index range and shape-key hash is unchanged). It comes from a character-menu dump at 4.0,
`FrameAnalysis-Full40LynaePeppermint-2026-12-22-174540`; `wwmiCheckDownload.py` finds the five geometry buffers byte-identical
to the slots the draws bound (`vb1=aa3741bc`, `vb2=fb2dfbad`, `vb3=332f8b07`, `ib=f22d6f27`), 0 unexplained. `vb0` is
`67364e36`, `shapekey_offsets` `12e1d5da`, `shapekey_scale` `16368ef1`; one vertex fewer (71602), the index ranges the
same. **Its merged skeleton is renumbered**: 129 - 157 moved down by one and 159 - 182 by two, so a 3.7 blend on it (or a 4.0
one on the old rows) deforms -- `VGRemapData.cpp` has the renumbering. It holds no textures: hers did not change, so a fix
still fetches them from `3_7`, the folder of their hash rows.

**`Changli/3_7` and `ChangliNymph/3_7` (2026-10-20)** are WWMI-Assets' `Changli` and `ChangliSkin1` (the
Laurel Nymph outfit, both last updated there at 2.7), built by `wwmiDownloadFolder.py`, and proved current
against two character-menu dumps at WuWa 3.7.1 with LOD bias `2` and no Changli mod installed:
`FrameAnalysis-Changli-2026-10-20-111723` (Light of Embers, the original outfit) and
`FrameAnalysis-ChangliNymph-2026-10-20-111534` (the Laurel Nymph card selected in Resonator Outfits). Neither
character moved since 2.7: WWMI Tools' extraction of each dump (`wwmiExtractDump.py --only <vb0>`) rebuilds
every buffer and `Metadata.json` byte-identical to the asset build (`--check`: 13 identical each), and
`wwmiCheckDownload.py` finds `Position`, `Vector`, `Color`, `Texcoord` and `Index` among the slots the draws
bound, 0 unexplained.

| character | `vb0` | `ib` | components | merged skeleton | blend remap | weights |
| --- | --- | --- | --- | --- | --- | --- |
| `Changli` | `d14bed8b` | `a1a9a522` (`R32_UINT`) | 8, 69691 vertices | 281 slots, highest bone 275 | component 5 | 4 (8-byte `Blend.buf`) |
| `ChangliNymph` | `acbfcfec` | `d575b68d` (**`R16_UINT`**) | 8, 64753 vertices | 264 slots, highest bone 263 | component 7 | 8 (16-byte `Blend.buf`) |

Both bind skeleton `cb4` `f02baf77`, and both shape-key checksums match `Metadata.json` (2156 and 1863).
**ChangliNymph is the first WuWa character under 65536 vertices**, so the game draws her with a 16-bit
index buffer while `Index.buf` here is `R32_UINT` like every other folder; `wwmiCheckDownload.py` compares
such a slot widened now (it reported a false FAIL before).

**The textures are WWMI-Assets' (full size, every one of them), under the asset hashes**, the Sanhua shape.
At LOD bias `2` the game binds different "live" hashes for the same pixels; `<Name>LiveHashes.json` beside
the version folder maps each asset hash to the live one, paired by pixel correlation off the dumps (22 of
Changli's 24, 20 of ChangliNymph's 21 -- the file's `_` says which are missing and why). **Changli4** is
the one installed mod already written against the live hashes. Added beside them, each a byte copy of the
dump's own `.dds`, are the textures the characters' draws bind that the asset repo lacks and no other
character's dump (Lynae, LynaePeppermint, Sanhua, SanhuaExorcist, Chisa, ChisaParfait) binds:

| character | added | what |
| --- | --- | --- |
| both | `5c290276` | the 512 x 25 `B8G8R8A8_UNORM_SRGB` subsurface lookup nearly every pass of hers binds, somewhere in `ps-t3` - `ps-t7` (Chisa's is `06790f7e`); 3DMigoto writes it as a `.jpg` by default, so it came from a third dump with `analyse_options = dump_tex dds`, `FrameAnalysis-ChangliNymphTexDDS-2026-10-20-112231` |
| both | `9bb3b36e` | a small `ps-t1` map of the `021a95ef` / `72870d1a` passes, under the extractor's 256 KB floor |
| `Changli` | `5a9f3650`, `48e4d268` | `ps-t0` of the `705575a2` / `8303f2e4` and `f8c96a27` passes |
| | `dd9d28ce` | the eye pass's (`e04f4df8`) `ps-t1` |
| | `2ce995ee` | `ps-t4` of the `7f639abb` / `9d4c7d96` body passes |
| `ChangliNymph` | `24d13e57` | `ps-t2` of most of her passes |
| | `a32859fe` | the eye pass's `ps-t1` |
| | `b4ef021f` | component 4's `ps-t1` at 3.7, which **replaced** the asset's `c4daa4c2` (a different texture, not a rehash: red channel 0.89 correlated). The asset file stays for mods that reference it |

`c0f0b1e1` and `e047ea9c` (Changli, `BC1_UNORM_SRGB`) are bound by no draw of the character-menu frame;
they are kept from the asset repo with no live hash.

**`Jinhsi/3_7` and `JinhsiBlossom/3_7` (2026-10-27)** are WWMI-Assets' `Jinshi` and `JinshiSkin1` (the
Peach Blossom outfit, both last updated there at 2.7), built by `wwmiDownloadFolder.py`, and proved current
against two character-menu dumps at WuWa 3.7 with LOD bias `2` and no Jinhsi mod installed:
`FrameAnalysis-Jinhsi-2026-10-27-133822` (Abyssal Ascension, the original outfit's card selected in Resonator
Outfits) and `FrameAnalysis-JinhsiBlossom-2026-10-27-133642` (Peach Blossom, worn). Neither moved since 2.7: WWMI
Tools' extraction of each dump (`wwmiExtractDump.py --only <vb0>`) rebuilds every buffer and `Metadata.json`
byte-identical to the asset build (`--check`: 10 and 13 identical; only `TextureUsage.json` differs, since it
lists the dump's live texture hashes), and `wwmiCheckDownload.py` finds `Position`, `Vector`, `Color`, `Texcoord`
and `Index` among the slots the draws bound, 0 unexplained.

| character | `vb0` | `ib` | components | merged skeleton | blend remap | weights |
| --- | --- | --- | --- | --- | --- | --- |
| `Jinhsi` | `243b7e59` (`vb1=27b2df39`, `vb2=38d81542`, `vb3=d91bd7da`) | `db58ef4b` (**`R16_UINT`**) | 7, 40662 vertices | highest bone 199 | none | 4 (8-byte `Blend.buf`) |
| `JinhsiBlossom` | `8a382bf1` (`vb1=8a5388df`, `vb2=3aac2773`, `vb3=f556f29b`) | `8d54e846` (`R32_UINT`) | 8, 65604 vertices | highest bone 307 | components 4, 7 | 4 (8-byte `Blend.buf`) |

Both bind skeleton `cb4` `f02baf77` (as Changli does), and both shape-key checksums match `Metadata.json` (2305
and 2010). The textures are WWMI-Assets' under the asset hashes; `<Name>LiveHashes.json` beside the version folder
maps each to the live hash the game binds at LOD bias `2`, paired by pixel correlation off those dumps (all 16 of
Jinhsi's, all 17 of JinhsiBlossom's; the file's `_` notes the one weaker pair). Added beside them, each a byte copy
of a `dump_tex dds` dump's `.dds` (`FrameAnalysis-JinhsiTexDDS-2026-10-27-134230`,
`FrameAnalysis-JinhsiBlossomTexDDS-2026-10-27-134443`), are the textures the characters' draws bind that the asset
repo lacks and no other character's dump (Changli, ChangliNymph, Lynae, LynaePeppermint, Sanhua, SanhuaExorcist,
Chisa, ChisaParfait) binds:

| character | added | what |
| --- | --- | --- |
| `Jinhsi` | `e030eb83` | the 512 x 25 subsurface lookup most of her passes bind at `ps-t2` - `ps-t4` (a `.jpg` in a default dump) |
| | `2c771f75` | the eye pass's (`e04f4df8`) `ps-t1`, under the extractor's 256 KB floor |
| | `6bf22197` | a small `ps-t1` map of the `021a95ef` pass |
| `JinhsiBlossom` | `bdfd2bb4` | her 512 x 25 subsurface lookup, `ps-t3` / `ps-t4` |
| | `d3f918c9` | the eye pass's (`e04f4df8`) `ps-t1` |
| | `05c4ee5b` | a small `ps-t1` map of the `021a95ef` pass |

**`Zani/4_0` and `ZaniDowntown/4_0` (2026-12-23)** -- ZaniDowntown is the Downtown Repose outfit -- come from frame dumps at
WuWa 4.0 with LOD bias `2` and no Zani mod installed. **Zani is the first WuWa character here drawn from SEVERAL models**: the
character menu draws one whole mesh, the overworld a torso and a pair of legs, each with its own `vb0`, and her Resonance
Liberation swaps in another torso. Each model has its own buffers, prefixed by its name:

| model | `vb0` | `ib` | components | merged skeleton | weights | status |
| --- | --- | --- | --- | --- | --- | --- |
| `Zani` (menu) | `3d7098cb` | `3a2a0c93` (`R16_UINT`) | 7, 37939 vertices | highest bone 251 | 4 | here |
| `ZaniTorso` (overworld) | `616f86d7` | `465455e0` (`R16_UINT`) | 4, 27772 vertices | highest bone 194 | 4 | here |
| `ZaniLegs` (overworld) | `c99c5635` | `372f611b` (`R16_UINT`) | 3, 10165 vertices | highest bone 56 | 4 | here |
| `ZaniTorsoLiberation` | `dbc0a3d1` | `385e9a96` (`R16_UINT`) | 4, 29925 vertices | highest bone 249 | 8 | here |
| `ZaniDowntown` (menu) | `2737b653` | `19ccadc1` (`R32_UINT`) | 8, 74918 vertices | highest bone 221 | 8 | here |
| ZaniDowntown's overworld torso, legs, Liberation torso | `b1b33d74`, `b3820c07`, `f401cdcf` | | 5, 3, 5 | | | **missing**: needs an account that owns the outfit (hashes read off a mod) |

All bind skeleton `cb4` `f02baf77`, and none needs the blend remap. The dumps are `FrameAnalysis-Menu40Zani-2026-12-23-031132`,
`FrameAnalysis-Menu40ZaniDowntown-2026-12-23-031031` (the outfit's preview in Resonator Outfits) and
`FrameAnalysis-World40ZaniB-2026-12-23-031917`; the last dumped only her own draws, through `analyse_options` in
`TextureOverride` / `ShaderOverride` sections, so an overworld dump stayed at 1.3 GB and did not hang the game. The Liberation torso
(`FrameAnalysis-2026-12-23-053313`) and the legs with their shape keys running (`-053222`) were dumped the same way in her Resonance
Liberation tutorial, where the ultimate is ready at once.
`wwmiCheckDownload.py` finds `Position`, `Vector`, `Color`, `Texcoord` and `Index` of all five among the slots the draws bound, 0
unexplained. Zani's menu buffers and `Metadata.json` are also byte-identical to WWMI-Assets' `ZaniArchive` (2.7).

- **Her legs' shape keys ran in her Liberation** (`85dd5748` / `fded94c3`) and not while she stood idle. Two models with shape keys in
  one frame confuse WWMI Tools' extractor: the second one's reads the first one's buffers (`IndexError`). Use a dump where the wanted
  model's dispatch comes first.
- **The Liberation torso has its own textures**, at the size the overworld streamed: 1024 x 1024 or less, where the asset's are mostly
  2048 x 2048. Against WWMI-Assets' own copy (`ZaniTorsoLiberation`, removed from its `PlayerCharacterData` since, in its git history)
  the mesh differs in vertex colours only and 64 x 64 thumbnails match under 2 of 255: `3c1567ae` -> `0b8803ea`, `c28372b3` ->
  `4f72c012`, `f005294b` -> `580f5fa2`, `c235c6a7` -> `742c5c7b`, `4fb245db` -> `7d7c6edb`, `5261a986` -> `97c6f45a`, `ac0a77cf` ->
  `a98669ce`, `34774f22` -> `c6452fb0` (asset hash -> 4.0 overworld hash). It also binds `bb73967a`, which is under `Zani`.
- **The overworld parts are the menu mesh's components**: legs = 2, 4, 6 with identical positions; torso = 0, 1, 3, 5 within
  0.00005 units (component 1 has two vertices fewer). Their textures are not repeated here: the overworld binds the same art at
  half the size, under other hashes. The one exception is `ZaniLegsTexture7576372b`, the red art her last component takes in her
  Liberation in place of `5a073662`.
- **The textures are the 4.0 dump's, under the hashes the game binds**, not WWMI-Assets' (two of those no longer quite match);
  `ZaniLiveHashes.json` maps the asset hashes. Added past the extractor's own set, byte copies of a `dump_tex dds` dump's files,
  are those no other character's dump binds: `358cb48c` (Zani) and `6594e301` (ZaniDowntown), their 512 x 25 subsurface lookups;
  `23b99a44` and `7d7e5763` (both); `2a41ff4b` and `7a3b35a7` (ZaniDowntown).

**`Hiyuki/4_0` and `HiyukiNoire/4_0` (2026-12-23)** (Soundless Prayer, her original outfit, and Lune Noire). WWMI-Assets
has neither, so both come from character-menu dumps at WuWa 4.0 with LOD bias `2`, no Hiyuki mod and no RabbitFX
loaded: `FrameAnalysis-Hiyuki40Menu-2026-12-23-041705` and `FrameAnalysis-HiyukiNoire40Menu-2026-12-23-040900`
(each outfit's card selected in Resonator Outfits), extracted with `wwmiExtractDump.py --only <vb0>`.
`wwmiCheckDownload.py` finds `Position`, `Vector`, `Color`, `Texcoord` and `Index` among the slots the draws bound, 0
unexplained.

| character | `vb0` | `ib` | components | merged skeleton | blend remap | weights |
| --- | --- | --- | --- | --- | --- | --- |
| `Hiyuki` | `91cff509` (`vb1=34d6b3a7`, `vb2=962731b5`, `vb3=e32b087a`) | `747112b3` (`R32_UINT`) | 7, 86322 vertices | 379 slots, highest bone 353 | components 4, 5 | 8 (16-byte `Blend.buf`) |
| `HiyukiNoire` | `150e8122` (`vb1=e090e02a`, `vb2=0e622b5b`, `vb3=5b3002bd`) | `266090fa` (**`R16_UINT`**) | 8, 65511 vertices | 390 slots, highest bone 380 | components 4, 5, 6 | 8 (16-byte `Blend.buf`) |

Both bind skeleton `cb4` `f02baf77`. **They are the first folders here with TWO BATCHES of shape keys** (161 keys each,
past the 128 slots of one). The game dispatches its shape key loader once per batch over the same buffers, and each
batch has 128 offsets of its own, counted from 0. So `<Name>ShapeKeyOffset.buf` is 1024 bytes rather than 512 (batch 0's
128 offsets, then batch 1's), the layout WWMI Tools 1.9.4 writes into a mod, and `<Name>Metadata.json`'s `shapekeys` has
a `batches` list; its `checksum` and `dispatch_y` are batch 0's.

| character | batch | checksum | `dispatch_y` | first entry | entries |
| --- | --- | --- | --- | --- | --- |
| `Hiyuki` | 0 / 1 | 926 / 825 | 1644 / 542 | 0 / 52582 | 52582 / 17340 |
| `HiyukiNoire` | 0 / 1 | 4638 / 4713 | 1687 / 479 | 0 / 53956 | 53956 / 15317 |

Hiyuki's numbers are the ones real mods of hers declare (`shapekey_checksum_batch0`, ...), and every key of both was
compared with the game's raw loader buffers (`cs-t0`, `cs-t1`): 0 differ.

The textures are the dumps', under the hashes the game binds at LOD bias `2`. Beside the extractor's (22 and 23, each
identical in a second dump of the same outfit) are the ones it leaves out for being small or written as a `.jpg`, each a
byte copy of a `dump_tex dds` dump's `.dds` (`FrameAnalysis-Hiyuki40TexDDS-2026-12-23-042014`,
`FrameAnalysis-HiyukiNoire40TexDDSb-2026-12-23-042328`). Every one is set by a draw of the character:

| character | added | what |
| --- | --- | --- |
| both | `30bf03f4`, `7a9915c5` | `ps-t6` / `ps-t5` maps of Hiyuki's component 4 and the skin's 6 |
| | `4eaa9816` | `ps-t3` of the component 1 pass |
| | `2d7c5726`, `b0f668d2` | the last component's `ps-t0`, and component 2's `ps-t1` |
| `Hiyuki` | `88cf890d`, `d683f054`, `d74a92b4` | the 2048 x 2048 8-bit `ps-t2` maps of components 3, 4, 5 |
| | `4153da70`, `12bfce6f`, `5e57f594` | `ps-t2` of components 0 and 1, and component 1's 512 x 4 `ps-t4` |
| | `19beda7b` | the 512 x 25 subsurface lookup |
| | `8c3518c5` | component 6's `ps-t1` |
| `HiyukiNoire` | `879eb40e`, `71028248`, `68098441` | the 2048 x 2048 8-bit `ps-t2` maps of components 3, 4, and 5 with 6 |
| | `25b1565e`, `2f703a04`, `bea51129` | `ps-t2` of components 0 and 1, and component 1's 512 x 4 `ps-t4` |
| | `5c290276` | the 512 x 25 subsurface lookup, the one Changli binds |
| | `031bd594` | a 256 x 256 map of components 3 and 6 |
| | `8f4cd91d`, `f0fdf572` | component 7's two `ps-t1` maps |

Left out because other characters' dumps bind them too: `3e171584`, `99527ecc`, `308e6e5e` and, for Hiyuki, `6bf7a371`.

**`Mornye/4_0` and `MornyePlush/4_0` (2026-12-23)** come from frame dumps at WuWa 4.0 with LOD bias `2` and no Mornye mod
installed: WWMI-Assets has neither. The account owns neither, so the base outfit was dumped from Gallery -> Crossing Stars
(`FrameAnalysis-Full40Mornye-2026-12-23-044051`) and Plush Dream from its Outfit Store preview
(`FrameAnalysis-Full40MornyePlush-2026-12-23-044358`). `wwmiExtractDump.py --only <vb0>` dropped the draws that bind the scene's
`cb4` (`4785ce09`), and `wwmiCheckDownload.py` finds `Position`, `Vector`, `Color`, `Texcoord` and `Index` among the slots the draws
bound, 0 unexplained.

| character | `vb0` | `ib` | components | merged skeleton | blend remap | weights |
| --- | --- | --- | --- | --- | --- | --- |
| `Mornye` | `691e4f5f` (`vb1=7aabe134`, `vb2=c1367cb8`, `vb3=d4fada68`) | `a88c9399` | 8, 65538 vertices | 501 slots, highest bone 484 | components 3, 4, 5, 7 | 8 (16-byte `Blend.buf`) |
| `MornyePlush` | `ba8bd56f` (`vb1=53530fca`, `vb2=4c5c6c5a`, `vb3=3a9e065d`) | `50ac93ef` | 8, 103307 vertices | 431 slots, highest bone 428 | components 4, 5, 6 | 8 (16-byte `Blend.buf`) |

Both bind skeleton `cb4` `f02baf77`, and both shape-key checksums match `Metadata.json` (3389 and 2161; `shapekey_offsets`
`fd462f84` / `de81638d`, `shapekey_scale` `fbbbfeab` / `21678d01`).

The textures (40 and 45) are under the live hashes the game binds at LOD bias `2`. The extractor wrote 25 and 28 of them; the other
15 and 17 are ones its 256 KB floor or 3DMigoto's `.jpg` previews left out (the `R8_UNORM` detail / code maps, ramps, subsurface
lookups and small eye and face maps), each a byte copy of the `.dds` in a second pair of dumps with
`analyse_options = dump_tex dds` (`FrameAnalysis-TexDDS40MornyePlush-2026-12-23-044659`, `FrameAnalysis-TexDDS40Mornye-2026-12-23-044915`).
All 85 are byte-identical to the second dump's. Left out on purpose, though the draws bind them:

* textures both outfits bind alike and other characters bind too: `308e6e5e`, `30bf03f4`, `3e171584`, `4e25834d`, `552762e7`,
  `7a9915c5`, `99527ecc`, `3b7bb80a`;
* the frame's own targets, whose contents change within a dump or between two: `7a11ab4c`, `8cf41b68`, `a1332656`, and the depth buffer
  `2c25c841`. The extractor does write that last one as a texture, so `TextureUsage.json` lists it and a `--check` reports it.

**`RoverF/4_0` and `RoverFSpark/4_0` (2026-12-23)** -- the female Rover's Wandering Traveler (her original outfit) and
Perpetual Spark -- come from character-menu dumps at WuWa 4.0 with LOD bias `2` and no Rover mod loaded:
`FrameAnalysis-Full40RoverF-2026-12-23-043506` and `FrameAnalysis-Full40RoverFSpark-2026-12-23-043311` (each outfit's card
selected in Resonator Outfits), extracted with `wwmiExtractDump.py --only <vb0>`. `wwmiCheckDownload.py` finds `Position`,
`Vector`, `Color`, `Texcoord` and `Index` among the slots the draws bound, 0 unexplained.

| character | `vb0` | `ib` | components | merged skeleton | blend remap | weights |
| --- | --- | --- | --- | --- | --- | --- |
| `RoverF` | `06fb2903` (`vb1=87f9fef3`, `vb2=b9183a78`, `vb3=5722cab6`) | `f06093fa` (**`R16_UINT`**) | 7, 41562 vertices | 194 slots, highest bone 189 | none | 8 (16-byte `Blend.buf`) |
| `RoverFSpark` | `3b03a370` (`vb1=f0dc8026`, `vb2=949a5a41`, `vb3=d20fcdc4`) | `8d00c9a3` (**`R16_UINT`**) | 6, 56523 vertices | 304 slots, highest bone 302 | component 4 | 8 (16-byte `Blend.buf`) |

Both bind skeleton `cb4` `f02baf77`, and both have **two batches of shape keys** (161 keys), so `<Name>ShapeKeyOffset.buf` is
1024 bytes: 128 offsets per batch, each batch counted from 0. `<Name>Metadata.json`'s `shapekeys` lists them under
`batches`; its `checksum` and `dispatch_y` are batch 0's. Every key was compared with the game's raw loader buffers
(`cs-t0`, `cs-t1`): 0 entries differ.

| character | shape key offsets / scale | batch | checksum | `dispatch_y` | first entry | entries |
| --- | --- | --- | --- | --- | --- | --- |
| `RoverF` | `cfd1b528` / `de97705a` | 0 / 1 | 1398 / 705 | 1685 / 554 | 0 / 53918 | 53918 / 17708 |
| `RoverFSpark` | `55089a35` / `c2dc3697` | 0 / 1 | 1398 / 705 | 1649 / 497 | 0 / 52750 | 52750 / 15887 |

**WWMI-Assets' `RoverFemale` (2.7, `vb0` `3533a957`, 31790 vertices) is an older model of her**, and most of her textures were
redrawn since: only 2 of its 22 pair with the 4.0 dump by pixels (`1dcc0f1d` -> `5764478b`, `8383cbbf` -> `a506a70d`), so there
is no `RoverFLiveHashes.json`. It has no `RoverFSpark`. Mods made before 4.0 name other `vb0`s: `3533a957`, `e8b5a730`,
`bd26f515`, `06482222`, `be84b775`, `25a5716a`, `a38211d3` and `b7b6abd9` for RoverF, `aa9d9edb` for RoverFSpark.

The textures are the dumps', under the hashes the game binds. The extractor's own (16 and 17) are identical in a second dump
of each outfit; added beside them, byte copies of that second (`dump_tex dds`) dump's files, are the ones it leaves out for
being small or written as a `.jpg`. Every one is set by a draw of the character:

| character | added | what |
| --- | --- | --- |
| both | `028039ba`, `4eaa9816` | the 512 x 4 `ps-t4` and the `ps-t3` of components 0 and 1 |
| | `30bf03f4`, `7a9915c5` | `ps-t1` / `ps-t2` of RoverF's component 6, `ps-t6` / `ps-t5` of the skin's 4 |
| | `8c3518c5` | component 5's `ps-t1` |
| `RoverF` | `f813702e`, `e40b43c4` | the 2048 x 2048 8-bit `ps-t2` maps of components 3 and 4 |
| | `8ef5ec6e`, `2962a6b5` | `ps-t2` of components 0 and 1 |
| | `a67a0753`, `b1cc2f76` | `ps-t0` of components 0 and 1 |
| | `6b6f11c4` | component 2's `ps-t1` |
| | `e9e73331` | the 512 x 25 subsurface lookup |
| `RoverFSpark` | `82837e0d`, `f73250e5` | the 2048 x 2048 8-bit `ps-t2` maps of components 3 and 4 |
| | `e48ec485`, `f2c6ceb0` | `ps-t2` of components 0 and 1 |
| | `8711becc`, `3409f0dc` | component 2's `ps-t0` and `ps-t1` |
| | `839361fe` | the 512 x 25 subsurface lookup |

Left out because other characters bind them too: `3e171584`, `99527ecc` and `6bf7a371`.

**`Carlotta/4_0` and `CarlottaSummer/4_0` (2026-12-23)** are WWMI-Assets' `CarlottaBody`, `CarlottaHairNormal` and
`CarlottaHairCrystal`, and `CarlottaSkin1Body` and `CarlottaSkin1HairNormal` (the Splashing Summer outfit; all last
updated there at 2.7), built by `wwmiDownloadFolder.py`. **Each outfit is SEVERAL meshes, as Zani's
are**: the body and the hair are separate models with their own `vb0`, buffers and bone numbering, and Carlotta
swaps her hair for a crystal one during her Resonance Liberation. One folder holds them all: the body's files are
`<Name>*`, a hair's are `<Name>Hair*` / `CarlottaHairCrystal*`, each with its own `Metadata.json` and
`TextureUsage.json`, and the textures are shared as `<Name>Texture<hash>.dds`. A hair has no shape keys, so it has no
`ShapeKey*` buffers.

| mesh | `vb0` | `ib` | components | highest bone | weights |
| --- | --- | --- | --- | --- | --- |
| `Carlotta` | `4ba716ae` (`vb1=a5a9807e`, `vb2=7cf4cfbb`, `vb3=4d3a8a35`) | `27e3f331` | 5, 40130 vertices | 187 | 4 (8-byte `Blend.buf`) |
| `CarlottaHair` | `15885f04` (`vb1=ff093d9c`, `vb2=0fb6e759`, `vb3=a1a32900`) | `b3f4c2da` | 2, 11175 vertices | 58 | 4 |
| `CarlottaHairCrystal` | `873457db` (`vb1=74e5e575`, `vb2=06837f7d`, `vb3=679589fe`) | `9fcdd523` | 2, 14196 vertices | 58 | 4 |
| `CarlottaSummer` | `98ec10c8` (`vb1=6fa71f16`, `vb2=c08df272`, `vb3=f4ef068c`) | `814a4651` | 6, 43313 vertices | 176 | **8 (16-byte `Blend.buf`)** |
| `CarlottaSummerHair` | `fef960d0` (`vb1=4e0cf300`, `vb2=633d9911`, `vb3=2acd7ca9`) | `226a7807` | 2, 11175 vertices | 58 | 4 |

Every index buffer is `R16_UINT` in the game (`R32_UINT` here), every mesh binds skeleton `cb4` `f02baf77`, none needs a
blend remap, and both bodies' shape-key checksum is 2408. Proved current at WuWa 4.0 with LOD bias `2` and no Carlotta
mod installed, against `FrameAnalysis-Full40Carlotta-2026-12-23-045741` and
`FrameAnalysis-Full40CarlottaSummer-2026-12-23-045836` (Resonator Outfits in the character menu; Splashing Summer is a
preview, not owned) and `FrameAnalysis-World40CarlottaCrystal-2026-12-23-052253` (combat: only the Liberation draws the
crystal hair). No model moved since 2.7: WWMI Tools' extraction of each mesh rebuilds every buffer and `Metadata.json`
byte-identical to the asset build, and `wwmiCheckDownload.py` finds `Position`, `Vector`, `Color`, `Texcoord` and
`Index` among the slots the draws bound, 0 unexplained, for all five. **Not seen**: a third Carlotta hair,
`vb0=40227c57`, that one installed mod overrides; no dump and no asset folder has it. Whether Splashing Summer's
Liberation draws the same `873457db` is not proved either (one of its mods overrides that hash, so probably).

The textures are WWMI-Assets' under the asset hashes; `<Name>LiveHashes.json` beside the version folder maps each to
the live hash the game binds at LOD bias `2` (the file's `_` says which are missing and why). **A streamed texture has
one hash per size**: the combat frame bound seven of Carlotta's body textures under other hashes, six at 1024 x 1024
and `21f813ba` at 512 x 512, so a menu dump's hashes are the full-size ones only. Added beside the textures, each a
byte copy of a dump's own `.dds`:

| character | added | what |
| --- | --- | --- |
| `Carlotta` | `0e895fa3`, `5f75d45c` | the normal maps `27abb610` and `ee96e964` as the game redrew them: the same colour, with skin detail in the alpha. The asset files stay for mods that reference them |
| | `4e6f1f5a`, `f1efbf6d` | small `ps-t1` maps of the `ff3baf9f` and `a9b46b50` passes |
| `CarlottaSummer` | `54eb97ae` | the normal map `71ef9c36` as the game redrew it |
| | `4e6f1f5a`, `f1efbf6d` | as Carlotta's |
| | `24d13e57`, `308e6e5e` | `ps-t4` of the `aa079784` pass and `ps-t6` of the `20d4e06f` pass, both shared with ChangliNymph |
| both | `bb73967a` | a shared 512 x 512 noise: `ps-t4` of `fd0bebd8`, `ps-t3` / `ps-t4` of `06a23ca7` and `20d4e06f` |
| | `1cb0d573` | the 512 x 25 subsurface lookup most of their passes bind at `ps-t3` - `ps-t6` (a `.jpg` in a default dump; from a `dump_tex dds` one, `FrameAnalysis-TexDDS40Carlotta-2026-12-23-061540`) |

Not yet wired into a parser: `DownloadTools::urlPath` composes `GI/<char>/<version>/...` and needs
a game folder before a WuWa fixer can fetch these (2026-09-19).
