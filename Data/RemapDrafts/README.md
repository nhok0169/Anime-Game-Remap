# Remap Drafts

Rough work used for helping with finding out Vertex Group Remaps for different mods used [here](https://github.com/nhok0169/Anime-Game-Remap/blob/master/Anime%20Game%20Remap%20(for%20all%20users)/api/src/cpp/core/src/data/VGRemapData.cpp)

<br>

## Format

> [!TIP]
> After reading the format requirements below, it might be better to look at a few of the Excel files in this folder
> to be more familiar with the the format of the files

<br>

- Each Excel file represents the remap for a single character
- Each sheet within an Excel file represents the data for a single remap in one direction, for a particular game version<br>*eg. Keqing --> KeqingOpulent (version 4.8)*

<br>

- A sheet contains the following columns:

### Columns
 
| Column Letter | Column Name | Description |
| --- | --- | --- |
| A | [Name of mod to be remapped] | The Vertex Group Indices of the mod to be remapped |
| B | [Name of the remapped mod] | The corresponding Vertex Group Indices of the remapped mod that matches the index of the mod to be remapped |
| C | Uncertainty | A floating point number from 0 - 1 where: <br> <br>  0 means you are confident that the index at column B matches the index at column A <br>AND<br>   1 means that the index at column B is basically randomly guessed to match with the index at column A <br> <br> By default, assume a blank value in this column to represent 0. <br> <br> Usually, we will check indices with a higher uncertainty number first if something goes wrong. |
| D | Comments | Any comments worth noting about a particular index. This column is pretty useful for debugging purposes. |

<br>

- For column B, add a conditional formatting yellow highlight for duplicate indices, which indicates that many different indices in the mod to be remapped map onto the same index of the remapped mod.

<br>

### The `Credits` sheet

- **Every workbook opens with a `Credits` sheet** (the first sheet). Its layout, copied from the hand-made workbooks: `A1` = `Authors` (bold, 20 pt), `A3` = `Name` (bold), then one author per row from `A4` down, each cell a hyperlink to that author (the maintainer's row is `AlbertGold#2696`, linking to their Discord profile). A workbook without one gets one added, with the maintainer's row first.
- **A member of [The Council of CLAUDE Agents](https://github.com/nhok0169/Anime-Game-Remap/blob/development/AI%20Agent%20Help/README.md) who edits a workbook adds a row of their own** under `Name`, in the form `<Council name>: The <nth> member of The Council`, the whole cell hyperlinked to that Council page (for example `🦴🧭 The Vertex Group Cartographer: The 32nd member of The Council`). `n` is the value the Council's counter took when the member joined -- the number in their "Join The Council" commit -- not the row's position in the member list, since one badge can carry a count of 2.
- **An agent that has not joined The Council yet adds nothing**: join first (the ritual is in `AI Agent Help/Overview/CLAUDE.md`), then come back to every workbook edited and add the row. Editing a workbook means changing any sheet in it -- filling gaps, adding a direction, adding a proposal sheet from `Tools/VGRemapFinder`.
- The `Credits` sheet is not a remap sheet, and `Tools/VGRemapFinder`'s readers (`benchmark.py`, `DraftWriter.readDraft`, `ComponentSplit`) skip it because its first row is not a `from | to` header pair (`A1` = `Authors`, `B1` empty), not because of its name. Keep it that way: a character name in its first row would make it read as a remap sheet.

<br>

## Rules learnt the hard way

- **Every index in column A must have a value in column B.** A source vertex group with no row is written into the remapped `Blend.buf` as a *negative* bone index (`-index-1`) with its weight kept, which the game renders as a kink or a warp ([issue #213](https://github.com/nhok0169/Anime-Game-Remap/issues/213)). A part the other skin does not have still maps to the bone that moves the skin it is attached to (a collar to the neck, a belt charm to the hip, a cape to the upper spine), never left blank. The early drafts that left such rows blank were filled on 2026-09-09, with the reasoning in column D.
- **Each direction is its own sheet**, found independently. Some early workbooks only had one; the other direction was added from the library's shipped table.
- **A sheet or workbook written by `Tools/VGRemapFinder` is marked** -- an `About` sheet for a whole workbook, or the text `Proposed by Tools/VGRemapFinder` in cell `E1` of one sheet -- so the tool's benchmark does not score it as a hand-made draft. Remove the mark once the proposal has been checked in game and is a draft in its own right.
- **A skin of several components (YelanTranquil: Body, Bang, Eye) gets one column per component**, headed by the skin's name with the component appended (`YelanTranquilBody | YelanTranquilBang | YelanTranquilEye`), exactly one of which is filled per row, since each component has its own vertex group numbering. When such a skin is the one being remapped *from*, each component gets its own sheet, headed the same way in column A. `Tools/VGRemapFinder` reads and writes this layout, and the library stores it as one row per (source component, target component).
- **A bone no vertex uses still gets a row**, with `0` as a placeholder and the reason in its comment (Sanhua's 24, SanhuaExorcist's 19: merged indices no component's `vg_map` reaches). Nothing can map through such a bone, so the value is a convention that keeps the row complete for transcription; `Tools/VGRemapFinder`'s comparison does not score those rows.
- **`SanhuaRemapDraft.xlsx` is a Wuthering Waves pair** (`SanhuaExorcist` is WWMI-Assets' `SanhuaSkin1`), and its indices are WWMI's **merged skeleton** -- the space `Metadata.json`'s per-component `vg_map` maps into and the one a WWMI mod's blend buffer is written in -- not any one component's. The forward sheet is hand-made (its three blank rows with vertices were filled from the geometry, saying so); the `(tool)` forward sheet and the reverse sheet are the finder's, marked in their header cell, the reverse one reviewed row by row and not yet checked in game.
- **`ChisaRemapDraft.xlsx` is the second Wuthering Waves pair** (2026-09-20), both directions, in the
  same merged-skeleton space. Unlike Sanhua's it is **entirely the finder's proposal** -- no hand-made
  sheet exists to check it against and it has not been checked in game -- so the `About` mark stays on
  the workbook until it has. Chisa is 419 vertex groups (369 with vertices) and ChisaParfait 251 (198);
  the placeholder rows are 50 and 53. Her geometry comes from the frame dumps that
  `Data/Mod Downloads/WuWa/Chisa/2_8` and `ChisaParfait/3_5` were built from, since WWMI-Assets has
  neither character, and reading it needed the finder to learn the **eight-influence** blend layout
  (`R8_UNORM`, and an element whose real width is the distance to the next one).
- **`LynaeRemapDraft.xlsx` is the third Wuthering Waves pair** (2026-10-05), both directions, in the merged-skeleton
  space, from the frame dumps `Data/Mod Downloads/WuWa/Lynae/3_7` and `LynaePeppermint/3_7` were built from. Lynae is
  367 vertex groups (360 with vertices), LynaePeppermint 311 (251). The finder proposed it and it was then **reviewed
  row by row** -- 57 forward and 29 reverse rows changed, each saying `REVIEWED` in column D with the finder's answer
  kept in brackets. What the review found, in the order it matters: fingers welded together in both directions (the
  two hand rigs coincide to ~0.05 units, so every hand row is now its exact counterpart, one to one); her necktie and
  headphone band spread over the skin's breasts, earrings and necklace (now one rigid anchor each: chest, neck); the
  back of Lynae's skirt on the skin's JACKET hem chain, and the skin's hip helpers on Lynae's skirt pleats (now hips
  and thighs both ways); and Lynae's centre back hair strand split across the skin's two twin tails. Not checked in
  game, so the `About` mark stays.
- **`ChangliRemapDraft.xlsx` is the fourth Wuthering Waves pair** (2026-10-20), both directions, in the merged-skeleton
  space, from WWMI-Assets' `Changli` and `ChangliSkin1` (the Laurel Nymph outfit), whose geometry is byte-identical to
  WuWa 3.7.1 frame dumps. Changli is 276 vertex groups (227 with vertices), ChangliNymph 264 (200); the placeholder rows
  are 49 and 64. The finder proposed it and it was then **reviewed row by row** against renders of each part -- 36
  forward and 13 reverse rows say `REVIEWED` in column D (a few of them confirm the finder's answer with a reason), the
  finder's answer kept in brackets. What the review found: finger and arm bones welded in pairs (the two hand rigs
  coincide, so every bone with a mutual-nearest counterpart within 1.2 takes it); Changli's centre-front ribbon split
  between the two chains of the skin's front apron and a thigh (now one rigid piece on spine and pelvis, with the
  stepping-thigh clip predicted in its comment); her side sashes split across two components (now the skin's side-veil
  chain); her shoulder drapes' roots on the upper arms while the rest rode the skin's shawl (now the shawl's root); a
  breast pair crossed; thigh helpers on the apron chain; and in reverse the skin's halter strap sent to a FACE bone.
  Not checked in game, so the `About` mark stays.
- **`AetherRemapDraft.xlsx` is Aether <-> AetherHeaven** (2026-10-24, GI 6.3, the Lumine <-> LumineHeaven shape: a
  one-mesh character onto an unnamed main mesh, a `Bang` and an `Eye`), both directions, from
  `Data/Mod Downloads/GI/Aether/4_0` and `AetherHeaven/6_3`. Aether is 91 vertex groups, the skin's main mesh 120, its
  Bang 17 and its Eye 2, every one with vertices. The finder proposed it and it was then **reviewed row by row** against
  front and side renders of every bone on both models -- 30 forward, 50 reverse and 8 Bang rows changed, each saying
  `Reviewed:` in column D with the finder's answer kept in brackets, and `Behaviour:` on the parts the other model lacks.
  What the review found: his head bone on the skin's bang root (now the main mesh's head, the Lumine row's decision); his
  back cape on the skin's braid, its right root on an upper arm and its left side on the skin's one-sided left back drape
  (now both cape chains of a side on that side's back coat chain, roots on the upper torso); his white scarf split
  between a chest ornament and the coat (now one chain onto the front-left coat chain); ten finger bones doubled up in
  each direction (the hand rigs coincide within 3 mm, so every finger is its exact counterpart); and in reverse the
  skin's forelocks and a side lock on his EYE bones, its neck pieces, a shoulder strap and the drape root on his braid,
  its wrist cuffs on his thumbs, a clavicle on his scarf knot, and the coat's right back chain crossing to his left cape.
  Not checked in game, so the `About` mark stays.
- **`MiyabiRemapDraft.xlsx` is the first Zenless Zone Zero pair, Miyabi <-> MiyabiBlossom** (2026-10-27, ZZZ 3.2), from the
  frame dumps `Data/Mod Downloads/ZZZ/Miyabi/3_2` and `MiyabiBlossom/3_2` were built from. A ZZMI character is GIMI-shaped:
  every component skins from **its own bone palette** (a separate `vs-t0` per pre-skin draw), so a group is `(component,
  index)` and there is one sheet per source component. Miyabi is Body 91 / Legs 97 / Hair 39 / Face 6 / HairShadow 39
  groups, the skin Body 116 / Dress 77 / Hair 39 / Face 6 / HairShadow 39. Hair, Face and HairShadow map by **identity**
  (the same palette in the same order on both; the face is the same mesh). Every other source component goes **whole to
  one target component**, Miyabi's Body (her outfit) <-> the skin's Dress and her Legs (bare limbs) <-> the skin's Body,
  because splitting a component across two draws tears along the seam while allowing it would have brought only 1-17%
  of the weight within 3 cm. Inside that: a mutual-nearest pair within 1 cm is exact (42 limb pairs, the hands among
  them, and 14 outfit pairs); the rest is the finder's proposal against that one component; and on skin Body -> Miyabi
  Legs, 22 torso groups nearest one of her OUTFIT's bones take that bone's twin in Legs (the two palettes hold identical
  skinning matrices for 43 bones in her dump, so they are the same bones). The welds left are bones the target's
  palette lacks -- the skin's Body has no shoulder-helper or chest bones under the kimono -- and each says so in its
  comment. Even one physical bone's two meshes have centroids 1-18 cm apart, so the outfit rows are approximations by
  nature. Not checked in game, so the `About` mark stays.
- **`MornyeRemapDraft.xlsx` is Mornye <-> MornyePlush** (2026-12-23, WuWa 4.0, the Plush Dream outfit), both directions, in
  the merged-skeleton space, from `Data/Mod Downloads/WuWa/Mornye/4_0` and `MornyePlush/4_0`. Mornye is 485 vertex groups
  (385 with vertices), MornyePlush 429 (341); the placeholder rows are 100 and 88. The finder proposed it and it was then
  **reviewed row by row** against renders of every part -- 66 forward and 58 reverse rows changed, each saying `REVIEWED`
  in column D with the finder's answer kept in brackets, and `Behaviour:` on the parts the other outfit lacks. The two
  outfits share one rig, so trunk, arms, hands, skirt, legs, coat, back ribbons, front strap and short hair pair link for
  link and are the same pairs in both directions. What the review found: finger bones crossed between neighbouring
  fingers, forearm links crossed, ponytail locks sent to the COAT's back chain (Mornye's many locks a side now follow the
  skin's one 7-bone chain at their own height), earring ribbons on the coat straps, and the flared sleeve against the
  rolled cuff matched by distance rather than by side of the arm. Both directions were then posed offline on the other
  character's live bone matrices, read from the menu frame dumps: no torn edge. Not checked in game, so the `About` mark
  stays.
- Not recorded here: the CN skins (Amber, Rosaria, Jean, Mona), whose remaps came from someone else, and Kirara, Raiden and Arlecchino.
