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

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "AGRemapCore/constants/WWMINames.h"

namespace py = pybind11;
namespace AGRC = AGRemapCore;


// The names a WWMI fix writes (AGRemapCore::WWMINames), so a Python list spells them as the compiled lists do
void initCppWWMINames(pybind11::module_ &m) {
    py::class_<AGRC::WWMINames>(m, "WWMINames", R"doc(
The names a Wuthering Waves fix reads and writes, beside :class:`IniKeywords`: the rows its parser files, the parts
of the sections and files its fixer names, and the words of its own small syntaxes. One place, so a parser or fixer
built from `Python`_ spells them as the compiled ones do
    )doc")
        .def_property_readonly_static("TextureOverridesRows", [](py::object) { return AGRC::WWMINames::TextureOverridesRows; },
            py::doc(":class:`str`: Each texture override's ``hash``, ``this`` and ``match_priority`` -- rows a WWMI parser files"))
        .def_property_readonly_static("TextureRolesRows", [](py::object) { return AGRC::WWMINames::TextureRolesRows; },
            py::doc(":class:`str`: The texture roles the ``.ini`` states, with their conditions -- rows a WWMI parser files"))
        .def_property_readonly_static("TextureTogglesRows", [](py::object) { return AGRC::WWMINames::TextureTogglesRows; },
            py::doc(":class:`str`: Each texture override's own ``this`` and texture registers, with their branches -- rows a WWMI parser files"))
        .def_property_readonly_static("CarriedRows", [](py::object) { return AGRC::WWMINames::CarriedRows; },
            py::doc(":class:`str`: What a linked ``.ini`` sets on a slot's draw that a fix carries as it is -- rows a WWMI parser files"))
        .def_property_readonly_static("Draw", [](py::object) { return AGRC::WWMINames::Draw; },
            py::doc(":class:`str`: A draw's number in a section or list named after it"))
        .def_property_readonly_static("DrawAfter", [](py::object) { return AGRC::WWMINames::DrawAfter; },
            py::doc(":class:`str`: The list run after a draw, and the variable that latches it"))
        .def_property_readonly_static("Pass", [](py::object) { return AGRC::WWMINames::Pass; },
            py::doc(":class:`str`: A component drawn by another of the target's passes too"))
        .def_property_readonly_static("OffPass", [](py::object) { return AGRC::WWMINames::OffPass; },
            py::doc(":class:`str`: A draw kept off some of a slot's passes"))
        .def_property_readonly_static("Reroute", [](py::object) { return AGRC::WWMINames::Reroute; },
            py::doc(":class:`str`: A draw sent to another slot's pass"))
        .def_property_readonly_static("Overlay", [](py::object) { return AGRC::WWMINames::Overlay; },
            py::doc(":class:`str`: A component's overlay draw"))
        .def_property_readonly_static("Mark", [](py::object) { return AGRC::WWMINames::Mark; },
            py::doc(":class:`str`: A component's mark lines"))
        .def_property_readonly_static("Glow", [](py::object) { return AGRC::WWMINames::Glow; },
            py::doc(":class:`str`: The glow list a linked ``.ini``'s lines are carried into"))
        .def_property_readonly_static("Carried", [](py::object) { return AGRC::WWMINames::Carried; },
            py::doc(":class:`str`: A file a linked ``.ini`` binds, carried into a resource of the fix's own"))
        .def_property_readonly_static("Latch", [](py::object) { return AGRC::WWMINames::Latch; },
            py::doc(":class:`str`: The suffix of the variable that runs something once a frame"))
        .def_property_readonly_static("MergeWindowList", [](py::object) { return AGRC::WWMINames::MergeWindowList; },
            py::doc(":class:`str`: The list that merges the target's skeleton windows (a target past 256 bones)"))
        .def_property_readonly_static("ShapeKeyZero", [](py::object) { return AGRC::WWMINames::ShapeKeyZero; },
            py::doc(":class:`str`: The resource of zero shape-key offsets a fix binds"))
        .def_property_readonly_static("GameSuffix", [](py::object) { return AGRC::WWMINames::GameSuffix; },
            py::doc(":class:`str`: The suffix of a resource that binds the source's game texture"))
        .def_property_readonly_static("TexcoordNoNaN", [](py::object) { return AGRC::WWMINames::TexcoordNoNaN; },
            py::doc(":class:`str`: The texcoord buffer a fix writes with no ``NaN``"))
        .def_property_readonly_static("RemapMergedSkeletonList", [](py::object) { return AGRC::WWMINames::RemapMergedSkeletonList; },
                                      py::doc(":class:`str`: The fix's list that remaps the merged skeleton into the target's numbering, once a frame"))
        .def_property_readonly_static("MergeSkeletonList", [](py::object) { return AGRC::WWMINames::MergeSkeletonList; },
                                      py::doc(":class:`str`: The list a hidden slot's section runs to merge its bones into the skeleton"))
        .def_property_readonly_static("ShaderOverridePass", [](py::object) { return AGRC::WWMINames::ShaderOverridePass; },
                                      py::doc(":class:`str`: The prefix of the ``[ShaderOverride...]`` that tags one of the target's passes with a ``filter_index``"))
        .def_property_readonly_static("OwnMeshSkin", [](py::object) { return AGRC::WWMINames::OwnMeshSkin; },
                                      py::doc(":class:`str`: The resource of a part drawn from mesh files of its own: its blend, remapped"))
        .def_property_readonly_static("OwnMeshBlend", [](py::object) { return AGRC::WWMINames::OwnMeshBlend; },
                                      py::doc(":class:`str`: The file that remapped blend is written to (``<target>Remap<OwnMeshBlend><component>.buf``)"))
        .def_property_readonly_static("RabbitFXPin", [](py::object) { return AGRC::WWMINames::RabbitFXPin; },
                                      py::doc(":class:`str`: The list that pins RabbitFX's routing flags on a component's passes"))
        .def_property_readonly_static("Stash", [](py::object) { return AGRC::WWMINames::Stash; },
                                      py::doc(":class:`str`: The resource a register of the target's is parked in while one of the source's shaders draws"))
        .def_property_readonly_static("ShaderBackup", [](py::object) { return AGRC::WWMINames::ShaderBackup; },
                                      py::doc(":class:`str`: The resource a register's binding is backed up in around a shader draw of the fix's"))
        .def_property_readonly_static("BoneDataFilter", [](py::object) { return AGRC::WWMINames::BoneDataFilter; },
                                      py::doc(":class:`str`: WWMI's marker on the game's bone-data constant buffer (its ``filter_index``)"))
        .def_property_readonly_static("MergedSkeletonStep", [](py::object) { return AGRC::WWMINames::MergedSkeletonStep; },
                                      py::doc(":class:`int`: The size WWMI Tools' template gives a merged skeleton buffer, in float4 slots: 256 bones of three"))
        .def_property_readonly_static("SlotPrefix", [](py::object) { return AGRC::WWMINames::SlotPrefix; },
                                      py::doc(":class:`str`: The prefix of a draw slot's name in the library's tables and a fix's mod objects: ``component3``"))
        .def_property_readonly_static("OverrideSharedResourcesList", [](py::object) { return AGRC::WWMINames::OverrideSharedResourcesList; },
                                      py::doc(":class:`str`: WWMI Tools' list that binds a mod's shared resources (a list of it per component binds that component's)"))
        .def_property_readonly_static("CleanupSharedResourcesList", [](py::object) { return AGRC::WWMINames::CleanupSharedResourcesList; },
                                      py::doc(":class:`str`: WWMI Tools' list that puts the shared resources back after a mod's draws"))
        .def_property_readonly_static("ShapeKeyStreamStride", [](py::object) { return AGRC::WWMINames::ShapeKeyStreamStride; },
                                      py::doc(":class:`int`: Bytes per vertex of the game's shape-key offset stream (``vb6``), off a frame dump's layout"))
        .def_property_readonly_static("BoneDataHash", [](py::object) { return AGRC::WWMINames::BoneDataHash; },
                                      py::doc(":class:`str`: The hash type of a character's bone-data constant buffer"))
        .def_property_readonly_static("ShapeKeysHash", [](py::object) { return AGRC::WWMINames::ShapeKeysHash; },
                                      py::doc(":class:`str`: The hash type of a character's shape-key buffer"))
        .def_property_readonly_static("ShapeKeyOffsetsObj", [](py::object) { return AGRC::WWMINames::ShapeKeyOffsetsObj; },
                                      py::doc(":class:`str`: The object the classifier files a mod's shape-key offsets section under"))
        .def_property_readonly_static("ShapeKeyScaleObj", [](py::object) { return AGRC::WWMINames::ShapeKeyScaleObj; },
                                      py::doc(":class:`str`: The object the classifier files a mod's shape-key scale section under"))
        .def_property_readonly_static("BlendRemap", [](py::object) { return AGRC::WWMINames::BlendRemap; },
            py::doc(":class:`str`: The blend remap buffers a fix writes"))
        .def_property_readonly_static("ChecksumNotFound", [](py::object) { return AGRC::WWMINames::ChecksumNotFound; },
            py::doc(":class:`str`: What a shape-key checksum the library cannot look up is written as"))
        .def_property_readonly_static("LiveSuffix", [](py::object) { return AGRC::WWMINames::LiveSuffix; },
            py::doc(":class:`str`: A role's hash the game binds once the texture's mips have streamed in: ``<role>Live``"))
        .def_property_readonly_static("OldSuffix", [](py::object) { return AGRC::WWMINames::OldSuffix; },
            py::doc(":class:`str`: A role's older hash: ``<role>Old``, ``<role>Old2``, ..."));
}
