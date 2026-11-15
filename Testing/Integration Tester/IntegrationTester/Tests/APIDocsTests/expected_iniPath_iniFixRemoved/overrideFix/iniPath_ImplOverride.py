import sys
import os

from IntegrationTester.src.constants.ConfigKeys import ConfigKeys
from IntegrationTester.src.Config import Config

sys.path.insert(1, Config[ConfigKeys.SysPath])
import FixRaidenBoss2 as FRB


iniRunPath = FRB.FileService.parseOSPath(os.path.dirname(os.path.abspath(__file__)))

S = FRB.GIMISteps
RegRef = S.RegRef
RegValChecks = S.RegValChecks
TexEdit = S.TexEdit

ORFix = FRB.IniKeywords.ORFixPath
NNFix = r"CommandList\global\ORFix\NNFix"
TexFx = r"CommandList\TexFx\TN.0"


def darkenDiffuse(texFile):
    FRB.GammaFilter(FRB.ColourConsts.SRGBGamma.value).transform(texFile)

def makeFaceOpaque(texFile):
    pixels = bytearray(texFile.getPixels())
    pixels[3::4] = bytes([1]) * (len(pixels) // 4)
    texFile.setPixels(bytes(pixels), texFile.width, texFile.height)

def reflectionKeys(obj: str):
    return [f"ResourceRef{obj}Diffuse", f"ResourceRef{obj}LightMap", "$CharacterIB"]


# ==== Override how Kirara is fixed ======

# Kirara's body is drawn a second time as part of KiraraBoots' head, while KiraraBoots' own body is hidden
objs = [("head", ["head"]), ("body", ["body", "head"]), ("dress", ["dress"])]

def steps(run):
    return [S.split(run, objs),
            S.blendRemap(run),

            # Edit Kirara's body so that her body's skin tone matches with her face
            S.texEdit(run, objs, TexEdit("head", "ps-t1", "DarkenDiffuse", darkenDiffuse, srcObj = "body")),
            S.texEdit(run, objs, TexEdit("face", "ps-t0", "OpaqueFaceDiffuse", makeFaceOpaque, toReg = "ps-t1")),

            # ---- the rest is the same as the default fix ----
            S.firstIndex(run, objs),
            S.removeRegs(run, [("head", reflectionKeys("Head")), ("body", reflectionKeys("Body")), ("dress", reflectionKeys("Dress"))]),
            S.removeFixCalls(run, objs, True, [TexFx]),
            S.remapRegs(run, [("dress", [("ps-t1", [RegRef("ps-t0", RegValChecks.isDiffuse)], True),
                                         ("ps-t2", [RegRef("ps-t1", RegValChecks.isLightMap)], True)])]),
            S.rename(run, []),
            S.fixCalls(run, objs, [("head", [ORFix, TexFx]), ("body", [ORFix, TexFx]), ("dress", [NNFix, TexFx])]),
            S.remapHashes(run, objs),
            S.newVals(run, [("body", [("ib", "null")])]),
            S.faceSwap(run)]

FRB.CppStrategyOverrides.setFixer("Kirara", "KiraraBoots", S.fixer(steps, ["face"]))

# ========================================

remapService = FRB.RemapServiceCLI(path = iniRunPath, verbose = False, keepBackups = False)
remapService.fix()

FRB.CppStrategyOverrides.clear()
