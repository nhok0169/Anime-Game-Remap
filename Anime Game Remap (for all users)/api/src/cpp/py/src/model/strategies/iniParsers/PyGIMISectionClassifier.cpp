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

#include "PyGIMISectionClassifier.h"

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <pybind11/stl.h>

#include "AGRemapCore/data/HashToModObjData.h"
#include "AGRemapCore/model/files/IniFile.h"

#include "../../PyVersion.h"
#include "../PyStrategyFactory.h"  // resolveStrategyModType
#include "../../assets/PyModDictAssets.h"
#include "../../assets/PyModMappedAssets.h"
#include "../../iftemplate/PyIfContentPartColour.h"
#include "../../iftemplate/PyIfTemplate.h"


namespace {

using ModObj = PyGIMISectionClassifier::ModObj;
using Core = PyGIMISectionClassifierCore;


// Every real mod object key in this codebase is a plain (componentName, objectName) tuple of str.
// Anything else can't identify a mod object at all, so it maps to the empty pair rather than
// raising -- the same lenient shape PyIniGraphGroups::modObjFromPy already uses for graph keys.
ModObj modObjFromPy(const py::handle &value) {
    if (!py::isinstance<py::tuple>(value)) {
        return ModObj();
    }

    py::tuple asTuple = py::reinterpret_borrow<py::tuple>(value);
    if (asTuple.size() < 2) {
        return ModObj();
    }

    return ModObj(py::str(asTuple[0]).cast<std::string>(), py::str(asTuple[1]).cast<std::string>());
}


py::tuple modObjToPy(const ModObj &modObj) {
    return py::make_tuple(py::str(modObj.first), py::str(modObj.second));
}


// The two-element key of the inner indexKeyToModObj dicts -- a (component, object) tuple, read out
// of the Indices table's own last two index columns. A missing half becomes the empty string, which
// is what the core's own IndexKeyEqual compares against and what no real index row ever holds.
std::string indexKeyPartFromPy(const py::handle &value) {
    if (value.is_none()) {
        return {};
    }

    return py::str(value).cast<std::string>();
}


Core::IndexKey indexKeyFromPy(const py::handle &value) {
    if (!py::isinstance<py::tuple>(value)) {
        return Core::IndexKey(std::string(), std::string());
    }

    py::tuple asTuple = py::reinterpret_borrow<py::tuple>(value);
    if (asTuple.size() < 2) {
        return Core::IndexKey(std::string(), std::string());
    }

    return Core::IndexKey(indexKeyPartFromPy(asTuple[0]), indexKeyPartFromPy(asTuple[1]));
}


// The every-mod-type-shares-them default mappings, in the Python dict form this class keeps them
// in. Built fresh per call rather than cached in a static py::object: a py::object that outlives
// the interpreter crashes at shutdown, and these are small enough that it does not matter.
py::dict defaultHashKeyOnlyToModObj() {
    py::dict result;

    for (const std::pair<const std::string, AGRC::Data::ModObjKey> &entry : AGRC::Data::getHashKeyOnlyToModObj()) {
        result[py::str(entry.first)] = modObjToPy(ModObj(entry.second.first, entry.second.second));
    }

    return result;
}


py::dict defaultIndexKeyToModObj() {
    py::dict result;

    for (const std::pair<const std::string, AGRC::Data::IndexKeyToModObj> &entry : AGRC::Data::getIndexKeyToModObj()) {
        py::dict inner;

        for (const std::pair<const AGRC::Data::ModObjKey, AGRC::Data::ModObjKey> &innerEntry : entry.second) {
            inner[py::make_tuple(py::str(innerEntry.first.first), py::str(innerEntry.first.second))] =
                modObjToPy(ModObj(innerEntry.second.first, innerEntry.second.second));
        }

        result[py::str(entry.first)] = std::move(inner);
    }

    return result;
}


CoreModMappedAssets* assetsOf(const py::object &raw) {
    if (raw.is_none()) {
        return nullptr;
    }

    return raw.cast<CoreModMappedAssets*>();
}


// The pure-Python original normalizes its raw bare-value/list/dict filter through the asset table's
// own '_convertNonVersionVals'. That is exactly CoreModMappedAssets::nonVersionIndexNames +
// toWildcardList -- and a generic table that never got any index names has nothing to normalize
// against, so it filters on nothing at all.
std::vector<std::optional<std::string>> convertNonVersionVals(CoreModMappedAssets *assets, const py::object &raw) {
    if (assets == nullptr || !assets->nonVersionIndexNames.has_value()) {
        return {};
    }

    return toWildcardList(raw, *assets->nonVersionIndexNames);
}

}


PyGIMISectionClassifier::Core::ClassifierConfig PyGIMISectionClassifier::makeConfig() {
    Core::ClassifierConfig result{};
    result.hashKey = AGRC::IniKeywords::Hash;
    result.matchFirstIndexKey = AGRC::IniKeywords::MatchFirstIndex;
    return result;
}


PyGIMISectionClassifier::PyGIMISectionClassifier(py::object hashKeyOnlyToModObj, py::object hashes, py::object indexKeyToModObj,
                                                  py::object indices, py::object version, py::object hashNonVersionVals,
                                                  py::object indexNonVersionVals, py::object literalIndexToModObj,
                                                  py::object modTypeHashKeyToModObj):
    Core({}, nullptr, {}, nullptr, std::nullopt, makeConfig()),
    hashKeyOnlyToModObjObj(std::move(hashKeyOnlyToModObj)), indexKeyToModObjObj(std::move(indexKeyToModObj)),
    hashesObj(std::move(hashes)), indicesObj(std::move(indices)), versionObj(std::move(version)),
    hashNonVersionValsObj(std::move(hashNonVersionVals)), indexNonVersionValsObj(std::move(indexNonVersionVals)),
    literalIndexToModObjObj(std::move(literalIndexToModObj)), modTypeHashKeyToModObjObj(std::move(modTypeHashKeyToModObj)) {

    if (hashKeyOnlyToModObjObj.is_none()) {
        hashKeyOnlyToModObjObj = py::dict();
    }
    if (indexKeyToModObjObj.is_none()) {
        indexKeyToModObjObj = py::dict();
    }
    if (literalIndexToModObjObj.is_none()) {
        literalIndexToModObjObj = py::dict();
    }
    if (modTypeHashKeyToModObjObj.is_none()) {
        modTypeHashKeyToModObjObj = py::dict();
    }

    refresh();
}


void PyGIMISectionClassifier::refresh() {
    CoreModMappedAssets *hashAssets = assetsOf(hashesObj);
    CoreModMappedAssets *indexAssets = assetsOf(indicesObj);

    setHashes(hashAssets);
    setIndices(indexAssets);
    setHashNonVersionVals(convertNonVersionVals(hashAssets, hashNonVersionValsObj));
    setIndexNonVersionVals(convertNonVersionVals(indexAssets, indexNonVersionValsObj));
    version = parseVersionArg(versionObj);

    hashKeyOnlyToModObj.clear();
    if (!hashKeyOnlyToModObjObj.is_none()) {
        for (auto item : hashKeyOnlyToModObjObj.cast<py::dict>()) {
            hashKeyOnlyToModObj[py::cast<std::string>(item.first)] = modObjFromPy(item.second);
        }
    }

    indexKeyToModObj.clear();
    if (!indexKeyToModObjObj.is_none()) {
        for (auto item : indexKeyToModObjObj.cast<py::dict>()) {
            IndexModObjs inner;

            for (auto innerItem : py::reinterpret_borrow<py::object>(item.second).cast<py::dict>()) {
                inner[indexKeyFromPy(innerItem.first)] = modObjFromPy(innerItem.second);
            }

            indexKeyToModObj[py::cast<std::string>(item.first)] = std::move(inner);
        }
    }

    literalIndexToModObj.clear();
    if (!literalIndexToModObjObj.is_none()) {
        for (auto item : literalIndexToModObjObj.cast<py::dict>()) {
            std::map<std::string, ModObj> inner;
            for (auto innerItem : py::reinterpret_borrow<py::object>(item.second).cast<py::dict>()) {
                inner[py::cast<std::string>(innerItem.first)] = modObjFromPy(innerItem.second);
            }
            literalIndexToModObj[modObjFromPy(item.first)] = std::move(inner);
        }
    }

    // in the dict's order: a hash two mod types file goes to the first
    modTypeHashKeyToModObj.clear();
    if (!modTypeHashKeyToModObjObj.is_none()) {
        for (auto item : modTypeHashKeyToModObjObj.cast<py::dict>()) {
            std::unordered_map<std::string, ModObj> types;
            for (auto innerItem : py::reinterpret_borrow<py::object>(item.second).cast<py::dict>()) {
                types[py::cast<std::string>(innerItem.first)] = modObjFromPy(innerItem.second);
            }
            modTypeHashKeyToModObj.emplace_back(py::cast<std::string>(item.first), std::move(types));
        }
    }
}


py::list PyGIMISectionClassifier::classifyFromPy(const std::string &sectionName, const py::object &section, const py::object &partKeys) {
    refresh();

    py::list result;
    if (partKeys.is_none()) {
        return result;
    }

    PyIfTemplate *sectionPtr = section.is_none() ? nullptr : section.cast<PyIfTemplate*>();
    auto *colouring = partKeys.cast<PyIfContentPartColouring*>();

    for (const ModObj &modObj : classify(sectionName, sectionPtr, *colouring)) {
        result.append(modObjToPy(modObj));
    }

    return result;
}


void initCppGIMISectionClassifier(pybind11::module_ &m) {
    py::class_<PyGIMISectionClassifier>(m, "GIMISectionClassifier", R"doc(
A callable class used to classify `sections`_ based on their ``hash`` value and their
``match_first_index`` value

:raw-html:`<br />`

.. container:: operations

    **Supported Operations:**

    .. describe:: x(parser, sectionName, section, disjoint, part, kvps)

        Classifies the mod objects based on the current :class:`IfContentPart`. For more details on
        the arguments to pass, see :attr:`MigotoParser.objTargetFuncs`

Parameters
----------
hashKeyOnlyToModObj: Dict[:class:`str`, Tuple[:class:`str`, :class:`str`]]
    Mapping for mod objects that are only identified by ``hash`` value :raw-html:`<br />` :raw-html:`<br />`

    The keys are the names for the type of hashes (most inner keys at :attr:`ModData.Hashes`) and
    the values are tuples that contain the corresponding component and mod object to classify the
    `section`_

hashes: :class:`Hashes`
    The assets for the ``hashes``

indexKeyToModObj: Optional[Dict[:class:`str`, Dict[Tuple[:class:`str`, :class:`str`], Tuple[:class:`str`, :class:`str`]]]]
    Mapping for mod objects that are identified by both ``hash`` value and their
    ``match_first_index`` value :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

indices: Optional[:class:`Indices`]
    The assets for the ``match_first_index`` values :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

version: Optional[Union[:class:`str`, :class:`float`, :class:`Version`]]
    The version of the .ini file. If ``None``, assumes the latest version :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

hashNonVersionVals: Optional[Union[`Hashable`_, List[`Hashable`_], Dict[:class:`str`, `Hashable`_]]]
    The filter values used when searching :attr:`hashes` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``UnHashableNone``

indexNonVersionVals: Optional[Union[`Hashable`_, List[`Hashable`_], Dict[:class:`str`, `Hashable`_]]]
    The filter values used when searching :attr:`indices` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``UnHashableNone``

literalIndexToModObj: Optional[Dict[Tuple[:class:`str`, :class:`str`], Dict[:class:`str`, Tuple[:class:`str`, :class:`str`]]]]
    Objects told apart by a LITERAL ``match_first_index`` value rather than an :class:`Indices` row: the object a ``hash``
    identifies alone, then the value, then the object it refines into, eg.
    ``{("Body", "ib"): {"0": ("Body", "A"), "53631": ("Body", "B")}}`` for the slots of a skin's component. An index with
    no entry leaves the object itself. Asked before :attr:`indexKeyToModObj`, and by :meth:`identityOf`
    :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

modTypeHashKeyToModObj: Optional[Dict[:class:`str`, Dict[:class:`str`, Tuple[:class:`str`, :class:`str`]]]]
    Objects identified by a ``hash`` value alone, PER MOD TYPE: a mod type name, then the type of hash, then the object --
    for a mod of several mod types at once, eg. a skin whose components file their hashes under names of their own. A
    hash is looked up among each mod type's rows on its own, in the dict's order, when :attr:`hashNonVersionVals`' own
    lookup finds no object; :meth:`identityOf` reads each object's hash from its own mod type's rows
    :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``
    )doc")

        .def(py::init([](py::object hashKeyOnlyToModObj, py::object hashes, py::object indexKeyToModObj, py::object indices,
                          py::object version, py::object hashNonVersionVals, py::object indexNonVersionVals,
                          py::object literalIndexToModObj, py::object modTypeHashKeyToModObj) {
            return std::make_unique<PyGIMISectionClassifier>(std::move(hashKeyOnlyToModObj), std::move(hashes),
                                                              std::move(indexKeyToModObj), std::move(indices), std::move(version),
                                                              std::move(hashNonVersionVals), std::move(indexNonVersionVals),
                                                              std::move(literalIndexToModObj), std::move(modTypeHashKeyToModObj));
        }), py::arg("hashKeyOnlyToModObj"), py::arg("hashes"), py::arg("indexKeyToModObj") = py::none(),
            py::arg("indices") = py::none(), py::arg("version") = py::none(),
            py::arg("hashNonVersionVals") = py::none(), py::arg("indexNonVersionVals") = py::none(),
            py::arg("literalIndexToModObj") = py::none(), py::arg("modTypeHashKeyToModObj") = py::none())

        .def_readwrite("hashKeyOnlyToModObj", &PyGIMISectionClassifier::hashKeyOnlyToModObjObj,
            py::doc(R"doc(Dict[:class:`str`, Tuple[:class:`str`, :class:`str`]]: Mapping for mod objects that are only identified by ``hash`` value)doc"))

        .def_readwrite("indexKeyToModObj", &PyGIMISectionClassifier::indexKeyToModObjObj,
            py::doc(R"doc(Dict[:class:`str`, Dict[Tuple[:class:`str`, :class:`str`], Tuple[:class:`str`, :class:`str`]]]: Mapping for mod objects that are identified by both ``hash`` value and their ``match_first_index`` value)doc"))

        .def_readwrite("literalIndexToModObj", &PyGIMISectionClassifier::literalIndexToModObjObj,
            py::doc(R"doc(Dict[Tuple[:class:`str`, :class:`str`], Dict[:class:`str`, Tuple[:class:`str`, :class:`str`]]]: Objects told apart by a literal ``match_first_index`` value -- see the constructor)doc"))

        .def_readwrite("modTypeHashKeyToModObj", &PyGIMISectionClassifier::modTypeHashKeyToModObjObj,
            py::doc(R"doc(Dict[:class:`str`, Dict[:class:`str`, Tuple[:class:`str`, :class:`str`]]]: Objects identified by a ``hash`` value alone, per mod type -- see the constructor)doc"))

        .def("hashOnlyModObj", [](PyGIMISectionClassifier &self, const std::string &hash) -> py::object {
            self.refresh();
            const std::optional<ModObj> found = self.hashOnlyModObj(hash);
            return found.has_value() ? py::object(modObjToPy(*found)) : py::object(py::none());
        }, py::arg("hash"), py::doc(R"doc(
The mod object a ``hash`` value identifies ALONE -- :attr:`hashKeyOnlyToModObj`'s, or :attr:`modTypeHashKeyToModObj`'s --
with no ``match_first_index`` to refine it, eg. a skin component's ``position`` object for its position hash

Parameters
----------
hash: :class:`str`
    The ``hash`` value

Returns
-------
Optional[Tuple[:class:`str`, :class:`str`]]
    The mod object, or ``None`` for a hash this classifier does not identify alone
        )doc"))

        .def_readwrite("hashes", &PyGIMISectionClassifier::hashesObj,
            py::doc(R"doc(:class:`Hashes`: The assets for the ``hash`` values)doc"))

        .def_readwrite("indices", &PyGIMISectionClassifier::indicesObj,
            py::doc(R"doc(Optional[:class:`Indices`]: The assets for the ``match_first_index`` values)doc"))

        .def_readwrite("version", &PyGIMISectionClassifier::versionObj,
            py::doc(R"doc(Optional[Union[:class:`str`, :class:`float`, :class:`Version`]]: The version of the .ini file)doc"))

        .def_readwrite("hashNonVersionVals", &PyGIMISectionClassifier::hashNonVersionValsObj,
            py::doc(R"doc(The filter values used when searching :attr:`hashes`)doc"))

        .def_readwrite("indexNonVersionVals", &PyGIMISectionClassifier::indexNonVersionValsObj,
            py::doc(R"doc(The filter values used when searching :attr:`indices`)doc"))

        .def("classify", [](PyGIMISectionClassifier &self, const std::string &sectionName, const py::object &section, const py::object &partKeys) {
            return self.classifyFromPy(sectionName, section, partKeys);
        }, py::arg("sectionName"), py::arg("section"), py::arg("partKeys"), py::doc(R"doc(
Classifies which mod objects a particular :class:`IfContentPart` belongs to

Parameters
----------
sectionName: :class:`str`
    The name of the `section`_ where the part belongs in

section: :class:`IfTemplate`
    The `section`_ where the part belongs in

partKeys: :class:`IfContentPartColouring`
    The current state of the `KVPs`_ for the part

Returns
-------
List[Tuple[:class:`str`, :class:`str`]]
    The classified mod objects
        )doc"))

        .def("identityOf", [](PyGIMISectionClassifier &self, const py::object &modObj, const std::string &modName) {
            self.refresh();
            const py::tuple obj = py::reinterpret_borrow<py::tuple>(modObj);
            py::list result;
            for (const auto &[key, value] : self.identityOf({py::str(obj[0]).cast<std::string>(), py::str(obj[1]).cast<std::string>()}, modName)) {
                result.append(py::make_tuple(key, value));
            }
            return result;
        }, py::arg("modObj"), py::arg("modName") = "", py::doc(R"doc(
What a `section`_ of 'modObj' carries for this classifier to find it: the ``hash`` of its type and, for an object
:attr:`indexKeyToModObj` tells apart by index, its ``match_first_index`` -- each read from :attr:`hashes` /
:attr:`indices` at :attr:`version` for the mod type 'modName'. The `KVPs`_ of a `section`_ made for an object a mod does
not have, so it matches the game's own draw

Parameters
----------
modObj: Tuple[:class:`str`, :class:`str`]
    The mod object

modName: :class:`str`
    The name of the mod type whose rows to read, eg. ``"Amber"``

Returns
-------
List[Tuple[:class:`str`, :class:`str`]]
    The ``hash`` and ``match_first_index`` `KVPs`_, each left out when its table has no row; empty for an object this
    classifier does not find
        )doc"))

        .def("__call__", [](PyGIMISectionClassifier &self, const py::object &parser, const std::string &sectionName,
                             const py::object &section, bool disjoint, const py::object &part, const py::object &kvps) {
            (void)parser;
            (void)disjoint;
            (void)part;
            return self.classifyFromPy(sectionName, section, kvps);
        }, py::arg("parser"), py::arg("sectionName"), py::arg("section"), py::arg("disjoint"), py::arg("part"), py::arg("kvps"))

        .def_static("defaultIndexKeyToModObj", &defaultIndexKeyToModObj, py::doc(R"doc(
The default :attr:`indexKeyToModObj`: for each ``ib``-suffixed hash type, the object each (mod type name, index) names --
the table every default classifier is built with

Returns
-------
Dict[:class:`str`, Dict[Tuple[:class:`str`, :class:`str`], Tuple[:class:`str`, :class:`str`]]]
    The table
        )doc"))

        .def_static("buildDefaultClassifier", [](const py::object &modType, const py::object &version) {
            // py::object(...) on both branches deliberately: a bare `cond ? py::none() : obj`
            // collapses to py::none, whose converting constructor then rejects the real object at
            // runtime with "Object of type 'X' is not an instance of 'none'".
            py::object hashes = modType.is_none() ? py::object(py::none()) : py::object(modType.attr("hashes"));
            py::object indices = modType.is_none() ? py::object(py::none()) : py::object(modType.attr("indices"));

            return std::make_unique<PyGIMISectionClassifier>(defaultHashKeyOnlyToModObj(), std::move(hashes),
                                                              defaultIndexKeyToModObj(), std::move(indices),
                                                              version, py::none(), py::none());
        }, py::arg("modType"), py::arg("version") = py::none(), py::doc(R"doc(
Builds the default classifier for the `sections`_

:raw-html:`<br />`

The classifier comes pre-filled with the mod object mappings every mod type shares -- one entry per
hash type the hash data table ships, named by that hash type's own key (``blend_vb`` becomes
``("", "blend_vb")``, and a ``compName;objName`` key becomes ``(compName, objName)``). The
``ib``-suffixed hash types land in :attr:`GIMISectionClassifier.indexKeyToModObj` instead, since a
``hash`` value alone can't tell those apart; every other one lands in
:attr:`GIMISectionClassifier.hashKeyOnlyToModObj` :raw-html:`<br />` :raw-html:`<br />`

The mappings are this classifier's own :class:`dict`\s -- editing them to add whatever else a
particular mod type needs won't write through to any other classifier

Parameters
----------
modType: :class:`ModType`
    The type of mod

version: Optional[Union[:class:`str`, :class:`float`, :class:`Version`]]
    The version of the .ini file. If ``None``, assumes the latest version :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

Returns
-------
:class:`GIMISectionClassifier`
    The built classifier
        )doc"))

        .def_static("buildDefaultClassifierFromIni", [](const py::object &ini, std::optional<int> modTypeId) {
            // 'modTypeId' rather than ini.availableType: a .ini file can classify as several mod
            // types, and this classifier is built for one parser, which was built for one of them.
            // The core's own MigotoParser reaches this through its context (which knows its
            // modTypeId), so this is the Python-facing entry point catching up.
            py::object modType = resolveStrategyModType(ini, modTypeId);
            // py::object(...) on both branches deliberately: a bare `cond ? py::none() : obj`
            // collapses to py::none, whose converting constructor then rejects the real object at
            // runtime with "Object of type 'X' is not an instance of 'none'".
            py::object hashes = modType.is_none() ? py::object(py::none()) : py::object(modType.attr("hashes"));
            py::object indices = modType.is_none() ? py::object(py::none()) : py::object(modType.attr("indices"));

            // 'version' belonged to the pure-Python IniFile, deleted 2026-09-03; the core one --
            // the only IniFile a caller has -- spells it 'fromVersion'. Reading only the old name
            // made this helper raise AttributeError for every caller.
            py::object version = py::hasattr(ini, "version") ? py::object(ini.attr("version"))
                                                             : py::object(ini.attr("fromVersion"));

            return std::make_unique<PyGIMISectionClassifier>(defaultHashKeyOnlyToModObj(), std::move(hashes),
                                                              defaultIndexKeyToModObj(), std::move(indices),
                                                              std::move(version), py::none(), py::none());
        }, py::arg("ini"), py::arg("modTypeId") = py::none(), py::doc(R"doc(
Builds the default classifier for the `sections`_ from a .ini file

:raw-html:`<br />`

The classifier comes pre-filled with the mod object mappings every mod type shares -- one entry per
hash type the hash data table ships, named by that hash type's own key (``blend_vb`` becomes
``("", "blend_vb")``, and a ``compName;objName`` key becomes ``(compName, objName)``). The
``ib``-suffixed hash types land in :attr:`GIMISectionClassifier.indexKeyToModObj` instead, since a
``hash`` value alone can't tell those apart; every other one lands in
:attr:`GIMISectionClassifier.hashKeyOnlyToModObj` :raw-html:`<br />` :raw-html:`<br />`

The mappings are this classifier's own :class:`dict`\s -- editing them to add whatever else a
particular mod type needs won't write through to any other classifier

Parameters
----------
ini: :class:`IniFile`
    The .ini file

Returns
-------
:class:`GIMISectionClassifier`
    The built classifier
        )doc"));
}

// Bound after initCppIniFile: each takes a IniFile, and pybind11 bakes a def()'s signature when it is registered
void initCppGIMISectionClassifierLate(pybind11::module_ &m) {
    auto cls = py::reinterpret_borrow<py::class_<PyGIMISectionClassifier>>(py::type::of<PyGIMISectionClassifier>());
    cls
        .def("linkedBindsPosition", [](PyGIMISectionClassifier &self, AGRC::IniFile &ini) {
            self.refresh();
            return self.linkedBindsPosition(ini);
        }, py::arg("ini"), py::doc(R"doc(
Whether a file linked to the .ini file 'ini' (:meth:`IniFile.linkedInis`) binds the character's position buffer
(:meth:`bindsPosition`)

Parameters
----------
ini: :class:`IniFile`
    The .ini file

Returns
-------
:class:`bool`
    Whether a linked file binds it; ``False`` for a file with no linked files
        )doc"))

        .def("bindsPosition", [](PyGIMISectionClassifier &self, AGRC::IniFile &ini) {
            self.refresh();
            return self.bindsPosition(ini);
        }, py::arg("ini"), py::doc(R"doc(
Whether the .ini file 'ini' binds the character's position buffer itself: :meth:`bindsBuffer` of a ``position`` object at
``vb0``

Parameters
----------
ini: :class:`IniFile`
    The .ini file

Returns
-------
:class:`bool`
    Whether it binds it
        )doc"))
        .def("bindsBuffer", [](PyGIMISectionClassifier &self, AGRC::IniFile &ini, const std::string &obj, const std::string &reg) {
            self.refresh();
            return self.bindsBuffer(ini, obj, reg);
        }, py::arg("ini"), py::arg("obj"), py::arg("reg"), py::doc(R"doc(
Whether the .ini file 'ini' binds a buffer itself: a `section`_ whose ``hash`` identifies ALONE (:meth:`hashOnlyModObj`)
an object named 'obj' -- eg. a component's ``position`` -- reaching a 'reg' binding (eg. ``vb0``) through its `sections`_

Parameters
----------
ini: :class:`IniFile`
    The .ini file

obj: :class:`str`
    The object's name, the second half of a mod object, eg. ``"position"``

reg: :class:`str`
    The register the buffer is bound at, eg. ``"vb0"``

Returns
-------
:class:`bool`
    Whether it binds it
        )doc"));
}
