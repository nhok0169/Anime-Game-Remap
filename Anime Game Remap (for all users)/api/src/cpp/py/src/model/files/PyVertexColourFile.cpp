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

#include "PyVertexColourFile.h"

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <pybind11/stl.h>

#include "AGRemapCore/model/files/VertexColourFile.h"
#include "../buffers/PyBufBytes.h"

namespace py = pybind11;
namespace AGRC = AGRemapCore;


void initCppVertexColourFile(pybind11::module_ &m) {
    auto cls = py::class_<AGRC::VertexColourFile>(m, "VertexColourFile", R"doc(
Reads and edits a vertex colour buffer (a WWMI mesh's ``Color.buf``): 4 bytes a vertex, one 8-bit channel each
(``R8G8B8A8_UNORM``)

A character's shader may read a channel of it the other character's shader ignores. A mod authored for the second often
leaves that channel at its authoring tool's default (white), which the first then reads as a material input.
:meth:`constantChannels` over the game's own mesh says which channels a component holds at one value,
:meth:`commonChannels` what another character's slot mostly holds, and :meth:`agreed` the values both agree on -- which
:meth:`overwritten` writes over a mod's buffer

A channel list is 4 values, R G B A, each an :class:`int` or ``None``
    )doc");

    py::class_<AGRC::VertexColourFile::Overwrite>(cls, "Overwrite", R"doc(
Values for some channels of a set of vertices
    )doc")
        .def(py::init([](std::vector<std::size_t> vertices, AGRC::VertexColourFile::Channels values) {
            return AGRC::VertexColourFile::Overwrite{std::move(vertices), values};
        }), py::arg("vertices") = std::vector<std::size_t>{}, py::arg("values") = AGRC::VertexColourFile::Channels{})
        .def_readwrite("vertices", &AGRC::VertexColourFile::Overwrite::vertices, py::doc(R"doc(
List[:class:`int`]: The vertices
        )doc"))
        .def_readwrite("values", &AGRC::VertexColourFile::Overwrite::values, py::doc(R"doc(
List[Optional[:class:`int`]]: The value of each channel written, ``None`` to keep the channel
        )doc"));

    cls.def_readonly_static("Stride", &AGRC::VertexColourFile::Stride, py::doc(R"doc(
:class:`int`: The bytes of one vertex: four 8-bit channels, R G B A
        )doc"))
        .def_static("verticesOf", &AGRC::VertexColourFile::verticesOf, py::arg("indices"), py::arg("ranges"), py::doc(R"doc(
The vertices the triangles of some draws reach, each once, in ascending order

Parameters
----------
indices: List[:class:`int`]
    The mesh's index list -- see :meth:`IbFile.getIndices`

ranges: List[Tuple[:class:`int`, :class:`int`]]
    Each draw's ``(index count, first index)``. A range past the list's end is cut at it

Returns
-------
List[:class:`int`]
    The vertices
        )doc"))
        .def_static("constantChannels", [](const py::bytes& bytes, const std::vector<std::size_t>& vertices) {
            return AGRC::VertexColourFile::constantChannels(pyBytesToVec(bytes), vertices);
        }, py::arg("bytes"), py::arg("vertices"), py::doc(R"doc(
For each channel, the value every one of 'vertices' holds in 'bytes' -- ``None`` where two differ, or where no vertex
is listed. A vertex past the buffer's end is skipped

Parameters
----------
bytes: :class:`bytes`
    The buffer, :attr:`Stride` bytes a vertex

vertices: List[:class:`int`]
    The vertices

Returns
-------
List[Optional[:class:`int`]]
    The value of each channel
        )doc"))
        .def_static("commonChannels", [](const py::bytes& bytes, const std::vector<std::size_t>& vertices) {
            return AGRC::VertexColourFile::commonChannels(pyBytesToVec(bytes), vertices);
        }, py::arg("bytes"), py::arg("vertices"), py::doc(R"doc(
For each channel, the value most of 'vertices' hold in 'bytes' (the lowest of a tie) -- ``None`` when no vertex is
listed. A vertex past the buffer's end is skipped

Parameters
----------
bytes: :class:`bytes`
    The buffer, :attr:`Stride` bytes a vertex

vertices: List[:class:`int`]
    The vertices

Returns
-------
List[Optional[:class:`int`]]
    The value of each channel
        )doc"))
        .def_static("agreed", &AGRC::VertexColourFile::agreed, py::arg("held"), py::arg("common"), py::doc(R"doc(
The channels where 'held' (a component's :meth:`constantChannels` on its own character) and 'common' (the slot's
:meth:`commonChannels` on the other character) give the same value -- that value; ``None`` elsewhere

Parameters
----------
held: List[Optional[:class:`int`]]
    The values one character holds

common: List[Optional[:class:`int`]]
    The values the other mostly holds

Returns
-------
List[Optional[:class:`int`]]
    The agreed values
        )doc"))
        .def_static("overwritten", [](const py::bytes& bytes, const std::vector<AGRC::VertexColourFile::Overwrite>& overwrites) -> py::object {
            const std::optional<AGRC::ByteVec> result = AGRC::VertexColourFile::overwritten(pyBytesToVec(bytes), overwrites);
            return result.has_value() ? py::object(vecToPyBytes(*result)) : py::object(py::none());
        }, py::arg("bytes"), py::arg("overwrites"), py::doc(R"doc(
A copy of 'bytes' with each overwrite's values written over its vertices -- or ``None`` when no byte changes. A vertex
past the buffer's end is skipped

Parameters
----------
bytes: :class:`bytes`
    The buffer, :attr:`Stride` bytes a vertex

overwrites: List[:class:`VertexColourFile.Overwrite`]
    The overwrites, applied in order

Returns
-------
Optional[:class:`bytes`]
    The changed buffer, or ``None``
        )doc"))
        .def_static("readBytes", [](const std::string& path) -> py::object {
            const std::optional<AGRC::ByteVec> result = AGRC::VertexColourFile::readBytes(path);
            return result.has_value() ? py::object(vecToPyBytes(*result)) : py::object(py::none());
        }, py::arg("path"), py::doc(R"doc(
The bytes of the file at 'path', or ``None`` when it cannot be read

Parameters
----------
path: :class:`str`
    The file

Returns
-------
Optional[:class:`bytes`]
    The bytes
        )doc"));
}
