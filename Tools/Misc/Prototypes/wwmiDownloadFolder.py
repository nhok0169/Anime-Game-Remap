#
# ===== wwmiDownloadFolder =====
#
# Builds a Wuthering Waves character's Data/Mod Downloads/WuWa/<Name>/<version> folder from its ASSET
# folder (WWMI-Assets' PlayerCharacterData/<Name>, or what wwmiExtractDump.py extracted from a frame
# dump for a character WWMI-Assets does not have). The layout is Data/Mod Downloads/WuWa/README.md's:
#
#   <Name>Index.buf, Position, Blend, Vector, Color, Texcoord, ShapeKeyOffset / VertexId / VertexOffset
#       -- the character's identity mod's Meshes/ buffers, byte for byte (wwmiIdentityMod.py builds them)
#   <Name>BlendRemapVertexVG / Forward / Reverse.buf -- only for a merged skeleton past 256 bones
#       (Chisa): WWMI's blend remap, the full 16-bit bone ids the 8-bit Blend.buf cannot hold
#   <Name>Texture<hash>.dds   -- every 'Components-... t=<hash>.dds' of the asset folder, copied
#   <Name>Metadata.json, <Name>TextureUsage.json -- the asset folder's manifests, copied
#
#   py -3.11 wwmiDownloadFolder.py <asset folder> <download folder> --name Chisa
#   py -3.11 wwmiDownloadFolder.py <asset folder> <download folder> --name Sanhua --check
#   py -3.11 wwmiDownloadFolder.py <hair asset folder> <same download folder> --name CarlottaHair --texturesAs Carlotta
#
# --texturesAs is for a character of SEVERAL MESHES (Carlotta: a body and two hairs, each a vb0 and an
# asset folder of its own): every mesh writes its buffers under its own --name into one folder, and all
# of them write their textures under the character's, so a texture two meshes bind is one file. A shared
# hash whose pixels differ between two of the meshes stops the build.
#
# --check writes nothing: it builds into a temporary folder and compares every file against the
# download folder that is already there, which is how the pipeline is proved on a character whose
# folder is shipped before it is trusted on one whose folder is not (Creating Remaps' "Proving a NEW
# download folder").
#

import argparse
import filecmp
import os
import re
import shutil
import subprocess
import sys
import tempfile

Here = os.path.dirname(os.path.abspath(__file__))
IdentityMod = os.path.join(Here, "wwmiIdentityMod.py")

# identity mod Meshes/ file -> download folder suffix (the download folder spells Texcoord with a small c)
Buffers = {"Index.buf": "Index.buf", "Position.buf": "Position.buf", "Blend.buf": "Blend.buf", "Vector.buf": "Vector.buf", "Color.buf": "Color.buf",
           "TexCoord.buf": "Texcoord.buf"}
# only a mesh with shape keys has the ShapeKey three (Carlotta's hair meshes have none), and only a character
#   whose merged skeleton passes 256 bones the BlendRemap three (WWMI's blend remap; wwmiIdentityMod.py)
OptionalBuffers = {"ShapeKeyOffset.buf": "ShapeKeyOffset.buf", "ShapeKeyVertexId.buf": "ShapeKeyVertexId.buf", "ShapeKeyVertexOffset.buf": "ShapeKeyVertexOffset.buf",
                   "BlendRemapVertexVG.buf": "BlendRemapVertexVG.buf", "BlendRemapForward.buf": "BlendRemapForward.buf", "BlendRemapReverse.buf": "BlendRemapReverse.buf"}
Manifests = ("Metadata.json", "TextureUsage.json")
TexturePattern = re.compile(r"^Components-[0-9-]+ t=(?P<hash>[0-9a-fA-F]{8})\.dds$")


def build(assets: str, out: str, name: str, texturesFrom: str = None, texturesAs: str = None):
    os.makedirs(out, exist_ok = True)
    with tempfile.TemporaryDirectory() as tmp:
        r = subprocess.run([sys.executable, IdentityMod, assets, tmp, "--name", name, "--noTextures"], capture_output = True, text = True)
        print(r.stdout, end = "")
        if (r.returncode != 0):
            raise SystemExit(f"wwmiIdentityMod.py failed:\n{r.stderr}")
        for source, suffix in Buffers.items():
            shutil.copyfile(os.path.join(tmp, "Meshes", source), os.path.join(out, name + suffix))
        for source, suffix in OptionalBuffers.items():
            if (os.path.isfile(os.path.join(tmp, "Meshes", source))):
                shutil.copyfile(os.path.join(tmp, "Meshes", source), os.path.join(out, name + suffix))

    # the textures (and the usage manifest that lists them by hash) may come from a SECOND dump of the
    #   same character -- one taken at a higher texture LOD, when the dump that carries the usable
    #   skeleton does not carry full-size textures (ChisaParfait, 2026-09-20)
    textureSource = texturesFrom or assets
    shutil.copyfile(os.path.join(assets, "Metadata.json"), os.path.join(out, name + "Metadata.json"))
    shutil.copyfile(os.path.join(textureSource, "TextureUsage.json"), os.path.join(out, name + "TextureUsage.json"))

    textures = 0
    for fileName in sorted(os.listdir(textureSource)):
        match = TexturePattern.match(fileName)
        if (match is not None):
            source = os.path.join(textureSource, fileName)
            target = os.path.join(out, f"{texturesAs or name}Texture{match.group('hash').lower()}.dds")
            if (texturesAs is not None and os.path.isfile(target) and not filecmp.cmp(source, target, shallow = False)):
                raise SystemExit(f"'{fileName}' differs from the '{os.path.basename(target)}' another mesh wrote")
            shutil.copyfile(source, target)
            textures += 1
    return textures


def main():
    parser = argparse.ArgumentParser(description = "a WuWa character's Data/Mod Downloads folder from its asset folder")
    parser.add_argument("assets", help = "the asset folder (Metadata.json, TextureUsage.json, Component N.fmt/.vb/.ib, Components-... t=<hash>.dds)")
    parser.add_argument("out", help = "the download folder to write, e.g. 'Data/Mod Downloads/WuWa/Chisa/3_0'")
    parser.add_argument("--name", required = True, help = "the character's ModType name, the prefix of every file")
    parser.add_argument("--check", action = "store_true", help = "write nothing; build into a temporary folder and compare it with the existing 'out'")
    parser.add_argument("--texturesFrom", default = None, help = "take the textures and TextureUsage.json from this asset folder instead (a second dump of the same character, at a higher texture LOD)")
    parser.add_argument("--texturesAs", default = None, help = "the prefix of the texture files, when it is not --name: a mesh beside the character's body shares the character's textures")
    args = parser.parse_args()

    if (not args.check):
        textures = build(args.assets, args.out, args.name, args.texturesFrom, args.texturesAs)
        print(f"wrote {len(Buffers)} buffers (+ shape key and blend remap buffers if any), {len(Manifests)} manifests and {textures} textures to {args.out}")
        return

    with tempfile.TemporaryDirectory() as tmp:
        build(args.assets, tmp, args.name, args.texturesFrom, args.texturesAs)
        built, shipped = set(os.listdir(tmp)), set(os.listdir(args.out))
        same = [f for f in sorted(built & shipped) if filecmp.cmp(os.path.join(tmp, f), os.path.join(args.out, f), shallow = False)]
        differ = sorted((built & shipped) - set(same))
        print(f"{len(same)} identical, {len(differ)} differ, {len(built - shipped)} only built, {len(shipped - built)} only shipped")
        for label, files in (("differ", differ), ("only built", sorted(built - shipped)), ("only shipped", sorted(shipped - built))):
            for f in files:
                print(f"  {label}: {f}")
        if (differ or built != shipped):
            sys.exit(1)


if (__name__ == "__main__"):
    main()
