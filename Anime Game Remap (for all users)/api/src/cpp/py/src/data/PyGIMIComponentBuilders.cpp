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

#include "PyGIMIComponentBuilders.h"

#include <string>
#include <utility>
#include <vector>

#include <pybind11/functional.h>
#include <pybind11/stl.h>

#include "PyGIMICharBuilders.h"         // PyIniParseFactory / PyIniFixFactory, the same wrappers
                                        // CppStrategyOverrides recognises
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixData/GIMIComponentFixer.h"
#include "AGRemapCore/data/IniFixData/SideMeshes.h"
#include "AGRemapCore/data/IniFixData/TexFxLayout.h"

// TexEditor::Filter is std::function<void(TextureFile&)>, and pybind11/functional.h needs the
// COMPLETE type to decide how to convert it -- see PyGIMICharBuilders.cpp's identical note.
#include "AGRemapCore/model/files/TextureFile.h"
#include "../tools/PyRefFunction.h"
#include "../model/strategies/texEditors/PyTexEditor.h"   // PyTexFilter


namespace py = pybind11;
namespace AGRC = AGRemapCore;


void initCppGIMIComponentBuilders(pybind11::module_ &m) {
    // ------------------------------------------------------------------- TexFx's per-layout calls
    py::class_<AGRC::TexFxLayout>(m, "TexFxLayout", R"doc(
Which of `TexFx`_'s per-layout sub-commands a remapped part calls

TexFx has one entry point per shader layout: ``.0`` for a part with no normal map, ``.1`` for one whose normal map sits at
``ps-t0`` (``T.0`` / ``T.1``, ``Transparency.0`` / ``.1``, ``TN.0`` / ``.1``, ``C.0`` / ``.1`` and the rest). A mod's call
names its OWN character's layout, so a remap that moves a part between layouts moves the call too. The unsuffixed names
are TexFx's own aliases: ``T``, ``Transparency``, ``C`` and ``Component`` mean ``.0``, the Natlan families ``TN``,
``TNat``, ``TransparencyNatlan``, ``CN``, ``CNat`` and ``ComponentNatlan`` mean ``.1``

Examples
--------
Every TexFx call of a part moved onto the layout with no normal map, one :class:`RegNewVals` per family:

.. code-block:: python
    :linenos:

    import FixRaidenBoss2 as FRB

    switches = [FRB.RegNewVals({"run": FRB.ReplaceIf(call, lambda value, modType, call = call:
                                                     FRB.TexFxLayout.retarget(value, False) == call)})
                for call in FRB.TexFxLayout.calls(False)]
    )doc")
        .def_static("retarget", &AGRC::TexFxLayout::retarget, py::arg("value"), py::arg("normalMap"), py::doc(R"doc(
The same family's call for the given layout, or ``None`` when ``value`` is not one of TexFx's per-layout sub-commands or
already names that layout. Case-insensitive, as 3DMigoto matches a path

Parameters
----------
value: :class:`str`
    A ``run =`` value

normalMap: :class:`bool`
    Whether the layout is the one with a normal map at ``ps-t0``

Returns
-------
Optional[:class:`str`]
    The call for that layout
        )doc"))
        .def_static("isCall", &AGRC::TexFxLayout::isCall, py::arg("value"), py::doc(R"doc(
Whether a ``run =`` value calls one of TexFx's command lists: the value, stripped, is :attr:`IniKeywords.TexFxFolder`, a
``\`` and a command list's name, matched without regard to case, as 3DMigoto matches a command list's path

Parameters
----------
value: :class:`str`
    The ``run =`` value

Returns
-------
:class:`bool`
    Whether it calls TexFx
        )doc"))
        .def_static("calls", &AGRC::TexFxLayout::calls, py::arg("normalMap"), py::doc(R"doc(
Every family's call for the given layout, in TexFx's order

Parameters
----------
normalMap: :class:`bool`
    Whether the layout is the one with a normal map at ``ps-t0``

Returns
-------
List[:class:`str`]
    ``T.0``, ``Transparency.0``, ... or ``T.1``, ``Transparency.1``, ..., each under TexFx's command list folder
        )doc"))
        .def_static("switches", [](bool normalMap) {
            py::list result;
            for (auto& edit : AGRC::TexFxLayout::switches(normalMap)) {
                result.append(py::cast(std::move(edit)));
            }
            return result;
        }, py::arg("normalMap"), py::doc(R"doc(
The register edits that move every TexFx call in a part onto the given layout's variant -- one :class:`RegNewVals` per
family, each rewriting only the calls :meth:`retarget` would

Parameters
----------
normalMap: :class:`bool`
    Whether the layout is the one with a normal map at ``ps-t0``

Returns
-------
List[:class:`RegNewVals`]
    The edits, in TexFx's order
        )doc"));

    // ------------------------------------------------------------------- side meshes, both templates
    py::class_<AGRC::SideMeshes>(m, "SideMeshes", R"doc(
A mod's sections on the SOURCE character's side meshes (its own draws that are no mod object -- the face, the
head-upper), written again on the TARGET's. Both multi-component templates use it: see
:attr:`GIMIComponentFixerConfig.sideMeshes` and :attr:`GIMIClassicFixer.Table.sideMeshes`
    )doc")
        .def_static("build", &AGRC::SideMeshes::build, py::arg("fileTxt"), py::arg("hashes"), py::arg("srcName"),
                    py::arg("fromVersion"), py::arg("types"), py::arg("targetName"), py::arg("toVersion"), py::doc(R"doc(
The re-issued sections: each section of ``fileTxt`` whose ``hash`` is one of the SOURCE's side meshes of a type in
``types``, its body copied and its ``hash`` replaced by the TARGET's of the same type, renamed with the target's
name and the Remap keyword. A mesh both characters share is left to the mod's own section

Parameters
----------
fileTxt: :class:`str`
    The mod's ``.ini`` text

hashes: :class:`Hashes`
    The hash table both characters' side meshes are filed in

srcName: :class:`str`
    The source's mod type name

fromVersion: Optional[:class:`Version`]
    The version the mod is written for, ``None`` for the latest

types: List[:class:`str`]
    The side-mesh hash types, eg. ``["ib_face", "ib_headupper"]``

targetName: :class:`str`
    The name the target's side-mesh rows are filed under

toVersion: Optional[:class:`Version`]
    The version the fix is for, ``None`` for the latest

Returns
-------
:class:`str`
    The sections with a leading comment, or an empty string
        )doc"));

    // ------------------------------------------------------------------- the component fixer config
    // The FORWARD template: a classic-shape mod onto a skin of several components. Bound so a new pair
    // can be prototyped as a config handed to the same factory its compiled row will call, exactly as
    // the merge template above is (bound 2026-09-23, for Charlotte -> CharlotteHurlock).
    py::class_<AGRC::GIMIComponentFixerConfig> componentConfig(m, "GIMIComponentFixerConfig", R"doc(
What one remap onto a skin of SEVERAL COMPONENTS does differently, for :func:`makeGIMIComponentFixer`

A classic GIMI character is one mesh with one vertex-group numbering. A skin like ``YelanTranquil``
is a ``Body``, a ``Bang`` and an ``Eye``, each with its own buffers, hashes and vertex groups, so a
classic mod remapped onto it has to be SPLIT into one set of buffers per component and drawn through
each component's draw slot. The library does it with one fixer PER TARGET COMPONENT, each built from
this same config by :func:`makeGIMIComponentFixer`
    )doc");

    py::enum_<AGRC::GIMIComponentFixerConfig::SourceLayout>(componentConfig, "SourceLayout", R"doc(
Which texture layout the SOURCE mod's object sections bind
    )doc")
        .value("Plain", AGRC::GIMIComponentFixerConfig::SourceLayout::Plain,
               "``ps-t0`` diffuse, ``ps-t1`` light map: shifted up onto a normal-map slot, with a flat normal map created")
        .value("NormalMap", AGRC::GIMIComponentFixerConfig::SourceLayout::NormalMap,
               "``ps-t0`` normal map, ``ps-t1`` diffuse, ``ps-t2`` light map: already what a normal-map slot reads, passed through")
        .value("Detect", AGRC::GIMIComponentFixerConfig::SourceLayout::Detect,
               "per object: the normal-map layout when its section binds ``ps-t2``, the plain one otherwise");

    py::class_<AGRC::GIMIComponentFixerConfig::Component>(componentConfig, "Component", R"doc(
One component of the TARGET skin, and how the mod is drawn through it
    )doc")
        .def(py::init<>())
        .def_readwrite("name", &AGRC::GIMIComponentFixerConfig::Component::name,
                        py::doc(":class:`str`: The component's name, as the vertex-group table's component column spells it, eg. ``Body``"))
        .def_readwrite("modTypeName", &AGRC::GIMIComponentFixerConfig::Component::modTypeName,
                        py::doc(":class:`str`: The mod type standing for this component as a fix TARGET, eg. ``YelanTranquilBody``"))
        .def_readwrite("slot", &AGRC::GIMIComponentFixerConfig::Component::slot,
                        py::doc(":class:`str`: The target draw slot the mod is drawn through, eg. ``A``"))
        .def_readwrite("slotIndex", &AGRC::GIMIComponentFixerConfig::Component::slotIndex, py::doc(R"doc(
:class:`str`: The slot's ``match_first_index`` on the target, as a literal, eg. ``"0"``

Held here rather than in :class:`Indices`: a reverse lookup searches only the newest version bucket
holding a value, so a slot filed as ``"0"`` at 5.7 would take index 0 from every classic character's head.
Empty falls back to the table
        )doc"))
        .def_readwrite("slotIndices", &AGRC::GIMIComponentFixerConfig::Component::slotIndices, py::doc(R"doc(
Every draw slot of this TARGET component, by ``match_first_index`` (eg. ``["0", "46620", "71025"]``), or empty

The slots no drawn source object is routed to -- and every slot of a component the mod draws nothing onto -- get
the TexFx guard :attr:`GIMIComponentFixerConfig.unremappedSlots` writes, read off the result rather than kept by
hand. Added to that field, never replacing it. **Default**: empty

:type: List[:class:`str`]
)doc"))
        .def_readwrite("objSlotIndices", &AGRC::GIMIComponentFixerConfig::Component::objSlotIndices, py::doc(R"doc(
List[Tuple[:class:`str`, :class:`str`]]: Per SOURCE object, the ``match_first_index`` of the slot it is
drawn through instead of :attr:`slotIndex`, eg. ``[("body", "53529")]``. A skin's slots draw on
different shaders, and a source object is shaded right only by a slot drawn on a shader like its own.
**Default**: empty
        )doc"))
        .def_readwrite("claimShare", &AGRC::GIMIComponentFixerConfig::Component::claimShare, py::doc(R"doc(
:class:`float`: For a cut component, the least share of a vertex's weight on this component's groups
for it to claim the vertex (``0`` to ``1``) -- a coat that should take only its hanging tails, not the
back panel they blend into, sets a high one and the seam moves to where the weights are clean. See
:attr:`VGComponentSpec.claimShare`. **Default**: ``0``, the plain majority
        )doc"))
        .def_readwrite("overlapRings", &AGRC::GIMIComponentFixerConfig::Component::overlapRings, py::doc(R"doc(
:class:`int`: For a cut component, how many rings of its neighbours' triangles it draws as well, past its
own edge -- a seam that opens when the skin poses is then covered by the other side's copy. Ownership is
unchanged. See :attr:`VGComponentSpec.overlapRings`. **Default**: ``0``
        )doc"))
        .def_readwrite("innerOutlineObjs", &AGRC::GIMIComponentFixerConfig::Component::innerOutlineObjs, py::doc(R"doc(
List[:class:`str`]: The SOURCE objects (lowercase, eg. ``"head"``) whose INNER layers draw no outline on this
component --- the faces turned in towards the head, or covered by another layer, get vertex colour alpha 0. For hair
of close two-sided sheets, whose inner outline shows through as dark shards on a skin whose outline sits further out.
Needs the component's ``Position.buf``. Empty by default
        )doc"))
        .def_readwrite("innerOutlineReach", &AGRC::GIMIComponentFixerConfig::Component::innerOutlineReach, py::doc(R"doc(
float: How far along its normal a vertex looks for a covering layer, in model units. ``0.1`` by default
        )doc"))
        .def_readwrite("innerOutlineFacingAxis", &AGRC::GIMIComponentFixerConfig::Component::innerOutlineFacingAxis, py::doc(R"doc(
bool: Whether a face turned in towards the vertical axis through the objects' centre is inner too. ``True`` by default
        )doc"))
        .def_readwrite("splitGroups", &AGRC::GIMIComponentFixerConfig::Component::splitGroups, py::doc(R"doc(
Dict[:class:`int`, List[Tuple[:class:`int`, :class:`float`]]]: Source groups whose weight this component SHARES
among several of its bones, as ``{source group: [(bone, share), ...]}`` --- see
:attr:`VGComponentSpec.splitGroups`. Empty by default
        )doc"))
        .def_readwrite("mirroredObjs", &AGRC::GIMIComponentFixerConfig::Component::mirroredObjs, py::doc(R"doc(
List[:class:`str`]: The SOURCE objects (lowercase) whose triangles get a MIRRORED INNER LAYER on this component,
for single-layer cloth whose back faces the target's shader does not shade as cloth --- see
:attr:`VGComponentSpec.mirroredIbs`. Cut components only; empty by default
        )doc"))
        .def_readwrite("mirrorOffset", &AGRC::GIMIComponentFixerConfig::Component::mirrorOffset,
                       py::doc(":class:`float`: How far inside the surface the mirrored layer sits, in model units --- ``0.005`` by default: at 1 mm it z-fought the surface from outside"))
        .def_readwrite("mirrorBackUV", &AGRC::GIMIComponentFixerConfig::Component::mirrorBackUV, py::doc(R"doc(
:class:`bool`: Whether the :attr:`mirroredObjs` layer reads the source's back-face UVs (``TEXCOORD1``) where it has them
--- a two-sided cloth shader textures its back faces that way (Lumine10's starry skirt lining). ``False`` by default
        )doc"))
        .def_readwrite("mirrorBackedReach", &AGRC::GIMIComponentFixerConfig::Component::mirrorBackedReach, py::doc(R"doc(
:class:`float`: How far behind a :attr:`mirroredObjs` triangle a layer of the mod facing the other way makes its twin
unneeded, in model units --- a coat with its own lining otherwise shows its twins as flat grey polygons through it. See
:attr:`VGComponentSpec.mirrorBackedReach`. ``0`` (the default) mirrors every triangle
        )doc"))
        .def_readwrite("texFxBlend", &AGRC::GIMIComponentFixerConfig::Component::texFxBlend, py::doc(R"doc(
:class:`float`: For a component whose mod's TexFx is dropped (:attr:`dropTexFx`): the opacity, 0 to 1, its
SEE-THROUGH draws are blended at instead --- ``0`` (the default) leaves them opaque

A ``drawindexed`` range of an object whose section binds a TexFx mask at ``ps-t69`` is see-through when most
of its vertices sit on a mask code of 1-254 (TexFx's own legend, on the red channel). Such a range is drawn
through a ``CustomShader`` of its own that blends only the G-buffer's colour target, keeping the game's
shaders
        )doc"))
        .def_readwrite("dropTexFx", &AGRC::GIMIComponentFixerConfig::Component::dropTexFx, py::doc(R"doc(
:class:`bool`: Whether this component's remapped sections drop the mod's TexFx transparency (``ps-t69`` /
``ps-t70`` and every ``run = CommandList\TexFx\...``) -- for a slot whose shader TexFx does not
recognise, where the transparency texture blanks the part out entirely instead of fading it. The part
then draws opaque. **Default**: ``False``
        )doc"))
        .def_readwrite("standIns", &AGRC::GIMIComponentFixerConfig::Component::standIns, py::doc(R"doc(
Dict[:class:`int`, :class:`int`]: For a cut component, source groups it does not own, each to the bone
of this component that stands in for it -- so a vertex on a seam keeps that weight instead of dropping
it. A group the component's own row maps is ignored. **Default**: ``{}``
        )doc"))
        .def_readwrite("negativeIndex", &AGRC::GIMIComponentFixerConfig::Component::negativeIndex, py::doc(R"doc(
:class:`bool`: ``True`` for the negative-index split (the component draws the whole mod, with every
other component's bones as sentinels), ``False`` for the graph cut. **Default**: ``False``
        )doc"))
        .def_readwrite("normalMap", &AGRC::GIMIComponentFixerConfig::Component::normalMap, py::doc(R"doc(
:class:`bool`: Whether the slot's shader reads the normal-map layout under ``ORFix`` (``False``: the
plain layout under ``NNFix``, where a mod object on the normal-map layout has its normal map dropped
and its diffuse and light map moved down). **Default**: ``True``
        )doc"))
        .def_readwrite("face", &AGRC::GIMIComponentFixerConfig::Component::face,
                        py::doc(":class:`bool`: Whether this component's fix carries the face graph --- exactly one should. **Default**: ``False``"))
        .def_readwrite("texcoordStride", &AGRC::GIMIComponentFixerConfig::Component::texcoordStride, py::doc(R"doc(
:class:`int`: The TARGET component's Texcoord stride, or ``0`` to keep the mod's own

The mod's buffer is zero-padded or truncated at the END (where ``TEXCOORD1`` sits) to this width.
**Default**: ``0``
        )doc"))
        .def_readwrite("positionOffset", &AGRC::GIMIComponentFixerConfig::Component::positionOffset, py::doc(R"doc(
List[:class:`float`]: A model-space translation ``[x, y, z]`` added to every vertex position written
for this component, or all zeros to keep the mod's own

A mod's vertices are in its SOURCE's bind pose. A part that must sit inside something the GAME draws
-- the eyes in a face mesh neither mod carries -- cannot be off by the difference: measure it by
differencing the target component's own Position buffer against this fix's output for the identity
mod. **Default**: ``[0, 0, 0]``
        )doc"))
        .def_readwrite("positionOffsetFade", &AGRC::GIMIComponentFixerConfig::Component::positionOffsetFade, py::doc(R"doc(
List[:class:`float`]: The ``y`` range over which :attr:`positionOffset` fades to nothing --- full at or
below ``[0]``, none at or above ``[1]``, linear between. ``[0, 0]`` (the default) is no fade: every
vertex takes the whole offset

**A character and a skin of different HEIGHT cannot be matched by a rigid translation.** Lifting a mod
so its soles meet the target's ground lifts its head too, and the GAME draws the FACE at its own fixed
place for any mod that carries no face mesh --- Citlali's sole sits 4.5 cm below CitlaliWhisperofStars'
and her head only 1 cm above, so a whole-model lift put the feet right and left the face 4.5 cm below
the head. Fading it out by the height of the face anchors the head where the game's face is and takes
the difference up through the body, which is where two models of one character actually differ. Set
``[0]`` to the source's sole and ``[1]`` just above its eyes.

This is a DEFORMATION, not a translation: right where the models differ in height, wrong where they
differ by an ORIGIN (Xiangling and XianglingCheer), which needs the whole model moved and no fade.
**Default**: ``[0, 0]``
        )doc"))
        .def_readwrite("offsetOnlyWithGameFace", &AGRC::GIMIComponentFixerConfig::Component::offsetOnlyWithGameFace, py::doc(R"doc(
:class:`bool`: Whether :attr:`positionOffset` applies only while the mod draws with the GAME's face

A mod that hides the game's face (``handling = skip`` on the source's face diffuse hash) draws its own
inside its head mesh, and its eyes are placed for that face: shifting them drops them below it. Read
per ``.ini`` file. **Default**: ``False``, the offset always applies
        )doc"))
        .def_readwrite("slotRegisters", &AGRC::GIMIComponentFixerConfig::Component::slotRegisters, py::doc(R"doc(
List[:class:`str`]: Every ``ps-t`` register the TARGET's own slot binds, or empty to leave the
registers alone

A remapped section may bind only these: a register beyond them means something else to the target's
shader, which its own mods leave to the GAME. Read them off the target's identity mod
        )doc"));

    componentConfig
        .def(py::init<>())
        .def_readwrite("targetSkin", &AGRC::GIMIComponentFixerConfig::targetSkin,
                        py::doc(":class:`str`: The target skin's name in the vertex-group table, eg. ``YelanTranquil``"))
        .def_readwrite("drawnObjs", &AGRC::GIMIComponentFixerConfig::drawnObjs,
                        py::doc("List[:class:`str`]: The SOURCE's drawn objects, lowercase, in draw order --- must match the parser's"))
        .def_readwrite("components", &AGRC::GIMIComponentFixerConfig::components,
                        py::doc("List[:class:`GIMIComponentFixerConfig.Component`]: Every component of the target, whichever one a fixer is for --- the split is joint"))
        .def_readwrite("hiddenComponents", &AGRC::GIMIComponentFixerConfig::hiddenComponents, py::doc(R"doc(
List[:class:`str`]: The TARGET components nothing is remapped onto, by mod type name --- their own
draw is suppressed, since a component the mod does not reach still draws the skin's own geometry
        )doc"))
        .def_readwrite("unremappedSlots", &AGRC::GIMIComponentFixerConfig::unremappedSlots, py::doc(R"doc(
List[Tuple[:class:`str`, List[:class:`str`]]]: The skin's draw SLOTS nothing is remapped onto, as
``(component mod type name, [match_first_index, ...])``

Each withdraws a pending `TexFx`_ request on that slot's draw, which would otherwise be served on a
slot the mod never reaches. Written only when the mod calls TexFx
        )doc"))
        .def_readwrite("sideMeshes", &AGRC::GIMIComponentFixerConfig::sideMeshes, py::doc(R"doc(
List[:class:`str`]: The hash types of the source's SIDE MESHES (its own draws that are no mod object,
eg. ``["ib_face", "ib_headupper"]``)

A mod's section on one of those hashes -- a mask hiding the face with ``ib = null`` -- is written again
on the target's hash of the same type (filed under :attr:`targetSkin`), since the skin draws its own
side meshes under other hashes. A mesh both characters share is left to the mod's own section. Empty
by default
        )doc"))
        // Properties over toTexFilter / toPyRefFunction rather than def_readwrite: pybind11's own
        // conversion of a filter hands it a COPY of the texture, so an edit written in Python would
        // run and save the unedited texture (see the merge config's lightMapEdit above).
        .def_property("diffuseEdits",
            [](const AGRC::GIMIComponentFixerConfig &self) {
                py::list result;
                for (const auto &edit : self.diffuseEdits) {
                    result.append(py::make_tuple(edit.first, fromPyRefFunction<void(AGRC::TextureFile&)>(edit.second)));
                }
                return result;
            },
            [](AGRC::GIMIComponentFixerConfig &self, const std::vector<std::pair<std::string, py::object>> &edits) {
                self.diffuseEdits.clear();
                for (const auto &edit : edits) {
                    self.diffuseEdits.emplace_back(edit.first, toTexFilter(edit.second));
                }
            }, py::doc(R"doc(
List[Tuple[:class:`str`, Callable[[:class:`CppTextureFile`], ``None``]]]: A diffuse edit per SOURCE
object, applied on normal-map slots only --- eg. a head diffuse brought to alpha 1. The edit is handed
the texture itself and edits it in place
            )doc"))
        .def_readwrite("lightMapObjs", &AGRC::GIMIComponentFixerConfig::lightMapObjs, py::doc(R"doc(
List[:class:`str`]: The SOURCE objects :attr:`lightMapEdit` applies to, or empty for every object ---
a band number means a different material on each object
        )doc"))
        .def_readwrite("lightMapPerDiffuse", &AGRC::GIMIComponentFixerConfig::lightMapPerDiffuse, py::doc(R"doc(
:class:`bool`: Whether a light map bound beside several diffuses (eg. a hair colour toggle that swaps only the
diffuse) gets one :attr:`lightMapEdit` per diffuse, each bound where its diffuse is. **Default**: ``False``
        )doc"))
        .def_readwrite("flatNormalSize", &AGRC::GIMIComponentFixerConfig::flatNormalSize,
                        py::doc(":class:`int`: The created normal map's size. **Default**: ``1024``"))
        .def_readwrite("mipmaps", &AGRC::GIMIComponentFixerConfig::mipmaps,
                        py::doc(":class:`bool`: Whether written textures carry a mip chain. **Default**: ``True``"))
        .def_readwrite("compressTextures", &AGRC::GIMIComponentFixerConfig::compressTextures, py::doc(R"doc(
:class:`bool`: Whether edited textures are BC7-compressed --- turn it OFF with a band table, since BC7
moves the alpha a band is read from. **Default**: ``True``
        )doc"))
        .def_readwrite("normaliseVertexColour", &AGRC::GIMIComponentFixerConfig::normaliseVertexColour,
                        py::doc(":class:`bool`: Whether the vertex colour's G and B are set to 128 in the split texcoord. **Default**: ``True``"))
        .def_readwrite("zeroSecondUV", &AGRC::GIMIComponentFixerConfig::zeroSecondUV,
                        py::doc(":class:`bool`: Whether a 20-byte texcoord's second UV set is zeroed. **Default**: ``True``"))
        .def_readwrite("sourceLayout", &AGRC::GIMIComponentFixerConfig::sourceLayout,
                        py::doc(":class:`GIMIComponentFixerConfig.SourceLayout`: The SOURCE mod's texture layout. **Default**: :attr:`GIMIComponentFixerConfig.SourceLayout.Plain`"))
        .def_readwrite("layoutFromOwnFixCall", &AGRC::GIMIComponentFixerConfig::layoutFromOwnFixCall, py::doc(R"doc(
:class:`bool`: Whether :attr:`GIMIComponentFixerConfig.SourceLayout.Detect` reads a section rendering through its own
``NNFix`` (and no ``ORFix``) as the PLAIN layout even when it binds ``ps-t2`` -- ``NNFix`` reads only ``ps-t0`` / ``ps-t1``.
**Default**: ``False``
        )doc"))
        .def_readwrite("texRegsByName", &AGRC::GIMIComponentFixerConfig::texRegsByName, py::doc(R"doc(
:class:`bool`: Whether each drawn object's texture bindings go to the register their resource NAME's role belongs on
(``ps-t0`` diffuse / ``ps-t1`` light map, or ``ps-t0`` normal map / ``ps-t1`` diffuse / ``ps-t2`` light map when a normal
map is among them) before any other texture edit -- for a mod written in the GAME's register order rather than GIMI's.
A binding naming no role stays put. **Default**: ``False``
        )doc"))
        .def_readwrite("faceSwapOnlyFromDiffuseReg", &AGRC::GIMIComponentFixerConfig::faceSwapOnlyFromDiffuseReg, py::doc(R"doc(
:class:`bool`: Whether the face's ``ps-t0`` <-> ``ps-t1`` swap runs only for a mod binding its face
diffuse at ``ps-t0`` (a pre-6.x mod). **Default**: ``False``
        )doc"))
        .def_readwrite("texFxLayoutSwitch", &AGRC::GIMIComponentFixerConfig::texFxLayoutSwitch, py::doc(R"doc(
:class:`bool`: Whether a remapped part's TexFx calls are moved onto the TARGET's layout variant (``.0`` without a normal
map, ``.1`` with one at ``ps-t0``) when its source layout differs --- a mod's call names its own character's layout.
A call already naming the target's layout is kept. ``True`` by default
        )doc"))
        .def_readwrite("fillDrawOnlyWhenUndrawn", &AGRC::GIMIComponentFixerConfig::fillDrawOnlyWhenUndrawn, py::doc(R"doc(
:class:`bool`: Whether a remapped slot section gets ``drawindexed = auto`` only when the mod's own section
draws on no path -- a mod toggling variants of one object on an ``if`` / ``else if`` chain with no ``else``
otherwise draws every variant at once (see :attr:`RegFillMissing.onlyWhenAbsent`). **Default**: ``False``
        )doc"))
        .def_readwrite("copyPreamble", &AGRC::GIMIComponentFixerConfig::copyPreamble,
                        py::doc(":class:`str`: The comment written at the top of each generated `section`_ group"));

    // ------------------------------------------------------------------- the factories
    m.def("makeGIMIComponentFixer", [](const AGRC::GIMIComponentFixerConfig &config, const std::string &component) {
        return PyIniFixFactory{AGRC::makeGIMIComponentFixer(config, component)};
    }, py::arg("config"), py::arg("component"), py::doc(R"doc(
Builds the fixer that remaps a classic-shape GIMI mod onto ONE component of a multi-component skin

The fixer template next to :class:`GIMIClassicFixer` (one mesh onto one mesh, and several components onto one mesh). Called once per component of the
target with the same config, each result registered for that component's own mod type

Parameters
----------
config: :class:`GIMIComponentFixerConfig`
    The pair's config --- the same one for every component

component: :class:`str`
    Which of :attr:`GIMIComponentFixerConfig.components` this fixer is for, by name

Returns
-------
:class:`CppIniFixFactory`
    The factory, for :meth:`CppStrategyOverrides.setFixer`
    )doc"));
}

// The defs whose signatures name a type bound after initCppGIMIComponentBuilders, added after initCppIniFile
// (bindings.cpp): pybind11 bakes a def()'s signature when it is registered. TexFxLayout.calledIn takes a IniFile; the
// config's pushAway, lightMapEdit and flatNormal name VGPushAway, CppTextureFile and CppColour
void initCppGIMIComponentBuildersLate(pybind11::module_ &m) {
    auto component = py::reinterpret_borrow<py::class_<AGRC::GIMIComponentFixerConfig::Component>>(py::type::of<AGRC::GIMIComponentFixerConfig::Component>());
    component
        .def_readwrite("pushAway", &AGRC::GIMIComponentFixerConfig::Component::pushAway, py::doc(R"doc(
List[:class:`VGPushAway`]: Cloth pushed horizontally away from a point on this component, by its weight share on the
push's source groups --- for cloth that clips a limb the target moves differently. Empty by default
        )doc"));

    auto config = py::reinterpret_borrow<py::class_<AGRC::GIMIComponentFixerConfig>>(py::type::of<AGRC::GIMIComponentFixerConfig>());
    config
        .def_property("lightMapEdit",
            [](const AGRC::GIMIComponentFixerConfig &self) {
                return fromPyRefFunction<AGRC::TexEditor::Filter(const std::string&),
                                         py::typing::Optional<PyTexFilter>(const std::string&)>(self.lightMapEdit);
            },
            [](AGRC::GIMIComponentFixerConfig &self, const PyOptionalCallable<py::typing::Optional<PyTexFilter>(const std::string&)> &lightMapEdit) {
                self.lightMapEdit = toPyRefFunction<AGRC::TexEditor::Filter(const std::string&)>(lightMapEdit);
            }, py::doc(R"doc(
Optional[Callable[[:class:`str`], Optional[Callable[[:class:`CppTextureFile`], ``None``]]]]: Builds the
light map edit for one object, closed over that object's diffuse path

A light map's alpha is a material band and the legend is the mod AUTHOR's, so a band is moved by what
the diffuse under the pixel shows. The edit it returns is handed the texture itself and edits it in
place; returning ``None`` leaves that object's light map alone
            )doc"))
        .def_readwrite("flatNormal", &AGRC::GIMIComponentFixerConfig::flatNormal,
                        py::doc(":class:`CppColour`: The flat normal map created for a normal-map slot, sRGB pre-corrected. **Default**: ``(55, 55, 255, 255)``"));

    auto cls = py::reinterpret_borrow<py::class_<AGRC::TexFxLayout>>(py::type::of<AGRC::TexFxLayout>());
    cls
        .def_static("calledIn", &AGRC::TexFxLayout::calledIn, py::arg("ini"), py::doc(R"doc(
Whether the .ini file 'ini' calls `TexFx`_ anywhere: any ``run =`` line of the file's text that :meth:`isCall`. The
whole file, not only what its objects reach: a pending TexFx request is left by any draw

Parameters
----------
ini: :class:`IniFile`
    The .ini file

Returns
-------
:class:`bool`
    Whether it calls TexFx
        )doc"));
}
