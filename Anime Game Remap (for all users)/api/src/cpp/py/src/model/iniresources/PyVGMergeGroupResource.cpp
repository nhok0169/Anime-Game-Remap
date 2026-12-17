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

#include "PyVGMergeGroupResource.h"

#include <memory>
#include <utility>
#include <vector>

#include <pybind11/functional.h>
#include <pybind11/stl.h>

#include "../../tools/PyRefFunction.h"
#include "../buffers/PyVGComponentMerge.h"
#include "PyVGSplitGroupResource.h"

namespace py = pybind11;
namespace AGRC = AGRemapCore;


PyVGMergeGroupResource::PyVGMergeGroupResource(std::string name, py::dict resources, AGRC::VGMergeGroupConfig config,
                                               std::function<bool(AGRC::IniGroupedResource&)> fixFunc, bool isBuilt):
    PyIniGroupedResource(std::move(name), std::move(resources), std::move(fixFunc), isBuilt), config(std::move(config)) {}


bool PyVGMergeGroupResource::_fix() {
    return AGRC::fixVGMergeGroup(*this, config, logger.get());
}


void initCppVGMergeGroupResource(pybind11::module_ &m) {
    py::class_<AGRC::VGMergeComponentFiles>(m, "VGMergeComponentFiles", R"doc(
One source component's files, as a :class:`VGMergeGroupResource` finds them on disk

Parameters
----------
spec: :class:`VGMergeComponentSpec`
    The component and its own vertex group row

blendPath: :class:`str`
    This component's ``Blend.buf``

positionPath: :class:`str`
    This component's ``Position.buf``

texcoordPath: :class:`str`
    This component's ``Texcoord.buf``

vertexCount: :class:`int`
    See :attr:`vertexCount` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``0``

positionLineEdit: Optional[Callable[[:class:`bytes`], :class:`bytes`]]
    See :attr:`positionLineEdit` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

pushAway: Optional[List[:class:`VGPushAway`]]
    See :attr:`pushAway`. If ``None``, nothing is pushed :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``
    )doc")
        .def(py::init([](AGRC::VGMergeComponentSpec spec, std::string blendPath, std::string positionPath, std::string texcoordPath,
                         long long vertexCount, const py::object &positionLineEdit, const py::object &pushAway) {
            AGRC::VGMergeComponentFiles files;
            files.vertexCount = vertexCount;
            files.spec = std::move(spec);
            files.blendPath = std::move(blendPath);
            files.positionPath = std::move(positionPath);
            files.texcoordPath = std::move(texcoordPath);
            files.positionLineEdit = lineEditFromPy(positionLineEdit);
            if (!pushAway.is_none()) {
                files.pushAway = pushAway.cast<decltype(files.pushAway)>();
            }
            return files;
        }), py::arg("spec"), py::arg("blendPath") = "", py::arg("positionPath") = "", py::arg("texcoordPath") = "",
            py::arg("vertexCount") = 0, py::arg("positionLineEdit") = py::none(), py::arg("pushAway") = py::none())
        .def_readwrite("spec", &AGRC::VGMergeComponentFiles::spec, py::doc(":class:`VGMergeComponentSpec`: The component and its row"))
        .def_readwrite("blendPath", &AGRC::VGMergeComponentFiles::blendPath, py::doc(":class:`str`: This component's ``Blend.buf``"))
        .def_readwrite("positionPath", &AGRC::VGMergeComponentFiles::positionPath, py::doc(":class:`str`: This component's ``Position.buf``"))
        .def_readwrite("texcoordPath", &AGRC::VGMergeComponentFiles::texcoordPath, py::doc(":class:`str`: This component's ``Texcoord.buf``"))
        .def_readwrite("vertexCount", &AGRC::VGMergeComponentFiles::vertexCount, py::doc(
            ":class:`int`: The component's vertex count when its ``Blend.buf`` is not on disk yet (a game file downloaded only "
            "when the resources are fixed); ``0`` when unknown -- see :meth:`VGMergeGroupResource.vertexCount`"))
        .def_property("positionLineEdit",
            [](const AGRC::VGMergeComponentFiles &self) -> py::object {
                if (!self.positionLineEdit) {
                    return py::none();
                }
                auto edit = self.positionLineEdit;
                return py::cpp_function([edit](const py::bytes &line) {
                    std::string s = line;
                    AGRC::ByteVec out = edit(AGRC::ByteVec(s.begin(), s.end()));
                    return py::bytes(reinterpret_cast<const char*>(out.data()), out.size());
                });
            },
            [](AGRC::VGMergeComponentFiles &self, const py::object &edit) { self.positionLineEdit = lineEditFromPy(edit); },
            py::doc("Optional[Callable[[:class:`bytes`], :class:`bytes`]]: Applied to every line of this component's ``Position.buf`` as it is read"))
        .def_readwrite("pushAway", &AGRC::VGMergeComponentFiles::pushAway, py::doc(
            "List[:class:`VGPushAway`]: Pushes of this component's vertices by their weight share on the pushes' SOURCE groups, read "
            "off this component's own blend and positions before :attr:`positionLineEdit`. Empty by default"));

    py::class_<AGRC::VGMergeObject>(m, "VGMergeObject", R"doc(
One object of the TARGET, and the source objects drawn through it

Parameters
----------
srcPath: :class:`str`
    The source ``.ib`` this object's group member was collected from -- the representative, which is
    ``members``' first entry. The member resource is matched by this path

members: Optional[List[Tuple[:class:`str`, :class:`str`]]]
    The source objects this target object draws, as ``(component, .ib path)``, in draw order. More
    than one means a MERGE into a single draw -- YelanTranquil's ``Bang`` and ``Eye`` both land on
    Yelan's head :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``
    )doc")
        .def(py::init([](std::string srcPath, const py::object &members) {
            AGRC::VGMergeObject object;
            object.srcPath = std::move(srcPath);
            if (!members.is_none()) {
                object.members = members.cast<std::vector<std::pair<std::string, std::string>>>();
            }
            return object;
        }), py::arg("srcPath") = "", py::arg("members") = py::none())
        .def_readwrite("srcPath", &AGRC::VGMergeObject::srcPath, py::doc(":class:`str`: The source ``.ib`` the member was collected from"))
        .def_readwrite("members", &AGRC::VGMergeObject::members,
                       py::doc("List[Tuple[:class:`str`, :class:`str`]]: The source objects drawn through this one, as ``(component, .ib path)``"));

    py::class_<AGRC::VGMergeDraw>(m, "VGMergeDraw", R"doc(
Where one member of a :class:`VGMergeObject` sits in the merged index buffer: the range a
``drawindexed = <count>, <start>, 0`` draws it with --- see :meth:`VGMergeGroupResource.drawsOf`
    )doc")
        .def(py::init([](std::string component, std::string path, long long count, long long start) {
            return AGRC::VGMergeDraw{std::move(component), std::move(path), count, start};
        }), py::arg("component") = "", py::arg("path") = "", py::arg("count") = 0, py::arg("start") = 0)
        .def_readwrite("component", &AGRC::VGMergeDraw::component, py::doc(":class:`str`: The member's source component"))
        .def_readwrite("path", &AGRC::VGMergeDraw::path, py::doc(":class:`str`: The member's source ``.ib``"))
        .def_readwrite("count", &AGRC::VGMergeDraw::count, py::doc(":class:`int`: How many indices it draws"))
        .def_readwrite("start", &AGRC::VGMergeDraw::start,
                       py::doc(":class:`int`: The index it starts at: every member before it, one after another"))
        .def("__repr__", [](const AGRC::VGMergeDraw &self) {
            return "VGMergeDraw(" + self.component + ", " + std::to_string(self.count) + ", " + std::to_string(self.start) + ")";
        });

    py::class_<PyVGMergeGroupResource, PyIniGroupedResource, AGRC::RemapIniResourceMixin, py::smart_holder>(m, "VGMergeGroupResource", R"doc(
This class inherits from :class:`IniGroupedResource` and :class:`RemapIniResourceMixin`

A group of one mod's buffers merged from a source of SEVERAL components onto a single-component
target, together -- the inverse of :class:`VGSplitGroupResource`

A single-component target draws through one set of buffer hashes, so the components' buffers have to
become one set. Every component's index buffer then shifts by the vertices of the components before
it, which is why the members cannot be fixed one at a time. Members are told apart by their ``type``:
``blend``, ``position`` and ``texcoord`` (at most one each) and ``buf`` (the index buffers, matched
to a :class:`VGMergeObject`'s ``srcPath``)

Parameters
----------
name: :class:`str`
    The name of the group

resources: Optional[Dict[Any, Any]]
    The group's members. If ``None``, a fresh empty ``dict`` is used :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

components: Optional[List[:class:`VGMergeComponentFiles`]]
    Every component of the source, in merge order -- the first takes offset 0 :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

objects: Optional[List[:class:`VGMergeObject`]]
    The target's drawn objects :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

fixFunc: Optional[Callable[[:class:`IniGroupedResource`], :class:`bool`]]
    Custom function for fixing the group, overriding the merge if given :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

isBuilt: :class:`bool`
    Whether the group is ready to be fixed :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``True``

texcoordStride: :class:`int`
    See :attr:`texcoordStride` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``0``, the widest component's

texcoordPadFrom: :class:`int`
    See :attr:`texcoordPadFrom` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``-1``, zeros
    )doc")
        .def(py::init([](std::string name, const py::object &resources, const py::object &components, const py::object &objects,
                         const PyOptionalCallable<bool(PyIniGroupedResource&)> &fixFunc, bool isBuilt, std::size_t texcoordStride,
                         long long texcoordPadFrom) {
            py::dict resourcesDict = resources.is_none() ? py::dict() : resources.cast<py::dict>();

            AGRC::VGMergeGroupConfig config;
            config.texcoordStride = texcoordStride;
            config.texcoordPadFrom = texcoordPadFrom;
            if (!components.is_none()) {
                config.components = components.cast<std::vector<AGRC::VGMergeComponentFiles>>();
            }
            if (!objects.is_none()) {
                config.objects = objects.cast<std::vector<AGRC::VGMergeObject>>();
            }

            return std::make_unique<PyVGMergeGroupResource>(std::move(name), std::move(resourcesDict), std::move(config),
                                                             toPyRefFunction<bool(AGRC::IniGroupedResource&)>(fixFunc), isBuilt);
        }), py::arg("name"), py::arg("resources") = py::none(), py::arg("components") = py::none(), py::arg("objects") = py::none(),
            py::arg("fixFunc") = py::none(), py::arg("isBuilt") = true, py::arg("texcoordStride") = 0, py::arg("texcoordPadFrom") = -1)
        .def_property("components", [](const PyVGMergeGroupResource &self) { return self.config.components; },
                      [](PyVGMergeGroupResource &self, std::vector<AGRC::VGMergeComponentFiles> components) {
                          self.config.components = std::move(components);
                      }, py::doc("List[:class:`VGMergeComponentFiles`]: Every component of the source, in merge order"))
        .def_property("objects", [](const PyVGMergeGroupResource &self) { return self.config.objects; },
                      [](PyVGMergeGroupResource &self, std::vector<AGRC::VGMergeObject> objects) {
                          self.config.objects = std::move(objects);
                      }, py::doc("List[:class:`VGMergeObject`]: The target's drawn objects"))
        .def_property("texcoordStride", [](const PyVGMergeGroupResource &self) { return self.config.texcoordStride; },
                      [](PyVGMergeGroupResource &self, std::size_t stride) { self.config.texcoordStride = stride; },
                      py::doc(":class:`int`: The TARGET's texcoord stride, the floor of the merged buffer's. **Default**: ``0``, the widest component's"))
        .def_property("ibBytesPerIndex", [](const PyVGMergeGroupResource &self) { return self.config.ibBytesPerIndex; },
                      [](PyVGMergeGroupResource &self, std::unordered_map<std::string, std::size_t> widths) {
                          self.config.ibBytesPerIndex = std::move(widths);
                      }, py::doc(":class:`Dict[str, int]`: The bytes each index takes in a source index buffer, by its path, as the ``.ini`` declares its format --- 4 for a path not listed. **Default**: ``{}``"))
        .def_property("texcoordPadFrom", [](const PyVGMergeGroupResource &self) { return self.config.texcoordPadFrom; },
                      [](PyVGMergeGroupResource &self, long long from) { self.config.texcoordPadFrom = from; },
                      py::doc(":class:`int`: Where a widened texcoord line's padding is copied from, as a byte offset into the same line --- see :meth:`VGComponentMerge.padLines`. **Default**: ``-1``, zeros"))
        .def_property("indexCounts", [](const PyVGMergeGroupResource &self) { return self.config.indexCounts; },
                      [](PyVGMergeGroupResource &self, std::unordered_map<std::string, long long> counts) {
                          self.config.indexCounts = std::move(counts);
                      }, py::doc(":class:`Dict[str, int]`: The index count of a source ``.ib`` not on disk yet (a game file downloaded only when the resources are fixed), by its path. **Default**: ``{}``"))
        .def("indexCountOf", [](const PyVGMergeGroupResource &self, const std::string &path) { return self.config.indexCountOf(path); },
             py::arg("path"), R"doc(
How many indices a source ``.ib`` holds: its size at its declared width (:attr:`ibBytesPerIndex`), else its
:attr:`indexCounts` entry, else ``0``

Parameters
----------
path: :class:`str`
    The source ``.ib``

Returns
-------
:class:`int`
    The index count, ``0`` when it is unknown
    )doc")
        .def("drawsOf", [](const PyVGMergeGroupResource &self, const AGRC::VGMergeObject &object) { return self.config.drawsOf(object); },
             py::arg("object"), R"doc(
The range each member of an object draws in the merged index buffer, in draw order: the members' index buffers are
concatenated, so each starts where the ones before it end. A member whose path is empty (``ib = null`` in this state of
the mod) draws nothing and takes no room. **Empty** when any member's count is unknown --- a guessed count would draw
whatever sits at that offset, and every member after it too

Parameters
----------
object: :class:`VGMergeObject`
    The target object

Returns
-------
List[:class:`VGMergeDraw`]
    Each member's range
    )doc")
        .def("addResource", [](PyVGMergeGroupResource &self, py::object resType, py::object resource) {
            self.PyIniGroupedResource::addResource(resType, resource);
            if (py::isinstance<py::tuple>(resType) && py::len(resType) >= 2 && py::isinstance<AGRC::IniResource>(resource)) {
                self.config.addMember(py::str(resType.cast<py::tuple>()[1]).cast<std::string>(), resource.cast<AGRC::IniResource&>());
            }
        }, py::arg("resType"), py::arg("resource"), R"doc(
Adds a member, and takes it as its component's file where the group's components do not name one -- the
component is the second name of 'resType', ``(iniIndex, component, object)`` (see :meth:`addMember`)

Parameters
----------
resType: Any
    The member's resource type, as :class:`ResGroupCollect` hands it: ``(iniIndex, component, object)``

resource: Any
    The member
    )doc")
        .def("addMember", [](PyVGMergeGroupResource &self, const std::string &component, const AGRC::IniResource &resource) {
            self.config.addMember(component, resource);
        }, py::arg("component"), py::arg("resource"), R"doc(
Takes a member a collect found as 'component''s file, so a group need not name its files: a component whose ``blend``,
``position`` or ``texcoord`` path is empty takes the member of that :attr:`IniResource.type`, and an index buffer (type
``buf``) not yet an object's becomes an object of its own, drawn from 'component' -- 2 bytes an index when its section
declares ``DXGI_FORMAT_R16_UINT`` (:attr:`IniResource.keys`). A path the group already gives is kept

Parameters
----------
component: :class:`str`
    The source component the member belongs to

resource: :class:`IniResource`
    The member
    )doc")
        .def("vertexCount", [](const PyVGMergeGroupResource &self) { return self.config.vertexCount(); }, R"doc(
How many vertices the merged buffers hold: the sum over the components with a ``Blend.buf`` of its vertex count, read
off the file, else the component's :attr:`VGMergeComponentFiles.vertexCount`

Returns
-------
:class:`int`
    The vertex count
    )doc");
}
