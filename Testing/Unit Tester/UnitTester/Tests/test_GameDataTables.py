import sys

from .baseUnitTest import BaseUnitTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


class GameDataTablesTest(BaseUnitTest):
    """
    The versioned tables of a character's GAME data (DrawPasses, TextureRegisters, GameShaders, ShapeKeyDispatchSizes,
    BoneCentroids, ShapeKeyRemaps, MaterialCodes / MaterialColours, TextureDescs, TextureThumbprints), ModType's getters
    over them and ModMappedAssets.versionOf. The tables were generated from the data the WWMI fix configs carried until
    2026-11-08, and the WuWa lists (WWMIList and each pair's) read them per run, so the values pinned here are the ones
    those configs carried
    """

    V36, V37, V38, V40 = (FRB.Version.parse(v) for v in ("3.6", "3.7", "3.8", "4.0"))

    def modType(self, name):
        return FRB.ModTypes[name].value

    # =========================== DrawPasses ===========================

    def test_drawPasses_tagsLineUpWithTheVertexShaders(self):
        target = self.modType("LynaePeppermint")
        shaders = target.getDrawPass("component7", "main", self.V37).split(",")
        tags = target.getDrawPass("component7", "main.tags", self.V37).split(",")
        self.assertEqual(shaders, ["c32a69851757154a", "ceff9a81afb1de70"])
        self.assertEqual(tags, ["3381.615", "3381.625"])

    def test_drawPasses_otherPassIsTheOutline(self):
        self.assertEqual(self.modType("LynaePeppermint").getDrawPass("component3", "other.ps", self.V37), "f8c96a270bf847dd")
        self.assertEqual(self.modType("LynaePeppermint").getDrawPass("component3", "other", self.V37), "6a6650a9db8983ce,e4a3da6d1d1068b9")

    def test_drawPasses_aLaterVersionReadsTheNewestRowBelowIt(self):
        target = self.modType("LynaePeppermint")
        self.assertEqual(target.getDrawPass("component3", "main", FRB.Version.parse("9.9")), target.getDrawPass("component3", "main", self.V40))
        self.assertEqual(target.getDrawPass("component3", "main", FRB.Version.parse("3.7.5")), target.getDrawPass("component3", "main", self.V37))

    def test_drawPasses_theGame38UpdateIsANewerRow(self):
        # 3.8 rehashed every pass shader and moved no model: the 3.7 rows stay for a fix made for 3.7
        target = self.modType("LynaePeppermint")
        self.assertEqual(target.getDrawPass("component3", "main", self.V37), "1f324d354402418c")
        self.assertEqual(target.getDrawPass("component3", "main", self.V38), "2b1664133319ac36")

    def test_drawPasses_theGame40UpdateMovedTheBodyShaders(self):
        # 4.0 gave these slots new shaders, and Changli's coat one more in the team menu than anywhere else
        for name, component, old, new in (("SanhuaExorcist", "component3", "88953c56c837b113", ["79b8181d73bca299"]),
                                          ("Changli", "component3", "a443567ab211f857", ["f1442df3d750085f", "f789f9c698d66d4b"]),
                                          ("Changli", "component4", "d27247ff8ef85007", ["ed0ccdbb5d9c1503"]),
                                          ("Jinhsi", "component3", "efb5cf2898511e80", ["76a30b95d1edcc16"]),
                                          ("JinhsiBlossom", "component4", "efb5cf2898511e80", ["76a30b95d1edcc16"])):
            target = self.modType(name)
            self.assertEqual(list(target.getDrawPassShaders(component, "main", self.V38)), [old])
            self.assertEqual(list(target.getDrawPassShaders(component, "main", self.V40)), new)
            self.assertEqual(set(target.getDrawPassTags(component, "main", self.V40)), set(target.getDrawPassTags(component, "main", self.V38)))

    def test_drawPasses_aSharedVertexShaderHasOneTagAtAVersion(self):
        # two characters' fixes may be installed together, and each writes the tag of every vertex shader it gates on
        tags = {}
        for name in ("Sanhua", "SanhuaExorcist", "Chisa", "ChisaParfait", "Lynae", "LynaePeppermint", "Changli", "ChangliNymph", "Jinhsi", "JinhsiBlossom", "Mornye", "MornyePlush"):
            target = self.modType(name)
            for c in range(target.getComponentCount("component", self.V40)):
                for prefix in ("main", "other"):
                    for drawPass in target.getDrawPassNames(f"component{c}", prefix, self.V40):
                        for shader, tag in zip(target.getDrawPassShaders(f"component{c}", drawPass, self.V40), target.getDrawPassTags(f"component{c}", drawPass, self.V40)):
                            tags.setdefault(shader, {}).setdefault(tag, f"{name} component{c} {drawPass}")
        self.assertEqual({s: t for s, t in tags.items() if len(t) > 1}, {})

    def test_drawPasses_theFadeInIsItsOwnPassFrom34(self):
        # ZZZ draws an outfit's main pass with another pixel shader while it fades in; no dump of 3.2 has it
        skin = self.modType("MiyabiBlossom")
        self.assertIsNone(skin.getDrawPass("DressA", "fade.ps", FRB.Version.parse("3.2")))
        self.assertEqual(skin.getDrawPass("DressA", "fade.ps", FRB.Version.parse("3.4")), "445765fd7e41d5dd")
        self.assertEqual(self.modType("Miyabi").getDrawPass("LegsA", "fade.cull", FRB.Version.parse("3.4")), "back")

    def test_textureRegisters_changlisUpperBodyMovedAt40(self):
        target = self.modType("Changli")
        at = lambda version: [target.getTextureRegister("component3", role, version) for role in ("upperDiffuse", "upperShared", "upperDetail", "upperRamp", "upperSubsurface")]
        self.assertEqual(at(self.V38), ["ps-t2", "ps-t6", "ps-t4", "ps-t5", "ps-t7"])
        self.assertEqual(at(self.V40), ["ps-t2", "ps-t4", "ps-t5", "ps-t6", "ps-t7"])

    # =========================== LynaePeppermint's 4.0 skeleton ===========================

    def test_skeletonNumberings_peppermintsMovedAt40(self):
        target = self.modType("LynaePeppermint")
        self.assertEqual([n.version for n in target.getSkeletonNumberings(self.V38)], ["3.7"])
        old, new = target.getSkeletonNumberings(self.V40)
        self.assertEqual((old.version, new.version, dict(new.toReference)), ("3.7", "4.0", {}))
        self.assertEqual(dict(old.toReference), {**{i: i - 1 for i in range(129, 158)}, **{i: i - 2 for i in range(159, 183) if i in dict(old.toReference)}})
        self.assertGreater(len(target.getBoneCentroids(self.V40)), 200)

    def test_vgRemaps_peppermints40RowsAreThe37OnesRenumbered(self):
        lynae, skin = self.modType("Lynae"), self.modType("LynaePeppermint")
        renumber = dict(skin.getVGRemap("LynaePeppermint", self.V37, self.V40, "", "").remap)
        for source in (self.V36, self.V37):
            old = dict(lynae.getVGRemap("LynaePeppermint", source, self.V38).remap)
            new = dict(lynae.getVGRemap("LynaePeppermint", source, self.V40).remap)
            self.assertEqual(new, {bone: renumber[to] for bone, to in old.items()})
        old = dict(skin.getVGRemap("Lynae", self.V37, self.V40).remap)
        new = dict(skin.getVGRemap("Lynae", self.V40, self.V40).remap)
        self.assertEqual({b: new[renumber[b]] for b in old if old[b]}, {b: to for b, to in old.items() if to})

    def test_drawPasses_noRowIsNone(self):
        self.assertIsNone(self.modType("LynaePeppermint").getDrawPass("component3", "noSuchPass", self.V37))
        self.assertIsNone(self.modType("Amber").getDrawPass("component3", "main"))

    def test_drawPasses_aVersionsRowsAreTheSlotsWholeList(self):
        # 3.8 drew ChisaParfait's front hair with no `other` pass (3.7's shadow pass): her 3.8 rows of the slot list
        # `other2` alone, so `other` is gone at 3.8 and still there for a fix made for 3.7
        target = self.modType("ChisaParfait")
        self.assertEqual(target.getDrawPass("component0", "other.ps", self.V37), "32414b557630d98d")
        self.assertIsNone(target.getDrawPass("component0", "other.ps", self.V38))
        self.assertEqual(target.getDrawPass("component0", "other2.ps", self.V38), "9b4b2d7158e99785")

    def test_drawPasses_namesIncludeAGap(self):
        target = self.modType("ChisaParfait")
        self.assertEqual(target.getDrawPassNames("component0", "other", self.V38), ["other2"])
        self.assertEqual(target.getDrawPassNames("component0", "other", self.V37), ["other", "other2"])

    def test_drawPasses_belowEveryRowTheOldestVersionHoldsTheList(self):
        # a 3.6 Lynae mod is asked below her oldest DrawPasses row: the oldest version's rows answer, as one key's
        # lookup always did
        lynae = self.modType("Lynae")
        self.assertEqual(lynae.getDrawPass("component0", "main.ps-t0", self.V36), "997e0a9a")
        self.assertEqual(lynae.getDrawPass("component0", "main.ps-t0", self.V36), lynae.getDrawPass("component0", "main.ps-t0", self.V37))

    def test_textureRegisters_aVersionsRowsAreThePassWholeList(self):
        # ChisaParfait's accessory slot at 3.8: its main pass binds one map at ps-t0, and the 3.5 layout (mask at ps-t1)
        # is the `other` passes' now -- each pass is one group, the newest version at or below the one asked holding it
        target = self.modType("ChisaParfait")
        self.assertEqual(target.getTextureRegister("component5", "panelMask", self.V37), "ps-t1")
        self.assertIsNone(target.getTextureRegister("component5", "panelMask", self.V38))
        self.assertIsNone(target.getTextureRegister("component5", "panelMainMap", self.V37))
        self.assertEqual(target.getTextureRegister("component5", "panelMainMap", self.V38), "ps-t0")
        self.assertEqual(target.getTextureRegister("component5", "panelMask@other", self.V38), "ps-t1")
        # the main pass and an other pass are separate groups: a 3.8 `@other` row does not drop the 3.5 main rows
        self.assertEqual(target.getTextureRegister("component0", "frontHairMask", self.V38), "ps-t0")
        self.assertEqual(target.getTextureRegister("component0", "frontHairDiffuse@other2", self.V38), "ps-t0")

    # =========================== TextureRegisters ===========================

    def test_textureRegisters_roleToRegisterAndBack(self):
        lynae = self.modType("Lynae")
        self.assertEqual(lynae.getTextureRegister("component3", "upperDiffuse", self.V36), "ps-t3")
        self.assertEqual(lynae.getTextureRole("component3", "ps-t3", self.V36), "upperDiffuse")

    def test_textureRegisters_rabbitFXKeyCarriesItsRole(self):
        lynae = self.modType("Lynae")
        self.assertEqual(lynae.getTextureRegister("component6", "propsDiffuse@rabbitfx", self.V36), "Resource\\RabbitFX\\Diffuse")
        self.assertEqual(lynae.getTextureRole("component6", "Resource\\RabbitFX\\Diffuse", self.V36), "propsDiffuse")

    def test_textureRegisters_ownShaderReadsBesides(self):
        # her own lower-body and jacket shaders read her film foil, which no draw of her mods binds
        lynae = self.modType("Lynae")
        self.assertEqual(lynae.getTextureRegister("component4", "filmFoil", self.V36), "ps-t7")
        self.assertEqual(lynae.getTextureRegister("component5", "filmFoil", self.V36), "ps-t4")

    def test_textureRegisters_aRoleOnAnotherPassIsNotTheMainPasss(self):
        # ps-t0 of the skin's upper body is its normal map on the main pass and its diffuse on the outline
        target = self.modType("LynaePeppermint")
        self.assertEqual(target.getTextureRole("component3", "ps-t0", self.V37), "upperNormal")
        self.assertEqual(target.getTextureRole("component3", "ps-t0", self.V37, "other"), "upperDiffuse")
        self.assertIsNone(target.getTextureRole("component2", "ps-t0", self.V37, "other"))
        self.assertEqual(target.getTextureRegister("component5", "pouchFoil", self.V37), "ps-t5")

    def test_textureRegisters_gameDefaultWhereTheModHasNoRow(self):
        lynae = self.modType("Lynae")
        table = FRB.TextureRegisters()
        table.addRepoRows({"3.0": {"WuWa": {"": {"glowMap": "ps-t9"}}},
                           "4.0": {"WuWa": {"": {"glowMap": "ps-t10"}}}})
        modType = FRB.ModType(lynae.gameTypeId, lynae.modTypeId, "Lynae", textureRegisters = table)
        self.assertEqual(modType.getTextureRegister("component3", "glowMap", self.V36), "ps-t9")
        self.assertEqual(modType.getTextureRegister("component3", "glowMap", FRB.Version.parse("4.0")), "ps-t10")
        self.assertEqual(modType.getTextureRole("component3", "ps-t10", FRB.Version.parse("4.0")), "glowMap")
        self.assertIsNone(modType.getTextureRole("component3", "ps-t10", self.V36))
        # the character's own row wins over the game's
        self.assertEqual(modType.getTextureRegister("component3", "upperDiffuse", self.V36), "ps-t3")

    # =========================== GameShaders ===========================

    def test_gameShaders_areHerCapturedShaders(self):
        lynae = self.modType("Lynae")
        self.assertTrue(lynae.getGameShader("LynaeUpper", self.V37).startswith("// Lynae's upper"))
        self.assertNotEqual(lynae.getGameShader("LynaeUpper", self.V38), lynae.getGameShader("LynaeUpper", self.V37))   # 3.8 rehashed them
        self.assertGreater(len(lynae.getGameShaderBuffer("LynaeUpper", "ps-cb4", self.V37)), 0)

    def test_gameShaders_anOlderVersionReadsTheOldestRow(self):
        lynae = self.modType("Lynae")
        self.assertEqual(lynae.getGameShader("LynaeUpper", self.V36), lynae.getGameShader("LynaeUpper", self.V37))

    def test_gameShaders_atFourPointZeroReadTheMovedRows(self):
        # 4.0 put a row at 20 of cb3; 3.7's code also reads cb0's row one later since 3.8
        shaders = {"Lynae": ["LynaeBangs", "LynaeFilm", "LynaeHair", "LynaeLower", "LynaeUpper"],
                   "LynaePeppermint": ["LynaePeppermint" + part for part in ("Lower", "SheerCoat", "Sheer", "Solid", "Upper")],
                   "Jinhsi": ["JinhsiBody", "JinhsiSkirt", "JinhsiHair", "JinhsiBangs", "JinhsiBangs2"],
                   "JinhsiBlossom": ["JinhsiBlossomSheer", "JinhsiBlossomDress", "JinhsiBlossomBody"],
                   "Changli": ["ChangliTattoo", "ChangliUpper"], "ChangliNymph": ["ChangliNymphShawl", "ChangliNymphSheer"]}
        for name, games in shaders.items():
            modType = self.modType(name)
            for game in games:
                old, new = modType.getGameShader(game, self.V38), modType.getGameShader(game, self.V40)
                self.assertNotIn("cb3[23]", new, game)
                self.assertNotIn("cb3[42]", new, game)
                self.assertEqual(old.count("cb3[23]"), new.count("cb3[24]"), game)
                self.assertEqual(old.count("cb3[42]"), new.count("cb3[43]"), game)
                self.assertNotIn("cb0[285]", new, game)
                self.assertIn("float4 cb0[287]", new, game)
                self.assertEqual(modType.getGameShaderBuffers(game, self.V40), modType.getGameShaderBuffers(game, self.V38), game)

    def test_gameShaders_atFourPointZeroSampleTheirPassesRegisters(self):
        changli = self.modType("Changli")
        old, new = changli.getGameShader("ChangliUpper", self.V38), changli.getGameShader("ChangliUpper", self.V40)
        for role, was in (("upperDetail", 3), ("upperRamp", 4), ("upperShared", 5), ("upperSubsurface", 6)):
            now = changli.getTextureRegister("component3", role, self.V40).removeprefix("ps-t")
            self.assertEqual(old.count(f" t{was}.Sample"), new.count(f" t{now}.Sample"), role)
        self.assertNotIn("register(t3)", new)

    # =========================== ShapeKeyDispatchSizes ===========================

    def test_shapeKeyDispatchSizes_areTheConfigs(self):
        for tgt, size in (("LynaePeppermint", "1854"), ("SanhuaExorcist", "853"), ("ChisaParfait", "1301")):
            self.assertEqual(self.modType(tgt).getShapeKeyDispatchSize(self.V37), size, tgt)

    # =========================== BoneCentroids ===========================

    def test_boneCentroids_areTheParsersReference(self):
        got = self.modType("Lynae").getBoneCentroids()
        self.assertEqual(len(got), 333)
        self.assertEqual([round(v, 4) for v in got[0]], [1.0817, -1.8451, 142.3504])

    def test_boneCentroids_noneForACharacterWithout(self):
        self.assertEqual(self.modType("Amber").getBoneCentroids(), {})

    # =========================== ShapeKeyRemaps ===========================

    def test_shapeKeyRemaps_areTheConfigsOrder(self):
        order = self.modType("Lynae").getShapeKeyRemap("LynaePeppermint", self.V36, self.V37)
        self.assertEqual(len(order), 105)
        self.assertEqual(order[:8], [5, 1, 3, 2, 4, 0, 23, 22])

    def test_shapeKeyRemaps_aLaterSourceVersionReadsTheNewestRowBelowIt(self):
        self.assertEqual(self.modType("Lynae").getShapeKeyRemap("LynaePeppermint", self.V37, self.V37),
                         self.modType("Lynae").getShapeKeyRemap("LynaePeppermint", self.V36, self.V37))

    def test_shapeKeyRemaps_noneForAPairWithout(self):
        self.assertIsNone(self.modType("Lynae").getShapeKeyRemap("Sanhua", self.V37, FRB.Version.parse("2.5")))

    def test_shapeKeyRemaps_tableGet(self):
        table = FRB.ShapeKeyRemaps()
        self.assertGreater(len(table), 0)
        self.assertTrue(table.get("Lynae", "LynaePeppermint", self.V36, self.V37).startswith("5,1,3,2"))

    # =========================== MaterialCodes / MaterialColours ===========================

    def test_materialCodes_rebuildHerPropsCodeTable(self):
        # her film flag kept, any other code's material made the pouch's plain one: the table the fix had carried (LynaeFixer
        # builds it from these rows since 2026-11-09)
        lynae, skin = self.modType("Lynae"), self.modType("LynaePeppermint")
        film = lynae.getMaterialCode("component6", "propsDetail.flags.film", self.V36)
        material = lynae.getMaterialCode("component6", "propsDetail.material", self.V36)
        plain = skin.getMaterialCode("component5", "pouchDetail.material.plain", self.V37)
        self.assertEqual((film, material, plain), (0x10, 0x0F, 15))
        self.assertEqual([c if c & film else (c & ~material) | plain for c in range(256)], [c if c & 0x10 else (c & 0xF0) | 0x0F for c in range(256)])

    def test_materialCodes_noRowIsNone(self):
        self.assertIsNone(self.modType("Lynae").getMaterialCode("component6", "propsDetail.flags.noSuchFlag", self.V36))

    def test_materialColours_aRowIsAColour(self):
        colour = self.modType("SanhuaExorcist").getMaterialColour("component3", "torsoMask.skin", FRB.Version.parse("2.5"))
        self.assertEqual(tuple(colour.getTuple()), (255, 77, 0, 255))
        self.assertIsNone(self.modType("SanhuaExorcist").getMaterialColour("component3", "torsoMask.noSuch"))

    def test_materialColours_valueRoundTrips(self):
        colour = FRB.CppColour(1, 2, 3, 4)
        self.assertEqual(FRB.MaterialColours.valueOf(colour), "1,2,3,4")
        self.assertEqual(tuple(FRB.MaterialColours.colourOf("1,2,3,4").getTuple()), (1, 2, 3, 4))
        self.assertRaises(ValueError, FRB.MaterialColours.colourOf, "1,2,3")
        self.assertRaises(ValueError, FRB.MaterialColours.colourOf, "1,2,x,4")

    def test_typedGetters_passNamesShadersTagsAndBuffers(self):
        target = self.modType("LynaePeppermint")
        self.assertEqual(list(target.getDrawPassShaders("component3", "other", self.V37)), ["6a6650a9db8983ce", "e4a3da6d1d1068b9"])
        self.assertEqual(list(target.getDrawPassShaders("component3", "noSuchPass", self.V37)), [])
        self.assertEqual(target.getDrawPassNames("component3", "other", self.V37)[0], "other")
        self.assertEqual(len(target.getDrawPassTags("component3", "main", self.V37)), len(target.getDrawPassShaders("component3", "main", self.V37)))
        lynae = self.modType("Lynae")
        self.assertEqual(list(lynae.getGameShaderBuffer("LynaeUpper", "ps-cb4", self.V37)),
                         [int(w, 16) for w in lynae.getGameShader("LynaeUpper.ps-cb4", self.V37).split(",")])
        self.assertIsNone(lynae.getGameShaderBuffer("LynaeUpper", "ps-cb9", self.V37))

    def test_textureKinds_aRolesKind_onItsSlotElseTheCharacters(self):
        lynae = self.modType("Lynae")
        self.assertEqual(lynae.getTextureKind("component3", "upperDiffuse", self.V36), "Diffuse")
        self.assertEqual(lynae.getTextureKind("component3", "ramp", self.V36), "")          # a game texture: no kind
        self.assertIsNone(lynae.getTextureKind("component3", "noSuchRole", self.V36))
        self.assertEqual(lynae.getTextureKinds(self.V36)["jacketDetail"], "Detail")

    # =========================== TextureThumbprints ===========================

    def test_textureThumbprints_areSixteenBySixteen(self):
        prints = self.modType("Sanhua").getTextureThumbprints()
        self.assertEqual(len(prints), 20)
        self.assertTrue(all(len(p) == 256 for p in prints.values()))
        self.assertEqual(list(prints["1035197c"])[:4], [10, 10, 10, 10])
        self.assertEqual(self.modType("Amber").getTextureThumbprints(), {})

    # =========================== TextureDescs / RabbitFX tags ===========================

    def test_textureDescs_aRowIsTheGamesDescription(self):
        self.assertEqual(self.modType("Lynae").getTextureDesc("7d044e58", self.V37), ("BC7_TYPELESS", 2048, 2048, 12))
        self.assertIsNone(self.modType("Lynae").getTextureDesc("00000000", self.V37))

    def test_rabbitFXTagOf_byNameAndNumber(self):
        self.assertEqual(FRB.RabbitFX.tagOf("BC7_TYPELESS", 2048, 2048, 12), 3)
        self.assertEqual(FRB.RabbitFX.tagOf(97, 2048, 2048, 12), 3)
        self.assertEqual(FRB.RabbitFX.tagOf("r8_unorm", 2048, 2048, 12), 4)
        self.assertEqual(FRB.RabbitFX.tagOf("B8G8R8A8_TYPELESS", 256, 128, 1), 0)    # not square
        self.assertEqual(FRB.RabbitFX.tagOf("BC3_TYPELESS", 512, 512, 10), 0)

    # =========================== Colours / ColourRanges ===========================

    def test_colours_areTheSharedOnes(self):
        self.assertEqual(tuple(FRB.Colours.NormalMapYellow.getTuple()), (128, 128, 0, 255))
        self.assertEqual(tuple(FRB.Colours.NormalMapPurple1.getTuple()), (128, 98, 128, 255))
        self.assertEqual(tuple(FRB.Colours.LightMapGreen.getTuple()), (0, 128, 0, 255))
        self.assertEqual(tuple(FRB.Colours.White.getTuple()), (255, 255, 255, 255))

    def test_colourRanges_spanTheirEnds(self):
        band = FRB.ColourRanges.LightMapGreen
        self.assertTrue(band.match(FRB.CppColour(25, 140, 25, 200)))
        self.assertFalse(band.match(FRB.Colours.White))

    # =========================== vertex group maps ===========================

    def test_vgMaps_areHerComponentsOntoHerMergedSkeleton(self):
        lynae = self.modType("Lynae")
        sizes = {c: len(lynae.getVGRemap("Lynae", self.V36, self.V36, "component" + str(c), "").remap) for c in range(8)}
        self.assertEqual(sizes, {0: 45, 1: 72, 2: 1, 3: 111, 4: 93, 5: 48, 6: 30, 7: 1})
        row = lynae.getVGRemap("Lynae", self.V36, self.V36, "component3", "")
        self.assertEqual([row.remap[i] for i in range(4)], [106, 119, 120, 121])
        # ...and at 3.7 her own maps, not the 3.6 ones (component 3's local bone 11 is merged bone 0 at 3.7)
        self.assertEqual(lynae.getVGRemap("Lynae", self.V37, self.V37, "component3", "").remap[11], 0)

    # =========================== versionOf / numberings ===========================

    def test_versionOf_aModsVb0TellsItsVersion(self):
        hashes = self.modType("Lynae").hashes
        self.assertEqual(hashes.versionOf("0c33d628", ["Lynae", None]), self.V36)
        self.assertEqual(hashes.versionOf("7e400733", ["Lynae", None]), self.V37)
        self.assertIsNone(hashes.versionOf("00000000", ["Lynae", None]))

    def test_skeletonNumbering_theReferenceVersionIsNotRenumbered(self):
        # her reference numbering's own row stops the lookup falling back to the older numbering's
        row = self.modType("Lynae").getVGRemap("Lynae", self.V37, self.V37)
        self.assertTrue(row is not None and all(k == v for k, v in row.remap.items()))

    def test_skeletonNumbering_isAVGRemapOntoTheReferenceVersion(self):
        row = self.modType("Lynae").getVGRemap("Lynae", self.V36, self.V37)
        moved = {k: v for k, v in row.remap.items() if k != v}
        self.assertEqual(len(moved), 71)                 # 71 of her merged ids moved at 3.7
        self.assertEqual([moved[k] for k in (144, 145, 146)], [145, 146, 147])
        numberings = self.modType("Lynae").getSkeletonNumberings()
        self.assertEqual([n.version for n in numberings], ["3.6", "3.7"])
        self.assertEqual(dict(numberings[0].toReference), moved)
        self.assertEqual(dict(numberings[1].toReference), {})
