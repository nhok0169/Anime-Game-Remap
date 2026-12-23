#
# ===== wwmiLiveHashes =====
#
# Pairs the textures of a WuWa download folder (named by WWMI-Assets' hashes) with the ones a frame dump
# bound, by pixels, and writes the character's <Name>LiveHashes.json: asset hash -> the "live" hash the
# game binds with its texture quality (LOD bias) at the maximum, which is not the asset's because 3DMigoto
# rehashes a streamed texture as its mips load. wwmiTextureFix.py --live reads the file.
#
#   py -3.11 wwmiLiveHashes.py <download folder> <extracted folder> [<extracted folder> ...] --prefix Carlotta [--note "..."] [--out <json>]
#
# An extracted folder is one of wwmiExtractDump.py's (`Components-N t=<hash>.dds`); give every mesh's.
#
# A pair is the best correlation over every channel that VARIES in the asset texture, at 128 x 128, taken
# as the LOWEST of the channels: two atlases that share an alpha and not a colour must not pair. It is
# accepted at --threshold with a --margin to the runner-up (of several equal pictures, the one of the asset's size); everything else is printed and left out for you
# to judge, and so is every dump texture no asset claims (a texture the download folder lacks, or a redraw).
#
# --pair <asset>=<live> files a pair you judged yourself: a texture the game REDREW (WuWa 4.0 put skin detail in
# the alpha of several normal maps, their colour unchanged) is the same texture under a new hash, and does not
# correlate on the channel that changed.
#
# Pillow reads BC1 / BC3 / BC4 / BC5 / BC7 .dds; an sRGB format is read as its UNORM twin, which changes
# both sides alike. Needs Pillow and numpy (`py -3.11` here), not the API.
#

import argparse
import io
import json
import os
import re
import struct
import sys

import numpy as np
from PIL import Image

ExtractedName = re.compile(r"^Components-[\d-]+ t=([0-9a-f]{8})\.dds$", re.IGNORECASE)
UnormOf = {29: 28, 72: 71, 75: 74, 78: 77, 91: 87, 99: 98}   # DXGI sRGB format -> its UNORM twin
BC3 = 77
Size = 128


def decode(path):
    with open(path, "rb") as f:
        data = bytearray(f.read())
    if (data[84:88] == b"DX10"):
        dxgi = struct.unpack_from("<I", data, 128)[0]
        dxgi = UnormOf.get(dxgi, dxgi)
        struct.pack_into("<I", data, 128, dxgi)
        if (dxgi == BC3):
            # Pillow reads BC3 only under its legacy name, whose file has no DX10 header
            data[84:88] = b"DXT5"
            del data[128:148]
    image = Image.open(io.BytesIO(bytes(data)))
    size = image.size
    pixels = np.asarray(image.convert("RGBA"), dtype = np.float64)
    h, w = pixels.shape[:2]
    if (w >= Size and h >= Size):
        pixels = pixels[:h // Size * Size, :w // Size * Size].reshape(Size, h // Size, Size, w // Size, 4).mean(axis = (1, 3))
    else:
        pixels = np.asarray(image.convert("RGBA").resize((Size, Size)), dtype = np.float64)
    return size, pixels.reshape(-1, 4)


def correlation(asset, other):
    """the lowest correlation over the channels that vary in the asset texture; flat ones must be equal"""
    scores = []
    for channel in range(4):
        a, b = asset[:, channel], other[:, channel]
        if (a.std() < 0.5):
            if (abs(a.mean() - b.mean()) > 2 or b.std() > 2):
                return -1.0
            continue
        scores.append(float(np.corrcoef(a, b)[0, 1]) if b.std() > 1e-6 else 0.0)
    return min(scores) if scores else 1.0


def textures(folder, pattern):
    found = {}
    for name in sorted(os.listdir(folder)):
        match = pattern.match(name)
        if (match is None):
            continue
        try:
            found[match.group(1).lower()] = decode(os.path.join(folder, name))
        except Exception as error:
            print(f"  ! cannot decode {name}: {error}")
    return found


def main():
    parser = argparse.ArgumentParser(description = "asset hash -> live hash of a WuWa character's textures, by pixels")
    parser.add_argument("folder", help = "the download folder, e.g. 'Data/Mod Downloads/WuWa/Carlotta/4_0'")
    parser.add_argument("extracted", nargs = "+", help = "wwmiExtractDump.py's folder of each of the character's meshes")
    parser.add_argument("--prefix", required = True, help = "the prefix of the download folder's texture files")
    parser.add_argument("--threshold", type = float, default = 0.97)
    parser.add_argument("--margin", type = float, default = 0.05)
    parser.add_argument("--pair", action = "append", default = [], help = "<asset hash>=<live hash>: a pair judged by hand, eg. a texture the game redrew")
    parser.add_argument("--note", default = "", help = "the file's `_` entry: which dump, which version, what is missing and why")
    parser.add_argument("--out", help = "the json to write (default: print only)")
    args = parser.parse_args()

    assets = textures(args.folder, re.compile("^" + re.escape(args.prefix) + r"Texture([0-9a-f]{8})\.dds$", re.IGNORECASE))
    live = {}
    for folder in args.extracted:
        live.update(textures(folder, ExtractedName))
    print(f"{len(assets)} asset textures, {len(live)} in the dump")

    pairs, taken = {}, {}
    for asset, (size, pixels) in assets.items():
        ranked = sorted(((correlation(pixels, other), h) for h, (_, other) in live.items()), reverse = True)
        if (not ranked):
            raise SystemExit("the extracted folders hold no textures")
        (best, h), second = ranked[0], ranked[1] if len(ranked) > 1 else (-1.0, "-")
        # one picture the game ships at two sizes (Carlotta's c7918746 and fe16e9c4): the size decides
        close = [(score, other) for score, other in ranked if score >= args.threshold and best - score < args.margin]
        sameSize = [(score, other) for score, other in close if live[other][0] == size]
        if (len(close) > 1 and len(sameSize) == 1):
            best, h = sameSize[0]
            second = next((score, other) for score, other in ranked if (score, other) not in close) if len(ranked) > len(close) else (-1.0, "-")
        ok = best >= args.threshold and best - second[0] >= args.margin
        print(f"  {'pair ' if ok else '  ?  '} {asset} {size[0]}x{size[1]} -> {h} {live[h][0][0]}x{live[h][0][1]}  {best:.4f}  (next {second[1]} {second[0]:.4f})"
              + ("  the asset hash itself is bound" if asset in live else ""))
        if (ok):
            pairs[asset] = h
            taken.setdefault(h, []).append(asset)

    for h, owners in taken.items():
        sameSize = [asset for asset in owners if assets[asset][0] == live[h][0]]
        if (len(owners) > 1 and len(sameSize) == 1):
            dropped = [asset for asset in owners if asset != sameSize[0]]
            print(f"  {h} is {sameSize[0]}; the same picture at another size is left out: {', '.join(dropped)}")
            for asset in dropped:
                del pairs[asset]
        elif (len(owners) > 1):
            print(f"  ! {h} is claimed by {len(owners)}: {', '.join(owners)}")
    for judged in args.pair:
        asset, h = judged.lower().split("=")
        if (asset not in assets or h not in live or asset in pairs or h in taken):
            raise SystemExit(f"--pair {judged}: the asset hash must be in the folder, the live one in the dump, and neither paired already")
        print(f"  judged {asset} -> {h}")
        pairs[asset] = h
        taken[h] = [asset]
    for h in sorted(set(live) - set(taken)):
        print(f"  unclaimed in the dump: {h} {live[h][0][0]}x{live[h][0][1]}")
    print(f"{len(pairs)} of {len(assets)} paired")

    if (args.out):
        with open(args.out, "w", encoding = "utf-8", newline = "\r\n") as f:
            json.dump({"_": args.note, **dict(sorted(pairs.items()))}, f, indent = 2)
            f.write("\n")


if (__name__ == "__main__"):
    main()
