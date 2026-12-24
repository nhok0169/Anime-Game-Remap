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

#include <pybind11/functional.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <array>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "AGRemapCore/model/strategies/texEditors/texFilters/BaseTexFilter.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/ChannelMapFilter.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/CoolGlowFilter.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/GuidedScaleFilter.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/RegionFilter.h"
#include "PyTexFilterCommon.h"

namespace py = pybind11;
namespace AGRC = AGRemapCore;


void initCppChannelMapFilter(pybind11::module_ &m) {
    py::class_<AGRC::ChannelMapFilter, AGRC::BaseTexFilter, py::smart_holder> cls(m, "ChannelMapFilter", R"doc(
This class inherits from :class:`CppBaseTexFilter`

Writes each channel of every pixel from a channel of the same pixel through a 256-entry table: a material-code map
swapped between two characters' codes, a channel set to a constant, a channel copied from another, alpha clamped, a
colour gain. Every channel is read before any is written :raw-html:`<br />` :raw-html:`<br />`

How a channel is read is :attr:`read`: the stored bytes, or the values a shader reads
(:meth:`CppTextureFile.shaderChannel`) -- a code map stored sRGB reaches its shader decoded. With :attr:`data` the
written bytes are data rather than colour, and the texture's gamma is cleared so they are saved as they are

Parameters
----------
read: :class:`ChannelMapFilter.Read`
    How every source channel is read :raw-html:`<br />` :raw-html:`<br />`

    **Default**: :attr:`ChannelMapFilter.Read.Raw`

data: :class:`bool`
    Whether the written bytes are data rather than colour :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``
    )doc");

    py::enum_<AGRC::ChannelMapFilter::Read>(cls, "Read", "How a source channel is read")
        .value("Raw", AGRC::ChannelMapFilter::Read::Raw, "The stored bytes")
        .value("ShaderCode", AGRC::ChannelMapFilter::Read::ShaderCode,
               "As a shader reads a code: decoded, truncated (:meth:`CppTextureFile.shaderChannel`)")
        .value("ShaderValue", AGRC::ChannelMapFilter::Read::ShaderValue, "As a shader reads a value: decoded, rounded");

    py::class_<AGRC::ChannelMapFilter::Channel>(cls, "Channel", "What one output channel is written from")
        .def(py::init<>())
        .def(py::init([](int source, std::vector<std::uint8_t> table) {
            return AGRC::ChannelMapFilter::Channel{source, std::move(table)};
        }), py::arg("source"), py::arg("table") = std::vector<std::uint8_t>{})
        .def_readwrite("source", &AGRC::ChannelMapFilter::Channel::source,
            py::doc(":class:`int`: The channel read (0 to 3), or -1 to leave this channel as it is. **Default**: -1"))
        .def_readwrite("table", &AGRC::ChannelMapFilter::Channel::table,
            py::doc("List[:class:`int`]: The value written for each value read: 256 entries, or empty to write the value read. **Default**: empty"));

    cls.def(py::init([](AGRC::ChannelMapFilter::Read read, bool data) {
            AGRC::ChannelMapFilter filter;
            filter.read = read;
            filter.data = data;
            return filter;
        }), py::arg("read") = AGRC::ChannelMapFilter::Read::Raw, py::arg("data") = false)
        .def_readwrite("channels", &AGRC::ChannelMapFilter::channels,
            py::doc("List[:class:`ChannelMapFilter.Channel`]: The output channels R, G, B and A, in that order -- assign the whole list, or use :meth:`setChannel`"))
        .def_readwrite("read", &AGRC::ChannelMapFilter::read,
            py::doc(":class:`ChannelMapFilter.Read`: How every source channel is read. **Default**: :attr:`ChannelMapFilter.Read.Raw`"))
        .def_readwrite("data", &AGRC::ChannelMapFilter::data,
            py::doc(":class:`bool`: Whether the written bytes are data (codes, flags) rather than colour: the gamma is cleared. **Default**: ``False``"))
        .def("setChannel", [](AGRC::ChannelMapFilter &self, int channel, int source, std::vector<std::uint8_t> table) {
            if (channel < 0 || channel > 3) {
                throw py::index_error("ChannelMapFilter.setChannel: 'channel' must be 0 to 3");
            }
            self.channels[static_cast<std::size_t>(channel)] = {source, std::move(table)};
        }, py::arg("channel"), py::arg("source"), py::arg("table") = std::vector<std::uint8_t>{}, py::doc(R"doc(
Writes output 'channel' from 'source' through 'table'

Parameters
----------
channel: :class:`int`
    The output channel, 0 (R) to 3 (A)

source: :class:`int`
    The channel read, or -1 to leave the output channel as it is

table: List[:class:`int`]
    The value written for each value read: 256 entries, or empty to write the value read :raw-html:`<br />` :raw-html:`<br />`

    **Default**: empty
        )doc"))
        .def_static("constant", &AGRC::ChannelMapFilter::constant, py::arg("value"), py::doc(R"doc(
A table that writes 'value' for every value read

Parameters
----------
value: :class:`int`
    The value

Returns
-------
List[:class:`int`]
    The table
        )doc"))
        .def_static("codeMap", &AGRC::ChannelMapFilter::codeMap, py::arg("table"), py::doc(R"doc(
A filter for a material-code map: each texel's code -- the red channel as a shader reads it
(:attr:`ChannelMapFilter.Read.ShaderCode`) -- through 'table', written to R, G and B as data. A single-channel map
comes in as ``(v, v, v, 255)`` and is written the same way

A code may hold TWO numbers: the low four bits one material, the high four a second one that a mask blends in, 0 being none.
A table of 16 entries maps both, and leaves a missing second number missing

Parameters
----------
table: List[:class:`int`]
    The code written for each code read: 256 entries, or 16 for a map of materials

Returns
-------
:class:`ChannelMapFilter`
    The filter
        )doc"))
        .def("transform", [](AGRC::ChannelMapFilter &self, py::object texFileObj) {
            AGRC::TextureFile &texFile = syncTextureFileFromImg(texFileObj);
            self.transform(texFile);
            syncTextureFileToImg(texFileObj);
        }, py::arg("texFile"), py::doc(R"doc(
Writes the channels of 'texFile'

Parameters
----------
texFile: :class:`CppTextureFile`
    The texture to be edited
        )doc"));
}


void initCppRegionFilter(pybind11::module_ &m) {
    py::class_<AGRC::RegionFilter, AGRC::BaseTexFilter, py::smart_holder>(m, "RegionFilter", R"doc(
This class inherits from :class:`CppBaseTexFilter`

Runs another filter on one region of a texture and leaves every other texel as it was: a channel set on the part of
an atlas some triangles paint (:meth:`DrawUVCoverage.region`), a colour grade on one UV island
:raw-html:`<br />` :raw-html:`<br />`

The region is asked for at the texture's size when the filter runs. An empty region, or one of the wrong size,
leaves the texture as it is -- no region found is better than an edit of the whole texture. A change the inner
filter makes to the texture's gamma applies to the whole texture

Parameters
----------
filter: Optional[:class:`CppBaseTexFilter`]
    The filter run on the region :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

region: Optional[Callable[[:class:`int`, :class:`int`], List[:class:`bool`]]]
    The region of a texture of the given width and height: for each texel, row by row, whether it is edited
    :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``
    )doc")
        .def(py::init<std::shared_ptr<AGRC::BaseTexFilter>, AGRC::RegionFilter::Region>(),
             py::arg("filter") = nullptr, py::arg("region") = nullptr)
        .def_readwrite("filter", &AGRC::RegionFilter::filter, py::doc("Optional[:class:`CppBaseTexFilter`]: The filter run on the region"))
        .def_readwrite("region", &AGRC::RegionFilter::region,
            py::doc("Optional[Callable[[:class:`int`, :class:`int`], List[:class:`bool`]]]: The region of a texture of the given width and height"))
        .def("transform", [](AGRC::RegionFilter &self, py::object texFileObj) {
            AGRC::TextureFile &texFile = syncTextureFileFromImg(texFileObj);
            self.transform(texFile);
            syncTextureFileToImg(texFileObj);
        }, py::arg("texFile"), py::doc(R"doc(
Runs the filter on the region of 'texFile'

Parameters
----------
texFile: :class:`CppTextureFile`
    The texture to be edited
        )doc"));
}


void initCppGuidedScaleFilter(pybind11::module_ &m) {
    py::class_<AGRC::GuidedScaleFilter, AGRC::BaseTexFilter, py::smart_holder>(m, "GuidedScaleFilter", R"doc(
This class inherits from :class:`CppBaseTexFilter`

Scales the colour of every pixel by a factor another texture -- the GUIDE -- chooses: the guide's channel at the same
UV (nearest texel, the two textures may differ in size) picks one of 256 RGB factors. What a texel IS comes from the
guide, never from its own colour: a material-code map says which material a diffuse texel paints, a normal map's
alpha which shading band it sits in :raw-html:`<br />` :raw-html:`<br />`

With :attr:`linear` the factor applies to the colour decoded from sRGB (2.2) when the texture is stored sRGB, and
the result is encoded back. Results are rounded and clamped to 0-255. :attr:`offsets` then adds to each channel, alpha
included, of the value a shader reads (decoded, where stored sRGB). A guide that is not there (:attr:`guide` empty, or a file that does not open) leaves the
texture as it is

Parameters
----------
guide: :class:`str`
    The guide texture's file :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``""``

channel: :class:`int`
    The guide's channel that chooses the factor, 0 (R) to 3 (A) :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``0``

factors: List[Tuple[:class:`float`, :class:`float`, :class:`float`]]
    The RGB factor for each value of the guide's channel: 256 entries, or empty to leave every texel :raw-html:`<br />` :raw-html:`<br />`

    **Default**: empty

read: :class:`ChannelMapFilter.Read`
    How the guide's channel is read :raw-html:`<br />` :raw-html:`<br />`

    **Default**: :attr:`ChannelMapFilter.Read.Raw`

linear: :class:`bool`
    Whether to scale the colour decoded from sRGB, for a texture stored sRGB :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

offsets: List[Tuple[:class:`float`, :class:`float`, :class:`float`, :class:`float`]]
    The RGBA amount added after the factor, in 255ths, for each value of the guide's channel: 256 entries, or empty to add nothing :raw-html:`<br />` :raw-html:`<br />`

    **Default**: empty

opaqueOffsets: List[Tuple[:class:`float`, :class:`float`, :class:`float`, :class:`float`]]
    The amounts of a texel whose alpha ('opacity's) is 128 or more, in place of 'offsets': 256 entries, or empty for 'offsets' on every texel.
    For a guide whose value names two materials and a texture whose alpha says which of them a texel is :raw-html:`<br />` :raw-html:`<br />`

    **Default**: empty

opacity: :class:`str`
    The file of the texture whose alpha chooses between 'offsets' and 'opaqueOffsets', at the same UV. Empty, or a file that does
    not open: the edited texture's own :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``""``
    )doc")
        .def(py::init([](std::string guide, int channel, std::vector<std::array<double, 3>> factors,
                         AGRC::ChannelMapFilter::Read read, bool linear, std::vector<std::array<double, 4>> offsets,
                         std::vector<std::array<double, 4>> opaqueOffsets, std::string opacity) {
            AGRC::GuidedScaleFilter filter;
            filter.guide = std::move(guide);
            filter.channel = channel;
            filter.factors = std::move(factors);
            filter.read = read;
            filter.linear = linear;
            filter.offsets = std::move(offsets);
            filter.opaqueOffsets = std::move(opaqueOffsets);
            filter.opacity = std::move(opacity);
            return filter;
        }), py::arg("guide") = "", py::arg("channel") = 0, py::arg("factors") = std::vector<std::array<double, 3>>{},
            py::arg("read") = AGRC::ChannelMapFilter::Read::Raw, py::arg("linear") = false,
            py::arg("offsets") = std::vector<std::array<double, 4>>{}, py::arg("opaqueOffsets") = std::vector<std::array<double, 4>>{},
            py::arg("opacity") = "")
        .def_static("byMaterial", &AGRC::GuidedScaleFilter::byMaterial, py::arg("amounts"), py::doc(R"doc(
A filter whose guide is a WuWa material code map (:meth:`ChannelMapFilter.codeMap`): each texel gets the amount of its
material, the map's second one where the texel's alpha (:attr:`opacity`'s) says so and the map has one

Parameters
----------
amounts: List[Tuple[:class:`float`, :class:`float`, :class:`float`, :class:`float`]]
    The RGBA amount of each of the 16 material numbers, in 255ths

Returns
-------
:class:`GuidedScaleFilter`
    The filter, its guide still empty
            )doc"))
        .def_readwrite("guide", &AGRC::GuidedScaleFilter::guide, py::doc(":class:`str`: The guide texture's file"))
        .def_readwrite("channel", &AGRC::GuidedScaleFilter::channel,
            py::doc(":class:`int`: The guide's channel that chooses the factor: 0 (R) to 3 (A)"))
        .def_readwrite("factors", &AGRC::GuidedScaleFilter::factors,
            py::doc("List[Tuple[:class:`float`, :class:`float`, :class:`float`]]: The RGB factor for each value of the guide's channel: 256 entries, or empty to leave every texel"))
        .def_readwrite("read", &AGRC::GuidedScaleFilter::read,
            py::doc(":class:`ChannelMapFilter.Read`: How the guide's channel is read"))
        .def_readwrite("linear", &AGRC::GuidedScaleFilter::linear,
            py::doc(":class:`bool`: Whether to scale the colour decoded from sRGB, for a texture stored sRGB"))
        .def_readwrite("offsets", &AGRC::GuidedScaleFilter::offsets,
            py::doc("List[Tuple[:class:`float`, :class:`float`, :class:`float`, :class:`float`]]: The RGBA amount added after the factor, in 255ths, for each value of the guide's channel: 256 entries, or empty to add nothing"))
        .def_readwrite("opaqueOffsets", &AGRC::GuidedScaleFilter::opaqueOffsets,
            py::doc("List[Tuple[:class:`float`, :class:`float`, :class:`float`, :class:`float`]]: The amounts of a texel whose alpha (:attr:`opacity`'s) is 128 or more, in place of :attr:`offsets`: 256 entries, or empty for :attr:`offsets` on every texel"))
        .def_readwrite("opacity", &AGRC::GuidedScaleFilter::opacity,
            py::doc(":class:`str`: The file of the texture whose alpha chooses between :attr:`offsets` and :attr:`opaqueOffsets`; empty: the edited texture's own"))
        .def("transform", [](AGRC::GuidedScaleFilter &self, py::object texFileObj) {
            AGRC::TextureFile &texFile = syncTextureFileFromImg(texFileObj);
            self.transform(texFile);
            syncTextureFileToImg(texFileObj);
        }, py::arg("texFile"), py::doc(R"doc(
Scales the colour of 'texFile' by the guide

Parameters
----------
texFile: :class:`CppTextureFile`
    The texture to be edited
        )doc"));
}


void initCppCoolGlowFilter(pybind11::module_ &m) {
    py::class_<AGRC::CoolGlowFilter, AGRC::BaseTexFilter, py::smart_holder>(m, "CoolGlowFilter", R"doc(
This class inherits from :class:`CppBaseTexFilter`

Turns each GLOW painted in a COOL colour into an ordinary lit texel: its alpha is cleared and the brightness the glow gave
it is baked into its colour :raw-html:`<br />` :raw-html:`<br />`

For a diffuse whose alpha a GI shader reads as a glow (an alpha above :attr:`glowAlpha`), moved onto a shader that tints
every glow a warm colour of its own -- where a blue glow would come out green or dark red, and a warm one barely changes.
A texel is a cool glow when its alpha is above :attr:`glowAlpha` and either it is brighter than :attr:`brightPeak` (its
largest channel) with blue above red, or brighter than :attr:`darkFloor` and distinctly blue: blue at least
:attr:`darkMargin` above both red and green. A texel no brighter than :attr:`darkFloor` is black whatever its hue, and
keeps its alpha :raw-html:`<br />` :raw-html:`<br />`

A cleared texel's colour is multiplied by a gain that is :attr:`gain` on a texel whose largest channel is at most
:attr:`gainFull` and tapers linearly to 1 at :attr:`gainTop` and above -- a bright blue multiplied clips to cyan. Results
are rounded and clamped to 0-255

Parameters
----------
glowAlpha: :class:`int`
    A texel whose alpha is above this is a glow :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``200``

brightPeak: :class:`int`
    A glow whose largest channel is above this is cool when blue is above red :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``60``

darkFloor: :class:`int`
    A glow whose largest channel is at most this is black, whatever its hue :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``10``

darkMargin: :class:`int`
    A darker glow is cool when blue is this far above both red and green :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``12``

gain: :class:`float`
    The gain on a cleared texel at most :attr:`gainFull` bright :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``2.2``

gainFull: :class:`float`
    A cleared texel this bright (its largest channel) or darker takes the whole :attr:`gain` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``64``

gainTop: :class:`float`
    A cleared texel this bright or brighter takes no gain :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``192``
    )doc")
        .def(py::init([](int glowAlpha, int brightPeak, int darkFloor, int darkMargin, double gain, double gainFull, double gainTop) {
            AGRC::CoolGlowFilter filter;
            filter.glowAlpha = glowAlpha;
            filter.brightPeak = brightPeak;
            filter.darkFloor = darkFloor;
            filter.darkMargin = darkMargin;
            filter.gain = gain;
            filter.gainFull = gainFull;
            filter.gainTop = gainTop;
            return filter;
        }), py::arg("glowAlpha") = 200, py::arg("brightPeak") = 60, py::arg("darkFloor") = 10, py::arg("darkMargin") = 12,
            py::arg("gain") = 2.2, py::arg("gainFull") = 64.0, py::arg("gainTop") = 192.0)
        .def_readwrite("glowAlpha", &AGRC::CoolGlowFilter::glowAlpha, py::doc(":class:`int`: A texel whose alpha is above this is a glow"))
        .def_readwrite("brightPeak", &AGRC::CoolGlowFilter::brightPeak,
            py::doc(":class:`int`: A glow whose largest channel is above this is cool when blue is above red"))
        .def_readwrite("darkFloor", &AGRC::CoolGlowFilter::darkFloor,
            py::doc(":class:`int`: A glow whose largest channel is at most this is black, whatever its hue"))
        .def_readwrite("darkMargin", &AGRC::CoolGlowFilter::darkMargin,
            py::doc(":class:`int`: A darker glow is cool when blue is this far above both red and green"))
        .def_readwrite("gain", &AGRC::CoolGlowFilter::gain, py::doc(":class:`float`: The gain on a cleared texel at most :attr:`gainFull` bright"))
        .def_readwrite("gainFull", &AGRC::CoolGlowFilter::gainFull,
            py::doc(":class:`float`: A cleared texel this bright (its largest channel) or darker takes the whole :attr:`gain`"))
        .def_readwrite("gainTop", &AGRC::CoolGlowFilter::gainTop, py::doc(":class:`float`: A cleared texel this bright or brighter takes no gain"))
        .def("transform", [](AGRC::CoolGlowFilter &self, py::object texFileObj) {
            AGRC::TextureFile &texFile = syncTextureFileFromImg(texFileObj);
            self.transform(texFile);
            syncTextureFileToImg(texFileObj);
        }, py::arg("texFile"), py::doc(R"doc(
Clears each cool glow of 'texFile', its brightness baked into its colour

Parameters
----------
texFile: :class:`CppTextureFile`
    The texture to be edited
        )doc"));
}
