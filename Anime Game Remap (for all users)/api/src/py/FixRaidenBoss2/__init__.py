import os
from pathlib import Path


# DLL resolution for windows
if os.name == "nt":
    os.add_dll_directory(str(Path(__file__).resolve().parent))

##### LocalImports

# --- C++ --------
from .core import CppAhoCorasickDFA
from .core import CppAlgo
from .core import IntTools
from .core import CppListTools
from .core import GraphTools
from .core import Ranges
from .core import CppTrie
from .core import DFA
from .core import OrderedMultiMap
from .core import OrderedMultiMapSqrt
from .core import RemappedKeyData
from .core import KeyRemapData
from .core import ReplaceList
from .core import ReplaceIf
from .core import FromOldVal
from .core import OrderedMultiMapIterator
from .core import OrderedMultiMapSqrtIterator
from .core import IOrderedMultiMap
from .core import appendAllToOrderedMultiMap
from .core import IfTemplatePart
from .core import IfPredPart
from .core import Z3Context
from .core import Z3Predicate
from .core import LogicTools
from .core import GraphVarFilter
from .core import IfContentPart
from .core import IfContentPartColourChange
from .core import IfContentPartColouring
from .core import IfTemplateNode
from .core import IfTemplateTree
from .core import IfTemplate
from .core import ListValue
from .core import SectionText
from .core import CallGraph
from .core import SectionIterData
from .core import SectionIterQueryData
from .core import IniSectionGraph
from .core import Hash64
from .core import Hash128
from .core import CppHashTools
from .core import Token
from .core import ParseContext
from .core import BaseTokenizer
from .core import FilteredTokenizer
from .core import IfPredTokenizer
from .core import SympyTokenizer
from .core import ParseNode
from .core import ParseTree
from .core import BaseSLR1Parser
from .core import SympyParser
from .core import IfPredParser
from .core import GameTypeId
from .core import GameTypeIdTools
from .core import DownloadMode
from .core import DownloadModeTools
from .core import RegFillMissingMode
from .core import IniGraphReplaceMode
from .core import IfPredPartType
from .core import IfPredPartTypeTools
from .core import LineUse
from .core import IniKeywords
from .core import IniGraphModObjKeywords
from .core import FileExt
from .core import FilePrefixes
from .core import FileTypes
from .core import ModTypeId
from .core import ModTypeIdTools
from .core import ModTypeIdData
from .core import ModType
from .core import CppGlobalModTypes
from .core import GlobalIniClassifiers
from .core import CppStrategyOverrides
from .core import GIBuilder
from .core import WWMIBuilder
from .core import ZZMIBuilder
from .core import IniClassifyStats
from .core import BaseIniClassifier
from .core import IniClassifier
from .core import IniFile
from .core import IniSharedState
from .core import BaseLogger
from .core import Logger
from .core import MultiModFixer
from .core import Version
from .core import VersionSet
from .core import ModDictAssets
from .core import ModMappedAssets
from .core import ModAssets
from .core import Hashes
from .core import Indices
from .core import VertexCounts
from .core import IndexCounts
from .core import VGOffsets
from .core import VGCounts
from .core import ShapeKeyChecksums
from .core import DrawPasses
from .core import TextureRegisters
from .core import GameShaders
from .core import ShapeKeyDispatchSizes
from .core import BoneCentroids
from .core import ShapeKeyRemaps
from .core import MaterialCodes, MaterialColours, TextureDescs, TextureThumbprints, TextureKinds
from .core import VGRemaps
from .core import BufType
from .core import BufDataType
from .core import BufBaseInt
from .core import BufSignedInt
from .core import BufUnSignedInt
from .core import BufBaseFloat
from .core import BufFloat
from .core import BufFloat16
from .core import BufUnorm
from .core import BufElementType
from .core import BinaryFile
from .core import CppBufFile
from .core import VGRemap
from .core import BlendFile
from .core import PositionFile
from .core import TexcoordFile
from .core import VertexColourFile
from .core import IbFile
from .core import WWMIBlend
from .core import WWMISections
from .core import WWMIShapeKeys
from .core import SkeletonNumberingProbe
from .core import RabbitFX
from .core import TexThumbprint
from .core import DownloadTools
from .core import IniComments
from .core import DrawUVCoverage
from .core import VbFile
from .core import BaseBufEditor
from .core import BufEditor
from .core import CppColour
from .core import CppColourRange
from .core import Colours, ColourRanges
from .core import CppTextureFile
from .core import CppBasePixelTransform
from .core import CppCorrectGamma
from .core import CppColourReplace
from .core import CppHighlightShadow
from .core import CppInvertAlpha
from .core import CppTempControl
from .core import CppTintTransform
from .core import CppTransparency
from .core import CppBaseTexFilter
from .core import CppGammaFilter
from .core import CppColourReplaceFilter
from .core import CppTransparencyAdjustFilter
from .core import CppInvertAlphaFilter
from .core import CppMaterialBandRemapFilter
from .core import ChannelMapFilter
from .core import CoolGlowFilter
from .core import GuidedScaleFilter
from .core import RegionFilter
from .core import CppHueAdjust
from .core import CppPixelFilter
from .core import CppBaseTexEditor
from .core import CppTexEditor
from .core import CppTexCreator
from .core import IniResource
from .core import IniFixResource
from .core import IniGroupedResource
from .core import RemapIniResourceMixin
from .core import RemapIniResource
from .core import RemapIniFixResource
from .core import RemapIniGroupedResource
from .core import RemapIniDownload
from .core import RemapBlendResource
from .core import RemapTexAddResource
from .core import RemapFileAddResource
from .core import RemapBufRestrideResource
from .core import RemapTexEditResource
from .core import FileStats
from .core import CachedFileStats
from .core import RemapStats
from .core import FileDownload
from .core import IniGraphGroup
from .core import IniResourceModel
from .core import IniSrcResourceModel
from .core import IniFixResourceModel
from .core import IniTexModel
from .core import IniDownloadModel
from .core import BaseIniPartEdit
from .core import BaseIniGraphPartEdit
from .core import BaseRegEdit
from .core import RegAdd
from .core import IniNamingTools
from .core import GIMIClassicFixer
from .core import TexRegLayout
from .core import RegValChecks
from .core import GIMIClassicParser
from .core import GIMISteps
from .core import SideMeshes
from .core import TexFxLayout
from .core import WWMINames
from .core import WWMIList
from .core import SanhuaList
from .core import SanhuaExorcistList
from .core import ChisaList
from .core import ChisaParfaitList
from .core import LynaeList
from .core import LynaePeppermintList
from .core import ChangliList
from .core import JinhsiList
from .core import JinhsiBlossomList
from .core import MornyeList
from .core import MornyePlushList
from .core import ChangliNymphList
from .core import ZZMIList
from .core import MiyabiList
from .core import CppIniFixFactory
from .core import CppIniParseFactory
from .core import GIMIObjPartFilter
from .core import RegAssetRemap
from .core import RegNewVals
from .core import RegRemap
from .core import RegRemove
from .core import BaseIniGraphEdit
from .core import GraphRename
from .core import GraphVarRename
from .core import RegFillMissing
from .core import RegSurroundedAdd
from .core import RegBottomAdd
from .core import RegDelimitedAdd
from .core import RegDelimitedAddMode
from .core import GraphRemove
from .core import IterGraphGroupEdit
from .core import GraphInherit
from .core import GraphGroupRemap
from .core import GraphGroupEdit
from .core import RegPartEdit
from .core import BaseResEdit
from .core import ResIdentity
from .core import ResReplace
from .core import ResCreate
from .core import RemapBlendReplace
from .core import TexCreate
from .core import TexReplace
from .core import FileAddCreate
from .core import FileRefAdd
from .core import FileDownloadCreate
from .core import VGRemapBlendReplace
from .core import ResRegCollect
from .core import GraphCollect
from .core import ResGroupCollect
from .core import BaseIniGraphGroupEdit
from .core import TextureRoles
from .core import IniParseData
from .core import IniParseRows
from .core import IParseResult
from .core import GraphEditVariables
from .core import GraphVarTake
from .core import GraphVarApply
from .core import EditScope
from .core import ShaderFilterTags
from .core import CustomShaderBackups
from .core import CppBaseIniParser
from .core import IniParseBuilder
from .core import CppIniParseBuilderArgs
from .core import BaseIniParser
from .core import GIMISectionClassifier
from .core import WWMISectionClassifier
from .core import MigotoParser
from .core import GIMIParser
from .core import WWMIParser
from .core import CppBaseIniFixer
from .core import IniFixBuilder
from .core import CppIniFixBuilderArgs
from .core import BaseIniFixer
from .core import MigotoFixer
from .core import GIMIFixer
from .core import WWMIFixer
from .core import IniFixingContext

# --- Cython -----
from .CyDictTools import CyDictTools
from .CyListTools import CyListTools
from .CyHashTools import CyHashTools
from .CyAlgo import CyAlgo

# --- Python -----
from .constants.BufDataTypes import BufDataTypes
from .constants.BufElementTypes import BufElementTypes
from .constants.BufFormatNames import BufFormatNames
from .constants.BufTypeNames import BufDataTypeNames, BufElementNames
from .constants.ByteSize import ByteSize
from .constants.ColourConsts import ColourConsts
from .constants.FileEncodings import FileEncodings
from .constants.FilePathConsts import FilePathConsts
from .constants.ImgFormats import ImgFormats
from .constants.GameTypes import GameTypes
from .constants.GlobalClassifiers import GlobalClassifiers
from .constants.GlobalPackageManager import GlobalPackageManager
from .constants.BaseModTypeBuilder import BaseModTypeBuilder
from .constants.ModTypes import ModTypes, ModTypeBuilder
from .constants.TexConsts import TexMetadataNames
from .constants.TexEngine import TexEngine

from .controller.enums.ShortCommandOpts import ShortCommandOpts
from .controller.enums.CommandOpts import CommandOpts

from .data.HashData import HashData
from .data.IndexData import IndexData
from .data.ModData import ModData
from .data.ModDataAssets import ModDataAssets
from .data.VGRemapData import VGRemapDataBuilder, vgRemapDataBuilder

from .exceptions.BadBufData import BadBufData
from .exceptions.BufFileNotRecognized import BufFileNotRecognized
from .exceptions.ConflictingOptions import ConflictingOptions
from .exceptions.DuplicateFileException import DuplicateFileException
from .exceptions.Error import Error
from .exceptions.FileException import FileException
from .exceptions.InvalidDownloadMode import InvalidDownloadMode
from .exceptions.InvalidGameType import InvalidGameType
from .exceptions.InvalidModType import InvalidModType
from .exceptions.MissingFileException import MissingFileException
from .exceptions.NoModType import NoModType
from .exceptions.RemapMissingBlendFile import RemapMissingBlendFile
from .exceptions.SyntaxErr import SyntaxErr


from .model.files.BufFile import BufFile
from .model.files.File import File
from .model.files.TextureFile import TextureFile

from .model.iniparserdicts import KeepFirstDict



from .core import CppBaseIniRemover
from .core import IniRemoveBuilder
from .core import CppIniRemoveBuilderArgs
from .core import BaseIniRemover
from .core import IniRemovalContext
from .core import RemapIniRemover
from .core import GlobalRemapIniRemover

from .model.strategies.texEditors.pixelTransforms.BasePixelTransform import BasePixelTransform
from .model.strategies.texEditors.pixelTransforms.ColourReplace import ColourReplace
from .model.strategies.texEditors.pixelTransforms.CorrectGamma import CorrectGamma
from .model.strategies.texEditors.pixelTransforms.InvertAlpha import InvertAlpha
from .model.strategies.texEditors.pixelTransforms.HighlightShadow import HighlightShadow
from .model.strategies.texEditors.pixelTransforms.TempControl import TempControl
from .model.strategies.texEditors.pixelTransforms.TintTransform import TintTransform
from .model.strategies.texEditors.pixelTransforms.Transparency import Transparency

from .model.strategies.texEditors.texFilters.BaseTexFilter import BaseTexFilter
from .model.strategies.texEditors.texFilters.ColourReplaceFilter import ColourReplaceFilter
from .model.strategies.texEditors.texFilters.GammaFilter import GammaFilter
from .model.strategies.texEditors.texFilters.HueAdjust import HueAdjust
from .model.strategies.texEditors.texFilters.InvertAlphaFilter import InvertAlphaFilter
from .model.strategies.texEditors.texFilters.MaterialBandRemapFilter import MaterialBandRemapFilter
from .model.strategies.texEditors.texFilters.PixelFilter import PixelFilter
from .model.strategies.texEditors.texFilters.TexMetadataFilter import TexMetadataFilter
from .model.strategies.texEditors.texFilters.TransparencyAdjustFilter import TransparencyAdjustFilter

from .model.strategies.texEditors.BaseTexEditor import BaseTexEditor
from .model.strategies.texEditors.TexEditor import TexEditor
from .model.strategies.texEditors.TexCreator import TexCreator


from .model.iftemplate.IfPredLogicGenerator import IfPredLogicGenerator
from .model.iftemplate.SympyIfPredGenerator import SympyIfPredGenerator

from .model.iniresources.IniGroupedResBuilder import IniGroupedResBuilder

from .model.textures.Colour import Colour
from .model.textures.ColourRange import ColourRange

from .core import IniParseDownloadData
from .core import DownloadData
from .model.Model import Model

from .tools.caches.Cache import Cache
from .tools.caches.LRUCache import LruCache

from .tools.concurrency.ConcurrentManager import ConcurrentManager
from .tools.concurrency.ProcessManager import ProcessManager
from .tools.concurrency.ThreadManager import ThreadManager

from .tools.enums.DeferredEnum import DeferredEnum
from .tools.enums.StrEnum import StrEnum

from .tools.files.FileService import FileService
from .tools.files.FilePath import FilePath

from .tools.nodes.Node import Node

from .tools.tries.AhoCorasicDFA import AhoCorasickDFA
from .tools.tries.AhoCorasickBuilder import AhoCorasickBuilder
from .tools.tries.AhoCorasickSingleton import AhoCorasickSingleton
from .tools.tries.BaseAhoCorasickDFA import BaseAhoCorasickDFA
from .tools.tries.PyWrapAhoCorasickDFA import PyWrapAhoCorasickDFA
from .tools.tries.Trie import Trie

from .tools.Algo import Algo
from .tools.BufTools import BufTools
from .tools.Builder import Builder
from .tools.DictTools import DictTools
from .tools.FlyweightBuilder import FlyweightBuilder
from .tools.Heading import Heading
from .tools.HeapNode import HeapNode
from .tools.HashTools import HashTools
from .tools.ListTools import ListTools
from .tools.PackageManager import PackageManager
from .tools.PackageData import PackageData
from .tools.TextTools import TextTools

from .core import RemapService
from .core import CppRemapServiceCLI
from .remapServiceCLI import RemapServiceCLI

from .main import remapMain
##### EndLocalImports

__all__ = ["CppListTools", "IntTools", "Ranges", "CppTrie", "CppAhoCorasickDFA", "CppAlgo",
           "OrderedMultiMap", "OrderedMultiMapSqrt", "RemappedKeyData", "KeyRemapData", "ReplaceList", "ReplaceIf", "FromOldVal", "OrderedMultiMapIterator", "OrderedMultiMapSqrtIterator", "IOrderedMultiMap", "appendAllToOrderedMultiMap", "IfTemplatePart", "IfPredPart", "Z3Context", "Z3Predicate", "LogicTools", "IfContentPart", "IfContentPartColourChange", "IfContentPartColouring", "Hash64", "Hash128", "CppHashTools", "Token", "ParseContext", "BaseTokenizer", "FilteredTokenizer", "IfPredTokenizer", "SympyTokenizer", "GameTypeId", "GameTypeIdTools", "DownloadMode", "DownloadModeTools", "RegFillMissingMode", "IniGraphReplaceMode", "IfPredPartType", "IfPredPartTypeTools", "LineUse", "IniKeywords", "IniGraphModObjKeywords", "FileExt", "FilePrefixes", "FileTypes", "ModTypeId", "ModTypeIdTools", "ModTypeIdData", "CppGlobalModTypes", "GlobalIniClassifiers", "CppStrategyOverrides", "IniClassifyStats", "BaseIniClassifier", "IniClassifier", "IniFile", "IniSharedState", "BaseLogger", "Logger", "Version", "VersionSet", "ModDictAssets", "ModMappedAssets", "ModAssets", "Hashes", "Indices", "VertexCounts", "VGRemaps", "IndexCounts", "VGOffsets", "VGCounts", "ShapeKeyChecksums", "DrawPasses", "TextureRegisters", "GameShaders", "ShapeKeyDispatchSizes", "BoneCentroids", "ShapeKeyRemaps", "MaterialCodes", "MaterialColours", "TextureDescs", "TextureThumbprints", "TextureKinds",
           "CppBufFile", "BlendFile", "PositionFile", "TexcoordFile", "VertexColourFile", "IbFile", "WWMIBlend", "WWMISections", "WWMIShapeKeys", "SkeletonNumberingProbe", "RabbitFX", "TexThumbprint", "DownloadTools", "IniComments", "DrawUVCoverage", "VbFile", "BaseBufEditor", "BufEditor",
           "CppColour", "CppColourRange", "Colours", "ColourRanges", "CppTextureFile",
           "CppBasePixelTransform", "CppCorrectGamma", "CppColourReplace", "CppHighlightShadow", "CppInvertAlpha", "CppTempControl", "CppTintTransform", "CppTransparency",
           "CppBaseTexFilter", "CppGammaFilter", "CppColourReplaceFilter", "CppTransparencyAdjustFilter", "CppInvertAlphaFilter", "CppMaterialBandRemapFilter", "ChannelMapFilter", "CoolGlowFilter", "GuidedScaleFilter", "RegionFilter", "CppHueAdjust", "CppPixelFilter",
           "CppBaseTexEditor", "CppTexEditor", "CppTexCreator",
           "IfTemplateNode", "IfTemplateTree", "IfTemplate", "ListValue", "SectionText", "CallGraph", "SectionIterData", "SectionIterQueryData", "IniSectionGraph",
           "BaseIniPartEdit", "BaseIniGraphPartEdit", "BaseRegEdit", "RegAdd", "RegAssetRemap", "RegNewVals", "RegRemap", "RegRemove",
           "GIMIObjPartFilter", "IniNamingTools",
           "GIMIClassicFixer", "GIMIClassicParser", "GIMISteps", "TexRegLayout", "RegValChecks",
           "SideMeshes", "TexFxLayout",
           "WWMINames", "WWMIList", "SanhuaList", "SanhuaExorcistList", "ChisaList", "ChisaParfaitList", "LynaeList", "LynaePeppermintList", "ChangliList", "ChangliNymphList", "JinhsiList", "JinhsiBlossomList", "MornyeList", "MornyePlushList", "ZZMIList", "MiyabiList", "CppIniFixFactory", "CppIniParseFactory",
           "BaseIniGraphEdit", "GraphRename", "GraphVarRename", "RegFillMissing",
           "GraphRemove", "GraphInherit", "GraphGroupRemap", "GraphGroupEdit", "RegPartEdit", "IterGraphGroupEdit",
           "BaseResEdit", "ResIdentity", "ResReplace", "ResCreate", "RemapBlendReplace", "TexCreate", "TexReplace", "FileAddCreate", "FileRefAdd", "FileDownloadCreate", "VGRemapBlendReplace", "ResRegCollect", "GraphCollect", "ResGroupCollect", "BaseIniGraphGroupEdit",
           "TextureRoles", "IniParseData", "IniParseRows", "IParseResult", "GraphEditVariables", "GraphVarTake", "GraphVarApply", "GraphVarFilter", "EditScope", "ShaderFilterTags", "CustomShaderBackups", "CppBaseIniParser", "BaseIniParser", "CppIniParseBuilderArgs", "GIMISectionClassifier", "WWMISectionClassifier", "MigotoParser", "GIMIParser", "WWMIParser", "CppBaseIniFixer", "BaseIniFixer", "CppIniFixBuilderArgs", "MigotoFixer", "GIMIFixer", "WWMIFixer", "MultiModFixer", "IniFixingContext",
            
           "CyDictTools", "CyListTools", "CyHashTools", "CyAlgo",

           "BufDataTypes", "BufElementTypes", "BufFormatNames", "BufDataTypeNames", "BufElementNames", "ByteSize", "ColourConsts", "FileEncodings", "FilePathConsts", "ImgFormats", "GameTypes", "GIBuilder", "WWMIBuilder", "ZZMIBuilder", "GlobalClassifiers", "GlobalPackageManager", "BaseModTypeBuilder", "ModTypes", "ModTypeBuilder", "TexMetadataNames", "TexEngine",
           "ShortCommandOpts", "CommandOpts",
           "HashData", "IndexData", "ModData", "ModDataAssets", "VGRemapDataBuilder", "vgRemapDataBuilder",
           "BadBufData", "BufFileNotRecognized", "ConflictingOptions", "DuplicateFileException", "Error", "FileException", "InvalidDownloadMode", "InvalidGameType",
           "InvalidModType", "MissingFileException", "NoModType", "RemapMissingBlendFile", "SyntaxErr",
           "BufDataType", "BufElementType", "BufBaseFloat", "BufFloat", "BufFloat16", "BufBaseInt", "BufSignedInt", "BufUnSignedInt", "BufType", "BufUnorm",
           "BufFile", "File", "TextureFile",
           "KeepFirstDict",
           "RegSurroundedAdd", "RegDelimitedAdd", "RegDelimitedAddMode", "RegBottomAdd",
           "IniFixBuilder",
           "IniParseBuilder",
           "CppBaseIniRemover", "BaseIniRemover", "CppIniRemoveBuilderArgs", "IniRemovalContext", "RemapIniRemover", "GlobalRemapIniRemover", "IniRemoveBuilder",
           "BasePixelTransform", "ColourReplace", "CorrectGamma", "InvertAlpha", "HighlightShadow", "TempControl", "TintTransform", "Transparency",
           "BaseTexFilter", "ColourReplaceFilter", "GammaFilter", "HueAdjust", "InvertAlphaFilter", "MaterialBandRemapFilter", "PixelFilter", "TexMetadataFilter", "TransparencyAdjustFilter",
           "BaseTexEditor", "TexEditor", "TexCreator",
           "ModType",
           "IfPredLogicGenerator", "SympyIfPredGenerator", "IfPredParser", "SympyParser",
           "IniDownloadModel", "IniFixResourceModel", "IniResourceModel", "IniSrcResourceModel", "IniTexModel",
           "IniGroupedResBuilder", "IniResource", "IniFixResource", "IniGroupedResource", "RemapIniResourceMixin", "RemapIniResource", "RemapIniFixResource", "RemapIniGroupedResource", "RemapIniDownload", "RemapBlendResource", "RemapTexAddResource", "RemapFileAddResource", "RemapBufRestrideResource", "RemapTexEditResource",
           "Colour", "ColourRange",
           "FileStats", "CachedFileStats", "RemapStats",
           "IniParseDownloadData", "DownloadData", "IniGraphGroup", "Model", "VGRemap",
           "Cache", "LruCache",
           "ConcurrentManager", "ProcessManager", "ThreadManager",
           "DeferredEnum", "StrEnum",
           "FileDownload", "FilePath", "FileService",
           "Node", "ParseNode",
           "BaseSLR1Parser", "ParseTree",
           "AhoCorasickDFA", "AhoCorasickBuilder", "AhoCorasickSingleton", "BaseAhoCorasickDFA", "PyWrapAhoCorasickDFA", "Trie",
           "Algo", "BufTools", "Builder", "DFA", "FlyweightBuilder", "DictTools", "GraphTools", "Heading", "HeapNode", "HashTools", "ListTools", "PackageManager", "PackageData", "TextTools",
           "RemapService", "CppRemapServiceCLI", "RemapServiceCLI",
           "remapMain"]

# ----- Added 2026-09-12: the component split (VGComponentSplit / VGSplitGroupResource / BufReplace) -----
# Guarded rather than imported outright, so a `core` build older than that day (the Windows .pyd until
# it is rebuilt) still imports the package; remove the guard once every build carries them.
try:
    from .core import VGComponentSpec, VGComponentSplitStats, VGComponentBuffers, VGComponentSplit, VGSplitGroupResource, BufReplace, BufRestrideReplace, VGPushAway, InnerLayerOutline
    __all__ += ["VGComponentSpec", "VGComponentSplitStats", "VGComponentBuffers", "VGComponentSplit", "VGSplitGroupResource", "BufReplace", "BufRestrideReplace", "VGPushAway", "InnerLayerOutline"]
except ImportError:
    pass

# ----- Added 2026-09-14: the component MERGE, the split's inverse (a mod built for a skin of SEVERAL
# components, onto a target of one). Guarded for the same reason as the block above.
try:
    from .core import (VGMergeComponentSpec, VGComponentMergeStats, VGMergeComponent, VGComponentMerge,
                       VGMergeComponentFiles, VGMergeObject, VGMergeDraw, VGMergeGroupResource)
    __all__ += ["VGMergeComponentSpec", "VGComponentMergeStats", "VGMergeComponent", "VGComponentMerge",
                "VGMergeComponentFiles", "VGMergeObject", "VGMergeDraw", "VGMergeGroupResource"]
except ImportError:
    pass

# the textures one member of a collected group guides the edit of (a light map's bands gated by the diffuse beside it)
from .core import TexGuideGroupResource
__all__ += ["TexGuideGroupResource"]
from .core import IbSplitConfig, IbSplitGroupResource
__all__ += ["IbSplitConfig", "IbSplitGroupResource"]
from .core import VGTransform, VGTransformConfig, VGTransformGroupResource
__all__ += ["VGTransform", "VGTransformConfig", "VGTransformGroupResource"]

# ----- Added 2026-09-16: ini graph edits promoted out of the multi-component fixers -- a register
# restriction, a per-branch addition and a whole-group removal. Linux-built only so far, so guarded
# for the same reason as the blocks above.
try:
    from .core import RegRestrict, RegBranchAdd, GraphGroupRemove
    __all__ += ["RegRestrict", "RegBranchAdd", "GraphGroupRemove"]
except ImportError:
    pass

# ----- Added 2026-09-20: the run-level texture cache. Guarded for the same reason as the blocks
# above, and this one has its own cautionary tale: WWMIBuilder was added to the TOP of this file
# unguarded, and a .pyd two days behind it did not import AT ALL -- the whole package was dead
# rather than merely missing a name. Windows-built only so far. Remove the guard once the Linux
# .so carries it too.
try:
    from .core import TexCache
    __all__ += ["TexCache"]
except ImportError:
    pass

# ----- Added 2026-09-28: GraphCreate, the graph group edit that ADDS a graph to a group -- the
# counterpart of GraphRemove. Guarded for the same reason as the blocks above: an unguarded name here
# does not merely go missing on a platform whose .pyd is older, it makes the whole package fail to
# import.
try:
    from .core import GraphCreate
    __all__ += ["GraphCreate"]
except ImportError:
    pass

# ----- Added 2026-10-27: GraphFilter (keep only the KVPs a predicate accepts, in place) and GraphCopy
# (the same selection on a copy, stored under another graph id). Guarded like the blocks above.
try:
    from .core import GraphFilter, GraphCopy
    __all__ += ["GraphFilter", "GraphCopy"]
except ImportError:
    pass

# ----- Added 2026-10-27: RegIfTemplateAdd (insert an IfTemplate's parts, if blocks included, at a position).
try:
    from .core import RegIfTemplateAdd
    __all__ += ["RegIfTemplateAdd"]
except ImportError:
    pass

# RegAnchorAdd (lines added before, after or in place of every line whose key is an anchor).
try:
    from .core import RegAnchorAdd
    __all__ += ["RegAnchorAdd"]
except ImportError:
    pass
