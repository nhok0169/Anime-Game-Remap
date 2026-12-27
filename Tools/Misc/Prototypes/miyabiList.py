#
# ===== miyabiList =====
#
# Miyabi -> MiyabiBlossom (ZZZ) in the approved shape (AI Agent Help/Design/RemapFixerShape.md): a MigotoParser with a
# classifier and ONE list of edits, and for each target component a MigotoFixer with ONE list of edits around ONE
# GraphGroupRemap. The parser reads the mod: three collects (every line; each draw, with the ib and vb0 bound when it runs;
# each `handling`, with its condition), then one named GraphVarApply per decision over them. The fixer turns those decisions
# into the edits of its list.
#
# A ZZZ character is several components, each a mesh of its own (Body, Legs, Hair, HairShadow), and so is the skin. Each
# source component lands on one target component, so the fix is one fixer per TARGET component (MiyabiBlossomDress, ...: the
# remap graph's targets). Each keeps only its own component's graphs and writes its own block.
#
# The Python twin of the compiled ZZMI fix: the same steps in the same order, A/B'd byte for byte by
# Tools/Misc/Diagnostics/listAB.py.
#
#   py -3 miyabiList.py <mod folder> [--download normal]
#

import argparse
import os

import FixRaidenBoss2 as FRB

K, N, C = FRB.IniKeywords, FRB.IniNamingTools, FRB.GraphCollect
named = FRB.BaseIniGraphGroupEdit.named      # a step's name, the compiled list's
SECTIONS = FRB.IniParseRows.Sections

SOURCE, TARGET = "Miyabi", "MiyabiBlossom"
S = {modType.name: modType for modType in FRB.CppGlobalModTypes.all()}[SOURCE]
TT = {modType.name: modType for modType in FRB.CppGlobalModTypes.all()}[TARGET]
COMPILED_TARGETS = None                      # the skin's components are the remap's targets


# ============================================================================================================ ZZMI's facts
# (the game's, not the pair's: in the API they go on a ZZMI class, as WuWa's are on WWMIParser / WWMIFixer)

# the hash types that name a component's graphs, and the object each sorts into
HASH_KINDS = {"ib": "ib", "blend_vb": "blend", "texcoord_vb": "texcoord", "draw_vb": "vertexlimit", "position_vb": "position"}
ZZMI_TEXTURE = "Resource\\ZZMI\\"            # ZZMI's own texture slots: `Resource\ZZMI\LightMap = ref ResourceX`
SET_TEXTURES = "CommandList\\ZZMI\\SetTextures"
# ZZMI's own list that notes the textures the game binds, which it puts back after the draw
SAVE_TEXTURES = "CommandList\\SlotFix\\SaveDefault.All"
ROLE_NAMES = {"diffuse": "Diffuse", "lightmap": "LightMap", "materialmap": "MaterialMap", "normalmap": "NormalMap", "matcap": "Matcap"}
PRE_SKIN_OUTPUTS = ("so0", "copy so0")       # a pre-skin pass captures its stream-out into a buffer: `ResourceX = copy so0`
BAND_LEVELS, BAND_TOLERANCE = (0, 77, 128, 179, 255), 8     # a light map's red material bands, and how near one a texel is on it
POSITION_STRIDE, BLEND_STRIDE = 40, 32
# the texcoord layouts: 20 bytes is COLOR, TEXCOORD0 (half2), TEXCOORD1 (float2), TEXCOORD2 (half2); 24 appends a TEXCOORD3
# (half2), which back faces are textured through. A 20-byte draw reads TEXCOORD3 out of TEXCOORD2's bytes (a projection of the
# position), so a buffer narrowed from 24 bytes keeps its TEXCOORD3 there -- (24, 20) --, and widening copies TEXCOORD2 into the
# new element. Only PROJECTED_PASSES tint a surface through TEXCOORD2: in those the draw binds a buffer that kept it instead
TEXCOORD_LAYOUT = {(source, stride): [FRB.BufElementType("COLOR", "R8G8B8A8_UNORM", [FRB.BufUnorm("UNORM", 1) for _ in range(4)]),
                            FRB.BufElementType("TEXCOORD", "R16G16_FLOAT", [FRB.BufFloat16() for _ in range(2)]),
                            FRB.BufElementType("TEXCOORD1", "R32G32_FLOAT", [FRB.BufFloat() for _ in range(2)]),
                            FRB.BufElementType("TEXCOORD3" if source > stride else "TEXCOORD2", "R16G16_FLOAT", [FRB.BufFloat16() for _ in range(2)])]
                   + ([FRB.BufElementType("TEXCOORD3", "R16G16_FLOAT", [FRB.BufFloat16() for _ in range(2)])] if stride >= 24 else [])
                   for source, stride in ((20, 20), (24, 24), (20, 24), (24, 20))}
TEXCOORD_FILL = {"TEXCOORD3": "TEXCOORD2"}
PROJECTED_PASSES = ["fade"]                                                                     # NO TABLE YET
# the 24-byte layout with its two texture coordinates' names swapped: narrowed, it is a buffer FRONT faces read the back faces' from
TEXCOORD_INSIDE = [TEXCOORD_LAYOUT[(24, 24)][i] for i in (0, 4, 2, 3, 1)]
INSIDE_FRONT = "clockwise"      # the winding that makes the game's back faces front ones                                  # NO TABLE YET
# the game turns the normal of a back face round and leaves a front one's: the table with a draw's world matrices, how many rows it
# has, and the rows that turn its normals -- negated for that draw
INSIDE_WORLD = ("vs-cb1", 29, (4, 5, 6))                                                        # NO TABLE YET
FLIP_SHADER = """// a draw's world matrices, the ones for its normals negated
cbuffer World : register(b12) {{ uint4 world[{rows}]; }}
RWStructuredBuffer<uint4> flipped : register(u7);

[numthreads({rows}, 1, 1)]
void main(uint row : SV_DispatchThreadID)
{{
    flipped[row] = ({isNormal}) ? world[row] ^ 0x80000000 : world[row];
}}
"""


# ============================================================================================================ the pair

ROUTES = {"Body": "Dress", "Legs": "Body", "Hair": "Hair", "HairShadow": "HairShadow"}   # source component -> target's
CROSS = [("Body", "Legs")]      # a Body mesh the mod draws from the Legs slot goes back to the Body's, drawn after the Body's own draws: the
                                # two characters order their slots differently, so a mesh both draw shows the other slot's copy on the skin
HEAD = {"Body": ("Legs", {16})}  # component: (the one whose target draw has them, vertex groups its own target lacks). The skin's
                                # Dress has no head bone, so a mask or hat on her Body's is skinned on the skin's Body palette
# component: {vertex group: its rest pose's move, and the pose of the skin's bone it goes to}. The bones that move rest turned from the
# ones they go to: her elbow guard's (Legs 48) is the skin's forearm, and her jacket's and its straps' are the skin bones that follow
# them closest, 1 to 3 cm and up to 36 degrees off. Each move is its bone's own fit over the two outfits' skeletons at eight moments
# of the preview's idle; the poses are of the first of them, beside the chest's (Body 12's), and are here for every group that shares
# a vertex with one that moves. A bone in both of her meshes has one move in both, or their seam opens. The tassel at her waist
# (85 to 87) also stands 4 mm off the skirt, whose skin's cloth swings into its knot
REST_TRANSFORMS = {"Legs": {2: FRB.VGTransform(pose = [[0.9915, 0.1276, 0.0266, -0.0224], [-0.1294, 0.9884, 0.0798, -0.0833], [-0.0161, -0.0826, 0.9965, 0.0514]]),
                            3: FRB.VGTransform(pose = [[0.9322, -0.3459, -0.1065, 0.1360], [0.2689, 0.8588, -0.4360, 0.2487], [0.2423, 0.3778, 0.8936, 0.1332]]),
                            4: FRB.VGTransform(pose = [[-0.3697, -0.2506, -0.8947, 0.6615], [0.3751, -0.9212, 0.1031, -0.1148], [-0.8501, -0.2975, 0.4346, 0.5703]]),
                            6: FRB.VGTransform([[0.9990, -0.0454, -0.0012], [0.0453, 0.9982, -0.0389], [0.0029, 0.0388, 0.9992]], [0.0027, 0.0527, 0.0001], [[0.6297, -0.7476, 0.2111, -0.2631], [0.5677, 0.6284, 0.5318, -0.5715], [-0.5303, -0.2151, 0.8201, 0.2336]]),
                            7: FRB.VGTransform(pose = [[0.2756, -0.9451, -0.1099, -0.0066], [0.3867, 0.2109, 0.2348, -0.3039], [-0.6628, -0.2483, 0.6856, 0.3401]]),
                            8: FRB.VGTransform(pose = [[0.6297, -0.7476, 0.2111, -0.2631], [0.5677, 0.6284, 0.5318, -0.5715], [-0.5303, -0.2151, 0.8201, 0.2336]]),
                            9: FRB.VGTransform(pose = [[0.9893, 0.0833, 0.1201, -0.1396], [-0.0917, 0.9936, 0.0663, -0.0659], [-0.1138, -0.0766, 0.9905, 0.0572]]),
                            10: FRB.VGTransform(pose = [[0.9910, 0.0920, 0.0975, -0.0786], [-0.0718, 0.9786, -0.1930, 0.0958], [-0.1132, 0.1843, 0.9763, 0.0811]]),
                            18: FRB.VGTransform(pose = [[0.9985, 0.0537, -0.0108, 0.0172], [-0.0509, 0.9827, 0.1779, -0.1917], [0.0202, -0.1770, 0.9840, 0.0629]]),
                            21: FRB.VGTransform(pose = [[0.8501, -0.5258, -0.0296, -0.0541], [0.5262, 0.8503, 0.0113, 0.0010], [0.0192, -0.0252, 0.9995, 0.0607]]),
                            22: FRB.VGTransform([[0.9291, -0.3501, -0.1189], [0.3408, 0.9356, -0.0918], [0.1433, 0.0447, 0.9887]], [0.0124, -0.0356, -0.0187], [[1.0008, -0.2406, 0.0382, -0.0734], [0.2411, 1.0204, -0.0257, 0.0369], [-0.0286, 0.0381, 0.9497, 0.0724]]),
                            23: FRB.VGTransform(pose = [[0.9944, 0.0893, -0.0566, 0.1450], [-0.1056, 0.8556, -0.5067, 0.2085], [0.0032, 0.5098, 0.8603, 0.1082]]),
                            31: FRB.VGTransform(pose = [[0.6254, -0.7739, -0.0993, 0.0838], [0.7726, 0.6320, -0.0597, 0.1363], [0.1090, -0.0394, 0.9933, 0.1135]]),
                            32: FRB.VGTransform([[1.0000, 0.0012, -0.0027], [-0.0013, 1.0000, -0.0059], [0.0026, 0.0059, 1.0000]], [0.0017, 0.0049, -0.0003], [[0.6028, -0.7757, -0.1869, 0.1539], [0.7976, 0.5797, 0.1665, -0.0412], [-0.0208, -0.2494, 0.9682, 0.1466]]),
                            33: FRB.VGTransform([[1.0000, 0.0023, -0.0010], [-0.0023, 1.0000, 0.0047], [0.0010, -0.0047, 1.0000]], [0.0003, -0.0034, 0.0019], [[0.6048, -0.4881, -0.6293, 0.4253], [0.7928, 0.2942, 0.5337, -0.2580], [-0.0753, -0.8217, 0.5649, 0.5451]]),
                            47: FRB.VGTransform(pose = [[0.9842, 0.1763, 0.0154, -0.0076], [-0.1762, 0.9843, -0.0062, 0.0155], [-0.0163, 0.0034, 0.9999, 0.0509]]),
                            48: FRB.VGTransform([[0.8798, -0.4583, -0.1263], [0.4572, 0.7429, 0.4888], [-0.1302, -0.4878, 0.8632]], [0.1217, -0.4238, 0.1322], [[0.5917, -0.7688, 0.2425, -0.3051], [0.6006, 0.6211, 0.5035, -0.5329], [-0.5377, -0.1523, 0.8293, 0.2197]]),
                            49: FRB.VGTransform(pose = [[0.6247, -0.7787, -0.0588, 0.0459], [0.7789, 0.6267, -0.0249, 0.1050], [0.0562, -0.0303, 0.9980, 0.0992]]),
                            79: FRB.VGTransform(pose = [[0.9099, 0.3728, 0.1818, -0.2246], [-0.3837, 0.9231, 0.0273, -0.0111], [-0.1577, -0.0946, 0.9829, 0.0711]]),
                            80: FRB.VGTransform([[0.9962, 0.0727, 0.0471], [-0.0676, 0.9924, -0.1025], [-0.0542, 0.0989, 0.9936]], [-0.0743, 0.1409, 0.0109], [[0.9985, 0.0537, -0.0108, 0.0172], [-0.0509, 0.9827, 0.1779, -0.1917], [0.0202, -0.1770, 0.9840, 0.0629]]),
                            81: FRB.VGTransform([[0.9916, 0.0657, -0.1112], [-0.0763, 0.9926, -0.0943], [0.1042, 0.1020, 0.9893]], [0.0988, 0.1329, -0.0029], [[0.9985, 0.0537, -0.0108, 0.0172], [-0.0509, 0.9827, 0.1779, -0.1917], [0.0202, -0.1770, 0.9840, 0.0629]]),
                            82: FRB.VGTransform([[0.9996, -0.0080, -0.0261], [0.0048, 0.9927, -0.1204], [0.0269, 0.1202, 0.9924]], [0.0238, 0.1226, -0.0047], [[0.9915, 0.1276, 0.0266, -0.0224], [-0.1294, 0.9884, 0.0798, -0.0833], [-0.0161, -0.0826, 0.9965, 0.0514]]),
                            83: FRB.VGTransform([[0.9996, -0.0081, -0.0252], [0.0050, 0.9927, -0.1208], [0.0260, 0.1206, 0.9924]], [0.0228, 0.1230, -0.0046], [[0.9915, 0.1276, 0.0266, -0.0224], [-0.1294, 0.9884, 0.0798, -0.0833], [-0.0161, -0.0826, 0.9965, 0.0514]]),
                            84: FRB.VGTransform([[0.9974, 0.0087, -0.0720], [-0.0060, 0.9993, 0.0376], [0.0723, -0.0371, 0.9967]], [0.0815, -0.0381, -0.0057], [[0.9966, 0.0809, 0.0151, -0.0110], [-0.0808, 0.9967, -0.0064, 0.0161], [-0.0156, 0.0052, 0.9999, 0.0510]]),
                            85: FRB.VGTransform([[0.9697, 0.0568, -0.2377], [-0.0855, 0.9900, -0.1126], [0.2289, 0.1295, 0.9648]], [0.2286, 0.1525, 0.0063], [[0.9985, 0.0537, -0.0108, 0.0172], [-0.0509, 0.9827, 0.1779, -0.1917], [0.0202, -0.1770, 0.9840, 0.0629]]),
                            86: FRB.VGTransform([[0.9469, -0.3058, -0.0991], [0.3080, 0.9514, 0.0073], [0.0920, -0.0375, 0.9951]], [0.1368, 0.0138, 0.0143], [[0.9915, 0.1276, 0.0266, -0.0224], [-0.1294, 0.9884, 0.0798, -0.0833], [-0.0161, -0.0826, 0.9965, 0.0514]]),
                            87: FRB.VGTransform([[0.9471, -0.3062, -0.0966], [0.3080, 0.9514, 0.0046], [0.0905, -0.0341, 0.9953]], [0.1341, 0.0168, 0.0137], [[0.9915, 0.1276, 0.0266, -0.0224], [-0.1294, 0.9884, 0.0798, -0.0833], [-0.0161, -0.0826, 0.9965, 0.0514]]),
                            88: FRB.VGTransform([[0.9475, -0.3041, -0.0986], [0.2856, 0.9438, -0.1663], [0.1436, 0.1295, 0.9811]], [0.0540, 0.1586, 0.0702], [[0.9782, -0.2060, -0.0258, 0.0542], [0.2036, 0.9269, 0.3153, -0.3403], [-0.0410, -0.3137, 0.9486, 0.1242]]),
                            89: FRB.VGTransform([[0.9475, -0.3042, -0.0985], [0.2855, 0.9435, -0.1681], [0.1440, 0.1311, 0.9808]], [0.0539, 0.1605, 0.0704], [[0.9782, -0.2060, -0.0258, 0.0542], [0.2036, 0.9269, 0.3153, -0.3403], [-0.0410, -0.3137, 0.9486, 0.1242]]),
                            90: FRB.VGTransform([[0.9694, 0.2378, 0.0616], [-0.2377, 0.9713, -0.0081], [-0.0617, -0.0068, 0.9981]], [-0.0035, -0.0291, -0.0072], [[0.9919, -0.1338, -0.0814, 0.1431], [0.0783, 0.8900, -0.4681, 0.2302], [0.1332, 0.4612, 0.8799, 0.1229]]),
                            91: FRB.VGTransform(pose = [[0.8774, 0.4785, -0.0348, 0.1680], [-0.4795, 0.8770, -0.0323, 0.1739], [0.0151, 0.0450, 0.9989, 0.0683]]),
                            92: FRB.VGTransform(pose = [[0.8501, -0.5258, -0.0288, -0.0541], [0.5262, 0.8503, 0.0093, 0.0010], [0.0196, -0.0231, 0.9995, 0.0609]]),
                            93: FRB.VGTransform([[0.9996, 0.0015, -0.0281], [-0.0024, 0.9994, -0.0332], [0.0281, 0.0332, 0.9991]], [0.0330, 0.0388, 0.0017], [[0.9966, 0.0809, 0.0151, -0.0110], [-0.0808, 0.9967, -0.0064, 0.0161], [-0.0156, 0.0052, 0.9999, 0.0510]]),
                            94: FRB.VGTransform([[0.9993, -0.0105, -0.0360], [0.0041, 0.9848, -0.1734], [0.0373, 0.1731, 0.9842]], [0.0338, 0.1761, -0.0007], [[0.9915, 0.1276, 0.0266, -0.0224], [-0.1294, 0.9884, 0.0798, -0.0833], [-0.0161, -0.0826, 0.9965, 0.0514]]),
                            95: FRB.VGTransform([[0.9470, -0.3078, -0.0924], [0.3095, 0.9509, 0.0043], [0.0866, -0.0327, 0.9957]], [0.1301, 0.0171, 0.0130], [[0.9915, 0.1276, 0.0266, -0.0224], [-0.1294, 0.9884, 0.0798, -0.0833], [-0.0161, -0.0826, 0.9965, 0.0514]]),
                            96: FRB.VGTransform([[0.9474, -0.3044, -0.0993], [0.2849, 0.9429, -0.1725], [0.1461, 0.1351, 0.9800]], [0.0547, 0.1649, 0.0714], [[0.9782, -0.2060, -0.0258, 0.0542], [0.2036, 0.9269, 0.3153, -0.3403], [-0.0410, -0.3137, 0.9486, 0.1242]])},
                   "Body": {0: FRB.VGTransform([[0.9996, -0.0081, -0.0252], [0.0050, 0.9927, -0.1208], [0.0260, 0.1206, 0.9924]], [0.0228, 0.1230, -0.0046], [[1.0000, 0.0000, 0.0000, 0.0000], [0.0000, 1.0000, 0.0000, 0.0000], [0.0000, 0.0000, 1.0000, 0.0000]]),
                            1: FRB.VGTransform([[0.9993, -0.0105, -0.0360], [0.0041, 0.9848, -0.1734], [0.0373, 0.1731, 0.9842]], [0.0338, 0.1761, -0.0007], [[1.0000, 0.0000, 0.0000, 0.0000], [0.0000, 1.0000, 0.0000, 0.0000], [0.0000, 0.0000, 1.0000, 0.0000]]),
                            2: FRB.VGTransform([[0.9471, -0.3062, -0.0966], [0.3080, 0.9514, 0.0046], [0.0905, -0.0341, 0.9953]], [0.1341, 0.0168, 0.0137], [[1.0000, 0.0000, 0.0000, 0.0000], [0.0000, 1.0000, 0.0000, 0.0000], [0.0000, 0.0000, 1.0000, 0.0000]]),
                            3: FRB.VGTransform([[0.9470, -0.3078, -0.0924], [0.3095, 0.9509, 0.0043], [0.0866, -0.0327, 0.9957]], [0.1301, 0.0171, 0.0130], [[1.0000, 0.0000, 0.0000, 0.0000], [0.0000, 1.0000, 0.0000, 0.0000], [0.0000, 0.0000, 1.0000, 0.0000]]),
                            4: FRB.VGTransform([[0.9916, 0.0657, -0.1112], [-0.0763, 0.9926, -0.0943], [0.1042, 0.1020, 0.9893]], [0.0988, 0.1329, -0.0029], [[0.9962, -0.0711, -0.0496, 0.0531], [0.0755, 0.9928, 0.0932, -0.1030], [0.0427, -0.0966, 0.9944, 0.0039]]),
                            5: FRB.VGTransform([[0.9697, 0.0568, -0.2377], [-0.0855, 0.9900, -0.1126], [0.2289, 0.1295, 0.9648]], [0.2286, 0.1525, 0.0063], [[0.9962, -0.0711, -0.0496, 0.0531], [0.0755, 0.9928, 0.0932, -0.1030], [0.0427, -0.0966, 0.9944, 0.0039]]),
                            6: FRB.VGTransform([[0.9475, -0.3042, -0.0985], [0.2855, 0.9435, -0.1681], [0.1440, 0.1311, 0.9808]], [0.0539, 0.1605, 0.0704], [[0.9442, -0.3191, -0.0817, 0.1081], [0.3294, 0.9157, 0.2300, -0.2502], [0.0014, -0.2441, 0.9697, 0.0541]]),
                            7: FRB.VGTransform([[0.9474, -0.3044, -0.0993], [0.2849, 0.9429, -0.1725], [0.1461, 0.1351, 0.9800]], [0.0547, 0.1649, 0.0714], [[0.9442, -0.3191, -0.0817, 0.1081], [0.3294, 0.9157, 0.2300, -0.2502], [0.0014, -0.2441, 0.9697, 0.0541]]),
                            8: FRB.VGTransform([[0.9974, 0.0087, -0.0720], [-0.0060, 0.9993, 0.0376], [0.0723, -0.0371, 0.9967]], [0.0815, -0.0381, -0.0057], [[0.9988, -0.0489, -0.0003, -0.0015], [0.0486, 0.9950, -0.0870, 0.0998], [0.0046, 0.0868, 0.9962, 0.0078]]),
                            9: FRB.VGTransform([[0.9938, 0.0228, -0.1087], [-0.0092, 0.9923, 0.1238], [0.1106, -0.1221, 0.9863]], [0.1198, -0.1250, -0.0059], [[0.9988, -0.0489, -0.0003, -0.0015], [0.0486, 0.9950, -0.0870, 0.0998], [0.0046, 0.0868, 0.9962, 0.0078]]),
                            10: FRB.VGTransform(pose = [[0.9988, -0.0489, -0.0003, -0.0015], [0.0486, 0.9950, -0.0870, 0.0998], [0.0046, 0.0868, 0.9962, 0.0078]]),
                            11: FRB.VGTransform(pose = [[0.9543, 0.2517, 0.1609, -0.2101], [-0.2501, 0.9677, -0.0310, 0.0440], [-0.1635, -0.0107, 0.9865, 0.0200]]),
                            12: FRB.VGTransform(pose = [[1.0000, 0.0000, 0.0000, 0.0000], [0.0000, 1.0000, 0.0000, 0.0000], [0.0000, 0.0000, 1.0000, 0.0000]]),
                            13: FRB.VGTransform(pose = [[0.5595, -0.8190, 0.1273, -0.1784], [0.6852, 0.5435, 0.4849, -0.5283], [-0.4663, -0.1841, 0.8653, 0.1361]]),
                            14: FRB.VGTransform(pose = [[0.9945, -0.0447, 0.0945, -0.1185], [0.0450, 0.9990, -0.0009, 0.0018], [-0.0943, 0.0051, 0.9955, 0.0041]]),
                            15: FRB.VGTransform([[0.8918, -0.2940, 0.3439], [0.0925, 0.8626, 0.4974], [-0.4428, -0.4117, 0.7965]], [-0.4441, -0.6149, 0.2165], [[0.9945, -0.0447, 0.0945, -0.1185], [0.0450, 0.9990, -0.0009, 0.0018], [-0.0943, 0.0051, 0.9955, 0.0041]]),
                            17: FRB.VGTransform(pose = [[0.9989, -0.0029, 0.0473, -0.0611], [0.0121, 0.9807, -0.1951, 0.2527], [-0.0458, 0.1954, 0.9796, 0.0216]]),
                            18: FRB.VGTransform([[0.9996, 0.0015, -0.0281], [-0.0024, 0.9994, -0.0332], [0.0281, 0.0332, 0.9991]], [0.0330, 0.0388, 0.0017], [[0.9988, -0.0489, -0.0003, -0.0015], [0.0486, 0.9950, -0.0870, 0.0998], [0.0046, 0.0868, 0.9962, 0.0078]]),
                            19: FRB.VGTransform([[0.9962, 0.0727, 0.0471], [-0.0676, 0.9924, -0.1025], [-0.0542, 0.0989, 0.9936]], [-0.0743, 0.1409, 0.0109], [[0.9962, -0.0711, -0.0496, 0.0531], [0.0755, 0.9928, 0.0932, -0.1030], [0.0427, -0.0966, 0.9944, 0.0039]]),
                            20: FRB.VGTransform([[0.9475, -0.3041, -0.0986], [0.2856, 0.9438, -0.1663], [0.1436, 0.1295, 0.9811]], [0.0540, 0.1586, 0.0702], [[0.9442, -0.3191, -0.0817, 0.1081], [0.3294, 0.9157, 0.2300, -0.2502], [0.0014, -0.2441, 0.9697, 0.0541]]),
                            21: FRB.VGTransform(pose = [[0.5595, -0.8190, 0.1273, -0.1784], [0.6852, 0.5435, 0.4849, -0.5283], [-0.4663, -0.1841, 0.8653, 0.1361]]),
                            22: FRB.VGTransform(pose = [[0.5845, -0.7967, -0.1537, 0.1357], [0.7993, 0.5980, -0.0602, 0.1181], [0.1399, -0.0877, 0.9863, 0.0789]]),
                            23: FRB.VGTransform([[0.9469, -0.3058, -0.0991], [0.3080, 0.9514, 0.0073], [0.0920, -0.0375, 0.9951]], [0.1368, 0.0138, 0.0143], [[1.0000, 0.0000, 0.0000, 0.0000], [0.0000, 1.0000, 0.0000, 0.0000], [0.0000, 0.0000, 1.0000, 0.0000]]),
                            24: FRB.VGTransform(pose = [[0.5403, 0.6056, 0.5841, -0.7165], [-0.3607, 0.7939, -0.4895, 0.6406], [-0.7602, 0.0538, 0.6475, 0.5054]]),
                            25: FRB.VGTransform([[0.9996, -0.0080, -0.0261], [0.0048, 0.9927, -0.1204], [0.0269, 0.1202, 0.9924]], [0.0238, 0.1226, -0.0047], [[1.0000, 0.0000, 0.0000, 0.0000], [0.0000, 1.0000, 0.0000, 0.0000], [0.0000, 0.0000, 1.0000, 0.0000]]),
                            38: FRB.VGTransform(pose = [[0.5177, -0.8526, -0.0712, 0.0426], [0.8449, 0.5225, -0.1145, 0.1909], [0.1348, -0.0009, 0.9909, 0.0644]]),
                            39: FRB.VGTransform(pose = [[0.5184, -0.8485, -0.1068, 0.0759], [0.8345, 0.5292, -0.1537, 0.2255], [0.1869, -0.0094, 0.9823, 0.0822]]),
                            40: FRB.VGTransform([[1.0000, 0.0012, -0.0027], [-0.0013, 1.0000, -0.0059], [0.0026, 0.0059, 1.0000]], [0.0017, 0.0049, -0.0003], [[0.4948, -0.8401, -0.2225, 0.1679], [0.8670, 0.4946, 0.0608, 0.0563], [0.0590, -0.2229, 0.9730, 0.1029]]),
                            41: FRB.VGTransform([[1.0000, 0.0023, -0.0010], [-0.0023, 1.0000, 0.0047], [0.0010, -0.0047, 1.0000]], [0.0003, -0.0034, 0.0019], [[0.4983, -0.5087, -0.7021, 0.4585], [0.8670, 0.2964, 0.4006, -0.1563], [0.0043, -0.8083, 0.5887, 0.4899]]),
                            42: FRB.VGTransform(pose = [[0.9989, 0.0474, 0.0000, 0.0019], [-0.0472, 0.9951, -0.0867, 0.0996], [-0.0041, 0.0866, 0.9962, 0.0078]]),
                            43: FRB.VGTransform(pose = [[0.9962, -0.0711, -0.0496, 0.0531], [0.0755, 0.9928, 0.0932, -0.1030], [0.0427, -0.0966, 0.9944, 0.0039]]),
                            44: FRB.VGTransform([[0.9990, -0.0454, -0.0012], [0.0453, 0.9982, -0.0389], [0.0029, 0.0388, 0.9992]], [0.0027, 0.0527, 0.0001], [[0.5595, -0.8190, 0.1273, -0.1784], [0.6852, 0.5435, 0.4849, -0.5283], [-0.4663, -0.1841, 0.8653, 0.1361]]),
                            45: FRB.VGTransform(pose = [[0.9861, -0.1480, -0.0759, 0.0779], [0.1512, 0.9878, 0.0384, -0.0478], [0.0693, -0.0494, 0.9964, 0.0030]]),
                            46: FRB.VGTransform(pose = [[0.9899, -0.1357, -0.0419, 0.0443], [0.1386, 0.9874, 0.0763, -0.0869], [0.0311, -0.0813, 0.9962, -0.0011]]),
                            47: FRB.VGTransform(pose = [[0.9903, -0.1317, 0.0454, -0.0438], [0.1325, 0.9911, -0.0149, 0.0043], [-0.0430, 0.0208, 0.9989, -0.0088]]),
                            48: FRB.VGTransform(pose = [[0.9846, -0.1631, -0.0629, 0.0637], [0.1690, 0.9801, 0.1042, -0.1130], [0.0447, -0.1132, 0.9926, 0.0005]]),
                            49: FRB.VGTransform(pose = [[0.9974, -0.0068, 0.0711, -0.0442], [0.0179, 0.9874, -0.1573, 0.0820], [-0.0691, 0.1581, 0.9850, -0.0045]]),
                            50: FRB.VGTransform([[1.0000, 0.0035, 0.0012], [-0.0035, 1.0000, -0.0072], [-0.0012, 0.0072, 1.0000]], [-0.0010, 0.0043, -0.0002], [[0.9927, 0.0841, -0.0864, 0.0532], [-0.1037, 0.9611, -0.2559, 0.1226], [0.0615, 0.2629, 0.9628, 0.0317]]),
                            51: FRB.VGTransform(pose = [[0.9801, 0.0759, -0.1834, 0.1073], [-0.1170, 0.9674, -0.2248, 0.1387], [0.1604, 0.2418, 0.9570, 0.0242]]),
                            52: FRB.VGTransform(pose = [[0.9946, 0.0066, -0.1038, 0.0655], [-0.0249, 0.9842, -0.1753, 0.1173], [0.1010, 0.1769, 0.9790, 0.0092]]),
                            57: FRB.VGTransform(pose = [[0.9879, -0.1511, -0.0336, 0.0562], [0.1509, 0.9885, -0.0098, 0.0123], [0.0347, 0.0046, 0.9994, 0.0115]]),
                            59: FRB.VGTransform(pose = [[0.9311, -0.3090, 0.1941, -0.0751], [0.2556, 0.9319, 0.2575, -0.1616], [-0.2604, -0.1901, 0.9466, 0.0787]]),
                            62: FRB.VGTransform(pose = [[0.9741, -0.1460, -0.1726, 0.1662], [0.1384, 0.9888, -0.0554, 0.0302], [0.1788, 0.0301, 0.9834, 0.0221]]),
                            63: FRB.VGTransform(pose = [[0.9907, -0.1249, -0.0541, 0.0602], [0.1257, 0.9920, 0.0114, -0.0389], [0.0523, -0.0181, 0.9985, 0.0036]]),
                            64: FRB.VGTransform(pose = [[0.9869, -0.0633, -0.1481, 0.1233], [0.0901, 0.9791, 0.1821, -0.1486], [0.1335, -0.1931, 0.9721, 0.0121]]),
                            65: FRB.VGTransform(pose = [[0.9480, -0.2907, -0.1295, 0.1214], [0.2820, 0.9560, -0.0812, 0.0432], [0.1474, 0.0405, 0.9883, 0.0080]]),
                            66: FRB.VGTransform([[0.9998, 0.0177, -0.0038], [-0.0178, 0.9997, -0.0145], [0.0035, 0.0145, 0.9999]], [0.0044, 0.0167, -0.0003], [[0.9461, -0.2812, -0.1610, 0.1446], [0.2685, 0.9585, -0.0962, 0.0502], [0.1813, 0.0478, 0.9823, 0.0113]]),
                            67: FRB.VGTransform(pose = [[0.9439, -0.2884, -0.1606, 0.1440], [0.2784, 0.9569, -0.0820, 0.0389], [0.1773, 0.0327, 0.9836, 0.0095]]),
                            68: FRB.VGTransform(pose = [[0.9774, -0.1429, -0.1558, 0.1539], [0.1395, 0.9897, -0.0325, 0.0132], [0.1588, 0.0100, 0.9873, 0.0172]]),
                            69: FRB.VGTransform(pose = [[0.9953, -0.0963, 0.0071, 0.0029], [0.0964, 0.9953, -0.0096, -0.0173], [-0.0061, 0.0102, 0.9999, -0.0078]]),
                            70: FRB.VGTransform([[0.9998, -0.0181, 0.0020], [0.0181, 0.9998, 0.0117], [-0.0023, -0.0116, 0.9999]], [-0.0028, -0.0143, 0.0006], [[0.9462, -0.2785, -0.1649, 0.1479], [0.2611, 0.9579, -0.1197, 0.0737], [0.1913, 0.0702, 0.9790, 0.0107]]),
                            71: FRB.VGTransform([[0.9927, -0.0523, -0.1087], [0.0604, 0.9955, 0.0727], [0.1044, -0.0788, 0.9914]], [0.1055, -0.0645, 0.0083], [[0.9953, -0.0963, 0.0071, 0.0029], [0.0964, 0.9953, -0.0096, -0.0173], [-0.0061, 0.0102, 0.9999, -0.0078]]),
                            72: FRB.VGTransform(pose = [[0.9966, -0.0824, -0.0094, 0.0016], [0.0814, 0.9938, -0.0757, 0.0527], [0.0156, 0.0747, 0.9971, -0.0054]]),
                            74: FRB.VGTransform(pose = [[0.9835, -0.1063, -0.1463, 0.1463], [0.0846, 0.9854, -0.1475, 0.1386], [0.1598, 0.1327, 0.9782, 0.0122]]),
                            76: FRB.VGTransform(pose = [[0.9970, 0.0109, -0.0766, 0.0745], [-0.0182, 0.9953, -0.0954, 0.1068], [0.0752, 0.0965, 0.9925, 0.0059]]),
                            77: FRB.VGTransform(pose = [[0.9839, -0.1506, -0.0959, 0.1037], [0.1463, 0.9880, -0.0502, 0.0434], [0.1023, 0.0354, 0.9941, 0.0053]]),
                            78: FRB.VGTransform(pose = [[0.9798, -0.1435, -0.1392, 0.1419], [0.1353, 0.9885, -0.0671, 0.0595], [0.1472, 0.0469, 0.9880, 0.0053]]),
                            79: FRB.VGTransform([[0.9977, 0.0378, 0.0556], [-0.0293, 0.9889, -0.1455], [-0.0605, 0.1435, 0.9878]], [-0.0435, 0.1486, 0.0152], [[0.9462, -0.2785, -0.1649, 0.1479], [0.2611, 0.9579, -0.1197, 0.0737], [0.1913, 0.0702, 0.9790, 0.0107]]),
                            80: FRB.VGTransform(pose = [[0.9729, -0.2146, -0.0861, 0.0841], [0.2200, 0.9738, 0.0576, -0.0726], [0.0715, -0.0750, 0.9946, 0.0027]]),
                            81: FRB.VGTransform(pose = [[0.9837, -0.1310, -0.1232, 0.1268], [0.1372, 0.9896, 0.0433, -0.0525], [0.1163, -0.0595, 0.9914, 0.0070]]),
                            82: FRB.VGTransform(pose = [[0.9857, -0.1577, -0.0586, 0.0604], [0.1603, 0.9862, 0.0425, -0.0597], [0.0511, -0.0513, 0.9974, 0.0016]]),
                            83: FRB.VGTransform([[0.9849, -0.0453, -0.1669], [0.0313, 0.9959, -0.0854], [0.1701, 0.0789, 0.9823]], [0.1587, 0.0903, 0.0213], [[0.9857, -0.1577, -0.0586, 0.0604], [0.1603, 0.9862, 0.0425, -0.0597], [0.0511, -0.0513, 0.9974, 0.0016]]),
                            84: FRB.VGTransform([[0.9921, -0.1211, -0.0312], [0.1164, 0.9855, -0.1235], [0.0457, 0.1189, 0.9918]], [0.0265, 0.1137, 0.0097], [[0.9861, -0.1480, -0.0759, 0.0779], [0.1512, 0.9878, 0.0384, -0.0478], [0.0693, -0.0494, 0.9964, 0.0030]]),
                            85: FRB.VGTransform([[0.9911, -0.0853, -0.1022], [0.1067, 0.9681, 0.2265], [0.0796, -0.2354, 0.9686]], [0.1019, -0.2286, 0.0141], [[0.9962, -0.0711, -0.0496, 0.0531], [0.0755, 0.9928, 0.0932, -0.1030], [0.0427, -0.0966, 0.9944, 0.0039]]),
                            86: FRB.VGTransform([[0.9920, -0.0979, -0.0795], [0.1051, 0.9902, 0.0924], [0.0696, -0.1000, 0.9925]], [0.0786, -0.0977, 0.0030], [[0.9962, -0.0711, -0.0496, 0.0531], [0.0755, 0.9928, 0.0932, -0.1030], [0.0427, -0.0966, 0.9944, 0.0039]]),
                            87: FRB.VGTransform([[0.9938, -0.0892, -0.0669], [0.0953, 0.9910, 0.0945], [0.0578, -0.1003, 0.9933]], [0.0677, -0.1003, 0.0012], [[0.9962, -0.0711, -0.0496, 0.0531], [0.0755, 0.9928, 0.0932, -0.1030], [0.0427, -0.0966, 0.9944, 0.0039]]),
                            88: FRB.VGTransform([[0.9991, 0.0411, 0.0077], [-0.0417, 0.9941, 0.1002], [-0.0036, -0.1004, 0.9949]], [-0.0047, -0.1234, -0.0010], [[1.0000, 0.0000, 0.0000, 0.0000], [0.0000, 1.0000, 0.0000, 0.0000], [0.0000, 0.0000, 1.0000, 0.0000]]),
                            89: FRB.VGTransform([[0.9997, 0.0223, 0.0106], [-0.0235, 0.9909, 0.1327], [-0.0076, -0.1329, 0.9911]], [-0.0101, -0.1619, -0.0004], [[1.0000, 0.0000, 0.0000, 0.0000], [0.0000, 1.0000, 0.0000, 0.0000], [0.0000, 0.0000, 1.0000, 0.0000]]),
                            90: FRB.VGTransform([[0.9998, -0.0027, -0.0174], [0.0047, 0.9931, 0.1168], [0.0169, -0.1169, 0.9930]], [0.0209, -0.1427, -0.0011], [[1.0000, 0.0000, 0.0000, 0.0000], [0.0000, 1.0000, 0.0000, 0.0000], [0.0000, 0.0000, 1.0000, 0.0000]])}}
BAND_MOVES = {}                 # none: a light map band picks its tint out of the draw's ps-cb3, and every draw binds HER table (FROZEN)
# the texture roles each component carries, by hash type: (hash type, role, whether a role the mod recolours by no hash gets
# her game texture). The sword's textures differ per outfit and its ibs do not: its recolours are carried, never defaulted
OUTFIT = [("tex_a_diffuse", "diffuse", True), ("tex_a_lightmap", "lightmap", True), ("tex_a_materialmap", "materialmap", True)]
TEXTURES = {"Body": OUTFIT + [("tex_weapon_diffuse", "weapondiffuse", False), ("tex_weapon_lightmap", "weaponlightmap", False),
                              ("tex_weapon_materialmap", "weaponmaterialmap", False)],
            "Legs": OUTFIT, "Hair": [], "HairShadow": []}
# the roles whose texture differs per component under ONE hash (the game streams it, and the hash is of its size and format): replaced
# by hash in the component's own draw only, under any recolour of the mod's
STREAMED = {"Body": [("tex_a_normalmap", "normalmap")], "Legs": [("tex_a_normalmap", "normalmap")]}

# ---- game data with NO TABLE YET: each is a proposed row of a versioned table ----
# IndexData / IndexCountData: each component's draw slots -- name: (source first index, target first index, target index count)
SLOTS = {"Body": {"a": ("0", "0", 24567)}, "Legs": {"a": ("0", "0", 56682)},
         "Hair": {"a": ("0", "0", 14916), "b": ("15132", "14916", 6702)}, "HairShadow": {"a": ("0", "0", 6702)}}
TEXCOORD_STRIDES = {"Body": (24, 20), "Legs": (20, 20), "Hair": (20, 20), "HairShadow": (24, 24)}   # (source, target) bytes
# TextureRegisters: each role's register, per pass -- the outline shader reads two of them, on registers of its own
ROLE_REGS = {"main": {"diffuse": "ps-t3", "lightmap": "ps-t5", "materialmap": "ps-t6", "normalmap": "ps-t4"},
             "fade": {"diffuse": "ps-t3", "lightmap": "ps-t5", "materialmap": "ps-t6", "normalmap": "ps-t4"},
             "outline": {"diffuse": "ps-t2", "lightmap": "ps-t3"}}
# HashData / VertexCountData / IndexCountData: her hair accessories (name, ib, vertices, indices, and the hashes of its
# vertex buffers: drawn, position, texcoord, blend), drawn by her base outfit only -- a mod skips one by any of its hashes
EXTRAS = {"Hair": [("HairAccessory1", "ef64351c", 72, 240, ["ca9f101d", "a0f5ca1d", "c46ed024", "79c94799"]),
                   ("HairAccessory2", "4b465238", 96, 144, ["05485a02", "7927e483", "1cb155dc", "a69b6bc7"])]}
# HashData: the objects the target's game draws for its own outfit only, hidden when the mod draws the component -- (name, ib)
HIDDEN = {}
# VertexCountData / IndexCountData: the components that make up the outfit; and the meshes that only fit each other: (vertices, the indices of
# each slot). When a mod draws or recolours a component of the outfit, a mesh it leaves to the game is drawn from the source's own game
# mesh, or the target's would show
OUTFIT_COMPONENTS = ["Body", "Legs"]
MESHES = {"Body": (7747, [26925]), "Legs": (9791, [36957]), "Hair": (6544, [15132, 6702])}
# her own material tables, per pass: the skin's Body draws have the stocking material switched off in their ps-cb3, and its
# Dress draws carry the skin's own per-material colours. Their layout is the game version's (3.4 added five rows), so each
# version has its own copy: (register, per pass, versions).
FROZEN = {"Legs": [("ps-cb3", [("51840.1", "LegsMainCb3"), ("51840.2", "LegsOutlineCb3")], ["3.2", "3.4"])],
          "Body": [("ps-cb3", [("51840.1", "BodyMainCb3"), ("51840.2", "BodyOutlineCb3")], ["3.2", "3.4"])]}
# a table the game animates in one pass: one of her frozen copies, with the rows it animates taken from the table the skin's draw has
# there -- component: (register, pass, the copy, the live rows, the table's rows). As she fades in the game dims the glow in four rows
# of ps-cb3, the same on every draw, and the rest of the table is her main pass's. 3DMigoto copies no part of a buffer, so a compute
# shader of the fix's own merges the two
MERGED = {"Legs": [("ps-cb3", "fade", "LegsMainCb3", (25, 26, 95, 96), 133)],
          "Body": [("ps-cb3", "fade", "BodyMainCb3", (25, 26, 95, 96), 133)]}
MERGE_SHADER = """// the rows the game animates from its own table, every other row from the source character's
cbuffer Live : register(b12) {{ float4 live[{rows}]; }}
cbuffer Table : register(b13) {{ float4 source[{rows}]; }}
RWStructuredBuffer<float4> merged : register(u7);

[numthreads({rows}, 1, 1)]
void main(uint row : SV_DispatchThreadID)
{{
    merged[row] = ({isLive}) ? live[row] : source[row];
}}
"""
# her game textures every draw of hers reads, and the skin's draws read their own of: (role, register) -- her matcap
GAME_TEXTURES = {"Body": [("matcap", "ps-t7")], "Legs": [("matcap", "ps-t7")], "Hair": [("matcap", "ps-t7")]}
DOWNLOADS = ("ZZZ", "Miyabi", "3_2")        # the extras' version folder, once these files have rows

# ---- the pair's choices over versioned tables ----
# the passes the extras and her Legs table are drawn in: (label, the skin's draw, its pass, filter_index) -- the shader is the
# draw's DrawPasses row `<pass>.ps` at the run's target version
PASSES = [("MainPS", "BodyA", "main", "51840.1"), ("OutlinePS", "BodyA", "outline", "51840.2"), ("FadePS", "BodyA", "fade", "51840.3")]

# a component's game mesh: each file's register, the graphs that bind it, its name in the download folder, its extension and its resource's keys
GAME_MESH_FILES = {c: {"Position": (K.Vb0, ["blend"], "Position", ".buf", [(K.Type, "Buffer"), (K.Stride, str(POSITION_STRIDE))]),
                       "Texcoord": (K.Vb1, ["texcoord"], "Texcoord", ".buf", [(K.Type, "Buffer"), (K.Stride, str(TEXCOORD_STRIDES[c][0]))]),
                       "Blend": ("vb2", ["blend"], "Blend", ".buf", [(K.Type, "Buffer"), (K.Stride, str(BLEND_STRIDE))]),
                       **{"IB" + slot.upper(): (K.Ib, ["ib"], slot.upper(), ".ib", [(K.Type, "Buffer"), (K.Format, "DXGI_FORMAT_R32_UINT")]) for slot in SLOTS[c]}}
                   for c in MESHES}

# the filter_index of the target's own blend and ib of such a component: still bound when the fix's sections run, which are the last on
# them, unless another mod (its hair in a mod of its own) has bound its own -- which is drawn then, not the game mesh
GAME_BLEND, GAME_IB = "51840.4", "51840.5"

# each component's objects: its slots, the objects its hash types sort into, and its texture roles
OBJS = {c: list(dict.fromkeys(list(SLOTS[c]) + list(HASH_KINDS.values()) + ["tex_" + role for _, role, _ in TEXTURES[c]]))
        for c in ROUTES}
FIXES = [TARGET] + [TARGET + t for t in ROUTES.values()]    # a previous fix's sections: none of the mod's own


# ============================================================================================================ parser

def makeParser(iniFile, modTypeId):
    z3, FROM = iniFile.z3Ctx, iniFile.fromVersion
    # one classifier per component, filtered to that component's own hash rows (every component carries the same hash TYPES);
    # a drawn object is its ib plus the literal first index of one of its slots
    classifiers = [FRB.GIMISectionClassifier(
        {**{kind: ("", f"{c}_{obj}") for kind, obj in HASH_KINDS.items()}, **{kind: ("", f"{c}_tex_{role}") for kind, role, _ in TEXTURES[c]}},
        S.hashes, {}, S.indices, FROM, hashNonVersionVals = {"name": SOURCE + c},
        literalIndexToModObj = {("", f"{c}_ib"): {first: ("", f"{c}_{slot}") for slot, (first, _, _) in SLOTS[c].items()}}) for c in ROUTES]

    return FRB.MigotoParser(iniFile, modObjs = [("", f"{c}_{obj}") for c in ROUTES for obj in OBJS[c]], disjointModObjs = False,
                            objTargetFuncs = [lambda parser, name, section, disjoint, part, colouring:
                                              [obj for classifier in classifiers for obj in classifier(parser, name, section, disjoint, part, colouring)]],
                            trackKeys = True, keysToTrack = {K.Hash, K.MatchFirstIndex}, modTypeId = modTypeId, commandEdits = [
        # ---- the source's hashes, by component and hash type
        named("hashes", FRB.GraphVarApply([], lambda: {(c, kind): (S.hashes.get([SOURCE + c, kind], FROM, False) or "").lower() or None
                                                       for c in ROUTES for kind in list(HASH_KINDS) + [kind for kind, _, _ in TEXTURES[c]] + ["tex_a_" + role for role in ROLE_REGS["main"]]},
                                                   "sourceHashes")),
        # ---- the outfit's components the mod leaves to the game, whose meshes it needs of the source's (MESHES): per file of the mod (this one
        #      and those linked to it, none that is disabled), the ones it draws or skips, and the ones it only recolours -- on their ib, or by the
        #      hash of a texture no other component of either character reads
        named("gameMesh", FRB.GraphVarApply(["sourceHashes"], lambda hashes: {
            ini.file: ({c for c in MESHES for tpl in own if (tpl.firstVal(K.Hash) or "").lower() in (hashes[(c, "blend_vb")], hashes[(c, "position_vb")])
                        or ((tpl.firstVal(K.Hash) or "").lower() == hashes[(c, "ib")] and any(tpl.firstVal(key) is not None for key in (K.Handling, K.Ib, K.DrawIndexed)))},
                       {c for c in OUTFIT_COMPONENTS for tpl in own if (tpl.firstVal(K.Hash) or "").lower() == hashes[(c, "ib")]
                        or (tpl.firstVal(K.This) is not None and (tpl.firstVal(K.Hash) or "").lower() in
                            {hashes[(c, kind)] for kind, _, fallback in TEXTURES[c] if fallback}
                            - {hashes[(d, kind)] for d in ROUTES if d != c for kind, _, _ in OUTFIT}
                            - {(TT.hashes.get([TARGET + d, kind], FROM, False) or "").lower() for d in ROUTES.values() for kind, _, _ in OUTFIT})})
            for ini in [iniFile, *(linked for linked in iniFile.linkedInis() if not os.path.basename(linked.file).lower().startswith("disabled"))]
            for own in [[tpl for name, tpl in ini.getIfTemplates().items() if K.Remap not in name]]}, "outfitFiles")),
        #      ... in the first file that draws one, or else the first that recolours one
        named("gameMesh", FRB.GraphVarApply(["outfitFiles"], lambda files: [
            c for c in MESHES if not any(c in drawn for drawn, _ in files.values())] if iniFile.downloadMode != FRB.DownloadMode.Disabled and iniFile.file == next(
                iter(sorted(file for file, (drawn, _) in files.items() if drawn & set(OUTFIT_COMPONENTS)) or sorted(file for file, (_, recoloured) in files.items() if recoloured)), None) else [], "gameMesh")),
        #      ... as sections of the mod, over the downloads the fixer declares: the pre-skin, the texcoord, the vertex limit and
        #      the draw, which runs after every other section on that ib
        named("gameMesh", FRB.GraphVarApply(["gameMesh", "sourceHashes"], lambda comps, hashes: {
            (c, obj, name): iniFile.addSection(name, section.build()) for c in comps for vertices, counts in [MESHES[c]]
            for res in [{kind: K.Resource + FRB.DownloadTools.perIniName(TARGET + ROUTES[c], c + kind, iniFile.file) for kind in GAME_MESH_FILES[c]}]
            for last in [max((name for name, tpl in iniFile.getIfTemplates().items() if (tpl.firstVal(K.Hash) or "").lower() == hashes[(c, "ib")]),
                             key = str.lower, default = f"{K.TextureOverride}{SOURCE}{c}")]
            for obj, name, section in [
                *[(None, res[kind], FRB.SectionText(z3, res[kind]).keys([*keys, (K.Filename, res[kind][len(K.Resource):] + ext)])) for kind, (_, _, _, ext, keys) in GAME_MESH_FILES[c].items()],
                *[(obj, name, FRB.SectionText(z3, name).keys(lines) if when is None else FRB.SectionText(z3, name).keys(lines).open(unbound).keys(own).open(when).keys(drawLines).close().close())
                  for obj, name, lines, unbound, own, when, drawLines in [
                    ("blend", f"{K.TextureOverride}{SOURCE}{c}GameBlend", [(K.Hash, hashes[(c, "blend_vb")]), (K.MatchPriority, "100"), (K.FilterIndex, GAME_BLEND)],
                     "vb2 == " + GAME_BLEND, [(K.Handling, K.Skip), ("vb2", res["Blend"])], "DRAW_TYPE == 1", [(K.Vb0, res["Position"]), (K.Draw, f"{vertices}, 0")]),
                    ("texcoord", f"{K.TextureOverride}{SOURCE}{c}GameTexcoord", [(K.Hash, hashes[(c, "texcoord_vb")]), (K.MatchPriority, "-100"), (K.Vb1, res["Texcoord"])], None, None, None, None),
                    ("vertexlimit", f"{K.TextureOverride}{SOURCE}{c}GameVertexLimitRaise", [(K.Hash, hashes[(c, "draw_vb")]), (K.MatchPriority, "-100"), ("override_vertex_count", str(vertices)),
                                                                                             ("override_byte_stride", str(POSITION_STRIDE))], None, None, None, None),
                    *[("ib", f"{last}Game{slot.upper()}", [(K.Hash, hashes[(c, "ib")]), (K.MatchPriority, "100"), (K.FilterIndex, GAME_IB)],
                       "ib == " + GAME_IB, [], "FIRST_INDEX == " + index, [(K.Handling, K.Skip), (K.Ib, res["IB" + slot.upper()]), (K.DrawIndexed, f"{indices}, 0, 0")])
                      for (slot, (_, index, _)), indices in zip(SLOTS[c].items(), counts)]]]]}, "gameSections")),
        *[named("gameMesh", FRB.GraphCreate((0, "", f"{c}_{obj}"), z3 = z3, append = True, sectionsOf = lambda group, key = (c, obj):
                [section for of, section in FRB.EditScope.parseData().variables()["gameSections"].items() if of[:2] == key] if group == 0 else []))
          for c in MESHES for obj in ["ib", "blend", "texcoord", "vertexlimit"]],
        # ---- a slot of a component drawn only from sections that name no first index: a section of its own, for what the fix binds per slot
        #      -- a supplied one's as late as the draw it belongs to, so what is drawn there can ask whether that draw is made
        named("slots", FRB.GraphVarApply(["gameMesh", "sourceHashes"], lambda supplied, hashes: {
            (c, slot): iniFile.addSection(name, FRB.SectionText(z3, name).keys([(K.Hash, hashes[(c, "ib")]), *([(K.MatchPriority, "100")] if c in supplied else []), (K.MatchFirstIndex, first)]).build())
            for c in ROUTES for onIb in [{name: tpl for name, tpl in iniFile.getIfTemplates().items() if K.Remap not in name and (tpl.firstVal(K.Hash) or "").lower() == hashes[(c, "ib")]}]
            if any(C.rowsOf(iniFile.sectionGraph(name), K.DrawIndexed) for name in onIb)
            for slot, (first, _, _) in SLOTS[c].items() if not any(tpl.firstVal(K.MatchFirstIndex) == first for tpl in onIb.values())
            for name in [f"{K.TextureOverride}{SOURCE}{c}Slot{slot.upper()}"]}, "slotSections")),
        *[named("slots", FRB.GraphCreate((0, "", f"{c}_{slot}"), z3 = z3, append = True, sectionsOf = lambda group, key = (c, slot):
                [FRB.EditScope.parseData().variables()["slotSections"][key]] if group == 0 and key in FRB.EditScope.parseData().variables()["slotSections"] else []))
          for c in ROUTES for slot in SLOTS[c]],
        # ---- what the mod writes: every line of every section, and each draw of a component's sections with the ib and vb0
        #      bound when it runs
        named("lines", FRB.GraphCreate((0, "global", ""), z3 = z3, sectionsOf = lambda group: list(iniFile.getIfTemplates().values()) if group == 0 else [])),
        named("lines", C({(0, "global", ""): lambda key: True}, into = SECTIONS)),
        named("lines", FRB.GraphRemove([(0, "global", "")])),
        named("lines", C({(0, "", f"{c}_{obj}"): K.DrawIndexed for c in ROUTES for obj in ["ib", *SLOTS[c]]},
                         contextKeys = {(0, "", f"{c}_{obj}"): [K.Ib, K.Vb0] for c in ROUTES for obj in ["ib", *SLOTS[c]]}, into = "drawRows")),

        # ---- the mod's own sections (none a previous fix wrote), and the first value of each of their keys
        named("own", FRB.GraphVarApply([SECTIONS], lambda rows: [n for n in dict.fromkeys(r.section for r in rows) if not N.looksRemapped(n, FIXES)], "own")),
        named("own", FRB.GraphVarApply(["own"], lambda own: {(n, r.key.strip().lower()): r.value.strip() for n in own
                                                             for r in reversed(FRB.EditScope.parseData().sectionRows(SECTIONS, n))}, "firstValue")),
        # ---- which components the mod draws: its sections on each component's ib; those of them with a first index, in name order
        named("draws", FRB.GraphVarApply(["own", "firstValue", "sourceHashes"], lambda own, first, hashes: {
            c: [n for n in own if first.get((n, K.Hash), "").lower() == hashes[(c, "ib")]] for c in ROUTES}, "onIb")),
        named("draws", FRB.GraphVarApply(["onIb", "firstValue"], lambda onIb, first: {
            c: sorted((n for n in names if (n, K.MatchFirstIndex) in first), key = str.lower) for c, names in onIb.items()}, "drawn")),
        # ---- each draw where it is written -- (section, part position, line) -- with the ib and vb0 bound when it runs and the index
        #      range it draws: None for whatever is bound (`auto`, or one field), (0, 0) for values that are not numbers
        named("draws", FRB.GraphVarApply(["drawRows"], lambda rows: {
            (r.section, r.position, r.line): (
                next((N.removeRefPrefix(v) for line, v in reversed(dict(r.context).get(K.Ib, [])) if line is None or line < r.line), None),
                next((N.removeRefPrefix(v) for line, v in reversed(dict(r.context).get(K.Vb0, [])) if line is None or line < r.line), None),
                (drawn[1], drawn[1] + drawn[0]) if drawn is not None else None if fields.size() < 2 or (fields.at(0) or "").lower() == "auto" else (0, 0))
            for r in rows for drawn, fields in [(FRB.IniParseData.drawRangeOf(r.value), FRB.ListValue(r.value))]}, "drawState")),
        # ---- each resource's declared stride: a texcoord a section borrows from another component is told by it
        named("strides", FRB.GraphVarApply(["own", "firstValue"], lambda own, first: {
            n: int(first[(n, K.Stride)]) for n in own if n.startswith(K.Resource) and (n, K.Stride) in first and (n, K.Filename) in first}, "strides")),
        #      ... and the texcoords each component's own sections bind, whichever of them does
        named("strides", FRB.GraphVarApply(["own", "firstValue", "sourceHashes"], lambda own, first, hashes: {
            c: list(dict.fromkeys(N.removeRefPrefix(r.value) for n in own if first.get((n, K.Hash), "").lower() in {hashes[(c, kind)] for kind in HASH_KINDS}
                                  for r in C.rowsOf(iniFile.sectionGraph(n), K.Vb1))) for c in ROUTES}, "texcoords")),

        # ---- the ibs each component's sections bind
        named("ibs", FRB.GraphVarApply([SECTIONS, "onIb"], lambda rows, onIb: {
            c: {N.removeRefPrefix(r.value) for r in rows if r.section in onIb[c] and r.key.strip().lower() == K.Ib
                and N.removeRefPrefix(r.value).lower() != K.Null} for c in ROUTES}, "boundIbs")),

        # ---- the Body draws the mod makes from the Legs slot: the buffers the Body pre-skins into, the Legs sections that draw
        #      it (made while vb0 is such a buffer), the ib each such draw binds, and the lines of those sections that move with
        #      them -- an ib, a vb0 / vb3 naming a pre-skin buffer, a texture line, the SetTextures call and the cross draw itself
        named("cross", FRB.GraphVarApply([SECTIONS, "own", "firstValue", "sourceHashes"], lambda rows, own, first, hashes: {
            (one, two): {r.key.strip() for r in rows if r.section in own
                         and first.get((r.section, K.Hash), "").lower() in {hashes[(one, kind)] for kind in HASH_KINDS}
                         and (r.value.strip().lower() in PRE_SKIN_OUTPUTS
                              or (first.get((r.section, K.Hash), "").lower() == hashes[(one, "ib")] and r.value.strip().lower() == "copy vb0"))}
            for one, two in CROSS}, "preSkinned")),
        named("cross", FRB.GraphVarApply(["preSkinned", "drawn"], lambda preSkinned, drawn: {
            (first, second): drawn[second] if preSkinned[(first, second)] and drawn[first] else [] for first, second in CROSS}, "crossSections")),
        named("cross", FRB.GraphVarApply(["drawState", "preSkinned", "crossSections"], lambda state, preSkinned, sections: {
            pair: {position for position, (ib, vb0, _) in state.items() if position[0] in sections[pair] and vb0 in preSkinned[pair] and ib is not None}
            for pair in CROSS}, "crossDraws")),
        named("cross", FRB.GraphVarApply(["drawState", "crossDraws"], lambda state, crossDraws: {
            pair: {state[position][0] for position in positions} for pair, positions in crossDraws.items()}, "crossIbs")),
        # ---- the mod's own command lists that bind a texture (a ps-tN or ZZMI texture line, or the SetTextures call)
        named("cross", FRB.GraphVarApply([SECTIONS, "own"], lambda rows, own: {r.section for r in rows
            if r.section in own and r.section.lower().startswith(K.CommandList.lower()) and (
                (r.key.strip().lower().startswith(ZZMI_TEXTURE.lower()) and len(r.key.strip()) > len(ZZMI_TEXTURE))
                or (r.key.strip().lower().startswith("ps-t") and len(r.key.strip()) > 4)
                or (r.key.strip().lower() == K.Run and r.value.strip().lower() == SET_TEXTURES.lower()))}, "texLists")),
        named("cross", FRB.GraphVarApply([SECTIONS, "preSkinned", "crossSections", "crossDraws", "crossIbs", "texLists"], lambda rows, preSkinned, sections, crossDraws, crossIbs, texLists: {
            pair: crossDraws[pair] | {(r.section, r.position, r.line) for r in rows if (r.section in sections[pair] and (
                r.key.strip().lower() == K.Ib
                or (r.key.strip().lower() in (K.Vb0, "vb3") and N.removeRefPrefix(r.value) in preSkinned[pair])
                or (r.key.strip().lower().startswith(ZZMI_TEXTURE.lower()) and len(r.key.strip()) > len(ZZMI_TEXTURE))
                or (r.key.strip().lower().startswith("ps-t") and len(r.key.strip()) > 4)
                or (r.key.strip().lower() == K.Run and r.value.strip().lower() == SET_TEXTURES.lower())
                or (r.key.strip().lower() == K.Run and r.value.strip() in texLists)))
                or (r.section in texLists and any(q.section in sections[pair] and q.key.strip().lower() == K.Run and q.value.strip() == r.section for q in rows))}
            if crossIbs[pair] else set() for pair in CROSS}, "crossLines")),
        # ---- the mod's recolours of the Legs textures those draws read
        named("cross", FRB.GraphVarApply(["own", "firstValue", "sourceHashes"], lambda own, first, hashes: {
            (second, role): [n for n in own if first.get((n, K.Hash), "").lower() == hashes[(second, "tex_a_" + role)] and (n, K.This) in first]
            for _, second in CROSS for role in sorted(ROLE_REGS["main"])}, "crossRecolours")),

        # ---- the sections that pre-skin each component -- on its position, then on its blend -- in the order the game runs them
        named("head", FRB.GraphVarApply(["own", "firstValue", "sourceHashes"], lambda own, first, hashes: {
            c: [n for kind in ("position_vb", "blend_vb") for n in own if first.get((n, K.Hash), "").lower() == hashes[(c, kind)]] for c in ROUTES}, "preSkins")),

        # ---- the hashes the mod recolours (`this =`), here and in every .ini linked to it
        named("recoloured", FRB.GraphVarApply([], lambda: {tpl.firstVal(K.Hash).lower() for ini in [iniFile, *iniFile.linkedInis()] for name, tpl in ini.getIfTemplates().items()
                                                           if K.Remap not in name and tpl.firstVal(K.Hash) is not None and tpl.firstVal(K.This) is not None}, "recoloured")),

        # ---- the roles of each component a draw of it may leave to the game: those no file of the mod (this one and those linked to it) binds on
        #      its ib under every condition; and whether the mod has the draw's texture hashes checked -- ZZMI does it only where one runs SkinTexture
        named("left", FRB.GraphVarApply(["sourceHashes"], lambda hashes: {
            c: [(ini, [ini.sectionGraph(name) for name, tpl in ini.getIfTemplates().items() if K.Remap not in name and (tpl.firstVal(K.Hash) or "").lower() == hashes[(c, "ib")]])
                for ini in [iniFile, *iniFile.linkedInis()]] for c in ROUTES}, "onIbGraphs")),
        named("left", FRB.GraphVarApply(["onIbGraphs"], lambda files: {
            c: {role for role, reg in ROLE_REGS["main"].items() if not any(FRB.LogicTools.always(FRB.LogicTools.conditionOf(rows, ini.z3Ctx)) for ini, graphs in files[c]
                for rows in [[r for graph in graphs for key in (ZZMI_TEXTURE + ROLE_NAMES[role], reg) for r in C.rowsOf(graph, key)]] if rows)} for c in ROUTES}, "left")),
        named("left", FRB.GraphVarApply(["onIbGraphs"], lambda files: {
            c for c in ROUTES if any(r.value.strip().lower().endswith("skintexture") for _, graphs in files[c] for graph in graphs for r in C.rowsOf(graph, K.Run))}, "checked")),
        #      ... and the hashes the mod recolours under every condition
        named("left", FRB.GraphVarApply([], lambda: {tpl.firstVal(K.Hash).lower() for ini in [iniFile, *iniFile.linkedInis()] for name, tpl in ini.getIfTemplates().items()
            if K.Remap not in name and tpl.firstVal(K.Hash) is not None and tpl.firstVal(K.This) is not None
            and FRB.LogicTools.always(FRB.LogicTools.conditionOf(C.rowsOf(ini.sectionGraph(name), K.This), ini.z3Ctx))}, "alwaysRecoloured")),

        # ---- the extra objects: the mod's vertex count (they are pre-skinned after it), the sections drawing its first slot
        #      (they are drawn first in the first of them), and when the mod skips each -- under the conditions of its `handling =
        #      skip` lines on one of the object's hashes (read off each such section's own graph); never when it skips it with no condition,
        #      or draws geometry of its own there
        #      The mod's pre-skin draws (`draw = <count>, 0` on its blend or position buffer): one per mesh variant it toggles
        named("extras", FRB.GraphVarApply(["own", "firstValue", "sourceHashes"], lambda own, first, hashes: {
            c: list(dict.fromkeys(r.value.strip() for n in own if first.get((n, K.Hash), "").lower() in {hashes[(c, "blend_vb")], hashes[(c, "position_vb")]}
                                  for r in C.rowsOf(iniFile.sectionGraph(n), K.Draw) if r.section == n)) for c in ROUTES}, "drawCounts")),
        #      The mod's vertex count: its raised vertex limit, else its largest pre-skin draw
        named("extras", FRB.GraphVarApply(["own", "firstValue", "sourceHashes", "drawCounts"], lambda own, first, hashes, draws: {
            c: next((int(first[(n, "override_vertex_count")]) for n in own if first.get((n, K.Hash), "").lower() == hashes[(c, "draw_vb")]
                     and (n, "override_vertex_count") in first),
                    max((int(v.split(",")[0]) for v in draws[c] if v.split(",")[0].strip().isdigit()), default = None)) for c in ROUTES}, "vertexCount")),
        named("extras", FRB.GraphVarApply(["onIb", "firstValue"], lambda onIb, first: {
            c: sorted((n for n in onIb[c] if first.get((n, K.MatchFirstIndex), "") == next(iter(SLOTS[c].values()))[0]), key = str.lower) for c in EXTRAS}, "firstSlotDrawn")),
        named("extras", FRB.GraphVarApply(["own", "firstValue"], lambda own, first: {
            (c, name): [r for n in own if first.get((n, K.Hash), "").lower() in [ib, *buffers] for r in C.rowsOf(iniFile.sectionGraph(n), K.Handling)
                        if r.section == n and r.value.strip().lower() == K.Skip]
            for c in EXTRAS for name, ib, _, _, buffers in EXTRAS[c]}, "skips")),
        named("extras", FRB.GraphVarApply(["own", "firstValue", "skips"], lambda own, first, skips: {
            (c, name): None if any((n, K.Ib) in first or (n, K.DrawIndexed) in first for n in own if first.get((n, K.Hash), "").lower() == ib)
                              or any(not r.guards or r.condition is None for r in skips[(c, name)])
                       else [FRB.IfPredPart.getIfPredStr(r.condition) for r in skips[(c, name)]]
            for c in EXTRAS for name, ib, _, _, _ in EXTRAS[c]}, "gates")),
        # ---- whether each HEAD component's triangles can be split: the mod pre-skins and draws both it and the component whose
        #      target draw skins them
        named("head", FRB.GraphVarApply(["drawn", "drawCounts", "vertexCount"], lambda drawn, draws, count: {
            c: bool(drawn[c] and drawn[second] and draws[c] and draws[second] and count[c]) for c, (second, _) in HEAD.items()}, "splitHead")),
    ])


# ============================================================================================================ fixer

def makeFixer(parser, toModName, modTypeId):
    """The fixer of the target component 'toModName' (MiyabiBlossomDress, ...), from the source component that lands on it"""
    c = next(c for c, t in ROUTES.items() if TARGET + t == toModName)
    t = ROUTES[c]
    iniFile = parser.iniFile
    z3, FROM, TO = iniFile.z3Ctx, iniFile.fromVersion, iniFile.toVersion
    found = parser.parseData.variables()          # what the parser read off the mod
    fromStride, toStride = TEXCOORD_STRIDES[c]
    borrowedStride = 24 if toStride == 20 else 20
    slots = [("", f"{c}_{slot}") for slot in SLOTS[c]]
    draws = bool(found["onIb"][c])

    # ---- the blend, through the vertex group row of the skin (the rows are keyed by the skin and its component)
    blend = FRB.VGRemapBlendReplace((0, "", f"{c}_RemapBlend"), S, FROM, TO, "blend", None, c, t)
    blend.rowModName = TARGET

    # ---- the band edit: each source band onto its target band, every decision from the ORIGINAL red (moves may permute)
    bands = [FRB.CppMaterialBandRemapFilter.Band(max(0, level - BAND_TOLERANCE), min(255, level + BAND_TOLERANCE), to)
             for level in BAND_LEVELS for to in [BAND_MOVES.get(c, {}).get(level, level)] if to != level]
    lightMaps = [(("", f"{c}_tex_lightmap"), K.This, "RemapTexLightMap")] + [ref for slot in SLOTS[c] for ref in [
        (("", f"{c}_{slot}"), ZZMI_TEXTURE + "LightMap", slot + "RemapTexLightMap"), (("", f"{c}_{slot}"), ROLE_REGS["main"]["lightmap"], slot + "RemapTexLightMapT")]]

    # ---- names (the tag after "TextureOverride", to keep 3DMigoto's run order) and hashes
    rename = {kind: FRB.GraphRename(lambda name, fn = fn: N.getRunOrderName(name, fn(name, toModName)))
              for kind, fn in [("fix", N.getRemapFixName), ("ib", N.getRemapIbName), ("blend", N.getRemapBlendName)]}
    hashRemap = FRB.RegAssetRemap({K.Hash: (S.hashes, "HashNotFound")}, toModName, SOURCE + c, FROM, TO)

    # ---- her game texture for each role the mod recolours by no hash: an override of the fix's own on the target's hash --
    #      or, where the mod recolours it (maybe only under a toggle), bound FIRST in each copy that recolours it.
    #      The override runs before every other on its hash (3DMigoto: the lowest match_priority first, the last `this` wins), so a
    #      recolour in an .ini not linked to this one still wins
    fallbacks = [(role, ROLE_NAMES[role], src, dst) for kind, role, fallback in TEXTURES[c] if fallback and draws
                 for src, dst in [(S.hashes.get([SOURCE + c, kind], FROM, False), S.hashes.get([TARGET + t, kind], FROM, False))]
                 if src is not None and dst is not None]
    #      ... one a mod that has no texture hash checked needs is bound to its registers instead, pass by pass, once ZZMI has noted what
    #      the game binds there (it puts that back after the draw)
    streamed = [(role, ROLE_NAMES[role], hash) for kind, role in STREAMED.get(c, []) if draws and role in found["left"][c]
                for hash in [TT.hashes.get([TARGET + t, kind], TO, False)] if hash is not None and (c not in found["checked"] or hash.lower() not in found["alwaysRecoloured"])]
    registers = [(role, Role) for role, Role, *_ in fallbacks + streamed if role in found["left"][c]] if c not in found["checked"] else []
    fallbacks = [fallback for fallback in fallbacks if (fallback[0], fallback[1]) not in registers]
    recoloured = [(role, Role) for role, Role, src, _ in fallbacks if src.lower() in found["recoloured"]]
    #      A target's texture another component of the target reads too is replaced in this component's draw only, over a recolour of the other's
    shared = {role: str(next(iter(SLOTS[c].values()))[2]) for kind, role, _ in TEXTURES[c]
              if TT.hashes.get([TARGET + t, kind], TO, False) in [TT.hashes.get([TARGET + d, of], TO, False) for d in ROUTES.values() if d != t for of, _, _ in OUTFIT]}
    overrides = [(K.TextureOverride + FRB.DownloadTools.perIniName(toModName, Role, iniFile.file),
                  [(K.Hash, dst), *([(K.MatchIndexCount, shared[role]), (K.MatchPriority, "1")] if role in shared else [(K.MatchPriority, "-100")]), (K.This, K.Resource + FRB.DownloadTools.perIniName(toModName, Role, iniFile.file))])
                 for role, Role, _, dst in fallbacks if (role, Role) not in recoloured]
    overrides += [(K.TextureOverride + FRB.DownloadTools.perIniName(toModName, Role, iniFile.file),
                   [(K.Hash, hash), (K.MatchIndexCount, str(next(iter(SLOTS[c].values()))[2])), (K.MatchPriority, "-100"), (K.This, K.Resource + FRB.DownloadTools.perIniName(toModName, Role, iniFile.file))])
                  for role, Role, hash in streamed if (role, Role) not in registers]
    raws = [(K.Resource + FRB.DownloadTools.perIniName(toModName, Role, iniFile.file) + "Raw", [(K.Filename, FRB.DownloadTools.perIniName(toModName, Role, iniFile.file) + "Raw.dds")])
            for role, Role in [*registers, *((role, Role) for role, Role, _, _ in fallbacks)] if role == "lightmap" and bands]
    downloads = {K.Resource + FRB.DownloadTools.perIniName(toModName, Role, iniFile.file): FRB.FileDownloadCreate.File(
                     file = FRB.DownloadTools.perIniName(toModName, Role, iniFile.file) + ".dds", url = FRB.DownloadTools.url(*DOWNLOADS, SOURCE + c, "A" + Role, ".dds"),
                     **({"texEdit": FRB.TexEditor(filters = [FRB.CppMaterialBandRemapFilter(bands, "", 0)], compress = False, mipmaps = True),
                         "rawFile": FRB.DownloadTools.perIniName(toModName, Role, iniFile.file) + "Raw.dds"} if role == "lightmap" and bands else {}))
                 for role, Role in dict.fromkeys([*registers, *((role, Role) for role, Role, *_ in fallbacks + streamed)])}
    downloadSources = [("", f"{c}_tex_{role}") for role, _ in recoloured] + ([("", f"{c}_fallback")] if overrides else [])
    registerRegs = sorted({regs[role] for regs in ROLE_REGS.values() for role, _ in registers if role in regs})

    # ---- the Body draws made from the Legs slot: the Legs copies null the ib a cross draw binds, and the LAST of the Body's own
    #      sections 3DMigoto runs (they run in name order) runs the moved lines at its END, after the Body's own draws, as the Legs
    #      slot draws after them on her. The mod's recolours of the Legs textures go with them, by each pass's registers. A texture
    #      both draws read under ONE hash (the shared normal map) is not carried: the mod's own override already acts on it there
    moved = [(first, second) for first, second in CROSS if first == c and found["crossLines"][(first, second)] and found["onIb"][first]]
    last = max(found["onIb"][c], key = str.lower, default = "")
    hosts = [("", f"{c}_{slot}") for slot, (first, _, _) in SLOTS[c].items() if found["firstValue"].get((last, K.MatchFirstIndex)) == first]
    host = hosts[0] if hosts else ("", f"{c}_ib")
    into = N.getRunOrderName(last, N.getRemapFixName(last, toModName) if hosts else N.getRemapIbName(last, toModName))
    # ---- each pass the game has at the run's target version, with its pixel shader: the target draw's DrawPasses row
    passes = [(label, drawPass, index, shader) for label, obj, drawPass, index in PASSES
              for shader in [TT.getDrawPass(obj, drawPass + ".ps", TO, required = drawPass == "main")] if shader is not None]
    registerText = FRB.SectionText(z3, "").key(K.Run, SAVE_TEXTURES)
    for n, (drawPass, index) in enumerate((drawPass, index) for _, drawPass, index, _ in passes if registers):
        (registerText.orElseIf if n else registerText.open)("ps == " + index).keys([(ROLE_REGS[drawPass][role], K.Resource + FRB.DownloadTools.perIniName(toModName, Role, iniFile.file))
                                                                                   for role, Role in registers if role in ROLE_REGS[drawPass]])
    registerText = registerText.close().build() if registers else None
    projected = [index for _, drawPass, index, _ in passes if drawPass in PROJECTED_PASSES] if fromStride > toStride else []
    fadeList = "CommandList" + toModName + K.Remap + "Projected"
    projectedWhen, insideRes = " || ".join("ps == " + index for index in projected), K.Resource + toModName + K.Remap + "Inside"
    texcoords = [n for n in found["texcoords"][c] if found["strides"].get(n, fromStride) == fromStride]
    #      ... and of a STREAMED one, over the game's picture of it for the Legs, where the mod does not always recolour it
    crossStreamed = [(second, role, ROLE_NAMES[role], label, ROLE_REGS[drawPass][role], index) for _, second in moved for label, drawPass, index, _ in passes
                     for kind, role in STREAMED.get(second, []) if role in ROLE_REGS[drawPass] and role in found["left"][second]
                     and (TT.hashes.get([TARGET + ROUTES[second], kind], TO, False) or "").lower() not in found["alwaysRecoloured"]]
    crossTex = [(second, role, label, reg, index) for _, second in moved for label, drawPass, index, _ in passes
                for role, reg in sorted(ROLE_REGS[drawPass].items()) if found["crossRecolours"][(second, role)]
                and (S.hashes.get([SOURCE + second, "tex_a_" + role], FROM, False) != S.hashes.get([TARGET + t, "tex_a_" + role], FROM, False)
                     or any(row[:2] == (second, role) for row in crossStreamed))]
    crossCopies = [(first, second, slot) for first, second in moved for slot in SLOTS[second]]
    # a pass her own draw of that slot culls (its DrawPasses `<pass>.cull`): its moved lines run inside a section culling the same
    # faces, as the slot they are drawn from now may draw both sides
    crossCulls = [(slot, label, index, cull) for _, second, slot in crossCopies for label, drawPass, index, _ in passes
                  for cull in [S.getDrawPass(second + slot.upper(), drawPass + ".cull", FROM)] if cull is not None]
    # ... and one her own draw culls and the draw this component goes to culls otherwise: every draw of it runs in such a section too
    ownCulls = {index: cull for slot in SLOTS[c] for _, drawPass, index, _ in passes for cull in [S.getDrawPass(c + slot.upper(), drawPass + ".cull", FROM)]
                if cull is not None and cull != TT.getDrawPass(t + slot.upper(), drawPass + ".cull", TO)}
    # the lists they run: (graph, label, the condition it runs under)
    lists = ([(("", f"{c}_crossStreamed_{role}{label}"), label, "ps == " + index) for _, role, _, label, _, index in crossStreamed]
             + [(("", f"{c}_crossTex_{role}{label}"), label, "ps == " + index) for _, role, label, _, index in crossTex]
             + [(("", f"{c}_cross_{slot}"), "", " && ".join("ps != " + index for of, _, index, _ in crossCulls if of == slot)) for _, _, slot in crossCopies])

    # ---- her own material tables, per pass:  if ps == <main> / ps-cb3 = <its copy> / else if ps == <outline> / ... / endif
    #      -- this component's in its own slots; and in the lists of a cross draw the table of the component the mod drew it from,
    #      whose tints its light map bands pick. Each copy is the newest version at or below the run's target version
    frozen = []
    for d, where, graphs in ([(c, "slot", slots)] if found["drawn"][c] else []) + [(second, "cross", [("", f"{c}_cross_{slot}") for slot in SLOTS[second]]) for _, second in moved]:
        for reg, perPass, versions in FROZEN.get(d, []):
            taken = max((v for v in map(FRB.Version.parse, versions) if v is not None and (TO is None or v <= TO)), default = None)
            if taken is not None:
                frozen.append((where, graphs, reg, perPass, FRB.DownloadTools.versionFolder(taken)))
    # ---- and the tables the game animates in one pass:  if ps == <pass> / run = <the merge> / ps-cb3 = <its result> / endif  -- the
    #      merge falls back on the skin's own table where her copy is missing
    merged = [(where, graphs, reg, index, toModName + K.Remap + d + drawPass.capitalize() + reg.replace("-", "").capitalize(),
               FRB.DownloadTools.perIniName(toModName, file, iniFile.file), live, rows)
              for d, where, graphs in ([(c, "slot", slots)] if found["drawn"][c] else []) + [(second, "cross", [("", f"{c}_cross_{slot}") for slot in SLOTS[second]]) for _, second in moved]
              for reg, name, file, live, rows in MERGED.get(d, []) for _, drawPass, index, _ in passes if drawPass == name]
    mergedText = [FRB.SectionText(z3, "").open(f"ps == {index}").key(K.Run, K.CustomShader + name).key(reg, K.Resource + name).close().build()
                  for _, _, reg, index, name, *_ in merged]
    merges = [FRB.SectionText(z3, K.CustomShader + name).keys([
                  (K.Cs, file + "Merge.hlsl"), ("cs-cb12", "ref " + reg), ("cs-cb13", "ref " + reg), ("cs-cb13", "ref unless_null " + K.Resource + file),
                  ("cs-u7", K.Resource + name + "Rows"), (K.Dispatch, "1, 1, 1"), ("cs-u7", "null"), ("cs-cb12", "null"), ("cs-cb13", "null"),
                  (K.Resource + name, "copy " + K.Resource + name + "Rows")]).build() for _, _, reg, _, name, file, *_ in merged]
    # ---- her game textures every draw of hers reads (her matcap):  <reg> = <her download>
    gameTextures = GAME_TEXTURES.get(c, []) if draws else []
    gameTextureText = [FRB.SectionText(z3, "").key(reg, K.Resource + FRB.DownloadTools.perIniName(toModName, ROLE_NAMES[role], iniFile.file)).build()
                       for role, reg in gameTextures]
    frozenText = []
    for _, _, reg, perPass, _ in frozen:
        text = FRB.SectionText(z3, "")
        for n, (index, file) in enumerate(perPass):
            (text.orElseIf if n else text.open)(f"ps == {index}").key(reg, K.Resource + FRB.DownloadTools.perIniName(toModName, file, iniFile.file))
        frozenText.append(text.close().build())

    # ---- her hair accessories: pre-skinned after the mod's mesh (stream-out APPENDS, so they land at vertex N, the mod's
    #      vertex count, every mesh variant padded up to it), the vertex limit raised by their count, and drawn FIRST in the first object copy -- before the mod's
    #      own bindings, so they read the game's textures -- in the passes the game draws them in, with base vertex N and a
    #      texcoord padded with N empty entries. A mod's `handling = skip` on one (under its condition) skips it
    tags = FRB.ShaderFilterTags()
    for _, _, index, shader in passes:
        tags.add(shader, index)
    count = found["vertexCount"].get(c) if c in EXTRAS else None
    drawnFirst = found["firstSlotDrawn"].get(c) if c in EXTRAS else None
    extras = [(name, ib, vertices, indices, found["gates"][(c, name)]) for name, ib, vertices, indices, _ in EXTRAS.get(c, [])
              if draws and count is not None and drawnFirst and found["gates"][(c, name)] is not None]
    bak, pad = K.Resource + toModName + K.Remap + "Vb1Bak", K.Resource + FRB.DownloadTools.perIniName(toModName, "AccessoryTexcoord", iniFile.file)
    #      Beside a supplied mesh, the game's ib is put back after them: the draw of that mesh asks whether it is still bound
    ibBaks = [(K.Resource + toModName + K.Remap + "IbBak", "ref ib")] if c in found["gameMesh"] else []
    preSkinKeys = [kvp for name, _, vertices, _, _ in extras for kvp in [
        (K.Vb0, K.Resource + FRB.DownloadTools.perIniName(toModName, name + "Position", iniFile.file)),
        (K.Vb1, K.Resource + FRB.DownloadTools.perIniName(toModName, name + "Texcoord", iniFile.file)),
        ("vb2", K.Resource + FRB.DownloadTools.perIniName(toModName, name + "Blend", iniFile.file)), (K.Draw, f"{vertices}, 0")]]
    #      After each of the mod's pre-skin draws: the stream-out padded up to its vertex count first, so a mesh variant with
    #      fewer vertices leaves them at the same base vertex
    preSkins = [FRB.RegIfTemplateAdd(FRB.SectionText(z3, "").keys(([(K.Draw, f"{count - int(value.split(',')[0])}, {int(value.split(',')[0])}")]
                                                                   if int(value.split(",")[0]) < count else []) + preSkinKeys).build(),
                                     FRB.RegIfTemplateAdd.Position.AfterKey, K.Draw, value)
                for value in (found["drawCounts"].get(c, []) if c in EXTRAS else []) if value.split(",")[0].strip().isdigit() and preSkinKeys]
    drawText = (FRB.SectionText(z3, "").keys([(f"local $remap{name.lower()}", "") for name, *_ in extras])
                .open(("ib == " + GAME_IB + " && ({})" if c in found["gameMesh"] else "{}").format(tags.condition("ps", [tag.shaderHash for tag in tags.tags()]))).keys([(bak, "ref vb1"), *ibBaks, (K.Vb1, pad)]))
    base = count
    for name, _, vertices, indices, gates in extras:
        drawText.key(f"$remap{name.lower()}", "1")
        for gate in gates:
            drawText.open(gate).key(f"$remap{name.lower()}", "0").close()
        drawText.open(f"$remap{name.lower()} == 1").keys([(K.Ib, K.Resource + FRB.DownloadTools.perIniName(toModName, name + "IB", iniFile.file)),
                                                         (K.DrawIndexed, f"{indices}, 0, {base}")]).close()
        base += vertices
    drawText = drawText.keys([(K.Vb1, bak), *((K.Ib, ibBak) for ibBak, _ in ibBaks)]).close().build()
    extraFiles = [("Position", K.Vb0, [("", f"{c}_blend"), ("", f"{c}_position")], ".buf", [(K.Type, "Buffer"), (K.Stride, str(POSITION_STRIDE))]),
                  ("Texcoord", K.Vb1, [("", f"{c}_blend"), ("", f"{c}_position")], ".buf", [(K.Type, "Buffer"), (K.Stride, "20")]),
                  ("Blend", "vb2", [("", f"{c}_blend"), ("", f"{c}_position")], ".buf", [(K.Type, "Buffer"), (K.Stride, str(BLEND_STRIDE))]),
                  ("IB", K.Ib, [slots[0]], ".ib", [(K.Type, "Buffer"), (K.Format, "DXGI_FORMAT_R32_UINT")])]

    # ---- the triangles on a bone this target lacks (HEAD): drawn right after each draw of the rest, inside the same section, so
    #      the textures, tables and toggles bound there hold for them -- from the vertices the other target's pre-skin made of the
    #      same mesh, under that draw's world matrix (the two draws are turned apart)
    head = c in HEAD and found["splitHead"][c]
    skins = [h for h, (second, _) in HEAD.items() if second == c and found["splitHead"][h]]      # ... which this component's pre-skin makes
    headName = {h: TARGET + ROUTES[h] + K.Remap + "Head" for h in HEAD}
    headIbs = (found["boundIbs"][c] | set().union(*[found["crossIbs"][pair] for pair in CROSS if pair[0] == c])) if head else set()
    drawing = [("", f"{c}_ib")] + slots + [("", f"{c}_cross_{slot}") for _, _, slot in crossCopies]
    headDraws = drawing if head else []
    # ---- a list per draw range of this component's, for what is done to each of its draws
    ranges = list(dict.fromkeys(r.value.strip() for n in found["onIb"][c] for r in C.rowsOf(iniFile.sectionGraph(n), K.DrawIndexed)))
    crossRanges = [r.value.strip() for r in found["drawRows"] if any((r.section, r.position, r.line) in found["crossDraws"][pair] for pair in moved)]
    # ---- the inside of cloth in the passes that read TEXCOORD2: back faces are textured through TEXCOORD3, which the texcoord bound
    #      there has no room for, so each draw's back faces are drawn once more as front ones, with the buffer holding TEXCOORD3 as
    #      their TEXCOORD0 and their normals turned round -- not those of a cross draw whose slot culls them
    insideCross = [slot for _, _, slot in crossCopies if not any(of == slot and index in projected for of, _, index, _ in crossCulls)]
    insides = {value: str(n) for n, value in enumerate(dict.fromkeys(ranges + (crossRanges if insideCross else [])))} if texcoords and projected else {}
    projectedLists = [FRB.SectionText(z3, fadeList + n).open(projectedWhen).keys([*([(insideRes + "Texcoord", n)] if insides else []), (K.Vb1, n)]).close().build() for n in texcoords] if projected else []
    insideFlip, (worldReg, worldRows, normalRows) = FRB.DownloadTools.perIniName(toModName, "Inside", iniFile.file) + "Flip.hlsl", INSIDE_WORLD
    insideLists = [text.build() for value, n in insides.items() for text in (
        FRB.SectionText(z3, "CommandList" + toModName + K.Remap + "Inside" + n).open(projectedWhen).open(insideRes + "Texcoord !== null")
            .key(K.Run, K.CustomShader + toModName + K.Remap + "InsideFlip").key(K.Run, K.CustomShader + toModName + K.Remap + "Inside" + n).close().close(),
        FRB.SectionText(z3, K.CustomShader + toModName + K.Remap + "Inside" + n).keys([
            (K.Front, INSIDE_FRONT), (K.Cull, "back"), (K.RasterizerStateMerge, "true"), (insideRes + "Front", "ref vb1"), (K.Vb1, insideRes + "Texcoord"),
            (insideRes + "World", "ref " + worldReg), (worldReg, insideRes + "Flipped"), (K.DrawIndexed, value), (K.Vb1, insideRes + "Front"), (worldReg, insideRes + "World")]))]
    insideLists += [FRB.SectionText(z3, K.CustomShader + toModName + K.Remap + "InsideFlip").keys([
        (K.Cs, insideFlip), ("cs-cb12", "ref " + worldReg), ("cs-u7", insideRes + "FlippedRows"), (K.Dispatch, "1, 1, 1"), ("cs-u7", "null"), ("cs-cb12", "null"),
        (insideRes + "Flipped", "copy " + insideRes + "FlippedRows")]).build()] if insides else []
    # ---- the draws of a slot she culls and the skin's draw does not:  if ps == <a culled pass> / run = <the draw, culled> / else / <the draw>
    culleds = {value: str(n) for n, value in enumerate(ranges)} if ownCulls else {}
    culledLists = []
    for value, n in culleds.items():
        text = FRB.SectionText(z3, "CommandList" + toModName + K.Remap + "Culled" + n)
        for i, cull in enumerate(sorted(set(ownCulls.values()))):
            (text.orElseIf if i else text.open)(" || ".join("ps == " + index for index, of in ownCulls.items() if of == cull)).key(K.Run, K.CustomShader + toModName + K.Remap + "Culled" + n + cull.capitalize())
            culledLists.append(FRB.SectionText(z3, K.CustomShader + toModName + K.Remap + "Culled" + n + cull.capitalize()).keys([(K.Cull, cull), (K.RasterizerStateMerge, "true"), (K.DrawIndexed, value)]).build())
        culledLists.append(text.orElse().key(K.DrawIndexed, value).close().build())
    headSkins = [("", f"{c}_headposition"), ("", f"{c}_headblend")]
    headLists = [("CommandList" + headName[c] + "Skin", [
                     *[(K.Resource + headName[c] + bakOf + "Bak", f"ref {bakOf.lower()}") for bakOf in ("So0", "Vb0", "Vb2")], ("so0", K.Resource + headName[c] + "Skinned"),
                     *[(K.Run, "CommandList" + headName[c] + (n[len(K.TextureOverride):] if n.startswith(K.TextureOverride) else n)) for n in found["preSkins"][c]],
                     *[(bakOf.lower(), K.Resource + headName[c] + bakOf + "Bak") for bakOf in ("So0", "Vb0", "Vb2")]]),
                 ("CommandList" + headName[c] + "Begin", [
                     *[(K.Resource + headName[c] + bakOf + "Bak", f"ref {reg}") for bakOf, reg in (("Vb0", "vb0"), ("Vb3", "vb3"), ("Cb1", "vs-cb1"), ("Ib", "ib"))],
                     (K.Ib, K.Resource + headName[c] + "Ib"), (K.Vb0, K.Resource + headName[c] + "Skinned"), ("vb3", K.Resource + headName[c] + "Skinned"),
                     ("vs-cb1", K.Resource + headName[c] + "World")]),
                 ("CommandList" + headName[c] + "End", [(reg, K.Resource + headName[c] + bakOf + "Bak") for bakOf, reg in (("Vb0", "vb0"), ("Vb3", "vb3"), ("Cb1", "vs-cb1"), ("Ib", "ib"))]),
                 (K.Resource + headName[c] + "Skinned", [(K.Type, "Buffer"), (K.Stride, str(POSITION_STRIDE)), ("array", str(found["vertexCount"][c])), ("bind_flags", "vertex_buffer stream_output")]),
                 *[(K.Resource + headName[c] + name, []) for name in ("So0Bak", "Vb0Bak", "Vb2Bak", "Vb3Bak", "Cb1Bak", "IbBak", "Ib", "World")]] if head else []
    if head:
        headBlend = FRB.VGRemapBlendReplace((0, "", f"{c}_RemapHeadBlend"), S, FROM, TO, "blend", "Head", c, ROUTES[HEAD[c][0]])
        headBlend.rowModName = TARGET

    # ---- the pass filters both of those use, once per .ini: by the first component that needs them and that the mod draws
    owner = next((d for d in ROUTES if (d in EXTRAS or d in FROZEN) and found["onIb"][d]), None)
    passFilters = [tags.section(i, "ShaderOverride" + TARGET + K.Remap + label) for i, tag in enumerate(tags.tags())
                   for label, _, _, shader in passes if shader == tag.shaderHash]

    return FRB.MigotoFixer(parser, modsToFix = [toModName], copyPreamble = FRB.IniComments.GIMIObjMergerPreamble, graphGroupEdits = [
        # ---- 1. the lines a Body mesh drawn from the Legs slot carries, copied before the remap drops the Legs graphs
        *[named("crossCopy", FRB.GraphCopy((0, "", f"{second}_{slot}"), (0, "", f"{c}_cross_{slot}"),
                lambda section, part, i, lines = found["crossLines"][(first, second)]: (section.name, [p.id for p in section.parts].index(part.id), i) in lines))
          for first, second, slot in crossCopies],

        # ---- 2. this component's graphs only: every other component's are another fixer's
        named("remap", FRB.GraphGroupRemap({**{(0, "", f"{d}_{obj}"): [(0, "", f"{d}_{obj}", lambda name: name)] if d == c else []
                                               for d in ROUTES for obj in OBJS[d]},
                                            **{(0, "", f"{c}_cross_{slot}"): [(0, "", f"{c}_cross_{slot}", lambda name: name)] for _, _, slot in crossCopies}})),

        # ---- 2a. the downloads behind a game mesh this component is drawn from
        *[named("gameMesh", FRB.ResRegCollect({(0, "", f"{c}_{obj}"): reg for obj in objs}, {"extra": FRB.FileDownloadCreate((0, "", f"{c}_gameMesh{kind}"), {
                name: FRB.FileDownloadCreate.File(keys, name[len(K.Resource):] + ext,
                                                  FRB.DownloadTools.url(*DOWNLOADS, SOURCE + c, file, ext))})},
                resPredicates = {(0, "", f"{c}_{obj}"): lambda reg, value, data, name = name: N.removeRefPrefix(value) == name for obj in objs}))
          for kind, (reg, objs, file, ext, keys) in GAME_MESH_FILES.get(c, {}).items() if c in found["gameMesh"]
          for name in [K.Resource + FRB.DownloadTools.perIniName(toModName, c + kind, iniFile.file)]],

        # ---- 2b. the pre-skin of the HEAD triangles: the lines of this component's own (its vb0, vb2, draw), as lists the other
        #          component's pre-skin runs; and that pre-skin, which runs them after each of its draws, and its draw's world matrix
        *([step for g, kind in zip(headSkins, ("position", "blend")) for step in [
            named("head", FRB.GraphCopy((0, "", f"{c}_{kind}"), (0, *g), lambda section, part, i: part.getByInd(i)[0].strip().lower() in (K.Vb0, "vb2", K.Draw)
                                        or (part.getByInd(i)[0].strip().lower() == K.Run and part.getByInd(i)[1].strip() in iniFile.getIfTemplates()))),
            named("head", FRB.GraphGroupEdit([{g: [FRB.GraphRename(lambda name: "CommandList" + headName[c] + (name[len(K.TextureOverride):] if name.startswith(K.TextureOverride) else name))]}]))]]
          if head else []),
        *[named("head", FRB.GraphGroupEdit([{
            **{("", f"{c}_{kind}"): [FRB.RegAnchorAdd([K.Draw], lambda key, value, run = "CommandList" + headName[h] + "Skin": [(K.Run, run)])] for kind in ("position", "blend")},
            **{slot: [FRB.RegIfTemplateAdd(FRB.SectionText(z3, "").key(K.Resource + headName[h] + "World", "copy vs-cb1").build(),
                                           FRB.RegIfTemplateAdd.Position.AfterKey, K.MatchFirstIndex)] for slot in slots}}])) for h in skins],

        # ---- 2c. the vertex groups whose rest pose is moved to fit the bone they go to (REST_TRANSFORMS): the position buffer beside the
        #          mod's own blend, written with those vertices moved
        *([named("restPose", FRB.ResGroupCollect(["rest"],
                {(0, "", f"{c}_RemapPosition"): {(0, "", f"{c}_blend"): K.Vb0, (0, "", f"{c}_position"): K.Vb0},
                 (0, "", f"{c}_restGroups"): {(0, "", f"{c}_blend"): "vb2", (0, "", f"{c}_position"): "vb2"}},
                {(0, "", f"{c}_RemapPosition"): {"rest": FRB.BufReplace((0, "", f"{c}_RemapPosition"), "position")},
                 (0, "", f"{c}_restGroups"): {"rest": FRB.ResIdentity((0, "", f"{c}_restGroups"), resType = "blend")}},
                {"rest": lambda query, isBuilt: FRB.VGTransformGroupResource(c + "RestPose", FRB.VGTransformConfig(REST_TRANSFORMS[c]), isBuilt)},
                inputResTypes = [(0, "", f"{c}_restGroups")], id = 0))] if c in REST_TRANSFORMS else []),

        # ---- 3. the blend, wherever the component's sections bind it (a mod may pre-skin from the Blend or the Position
        #         section); the texcoord where the two strides differ, and one a section borrows from another component
        named("blend", FRB.ResRegCollect({(0, "", f"{c}_blend"): "vb2", (0, "", f"{c}_position"): "vb2"}, {K.Blend: blend})),
        #         -- first the copy that keeps TEXCOORD2, for the passes that read it: a list per texcoord the component's sections
        #         bind, run right after each line that binds it (a mod may bind it again in the section that draws)
        *([named("projected", FRB.GraphCreate((0, "", f"{c}_projected"), z3 = z3, sectionsOf = lambda group: projectedLists if group == 0 else [])),
           named("projected", FRB.ResRegCollect({(0, "", f"{c}_projected"): K.Vb1},
            {"texcoord": FRB.BufRestrideReplace((0, "", f"{c}_RemapProjectedTexcoord"), "texcoord", TEXCOORD_LAYOUT[(fromStride, fromStride)], TEXCOORD_LAYOUT[(toStride, toStride)], TEXCOORD_FILL, "Projected")})),
           named("projected", FRB.ResRegCollect({(0, "", f"{c}_projected"): insideRes + "Texcoord"},
            {"texcoord": FRB.BufRestrideReplace((0, "", f"{c}_RemapInsideTexcoord"), "texcoord", TEXCOORD_INSIDE, TEXCOORD_LAYOUT[(toStride, toStride)], TEXCOORD_FILL, "Inside")})),
           named("projected", FRB.GraphGroupEdit([{
            ("", f"{c}_projected"): [FRB.RegNewVals({insideRes + "Texcoord": FRB.FromOldVal(lambda old, modType: "ref " + N.removeRefPrefix(old))})],
            ("", f"{c}_RemapProjectedTexcoord"): [FRB.RegNewVals({K.Stride: str(toStride)})],
            ("", f"{c}_RemapInsideTexcoord"): [FRB.RegNewVals({K.Stride: str(toStride)})],
            **{g: [FRB.RegAnchorAdd([K.Vb1], lambda key, value: [(K.Run, fadeList + N.removeRefPrefix(value))] if N.removeRefPrefix(value) in texcoords
                                                                                 else [(insideRes + "Texcoord", K.Null)] if insides else None)]
               for g in [("", f"{c}_texcoord"), ("", f"{c}_blend"), ("", f"{c}_position"), *slots]}}]))]
          if projected else []),
        *([named("texcoord", FRB.ResRegCollect({(0, "", f"{c}_texcoord"): K.Vb1},
            {"texcoord": FRB.BufRestrideReplace((0, "", f"{c}_RemapTexcoord"), "texcoord", TEXCOORD_LAYOUT[(fromStride, fromStride)], TEXCOORD_LAYOUT[(fromStride, toStride)], TEXCOORD_FILL)},
            resPredicates = {(0, "", f"{c}_texcoord"): lambda reg, value, data: found["strides"].get(N.removeRefPrefix(value), fromStride) == fromStride}))]
          if fromStride != toStride else []),
        named("texcoord", FRB.ResRegCollect({(0, *g): K.Vb1 for g in slots + [("", f"{c}_blend"), ("", f"{c}_position")]},
            {"texcoord": FRB.BufRestrideReplace((0, "", f"{c}_RemapBorrowedTexcoord"), "texcoord", TEXCOORD_LAYOUT[(borrowedStride, borrowedStride)], TEXCOORD_LAYOUT[(borrowedStride, toStride)], TEXCOORD_FILL)},
            resPredicates = {(0, *g): lambda reg, value, data: found["strides"].get(N.removeRefPrefix(value)) == borrowedStride
                             for g in slots + [("", f"{c}_blend"), ("", f"{c}_position")]})),
        *([named("texcoord", FRB.GraphGroupEdit([{("", f"{c}_RemapTexcoord"): [FRB.RegNewVals({K.Stride: str(toStride)})]}]))] if fromStride != toStride else []),
        named("texcoord", FRB.GraphGroupEdit([{("", f"{c}_RemapBorrowedTexcoord"): [FRB.RegNewVals({K.Stride: str(toStride)})]}])),

        # ---- 4. THE BAND EDIT on every light map the component binds: the `ref` comes off for the collect (which looks the
        #         value up as a section name) and goes back on (without it 3DMigoto COPIES the resource); a `ref <variable>`
        #         names no file and is left alone
        *([named("bands", FRB.GraphGroupEdit([{slot: [FRB.RegNewVals({ZZMI_TEXTURE + "LightMap": FRB.FromOldVal(lambda old, modType: N.removeRefPrefix(old))})] for slot in slots}]))]
          + [named("bands", FRB.ResRegCollect({(0, *graph): reg},
                {"lightMap": FRB.TexReplace((0, "", f"{c}_{resName}"), FRB.TexEditor(filters = [FRB.CppMaterialBandRemapFilter(bands, "", 0)], compress = False, mipmaps = True),
                                            "resourceRemapTexEdit", resSubType = t + "LightMap")},
                resPredicates = {(0, *graph): lambda reg, value, data: not value.strip().lower().startswith("ref ")}))
             for graph, reg, resName in lightMaps]
          + [named("bands", FRB.GraphGroupEdit([{slot: [FRB.RegNewVals({ZZMI_TEXTURE + "LightMap": FRB.FromOldVal(
                lambda old, modType: old if N.removeRefPrefix(old).lower() == K.Null else "ref " + N.removeRefPrefix(old))})] for slot in slots}]))]
          if bands else []),

        # ---- 5. names, hashes, each slot's first index and count, and the draw stride (Position + Texcoord + Blend: the target's)
        named("objects", FRB.GraphGroupEdit([{
            ("", f"{c}_ib"): [rename["ib"], hashRemap],
            ("", f"{c}_blend"): [rename["blend"], hashRemap],
            ("", f"{c}_texcoord"): [rename["fix"], hashRemap],
            ("", f"{c}_vertexlimit"): [rename["fix"], hashRemap, FRB.RegNewVals({"override_byte_stride": str(POSITION_STRIDE + toStride + BLEND_STRIDE)})],
            ("", f"{c}_position"): [rename["fix"], hashRemap],
            **{("", f"{c}_{slot}"): [rename["fix"], hashRemap, FRB.RegNewVals({K.MatchFirstIndex: index, "match_index_count": str(indexCount)})]
               for slot, (_, index, indexCount) in SLOTS[c].items()},
            **{("", f"{c}_tex_{role}"): [rename["fix"], hashRemap] + ([FRB.RegRemove({K.MatchPriority: None}), FRB.RegIfTemplateAdd(
                FRB.SectionText(z3, "").keys([(K.MatchIndexCount, shared[role]), (K.MatchPriority, "2")]).build(), FRB.RegIfTemplateAdd.Position.AfterKey, K.Hash)] if role in shared else [])
               for _, role, _ in TEXTURES[c]}}])),

        # ---- 5b. each ib of this component's in two halves of the same length, the triangles on a HEAD bone and the rest (one a half
        #          leaves out is blanked in place, so the mod's draw ranges hold for both), and the first drawn after each draw
        *([named("head", FRB.GraphGroupEdit([{g: [FRB.RegAnchorAdd([K.Ib], lambda key, value: [(K.Resource + headName[c] + "Ib", N.removeRefPrefix(value))]
                                                                   if N.removeRefPrefix(value) in headIbs else None),
                                                  FRB.RegAnchorAdd([K.DrawIndexed], lambda key, value: [(K.Run, "CommandList" + headName[c] + "Begin"), (K.DrawIndexed, value),
                                                                                                        (K.Run, "CommandList" + headName[c] + "End")])] for g in headDraws}]))]
          + [named("head", FRB.ResGroupCollect(["split"],
                {(0, "", f"{c}_headIb{half}"): {(0, *g): reg for g in headDraws}, (0, "", f"{c}_headGroups{half}"): {(0, *g): "vb2" for g in headSkins}},
                {(0, "", f"{c}_headIb{half}"): {"split": FRB.BufReplace((0, "", f"{c}_headIb{half}"), "ib", "Head" + half, extraKVPs = [(K.Format, K.FormatR32UInt)], filePerSection = True)},
                 (0, "", f"{c}_headGroups{half}"): {"split": FRB.ResIdentity((0, "", f"{c}_headGroups{half}"), resType = "blend")}},
                {"split": lambda query, isBuilt, taken = half == "Taken": FRB.IbSplitGroupResource(c + "HeadSplit", FRB.IbSplitConfig(groups = HEAD[c][1], taken = taken), isBuilt)},
                resPredicates = {(0, "", f"{c}_headIb{half}"): {(0, *g): lambda reg, value, data: N.removeRefPrefix(value) in headIbs for g in headDraws}},
                inputResTypes = [(0, "", f"{c}_headGroups{half}")], id = 0)) for half, reg in (("Rest", K.Ib), ("Taken", K.Resource + headName[c] + "Ib"))]
          + [named("head", FRB.ResRegCollect({(0, *g): "vb2" for g in headSkins}, {K.Blend: headBlend})),
             named("head", FRB.GraphGroupEdit([{g: [FRB.RegNewVals({K.Resource + headName[c] + "Ib": FRB.FromOldVal(lambda old, modType: "ref " + N.removeRefPrefix(old))})] for g in headDraws}])),
             named("head", FRB.GraphGroupEdit([{slot: [FRB.RegIfTemplateAdd(FRB.SectionText(z3, "").key(K.Resource + headName[c] + "Ib", K.Null).build(), FRB.RegIfTemplateAdd.Position.Top)] for slot in slots}])),
             named("head", FRB.GraphCreate((0, "", f"{c}_headLists"), plainSections = headLists))]
          if head else []),

        # ---- 5c. the inside of cloth, after each draw, in the passes that bind the copy keeping TEXCOORD2
        *([named("inside", FRB.GraphGroupEdit([{g: [FRB.RegAnchorAdd([K.DrawIndexed], lambda key, value:
                [(K.Run, "CommandList" + toModName + K.Remap + "Inside" + insides[value.strip()])] if value.strip() in insides else None)]
                for g in [("", f"{c}_ib")] + slots + [("", f"{c}_cross_{slot}") for slot in insideCross]}])),
           named("inside", FRB.GraphCreate((0, "", f"{c}_insideLists"), z3 = z3, sectionsOf = lambda group: insideLists if group == 0 else [])),
           named("inside", FRB.GraphCreate((0, "", f"{c}_insideResources"), plainSections = [
               *[(insideRes + name, []) for name in ("Texcoord", "Front", "World")], (insideRes + "Flipped", [(K.Type, "Buffer")]),
               (insideRes + "FlippedRows", [(K.Type, "RWStructuredBuffer"), (K.Stride, "16"), (K.Array, str(worldRows))])])),
           named("inside", FRB.ResRegCollect({(0, "", f"{c}_insideLists"): K.Cs}, {"flip": FRB.FileRefAdd({
               insideFlip: FLIP_SHADER.format(rows = worldRows, isNormal = " || ".join(f"row == {row}" for row in normalRows)).encode("utf-8")})}))]
          if insides else []),

        # ---- 5d. the draws she culls and the skin's draw does not
        *([named("culled", FRB.GraphGroupEdit([{g: [FRB.RegAnchorAdd([K.DrawIndexed], lambda key, value:
                [(K.Run, "CommandList" + toModName + K.Remap + "Culled" + culleds[value.strip()])] if value.strip() in culleds else None,
                FRB.RegAnchorAdd.Placement.Replace)] for g in [("", f"{c}_ib")] + slots}])),
           named("culled", FRB.GraphCreate((0, "", f"{c}_culledLists"), z3 = z3, sectionsOf = lambda group: culledLists if group == 0 else []))]
          if culleds else []),

        # ---- 6. her game textures: the overrides, the raw light map downloads (an undo deletes what the fix's sections name),
        #         the binding first in each recolouring copy, and the downloads behind every `this` naming one
        *([named("fallbacks", FRB.GraphCreate((0, "", f"{c}_fallback"), plainSections = overrides))] if overrides else []),
        *([named("fallbacks", FRB.GraphCreate((0, "", f"{c}_fallbackRaw"), plainSections = raws))] if raws else []),
        *([named("fallbacks", FRB.GraphGroupEdit(
            [{("", f"{c}_tex_{role}"): [FRB.RegIfTemplateAdd(FRB.SectionText(z3, "").key(K.This, K.Resource + FRB.DownloadTools.perIniName(toModName, Role, iniFile.file)).build(),
                                                             FRB.RegIfTemplateAdd.Position.AfterKey, K.Hash)] for role, Role in recoloured}],
            keyFilters = [{("", f"{c}_tex_{role}"): lambda data, modType, ini: FRB.Ranges.createFull() if data.section.firstVal(K.This) is not None else FRB.Ranges.createEmpty()
                           for role, _ in recoloured}]))] if recoloured else []),
        *([named("fallbacks", FRB.ResRegCollect({(0, *g): K.This for g in downloadSources}, {"download": FRB.FileDownloadCreate((0, "", f"{c}_fallbackDL"), downloads)},
                                                resPredicates = {(0, *g): lambda reg, value, data: N.removeRefPrefix(value) in downloads for g in downloadSources}))]
          if downloads else []),

        # ---- 7. the Body draws made from the Legs slot
        *[named("cross", FRB.GraphGroupEdit([{("", f"{second}_{slot}"): [FRB.RegNewVals({K.Ib: FRB.FromOldVal(
            lambda old, modType, ibs = found["crossIbs"][(first, second)]: K.Null if N.removeRefPrefix(old) in ibs else old)})] for slot in SLOTS[second]}]))
          for first, second in CROSS if second == c and found["crossLines"][(first, second)]],
        *[step for second, role, Role, label, reg, _ in crossStreamed for name in [FRB.DownloadTools.perIniName(toModName, second + Role, iniFile.file)] for step in [
            named("cross", FRB.GraphCreate((0, "", f"{c}_crossStreamed_{role}{label}"), plainSections = [(K.CommandList + "Game" + Role, [(reg, K.Resource + name)])])),
            named("cross", FRB.ResRegCollect({(0, "", f"{c}_crossStreamed_{role}{label}"): reg}, {"download": FRB.FileDownloadCreate((0, "", f"{c}_crossStreamedDL{label}"), {
                K.Resource + name: FRB.FileDownloadCreate.File(file = name + ".dds", url = FRB.DownloadTools.url(*DOWNLOADS, SOURCE + second, "A" + Role, ".dds"))})}))]],
        *[step for second, role, label, reg, _ in crossTex for step in [
            named("cross", FRB.GraphCreate((0, "", f"{c}_crossTex_{role}{label}"), graph = lambda names = found["crossRecolours"][(second, role)]:
                  FRB.IniSectionGraph({n: iniFile.getIfTemplates()[n] for n in names}, names))),
            named("cross", FRB.GraphFilter([(0, "", f"{c}_crossTex_{role}{label}")], lambda section, part, i: part.getByInd(i)[0].strip().lower() == K.This)),
            named("cross", FRB.GraphGroupEdit([{("", f"{c}_crossTex_{role}{label}"): [FRB.RegRemap({K.This: [reg]})]}]))]],
        *([named("cross", FRB.GraphGroupEdit([{g: [FRB.GraphRename(lambda name, label = label: "CommandList" + toModName + K.Remap + "Cross" + label
                                                                   + (name[len(K.TextureOverride):] if name.startswith(K.TextureOverride)
                                                                      else name[len(K.CommandList):] if name.startswith(K.CommandList) else name))] for g, label, _ in lists}]))]
          + [step for slot, label, _, cull in crossCulls for step in [
                named("cross", FRB.GraphCreate((0, "", f"{c}_crossCull_{slot}{label}"), plainSections = [
                    (K.CustomShader + toModName + K.Remap + "Cross" + label + slot.upper(), [(K.Cull, cull), (K.RasterizerStateMerge, "true")])])),
                named("cross", FRB.GraphInherit((0, "", f"{c}_crossCull_{slot}{label}"), (0, "", f"{c}_cross_{slot}"), K.Run, True))]]
          + [named("cross", FRB.GraphInherit((0, *host), (0, *g), K.Run, True,
                                             partFilter = lambda data, modType, ini: FRB.Ranges.createFull() if data.sectionName == into else FRB.Ranges.createEmpty(),
                                             adder = lambda graph, kvps, ini, modType, modName, when = when: FRB.RegBottomAdd(kvps) if when == ""
                                                     else FRB.RegIfTemplateAdd(FRB.SectionText(z3, "").open(when).keys(kvps).close().build(), FRB.RegIfTemplateAdd.Position.Bottom)))
             for g, when in [(g, when) for g, _, when in lists] + [(("", f"{c}_crossCull_{slot}{label}"), "ps == " + index) for slot, label, index, _ in crossCulls]]
          if lists else []),

        # ---- 8a. her own material tables, per pass: after each drawn copy's first index, and first in a cross draw's list
        *([named("frozen", FRB.GraphGroupEdit([{g: [FRB.RegIfTemplateAdd(text, FRB.RegIfTemplateAdd.Position.AfterKey, K.MatchFirstIndex) if where == "slot"
                                                    else FRB.RegIfTemplateAdd(text, FRB.RegIfTemplateAdd.Position.Top)] for g in graphs}]))
           for text, (where, graphs, _, _, _) in zip(frozenText, frozen)]
          + [named("frozen", FRB.ResRegCollect({(0, *g): reg for g in graphs},
                {"extra": FRB.FileDownloadCreate((0, "", f"{c}_frozenDL{n}"), {
                    K.Resource + FRB.DownloadTools.perIniName(toModName, file, iniFile.file): FRB.FileDownloadCreate.File(
                        [(K.Type, "Buffer")], FRB.DownloadTools.perIniName(toModName, file, iniFile.file) + ".buf", FRB.DownloadTools.url(*DOWNLOADS[:2], folder, SOURCE, file, ".buf"))
                    for _, file in perPass})},
                resPredicates = {(0, *g): lambda reg, value, data, names = {K.Resource + FRB.DownloadTools.perIniName(toModName, file, iniFile.file) for _, file in perPass}:
                                 N.removeRefPrefix(value) in names for g in graphs}))
             for n, (_, graphs, reg, perPass, folder) in enumerate(frozen)]
          if frozen else []),

        *([named("merged", FRB.GraphGroupEdit([{g: [FRB.RegIfTemplateAdd(text, FRB.RegIfTemplateAdd.Position.AfterKey, K.MatchFirstIndex) if where == "slot"
                                                    else FRB.RegIfTemplateAdd(text, FRB.RegIfTemplateAdd.Position.Top)] for g in graphs}]))
           for text, (where, graphs, *_) in zip(mergedText, merged)]
          + [named("merged", FRB.GraphCreate((0, "", f"{c}_merges"), z3 = z3, sectionsOf = lambda group: merges if group == 0 else [])),
             named("merged", FRB.GraphCreate((0, "", f"{c}_mergedResources"), plainSections = [section for _, _, _, _, name, _, _, rows in merged for section in [
                 (K.Resource + name, [(K.Type, "Buffer")]), (K.Resource + name + "Rows", [(K.Type, "RWStructuredBuffer"), (K.Stride, "16"), (K.Array, str(rows))])]])),
             named("merged", FRB.ResRegCollect({(0, "", f"{c}_merges"): K.Cs}, {"merge": FRB.FileRefAdd({
                 file + "Merge.hlsl": MERGE_SHADER.format(rows = rows, isLive = " || ".join(f"row == {row}" for row in live)).encode("utf-8")
                 for _, _, _, _, _, file, live, rows in merged})}))]
          if merged else []),

        # ---- 8b. her hair accessories
        *([named("extras", FRB.GraphGroupEdit([{
            ("", f"{c}_blend"): preSkins,
            ("", f"{c}_position"): preSkins,
            ("", f"{c}_vertexlimit"): [FRB.RegNewVals({"override_vertex_count": FRB.FromOldVal(lambda old, modType: str(base) if old.strip() == str(count) else old)})],
            slots[0]: [FRB.RegIfTemplateAdd(drawText, FRB.RegIfTemplateAdd.Position.AfterKey, K.MatchFirstIndex)]}],
            keyFilters = [{slots[0]: lambda data, modType, ini, into = N.getRunOrderName(drawnFirst[0], N.getRemapFixName(drawnFirst[0], toModName)):
                           FRB.Ranges.createFull() if data.sectionName == into else FRB.Ranges.createEmpty()}]))]
          + [named("extras", FRB.ResRegCollect({(0, *g): reg for g in graphs}, {"extra": FRB.FileDownloadCreate((0, "", f"{c}_extraDL{kind}"), {
                K.Resource + FRB.DownloadTools.perIniName(toModName, name + kind, iniFile.file): FRB.FileDownloadCreate.File(
                    keys, FRB.DownloadTools.perIniName(toModName, name + kind, iniFile.file) + ext,
                    FRB.DownloadTools.url(*DOWNLOADS, SOURCE, name + ("A" if kind == "IB" else kind), ext)) for name, *_ in extras})},
                resPredicates = {(0, *g): lambda reg, value, data, kind = kind: N.removeRefPrefix(value) in {
                    K.Resource + FRB.DownloadTools.perIniName(toModName, name + kind, iniFile.file) for name, *_ in extras} for g in graphs}))
             for kind, reg, graphs, ext, keys in extraFiles]
          + [named("extras", FRB.ResRegCollect({(0, *slots[0]): K.Vb1}, {"extra": FRB.FileAddCreate((0, "", f"{c}_extraPad"), {
                pad: FRB.FileAddCreate.File([(K.Type, "Buffer"), (K.Stride, "20")], FRB.DownloadTools.perIniName(toModName, "AccessoryTexcoord", iniFile.file) + ".buf",
                                            bytes = bytes(20 * count),
                                            appendFiles = [FRB.DownloadTools.perIniName(toModName, name + "Texcoord", iniFile.file) + ".buf" for name, *_ in extras])})},
                resPredicates = {(0, *slots[0]): lambda reg, value, data: N.removeRefPrefix(value) == pad})),
             named("extras", FRB.GraphCreate((0, "", f"{c}_extraBak"), plainSections = [(bak, []), *((ibBak, []) for ibBak, _ in ibBaks)]))]
          if extras else []),

        # ---- 8b2. the objects the target's game draws for its own outfit only (HIDDEN)
        *([named("hidden", FRB.GraphCreate((0, "", f"{c}_hidden"), plainSections = [
            (K.TextureOverride + FRB.DownloadTools.perIniName(toModName, name + "Hide", iniFile.file), [(K.Hash, ib), (K.Handling, K.Skip)]) for name, ib in HIDDEN[c]]))]
          if draws and c in HIDDEN else []),

        # ---- 8c. her game textures, after each drawn copy's first index (so before her hair accessories too)
        *([named("gameTextures", FRB.GraphGroupEdit([{slot: [FRB.RegIfTemplateAdd(text, FRB.RegIfTemplateAdd.Position.AfterKey, K.MatchFirstIndex) for text in gameTextureText]
                                                      for slot in slots}])),
           named("gameTextures", FRB.ResRegCollect({(0, *slot): [reg for _, reg in gameTextures] for slot in slots},
                {"extra": FRB.FileDownloadCreate((0, "", f"{c}_gameTexturesDL"), {
                    K.Resource + FRB.DownloadTools.perIniName(toModName, ROLE_NAMES[role], iniFile.file): FRB.FileDownloadCreate.File(
                        [], FRB.DownloadTools.perIniName(toModName, ROLE_NAMES[role], iniFile.file) + ".dds", FRB.DownloadTools.url(*DOWNLOADS, SOURCE, ROLE_NAMES[role], ".dds"))
                    for role, _ in gameTextures})},
                resPredicates = {(0, *slot): lambda reg, value, data, names = {K.Resource + FRB.DownloadTools.perIniName(toModName, ROLE_NAMES[role], iniFile.file) for role, _ in gameTextures}:
                                 N.removeRefPrefix(value) in names for slot in slots}))]
          if gameTextures else []),

        # ---- 8d. the roles bound to their registers, before all of that: ZZMI notes what the game binds first
        *([named("fallbacks", FRB.GraphGroupEdit([{slot: [FRB.RegIfTemplateAdd(registerText, FRB.RegIfTemplateAdd.Position.AfterKey, K.MatchFirstIndex)] for slot in slots}])),
           named("fallbacks", FRB.ResRegCollect({(0, *slot): registerRegs for slot in slots}, {"download": FRB.FileDownloadCreate((0, "", f"{c}_fallbackRegDL"), downloads)},
                                                resPredicates = {(0, *slot): lambda reg, value, data: N.removeRefPrefix(value) in downloads for slot in slots}))]
          if registers else []),

        # ---- 8e. the pass filters
        *([named("passFilters", FRB.GraphCreate((0, "", f"{c}_passFilters"), z3 = z3, sectionsOf = lambda group: passFilters if group == 0 else []))]
          if owner == c and (frozen or extras or registers) else []),
    ])


def fix(folder, downloadMode = FRB.DownloadMode.Normal, fromVersion = None, toVersion = None):
    """Fixes the mods under 'folder' from SOURCE to every component of TARGET with this parser and its fixers"""
    FRB.CppStrategyOverrides.setParser(SOURCE, makeParser)
    for t in ROUTES.values():
        FRB.CppStrategyOverrides.setFixer(SOURCE, TARGET + t, makeFixer)
    try:
        service = FRB.RemapService(path = folder, keepBackups = False, downloadMode = downloadMode, fromModTypeIds = {S.modTypeId},
                                   **({"fromVersion": fromVersion} if fromVersion else {}), **({"toVersion": toVersion} if toVersion else {}))
        service.fix()
        return service.stats
    finally:
        FRB.CppStrategyOverrides.clear()


if __name__ == "__main__":
    args = argparse.ArgumentParser()
    args.add_argument("folder")
    args.add_argument("--download", default = "Disabled", help = "the run's download mode: Disabled (the default), Normal or Always")
    args = args.parse_args()
    stats = fix(os.path.abspath(args.folder), getattr(FRB.DownloadMode, args.download.capitalize()))
    for path, error in stats.ini.skipped.items():
        print("SKIPPED", path, error)
