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

#include "PyResGroupCollect.h"

#include <optional>
#include <string>
#include <utility>

#include <pybind11/stl.h>

#include "../../../iniresources/PyIniGroupedResource.h"  // the *registered* grouped-resource type
#include "../regEdits/PyBaseRegEdit.h"  // reuses PyPartRanges (the "a bound Ranges, or a raw list
                                        // of bounds" resolver every predicate result goes through)


namespace {

// Auto-generated ids, matching the pure-Python original's own module-level ResGroupCollectAutoId
// counter (which started at -1 and pre-incremented, so the first instance gets 0).
long long nextAutoId() {
    static long long autoId = -1;
    ++autoId;
    return autoId;
}


PyResGroupCollectCore::Remapper::RemapTarget parseRemapTarget(const py::object &targetObj) {
    PyResGroupCollectCore::Remapper::RemapTarget result(parseGraphId(targetObj));

    py::sequence targetSeq = targetObj.cast<py::sequence>();
    if (targetSeq.size() > 3) {
        py::object renameFuncObj = py::reinterpret_borrow<py::object>(targetSeq[3]);
        if (!renameFuncObj.is_none()) {
            result.renameFunc = [renameFuncObj](const std::string &oldSectionName) {
                return renameFuncObj(py::str(oldSectionName)).cast<std::string>();
            };
        }
    }

    return result;
}

}


// ---------------------------------------------------------------------------------------
// PyGroupedResBuilder
// ---------------------------------------------------------------------------------------

PyGroupedResBuilder::PyGroupedResBuilder(py::object builder, py::object ini, PyIniResEditContext &ctx):
    builder_(std::move(builder)), ini_(std::move(ini)), ctx_(ctx) {}


// A builder whose groups differ by the state of the mod they are built for -- a merged master's variants -- defines
// ``beginGroup(query)`` and reads the query there; one that does not is called as before
//
// A plain CALLABLE builder, ``(query, isBuilt) -> group``, is handed the query when it builds instead -- the group a state
// of the mod needs is then one function of that state, with no builder class around it
void PyGroupedResBuilder::beginGroup(const std::optional<AGRC::Z3Predicate>& query) {
    query_ = query.has_value() ? py::cast(*query) : py::none();
    if (builder_.is_none() || !py::hasattr(builder_, "beginGroup")) {
        return;
    }
    builder_.attr("beginGroup")(query_);
}


AGRC::IniGroupedResource* PyGroupedResBuilder::build() {
    if (builder_.is_none()) {
        return nullptr;
    }

    const bool isCallable = !py::hasattr(builder_, "build") && PyCallable_Check(builder_.ptr());
    py::object result = isCallable ? builder_(query_, false) : builder_.attr("build")(py::arg("isBuilt") = false);
    if (result.is_none()) {
        return nullptr;
    }

    // Cast to PyIniGroupedResource, not to AGRC::IniGroupedResource: only the former is a
    // registered pybind11 type ('IniGroupedResource' on the Python side), and pybind11 can only
    // cast to a type it has registered. The upcast afterwards is a plain C++ one.
    auto *raw = static_cast<AGRC::IniGroupedResource*>(result.cast<PyIniGroupedResource*>());
    groupsKeepAlive_.append(result);
    groupHandles_[raw] = result;
    return raw;
}


void PyGroupedResBuilder::store(AGRC::IniGroupedResource &resource) {
    if (ini_.is_none()) {
        return;
    }

    auto it = groupHandles_.find(&resource);
    if (it == groupHandles_.end()) {
        return;
    }

    // The third context case, and the only one of the four that could not be fixed by simply
    // delegating: `ini.resources` is an attribute of the pure-Python IniFile deleted on
    // 2026-09-03, and the core class had nowhere at all to put a group -- getResources() is a
    // vector<unique_ptr<IniResource>> and IniGroupedResource is a separate root. It now has
    // getGroupedResources() for exactly this.
    //
    // SHARED, not moved, and this is the one place in this file where that distinction is
    // load-bearing. A group's fixFunc is handed the group ITSELF, and every group that exists
    // is built here with a Python fixFunc -- so disowning the wrapper the way the flat
    // resources are disowned (see PyIniResEditContext::storeResourceObj) leaves the callback
    // holding a dead identity. Measured, because the failure is invisible: RemapService caught
    // the resulting "Python instance was disowned", had no logger to print it to and no
    // core-visible members to record it against, and the run finished reporting nothing at all.
    //
    // smart_holder hands out a shared_ptr that shares with the Python object rather than
    // taking from it, which is exactly the ownership this needs.
    if (ctx_.coreCtx != nullptr) {
        AGRC::IniFile *iniFile = ctx_.coreCtx->getIniFile();
        if (iniFile == nullptr) {
            return;
        }

        // Cast to PyIniGroupedResource, not to AGRC::IniGroupedResource: only the former is a
        // registered pybind11 type. Same rule as build() above, and the shared_ptr upcast
        // afterwards is a plain C++ one.
        iniFile->getGroupedResources().push_back(it->second.cast<std::shared_ptr<PyIniGroupedResource>>());
        return;
    }

    ini_.attr("resources").attr("append")(it->second);
}


void PyGroupedResBuilder::addResource(AGRC::IniGroupedResource &group, const PyResGroupCollectCore::GraphId &resType,
                                       AGRC::IniResource &resource) {
    auto groupIt = groupHandles_.find(&group);
    if (groupIt == groupHandles_.end()) {
        return;
    }

    py::object resourceObj = ctx_.resourceToPy(&resource);
    if (resourceObj.is_none()) {
        return;
    }

    // Keyed by the whole (iniIndex, component, object) tuple, exactly as the pure-Python original
    // did -- PyIniGroupedResource's 'resources' is a real Python dict, not the C++ class's
    // string-keyed map.
    groupIt->second.attr("addResource")(graphIdToPy(resType), resourceObj);
}


// ---------------------------------------------------------------------------------------
// PyResGroupCollect
// ---------------------------------------------------------------------------------------

PyResGroupCollect::PyResGroupCollect(py::object resGroupTypes, py::object srcRegs, py::object resEdits,
                                      py::object groupedResBuilders, py::object partPredicates, py::object resPredicates,
                                      py::object remaps, py::object trackKeys, py::object keysToTrack,
                                      bool resGroupTypesSameTopology, const py::object &id,
                                      const py::object &optionalResTypes):
    resGroupTypesObj(std::move(resGroupTypes)), srcRegsObj(std::move(srcRegs)), resEditsObj(std::move(resEdits)),
    groupedResBuildersObj(std::move(groupedResBuilders)), partPredicatesObj(std::move(partPredicates)),
    resPredicatesObj(std::move(resPredicates)), remapsObj(std::move(remaps)), trackKeysObj(std::move(trackKeys)),
    keysToTrackObj(std::move(keysToTrack)) {
    this->resGroupTypesSameTopology = resGroupTypesSameTopology;
    this->id = id.is_none() ? nextAutoId() : id.cast<long long>();
    setOptionalResTypes(optionalResTypes);

    // The section-name -> V conversion the spliced-in call sites need; the same shape
    // IfTemplateRunConfig's own valOfSectionName has.
    this->valOfSectionName = [](const std::string &name) { return name; };

    refresh(nullptr);
}


void PyResGroupCollect::setOptionalResTypes(const py::object &value) {
    optionalResTypes.clear();
    if (value.is_none()) {
        return;
    }

    for (auto item : value) {
        optionalResTypes.insert(parseGraphId(py::reinterpret_borrow<py::object>(item)));
    }
}


py::set PyResGroupCollect::optionalResTypesToPy() const {
    py::set result;
    for (const auto &graphId : optionalResTypes) {
        result.add(py::make_tuple(graphId.iniIndex, graphId.modObj.first, graphId.modObj.second));
    }
    return result;
}


void PyResGroupCollect::refresh(PyIniResEditContext *ctx) {
    setResGroupTypes([this]() {
        std::vector<std::string> result;
        if (resGroupTypesObj.is_none()) {
            return result;
        }

        for (auto item : resGroupTypesObj) {
            result.push_back(py::str(item).cast<std::string>());
        }

        return result;
    }());

    srcRegs.clear();
    resEdits.clear();
    groupedResBuilders.clear();
    partPredicates.clear();
    resPredicates.clear();
    remaps.clear();
    trackKeys.clear();
    keysToTrack.clear();
    builders_.clear();

    if (!srcRegsObj.is_none()) {
        for (auto outer : srcRegsObj.cast<py::dict>()) {
            ByGraph<std::string> inner;
            for (auto item : py::reinterpret_borrow<py::object>(outer.second).cast<py::dict>()) {
                inner.insert_or_assign(parseGraphId(py::reinterpret_borrow<py::object>(item.first)),
                                        py::str(item.second).cast<std::string>());
            }

            srcRegs.insert_or_assign(parseGraphId(py::reinterpret_borrow<py::object>(outer.first)), std::move(inner));
        }
    }

    if (!resEditsObj.is_none()) {
        for (auto outer : resEditsObj.cast<py::dict>()) {
            tsl::ordered_map<std::string, ResEdit*> inner;
            for (auto item : py::reinterpret_borrow<py::object>(outer.second).cast<py::dict>()) {
                inner.insert_or_assign(py::str(item.first).cast<std::string>(),
                                        py::reinterpret_borrow<py::object>(item.second).cast<PyBaseResEditCore*>());
            }

            resEdits.insert_or_assign(parseGraphId(py::reinterpret_borrow<py::object>(outer.first)), std::move(inner));
        }
    }

    // The wrappers capture the context (and through it the .ini file finished groups are appended
    // to), which is only known per call -- hence rebuilding them here rather than once at
    // construction. 'clear()' is the only caller with no context, and it never reaches a builder.
    if (!groupedResBuildersObj.is_none() && ctx != nullptr) {
        for (auto item : groupedResBuildersObj.cast<py::dict>()) {
            builders_.push_back(std::make_unique<PyGroupedResBuilder>(py::reinterpret_borrow<py::object>(item.second),
                                                                       ctx->ini, *ctx));
            groupedResBuilders.insert_or_assign(py::str(item.first).cast<std::string>(), builders_.back().get());
        }
    }

    if (!partPredicatesObj.is_none()) {
        for (auto outer : partPredicatesObj.cast<py::dict>()) {
            ByGraph<PartPredicate> inner;
            for (auto item : py::reinterpret_borrow<py::object>(outer.second).cast<py::dict>()) {
                py::object predicate = py::reinterpret_borrow<py::object>(item.second);
                if (predicate.is_none()) {
                    continue;
                }

                inner.insert_or_assign(parseGraphId(py::reinterpret_borrow<py::object>(item.first)),
                                        [predicate](const IterQueryData &iterData) -> OrderRanges {
                    py::object result = predicate(py::cast(&iterData, py::return_value_policy::reference));

                    PyPartRanges ranges(result);
                    const OrderRanges *parsedRanges = ranges.get();
                    if (parsedRanges == nullptr) {
                        throw py::type_error("A ResGroupCollect partPredicate must return a Ranges (or a list of (start, end) bounds), not None");
                    }

                    return *parsedRanges;
                });
            }

            partPredicates.insert_or_assign(parseGraphId(py::reinterpret_borrow<py::object>(outer.first)), std::move(inner));
        }
    }

    if (!resPredicatesObj.is_none()) {
        for (auto outer : resPredicatesObj.cast<py::dict>()) {
            ByGraph<ResPredicate> inner;
            for (auto item : py::reinterpret_borrow<py::object>(outer.second).cast<py::dict>()) {
                py::object predicate = py::reinterpret_borrow<py::object>(item.second);
                if (predicate.is_none()) {
                    continue;
                }

                inner.insert_or_assign(parseGraphId(py::reinterpret_borrow<py::object>(item.first)),
                                        [predicate](const std::string &reg, const std::string &val, const IterQueryData &iterData) {
                    return predicate(reg, val, py::cast(&iterData, py::return_value_policy::reference)).cast<bool>();
                });
            }

            resPredicates.insert_or_assign(parseGraphId(py::reinterpret_borrow<py::object>(outer.first)), std::move(inner));
        }
    }

    if (!remapsObj.is_none()) {
        for (auto outer : remapsObj.cast<py::dict>()) {
            tsl::ordered_map<std::string, Remapper::RemapTarget> targets;
            for (auto item : py::reinterpret_borrow<py::object>(outer.second).cast<py::dict>()) {
                targets.insert_or_assign(py::str(item.first).cast<std::string>(),
                                          parseRemapTarget(py::reinterpret_borrow<py::object>(item.second)));
            }

            remaps.insert_or_assign(parseGraphId(py::reinterpret_borrow<py::object>(outer.first)), std::move(targets));
        }
    }

    trackKeysIsGlobal = py::isinstance<py::bool_>(trackKeysObj);
    trackKeysGlobal = trackKeysIsGlobal ? trackKeysObj.cast<bool>() : false;

    if (!trackKeysIsGlobal && !trackKeysObj.is_none()) {
        for (auto outer : trackKeysObj.cast<py::dict>()) {
            ByGraph<bool> inner;
            for (auto item : py::reinterpret_borrow<py::object>(outer.second).cast<py::dict>()) {
                inner.insert_or_assign(parseGraphId(py::reinterpret_borrow<py::object>(item.first)),
                                        py::reinterpret_borrow<py::object>(item.second).cast<bool>());
            }

            trackKeys.insert_or_assign(parseGraphId(py::reinterpret_borrow<py::object>(outer.first)), std::move(inner));
        }
    }

    if (!keysToTrackObj.is_none()) {
        for (auto outer : keysToTrackObj.cast<py::dict>()) {
            ByGraph<std::optional<std::unordered_set<std::string>>> inner;

            for (auto item : py::reinterpret_borrow<py::object>(outer.second).cast<py::dict>()) {
                py::object keysObj = py::reinterpret_borrow<py::object>(item.second);
                std::optional<std::unordered_set<std::string>> keys;

                if (!keysObj.is_none()) {
                    std::unordered_set<std::string> parsedKeys;
                    for (auto keyItem : keysObj) {
                        parsedKeys.insert(py::cast<std::string>(keyItem));
                    }
                    keys = std::move(parsedKeys);
                }

                inner.insert_or_assign(parseGraphId(py::reinterpret_borrow<py::object>(item.first)), std::move(keys));
            }

            keysToTrack.insert_or_assign(parseGraphId(py::reinterpret_borrow<py::object>(outer.first)), std::move(inner));
        }
    }
}


py::object PyResGroupCollect::resCallsToPy() const {
    py::dict result;

    for (const auto &resTypeEntry : resCalls) {
        py::dict bySrc;

        for (const auto &srcEntry : resTypeEntry.second) {
            py::dict sections;

            for (const auto &sectionEntry : srcEntry.second) {
                py::dict parts;

                for (const auto &partEntry : sectionEntry.second) {
                    py::dict calls;
                    for (const auto &callEntry : partEntry.second) {
                        calls[py::cast(callEntry.first)] = py::make_tuple(callEntry.second.val,
                                                                          callEntry.second.query.has_value()
                                                                              ? py::cast(*callEntry.second.query)
                                                                              : py::none());
                    }

                    parts[py::cast(partEntry.first)] = std::move(calls);
                }

                sections[py::str(sectionEntry.first)] = std::move(parts);
            }

            bySrc[graphIdToPy(srcEntry.first)] = std::move(sections);
        }

        result[graphIdToPy(resTypeEntry.first)] = std::move(bySrc);
    }

    return result;
}


void initCppResGroupCollect(pybind11::module_ &m) {
    auto cls = py::class_<PyResGroupCollect, PyBaseIniGraphGroupEdit, py::smart_holder>(m, "ResGroupCollect", R"doc(
This class inherits from :class:`BaseIniGraphGroupEdit`

Creates the :class:`IniSectionGraph` for a particular group of resources

Where :class:`ResRegCollect` handles one resource at a time, this handles several that belong
together and works out which combinations of them can actually co-occur -- two resources belong in
the same group only if the conditional branches they live under are simultaneously satisfiable

.. warning::
    The references are collected once, from the graphs as they are when this edit runs, and the groups and replicas are built
    from that set. Nothing updates them afterwards: a later edit that renames, copies, moves or removes a section
    holding one of the references leaves them describing where the references used to be. Order it after the
    edits that reshape the graphs it reads

Parameters
----------
resGroupTypes: List[:class:`str`]
    The unique names for the type of resource groups

srcRegs: Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], :class:`str`]]
    The different registers that reference the particular resource :raw-html:`<br />` :raw-html:`<br />`

    * The outer keys are the mod object for a particular type of resource in a resource group
    * The inner keys are the location of which :class:`IniSectionGraph` to search for
    * The values are the source registers

resEdits: Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Dict[:class:`str`, :class:`BaseResEdit`]]
    Describes how each resource in a resource group should be built :raw-html:`<br />` :raw-html:`<br />`

    * The outer keys are the mod object for a particular type of resource in a resource group
    * The inner keys are the names for the type of resource groups
    * The values are the edits for the type of resource

groupedResBuilders: Dict[:class:`str`, Union[:class:`IniGroupedResBuilder`, Callable[[Optional[:class:`Z3Predicate`], :class:`bool`], :class:`IniGroupedResource`]]]
    The builders used to construct a type of grouped resource :raw-html:`<br />` :raw-html:`<br />`

    A builder may also be a plain callable ``(query, isBuilt) -> group``: it is handed the query of the group it builds
    (see ``beginGroup`` below) and must build the group with that ``isBuilt`` :raw-html:`<br />` :raw-html:`<br />`

    A builder whose group depends on which state of the mod it is built for (one ``$swapvar`` branch of a merged
    master) may define ``beginGroup(query)``: it is called before each ``build`` with the :class:`Z3Predicate` every
    resource of that group co-occurs under, or ``None`` for a group with no condition. Test a condition read off the
    ``.ini`` against it with :meth:`combineQueries`

partPredicates: Optional[Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Callable[[:class:`SectionIterQueryData`], :class:`Ranges`]]]]
    The predicates for which particular order indices to process for some :class:`IfContentPart` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

resPredicates: Optional[Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Callable[[:class:`str`, :class:`str`, :class:`SectionIterQueryData`], :class:`bool`]]]]
    The predicates to check whether some reference to the resource should be used :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

remaps: Optional[Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Dict[:class:`str`, Union[Tuple[:class:`int`, :class:`str`, :class:`str`], Tuple[:class:`int`, :class:`str`, :class:`str`, Callable[[:class:`str`], :class:`str`]]]]]]
    Whether to remap the graphs searched from :attr:`srcRegs`. The values follow the same format as
    :attr:`GraphGroupRemap.remap` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

trackKeys: Union[:class:`bool`, Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], :class:`bool`]]]
    Whether to track the `KVPs`_ in the .ini file when searching for particular resources :raw-html:`<br />` :raw-html:`<br />`

    If this parameter is a boolean, this flag will be globally used for all graphs :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

keysToTrack: Optional[Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Optional[Set[:class:`str`]]]]]
    Specific keys to track in the .ini file when searching particular resources :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

resGroupTypesSameTopology: :class:`bool`
    A flag used to enable an optimization to reduce the number of `satisfiable (SAT) problems`_
    needed to be computed when there are multiple types of resource groups. The flag assumes that
    each resource type for all types of resource groups have the same topology :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

id: Optional[:class:`int`]
    The unique id for this object. If this value is ``None``, then an id is autogenerated :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

optionalResTypes: Optional[Set[Tuple[:class:`int`, :class:`str`, :class:`str`]]]
    The resource types (keys of ``srcRegs``) a group may lack: a member some states of the mod do not have. A group that
    takes one keeps the rest of its states as a group of its own -- see :attr:`optionalResTypes` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``, every type required

inputResTypes: Optional[Set[Tuple[:class:`int`, :class:`str`, :class:`str`]]]
    See :attr:`inputResTypes` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

perFileResTypes: Optional[Set[Tuple[:class:`int`, :class:`str`, :class:`str`]]]
    See :attr:`perFileResTypes` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

onlyWhen: :class:`str`
    See :attr:`BaseIniPartEdit.onlyWhen` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``""``

onlyWhenKey: Optional[Tuple[:class:`str`, :class:`str`]]
    See :attr:`BaseIniPartEdit.onlyWhenKey` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``
    )doc");

    cls.def(py::init([](py::object resGroupTypes, py::object srcRegs, py::object resEdits, py::object groupedResBuilders,
                        py::object partPredicates, py::object resPredicates, py::object remaps, py::object trackKeys,
                        py::object keysToTrack, bool resGroupTypesSameTopology, const py::object &id,
                        const py::object &optionalResTypes, const py::object &inputResTypes, const py::object &perFileResTypes,
                        std::string onlyWhen, std::optional<std::pair<std::string, std::string>> onlyWhenKey) {
        auto edit = std::make_unique<PyResGroupCollect>(std::move(resGroupTypes), std::move(srcRegs), std::move(resEdits),
                                                         std::move(groupedResBuilders), std::move(partPredicates),
                                                         std::move(resPredicates), std::move(remaps), std::move(trackKeys),
                                                         std::move(keysToTrack), resGroupTypesSameTopology, id, optionalResTypes);
        if (!inputResTypes.is_none()) {
            for (auto item : inputResTypes) {
                edit->inputResTypes.insert(parseGraphId(py::reinterpret_borrow<py::object>(item)));
            }
        }
        if (!perFileResTypes.is_none()) {
            for (auto item : perFileResTypes) {
                edit->perFileResTypes.insert(parseGraphId(py::reinterpret_borrow<py::object>(item)));
            }
        }
        edit->onlyWhen = std::move(onlyWhen);
        edit->onlyWhenKey = std::move(onlyWhenKey);
        return edit;
    }), py::arg("resGroupTypes"), py::arg("srcRegs"), py::arg("resEdits"), py::arg("groupedResBuilders"),
        py::arg("partPredicates") = py::none(), py::arg("resPredicates") = py::none(), py::arg("remaps") = py::none(),
        py::arg("trackKeys") = false, py::arg("keysToTrack") = py::none(), py::arg("resGroupTypesSameTopology") = false,
        py::arg("id") = py::none(), py::arg("optionalResTypes") = py::none(), py::arg("inputResTypes") = py::none(),
        py::arg("perFileResTypes") = py::none(), py::arg("onlyWhen") = std::string(), py::arg("onlyWhenKey") = py::none());

    cls.def_property("perFileResTypes", [](const PyResGroupCollect &self) {
        py::set result;
        for (const auto &graphId : self.perFileResTypes) {
            result.add(py::make_tuple(graphId.iniIndex, graphId.modObj.first, graphId.modObj.second));
        }
        return result;
    }, [](PyResGroupCollect &self, const py::object &types) {
        self.perFileResTypes.clear();
        if (!types.is_none()) {
            for (auto item : types) {
                self.perFileResTypes.insert(parseGraphId(py::reinterpret_borrow<py::object>(item)));
            }
        }
    }, py::doc(R"doc(
Set[Tuple[:class:`int`, :class:`str`, :class:`str`]]: The resource types written ONCE per file the mod names: every group
naming the file takes the same copy, named without a replica id, rather than a copy each -- eg. a light map edited against
the diffuse beside it, one edited file per source light map whichever states pair it. Its references are rewritten in
place, with no ``if`` around them: the copy is the same wherever a reference is reached
    )doc"));

    cls.def_property("inputResTypes", [](const PyResGroupCollect &self) {
        py::set result;
        for (const auto &graphId : self.inputResTypes) {
            result.add(py::make_tuple(graphId.iniIndex, graphId.modObj.first, graphId.modObj.second));
        }
        return result;
    }, [](PyResGroupCollect &self, const py::object &types) {
        self.inputResTypes.clear();
        if (!types.is_none()) {
            for (auto item : types) {
                self.inputResTypes.insert(parseGraphId(py::reinterpret_borrow<py::object>(item)));
            }
        }
    }, py::doc(R"doc(
Set[Tuple[:class:`int`, :class:`str`, :class:`str`]]: The resource types a group READS and does not write: each member is
collected and paired with the others of its state like any member, and handed to the builder as the file the mod names,
but no copy of its section is declared and no reference to it is rewritten -- eg. a merge's other components, whose
buffers are read into the merged ones only the first component's references take
    )doc"));

    cls.def_property("resGroupTypes", [](const PyResGroupCollect &self) { return self.resGroupTypesObj; },
                     [](PyResGroupCollect &self, py::object value) { self.resGroupTypesObj = std::move(value); self.refresh(nullptr); },
                     py::doc(R"doc(List[:class:`str`]: The unique names for the type of resource groups)doc"));

    cls.def_property("srcRegs", [](const PyResGroupCollect &self) { return self.srcRegsObj; },
                     [](PyResGroupCollect &self, py::object value) { self.srcRegsObj = std::move(value); self.refresh(nullptr); },
                     py::doc(R"doc(
Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], :class:`str`]]:
The different registers that reference the particular resource
    )doc"));

    cls.def_property("resEdits", [](const PyResGroupCollect &self) { return self.resEditsObj; },
                     [](PyResGroupCollect &self, py::object value) { self.resEditsObj = std::move(value); self.refresh(nullptr); },
                     py::doc(R"doc(
Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Dict[:class:`str`, :class:`BaseResEdit`]]:
Describes how each resource in a resource group should be built
    )doc"));

    cls.def_property("groupedResBuilders", [](const PyResGroupCollect &self) { return self.groupedResBuildersObj; },
                     [](PyResGroupCollect &self, py::object value) { self.groupedResBuildersObj = std::move(value); self.refresh(nullptr); },
                     py::doc(R"doc(
Dict[:class:`str`, :class:`IniGroupedResBuilder`]: The builders used to construct a type of grouped
resource
    )doc"));

    cls.def_property("partPredicates", [](const PyResGroupCollect &self) { return self.partPredicatesObj; },
                     [](PyResGroupCollect &self, py::object value) { self.partPredicatesObj = std::move(value); self.refresh(nullptr); },
                     py::doc(R"doc(
Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Callable]]:
The predicates for which particular order indices to process for some :class:`IfContentPart`
    )doc"));

    cls.def_property("resPredicates", [](const PyResGroupCollect &self) { return self.resPredicatesObj; },
                     [](PyResGroupCollect &self, py::object value) { self.resPredicatesObj = std::move(value); self.refresh(nullptr); },
                     py::doc(R"doc(
Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Callable]]:
The predicates to check whether some reference to the resource should be used
    )doc"));

    cls.def_property("remaps", [](const PyResGroupCollect &self) { return self.remapsObj; },
                     [](PyResGroupCollect &self, py::object value) { self.remapsObj = std::move(value); self.refresh(nullptr); },
                     py::doc(R"doc(
Optional[Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Dict[:class:`str`, Tuple]]]: Whether
to remap the graphs searched from :attr:`srcRegs`
    )doc"));

    cls.def_property("trackKeys", [](const PyResGroupCollect &self) { return self.trackKeysObj; },
                     [](PyResGroupCollect &self, py::object value) { self.trackKeysObj = std::move(value); self.refresh(nullptr); },
                     py::doc(R"doc(
Union[:class:`bool`, Dict]: Whether to track the `KVPs`_ in the .ini file when searching for
particular resources
    )doc"));

    cls.def_property("keysToTrack", [](const PyResGroupCollect &self) { return self.keysToTrackObj; },
                     [](PyResGroupCollect &self, py::object value) { self.keysToTrackObj = std::move(value); self.refresh(nullptr); },
                     py::doc(R"doc(
Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Optional[Set[:class:`str`]]]]:
Specific keys to track in the .ini file when searching particular resources
    )doc"));

    cls.def_static("combineQueries", [](const AGRC::Z3Predicate& a, const AGRC::Z3Predicate& b, AGRC::Z3Context* targetZ3Ctx) {
        return PyResGroupCollectCore::combineQueries(a, b, targetZ3Ctx);
    }, py::arg("a"), py::arg("b"), py::arg("targetZ3Ctx") = nullptr, py::doc(R"doc(
Combines two queries with a logical AND, tolerating them belonging to *different* :class:`Z3Context`\s

Whichever operand does not already belong to ``targetZ3Ctx`` is reparented into it first -- the only way to combine two
`Z3`_ predicates of different contexts, such as the query a :class:`ResGroupCollect` hands a builder's ``beginGroup``
and a condition read off the ``.ini`` file

Parameters
----------
a: :class:`Z3Predicate`
    The first query

b: :class:`Z3Predicate`
    The second query

targetZ3Ctx: Optional[:class:`Z3Context`]
    The context the result belongs to. ``None`` skips reparenting, which is only correct when ``a`` and ``b`` already
    share a context :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

Raises
------
ValueError
    If reparenting either query into ``targetZ3Ctx`` fails

Returns
-------
:class:`Z3Predicate`
    ``a`` AND ``b``
    )doc"));

    cls.def_readwrite("resGroupTypesSameTopology", &PyResGroupCollect::resGroupTypesSameTopology, py::doc(R"doc(
:class:`bool`: Whether each resource type for all types of resource groups have the same topology
    )doc"));

    cls.def_property("optionalResTypes", &PyResGroupCollect::optionalResTypesToPy, &PyResGroupCollect::setOptionalResTypes,
                     py::doc(R"doc(
Set[Tuple[:class:`int`, :class:`str`, :class:`str`]]: The resource types a group may lack -- a member some states of the
mod do not have (its register is ``null`` there, or not bound). Every other type is required: a group missing one is no
group. A group that takes a resource of an optional type keeps the rest of its states as a group of its own (its query AND
NOT the resource's), so a member drawn in only some states does not drop the others. **Default**: empty
    )doc"));

    cls.def_readwrite("id", &PyResGroupCollect::id, py::doc(R"doc(
:class:`int`: The unique id for this object
    )doc"));

    cls.def_property_readonly("resCalls", &PyResGroupCollect::resCallsToPy, py::doc(R"doc(
Dict: The calls to each resource, keyed by resource type, then source graph, then `section`_ name,
then part id, then order index. The values are ``(resource section name, query)`` tuples

.. note::
    This is scratch state, rebuilt by every :meth:`edit` and cleared again afterwards. Reading it
    back gives a freshly built ``dict``, not a live view
    )doc"));

    cls.def("clear", [](PyResGroupCollect &self) {
        self.refresh(nullptr);
        self.Core::clear();
    }, py::doc(R"doc(Clears :attr:`resCalls` and every resource edit's own saved state)doc"));

    cls.def("edit", [](PyResGroupCollect &self, py::list graphGroups, const py::object &modType, const std::string &modName) {
        PyIniResEditContext ctx(py::none(), modType);
        self.refresh(&ctx);
        // Same per-call modType forward ResRegCollect does -- see refreshResEdit. The edits here
        // are keyed by graph as well as by subtype, so this is the nested version of that loop.
        for (const auto &graphEntry : self.resEdits) {
            for (const auto &resEditEntry : graphEntry.second) {
                refreshResEdit(resEditEntry.second, modType);
            }
        }

        PyIniGraphGroups groups(graphGroups);
        // nullptr for modType: nothing here reads it directly, and the Python-side ModType has no
        // C++ counterpart to cast to -- the resource edits get it through their own context.
        self.Core::edit(groups, nullptr, modName);
        return graphGroups;
    }, py::arg("graphGroups"), py::arg("modType"), py::arg("modName") = "", py::doc(R"doc(
Collects and groups the references to the resources

.. note::
    With no .ini file there is nothing to build the resources *for*, so this collects and groups but
    builds nothing

Parameters
----------
graphGroups: List[:class:`IniGraphGroup`]
    The group of graphs to edit for each .ini file

modType: Optional[:class:`ModType`]
    The type of mod to fix

modName: :class:`str`
    The name of the mod to fix to :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``""``

Returns
-------
List[:class:`IniGraphGroup`]
    The same list that was passed in, after editing
    )doc"));

    cls.def("editFromIni", [](PyResGroupCollect &self, py::list graphGroups, const py::object &ini, const py::object &modType,
                              const std::string &modName) {
        PyIniResEditContext ctx(ini, modType);
        self.refresh(&ctx);
        // Same per-call modType forward ResRegCollect does -- see refreshResEdit. The edits here
        // are keyed by graph as well as by subtype, so this is the nested version of that loop.
        for (const auto &graphEntry : self.resEdits) {
            for (const auto &resEditEntry : graphEntry.second) {
                refreshResEdit(resEditEntry.second, modType);
            }
        }

        PyIniGraphGroups groups(graphGroups);
        self.Core::editWithContext(groups, ctx, nullptr, modName);
        return graphGroups;
    }, py::arg("graphGroups"), py::arg("ini"), py::arg("modType"), py::arg("modName") = "", py::doc(R"doc(
Collects, groups, replicates and connects the resources for 'ini'

Parameters
----------
graphGroups: List[:class:`IniGraphGroup`]
    The group of graphs to edit for each .ini file

ini: :class:`IniFile`
    The associated original .ini file

modType: :class:`ModType`
    The type of mod to fix

modName: :class:`str`
    The name of the mod to fix to :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``""``

Returns
-------
List[:class:`IniGraphGroup`]
    The same list that was passed in, after editing
    )doc"));
}
