#
# ===== wwmiExtractDump =====
#
# Extracts a Wuthering Waves character's ASSET FOLDER from a frame dump -- the same Metadata.json,
# 'Component N.fmt' / '.vb' / '.ib', 'Components-... t=<hash>.dds' and TextureUsage.json that
# WWMI-Assets' PlayerCharacterData/<Name> holds -- for a character (or skin) WWMI-Assets does not have
# yet. wwmiIdentityMod.py and Tools/VGRemapFinder then read the result exactly as they read an
# asset folder.
#
#   py -3.11 wwmiExtractDump.py <FrameAnalysis folder> <output folder>
#   py -3.11 wwmiExtractDump.py <FrameAnalysis folder> <output folder> --addon "<path to WWMI-Tools>"
#   py -3.11 wwmiExtractDump.py <FrameAnalysis folder> <output folder> --only 7e400733
#
# --only extracts just the named vb0 objects (the addon otherwise aborts on the first object anywhere
# in the frame that fails its checks) and drops any of their draws binding a minority 'vs-cb4' -- see
# callsToDrop.
#
# It does not reimplement anything: it runs WWMI Tools' own "Extract Objects From Dump" (the Blender
# addon's extract_frame_data package, which is what WWMI-Assets is made with) outside Blender. That
# code touches Blender only to resolve a path and to report a configuration error, so 'bpy' and
# 'mathutils' are stubbed and the addon is imported as a package WITHOUT running its __init__.py
# (which registers Blender operators). The options are the addon panel's defaults: skip textures
# under 256 KB, skip .jpg, keep same-slot-hash textures.
#
# The addon writes one folder per vb0 hash the dump drew, named by that hash. A character with no
# vb0 of its own in the dump (a weapon, an effect) comes out as well; pick the character's folder by
# the component count and the shaders, or by the vb0 hash the frame-dump log shows for its draws.
#
# What it reproduces (2026-09-19, FrameAnalysis-Sanhua / -SanhuaExorcist of that day): the GEOMETRY
# exactly -- every 'Component N' .vb / .ib / .fmt byte-identical to WWMI-Assets' Sanhua, Metadata.json
# equal, and wwmiDownloadFolder.py --check over the result matches the shipped download folder on all
# nine buffers and the Metadata for both characters. NOT the textures: a dump holds each texture in
# whatever streaming state it was drawn in (most of Sanhua's at 512 x 512 where the asset has 2048),
# and a streamed texture's hash changes as its mips load, so not one of the 16 extracted hashes is
# WWMI-Assets' -- though 15 of them are pixel-identical (colour correlation >= 0.97) to an asset
# texture. Take textures from a dump made with every texture fully streamed in, and check their sizes.
#

import argparse
import importlib
import os
import re
import sys
import types
from pathlib import Path

DefaultAddon = os.path.join(os.environ.get("APPDATA", ""), "Blender Foundation", "Blender", "3.6", "scripts", "addons", "WWMI-Tools")
PackageName = "wwmitools"


def stubBlender():
    """'bpy' / 'mathutils' stand-ins that cover everything extract_frame_data reaches"""
    bpy = types.ModuleType("bpy")
    bpy.path = types.SimpleNamespace(abspath = lambda path: path)
    bpy.data = types.SimpleNamespace(filepath = "")
    bpy.context = types.SimpleNamespace(scene = types.SimpleNamespace(wwmi_tools_settings = types.SimpleNamespace()))
    sys.modules.setdefault("bpy", bpy)
    sys.modules.setdefault("mathutils", types.ModuleType("mathutils"))


def importAddon(addonPath: str, droppedCalls = frozenset()):
    """the addon as a package, without executing its top-level __init__.py"""
    package = types.ModuleType(PackageName)
    package.__path__ = [addonPath]
    sys.modules[PackageName] = package
    extractor = importlib.import_module(f"{PackageName}.extract_frame_data.extract_frame_data")
    skipSubCalls(importlib.import_module(f"{PackageName}.migoto_io.dump_parser.dump_parser"), droppedCalls)
    readShapeKeyBatches(importlib.import_module(f"{PackageName}.extract_frame_data.data_extractor"),
                        importlib.import_module(f"{PackageName}.extract_frame_data.shapekey_builder"), extractor)
    return extractor


# The shape key loader's constant buffer: 128 uint32 offsets (each batch's own, from 0), and at this
# index the entry the batch starts at in the shared vertex id / offset buffers
ShapeKeySlots = 128
BatchStartIndex = 261

# offsets hash -> [{checksum, dispatch_y, vertex_offset, vertex_count}], of the meshes with several batches
shapeKeyBatches = {}


def readShapeKeyBatches(dataExtractor, shapeKeyBuilder, extractor):
    """Lets the addon read a character with more than 128 shape key slots (Hiyuki and HiyukiNoire,
    2026-12-23). The game loads such a character in several dispatches of one shader over the same
    buffers; WWMI Tools 1.3.3 expects one and raises 'dispatch params mismatch for SHAPEKEY_CS_1'.
    Slot k of batch b becomes shape key 128 * b + k, which is how a mod's ShapeKeyOffset.buf lays them
    out (WWMI Tools 1.9.4). A mesh of one batch goes through the addon's own code."""
    raw = dataExtractor.AbstractSemantic(dataExtractor.Semantic.RawData)
    dispatches = {}

    def handleLoader(self, callBranches):
        for branch in callBranches:
            if (branch.shader_id != "SHAPEKEY_CS_1"):
                continue
            for branchCall in branch.calls:
                try:
                    self.verify_shader_hash(branchCall.call, branch.shader_id, 1)
                    self.handle_shapekey_cs_2(branch.nested_branches)
                except Exception:
                    print(f"Warning! Failed to process Shape Key CS call {branchCall.call}, data may end up missing! (safe to ignore if no fatal errors)")
                    continue
                data = dataExtractor.ShapeKeyData(
                    shapekey_hash = branchCall.resources["SHAPEKEY_OUTPUT"].hash,
                    shapekey_scale_hash = branchCall.resources["SHAPEKEY_SCALE_OUTPUT"].hash,
                    dispatch_y = branchCall.call.parameters[dataExtractor.CallParameters.Dispatch].ThreadGroupCountY,
                    shapekey_offset_buffer = branchCall.resources["SHAPEKEY_OFFSET_BUFFER"],
                    shapekey_vertex_id_buffer = branchCall.resources["SHAPEKEY_VERTEX_ID_BUFFER"],
                    shapekey_vertex_offset_buffer = branchCall.resources["SHAPEKEY_VERTEX_OFFSET_BUFFER"])
                self.shape_key_data.setdefault(data.shapekey_hash, data)
                values = data.shapekey_offset_buffer.get_values(raw)
                batches = dispatches.setdefault(data.shapekey_hash, {})
                start = int(values[BatchStartIndex])
                if (start in batches and batches[start][0] != data.dispatch_y):
                    raise ValueError(f"two shape key dispatches of {data.shapekey_hash} start at entry {start} with different sizes")
                batches[start] = (data.dispatch_y, [int(v) for v in values[:ShapeKeySlots]])

    ownInit = shapeKeyBuilder.ShapeKeyBuilder.__post_init__

    def buildShapeKeys(self):
        single = {h: d for h, d in self.shapekey_data.items() if len(dispatches.get(h, ())) <= 1}
        several = {h: d for h, d in self.shapekey_data.items() if h not in single}
        self.shapekey_data = single
        ownInit(self)
        for offsetsHash, data in several.items():
            vertexIds = data.shapekey_vertex_id_buffer.get_values(raw)
            vertexOffsets = data.shapekey_vertex_offset_buffer.get_values(raw)
            keys, byVertex, expected = [], {}, 0
            for batch, (start, (dispatchY, offsets)) in enumerate(sorted(dispatches[offsetsHash].items())):
                if (start != expected):
                    raise ValueError(f"shape key batch {batch} of {offsetsHash} starts at entry {start}, not {expected} where the batch before it ends")
                for slot in range(ShapeKeySlots):
                    end = offsets[slot + 1] if slot + 1 < ShapeKeySlots else offsets[slot]
                    entries = {}
                    for entry in range(start + offsets[slot], start + end):
                        entries[vertexIds[entry]] = vertexOffsets[entry * 6:entry * 6 + 3]
                        byVertex.setdefault(vertexIds[entry], {})[batch * ShapeKeySlots + slot] = entries[vertexIds[entry]]
                    keys.append(entries)
                expected = start + offsets[-1]
                shapeKeyBatches.setdefault(offsetsHash, []).append(
                    {"checksum": sum(offsets[:4]), "dispatch_y": dispatchY, "vertex_offset": start, "vertex_count": offsets[-1]})
            first = dispatches[offsetsHash][0]
            self.shapekeys[offsetsHash] = shapeKeyBuilder.ShapeKeys(
                offsets_hash = data.shapekey_hash, scale_hash = data.shapekey_scale_hash, dispatch_y = first[0],
                shapekey_offsets = first[1], shapekeys_index = keys, indexed_shapekeys = byVertex)

    dataExtractor.DataExtractor.handle_shapekey_cs_1 = handleLoader
    shapeKeyBuilder.ShapeKeyBuilder.__post_init__ = buildShapeKeys


def writeShapeKeyBatches(outputFolder: str):
    """Records the batches in the Metadata.json of every mesh that has several: 'checksum' and
    'dispatch_y' stay the first batch's, 'vertex_count' covers them all (one short, as the addon writes it)"""
    import json
    for path in sorted(Path(outputFolder).glob("*/Metadata.json")):
        metadata = json.loads(path.read_text(encoding = "utf-8"))
        batches = shapeKeyBatches.get((metadata.get("shapekeys") or {}).get("offsets_hash"))
        if (batches):
            metadata["shapekeys"]["vertex_count"] = sum(b["vertex_count"] for b in batches) - 1
            metadata["shapekeys"]["batches"] = batches
            path.write_text(json.dumps(metadata, indent = 4), encoding = "utf-8")
            print(f"  {path.parent.name}: shape keys in {len(batches)} batches: " + ", ".join(f"{b['vertex_count']} entries from {b['vertex_offset']}" for b in batches))


# a dump's own files start with the six-digit call id, then '-'. A mod whose command list runs under
# a [ShaderRegex] (RabbitFX's, 2026-09-19) adds '<call>.<n>-[ShaderRegex_...]-ps-t0=<hash>.dsc'
# files for its sub-calls, which the addon's name parser rejects ("no call id detected") and which
# are never the character's draws
CallFilePattern = re.compile(r"^\d{6}-")


def skipSubCalls(dumpParser, droppedCalls = frozenset()):
    class FilteredOs:
        def __getattr__(self, name):
            return getattr(os, name)

        @staticmethod
        def listdir(path):
            names = os.listdir(path)
            skipped = [name for name in names if (not CallFilePattern.match(name)) and os.path.isfile(os.path.join(path, name)) and not name.endswith("txt")]
            if (skipped):
                print(f"skipping {len(skipped)} file(s) that are not a call's own dump (e.g. '{skipped[0]}')")
            dropped = [name for name in names if name[:6] in droppedCalls and CallFilePattern.match(name)]
            if (dropped):
                print(f"dropping {len(dropped)} file(s) of {len(droppedCalls)} excluded call(s)")
            skipped = set(skipped).union(dropped)
            return [name for name in names if name not in skipped]

    dumpParser.os = FilteredOs()


# '<call>-vb0=<hash>...' and '<call>-vs-cb4=<hash>...': which object a draw call draws, and which
#   skeleton constant buffer it binds
DrawFilePattern = re.compile(r"^(?P<call>\d{6})-vb0=(?P<hash>[0-9a-f]{8})")
Cb4FilePattern = re.compile(r"^(?P<call>\d{6})-vs-cb4=(?P<hash>[0-9a-f]{8})")


def callsToDrop(dumpFolder: str, only):
    """The draw calls to hide from the addon so that ONLY the named vb0 objects are extracted, and each
    of them from the draws that bind its majority skeleton buffer.

    The addon walks every vb0 object in the dump and raises on the first that does not verify, so an
    unrelated object can abort the character's extraction. And it keeps ONE draw per component, then
    requires all of an object's components to agree on 'vs-cb4': Lynae at WuWa 3.7 draws one component
    (indices 301470+) twice in a pass that binds a different cb4 (4785ce09, shared with the scene) and
    four more times with her own (f02baf77), and the addon picked one of the two -- 'components CB4
    hash mismatch for object 7e400733'. Calls without a vb0 (the shape-key compute passes) are kept."""
    drawOf, cb4Of = {}, {}
    for name in os.listdir(dumpFolder):
        match = DrawFilePattern.match(name)
        if (match is not None):
            drawOf[match.group("call")] = match.group("hash")
        match = Cb4FilePattern.match(name)
        if (match is not None):
            cb4Of[match.group("call")] = match.group("hash")

    dropped = {call for call, vb0 in drawOf.items() if vb0 not in only}
    for vb0 in only:
        calls = sorted(call for call, h in drawOf.items() if h == vb0)
        if (not calls):
            raise SystemExit(f"no draw call in the dump binds vb0={vb0}")
        counts = {}
        for call in calls:
            counts[cb4Of.get(call)] = counts.get(cb4Of.get(call), 0) + 1
        majority = max(counts, key = counts.get)
        minority = [call for call in calls if cb4Of.get(call) != majority]
        print(f"vb0={vb0}: {len(calls)} draw calls, skeleton cb4={majority} on {counts[majority]}" +
              (f"; dropping {len(minority)} that bind another cb4: " + ", ".join(f"{c} (cb4={cb4Of.get(c)})" for c in minority) if minority else ""))
        dropped.update(minority)
    return frozenset(dropped)


# 3DMigoto sometimes writes a draw's texture with NO hash in the file name
# ('000021-ps-t0-vs=...dds' rather than '000021-ps-t0=a506a70d-vs=...dds'), and the addon then names
# the extracted texture 't=None.dds' and records 'None-vs=...' in TextureUsage.json. The hash is not
# lost: the same bytes are in the dump's 'deduped' folder under '<hash>-<FORMAT>.dds', which is where
# this recovers it from (ChisaParfait, 2026-09-20: one texture of every component's main pass)
DedupPattern = re.compile(r"^(?P<hash>[0-9a-f]{8})-")


def recoverHashlessTextures(outputFolder: str, dumpFolder: str):
    deduped = {}
    for name in os.listdir(os.path.join(dumpFolder, "deduped")):
        match = DedupPattern.match(name)
        if (match is not None and name.lower().endswith(".dds")):
            path = os.path.join(dumpFolder, "deduped", name)
            deduped.setdefault(os.path.getsize(path), []).append((path, match.group("hash")))

    for folder in sorted(os.listdir(outputFolder)):
        objectFolder = os.path.join(outputFolder, folder)
        if (not os.path.isdir(objectFolder)):
            continue
        for name in sorted(os.listdir(objectFolder)):
            if (not name.endswith("t=None.dds")):
                continue
            path = os.path.join(objectFolder, name)
            with open(path, "rb") as f:
                content = f.read()
            matches = {h for candidate, h in deduped.get(len(content), []) if open(candidate, "rb").read() == content}
            if (len(matches) != 1):
                print(f"  ! '{name}' has no hash and {'several deduped files match it: ' + ', '.join(sorted(matches)) if matches else 'no deduped file matches it'} -- left as is")
                continue
            textureHash = matches.pop()
            os.rename(path, os.path.join(objectFolder, name.replace("t=None.dds", f"t={textureHash}.dds")))
            usage = os.path.join(objectFolder, "TextureUsage.json")
            with open(usage, "r", encoding = "utf-8") as f:
                text = f.read()
            with open(usage, "w", encoding = "utf-8") as f:
                f.write(text.replace('"None-', f'"{textureHash}-'))
            print(f"  recovered the hash of '{name}' from the deduped dump: {textureHash}")


def main():
    parser = argparse.ArgumentParser(description = "a WWMI-Assets-style asset folder per character, extracted from a WuWa frame dump by WWMI Tools' own extractor")
    parser.add_argument("dump", help = "the FrameAnalysis-* folder (must hold log.txt)")
    parser.add_argument("output", help = "the folder to write; gets one subfolder per vb0 hash")
    parser.add_argument("--addon", default = DefaultAddon, help = f"the WWMI-Tools addon folder (default: {DefaultAddon})")
    parser.add_argument("--minTextureKB", type = int, default = 256, help = "skip textures smaller than this (the addon's default, 256); 0 keeps all")
    parser.add_argument("--keepJpg", action = "store_true", help = "keep .jpg textures (the addon skips them by default)")
    parser.add_argument("--only", help = "comma-separated vb0 hashes: extract only these objects, each from the draws that bind its majority skeleton buffer (vs-cb4)")
    args = parser.parse_args()

    if (not os.path.isfile(os.path.join(args.addon, "extract_frame_data", "extract_frame_data.py"))):
        raise SystemExit(f"no WWMI-Tools addon at '{args.addon}' (pass --addon)")

    droppedCalls = frozenset()
    if (args.only):
        droppedCalls = callsToDrop(args.dump, {h.strip().lower() for h in args.only.split(",") if h.strip()})

    stubBlender()
    extractor = importAddon(args.addon, droppedCalls)

    cfg = types.SimpleNamespace(
        frame_dump_folder = str(Path(args.dump).resolve()),
        extract_output_folder = str(Path(args.output).resolve()),
        skip_small_textures = args.minTextureKB > 0,
        skip_small_textures_size = args.minTextureKB,
        skip_jpg_textures = not args.keepJpg,
        skip_same_slot_hash_textures = False,
    )
    extractor.extract_frame_data(cfg)
    recoverHashlessTextures(cfg.extract_output_folder, cfg.frame_dump_folder)
    writeShapeKeyBatches(cfg.extract_output_folder)

    for folder in sorted(Path(cfg.extract_output_folder).iterdir()):
        if (folder.is_dir()):
            components = len(list(folder.glob("Component *.vb")))
            textures = len(list(folder.glob("*.dds")))
            print(f"  {folder.name}: {components} components, {textures} textures")
            for complaint in complaints(folder):
                print(f"    ! {complaint}")


def complaints(folder: Path):
    """What makes an extraction unusable -- a dump taken before 3DMigoto had hashed the frame's
    resources yields these rather than an error (ChisaParfait, 2026-09-20): the skeleton constant
    buffer comes out unnamed, and WWMI then reads every component's bone count off the wrong buffer,
    giving a merged skeleton far past the 512 bones WWMI can hold. Re-dump instead of shipping it"""
    import json
    metadata = json.loads((folder / "Metadata.json").read_text(encoding = "utf-8"))
    if (not metadata.get("cb4_hash")):
        yield "cb4_hash is empty: the frame's skeleton buffer was not hashed, so the bone counts below are not this character's. RE-DUMP."
    slots = max((c["vg_offset"] + c["vg_count"] for c in metadata["components"]), default = 0)
    if (slots > 512):
        yield f"the merged skeleton is {slots} slots, past the 512 WWMI's skeleton buffer holds -- no mod can be built from this. RE-DUMP."
    for name in folder.glob("*t=None.dds"):
        yield f"'{name.name}' has no hash and none was recovered from the deduped dump"


if (__name__ == "__main__"):
    main()
