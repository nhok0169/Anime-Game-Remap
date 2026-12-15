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

#include "PyRegFillMissing.h"

#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include <pybind11/stl.h>

#include "../../../iftemplate/PyIfContentPart.h"
#include "../../../../constants/PyConstantEnums.h"
#include "../regEdits/PyBaseRegEdit.h"  // reuses PyPartRanges (the "a bound Ranges, or a raw list
                                        // of bounds" resolver) for a partFilter's return value


AGRC::DownloadMode parseIniDownloadMode(const py::object &ini) {
    if (ini.is_none() || !py::hasattr(ini, "downloadMode")) {
        return AGRC::DownloadMode::Normal;
    }
    return toDownloadMode(ini.attr("downloadMode"), false);
}


PyRegFillMissing::FillMissingFunc parseFillMissing(const py::object &fillMissing, const std::string &reg, bool toFront) {
    // The isinstance checks are deliberately str-then-list, in that order, matching the
    // pure-Python original's own _getFillMissingFunc chain.
    if (py::isinstance<py::str>(fillMissing)) {
        return PyRegFillMissing::makeFillMissing(reg, py::str(fillMissing).cast<std::string>(), toFront);
    }

    if (py::isinstance<py::list>(fillMissing)) {
        std::vector<std::pair<std::string, std::string>> kvps;
        for (auto item : fillMissing) {
            py::sequence kvp = py::reinterpret_borrow<py::object>(item).cast<py::sequence>();
            if (kvp.size() < 2) {
                throw py::type_error("Every entry of a 'fillMissing' list must be a (key, value) tuple");
            }

            kvps.emplace_back(py::str(kvp[0]).cast<std::string>(), py::str(kvp[1]).cast<std::string>());
        }

        return PyRegFillMissing::makeFillMissing(std::move(kvps), toFront);
    }

    if (fillMissing.is_none() || !PyCallable_Check(fillMissing.ptr())) {
        return {};
    }

    // Captures the Python object by value: the resulting std::function only ever runs synchronously
    // inside a binding call, so the GIL is always held when it is invoked.
    py::object func = fillMissing;
    return [func](PyIfContentPart &part) {
        func(py::cast(&part, py::return_value_policy::reference));
    };
}


std::optional<PyRegFillMissing::KeySet> parseKeysToTrack(const py::object &keysToTrack) {
    // None means "every key", not "no keys" -- see this function's own doc comment.
    if (keysToTrack.is_none()) {
        return std::nullopt;
    }

    PyRegFillMissing::KeySet result;
    for (auto key : keysToTrack) {
        result.insert(py::str(key).cast<std::string>());
    }

    return result;
}


// Publishes 'ini' on a PyRegFillMissing for the lifetime of one forwarded 'edit' call -- see
// PyRegFillMissing::currentIni's own note.
std::unordered_map<const PyRegFillMissing *, py::object> &currentInis() {
    static auto *inis = new std::unordered_map<const PyRegFillMissing *, py::object>();   // never freed: see defaultPartFilter's note
    return *inis;
}

py::object currentIniOf(const PyRegFillMissing &edit) {
    const auto found = currentInis().find(&edit);
    return found == currentInis().end() ? py::none() : found->second;
}

class CurrentIniScope {
    public:
        CurrentIniScope(PyRegFillMissing &edit, py::object ini): edit_(edit), previous_(currentIniOf(edit)) {
            currentInis()[&edit_] = std::move(ini);
        }

        ~CurrentIniScope() {
            if (previous_.is_none()) {
                currentInis().erase(&edit_);
            } else {
                currentInis()[&edit_] = std::move(previous_);
            }
        }

        CurrentIniScope(const CurrentIniScope&) = delete;
        CurrentIniScope& operator=(const CurrentIniScope&) = delete;

    private:
        PyRegFillMissing &edit_;
        py::object previous_;
};


PyRegFillMissing::PartFilter parsePartFilter(const py::object &partFilter, py::object modType, py::object ini) {
    if (partFilter.is_none() || !PyCallable_Check(partFilter.ptr())) {
        return {};
    }

    // Captured by value: the resulting std::function only ever runs synchronously inside a binding
    // call, so the GIL is always held when it is invoked.
    py::object heldFilter = partFilter;
    py::object heldModType = std::move(modType);
    py::object heldIni = std::move(ini);

    return [heldFilter, heldModType, heldIni](const PyRegFillMissing::IterData &iterData, const AGRC::ModType *,
                                               AGRC::IniFile *) -> PyRegFillMissing::OrderRanges {
        // The captured Python modType/ini are handed over rather than the core's own (always-null)
        // pointers -- same shape, and same reason, as PyGraphGroupEdit's own keyFilters.
        py::object result = heldFilter(py::cast(&iterData, py::return_value_policy::reference), heldModType, heldIni);

        PyPartRanges ranges(result);
        const PyRegFillMissing::OrderRanges *parsedRanges = ranges.get();
        if (parsedRanges == nullptr) {
            throw py::type_error("A RegFillMissing partFilter must return a Ranges (or a list of (start, end) bounds), not None");
        }

        return *parsedRanges;
    };
}


// 'fillMissing' as the edit holds it: the value given and the function made of it with the edit's register and mode,
// together, so it reads back and is made again when the register or the mode changes
struct PyFillMissing {
    py::object given;
    PyRegFillMissing::FillMissingFunc made;

    void operator()(PyIfContentPart &part) const {
        if (made) {
            py::gil_scoped_acquire gil;
            made(part);
        }
    }
};

void setFillMissing(PyRegFillMissing &edit, const py::object &given) {
    edit.fillMissing = PyFillMissing{given, parseFillMissing(given, edit.reg, edit.fillMode == AGRC::RegFillMissingMode::TopdownCover)};
}

py::object fillMissingGiven(const PyRegFillMissing &edit) {
    const PyFillMissing *own = edit.fillMissing ? edit.fillMissing.target<PyFillMissing>() : nullptr;
    return own != nullptr ? own->given : (edit.fillMissing ? py::object(py::cast(edit.fillMissing)) : py::none());
}

// after the register or the mode changes: the function made again from what was given
void remakeFillMissing(PyRegFillMissing &edit) {
    if (edit.fillMissing && edit.fillMissing.target<PyFillMissing>() != nullptr) {
        setFillMissing(edit, fillMissingGiven(edit));
    }
}

py::object keysToTrackToPy(const std::optional<PyRegFillMissing::KeySet> &keys) {
    if (!keys.has_value()) {
        return py::none();
    }
    py::set result;
    for (const std::string &key : *keys) {
        result.add(key);
    }
    return result;
}


void initCppRegFillMissing(pybind11::module_ &m) {
    py::class_<PyRegFillMissing, PyBaseIniGraphEdit, py::smart_holder> cls(m, "RegFillMissing", R"doc(
This class inherits from :class:`BaseIniGraphEdit`

Fills the :class:`IfContentPart`\s of some caller/callee graph that are missing a particular
register

Parameters
----------
reg: :class:`str`
    The register to search for

fillMissing: Union[:class:`str`, List[Tuple[:class:`str`, :class:`str`]], Callable[[:class:`IfContentPart`], Any]]
    How to fill in the :class:`IfContentPart`\s with their corresponding values :raw-html:`<br />` :raw-html:`<br />`

    If this argument is a string, will add the following line to: ``reg = fillMissing``
    If this argument is a list of tuples, will add the `KVPs`_ specified by each tuple into the missing part
    Otherwise, will modify the missing part according to the specified function

fillMode: Optional[:class:`RegFillMissingMode`]
    What mode used to search and fill the missing register :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``RegFillMissingMode.FillMissing``

dependOnDownload: :class:`bool`
    Whether the editting is dependent on :attr:`IniFile.downloadMode` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

trackKeys: :class:`bool`
    Whether to keep track of the `KVPs`_ seen so far for colouring while walking the graph, so that
    the ``partFilter`` given to :meth:`edit` receives a populated
    :attr:`SectionIterData.colouring` to decide from :raw-html:`<br />` :raw-html:`<br />`

    When ``False``, that ``colouring`` is ``None`` and a filter can only discriminate on the part
    or the `section`_ itself :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

keysToTrack: Optional[Set[:class:`str`]]
    Which keys 'trackKeys' should colour :raw-html:`<br />` :raw-html:`<br />`

    If this value is ``None``, then **every** key is tracked :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

coverOnlyUncovered: :class:`bool`
    See :attr:`coverOnlyUncovered` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

everyMissingPart: :class:`bool`
    See :attr:`everyMissingPart` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

skipWhen: Optional[Tuple[:class:`str`, :class:`str`]]
    See :attr:`skipWhen` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

bindBefore: Optional[:class:`str`]
    See :attr:`bindBefore` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

coverRegs: List[:class:`str`]
    See :attr:`coverRegs` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``[]``

onlyWhenAbsent: :class:`bool`
    See :attr:`onlyWhenAbsent` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

countMissingElse: :class:`bool`
    See :attr:`countMissingElse` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

valueVariable: :class:`str`
    See :attr:`valueVariable` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``""``

elseWhereVariable: :class:`str`
    See :attr:`elseWhereVariable` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``""``
    )doc");

    // py::init(factory) rather than py::init<...>(): the core class owns std::function members
    // through its own and its base's typedefs, and a factory returning a unique_ptr avoids ever
    // needing to move-construct the class itself -- see PyGraphRemove.cpp's identical note.
    cls.def(py::init([](std::string reg, py::object fillMissing, py::object fillMode, bool dependOnDownload,
                        bool trackKeys, py::object keysToTrack, bool coverOnlyUncovered, bool everyMissingPart,
                        py::object skipWhen, py::object bindBefore, py::object coverRegs, bool onlyWhenAbsent,
                        bool countMissingElse, std::string valueVariable, std::string elseWhereVariable) {
        auto edit = std::make_unique<PyRegFillMissing>(std::move(reg));
        edit->valueVariable = std::move(valueVariable);
        edit->elseWhereVariable = std::move(elseWhereVariable);
        edit->coverOnlyUncovered = coverOnlyUncovered;
        edit->everyMissingPart = everyMissingPart;
        edit->onlyWhenAbsent = onlyWhenAbsent;
        edit->countMissingElse = countMissingElse;
        if (!coverRegs.is_none()) {
            edit->coverRegs = coverRegs.cast<std::vector<std::string>>();
        }
        if (!skipWhen.is_none()) {
            py::sequence kvp = skipWhen.cast<py::sequence>();
            if (kvp.size() != 2) {
                throw py::type_error("'skipWhen' must be a (key, value) tuple or None");
            }
            edit->skipWhen = std::make_pair(py::str(kvp[0]).cast<std::string>(), py::str(kvp[1]).cast<std::string>());
        }
        if (!bindBefore.is_none()) {
            edit->bindBefore = py::str(bindBefore).cast<std::string>();
        }
        // an omitted 'fillMode' is RegFillMissingMode.FillMissing
        edit->fillMode = fillMode.is_none() ? AGRC::RegFillMissingMode::FillMissing : toRegFillMissingMode(fillMode);
        edit->dependOnDownload = dependOnDownload;
        edit->trackKeys = trackKeys;
        edit->keysToTrack = parseKeysToTrack(keysToTrack);
        setFillMissing(*edit, fillMissing);
        return edit;
    }), py::arg("reg"), py::arg("fillMissing"), py::arg("fillMode") = py::none(), py::arg("dependOnDownload") = false,
        py::arg("trackKeys") = false, py::arg("keysToTrack") = py::none(), py::arg("coverOnlyUncovered") = false,
        py::arg("everyMissingPart") = false, py::arg("skipWhen") = py::none(), py::arg("bindBefore") = py::none(),
        py::arg("coverRegs") = py::none(), py::arg("onlyWhenAbsent") = false, py::arg("countMissingElse") = false,
        py::arg("valueVariable") = std::string(), py::arg("elseWhereVariable") = std::string());

    cls.def_readwrite("elseWhereVariable", &PyRegFillMissing::elseWhereVariable, py::doc(R"doc(
:class:`str`: Under ``RegFillMissingMode.FillMissingElse``, the name of a variable holding a :class:`Z3Predicate` -- the
states the mod draws in -- read from the list the edit runs in: an ``else`` is added only where it can run in one of them
(the 'where' of :meth:`addMissingElses`). Empty, or a variable that does not exist, adds an ``else`` to every chain that
needs one
    )doc"));

    cls.def_readwrite("valueVariable", &PyRegFillMissing::valueVariable, py::doc(R"doc(
:class:`str`: The name of a variable whose value, as text (:meth:`GraphEditVariables.text`), is what the edit fills --
``<reg> = <the variable>``, read from the list the edit runs in -- in place of :attr:`fillMissing`. Empty, or a variable
that does not exist, fills with :attr:`fillMissing`
    )doc"));

    cls.def_property("reg", [](const PyRegFillMissing &self) {
        return self.reg;
    }, [](PyRegFillMissing &self, std::string reg) {
        self.reg = std::move(reg);
        remakeFillMissing(self);
    }, py::doc(R"doc(
:class:`str`: The register to search for
    )doc"));

    cls.def_property("fillMissing", [](const PyRegFillMissing &self) {
        return fillMissingGiven(self);
    }, [](PyRegFillMissing &self, py::object fillMissing) {
        setFillMissing(self, fillMissing);
    }, py::doc(R"doc(
Union[:class:`str`, List[Tuple[:class:`str`, :class:`str`]], Callable[[:class:`IfContentPart`], Any]]: How to
fill in the :class:`IfContentPart`\s with their corresponding values
    )doc"));

    cls.def_property("fillMode", [](const PyRegFillMissing &self) {
        return enumMember(self.fillMode);
    }, [](PyRegFillMissing &self, py::object fillMode) {
        self.fillMode = toRegFillMissingMode(fillMode);
        remakeFillMissing(self);
    }, py::doc(R"doc(
:class:`RegFillMissingMode`: What mode used to search and fill the missing register
    )doc"));

    cls.def_property("dependOnDownload", [](const PyRegFillMissing &self) {
        return self.dependOnDownload;
    }, [](PyRegFillMissing &self, bool dependOnDownload) {
        self.dependOnDownload = dependOnDownload;
    }, py::doc(R"doc(
:class:`bool`: Whether the editting is dependent on :attr:`IniFile.downloadMode`
    )doc"));

    cls.def_property("onlyWhenAbsent", [](const PyRegFillMissing &self) {
        return self.onlyWhenAbsent;
    }, [](PyRegFillMissing &self, bool onlyWhenAbsent) {
        self.onlyWhenAbsent = onlyWhenAbsent;
    }, py::doc(R"doc(
:class:`bool`: Whether a cover (``TopdownCover`` / ``BottomCover``) fills only when NO part of the graph -- the
roots and every section they ``run`` -- has the register at all. A cover otherwise lands on every path of a
section that draws on some of them (an ``if`` / ``else if`` chain with no ``else``), each variant's draw
included. ``FillMissing`` is not affected. **Default**: ``False``
    )doc"));

    cls.def_property("coverOnlyUncovered", [](const PyRegFillMissing &self) {
        return self.coverOnlyUncovered;
    }, [](PyRegFillMissing &self, bool coverOnlyUncovered) {
        self.coverOnlyUncovered = coverOnlyUncovered;
    }, py::doc(R"doc(
:class:`bool`: Whether a cover (``TopdownCover`` / ``BottomCover``) fills only the roots that do not bind the register
on every path through them. A cover otherwise fills EVERY root once some root lacks it. ``FillMissing`` is not affected.
**Default**: ``False``
    )doc"));

    cls.def_property("everyMissingPart", [](const PyRegFillMissing &self) {
        return self.everyMissingPart;
    }, [](PyRegFillMissing &self, bool everyMissingPart) {
        self.everyMissingPart = everyMissingPart;
    }, py::doc(R"doc(
:class:`bool`: Whether ``FillMissing`` fills EVERY part that lacks the register itself, each in place, rather than only
the parts the fill bubbles up to (one part holding all the branches that lack it, or the end of a guarded branch). Covers
are not affected. **Default**: ``False``
    )doc"));

    cls.def_property("coverRegs", [](const PyRegFillMissing &self) {
        return self.coverRegs;
    }, [](PyRegFillMissing &self, std::vector<std::string> coverRegs) {
        self.coverRegs = std::move(coverRegs);
    }, py::doc(R"doc(
List[:class:`str`]: Other registers ANY of which, bound on every path through a root, count as binding the register
there too -- for a cover only. For a role the mods of one character write at different registers: a texture bound at
either layout's register means the mod brings its own. **Default**: empty
    )doc"));

    cls.def_property("bindBefore", [](const PyRegFillMissing &self) -> py::object {
        if (!self.bindBefore.has_value()) {
            return py::none();
        }
        return py::str(*self.bindBefore);
    }, [](PyRegFillMissing &self, const py::object &bindBefore) {
        if (bindBefore.is_none()) {
            self.bindBefore = std::nullopt;
            return;
        }
        self.bindBefore = py::str(bindBefore).cast<std::string>();
    }, py::doc(R"doc(
Optional[:class:`str`]: A key a binding has to come BEFORE to cover a root -- for a cover only. The usual one is
``"drawindexed"``: a `section`_ that draws before it binds a texture draws with whatever was bound before it, so a root
whose first part holding either key has this key first counts as uncovered, and the cover lands at its top (where the
section's own binding still overrides it for the draws after). **Default**: ``None``, a binding anywhere covers
    )doc"));

    cls.def_property("countMissingElse", [](const PyRegFillMissing &self) {
        return self.countMissingElse;
    }, [](PyRegFillMissing &self, bool countMissingElse) {
        self.countMissingElse = countMissingElse;
    }, py::doc(R"doc(
:class:`bool`: Whether a cover (``TopdownCover`` / ``BottomCover``) also counts an ``if`` / ``else if`` chain
with no ``else`` as leaving a path without the register -- the path where none of its conditions holds (see
:meth:`IniSectionGraph.isKeyFullyCover`). ``FillMissing`` is not affected. **Default**: ``False``
    )doc"));

    cls.def_property("skipWhen", [](const PyRegFillMissing &self) -> py::object {
        if (!self.skipWhen.has_value()) {
            return py::none();
        }
        return py::make_tuple(py::str(self.skipWhen->first), py::str(self.skipWhen->second));
    }, [](PyRegFillMissing &self, const py::object &skipWhen) {
        if (skipWhen.is_none()) {
            self.skipWhen = std::nullopt;
            return;
        }

        py::sequence kvp = skipWhen.cast<py::sequence>();
        if (kvp.size() != 2) {
            throw py::type_error("'skipWhen' must be a (key, value) tuple or None");
        }
        self.skipWhen = std::make_pair(py::str(kvp[0]).cast<std::string>(), py::str(kvp[1]).cast<std::string>());
    }, py::doc(R"doc(
Optional[Tuple[:class:`str`, :class:`str`]]: A `KVP`_ that keeps a part from being filled -- a part already
carrying this key with this value (compared stripped and case-insensitively, as 3dmigoto reads it) is left
as it is, in every :attr:`fillMode`. The usual one is ``("handling", "skip")``: a part that skips the draw
draws nothing on the mod's own character, so it is given no ``drawindexed`` either. **Default**: ``None``
    )doc"));

    cls.def_property("trackKeys", [](const PyRegFillMissing &self) {
        return self.trackKeys;
    }, [](PyRegFillMissing &self, bool trackKeys) {
        self.trackKeys = trackKeys;
    }, py::doc(R"doc(
:class:`bool`: Whether to keep track of the `KVPs`_ seen so far for colouring while walking the
graph, so that the ``partFilter`` given to :meth:`edit` receives a populated
:attr:`SectionIterData.colouring`
    )doc"));

    cls.def_property("keysToTrack", [](const PyRegFillMissing &self) {
        return keysToTrackToPy(self.keysToTrack);
    }, [](PyRegFillMissing &self, py::object keysToTrack) {
        self.keysToTrack = parseKeysToTrack(keysToTrack);
    }, py::doc(R"doc(
Optional[Set[:class:`str`]]: Which keys :attr:`trackKeys` should colour, or ``None`` for every key
    )doc"));

    cls.def_static("fillMissingGraph", [](py::object graph, const std::string &reg, const py::object &fillMissing) {
        PyIniSectionGraph &parsedGraph = parseGraphArg(graph);
        PyRegFillMissing::fillMissingGraph(parsedGraph, reg, parseFillMissing(fillMissing, reg, false));
        return graph;
    }, py::arg("graph"), py::arg("reg"), py::arg("fillMissing"), py::doc(R"doc(
Fills the :class:`IfContentPart`\s from 'graph' that are missing 'reg'

Each part is filled at most once, even when it is reachable from more than one `section`_

Parameters
----------
graph: :class:`IniSectionGraph`
    The graph to search

reg: :class:`str`
    The register to search

fillMissing: Union[:class:`str`, List[Tuple[:class:`str`, :class:`str`]], Callable[[:class:`IfContentPart`], Any]]
    How to modify the parts that are missing the desired register -- the same three shapes
    :attr:`fillMissing` accepts

Returns
-------
:class:`IniSectionGraph`
    The same graph that was passed in, with its missing parts filled
    )doc"));

    cls.def_static("addBottomCover", [](py::object graph, const std::string &reg, const py::object &fillMissing) {
        PyIniSectionGraph &parsedGraph = parseGraphArg(graph);
        PyRegFillMissing::addBottomCover(parsedGraph, reg, parseFillMissing(fillMissing, reg, false));

        // addBottomCover appends brand-new IfContentParts to each root section -- see addCover below.
        parsedGraph.refreshKeepAlive();
        return graph;
    }, py::arg("graph"), py::arg("reg"), py::arg("fillMissing"), py::doc(R"doc(
Fills a fresh BOTTOM :class:`IfContentPart` at each of 'graph''s roots, if 'reg' is missing in some
:class:`IfContentPart` of 'graph' -- :meth:`addCover`'s mirror image, for a register that has to run
after everything the root sets up (a draw call)

Nothing is added at all when every root already fully covers 'reg'

Parameters
----------
graph: :class:`IniSectionGraph`
    The graph to search

reg: :class:`str`
    The register to search

fillMissing: Union[:class:`str`, List[Tuple[:class:`str`, :class:`str`]], Callable[[:class:`IfContentPart`], Any]]
    How to modify the parts that are missing the desired register -- the same three shapes
    :attr:`fillMissing` accepts

Returns
-------
:class:`IniSectionGraph`
    The same graph that was passed in, with its roots covered
    )doc"));

    cls.def_static("addMissingElses", [](py::object graph, const std::string &reg, std::optional<AGRC::Z3Predicate> where) {
        PyIniSectionGraph &parsedGraph = parseGraphArg(graph);
        const bool added = PyRegFillMissing::addMissingElses(parsedGraph, reg, where);

        // the new `else` parts are fresh IfContentParts -- see addCover below
        parsedGraph.refreshKeepAlive();
        return added;
    }, py::arg("graph"), py::arg("reg"), py::arg("where") = py::none(), py::doc(R"doc(
Gives an empty ``else`` to every ``if`` chain, in every section of 'graph', that has no ``else`` and sets 'reg' in one
of its branches (in the branch's own lines, or in a nested chain that sets it) -- the step
``RegFillMissingMode.FillMissingElse`` takes before filling

A chain that never sets 'reg' gets nothing, and neither does a chain whose section only sets 'reg' in a ``run =``
callee: what a callee binds is the callee's to default

With 'where', a chain gets its ``else`` only if the ``else`` can run in a state 'where' holds in: the ``else``'s own
condition (no branch of its chain taken, inside the branches around the chain in the same section) and 'where' must be
satisfiable together -- so a chain covering every state the mod draws in, or keyed on states it never draws in (a
namespace-merged member's ``if $\Master\swapvar == 0``), gets none. A caller's ``run =`` conditions are not counted

Parameters
----------
graph: :class:`IniSectionGraph`
    The graph whose sections are edited in place

reg: :class:`str`
    The register a branch must set

where: Optional[:class:`Z3Predicate`]
    The states an ``else`` must be able to run in, or ``None`` for any :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

Returns
-------
:class:`bool`
    Whether any ``else`` was added
    )doc"));

    cls.def_static("addCover", [](py::object graph, const std::string &reg, const py::object &fillMissing) {
        PyIniSectionGraph &parsedGraph = parseGraphArg(graph);
        PyRegFillMissing::addCover(parsedGraph, reg, parseFillMissing(fillMissing, reg, true));

        // addCover appends brand-new IfContentParts to each root section, which the graph's
        // Python-side keep-alive has never seen -- see PyIniSectionGraph's own note on why every
        // reachable part needs a stable, registered wrapper.
        parsedGraph.refreshKeepAlive();
        return graph;
    }, py::arg("graph"), py::arg("reg"), py::arg("fillMissing"), py::doc(R"doc(
Fills a fresh top :class:`IfContentPart` at each of 'graph''s roots, if 'reg' is missing in some
:class:`IfContentPart` of 'graph'

Nothing is added at all when every root already fully covers 'reg'

Parameters
----------
graph: :class:`IniSectionGraph`
    The graph to search

reg: :class:`str`
    The register to search

fillMissing: Union[:class:`str`, List[Tuple[:class:`str`, :class:`str`]], Callable[[:class:`IfContentPart`], Any]]
    How to modify the parts that are missing the desired register -- the same three shapes
    :attr:`fillMissing` accepts

Returns
-------
:class:`IniSectionGraph`
    The same graph that was passed in, with its roots covered
    )doc"));

    cls.def("edit", [](PyRegFillMissing &self, py::object graph, const py::object &modType,
                       const std::string &modName, const py::object &partFilter, bool trackKeys,
                       const py::object &keysToTrack) {
        PyIniSectionGraph &parsedGraph = parseGraphArg(graph);

        // The C++ core takes 'modType' as a nullable ModType*, and the Python-side ModType is a
        // pure-Python class with no C++ counterpart to cast to, so nullptr is the only honest thing
        // to pass down that parameter. The *Python* object is captured by the wrapped partFilter
        // instead, which is what actually gets to read it.
        // The caller's trackKeys/keysToTrack are handed to the core, which combines them with this
        // edit's own -- see AGRemapCore::RegFillMissing::effectiveTrackKeys/effectiveKeysToTrack.
        self.edit(parsedGraph, nullptr, modName, parsePartFilter(partFilter, modType, currentIniOf(self)),
                        trackKeys, parseKeysToTrack(keysToTrack));

        // Either cover mode appends brand-new parts to each root -- see the addCover binding above.
        parsedGraph.refreshKeepAlive();

        // Returns the original Python object rather than py::cast()-ing the C++ reference back, so
        // 'result is graph' holds (matching the pure-Python original's plain 'return graph').
        return graph;
    }, py::arg("graph"), py::arg("modType"), py::arg("modName") = "", py::arg("partFilter") = py::none(),
       py::arg("trackKeys") = false, py::arg("keysToTrack") = py::none(),
       py::doc(R"doc(
Fills the parts of 'graph' that are missing :attr:`reg`, by whichever strategy :attr:`fillMode`
names -- :meth:`fillMissingGraph` for ``RegFillMissingMode.FillMissing``, :meth:`addCover` for
``RegFillMissingMode.TopdownCover``, :meth:`addBottomCover` for ``RegFillMissingMode.BottomCover``, :meth:`addMissingElses`
then :meth:`fillMissingGraph` for ``RegFillMissingMode.FillMissingElse``

'partFilter' restricts *which* parts get filled: it is asked once per candidate part, and an empty
:class:`Ranges` result skips that one. Under ``RegFillMissingMode.TopdownCover`` it is asked once
per root instead, against that root's own first :class:`IfContentPart` (its last one under
``RegFillMissingMode.BottomCover``). This is the same convention
:class:`GraphGroupEdit` already applies to its register edits -- only *which* parts are chosen; a
non-empty result's actual ranges are not consulted, since filling a part appends a whole `KVP`_
rather than editing occurrences at particular order indices

Set :attr:`trackKeys` to give that filter a populated :attr:`SectionIterData.colouring` to decide
from, narrowed to :attr:`keysToTrack`

.. note::
    An omitted 'partFilter' fills every missing part

.. note::
    Under ``RegFillMissingMode.TopdownCover`` the colouring handed to 'partFilter' is empty by
    construction -- nothing precedes a root -- so :attr:`SectionIterData.sectionName` /
    :attr:`SectionIterData.section` are the useful discriminators there, not the tracked `KVPs`_.
    A root `section`_ holding no :class:`IfContentPart` at all is accepted, there being nothing to
    discriminate on

Parameters
----------
graph: :class:`IniSectionGraph`
    The graph to edit

modType: Optional[:class:`ModType`]
    The type of mod to fix. Not read here -- only handed to 'partFilter'

modName: :class:`str`
    The name of the mod to fix to. Unused by this edit :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``""``

partFilter: Optional[Callable[[:class:`SectionIterData`, Optional[:class:`ModType`], Optional[:class:`IniFile`]], :class:`Ranges`]]
    Which parts may be filled -- an empty :class:`Ranges` result skips that part, ``None`` accepts
    every part :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

Returns
-------
:class:`IniSectionGraph`
    The same graph that was passed in, after editing
    )doc"));

    // The download-mode branching lives here rather than being delegated to the C++ core's own
    // DownloadMode-taking editFromIni overload, because it has to reach :meth:`edit` through
    // genuine Python attribute lookup: with no trampoline in play, a pure-Python subclass
    // overriding only 'edit' has no C++-side vtable entry for that override, so a C++-internal
    // call would silently run this class's own implementation instead. The core overload stays for
    // plain C++ callers, which have no such indirection to preserve.
    cls.def("editFromIni", [](py::object self, py::object graph, const py::object &ini, const py::object &modType,
                              const std::string &modName, const py::object &partFilter, bool trackKeys,
                              const py::object &keysToTrack) -> py::object {
        // 'partFilter' IS forwarded, unlike in the pure-Python original (whose own editFromIni
        // called self.edit(graph, modType, modName = modName) and dropped it). Dropping it would
        // silently disable part selection for exactly the callers that supply a filter:
        // GraphGroupEdit routes through editFromIni, not edit, whenever it has an .ini file.
        PyRegFillMissing &edit = py::cast<PyRegFillMissing &>(self);

        // 'ini' is published on the instance for the duration of the forwarded 'edit' call, so the
        // partFilter is handed the real .ini file rather than None -- see PyRegFillMissing's own
        // note on why it can't simply ride along as an 'edit' argument. Restored (not just
        // cleared) on the way out so a nested edit can't clobber an outer one, and restored even
        // when the forwarded call raises.
        CurrentIniScope iniScope(edit, ini);

        if (!edit.dependOnDownload) {
            return self.attr("edit")(graph, modType, py::arg("modName") = modName,
                                     py::arg("partFilter") = partFilter, py::arg("trackKeys") = trackKeys,
                                     py::arg("keysToTrack") = keysToTrack);
        }

        AGRC::DownloadMode downloadMode = parseIniDownloadMode(ini);
        if (downloadMode == AGRC::DownloadMode::Disabled) {
            return graph;
        }

        if (downloadMode == AGRC::DownloadMode::Always) {
            PyIniSectionGraph &parsedGraph = parseGraphArg(graph);
            parsedGraph.normalize();

            // Normalizing splits sections into fresh IfContentParts the graph's Python-side
            // keep-alive has never seen -- see PyIniSectionGraph's own note.
            parsedGraph.refreshKeepAlive();
        }

        return self.attr("edit")(graph, modType, py::arg("modName") = modName,
                                 py::arg("partFilter") = partFilter, py::arg("trackKeys") = trackKeys,
                                 py::arg("keysToTrack") = keysToTrack);
    }, py::arg("graph"), py::arg("ini"), py::arg("modType"), py::arg("modName") = "",
       py::arg("partFilter") = py::none(), py::arg("trackKeys") = false,
       py::arg("keysToTrack") = py::none(), py::doc(R"doc(
Fills the parts of 'graph' that are missing :attr:`reg`, honouring the download mode 'ini' was read
under

When :attr:`dependOnDownload` is ``False`` this is just :meth:`edit`. Otherwise
``DownloadMode.Disabled`` skips the edit entirely, and ``DownloadMode.Always`` normalizes the
graph's branching structure first, so that a part missing the register on *some* branch is
guaranteed to be its own :class:`IfContentPart`

.. note::
    An 'ini' of ``None``, or one carrying no ``downloadMode`` attribute, reads as
    ``DownloadMode.Normal`` -- the mode under which this behaves identically to
    :attr:`dependOnDownload` being ``False``

Parameters
----------
graph: :class:`IniSectionGraph`
    The graph to edit

ini: Optional[:class:`IniFile`]
    The associated .ini file

modType: Optional[:class:`ModType`]
    The type of mod to fix. Not read here -- only handed to 'partFilter'

modName: :class:`str`
    The name of the mod to fix to. Unused by this edit :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``""``

partFilter: Optional[Callable[[:class:`SectionIterData`, Optional[:class:`ModType`], Optional[:class:`IniFile`]], :class:`Ranges`]]
    Which parts may be filled -- an empty :class:`Ranges` result skips that part. Forwarded
    straight to :meth:`edit` :raw-html:`<br />` :raw-html:`<br />`

    .. note::
        The third argument handed to 'partFilter' is always ``None`` rather than 'ini'.
        :meth:`edit` is reached through genuine Python attribute lookup (so a subclass's own
        override still wins), and its signature -- inherited from :class:`BaseIniGraphEdit` -- has
        nowhere to carry an .ini file. A plain C++ caller of the core class does get the real one

    :raw-html:`<br />`

    **Default**: ``None``

Returns
-------
:class:`IniSectionGraph`
    The same graph that was passed in, after editing
    )doc"));
}
