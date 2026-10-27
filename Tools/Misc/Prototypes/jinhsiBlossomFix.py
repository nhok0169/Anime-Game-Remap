#
# ===== jinhsiBlossomFix (prototype v1) =====
#
# Jinhsi -> JinhsiBlossom (Wuthering Waves): a character onto her own Peach Blossom skin. Built FROM the
# library -- the whole fix is a WWMIParserConfig handed to makeWWMIParser and a WWMIFixerConfig handed to
# makeWWMIFixer, registered through CppStrategyOverrides and run by RemapService, as changliNymphFix.py is.
# So the port is a transcription of the two configs below into IniParseData/Jinhsi/ and IniFixData/Jinhsi/.
#
#   py -3 jinhsiBlossomFix.py <mod folder>                     fix every Jinhsi .ini under the folder
#   py -3 jinhsiBlossomFix.py <mod folder> --download disabled no downloads (for a deterministic A/B)
#   py -3 jinhsiBlossomFix.py <mod folder> --verbose           attach the API's logger
#   py -3 jinhsiBlossomFix.py <mod folder> --undo              undo a previous fix
#
# ---- The pairing, measured (2026-10-27) ----
#
#   Geometry (Tools/Misc/Diagnostics/wwmiComponentGeometry.py over the two identity mods, 2 cm) and shader
#   family, off character-menu dumps at 3.7 (FrameAnalysis-Jinhsi-2026-10-27-133822, -JinhsiBlossom-...-133642):
#     0 bangs, 2 face, 5 eyes, 6 the glowing mark at her nape are the SAME mesh on both (overlap 1.00)
#     1 her hair -> the skin's hair slot 1 (the same region, a different and longer-tailed mesh)
#     3 her body (skin, arms, legs and the dress over her torso; vs b3c7ad65) -> the skin's body slot 4, the SAME
#       mesh (92% / 96%) and the SAME vertex shader; both pixel shaders read normal / mask / diffuse at t0 / t1 / t2
#     4 her skirt panels and back drape (vs a434a959) -> the skin's dress slot 3 (70% / 72%, the same vertex
#       shader); its pixel shader 7f639abb reads normal / diffuse at t0 / t1 as hers (db343314) does
#   The skin's sheer skirt (7, a65dad37) takes nothing and is skipped by the template.
#
# GAPS this prototype knows about (each is a note for the port, step 7, or for the in-game audit):
#   * The skin's hair shader (f1b4aae0, bangs and hair alike) reads diffuse / strand at t0 / t1; Jinhsi's hair
#     shader (97258006) also reads a map at t0 that the skin's has no input for -- dropped.
#   * Shape keys: wwmiShapeKeyOrder.py paired none of the 86 by content and kept them by index (both 86); check a
#     blink in game (the Lynae mouth-twitch symptom) before trusting it.
#   * Slot 3 is drawn by 7f639abb, whose OVERWORLD variant cut ChangliNymph's skirt-slot parts away (Changli4's
#     robe, 2026-10-22): her skirt panels must be checked in the overworld with the skin worn.
#
# What the first in-game look (identity mod, 2026-10-27) found:
#   * Her twin tails, ribbons and hair tips drew pale cyan instead of blue. Not the textures and not the
#     material constants (cb4 rows 0-59 are identical on both hair materials): both hair shaders shade
#     through a 512 x 25 RAMP at t3 / t4, the character's own (her e030eb83, the skin's bdfd2bb4), and the
#     two differ only in rows 5-14 -- the hair rows, blue on hers and pale pink on the skin's. So every
#     remapped draw binds HER ramp wherever the target's draw binds its own (a fallback download, since no
#     mod ships one); the other 15 rows are identical, so it changes nothing else.
import argparse
import json
import os
import sys

Here = os.path.dirname(os.path.abspath(__file__))
Repo = os.environ.get("AG_REMAP_REPO") or os.path.normpath(os.path.join(Here, "..", "..", ".."))
APISrc = os.path.join(Repo, "Anime Game Remap (for all users)", "api", "src", "py")
if (not os.path.isdir(APISrc)):
    raise SystemExit(f"the API's package folder is not at {APISrc}; set AG_REMAP_REPO to the repo's path")
sys.path.insert(0, APISrc)
if (hasattr(os, "add_dll_directory")):
    os.add_dll_directory(os.path.join(APISrc, "FixRaidenBoss2"))
sys.path.insert(0, os.path.join(Repo, "Tools", "Misc", "Diagnostics"))

import FixRaidenBoss2 as FRB     # noqa: E402

SrcName = "Jinhsi"
DstName = "JinhsiBlossom"
Downloads = os.path.join(Repo, "Data", "Mod Downloads", "WuWa", "Jinhsi", "3_7")
LiveHashes = os.path.join(Repo, "Data", "Mod Downloads", "WuWa", "Jinhsi", "JinhsiLiveHashes.json")
B = FRB.WWMIFixerConfig.Binding


# ---- her textures by the hash the download folder files them under (WWMI-Assets, which most mods carry);
# their LIVE twins (JinhsiLiveHashes.json) are added below, and the textures only the 3.7 dump holds are filed
# by their live hash. Roles read off her own draws (wwmiDrawTable.py) and the textures themselves ----
AssetRoles = {
    "9d12b710": "bangsDiffuse", "188f9150": "bangsStrand", "d2715d43": "hairOutline",
    "d00f99ad": "hairMap", "95034a03": "hairDiffuse", "81bc8818": "hairStrand",
    "efd704d1": "faceMask", "7031d19e": "faceDiffuse",
    "5b14639e": "bodyNormal", "ad5acbc4": "bodyMask", "88aafbc0": "bodyDiffuse",
    "829180c8": "skirtNormal", "e51f0115": "skirtDiffuse",
    "439ed7f4": "eyeDiffuse", "8383cbbf": "eyeMask",
    "913631e7": "napeGlow",
}
DumpOnlyRoles = {"2c771f75": "eyeHighlight", "6bf22197": "faceShadow", "6bf7a371": "eyeIris", "e030eb83": "ramp"}


def liveRoles():
    with open(LiveHashes, encoding = "utf-8") as f:
        live = {k: v for k, v in json.load(f).items() if k != "_"}
    return {live[h]: role for h, role in AssetRoles.items() if h in live}


Lineage = os.path.join(Repo, "Data", "Mod Downloads", "WuWa", "Jinhsi", "JinhsiHashLineage.json")


def oldRoles():
    """Her OLDER texture hashes (most of her mods carry them; Jinhsi2's body drew the GAME's diffuse without
    these): each takes the role of the asset hash it resolves to (JinhsiHashLineage.json, wwmiAssetLineage.py)"""
    with open(Lineage, encoding = "utf-8") as f:
        lin = {k: v for k, v in json.load(f).items() if k != "_"}
    return {old: AssetRoles[v["current"]] for old, v in lin.items() if v["current"] in AssetRoles}


def allRoles():
    return {**oldRoles(), **AssetRoles, **liveRoles(), **DumpOnlyRoles}


def rabbit(diffuse, mask = None, normal = None):
    keys = {"Resource\\RabbitFX\\Diffuse": diffuse}
    if (mask):
        keys["Resource\\RabbitFX\\Lightmap"] = mask
    if (normal):
        keys["Resource\\RabbitFX\\Normalmap"] = normal
    return keys

# ---- which role each of HER registers binds, per component (her own draws) ----
RegisterRoles = {
    0: {"ps-t0": "bangsDiffuse", "ps-t1": "bangsStrand", **rabbit("bangsDiffuse")},
    1: {"ps-t0": "hairMap", "ps-t1": "hairDiffuse", "ps-t2": "hairStrand", **rabbit("hairDiffuse")},
    2: {"ps-t0": "faceMask", "ps-t1": "faceDiffuse", **rabbit("faceDiffuse", "faceMask")},
    3: {"ps-t0": "bodyNormal", "ps-t1": "bodyMask", "ps-t2": "bodyDiffuse", **rabbit("bodyDiffuse", "bodyMask", "bodyNormal")},
    4: {"ps-t0": "skirtNormal", "ps-t1": "skirtDiffuse", **rabbit("skirtDiffuse", None, "skirtNormal")},
    5: {"ps-t0": "eyeIris", "ps-t1": "eyeMask", "ps-t2": "eyeDiffuse", **rabbit("eyeDiffuse", "eyeMask")},
    6: {"ps-t0": "napeGlow"},
}

# Textures the two skins share under one hash: the game already binds them on the target
NoFallback = {"eyeMask", "eyeIris", "napeGlow"}


def thumbprints():
    """Her game textures' 16 x 16 thumbprints, by hash, for a mod file no hash names"""
    import wwmiTextureThumbs
    result = {}
    for h in {**AssetRoles, **DumpOnlyRoles}:
        path = os.path.join(Downloads, f"JinhsiTexture{h}.dds")
        if (os.path.isfile(path)):
            thumb = wwmiTextureThumbs.thumbprint(path)
            if (thumb is not None):
                result[h] = thumb
    return result


def textureFacts() -> "FRB.WWMITextureFacts":
    facts = FRB.WWMITextureFacts()
    facts.roles = allRoles()
    facts.registerRoles = RegisterRoles
    facts.textureThumbprints = thumbprints()
    facts.downloadGameFolder = "WuWa"
    facts.downloadCharFolder = "Jinhsi"
    facts.downloadVersionFolder = "3_7"
    facts.downloadPrefix = "Jinhsi"
    files = {**AssetRoles, **DumpOnlyRoles}
    facts.fallbackTextures = {role: h for h, role in files.items() if role not in NoFallback and os.path.isfile(os.path.join(Downloads, f"JinhsiTexture{h}.dds"))}
    return facts


def currentVgMaps():
    """Each component's local -> merged map out of her Metadata.json, for a mod from before WWMI's merged
    skeleton (Jinhsi1 / 2 / 6 declare no vg_offset)"""
    with open(os.path.join(Downloads, "JinhsiMetadata.json"), encoding = "utf-8") as f:
        meta = json.load(f)
    maps = {}
    for k, comp in enumerate(meta["components"]):
        vg = {int(a): int(b) for a, b in comp["vg_map"].items()}
        maps[k] = [vg.get(i, 0) for i in range(max(vg) + 1)] if vg else [0]
    return maps


def parserConfig(facts) -> "FRB.WWMIParserConfig":
    config = FRB.WWMIParserConfig()
    config.version = "1.1"
    config.textures = facts
    return config


def fixerConfig(facts) -> "FRB.WWMIFixerConfig":
    config = FRB.WWMIFixerConfig()
    config.targetId = FRB.ModTypeId.JinhsiBlossom
    config.version = "2.3"
    config.sourceVersion = "1.1"
    config.sourceVgMaps = currentVgMaps()

    # ---- the passes the TARGET draws each slot on (her Peach Blossom dump) ----
    config.slotPasses = [
        ["f1b4aae01f5367e7", "1ee363cacb104f33"],   # 0 bangs
        ["f1b4aae01f5367e7"],                       # 1 hair
        ["ed1c0f8b2ba08ac4"],                       # 2 face
        ["7f639abb370f996d"],                       # 3 dress
        ["348ac69e57e38686"],                       # 4 body
        ["fa9e4d98ed0a570e"],                       # 5 eyes
        ["bb1c5ba6e1be6395"],                       # 6 the glowing mark at her nape
        ["a65dad37ae1a9aa1"],                       # 7 sheer skirt (nothing of hers lands there)
    ]

    # ---- every pass gated through its VERTEX shader, so RabbitFX's pixel-shader tags survive; the shared
    # passes list the second (overworld) vertex shader other pairs measured ----
    config.passVertexShaders = {
        "f1b4aae01f5367e7": ["a695e6d5f9d489cf"],
        "1ee363cacb104f33": ["a695e6d5f9d489cf"],
        "72870d1a5d90ebf4": ["5773acbe4d2a8c46"],
        "ed1c0f8b2ba08ac4": ["7c0b4db32cee62d3", "4ce754b5b9574b1a"],
        # the menu draws it through 98b6b0d2, the overworld through e00b361d (FrameAnalysis-JinhsiBlossomOWLog-...-172244)
        "021a95efb2428e47": ["98b6b0d294299cd6", "e00b361d9571c5e7"],
        "7f639abb370f996d": ["a434a95920c66e51"],
        "348ac69e57e38686": ["b3c7ad652f7a1c40"],
        "fa9e4d98ed0a570e": ["ceff9a81afb1de70", "c32a69851757154a"],
        "e04f4df80ee6b0ab": ["5fd6e5bb6ff81c53", "a54621ce48ed541b"],
        "bb1c5ba6e1be6395": ["488d2eb256ff8c71"],
        "a65dad37ae1a9aa1": ["a434a95920c66e51"],
        "f8c96a270bf847dd": ["6a6650a9db8983ce", "e4a3da6d1d1068b9"],
    }

    # ---- and every tag NAMED: a shader holds ONE filter_index across every loaded .ini, so the shaders other
    # pairs tag keep their values; the two new ones take 3381.81 / .82, which no other pair uses ----
    config.filterIndices = {
        "a695e6d5f9d489cf": "3381.91",
        "7c0b4db32cee62d3": "3381.76",
        "4ce754b5b9574b1a": "3381.769",
        "6a6650a9db8983ce": "3381.73",
        "e4a3da6d1d1068b9": "3381.731",
        "ceff9a81afb1de70": "3381.625",
        "c32a69851757154a": "3381.615",
        "5fd6e5bb6ff81c53": "3381.718",
        "a54621ce48ed541b": "3381.616",
        "a434a95920c66e51": "3381.511",
        "b3c7ad652f7a1c40": "3381.761",
        "488d2eb256ff8c71": "3381.524",
        "5773acbe4d2a8c46": "3381.81",
        "98b6b0d294299cd6": "3381.82",
        "e00b361d9571c5e7": "3381.85",
    }

    # ---- source component -> target slot and the registers it binds there (the TARGET pass's layout) ----
    SC = FRB.WWMIFixerConfig.SourceComponent
    # ...and HER ramp wherever the target's pass binds its own (see the in-game note at the top)
    ramp34 = [B("ps-t3", "ramp"), B("ps-t4", "ramp")]
    config.plan = {
        0: SC(0, [B("ps-t0", "bangsDiffuse"), B("ps-t1", "bangsStrand")] + ramp34),
        1: SC(1, [B("ps-t0", "hairDiffuse"), B("ps-t1", "hairStrand")] + ramp34),
        2: SC(2, [B("ps-t0", "faceMask"), B("ps-t1", "faceDiffuse"), B("ps-t4", "ramp")]),
        3: SC(4, [B("ps-t0", "bodyNormal"), B("ps-t1", "bodyMask"), B("ps-t2", "bodyDiffuse"), B("ps-t4", "ramp")]),
        4: SC(3, [B("ps-t0", "skirtNormal"), B("ps-t1", "skirtDiffuse")] + ramp34),
        5: SC(5, [B("ps-t0", "eyeIris"), B("ps-t1", "eyeMask"), B("ps-t2", "eyeDiffuse")]),
        6: SC(6, [B("ps-t0", "napeGlow")] + ramp34),
    }

    # ---- a slot's OTHER passes: the outlines take a hair outline / diffuse map at ps-t0, the eye-highlight and
    # face-shadow passes their own small maps at ps-t1 ----
    config.extraPassRegs = {
        0: {"f8c96a270bf847dd": [B("ps-t0", "hairOutline")] + ramp34, "72870d1a5d90ebf4": [B("ps-t1", "eyeHighlight")] + ramp34},
        1: {"f8c96a270bf847dd": [B("ps-t0", "hairOutline")] + ramp34},
        2: {"f8c96a270bf847dd": [B("ps-t0", "faceDiffuse")] + ramp34, "021a95efb2428e47": [B("ps-t1", "faceShadow")] + ramp34},
        3: {"f8c96a270bf847dd": [B("ps-t0", "skirtDiffuse")] + ramp34},
        4: {"f8c96a270bf847dd": [B("ps-t0", "bodyDiffuse")] + ramp34},
        5: {"e04f4df80ee6b0ab": [B("ps-t1", "eyeHighlight")] + ramp34},
    }

    config.sourceTextures = facts
    config.flatFallsBackToSource = {"bodyMask", "faceMask"}

    # ---- the three lines that undo the remap on a source past 256 bones (none of hers do, kept for a mod that
    # carries them anyway), and RabbitFX's ----
    R = FRB.WWMIFixerConfig.RegRemoval
    config.removedRegs = [
        R("ResourceBlendBufferOverride", "ref"),
        R("ResourceMergedSkeletonOverride", "ref"),
        R("ResourceExtraMergedSkeletonOverride", "ref"),
        R("Resource\\RabbitFX\\Diffuse"), R("Resource\\RabbitFX\\Lightmap"), R("Resource\\RabbitFX\\Normalmap"),
        R("Resource\\RabbitFX\\Materialmap"), R("Resource\\RabbitFX\\Cutoutmap"), R("Resource\\RabbitFX\\Specialmap"),
        R("run", "commandlist\\rabbitfx\\settextures"),
    ]

    # ---- shape keys RETARGETED, in the skin's slot order (identity: wwmiShapeKeyOrder.py kept all 86 by index) ----
    config.hiddenObjs = []
    config.zeroShapeKeyStream = False
    # a batched export's dispatch height is the TARGET's (her Metadata.json's dispatch_y, 1112), or WWMI loads too few
    # of the mod's offsets on her draws (Jinhsi10 carries Jinhsi's 1274)
    config.shapeKeyDispatchSize = "1112"
    config.cleanTexcoords = True
    config.carryByRegisterRole = True
    config.readInisBelow = True
    # the skin's slots reach bone 307 (308 x 3 float4 = 924), past the 768 default
    config.mergedSkeletonSlots = 1536
    config.copiesShareSkeleton = True

    config.sourceLabels = {0: "bangs", 1: "hair", 2: "face", 3: "body", 4: "skirt and drape", 5: "eyes", 6: "nape mark"}
    config.targetLabels = {0: "bangs", 1: "hair", 2: "face", 3: "dress", 4: "body", 5: "eyes", 6: "nape mark", 7: "sheer skirt"}
    return config


def main():
    parser = argparse.ArgumentParser(description = "Jinhsi -> JinhsiBlossom, as a WWMI-template config")
    parser.add_argument("mod", help = "the mod folder (every Jinhsi .ini under it is fixed)")
    parser.add_argument("--undo", action = "store_true", help = "undo a previous fix instead")
    parser.add_argument("--keepBackups", action = "store_true", help = "keep the .ini backups the API makes")
    parser.add_argument("--verbose", action = "store_true", help = "attach the API's logger")
    parser.add_argument("--download", default = None,
                        help = "the API's downloadMode, eg. `disabled` -- omit for the API's own default")
    args = parser.parse_args()

    facts = textureFacts()
    FRB.CppStrategyOverrides.clear()
    FRB.CppStrategyOverrides.setParser(SrcName, FRB.makeWWMIParser(parserConfig(facts)))
    FRB.CppStrategyOverrides.setFixer(SrcName, DstName, FRB.makeWWMIFixer(fixerConfig(facts)))

    folder = os.path.abspath(args.mod)
    try:
        kwargs = {"path": folder, "keepBackups": args.keepBackups, "logger": FRB.Logger() if args.verbose else None}
        if (args.download):
            kwargs["downloadMode"] = args.download
        if (args.undo):
            kwargs["undoOnly"] = True
        service = FRB.RemapService(**kwargs)
        service.fix()

        stats = service.stats
        print(f"\n.ini fixed: {len(stats.ini.fixed)}, skipped: {len(stats.ini.skipped)}")
        for path, error in stats.ini.skipped.items():
            print(f"  SKIPPED {os.path.relpath(path, folder)}: {error}")
        for label in ("blend", "position", "texcoord", "buf", "texEdit", "texAdd", "download"):
            s = getattr(stats, label)
            print(f"{label}: fixed {len(s.fixed)}, skipped {len(s.skipped)}")
            for path in sorted(s.fixed):
                print(f"  {os.path.relpath(path, folder)}")
            for path, error in s.skipped.items():
                print(f"  SKIPPED {os.path.relpath(path, folder)}: {error}")
    finally:
        FRB.CppStrategyOverrides.clear()


if (__name__ == "__main__"):
    main()
