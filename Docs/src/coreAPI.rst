.. role:: raw-html(raw)
    :format: html

======================
C++ Core API Reference
======================

The C++ library behind the :doc:`Python API <api>`, ``AGRemapCore``. Everything on this page lives in the
``AGRemapCore`` namespace, and its headers are under ``include/AGRemapCore/`` (for example
``AGRemapCore::IniFile`` is declared in ``AGRemapCore/model/files/IniFile.h``).

Most users want the :doc:`Python API <api>`, which exposes the same classes; this page is for code that links
against the C++ library directly, or for reading what a Python class does underneath.

:raw-html:`<br />`

Where to start
**************

- **Fix (or undo the fix of) a whole folder of mods**: :cpp:class:`AGRemapCore::RemapService` (typed options) or
  :cpp:class:`AGRemapCore::RemapServiceCLI` (string options, as typed by a user), both under `Remap Service`_.
  Progress and errors are reported through a :cpp:class:`AGRemapCore::BaseLogger` (see `View`_).
- **Fix a single .ini file**: :cpp:class:`AGRemapCore::IniFile` -- ``parse()`` it, then ``fix()`` it.
- **The supported characters**: :cpp:class:`AGRemapCore::ModType` (one per character), identified by
  :cpp:enum:`AGRemapCore::ModTypeId`; :cpp:class:`AGRemapCore::GIBuilder` and
  :cpp:class:`AGRemapCore::WWMIBuilder` create them for Genshin Impact and Wuthering Waves.
- **How a character's mods are read and remapped**: a parser (:cpp:class:`AGRemapCore::BaseIniParser`, see
  `Ini Parsers`_), a fixer (:cpp:class:`AGRemapCore::BaseIniFixer`, see `Ini Fixers`_) and a remover
  (:cpp:class:`AGRemapCore::BaseIniRemover`, see `Ini Removers`_), chosen per mod type by the builders under
  `Ini Builders`_. A classic GI character's fixer is :cpp:class:`AGRemapCore::GIMIClassicFixer`'s one list over its data table and
  its parser :cpp:class:`AGRemapCore::GIMIClassicParser`'s; the others are made by one of the ``make...Fixer`` factories from a config struct, and :cpp:class:`AGRemapCore::StrategyOverrides`
  replaces a mod type's parser or fixer at runtime.
- **The edits a fixer is made of**: `Reg Edits`_ (the keys of one section), `Graph Edits`_ (one graph of
  sections linked by ``run =``) and `Graph Group Edits`_ (several graphs at once, and the files they reference).
- **Mod files**: `Buf Files`_ (``.buf`` vertex/index buffers) and `Textures`_ (``.dds`` files).

:raw-html:`<br />`
:raw-html:`<br />`

Model
*****

Classes that represent the actual mod-fixing domain -- the ``.ini`` "if template" structure and the
``.buf`` binary vertex file format, below. Contrast with `Tools`_ further down, which has no notion
of what a "mod" or a ``.ini``/``.buf`` file even is.

:raw-html:`<br />`

Assets
======

:raw-html:`<br />`

Hashes
------

.. cppattributetable:: AGRemapCore::Hashes

.. doxygenclass:: AGRemapCore::Hashes
    :members:
    :protected-members:

:raw-html:`<br />`

IndexCounts
-----------

.. cppattributetable:: AGRemapCore::IndexCounts

.. doxygenclass:: AGRemapCore::IndexCounts
    :members:
    :protected-members:

:raw-html:`<br />`

Indices
-------

.. cppattributetable:: AGRemapCore::Indices

.. doxygenclass:: AGRemapCore::Indices
    :members:
    :protected-members:

:raw-html:`<br />`

ModAssets
---------

.. cppattributetable:: AGRemapCore::ModAssets

.. doxygenclass:: AGRemapCore::ModAssets
    :members:
    :protected-members:

:raw-html:`<br />`

ModDictAssets
-------------

.. cppattributetable:: AGRemapCore::ModDictAssets

.. doxygenclass:: AGRemapCore::ModDictAssets
    :members:
    :protected-members:

:raw-html:`<br />`

ModMappedAssets
---------------

.. cppattributetable:: AGRemapCore::ModMappedAssets

.. doxygenclass:: AGRemapCore::ModMappedAssets
    :members:
    :protected-members:

:raw-html:`<br />`

ShapeKeyChecksums
-----------------

.. cppattributetable:: AGRemapCore::ShapeKeyChecksums

.. doxygenclass:: AGRemapCore::ShapeKeyChecksums
    :members:
    :protected-members:

:raw-html:`<br />`

BoneCentroids
-------------

.. cppattributetable:: AGRemapCore::BoneCentroids

.. doxygenclass:: AGRemapCore::BoneCentroids
    :members:
    :protected-members:

:raw-html:`<br />`

DrawPasses
----------

.. cppattributetable:: AGRemapCore::DrawPasses

.. doxygenclass:: AGRemapCore::DrawPasses
    :members:
    :protected-members:

:raw-html:`<br />`

GameShaders
-----------

.. cppattributetable:: AGRemapCore::GameShaders

.. doxygenclass:: AGRemapCore::GameShaders
    :members:
    :protected-members:

:raw-html:`<br />`

ShapeKeyDispatchSizes
---------------------

.. cppattributetable:: AGRemapCore::ShapeKeyDispatchSizes

.. doxygenclass:: AGRemapCore::ShapeKeyDispatchSizes
    :members:
    :protected-members:

:raw-html:`<br />`

ShapeKeyRemaps
--------------

.. cppattributetable:: AGRemapCore::ShapeKeyRemaps

.. doxygenclass:: AGRemapCore::ShapeKeyRemaps
    :members:
    :protected-members:

:raw-html:`<br />`

MaterialCodes
-------------

.. cppattributetable:: AGRemapCore::MaterialCodes

.. doxygenclass:: AGRemapCore::MaterialCodes
    :members:
    :protected-members:

:raw-html:`<br />`

MaterialColours
---------------

.. cppattributetable:: AGRemapCore::MaterialColours

.. doxygenclass:: AGRemapCore::MaterialColours
    :members:
    :protected-members:

:raw-html:`<br />`

TextureDescs
------------

.. cppattributetable:: AGRemapCore::TextureDescs

.. doxygenclass:: AGRemapCore::TextureDescs
    :members:
    :protected-members:

:raw-html:`<br />`

TextureThumbprints
------------------

.. cppattributetable:: AGRemapCore::TextureThumbprints

.. doxygenclass:: AGRemapCore::TextureThumbprints
    :members:
    :protected-members:

:raw-html:`<br />`

TextureKinds
------------

.. cppattributetable:: AGRemapCore::TextureKinds

.. doxygenclass:: AGRemapCore::TextureKinds
    :members:
    :protected-members:

:raw-html:`<br />`

TextureRegisters
----------------

.. cppattributetable:: AGRemapCore::TextureRegisters

.. doxygenclass:: AGRemapCore::TextureRegisters
    :members:
    :protected-members:

:raw-html:`<br />`

VertexCounts
------------

.. cppattributetable:: AGRemapCore::VertexCounts

.. doxygenclass:: AGRemapCore::VertexCounts
    :members:
    :protected-members:

:raw-html:`<br />`

VGCounts
--------

.. cppattributetable:: AGRemapCore::VGCounts

.. doxygenclass:: AGRemapCore::VGCounts
    :members:
    :protected-members:

:raw-html:`<br />`

VGOffsets
---------

.. cppattributetable:: AGRemapCore::VGOffsets

.. doxygenclass:: AGRemapCore::VGOffsets
    :members:
    :protected-members:

:raw-html:`<br />`

VGRemaps
--------

.. cppattributetable:: AGRemapCore::VGRemaps

.. doxygenclass:: AGRemapCore::VGRemaps
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Buf Files
=========

:raw-html:`<br />`

BadBufData
----------

.. cppattributetable:: AGRemapCore::BadBufData

.. doxygenclass:: AGRemapCore::BadBufData
    :members:
    :protected-members:

:raw-html:`<br />`

BaseBufEditor
-------------

.. cppattributetable:: AGRemapCore::BaseBufEditor

.. doxygenclass:: AGRemapCore::BaseBufEditor
    :members:
    :protected-members:

:raw-html:`<br />`

BinaryFile
----------

.. cppattributetable:: AGRemapCore::BinaryFile

.. doxygenclass:: AGRemapCore::BinaryFile
    :members:
    :protected-members:

:raw-html:`<br />`

BlendFile
---------

.. cppattributetable:: AGRemapCore::BlendFile

.. doxygenclass:: AGRemapCore::BlendFile
    :members:
    :protected-members:

:raw-html:`<br />`

BufBaseFloat
------------

.. cppattributetable:: AGRemapCore::BufBaseFloat

.. doxygenclass:: AGRemapCore::BufBaseFloat
    :members:
    :protected-members:

:raw-html:`<br />`

BufBaseInt
----------

.. cppattributetable:: AGRemapCore::BufBaseInt

.. doxygenclass:: AGRemapCore::BufBaseInt
    :members:
    :protected-members:

:raw-html:`<br />`

BufDataType
-----------

.. cppattributetable:: AGRemapCore::BufDataType

.. doxygenclass:: AGRemapCore::BufDataType
    :members:
    :protected-members:

:raw-html:`<br />`

BufEditor
---------

.. cppattributetable:: AGRemapCore::BufEditor

.. doxygenclass:: AGRemapCore::BufEditor
    :members:
    :protected-members:

:raw-html:`<br />`

BufElementType
--------------

.. cppattributetable:: AGRemapCore::BufElementType

.. doxygenclass:: AGRemapCore::BufElementType
    :members:
    :protected-members:

:raw-html:`<br />`

BufFile
-------

.. cppattributetable:: AGRemapCore::BufFile

.. doxygenclass:: AGRemapCore::BufFile
    :members:
    :protected-members:

:raw-html:`<br />`

BufFileNotRecognized
--------------------

.. cppattributetable:: AGRemapCore::BufFileNotRecognized

.. doxygenclass:: AGRemapCore::BufFileNotRecognized
    :members:
    :protected-members:

:raw-html:`<br />`

BufFloat
--------

.. cppattributetable:: AGRemapCore::BufFloat

.. doxygenclass:: AGRemapCore::BufFloat
    :members:
    :protected-members:

:raw-html:`<br />`

BufFloat16
----------

.. cppattributetable:: AGRemapCore::BufFloat16

.. doxygenclass:: AGRemapCore::BufFloat16
    :members:
    :protected-members:

:raw-html:`<br />`

BufSignedInt
------------

.. cppattributetable:: AGRemapCore::BufSignedInt

.. doxygenclass:: AGRemapCore::BufSignedInt
    :members:
    :protected-members:

:raw-html:`<br />`

BufType
-------

.. cppattributetable:: AGRemapCore::BufType

.. doxygenclass:: AGRemapCore::BufType
    :members:
    :protected-members:

:raw-html:`<br />`

BufUnorm
--------

.. cppattributetable:: AGRemapCore::BufUnorm

.. doxygenclass:: AGRemapCore::BufUnorm
    :members:
    :protected-members:

:raw-html:`<br />`

BufUnSignedInt
--------------

.. cppattributetable:: AGRemapCore::BufUnSignedInt

.. doxygenclass:: AGRemapCore::BufUnSignedInt
    :members:
    :protected-members:

:raw-html:`<br />`

DrawUVCoverage
--------------

.. cppattributetable:: AGRemapCore::DrawUVCoverage

.. doxygenclass:: AGRemapCore::DrawUVCoverage
    :members:
    :protected-members:

:raw-html:`<br />`

IbFile
------

.. cppattributetable:: AGRemapCore::IbFile

.. doxygenclass:: AGRemapCore::IbFile
    :members:
    :protected-members:

:raw-html:`<br />`

InnerLayerOutline
-----------------

.. cppattributetable:: AGRemapCore::InnerLayerOutline

.. doxygenstruct:: AGRemapCore::InnerLayerOutline
    :members:
    :protected-members:

:raw-html:`<br />`

PositionFile
------------

.. cppattributetable:: AGRemapCore::PositionFile

.. doxygenclass:: AGRemapCore::PositionFile
    :members:
    :protected-members:

:raw-html:`<br />`

TexcoordFile
------------

.. cppattributetable:: AGRemapCore::TexcoordFile

.. doxygenclass:: AGRemapCore::TexcoordFile
    :members:
    :protected-members:

:raw-html:`<br />`

VbFile
------

.. cppattributetable:: AGRemapCore::VbFile

.. doxygenclass:: AGRemapCore::VbFile
    :members:
    :protected-members:

:raw-html:`<br />`

VertexColourFile
----------------

.. cppattributetable:: AGRemapCore::VertexColourFile

.. doxygenclass:: AGRemapCore::VertexColourFile
    :members:
    :protected-members:

:raw-html:`<br />`

VGComponentBuffers
------------------

.. cppattributetable:: AGRemapCore::VGComponentBuffers

.. doxygenstruct:: AGRemapCore::VGComponentBuffers
    :members:
    :protected-members:

:raw-html:`<br />`

VGComponentMerge
----------------

.. cppattributetable:: AGRemapCore::VGComponentMerge

.. doxygenclass:: AGRemapCore::VGComponentMerge
    :members:
    :protected-members:

:raw-html:`<br />`

VGComponentMergeStats
---------------------

.. cppattributetable:: AGRemapCore::VGComponentMergeStats

.. doxygenstruct:: AGRemapCore::VGComponentMergeStats
    :members:
    :protected-members:

:raw-html:`<br />`

VGComponentSpec
---------------

.. cppattributetable:: AGRemapCore::VGComponentSpec

.. doxygenstruct:: AGRemapCore::VGComponentSpec
    :members:
    :protected-members:

:raw-html:`<br />`

VGComponentSplit
----------------

.. cppattributetable:: AGRemapCore::VGComponentSplit

.. doxygenclass:: AGRemapCore::VGComponentSplit
    :members:
    :protected-members:

:raw-html:`<br />`

VGComponentSplitStats
---------------------

.. cppattributetable:: AGRemapCore::VGComponentSplitStats

.. doxygenstruct:: AGRemapCore::VGComponentSplitStats
    :members:
    :protected-members:

:raw-html:`<br />`

VGMergeComponentSpec
--------------------

.. cppattributetable:: AGRemapCore::VGMergeComponentSpec

.. doxygenstruct:: AGRemapCore::VGMergeComponentSpec
    :members:
    :protected-members:

:raw-html:`<br />`

VGRemap
-------

.. cppattributetable:: AGRemapCore::VGRemap

.. doxygenclass:: AGRemapCore::VGRemap
    :members:
    :protected-members:

:raw-html:`<br />`

WWMIBlend
---------

.. cppattributetable:: AGRemapCore::WWMIBlend

.. doxygenclass:: AGRemapCore::WWMIBlend
    :members:
    :protected-members:

:raw-html:`<br />`

WWMIShapeKeys
-------------

.. cppattributetable:: AGRemapCore::WWMIShapeKeys

.. doxygenclass:: AGRemapCore::WWMIShapeKeys
    :members:
    :protected-members:

:raw-html:`<br />`

SkeletonNumberingProbe
----------------------

.. cppattributetable:: AGRemapCore::SkeletonNumberingProbe

.. doxygenclass:: AGRemapCore::SkeletonNumberingProbe
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Constants
=========

:raw-html:`<br />`

DownloadMode
------------

.. doxygenenum:: AGRemapCore::DownloadMode

:raw-html:`<br />`

DownloadModeTools
-----------------

.. cppattributetable:: AGRemapCore::DownloadModeTools

.. doxygenclass:: AGRemapCore::DownloadModeTools
    :members:
    :protected-members:

:raw-html:`<br />`

FileExt
-------

.. cppattributetable:: AGRemapCore::FileExt

.. doxygenclass:: AGRemapCore::FileExt
    :members:
    :protected-members:

:raw-html:`<br />`

FilePrefixes
------------

.. cppattributetable:: AGRemapCore::FilePrefixes

.. doxygenclass:: AGRemapCore::FilePrefixes
    :members:
    :protected-members:

:raw-html:`<br />`

FileSuffixes
------------

.. cppattributetable:: AGRemapCore::FileSuffixes

.. doxygenclass:: AGRemapCore::FileSuffixes
    :members:
    :protected-members:

:raw-html:`<br />`

FileTypes
---------

.. cppattributetable:: AGRemapCore::FileTypes

.. doxygenclass:: AGRemapCore::FileTypes
    :members:
    :protected-members:

:raw-html:`<br />`

GameType
--------

.. cppattributetable:: AGRemapCore::GameType

.. doxygenclass:: AGRemapCore::GameType
    :members:
    :protected-members:

:raw-html:`<br />`

GameTypeId
----------

.. doxygenenum:: AGRemapCore::GameTypeId

:raw-html:`<br />`

GameTypeIdTools
---------------

.. cppattributetable:: AGRemapCore::GameTypeIdTools

.. doxygenclass:: AGRemapCore::GameTypeIdTools
    :members:
    :protected-members:

:raw-html:`<br />`

GIBuilder
---------

.. cppattributetable:: AGRemapCore::GIBuilder

.. doxygenclass:: AGRemapCore::GIBuilder
    :members:
    :protected-members:

:raw-html:`<br />`

GlobalIniClassifiers
--------------------

.. cppattributetable:: AGRemapCore::GlobalIniClassifiers

.. doxygenclass:: AGRemapCore::GlobalIniClassifiers
    :members:
    :protected-members:

:raw-html:`<br />`

GlobalIniRemoveBuilders
-----------------------

.. cppattributetable:: AGRemapCore::GlobalIniRemoveBuilders

.. doxygenclass:: AGRemapCore::GlobalIniRemoveBuilders
    :members:
    :protected-members:

:raw-html:`<br />`

GlobalModTypes
--------------

.. cppattributetable:: AGRemapCore::GlobalModTypes

.. doxygenclass:: AGRemapCore::GlobalModTypes
    :members:
    :protected-members:

:raw-html:`<br />`

IfPredPartTypeTools
-------------------

.. cppattributetable:: AGRemapCore::IfPredPartTypeTools

.. doxygenclass:: AGRemapCore::IfPredPartTypeTools
    :members:
    :protected-members:

:raw-html:`<br />`

IniBoilerPlate
--------------

.. cppattributetable:: AGRemapCore::IniBoilerPlate

.. doxygenclass:: AGRemapCore::IniBoilerPlate
    :members:
    :protected-members:

:raw-html:`<br />`

IniGraphModObjKeywords
----------------------

.. cppattributetable:: AGRemapCore::IniGraphModObjKeywords

.. doxygenclass:: AGRemapCore::IniGraphModObjKeywords
    :members:
    :protected-members:

:raw-html:`<br />`

IniGraphReplaceMode
-------------------

.. doxygenenum:: AGRemapCore::IniGraphReplaceMode

:raw-html:`<br />`

LineUse
-------

.. doxygenenum:: AGRemapCore::LineUse

:raw-html:`<br />`

ModTypeId
---------

.. doxygenenum:: AGRemapCore::ModTypeId

:raw-html:`<br />`

ModTypeIdTools
--------------

.. cppattributetable:: AGRemapCore::ModTypeIdTools

.. doxygenclass:: AGRemapCore::ModTypeIdTools
    :members:
    :protected-members:

:raw-html:`<br />`

RegDelimitedAddMode
-------------------

.. doxygenenum:: AGRemapCore::RegDelimitedAddMode

:raw-html:`<br />`

RegFillMissingMode
------------------

.. doxygenenum:: AGRemapCore::RegFillMissingMode

:raw-html:`<br />`

StrategyOverrides
-----------------

.. cppattributetable:: AGRemapCore::StrategyOverrides

.. doxygenclass:: AGRemapCore::StrategyOverrides
    :members:
    :protected-members:

:raw-html:`<br />`

WWMIBuilder
-----------

.. cppattributetable:: AGRemapCore::WWMIBuilder

.. doxygenclass:: AGRemapCore::WWMIBuilder
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Data
====

:raw-html:`<br />`

IniFixBuilderData
-----------------

.. cppattributetable:: AGRemapCore::IniFixBuilderData

.. doxygenclass:: AGRemapCore::IniFixBuilderData
    :members:
    :protected-members:

:raw-html:`<br />`

IniParseBuilderData
-------------------

.. cppattributetable:: AGRemapCore::IniParseBuilderData

.. doxygenclass:: AGRemapCore::IniParseBuilderData
    :members:
    :protected-members:

:raw-html:`<br />`

IniRemoveBuilderData
--------------------

.. cppattributetable:: AGRemapCore::IniRemoveBuilderData

.. doxygenclass:: AGRemapCore::IniRemoveBuilderData
    :members:
    :protected-members:

:raw-html:`<br />`

ModDataAssets
-------------

.. cppattributetable:: AGRemapCore::ModDataAssets

.. doxygenclass:: AGRemapCore::ModDataAssets
    :members:
    :protected-members:

:raw-html:`<br />`

RabbitFX
--------

.. cppattributetable:: AGRemapCore::RabbitFX

.. doxygenclass:: AGRemapCore::RabbitFX
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Graph Edits
===========

:raw-html:`<br />`

BaseIniGraphEdit
----------------

.. cppattributetable:: AGRemapCore::BaseIniGraphEdit

.. doxygenclass:: AGRemapCore::BaseIniGraphEdit
    :members:
    :protected-members:

:raw-html:`<br />`

GraphRename
-----------

.. cppattributetable:: AGRemapCore::GraphRename

.. doxygenclass:: AGRemapCore::GraphRename
    :members:
    :protected-members:

:raw-html:`<br />`

GraphVarRename
--------------

.. cppattributetable:: AGRemapCore::GraphVarRename

.. doxygenclass:: AGRemapCore::GraphVarRename
    :members:
    :protected-members:

:raw-html:`<br />`

RegBottomAdd
------------

.. cppattributetable:: AGRemapCore::RegBottomAdd

.. doxygenclass:: AGRemapCore::RegBottomAdd
    :members:
    :protected-members:

:raw-html:`<br />`

RegBranchAdd
------------

.. cppattributetable:: AGRemapCore::RegBranchAdd

.. doxygenclass:: AGRemapCore::RegBranchAdd
    :members:
    :protected-members:

:raw-html:`<br />`

RegDelimitedAdd
---------------

.. cppattributetable:: AGRemapCore::RegDelimitedAdd

.. doxygenclass:: AGRemapCore::RegDelimitedAdd
    :members:
    :protected-members:

:raw-html:`<br />`

RegFillMissing
--------------

.. cppattributetable:: AGRemapCore::RegFillMissing

.. doxygenclass:: AGRemapCore::RegFillMissing
    :members:
    :protected-members:

:raw-html:`<br />`

RegIfTemplateAdd
----------------

.. cppattributetable:: AGRemapCore::RegIfTemplateAdd

.. doxygenclass:: AGRemapCore::RegIfTemplateAdd
    :members:
    :protected-members:

:raw-html:`<br />`

RegSurroundedAdd
----------------

.. cppattributetable:: AGRemapCore::RegSurroundedAdd

.. doxygenclass:: AGRemapCore::RegSurroundedAdd
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Graph Group Edits
=================

:raw-html:`<br />`

BaseIniGraphGroupEdit
---------------------

.. cppattributetable:: AGRemapCore::BaseIniGraphGroupEdit

.. doxygenclass:: AGRemapCore::BaseIniGraphGroupEdit
    :members:
    :protected-members:

:raw-html:`<br />`

BaseResEdit
-----------

.. cppattributetable:: AGRemapCore::BaseResEdit

.. doxygenclass:: AGRemapCore::BaseResEdit
    :members:
    :protected-members:

:raw-html:`<br />`

BufReplace
----------

.. cppattributetable:: AGRemapCore::BufReplace

.. doxygenclass:: AGRemapCore::BufReplace
    :members:
    :protected-members:

:raw-html:`<br />`

FileAddCreate
-------------

.. cppattributetable:: AGRemapCore::FileAddCreate

.. doxygenclass:: AGRemapCore::FileAddCreate
    :members:
    :protected-members:

:raw-html:`<br />`

FileDownloadCreate
------------------

.. cppattributetable:: AGRemapCore::FileDownloadCreate

.. doxygenclass:: AGRemapCore::FileDownloadCreate
    :members:
    :protected-members:

:raw-html:`<br />`

FileRefAdd
----------

.. cppattributetable:: AGRemapCore::FileRefAdd

.. doxygenclass:: AGRemapCore::FileRefAdd
    :members:
    :protected-members:

:raw-html:`<br />`

GraphCollect
------------

.. cppattributetable:: AGRemapCore::GraphCollect

.. doxygenclass:: AGRemapCore::GraphCollect
    :members:
    :protected-members:

:raw-html:`<br />`

GraphEditVariables
------------------

.. cppattributetable:: AGRemapCore::GraphEditVariables

.. doxygenclass:: AGRemapCore::GraphEditVariables
    :members:
    :protected-members:

:raw-html:`<br />`

GraphVarApply
-------------

.. cppattributetable:: AGRemapCore::GraphVarApply

.. doxygenclass:: AGRemapCore::GraphVarApply
    :members:
    :protected-members:

:raw-html:`<br />`

GraphVarFilter
--------------

.. cppattributetable:: AGRemapCore::GraphVarFilter

.. doxygenclass:: AGRemapCore::GraphVarFilter
    :members:
    :protected-members:

:raw-html:`<br />`

GraphVarTake
---------------

.. cppattributetable:: AGRemapCore::GraphVarTake

.. doxygenclass:: AGRemapCore::GraphVarTake
    :members:
    :protected-members:

:raw-html:`<br />`

ShaderFilterTags
----------------

.. cppattributetable:: AGRemapCore::ShaderFilterTags

.. doxygenclass:: AGRemapCore::ShaderFilterTags
    :members:
    :protected-members:

:raw-html:`<br />`

CustomShaderBackups
-------------------

.. cppattributetable:: AGRemapCore::CustomShaderBackups

.. doxygenclass:: AGRemapCore::CustomShaderBackups
    :members:
    :protected-members:

:raw-html:`<br />`

GraphCollectRow
---------------

.. cppattributetable:: AGRemapCore::GraphCollectRow

.. doxygenstruct:: AGRemapCore::GraphCollectRow
    :members:
    :protected-members:

:raw-html:`<br />`

GraphCreate
-----------

.. cppattributetable:: AGRemapCore::GraphCreate

.. doxygenclass:: AGRemapCore::GraphCreate
    :members:
    :protected-members:

:raw-html:`<br />`

GraphGroupEdit
--------------

.. cppattributetable:: AGRemapCore::GraphGroupEdit

.. doxygenclass:: AGRemapCore::GraphGroupEdit
    :members:
    :protected-members:

:raw-html:`<br />`

GraphGroupRemap
---------------

.. cppattributetable:: AGRemapCore::GraphGroupRemap

.. doxygenclass:: AGRemapCore::GraphGroupRemap
    :members:
    :protected-members:

:raw-html:`<br />`

GraphGroupRemove
----------------

.. cppattributetable:: AGRemapCore::GraphGroupRemove

.. doxygenclass:: AGRemapCore::GraphGroupRemove
    :members:
    :protected-members:

:raw-html:`<br />`

GraphInherit
------------

.. cppattributetable:: AGRemapCore::GraphInherit

.. doxygenclass:: AGRemapCore::GraphInherit
    :members:
    :protected-members:

:raw-html:`<br />`

GraphRemove
-----------

.. cppattributetable:: AGRemapCore::GraphRemove

.. doxygenclass:: AGRemapCore::GraphRemove
    :members:
    :protected-members:

:raw-html:`<br />`

IIniGraphGroups
---------------

.. cppattributetable:: AGRemapCore::IIniGraphGroups

.. doxygenclass:: AGRemapCore::IIniGraphGroups
    :members:
    :protected-members:

:raw-html:`<br />`

IniFileResEditContext
---------------------

.. cppattributetable:: AGRemapCore::IniFileResEditContext

.. doxygenclass:: AGRemapCore::IniFileResEditContext
    :members:
    :protected-members:

:raw-html:`<br />`

IniGraphGroupsVec
-----------------

.. cppattributetable:: AGRemapCore::IniGraphGroupsVec

.. doxygenclass:: AGRemapCore::IniGraphGroupsVec
    :members:
    :protected-members:

:raw-html:`<br />`

IniResEditContext
-----------------

.. cppattributetable:: AGRemapCore::IniResEditContext

.. doxygenclass:: AGRemapCore::IniResEditContext
    :members:
    :protected-members:

:raw-html:`<br />`

IterGraphGroupEdit
------------------

.. cppattributetable:: AGRemapCore::IterGraphGroupEdit

.. doxygenclass:: AGRemapCore::IterGraphGroupEdit
    :members:
    :protected-members:

:raw-html:`<br />`

RemapBlendReplace
-----------------

.. cppattributetable:: AGRemapCore::RemapBlendReplace

.. doxygenclass:: AGRemapCore::RemapBlendReplace
    :members:
    :protected-members:

:raw-html:`<br />`

ResCreate
---------

.. cppattributetable:: AGRemapCore::ResCreate

.. doxygenclass:: AGRemapCore::ResCreate
    :members:
    :protected-members:

:raw-html:`<br />`

ResGroupCollect
---------------

.. cppattributetable:: AGRemapCore::ResGroupCollect

.. doxygenclass:: AGRemapCore::ResGroupCollect
    :members:
    :protected-members:

:raw-html:`<br />`

ResIdentity
-----------

.. cppattributetable:: AGRemapCore::ResIdentity

.. doxygenclass:: AGRemapCore::ResIdentity
    :members:
    :protected-members:

:raw-html:`<br />`

ResRegCollect
-------------

.. cppattributetable:: AGRemapCore::ResRegCollect

.. doxygenclass:: AGRemapCore::ResRegCollect
    :members:
    :protected-members:

:raw-html:`<br />`

ResReplace
----------

.. cppattributetable:: AGRemapCore::ResReplace

.. doxygenclass:: AGRemapCore::ResReplace
    :members:
    :protected-members:

:raw-html:`<br />`

TexCreate
---------

.. cppattributetable:: AGRemapCore::TexCreate

.. doxygenclass:: AGRemapCore::TexCreate
    :members:
    :protected-members:

:raw-html:`<br />`

TexGuideGroupResBuilder
-----------------------

.. cppattributetable:: AGRemapCore::TexGuideGroupResBuilder

.. doxygenclass:: AGRemapCore::TexGuideGroupResBuilder
    :members:
    :protected-members:

:raw-html:`<br />`

IbSplitGroupResBuilder
----------------------

.. cppattributetable:: AGRemapCore::IbSplitGroupResBuilder

.. doxygenclass:: AGRemapCore::IbSplitGroupResBuilder
    :members:
    :protected-members:

:raw-html:`<br />`

VGTransformGroupResBuilder
--------------------------

.. cppattributetable:: AGRemapCore::VGTransformGroupResBuilder

.. doxygenclass:: AGRemapCore::VGTransformGroupResBuilder
    :members:
    :protected-members:

:raw-html:`<br />`

TexReplace
----------

.. cppattributetable:: AGRemapCore::TexReplace

.. doxygenclass:: AGRemapCore::TexReplace
    :members:
    :protected-members:

:raw-html:`<br />`

VGMergeGroupResBuilder
----------------------

.. cppattributetable:: AGRemapCore::VGMergeGroupResBuilder

.. doxygenclass:: AGRemapCore::VGMergeGroupResBuilder
    :members:
    :protected-members:

:raw-html:`<br />`

VGRemapBlendReplace
-------------------

.. cppattributetable:: AGRemapCore::VGRemapBlendReplace

.. doxygenclass:: AGRemapCore::VGRemapBlendReplace
    :members:
    :protected-members:

:raw-html:`<br />`

VGSplitGroupResBuilder
----------------------

.. cppattributetable:: AGRemapCore::VGSplitGroupResBuilder

.. doxygenclass:: AGRemapCore::VGSplitGroupResBuilder
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

If Templates
============

:raw-html:`<br />`

CallGraph
---------

.. cppattributetable:: AGRemapCore::CallGraph

.. doxygenclass:: AGRemapCore::CallGraph
    :members:
    :protected-members:

:raw-html:`<br />`

IfContentPart
-------------

.. cppattributetable:: AGRemapCore::IfContentPart

.. doxygenclass:: AGRemapCore::IfContentPart
    :members:
    :protected-members:

:raw-html:`<br />`

IfContentPartColourChange
--------------------------

.. cppattributetable:: AGRemapCore::IfContentPartColourChange

.. doxygenclass:: AGRemapCore::IfContentPartColourChange
    :members:
    :protected-members:

:raw-html:`<br />`

IfContentPartColouring
-----------------------

.. cppattributetable:: AGRemapCore::IfContentPartColouring

.. doxygenclass:: AGRemapCore::IfContentPartColouring
    :members:
    :protected-members:

:raw-html:`<br />`

IfPredPart
----------

.. cppattributetable:: AGRemapCore::IfPredPart

.. doxygenclass:: AGRemapCore::IfPredPart
    :members:
    :protected-members:

:raw-html:`<br />`

IfTemplate
----------

.. cppattributetable:: AGRemapCore::IfTemplate

.. doxygenclass:: AGRemapCore::IfTemplate
    :members:
    :protected-members:

:raw-html:`<br />`

IfTemplateNode
--------------

.. cppattributetable:: AGRemapCore::IfTemplateNode

.. doxygenclass:: AGRemapCore::IfTemplateNode
    :members:
    :protected-members:

:raw-html:`<br />`

IfTemplateNonEmptyNodeTree
--------------------------

.. cppattributetable:: AGRemapCore::IfTemplateNonEmptyNodeTree

.. doxygenclass:: AGRemapCore::IfTemplateNonEmptyNodeTree
    :members:
    :protected-members:

:raw-html:`<br />`

IfTemplateNormTree
------------------

.. cppattributetable:: AGRemapCore::IfTemplateNormTree

.. doxygenclass:: AGRemapCore::IfTemplateNormTree
    :members:
    :protected-members:

:raw-html:`<br />`

IfTemplatePart
--------------

.. cppattributetable:: AGRemapCore::IfTemplatePart

.. doxygenclass:: AGRemapCore::IfTemplatePart
    :members:
    :protected-members:

:raw-html:`<br />`

IfTemplateTree
--------------

.. cppattributetable:: AGRemapCore::IfTemplateTree

.. doxygenclass:: AGRemapCore::IfTemplateTree
    :members:
    :protected-members:

:raw-html:`<br />`

ListValue
---------

.. cppattributetable:: AGRemapCore::ListValue

.. doxygenclass:: AGRemapCore::ListValue
    :members:
    :protected-members:

:raw-html:`<br />`

SectionText
-----------

.. cppattributetable:: AGRemapCore::SectionText

.. doxygenclass:: AGRemapCore::SectionText
    :members:
    :protected-members:

:raw-html:`<br />`

IniGraphGroup
-------------

.. cppattributetable:: AGRemapCore::IniGraphGroup

.. doxygenclass:: AGRemapCore::IniGraphGroup
    :members:
    :protected-members:

:raw-html:`<br />`

IniSectionGraph
---------------

.. cppattributetable:: AGRemapCore::IniSectionGraph

.. doxygenclass:: AGRemapCore::IniSectionGraph
    :members:
    :protected-members:

:raw-html:`<br />`

SectionIterData
----------------

.. cppattributetable:: AGRemapCore::SectionIterData

.. doxygenclass:: AGRemapCore::SectionIterData
    :members:
    :protected-members:

:raw-html:`<br />`

SectionIterQueryData
----------------------

.. cppattributetable:: AGRemapCore::SectionIterQueryData

.. doxygenclass:: AGRemapCore::SectionIterQueryData
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Ini Builders
============

:raw-html:`<br />`

IniFixBuilder
-------------

.. cppattributetable:: AGRemapCore::IniFixBuilder

.. doxygenclass:: AGRemapCore::IniFixBuilder
    :members:
    :protected-members:

:raw-html:`<br />`

IniParseBuilder
---------------

.. cppattributetable:: AGRemapCore::IniParseBuilder

.. doxygenclass:: AGRemapCore::IniParseBuilder
    :members:
    :protected-members:

:raw-html:`<br />`

IniRemoveBuilder
----------------

.. cppattributetable:: AGRemapCore::IniRemoveBuilder

.. doxygenclass:: AGRemapCore::IniRemoveBuilder
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Ini Classifiers
===============

:raw-html:`<br />`

BaseIniClassifier
-----------------

.. cppattributetable:: AGRemapCore::BaseIniClassifier

.. doxygenclass:: AGRemapCore::BaseIniClassifier
    :members:
    :protected-members:

:raw-html:`<br />`

IniClassifier
-------------

.. cppattributetable:: AGRemapCore::IniClassifier

.. doxygenclass:: AGRemapCore::IniClassifier
    :members:
    :protected-members:

:raw-html:`<br />`

IniClassifyStats
----------------

.. cppattributetable:: AGRemapCore::IniClassifyStats

.. doxygenclass:: AGRemapCore::IniClassifyStats
    :members:
    :protected-members:

:raw-html:`<br />`

ModType
-------

.. cppattributetable:: AGRemapCore::ModType

.. doxygenclass:: AGRemapCore::ModType
    :members:
    :protected-members:

:raw-html:`<br />`

ModTypeIdData
-------------

.. cppattributetable:: AGRemapCore::ModTypeIdData

.. doxygenclass:: AGRemapCore::ModTypeIdData
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Ini Files
=========

:raw-html:`<br />`

GIMIApiNormalizer
-----------------

.. cppattributetable:: AGRemapCore::GIMIApiNormalizer

.. doxygenclass:: AGRemapCore::GIMIApiNormalizer
    :members:
    :protected-members:

:raw-html:`<br />`

IniFile
-------

.. cppattributetable:: AGRemapCore::IniFile

.. doxygenclass:: AGRemapCore::IniFile
    :members:
    :protected-members:

:raw-html:`<br />`

IniNamingTools
--------------

.. cppattributetable:: AGRemapCore::IniNamingTools

.. doxygenclass:: AGRemapCore::IniNamingTools
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Ini Fixers
==========

:raw-html:`<br />`

BaseIniFixer
------------

.. cppattributetable:: AGRemapCore::BaseIniFixer

.. doxygenclass:: AGRemapCore::BaseIniFixer
    :members:
    :protected-members:

:raw-html:`<br />`

GIMIClassicFixer
----------------

.. cppattributetable:: AGRemapCore::GIMIClassicFixer

.. doxygenclass:: AGRemapCore::GIMIClassicFixer
    :members:
    :protected-members:

:raw-html:`<br />`

GIMISteps
---------

.. cppattributetable:: AGRemapCore::GIMISteps

.. doxygenclass:: AGRemapCore::GIMISteps
    :members:
    :protected-members:

:raw-html:`<br />`

GIMIFixer
---------

.. cppattributetable:: AGRemapCore::GIMIFixer

.. doxygenclass:: AGRemapCore::GIMIFixer
    :members:
    :protected-members:

:raw-html:`<br />`

GIMIObjPartFilter
-----------------

.. cppattributetable:: AGRemapCore::GIMIObjPartFilter

.. doxygenclass:: AGRemapCore::GIMIObjPartFilter
    :members:
    :protected-members:

:raw-html:`<br />`

WWMIFixer
---------

.. cppattributetable:: AGRemapCore::WWMIFixer

.. doxygenclass:: AGRemapCore::WWMIFixer
    :members:
    :protected-members:

:raw-html:`<br />`

WWMIList
--------

.. cppattributetable:: AGRemapCore::WWMIList

.. doxygenclass:: AGRemapCore::WWMIList
    :members:
    :protected-members:

:raw-html:`<br />`

SanhuaList
----------

.. cppattributetable:: AGRemapCore::SanhuaList

.. doxygenclass:: AGRemapCore::SanhuaList
    :members:
    :protected-members:

:raw-html:`<br />`

SanhuaExorcistList
------------------

.. cppattributetable:: AGRemapCore::SanhuaExorcistList

.. doxygenclass:: AGRemapCore::SanhuaExorcistList
    :members:
    :protected-members:

:raw-html:`<br />`

ChisaList
---------

.. cppattributetable:: AGRemapCore::ChisaList

.. doxygenclass:: AGRemapCore::ChisaList
    :members:
    :protected-members:

:raw-html:`<br />`

ChisaParfaitList
----------------

.. cppattributetable:: AGRemapCore::ChisaParfaitList

.. doxygenclass:: AGRemapCore::ChisaParfaitList
    :members:
    :protected-members:

:raw-html:`<br />`

LynaeList
---------

.. cppattributetable:: AGRemapCore::LynaeList

.. doxygenclass:: AGRemapCore::LynaeList
    :members:
    :protected-members:

:raw-html:`<br />`

LynaePeppermintList
-------------------

.. cppattributetable:: AGRemapCore::LynaePeppermintList

.. doxygenclass:: AGRemapCore::LynaePeppermintList
    :members:
    :protected-members:

:raw-html:`<br />`

ChangliList
-----------

.. cppattributetable:: AGRemapCore::ChangliList

.. doxygenclass:: AGRemapCore::ChangliList
    :members:
    :protected-members:

:raw-html:`<br />`

ChangliNymphList
----------------

.. cppattributetable:: AGRemapCore::ChangliNymphList

.. doxygenclass:: AGRemapCore::ChangliNymphList
    :members:
    :protected-members:

:raw-html:`<br />`

ZZMIList
--------

.. cppattributetable:: AGRemapCore::ZZMIList

.. doxygenclass:: AGRemapCore::ZZMIList
    :members:
    :protected-members:

:raw-html:`<br />`

MiyabiList
----------

.. cppattributetable:: AGRemapCore::MiyabiList

.. doxygenclass:: AGRemapCore::MiyabiList
    :members:
    :protected-members:

:raw-html:`<br />`

ChangliSteps
------------

.. cppattributetable:: AGRemapCore::ChangliSteps

.. doxygenclass:: AGRemapCore::ChangliSteps
    :members:
    :protected-members:

:raw-html:`<br />`

GameShaderCode
--------------

.. cppattributetable:: AGRemapCore::GameShaderCode

.. doxygenstruct:: AGRemapCore::GameShaderCode
    :members:

:raw-html:`<br />`

MigotoFixer
-----------

.. cppattributetable:: AGRemapCore::MigotoFixer

.. doxygenclass:: AGRemapCore::MigotoFixer
    :members:
    :protected-members:

:raw-html:`<br />`

IniFileFixContext
-----------------

.. cppattributetable:: AGRemapCore::IniFileFixContext

.. doxygenclass:: AGRemapCore::IniFileFixContext
    :members:
    :protected-members:

:raw-html:`<br />`

IniFixContext
-------------

.. cppattributetable:: AGRemapCore::IniFixContext

.. doxygenclass:: AGRemapCore::IniFixContext
    :members:
    :protected-members:

:raw-html:`<br />`

IniFixingContext
----------------

.. cppattributetable:: AGRemapCore::IniFixingContext

.. doxygenstruct:: AGRemapCore::IniFixingContext
    :members:
    :protected-members:

:raw-html:`<br />`


MultiModFixer
-------------

.. cppattributetable:: AGRemapCore::MultiModFixer

.. doxygenclass:: AGRemapCore::MultiModFixer
    :members:
    :protected-members:

:raw-html:`<br />`

RemapIniFixContext
------------------

.. cppattributetable:: AGRemapCore::RemapIniFixContext

.. doxygenclass:: AGRemapCore::RemapIniFixContext
    :members:
    :protected-members:

:raw-html:`<br />`

TemplateFixer
-------------

.. cppattributetable:: AGRemapCore::TemplateFixer

.. doxygenclass:: AGRemapCore::TemplateFixer
    :members:
    :protected-members:

:raw-html:`<br />`

WWMINames
---------

.. cppattributetable:: AGRemapCore::WWMINames

.. doxygenstruct:: AGRemapCore::WWMINames
    :members:
    :protected-members:

:raw-html:`<br />`

WWMISections
------------

.. cppattributetable:: AGRemapCore::WWMISections

.. doxygenclass:: AGRemapCore::WWMISections
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Ini Parsers
===========

:raw-html:`<br />`

BaseIniParser
-------------

.. cppattributetable:: AGRemapCore::BaseIniParser

.. doxygenclass:: AGRemapCore::BaseIniParser
    :members:
    :protected-members:

:raw-html:`<br />`

DownloadData
------------

.. cppattributetable:: AGRemapCore::DownloadData

.. doxygenclass:: AGRemapCore::DownloadData
    :members:
    :protected-members:

:raw-html:`<br />`

GIMIClassicParser
-----------------

.. cppattributetable:: AGRemapCore::GIMIClassicParser

.. doxygenclass:: AGRemapCore::GIMIClassicParser
    :members:
    :protected-members:

:raw-html:`<br />`

GIMIParser
----------

.. cppattributetable:: AGRemapCore::GIMIParser

.. doxygenclass:: AGRemapCore::GIMIParser
    :members:
    :protected-members:

:raw-html:`<br />`

GIMISectionClassifier
---------------------

.. cppattributetable:: AGRemapCore::GIMISectionClassifier

.. doxygenclass:: AGRemapCore::GIMISectionClassifier
    :members:
    :protected-members:

:raw-html:`<br />`

WWMIParser
----------

.. cppattributetable:: AGRemapCore::WWMIParser

.. doxygenclass:: AGRemapCore::WWMIParser
    :members:
    :protected-members:

:raw-html:`<br />`

WWMISectionClassifier
---------------------

.. cppattributetable:: AGRemapCore::WWMISectionClassifier

.. doxygenclass:: AGRemapCore::WWMISectionClassifier
    :members:
    :protected-members:

:raw-html:`<br />`

MigotoParser
------------

.. cppattributetable:: AGRemapCore::MigotoParser

.. doxygenclass:: AGRemapCore::MigotoParser
    :members:
    :protected-members:

:raw-html:`<br />`

IParseResult
------------

.. cppattributetable:: AGRemapCore::IParseResult

.. doxygenclass:: AGRemapCore::IParseResult
    :members:
    :protected-members:

:raw-html:`<br />`

IniFileParseContext
-------------------

.. cppattributetable:: AGRemapCore::IniFileParseContext

.. doxygenclass:: AGRemapCore::IniFileParseContext
    :members:
    :protected-members:

:raw-html:`<br />`

IniParseContext
---------------

.. cppattributetable:: AGRemapCore::IniParseContext

.. doxygenclass:: AGRemapCore::IniParseContext
    :members:
    :protected-members:

:raw-html:`<br />`

IniParseData
------------

.. cppattributetable:: AGRemapCore::IniParseData

.. doxygenclass:: AGRemapCore::IniParseData
    :members:
    :protected-members:

:raw-html:`<br />`

IniParseRows
------------

.. cppattributetable:: AGRemapCore::IniParseRows

.. doxygenstruct:: AGRemapCore::IniParseRows
    :members:
    :protected-members:

:raw-html:`<br />`

IniParseDownloadData
--------------------

.. cppattributetable:: AGRemapCore::IniParseDownloadData

.. doxygenclass:: AGRemapCore::IniParseDownloadData
    :members:
    :protected-members:

:raw-html:`<br />`

TemplateParser
--------------

.. cppattributetable:: AGRemapCore::TemplateParser

.. doxygenclass:: AGRemapCore::TemplateParser
    :members:
    :protected-members:

:raw-html:`<br />`

TextureRoles
------------

.. cppattributetable:: AGRemapCore::TextureRoles

.. doxygenclass:: AGRemapCore::TextureRoles
    :members:
    :protected-members:

:raw-html:`<br />`

WWMIParseObjs
-------------

.. cppattributetable:: AGRemapCore::WWMIParseObjs

.. doxygenstruct:: AGRemapCore::WWMIParseObjs
    :members:
    :protected-members:

:raw-html:`<br />`

:raw-html:`<br />`

Ini Removers
============

:raw-html:`<br />`

BaseIniRemover
--------------

.. cppattributetable:: AGRemapCore::BaseIniRemover

.. doxygenclass:: AGRemapCore::BaseIniRemover
    :members:
    :protected-members:

:raw-html:`<br />`

GlobalRemapIniRemover
---------------------

.. cppattributetable:: AGRemapCore::GlobalRemapIniRemover

.. doxygenclass:: AGRemapCore::GlobalRemapIniRemover
    :members:
    :protected-members:

:raw-html:`<br />`

IniFileRemoveContext
--------------------

.. cppattributetable:: AGRemapCore::IniFileRemoveContext

.. doxygenclass:: AGRemapCore::IniFileRemoveContext
    :members:
    :protected-members:

:raw-html:`<br />`

IniRemovalContext
-----------------

.. cppattributetable:: AGRemapCore::IniRemovalContext

.. doxygenstruct:: AGRemapCore::IniRemovalContext
    :members:
    :protected-members:

:raw-html:`<br />`

IniRemoveContext
----------------

.. cppattributetable:: AGRemapCore::IniRemoveContext

.. doxygenclass:: AGRemapCore::IniRemoveContext
    :members:
    :protected-members:

:raw-html:`<br />`

RemapIniRemover
---------------

.. cppattributetable:: AGRemapCore::RemapIniRemover

.. doxygenclass:: AGRemapCore::RemapIniRemover
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Ini Resources
=============

:raw-html:`<br />`

IniDownloadModel
----------------

.. cppattributetable:: AGRemapCore::IniDownloadModel

.. doxygenclass:: AGRemapCore::IniDownloadModel
    :members:
    :protected-members:

:raw-html:`<br />`

IniFixResource
--------------

.. cppattributetable:: AGRemapCore::IniFixResource

.. doxygenclass:: AGRemapCore::IniFixResource
    :members:
    :protected-members:

:raw-html:`<br />`

IniFixResourceModel
-------------------

.. cppattributetable:: AGRemapCore::IniFixResourceModel

.. doxygenclass:: AGRemapCore::IniFixResourceModel
    :members:
    :protected-members:

:raw-html:`<br />`

IniGroupedResource
------------------

.. cppattributetable:: AGRemapCore::IniGroupedResource

.. doxygenclass:: AGRemapCore::IniGroupedResource
    :members:
    :protected-members:

:raw-html:`<br />`

IniResource
-----------

.. cppattributetable:: AGRemapCore::IniResource

.. doxygenclass:: AGRemapCore::IniResource
    :members:
    :protected-members:

:raw-html:`<br />`

IniResourceModel
----------------

.. cppattributetable:: AGRemapCore::IniResourceModel

.. doxygenclass:: AGRemapCore::IniResourceModel
    :members:
    :protected-members:

:raw-html:`<br />`

IniSharedState
--------------

.. cppattributetable:: AGRemapCore::IniSharedState

.. doxygenclass:: AGRemapCore::IniSharedState
    :members:
    :protected-members:

:raw-html:`<br />`

IniSrcResourceModel
-------------------

.. cppattributetable:: AGRemapCore::IniSrcResourceModel

.. doxygenclass:: AGRemapCore::IniSrcResourceModel
    :members:
    :protected-members:

:raw-html:`<br />`

IniTexModel
-----------

.. cppattributetable:: AGRemapCore::IniTexModel

.. doxygenclass:: AGRemapCore::IniTexModel
    :members:
    :protected-members:

:raw-html:`<br />`

RemapBlendResource
------------------

.. cppattributetable:: AGRemapCore::RemapBlendResource

.. doxygenclass:: AGRemapCore::RemapBlendResource
    :members:
    :protected-members:

:raw-html:`<br />`

RemapIniDownload
----------------

.. cppattributetable:: AGRemapCore::RemapIniDownload

.. doxygenclass:: AGRemapCore::RemapIniDownload
    :members:
    :protected-members:

:raw-html:`<br />`

RemapIniFixResource
-------------------

.. cppattributetable:: AGRemapCore::RemapIniFixResource

.. doxygenclass:: AGRemapCore::RemapIniFixResource
    :members:
    :protected-members:

:raw-html:`<br />`

RemapIniGroupedResource
-----------------------

.. cppattributetable:: AGRemapCore::RemapIniGroupedResource

.. doxygenclass:: AGRemapCore::RemapIniGroupedResource
    :members:
    :protected-members:

:raw-html:`<br />`

RemapIniResource
----------------

.. cppattributetable:: AGRemapCore::RemapIniResource

.. doxygenclass:: AGRemapCore::RemapIniResource
    :members:
    :protected-members:

:raw-html:`<br />`

RemapIniResourceMixin
---------------------

.. cppattributetable:: AGRemapCore::RemapIniResourceMixin

.. doxygenclass:: AGRemapCore::RemapIniResourceMixin
    :members:
    :protected-members:

:raw-html:`<br />`

RemapTexAddResource
-------------------

.. cppattributetable:: AGRemapCore::RemapTexAddResource

.. doxygenclass:: AGRemapCore::RemapTexAddResource
    :members:
    :protected-members:

:raw-html:`<br />`

RemapFileAddResource
--------------------

.. cppattributetable:: AGRemapCore::RemapFileAddResource

.. doxygenclass:: AGRemapCore::RemapFileAddResource
    :members:
    :protected-members:

:raw-html:`<br />`

RemapTexEditResource
--------------------

.. cppattributetable:: AGRemapCore::RemapTexEditResource

.. doxygenclass:: AGRemapCore::RemapTexEditResource
    :members:
    :protected-members:

:raw-html:`<br />`

TexGuideGroupResource
---------------------

.. cppattributetable:: AGRemapCore::TexGuideGroupResource

.. doxygenclass:: AGRemapCore::TexGuideGroupResource
    :members:
    :protected-members:

:raw-html:`<br />`

IbSplitConfig
-------------

.. doxygenstruct:: AGRemapCore::IbSplitConfig
    :members:

:raw-html:`<br />`

IbSplitGroupResource
--------------------

.. cppattributetable:: AGRemapCore::IbSplitGroupResource

.. doxygenclass:: AGRemapCore::IbSplitGroupResource
    :members:
    :protected-members:

:raw-html:`<br />`

VGTransform
-----------

.. doxygenstruct:: AGRemapCore::VGTransform
    :members:

:raw-html:`<br />`

VGTransformConfig
-----------------

.. doxygenstruct:: AGRemapCore::VGTransformConfig
    :members:

:raw-html:`<br />`

VGTransformGroupResource
------------------------

.. cppattributetable:: AGRemapCore::VGTransformGroupResource

.. doxygenclass:: AGRemapCore::VGTransformGroupResource
    :members:
    :protected-members:

:raw-html:`<br />`

VGMergeGroupResource
--------------------

.. cppattributetable:: AGRemapCore::VGMergeGroupResource

.. doxygenclass:: AGRemapCore::VGMergeGroupResource
    :members:
    :protected-members:

:raw-html:`<br />`

VGSplitGroupMixin
-----------------

.. cppattributetable:: AGRemapCore::VGSplitGroupMixin

.. doxygenclass:: AGRemapCore::VGSplitGroupMixin
    :members:
    :protected-members:

:raw-html:`<br />`

VGSplitGroupResource
--------------------

.. cppattributetable:: AGRemapCore::VGSplitGroupResource

.. doxygenclass:: AGRemapCore::VGSplitGroupResource
    :members:
    :protected-members:

.. doxygenfunction:: AGRemapCore::fixVGSplitGroup

.. doxygenfunction:: AGRemapCore::vgSplitOf

:raw-html:`<br />`
:raw-html:`<br />`

Predicate Parsers
==================

:raw-html:`<br />`

IfPredParser
------------

.. cppattributetable:: AGRemapCore::IfPredParser

.. doxygenclass:: AGRemapCore::IfPredParser
    :members:
    :protected-members:

:raw-html:`<br />`

SympyParser
-----------

.. cppattributetable:: AGRemapCore::SympyParser

.. doxygenclass:: AGRemapCore::SympyParser
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Predicate Tokenizers
=====================

:raw-html:`<br />`

IfPredTokenizer
----------------

.. cppattributetable:: AGRemapCore::IfPredTokenizer

.. doxygenclass:: AGRemapCore::IfPredTokenizer
    :members:
    :protected-members:

:raw-html:`<br />`

SympyTokenizer
---------------

.. cppattributetable:: AGRemapCore::SympyTokenizer

.. doxygenclass:: AGRemapCore::SympyTokenizer
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Predicate Generators
=====================

:raw-html:`<br />`

IfPredZ3Generator
------------------

.. cppattributetable:: AGRemapCore::IfPredZ3Generator

.. doxygenclass:: AGRemapCore::IfPredZ3Generator
    :members:
    :protected-members:

:raw-html:`<br />`

Z3IfPredGenerator
------------------

.. cppattributetable:: AGRemapCore::Z3IfPredGenerator

.. doxygenclass:: AGRemapCore::Z3IfPredGenerator
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Reg Edits
=========

:raw-html:`<br />`

BaseIniGraphPartEdit
--------------------

.. cppattributetable:: AGRemapCore::BaseIniGraphPartEdit

.. doxygenclass:: AGRemapCore::BaseIniGraphPartEdit
    :members:
    :protected-members:

:raw-html:`<br />`

BaseIniPartEdit
---------------

.. cppattributetable:: AGRemapCore::BaseIniPartEdit

.. doxygenclass:: AGRemapCore::BaseIniPartEdit
    :members:
    :protected-members:

:raw-html:`<br />`

BaseRegEdit
-----------

.. cppattributetable:: AGRemapCore::BaseRegEdit

.. doxygenclass:: AGRemapCore::BaseRegEdit
    :members:
    :protected-members:

:raw-html:`<br />`

RegAdd
------

.. cppattributetable:: AGRemapCore::RegAdd

.. doxygenclass:: AGRemapCore::RegAdd
    :members:
    :protected-members:

:raw-html:`<br />`

RegNewVals
----------

.. cppattributetable:: AGRemapCore::RegNewVals

.. doxygenclass:: AGRemapCore::RegNewVals
    :members:
    :protected-members:

:raw-html:`<br />`

RegRemap
--------

.. cppattributetable:: AGRemapCore::RegRemap

.. doxygenclass:: AGRemapCore::RegRemap
    :members:
    :protected-members:

:raw-html:`<br />`

RegRemove
---------

.. cppattributetable:: AGRemapCore::RegRemove

.. doxygenclass:: AGRemapCore::RegRemove
    :members:
    :protected-members:

:raw-html:`<br />`

RegAnchorAdd
------------

.. cppattributetable:: AGRemapCore::RegAnchorAdd

.. doxygenclass:: AGRemapCore::RegAnchorAdd
    :members:
    :protected-members:

:raw-html:`<br />`

RegRestrict
-----------

.. cppattributetable:: AGRemapCore::RegRestrict

.. doxygenclass:: AGRemapCore::RegRestrict
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Remap Service
=============

:raw-html:`<br />`

InvalidDownloadMode
-------------------

.. cppattributetable:: AGRemapCore::InvalidDownloadMode

.. doxygenclass:: AGRemapCore::InvalidDownloadMode
    :members:
    :protected-members:

:raw-html:`<br />`

InvalidGameType
---------------

.. cppattributetable:: AGRemapCore::InvalidGameType

.. doxygenclass:: AGRemapCore::InvalidGameType
    :members:
    :protected-members:

:raw-html:`<br />`

InvalidModType
--------------

.. cppattributetable:: AGRemapCore::InvalidModType

.. doxygenclass:: AGRemapCore::InvalidModType
    :members:
    :protected-members:

:raw-html:`<br />`

InvalidVersion
--------------

.. cppattributetable:: AGRemapCore::InvalidVersion

.. doxygenclass:: AGRemapCore::InvalidVersion
    :members:
    :protected-members:

:raw-html:`<br />`

RemapService
------------

.. cppattributetable:: AGRemapCore::RemapService

.. doxygenclass:: AGRemapCore::RemapService
    :members:
    :protected-members:

:raw-html:`<br />`

RemapServiceCLI
---------------

.. cppattributetable:: AGRemapCore::RemapServiceCLI

.. doxygenclass:: AGRemapCore::RemapServiceCLI
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Stats
=====

:raw-html:`<br />`

CachedFileStats
---------------

.. cppattributetable:: AGRemapCore::CachedFileStats

.. doxygenclass:: AGRemapCore::CachedFileStats
    :members:
    :protected-members:

:raw-html:`<br />`

FileStats
---------

.. cppattributetable:: AGRemapCore::FileStats

.. doxygenclass:: AGRemapCore::FileStats
    :members:
    :protected-members:

:raw-html:`<br />`

RemapStats
----------

.. cppattributetable:: AGRemapCore::RemapStats

.. doxygenclass:: AGRemapCore::RemapStats
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Textures
========

:raw-html:`<br />`

BasePixelTransform
------------------

.. cppattributetable:: AGRemapCore::BasePixelTransform

.. doxygenclass:: AGRemapCore::BasePixelTransform
    :members:
    :protected-members:

:raw-html:`<br />`

BaseTexEditor
-------------

.. cppattributetable:: AGRemapCore::BaseTexEditor

.. doxygenclass:: AGRemapCore::BaseTexEditor
    :members:
    :protected-members:

:raw-html:`<br />`

BaseTexFilter
-------------

.. cppattributetable:: AGRemapCore::BaseTexFilter

.. doxygenclass:: AGRemapCore::BaseTexFilter
    :members:
    :protected-members:

:raw-html:`<br />`

Colour
------

.. cppattributetable:: AGRemapCore::Colour

.. doxygenclass:: AGRemapCore::Colour
    :members:
    :protected-members:

:raw-html:`<br />`

ColourRange
-----------

.. cppattributetable:: AGRemapCore::ColourRange

.. doxygenclass:: AGRemapCore::ColourRange
    :members:
    :protected-members:

:raw-html:`<br />`

ColourRanges
------------

.. cppattributetable:: AGRemapCore::ColourRanges

.. doxygenstruct:: AGRemapCore::ColourRanges
    :members:
    :protected-members:

:raw-html:`<br />`

Colours
-------

.. cppattributetable:: AGRemapCore::Colours

.. doxygenstruct:: AGRemapCore::Colours
    :members:
    :protected-members:

:raw-html:`<br />`

ColourReplace
-------------

.. cppattributetable:: AGRemapCore::ColourReplace

.. doxygenclass:: AGRemapCore::ColourReplace
    :members:
    :protected-members:

:raw-html:`<br />`

ColourReplaceFilter
-------------------

.. cppattributetable:: AGRemapCore::ColourReplaceFilter

.. doxygenclass:: AGRemapCore::ColourReplaceFilter
    :members:
    :protected-members:

:raw-html:`<br />`

CorrectGamma
------------

.. cppattributetable:: AGRemapCore::CorrectGamma

.. doxygenclass:: AGRemapCore::CorrectGamma
    :members:
    :protected-members:

:raw-html:`<br />`

GammaFilter
-----------

.. cppattributetable:: AGRemapCore::GammaFilter

.. doxygenclass:: AGRemapCore::GammaFilter
    :members:
    :protected-members:

:raw-html:`<br />`

HighlightShadow
---------------

.. cppattributetable:: AGRemapCore::HighlightShadow

.. doxygenclass:: AGRemapCore::HighlightShadow
    :members:
    :protected-members:

:raw-html:`<br />`

HueAdjust
---------

.. cppattributetable:: AGRemapCore::HueAdjust

.. doxygenclass:: AGRemapCore::HueAdjust
    :members:
    :protected-members:

:raw-html:`<br />`

InvertAlpha
-----------

.. cppattributetable:: AGRemapCore::InvertAlpha

.. doxygenclass:: AGRemapCore::InvertAlpha
    :members:
    :protected-members:

:raw-html:`<br />`

InvertAlphaFilter
-----------------

.. cppattributetable:: AGRemapCore::InvertAlphaFilter

.. doxygenclass:: AGRemapCore::InvertAlphaFilter
    :members:
    :protected-members:

:raw-html:`<br />`

MaterialBandRemapFilter
-----------------------

.. cppattributetable:: AGRemapCore::MaterialBandRemapFilter

.. doxygenclass:: AGRemapCore::MaterialBandRemapFilter
    :members:
    :protected-members:

:raw-html:`<br />`

ChannelMapFilter
----------------

.. cppattributetable:: AGRemapCore::ChannelMapFilter

.. doxygenclass:: AGRemapCore::ChannelMapFilter
    :members:
    :protected-members:

:raw-html:`<br />`

CoolGlowFilter
--------------

.. cppattributetable:: AGRemapCore::CoolGlowFilter

.. doxygenclass:: AGRemapCore::CoolGlowFilter
    :members:
    :protected-members:

:raw-html:`<br />`

GuidedScaleFilter
-----------------

.. cppattributetable:: AGRemapCore::GuidedScaleFilter

.. doxygenclass:: AGRemapCore::GuidedScaleFilter
    :members:
    :protected-members:

:raw-html:`<br />`

RegionFilter
------------

.. cppattributetable:: AGRemapCore::RegionFilter

.. doxygenclass:: AGRemapCore::RegionFilter
    :members:
    :protected-members:

:raw-html:`<br />`

PixelFilter
-----------

.. cppattributetable:: AGRemapCore::PixelFilter

.. doxygenclass:: AGRemapCore::PixelFilter
    :members:
    :protected-members:

:raw-html:`<br />`

TempControl
-----------

.. cppattributetable:: AGRemapCore::TempControl

.. doxygenclass:: AGRemapCore::TempControl
    :members:
    :protected-members:

:raw-html:`<br />`

TexCache
--------

.. cppattributetable:: AGRemapCore::TexCache

.. doxygenclass:: AGRemapCore::TexCache
    :members:
    :protected-members:

:raw-html:`<br />`

TexCreator
----------

.. cppattributetable:: AGRemapCore::TexCreator

.. doxygenclass:: AGRemapCore::TexCreator
    :members:
    :protected-members:

:raw-html:`<br />`

TexEditor
---------

.. cppattributetable:: AGRemapCore::TexEditor

.. doxygenclass:: AGRemapCore::TexEditor
    :members:
    :protected-members:

:raw-html:`<br />`

TextureFile
-----------

.. cppattributetable:: AGRemapCore::TextureFile

.. doxygenclass:: AGRemapCore::TextureFile
    :members:
    :protected-members:

:raw-html:`<br />`

TintTransform
-------------

.. cppattributetable:: AGRemapCore::TintTransform

.. doxygenclass:: AGRemapCore::TintTransform
    :members:
    :protected-members:

:raw-html:`<br />`

Transparency
------------

.. cppattributetable:: AGRemapCore::Transparency

.. doxygenclass:: AGRemapCore::Transparency
    :members:
    :protected-members:

:raw-html:`<br />`

TransparencyAdjustFilter
-------------------------

.. cppattributetable:: AGRemapCore::TransparencyAdjustFilter

.. doxygenclass:: AGRemapCore::TransparencyAdjustFilter
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Versions
========

:raw-html:`<br />`

Version
-------

.. cppattributetable:: AGRemapCore::Version

.. doxygenclass:: AGRemapCore::Version
    :members:
    :protected-members:

:raw-html:`<br />`

VersionSet
----------

.. cppattributetable:: AGRemapCore::VersionSet

.. doxygenclass:: AGRemapCore::VersionSet
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

View
****

The *view* of the project's MVC architecture -- how the remap reports its progress, headings, lists
and errors back to the user, and asks for input. One abstract base owns all of the formatting; a
concrete view only decides where the rendered lines go (the console here, a window or a socket to
a frontend app elsewhere). Contrast with `Model`_ above, which never displays anything itself.

:raw-html:`<br />`

BaseLogger
==========

.. cppattributetable:: AGRemapCore::BaseLogger

.. doxygenclass:: AGRemapCore::BaseLogger
    :members:
    :protected-members:

:raw-html:`<br />`

Logger
======

.. cppattributetable:: AGRemapCore::Logger

.. doxygenclass:: AGRemapCore::Logger
    :members:
    :protected-members:

:raw-html:`<br />`
:raw-html:`<br />`

Tools
*****

Generic, reusable-outside-this-project building blocks -- data structures, algorithms, and
string/hash/graph utilities with no notion of what a "mod" or a ``.ini`` file even is. Contrast
with `Model`_ above, which is specifically about the mod-fixing domain.

:raw-html:`<br />`

Algo
=====

.. cppattributetable:: AGRemapCore::Algo

.. doxygenclass:: AGRemapCore::Algo
    :members:
    :protected-members:

:raw-html:`<br />`

BaseIdGenerator
===============

.. cppattributetable:: AGRemapCore::BaseIdGenerator

.. doxygenclass:: AGRemapCore::BaseIdGenerator
    :members:
    :protected-members:

:raw-html:`<br />`

BiMap
=====

.. cppattributetable:: AGRemapCore::BiMap

.. doxygenclass:: AGRemapCore::BiMap
    :members:
    :protected-members:

:raw-html:`<br />`

Caches
======

:raw-html:`<br />`

Cache
-----

.. cppattributetable:: AGRemapCore::Cache

.. doxygenclass:: AGRemapCore::Cache
    :members:
    :protected-members:

:raw-html:`<br />`

LruCache
--------

.. cppattributetable:: AGRemapCore::LruCache

.. doxygenclass:: AGRemapCore::LruCache
    :members:
    :protected-members:

:raw-html:`<br />`

DFAs and Tries
==============

:raw-html:`<br />`

BaseAhoCorasickDFA
------------------

.. cppattributetable:: AGRemapCore::BaseAhoCorasickDFA

.. doxygenclass:: AGRemapCore::BaseAhoCorasickDFA
    :members:
    :protected-members:

:raw-html:`<br />`

BaseDFA
-------

.. cppattributetable:: AGRemapCore::BaseDFA

.. doxygenclass:: AGRemapCore::BaseDFA
    :members:
    :protected-members:

:raw-html:`<br />`

BaseTrie
--------

.. cppattributetable:: AGRemapCore::BaseTrie

.. doxygenclass:: AGRemapCore::BaseTrie
    :members:
    :protected-members:

:raw-html:`<br />`

Files and Downloads
===================

:raw-html:`<br />`

DownloadTools
-------------

.. cppattributetable:: AGRemapCore::DownloadTools

.. doxygenclass:: AGRemapCore::DownloadTools
    :members:
    :protected-members:

:raw-html:`<br />`

FileDownload
------------

.. cppattributetable:: AGRemapCore::FileDownload

.. doxygenclass:: AGRemapCore::FileDownload
    :members:
    :protected-members:

:raw-html:`<br />`

FileService
-----------

.. cppattributetable:: AGRemapCore::FileService

.. doxygenclass:: AGRemapCore::FileService
    :members:
    :protected-members:

:raw-html:`<br />`

GraphemeIterator
================

.. cppattributetable:: AGRemapCore::GraphemeIterator

.. doxygenclass:: AGRemapCore::GraphemeIterator
    :members:
    :protected-members:

:raw-html:`<br />`

GraphemeRange
==============

.. cppattributetable:: AGRemapCore::GraphemeRange

.. doxygenclass:: AGRemapCore::GraphemeRange
    :members:
    :protected-members:

:raw-html:`<br />`

GraphTools
==========

.. cppattributetable:: AGRemapCore::GraphTools

.. doxygenclass:: AGRemapCore::GraphTools
    :members:
    :protected-members:

:raw-html:`<br />`

Hashing
=======

:raw-html:`<br />`

Hash128
-------

.. cppattributetable:: AGRemapCore::Hash128

.. doxygenclass:: AGRemapCore::Hash128
    :members:
    :protected-members:

:raw-html:`<br />`

Hash64
------

.. cppattributetable:: AGRemapCore::Hash64

.. doxygenclass:: AGRemapCore::Hash64
    :members:
    :protected-members:

:raw-html:`<br />`

HashInt
-------

.. cppattributetable:: AGRemapCore::HashInt

.. doxygenclass:: AGRemapCore::HashInt
    :members:
    :protected-members:

:raw-html:`<br />`

HashTools
---------

.. cppattributetable:: AGRemapCore::HashTools

.. doxygenclass:: AGRemapCore::HashTools
    :members:
    :protected-members:

:raw-html:`<br />`

Heading
=======

.. cppattributetable:: AGRemapCore::Heading

.. doxygenclass:: AGRemapCore::Heading
    :members:
    :protected-members:

:raw-html:`<br />`

IncIdGenerator
==============

.. cppattributetable:: AGRemapCore::IncIdGenerator

.. doxygenclass:: AGRemapCore::IncIdGenerator
    :members:
    :protected-members:

:raw-html:`<br />`

IntTools
========

.. cppattributetable:: AGRemapCore::IntTools

.. doxygenclass:: AGRemapCore::IntTools
    :members:
    :protected-members:

:raw-html:`<br />`

ListTools
=========

.. cppattributetable:: AGRemapCore::ListTools

.. doxygenclass:: AGRemapCore::ListTools
    :members:
    :protected-members:

:raw-html:`<br />`

NumTools
========

.. cppattributetable:: AGRemapCore::NumTools

.. doxygenclass:: AGRemapCore::NumTools
    :members:
    :protected-members:

:raw-html:`<br />`

ObjectLifetime
==============

.. cppattributetable:: AGRemapCore::ObjectLifetime

.. doxygenclass:: AGRemapCore::ObjectLifetime
    :members:
    :protected-members:

:raw-html:`<br />`

Ordered MultiMaps
==================

:raw-html:`<br />`

appendAll
---------

.. doxygenfunction:: AGRemapCore::appendAll

:raw-html:`<br />`

BaseOrderedMultiMap
--------------------

.. cppattributetable:: AGRemapCore::BaseOrderedMultiMap

.. doxygenclass:: AGRemapCore::BaseOrderedMultiMap
    :members:
    :protected-members:

:raw-html:`<br />`

IOrderedMultiMap
-----------------

.. cppattributetable:: AGRemapCore::IOrderedMultiMap

.. doxygenclass:: AGRemapCore::IOrderedMultiMap
    :members:
    :protected-members:

:raw-html:`<br />`

KeyRemapData
------------

.. cppattributetable:: AGRemapCore::KeyRemapData

.. doxygenclass:: AGRemapCore::KeyRemapData
    :members:
    :protected-members:

:raw-html:`<br />`

OrderedMultiMap
---------------

.. cppattributetable:: AGRemapCore::OrderedMultiMap

.. doxygenclass:: AGRemapCore::OrderedMultiMap
    :members:
    :protected-members:

:raw-html:`<br />`

OrderedMultiMapAdapter
------------------------

.. cppattributetable:: AGRemapCore::OrderedMultiMapAdapter

.. doxygenclass:: AGRemapCore::OrderedMultiMapAdapter
    :members:
    :protected-members:

:raw-html:`<br />`

OrderedMultiMapSqrt
---------------------

.. cppattributetable:: AGRemapCore::OrderedMultiMapSqrt

.. doxygenclass:: AGRemapCore::OrderedMultiMapSqrt
    :members:
    :protected-members:

:raw-html:`<br />`

RemappedKeyData
----------------

.. cppattributetable:: AGRemapCore::RemappedKeyData

.. doxygenclass:: AGRemapCore::RemappedKeyData
    :members:
    :protected-members:

:raw-html:`<br />`

Parsing
=======

:raw-html:`<br />`

BaseSLR1Parser
--------------

.. cppattributetable:: AGRemapCore::BaseSLR1Parser

.. doxygenclass:: AGRemapCore::BaseSLR1Parser
    :members:
    :protected-members:

:raw-html:`<br />`

BaseTokenizer
-------------

.. cppattributetable:: AGRemapCore::BaseTokenizer

.. doxygenclass:: AGRemapCore::BaseTokenizer
    :members:
    :protected-members:

:raw-html:`<br />`

FilteredTokenizer
------------------

.. cppattributetable:: AGRemapCore::FilteredTokenizer

.. doxygenclass:: AGRemapCore::FilteredTokenizer
    :members:
    :protected-members:

:raw-html:`<br />`

Node
----

.. cppattributetable:: AGRemapCore::Node

.. doxygenclass:: AGRemapCore::Node
    :members:
    :protected-members:

:raw-html:`<br />`

ParseContext
------------

.. cppattributetable:: AGRemapCore::ParseContext

.. doxygenclass:: AGRemapCore::ParseContext
    :members:
    :protected-members:

:raw-html:`<br />`

ParseNode
---------

.. cppattributetable:: AGRemapCore::ParseNode

.. doxygenclass:: AGRemapCore::ParseNode
    :members:
    :protected-members:

:raw-html:`<br />`

ParseTree
---------

.. cppattributetable:: AGRemapCore::ParseTree

.. doxygenclass:: AGRemapCore::ParseTree
    :members:
    :protected-members:

:raw-html:`<br />`

SyntaxErr
---------

.. cppattributetable:: AGRemapCore::SyntaxErr

.. doxygenclass:: AGRemapCore::SyntaxErr
    :members:
    :protected-members:

:raw-html:`<br />`

Token
-----

.. cppattributetable:: AGRemapCore::Token

.. doxygenclass:: AGRemapCore::Token
    :members:
    :protected-members:

:raw-html:`<br />`

Ranges
======

.. cppattributetable:: AGRemapCore::Ranges

.. doxygenclass:: AGRemapCore::Ranges
    :members:
    :protected-members:

:raw-html:`<br />`

StringTools
===========

.. cppattributetable:: AGRemapCore::StringTools

.. doxygenclass:: AGRemapCore::StringTools
    :members:
    :protected-members:

:raw-html:`<br />`

TextTools
=========

.. cppattributetable:: AGRemapCore::TextTools

.. doxygenclass:: AGRemapCore::TextTools
    :members:
    :protected-members:

:raw-html:`<br />`

UuidIdGenerator
===============

.. cppattributetable:: AGRemapCore::UuidIdGenerator

.. doxygenclass:: AGRemapCore::UuidIdGenerator
    :members:
    :protected-members:

:raw-html:`<br />`

Z3
==

:raw-html:`<br />`

LogicTools
----------

.. cppattributetable:: AGRemapCore::LogicTools

.. doxygenclass:: AGRemapCore::LogicTools
    :members:
    :protected-members:

:raw-html:`<br />`

Z3Context
---------

.. cppattributetable:: AGRemapCore::Z3Context

.. doxygenclass:: AGRemapCore::Z3Context
    :members:
    :protected-members:

:raw-html:`<br />`

Z3Predicate
-----------

.. cppattributetable:: AGRemapCore::Z3Predicate

.. doxygenclass:: AGRemapCore::Z3Predicate
    :members:
    :protected-members:

:raw-html:`<br />`

.. _DFA: https://en.wikipedia.org/wiki/Deterministic_finite_automaton
.. _DFA (Deterministic Finite Automaton): https://en.wikipedia.org/wiki/Deterministic_finite_automaton
.. _section: https://en.wikipedia.org/wiki/INI_file#Sections
.. _sections: https://en.wikipedia.org/wiki/INI_file#Sections
.. _DFS: https://en.wikipedia.org/wiki/Depth-first_search
.. _call graph: https://en.wikipedia.org/wiki/Call_graph
.. _call-with-return: https://en.wikipedia.org/wiki/Subroutine
.. _goto: https://en.wikipedia.org/wiki/Goto
.. _.ini: https://en.wikipedia.org/wiki/INI_file
.. _BFS: https://en.wikipedia.org/wiki/Breadth-first_search
.. _dataflow analysis: https://en.wikipedia.org/wiki/Data-flow_analysis
.. _MUST: https://en.wikipedia.org/wiki/Data-flow_analysis
.. _available expressions: https://en.wikipedia.org/wiki/Available_expression_set
.. _very busy expressions: https://en.wikipedia.org/wiki/Data-flow_analysis
.. _fixpoint: https://en.wikipedia.org/wiki/Fixed_point_(mathematics)
.. _fixpoint iteration: https://en.wikipedia.org/wiki/Data-flow_analysis
.. _worklist algorithm: https://en.wikipedia.org/wiki/Data-flow_analysis
.. _Kildall's algorithm: https://en.wikipedia.org/wiki/Data-flow_analysis
.. _Aho-Corasick: https://www.geeksforgeeks.org/aho-corasick-algorithm-pattern-searching/
.. _one-to-one: https://en.wikipedia.org/wiki/Bijection
.. _graphemes: https://en.wikipedia.org/wiki/Grapheme
.. _grapheme: https://en.wikipedia.org/wiki/Grapheme
.. _trie: https://en.wikipedia.org/wiki/Trie
.. _compare function: https://www.geeksforgeeks.org/how-compare-method-works-in-java/
.. _injective: https://en.wikipedia.org/wiki/Injective_function
.. _surjective: https://en.wikipedia.org/wiki/Surjective_function
.. _KVP: https://en.wikipedia.org/wiki/Name%E2%80%93value_pair
.. _KVPs: https://en.wikipedia.org/wiki/Name%E2%80%93value_pair
.. _adjacency list: https://www.geeksforgeeks.org/adjacency-list-meaning-definition-in-dsa
.. _Maximal Munch: https://en.wikipedia.org/wiki/Maximal_munch
.. _Simplified Maximal Munch: https://en.wikipedia.org/wiki/Maximal_munch
.. _k-way merge problem: https://en.wikipedia.org/wiki/K-way_merge_algorithm
.. _heap: https://en.wikipedia.org/wiki/Heap_(data_structure)
.. _standard heap solution: https://medium.com/@vidyasagarr7/mastering-the-k-way-merge-algorithmic-pattern-for-technical-interviews-6db0e00a049f
.. _binary search: https://en.wikipedia.org/wiki/Binary_search
.. _standard base 64: https://en.wikipedia.org/wiki/Base64
.. _Python: https://www.python.org/
.. _Blender: https://www.blender.org/
.. _ConfigParser: https://docs.python.org/3/library/configparser.html#configparser.ConfigParser
.. _Python's str.strip: https://docs.python.org/3/library/stdtypes.html#str.strip
.. _Python's str.lstrip: https://docs.python.org/3/library/stdtypes.html#str.lstrip
.. _Python's str.rstrip: https://docs.python.org/3/library/stdtypes.html#str.rstrip
.. _Python's str.lower: https://docs.python.org/3/library/stdtypes.html#str.lower
.. _Python's str.isspace: https://docs.python.org/3/library/stdtypes.html#str.isspace
.. _Unicode: https://en.wikipedia.org/wiki/Unicode
.. _utf8proc: https://juliastrings.github.io/utf8proc/
.. _CRTP: https://en.wikipedia.org/wiki/Curiously_recurring_template_pattern
.. _pybind11: https://pybind11.readthedocs.io/en/stable/
.. _tsl::ordered_map: https://github.com/Tessil/ordered-map
.. _tsl::ordered_set: https://github.com/Tessil/ordered-map
.. _XXH3-64: https://github.com/Cyan4973/xxHash
.. _XXH3-128: https://github.com/Cyan4973/xxHash
.. _FNV-1a: https://en.wikipedia.org/wiki/Fowler%E2%80%93Noll%E2%80%93Vo_hash_function
.. _ASCII: https://en.wikipedia.org/wiki/ASCII
.. _sympy logic query: https://docs.sympy.org/latest/modules/logic.html
.. _Python's str.splitlines: https://docs.python.org/3/library/stdtypes.html#str.splitlines
.. _SLR(1): https://en.wikipedia.org/wiki/Simple_LR_parser
.. _CFG: https://en.wikipedia.org/wiki/Context-free_grammar
.. _CFG (Context Free Grammer): https://en.wikipedia.org/wiki/Context-free_grammar
.. _Nullable Set: https://cs.stackexchange.com/questions/125274/defining-nullable-symbols-and-the-first-set-of-a-grammar
.. _First Set: https://www.geeksforgeeks.org/compiler-design/first-set-in-syntax-analysis/
.. _Follow Set: https://www.geeksforgeeks.org/compiler-design/follow-set-in-syntax-analysis/
.. _LR(0) closure: https://en.wikipedia.org/wiki/LR_parser
.. _UUID: https://en.wikipedia.org/wiki/Universally_unique_identifier
.. _graph: https://en.wikipedia.org/wiki/Graph_theory
.. _Z3: https://github.com/Z3Prover/z3
.. _sympy: https://www.sympy.org/en/index.html
.. _floating point: https://en.wikipedia.org/wiki/C_data_types
.. _half precision floating point: https://en.wikipedia.org/wiki/Half-precision_floating-point_format
.. _unsigned normalized integer: https://learn.microsoft.com/en-us/windows/win32/direct3d10/d3d10-graphics-programming-guide-resources-data-conversion
.. _unsigned normalized integers: https://learn.microsoft.com/en-us/windows/win32/direct3d10/d3d10-graphics-programming-guide-resources-data-conversion
.. _DXGI format: https://learn.microsoft.com/en-us/windows/win32/api/dxgiformat/ne-dxgiformat-dxgi_format
.. _true division: https://peps.python.org/pep-0238/
.. _Compressonator: https://github.com/GPUOpen-Tools/compressonator
.. _Pillow: https://pillow.readthedocs.io/en/stable/index.html
.. _DirectXTex: https://github.com/microsoft/DirectXTex
.. _Gamma Correction: https://www.cambridgeincolour.com/tutorials/gamma-correction.htm
.. _Simple Image Temperature/Tint Adjust Algorithm: https://tannerhelland.com/2014/07/01/simple-algorithms-adjusting-image-temperature-tint.html
.. _Highlight Shadow Approximation Reference: https://stackoverflow.com/questions/51591445/what-is-the-algorithm-behind-photoshops-highlight-or-shadow-alteration
.. _endianness: https://en.wikipedia.org/wiki/Endianness
.. _bipartite graph: https://en.wikipedia.org/wiki/Bipartite_graph
.. _blend: https://en.wikipedia.org/wiki/Skeletal_animation
.. _DataFrame: https://pandas.pydata.org/docs/reference/api/pandas.DataFrame.html
.. _Direct Draw Surface: https://en.wikipedia.org/wiki/DirectDraw_Surface
.. _libcurl: https://curl.se/libcurl/
.. _LRU Cache: https://en.wikipedia.org/wiki/Cache_replacement_policies#Least_recently_used_(LRU)
.. _NNFix: https://github.com/leotorrez/LeoTools/blob/main/releases/ORFix.ini
.. _ORFix: https://github.com/leotorrez/LeoTools/blob/main/releases/ORFix.ini
.. _packaging.version.Version: https://packaging.pypa.io/en/stable/version.html#packaging.version.Version
.. _pandas: https://pandas.pydata.org/
.. _pathlib: https://docs.python.org/3/library/pathlib.html
.. _PEP 440: https://peps.python.org/pep-0440/
.. _requests: https://requests.readthedocs.io/
.. _TexFx: https://github.com/leotorrez/LeoTools/blob/main/releases/TexFx.ini
