// ##### Credits

// ===== Anime Game Remap (AG Remap) =====
// Authors: Albert Gold#2696, NK#1321
//
// if you used it to remap your mods pls give credit for "Albert Gold#2696" and "Nhok0169"
// Special Thanks:
//   nguen#2011 (for support)
//   SilentNightSound#7430 (for internal knowdege so wrote the blendCorrection code)
//   HazrateGolabi#1364 (for being awesome, and improving the code)

// ##### EndCredits

#include "PyIbFile.h"

#include <string>

#include <pybind11/stl.h>

#include "AGRemapCore/model/files/BufFileErrors.h"
#include "AGRemapCore/model/files/IbFile.h"
#include "../buffers/PyBufBytes.h"

namespace py = pybind11;
namespace AGRC = AGRemapCore;


namespace {

    // Same module-path derivation as PyBufFile.cpp/PyBlendFile.cpp's own copies -- see
    // PyBufFile.cpp's comment on why each binding file derives this independently.
    std::string &ibFileErrorsParentPackage() {
        static std::string path;
        return path;
    }

    [[noreturn]] void raisePyBadBufData(const AGRC::BadBufData &e) {
        py::object cls = py::module_::import((ibFileErrorsParentPackage() + ".exceptions.BadBufData").c_str()).attr("BadBufData");
        py::object excInstance = cls(py::arg("fileType") = py::cast(e.fileType()));
        PyErr_SetObject(cls.ptr(), excInstance.ptr());
        throw py::error_already_set();
    }

    [[noreturn]] void raisePyBufFileNotRecognized(const AGRC::BufFileNotRecognized &e) {
        py::object cls = py::module_::import((ibFileErrorsParentPackage() + ".exceptions.BufFileNotRecognized").c_str()).attr("BufFileNotRecognized");
        py::object excInstance = cls(py::cast(e.filePath()), py::arg("fileType") = py::cast(e.fileType()));
        PyErr_SetObject(cls.ptr(), excInstance.ptr());
        throw py::error_already_set();
    }

    template <typename Func>
    auto translateBufFileErrors(Func &&func) -> decltype(func()) {
        try {
            return func();
        } catch (const AGRC::BadBufData &e) {
            raisePyBadBufData(e);
        } catch (const AGRC::BufFileNotRecognized &e) {
            raisePyBufFileNotRecognized(e);
        }
    }

}


void initCppIbFile(pybind11::module_ &m) {
    std::string coreModuleName = m.attr("__name__").cast<std::string>();
    std::string parentPackage = coreModuleName;
    size_t lastDot = parentPackage.rfind('.');
    if (lastDot != std::string::npos) {
        parentPackage.erase(lastDot);
    } else {
        parentPackage.clear();
    }
    ibFileErrorsParentPackage() = parentPackage;

    py::class_<AGRC::IbFile, AGRC::BufFile, py::smart_holder> ibFile(m, "IbFile", R"doc(
This class inherits from :class:`CppBufFile`

Used for handling ``.ib`` (index buffer) files

.. note::
    Where a ``.buf`` file is split into *vertex lines*, a ``.ib`` file is split into *face lines* --
    each line names the vertices making up one triangular face of the mod's mesh. Every face in a
    3dmigoto mod is atomically a triangle, so a line is always :attr:`VerticesPerTriangle` 32-bit
    unsigned integers

Parameters
----------
src: Union[:class:`str`, :class:`bytes`]
    The source file or bytes for the ``.ib`` file

bytesPerIndex: :class:`int`
    The width of one index: ``4`` (``R32_UINT``) or ``2`` (``R16_UINT``, a 16-bit index buffer) :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``4``

Raises
------
:class:`BufFileNotRecognized`
    If 'src' holds a file path that cannot be read as a valid ``.ib`` file

:class:`BadBufData`
    If 'src' holds raw bytes that are not valid for a ``.ib`` file
    )doc");

    ibFile.def(py::init([](py::object src, std::size_t bytesPerIndex) {
        return translateBufFileErrors([&]() {
            return std::make_unique<AGRC::IbFile>(pyToBinarySrc(src), bytesPerIndex);
        });
    }), py::arg("src"), py::arg("bytesPerIndex") = 4);

    ibFile.attr("TriangleBufElementKey") = AGRC::IbFile::TriangleBufElementKey;
    ibFile.attr("VerticesPerTriangle") = AGRC::IbFile::VerticesPerTriangle;

    ibFile.def("getTriangleCount", &AGRC::IbFile::getTriangleCount, py::doc(R"doc(
Retrieves the number of triangular faces making up the mod's mesh

Returns
-------
:class:`int`
    The number of faces
    )doc"));

    ibFile.def("getIndexCount", &AGRC::IbFile::getIndexCount, py::doc(R"doc(
Retrieves the number of vertex indices in the file -- :attr:`VerticesPerTriangle` times
:meth:`getTriangleCount`

Returns
-------
:class:`int`
    The number of indices
    )doc"));

    ibFile.def("getIndices", &AGRC::IbFile::getIndices, py::doc(R"doc(
Every vertex index in the file, in order -- the list a ``drawindexed = <count>, <first>, 0`` addresses,
with ``first`` counted in indices rather than triangles

Returns
-------
List[:class:`int`]
    :meth:`getIndexCount` indices
    )doc"));

    ibFile.def_static("remapDrawRange", &AGRC::IbFile::remapDrawRange, py::arg("indexCount"), py::arg("firstIndex"),
                      py::arg("keptTriangleIds"), py::doc(R"doc(
A draw range of an index buffer, moved onto a copy of it that keeps only some of its triangles

'keptTriangleIds' lists, ascending, the triangle of the ORIGINAL buffer at each place of the copy. The range's new
first index is the number of kept triangles before it and its new count the number inside it, both times 3 -- so a
range over removed triangles draws only what is left of it, and every range after a removed triangle moves down

.. code-block:: python

    # triangles 3 and 4 were removed
    IbFile.remapDrawRange(9, 9, [0, 1, 2, 5, 6, 7])   # (3, 9)

Parameters
----------
indexCount: :class:`int`
    How many indices the range holds

firstIndex: :class:`int`
    The index the range starts at

keptTriangleIds: List[:class:`int`]
    The original triangle at each place of the copy, ascending

Returns
-------
Tuple[:class:`int`, :class:`int`]
    The range in the copy, as ``(index count, first index)``
    )doc"));

    ibFile.def_static("bytesPerIndexOf", py::overload_cast<const std::string&>(&AGRC::IbFile::bytesPerIndexOf), py::arg("dxgiFormat"),
                      py::doc(R"doc(
How many bytes one index takes in a buffer declared with this ``format`` -- 2 for ``DXGI_FORMAT_R16_UINT`` (any 16-bit
format, without regard to case), and 4 for ``DXGI_FORMAT_R32_UINT``, an absent format, or anything else

Parameters
----------
dxgiFormat: :class:`str`
    The ``format`` `KVP`_'s value from the buffer's `section`_

Returns
-------
:class:`int`
    The width of one index, in bytes
    )doc"));

    ibFile.def_static("bytesPerIndexOf", py::overload_cast<const std::vector<std::pair<std::string, std::string>>&>(&AGRC::IbFile::bytesPerIndexOf),
                      py::arg("resourceKVPs"), py::doc(R"doc(
How many bytes each index of an index buffer takes, as its resource `section`_ declares it: its first ``format``, read as
the overload taking a format reads it; 4 for a resource with no ``format``

.. code-block:: python

    IbFile.bytesPerIndexOf(iniFile.resourceKVPs("ResourceBodyIB") or [])

Parameters
----------
resourceKVPs: List[Tuple[:class:`str`, :class:`str`]]
    The `KVPs`_ of the index buffer's resource `section`_, eg. from :meth:`IniFile.resourceKVPs`

Returns
-------
:class:`int`
    The width of one index, in bytes
    )doc"));

    ibFile.def("windingReversed", [](const AGRC::IbFile& self, std::size_t firstIndex, std::size_t indexCount) {
        const AGRC::ByteVec bytes = self.windingReversed(firstIndex, indexCount);
        return py::bytes(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    }, py::arg("firstIndex"), py::arg("indexCount"), py::doc(R"doc(
The bytes of an index buffer holding one span of this file's indices with every triangle wound the other
way -- the same vertices, presented to the rasterizer as their back faces

Each triangle ``(a, b, c)`` of the span becomes ``(a, c, b)``. The span is laid out from index 0, so a draw
of ``count, first`` into this file is ``count, first - firstIndex`` into the result. Written at this file's
own index width

Parameters
----------
firstIndex: :class:`int`
    The index the span starts at

indexCount: :class:`int`
    How many indices the span holds. A trailing part-triangle is left zero

Returns
-------
:class:`bytes`
    The bytes, ``indexCount`` indices long

Raises
------
:class:`IndexError`
    If the span runs past the end of the file
    )doc"));

    ibFile.def("makeDumpHeader", &AGRC::IbFile::makeDumpHeader, py::arg("firstIndex") = 0, py::doc(R"doc(
Makes the header for a dumped *ib.txt* file

Parameters
----------
firstIndex: :class:`int`
    The index this file's first vertex index is numbered from :raw-html:`<br />` :raw-html:`<br />`

    A mod's faces are spread over several ``.ib`` files (one per mod object), which a dump numbers
    continuously -- so each file after the first starts where the previous one's
    :meth:`getIndexCount` left off :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``0``

Returns
-------
:class:`str`
    The header text
    )doc"));

    ibFile.def("getDumpStr", &AGRC::IbFile::getDumpStr, py::arg("firstIndex") = 0, py::doc(R"doc(
Retrieves the full text for converting this ``.ib`` file into a dumped *ib.txt* file

.. note::
    Unlike :meth:`CppBufFile.getDumpStr`, this returns a *complete* dump -- header included -- and
    its data section comes from :meth:`CppBufFile.getFlatDumpStr`, a ``.ib`` file's own flat,
    space-separated form rather than the per-element form a vertex buffer's data uses:

    .. code-block::

        byte offset: 0
        first index: 0
        index count: 6
        topology: trianglelist
        format: DXGI_FORMAT_R16_UINT

        0 1 2
        3 4 5

Parameters
----------
firstIndex: :class:`int`
    The index this file's first vertex index is numbered from (see :meth:`makeDumpHeader`) :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``0``

Returns
-------
:class:`str`
    The text for the dumped *ib.txt* file
    )doc"));

    ibFile.def("readDumpStr", [](AGRC::IbFile &self, const std::string &text) {
        translateBufFileErrors([&]() {
            self.readDumpStr(text);
            return 0;
        });
    }, py::arg("text"), py::doc(R"doc(
Reads a dumped *ib.txt* file's text back into this ``.ib`` file's bytes -- the inverse of
:meth:`getDumpStr`

.. note::
    This is a convenience for calling :meth:`CppBufFile.readFlatDumpStr` -- an index buffer's dump
    uses the flat, space-separated form, not the per-element form a vertex buffer's does. The header
    is skipped, so a whole dump file can be handed straight in

Parameters
----------
text: :class:`str`
    The text of the dumped *ib.txt* file

Raises
------
:class:`BadBufData`
    If the parsed bytes do not divide evenly into face lines
    )doc"));
}
