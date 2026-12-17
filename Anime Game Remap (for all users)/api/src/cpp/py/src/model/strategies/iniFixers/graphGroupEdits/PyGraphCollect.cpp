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

#include "PyGraphCollect.h"

#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include <pybind11/stl.h>

#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseData.h"
#include "AGRemapCore/model/strategies/iniParsers/IParseResult.h"

#include "PyBaseIniGraphGroupEdit.h"
#include "PyIniGraphGroups.h"
#include "../../../PyIniSectionGraph.h"
#include "../regEdits/PyBaseRegEdit.h"  // reuses PyPartRanges


namespace {

std::vector<std::string> keysFromPy(const py::object& obj) {
    std::vector<std::string> keys;
    if (py::isinstance<py::str>(obj)) {
        keys.push_back(obj.cast<std::string>());
        return keys;
    }

    for (auto key : py::reinterpret_borrow<py::iterable>(obj)) {
        keys.push_back(py::str(key).cast<std::string>());
    }
    return keys;
}

}


PyGraphCollect::PyGraphCollect(py::object keys, py::object contextKeys, std::string into, py::object partPredicates,
                               py::object valPredicates, py::object trackKeys, py::object keysToTrack):
    Core({}, {}, std::move(into)),
    keysObj(keys.is_none() ? py::object(py::dict()) : std::move(keys)),
    contextKeysObj(contextKeys.is_none() ? py::object(py::dict()) : std::move(contextKeys)),
    partPredicatesObj(std::move(partPredicates)), valPredicatesObj(std::move(valPredicates)),
    trackKeysObj(std::move(trackKeys)), keysToTrackObj(std::move(keysToTrack)) {
    refresh();
}


void PyGraphCollect::refresh() {
    this->keys.clear();
    keyMatches.clear();
    contextKeys.clear();
    partPredicates.clear();
    valPredicates.clear();
    trackKeys.clear();
    keysToTrack.clear();

    if (!keysObj.is_none()) {
        for (auto item : keysObj.cast<py::dict>()) {
            const GraphId graphId = parseGraphId(py::reinterpret_borrow<py::object>(item.first));

            // a test of the key's name: see GraphCollect::keyMatches
            if (!py::isinstance<py::str>(item.second) && PyCallable_Check(item.second.ptr())) {
                py::object match = py::reinterpret_borrow<py::object>(item.second);
                keyMatches.insert_or_assign(graphId, [match](const std::string& key) { return match(key).cast<bool>(); });
                continue;
            }

            this->keys.insert_or_assign(graphId, keysFromPy(py::reinterpret_borrow<py::object>(item.second)));
        }
    }

    if (!contextKeysObj.is_none()) {
        for (auto item : contextKeysObj.cast<py::dict>()) {
            contextKeys.insert_or_assign(parseGraphId(py::reinterpret_borrow<py::object>(item.first)),
                                         keysFromPy(py::reinterpret_borrow<py::object>(item.second)));
        }
    }

    if (!partPredicatesObj.is_none()) {
        for (auto item : partPredicatesObj.cast<py::dict>()) {
            py::object predicate = py::reinterpret_borrow<py::object>(item.second);
            if (predicate.is_none()) {
                continue;
            }

            partPredicates.insert_or_assign(parseGraphId(py::reinterpret_borrow<py::object>(item.first)),
                                            [predicate](const IterData& iterData) -> OrderRanges {
                py::object result = predicate(py::cast(&iterData, py::return_value_policy::reference));

                PyPartRanges ranges(result);
                const OrderRanges* parsedRanges = ranges.get();
                if (parsedRanges == nullptr) {
                    throw py::type_error("A GraphCollect partPredicate must return a Ranges (or a list of (start, end) bounds), not None");
                }

                return *parsedRanges;
            });
        }
    }

    if (!valPredicatesObj.is_none()) {
        for (auto item : valPredicatesObj.cast<py::dict>()) {
            py::object predicate = py::reinterpret_borrow<py::object>(item.second);
            if (predicate.is_none()) {
                continue;
            }

            valPredicates.insert_or_assign(parseGraphId(py::reinterpret_borrow<py::object>(item.first)),
                                           [predicate](const std::string& key, const std::string& val, const IterData& iterData) {
                return predicate(key, val, py::cast(&iterData, py::return_value_policy::reference)).cast<bool>();
            });
        }
    }

    // one bool for every graph, or the per-graph dict -- ResRegCollect's own fork
    trackKeysIsGlobal = trackKeysObj.is_none() || py::isinstance<py::bool_>(trackKeysObj);
    trackKeysGlobal = (!trackKeysObj.is_none() && trackKeysIsGlobal) ? trackKeysObj.cast<bool>() : false;
    if (!trackKeysIsGlobal) {
        for (auto item : trackKeysObj.cast<py::dict>()) {
            trackKeys.insert_or_assign(parseGraphId(py::reinterpret_borrow<py::object>(item.first)),
                                       py::reinterpret_borrow<py::object>(item.second).cast<bool>());
        }
    }

    if (!keysToTrackObj.is_none()) {
        for (auto item : keysToTrackObj.cast<py::dict>()) {
            py::object keysObj = py::reinterpret_borrow<py::object>(item.second);
            std::optional<KeySet> tracked;
            if (!keysObj.is_none()) {
                KeySet parsed;
                for (auto key : keysObj) {
                    parsed.insert(py::cast<std::string>(key));
                }
                tracked = std::move(parsed);
            }

            keysToTrack.insert_or_assign(parseGraphId(py::reinterpret_borrow<py::object>(item.first)), std::move(tracked));
        }
    }
}


void initCppIParseResult(pybind11::module_ &m) {
    py::class_<AGRC::IParseResult, py::smart_holder>(m, "IParseResult", R"doc(
An edit with a result a parser keeps: after running an edit of :attr:`MigotoParser.commandEdits`, the parser hands its :class:`IniParseData` to the edit's :meth:`fileInto`
when the edit is one of these

:class:`GraphCollect` files its rows this way
    )doc");
}


// Bound after initCppIniParseData (bindings.cpp): fileInto takes one, and pybind11 bakes a def()'s signature when it is registered
void initCppIParseResultLate(pybind11::module_ &m) {
    auto cls = py::reinterpret_borrow<py::class_<AGRC::IParseResult>>(py::type::of<AGRC::IParseResult>());
    cls
        .def("fileInto", &AGRC::IParseResult::fileInto, py::arg("data"), R"doc(
Files what the last run found into 'data'

Parameters
----------
data: :class:`IniParseData`
    The parser's data
        )doc");
    (void)m;
}


void initCppGraphCollect(pybind11::module_ &m) {
    using Row = PyGraphCollect::Core::Row;

    auto cls = py::class_<PyGraphCollect, PyBaseIniGraphGroupEdit, AGRC::IParseResult, py::smart_holder>(m, "GraphCollect", R"doc(
This class inherits from :class:`BaseIniGraphGroupEdit` and :class:`IParseResult`

Collects the `KVPs`_ of some keys from :class:`IniSectionGraph`\ s, editing nothing

For each graph named in ``keys``, every :class:`IfContentPart` the graph reaches (through ``run =``, depth first)
is searched for each key, and every occurrence is recorded as a :class:`GraphCollect.Row`: where it is, its
value, and optionally

* ``contextKeys``: what other keys hold at that point, as the part's :class:`IfContentPartColouring` tracks them
  along the walk -- a key's occurrences in the part with their lines, or else the value it carries in from
  earlier on the same path (a caller before its ``run =``, or an earlier part). A key the part sets replaces
  the value carried in, and a value set on a sibling ``if`` branch is never carried
* ``withConditions``: the condition of the ``if`` blocks the part sits in

The rows stay until the next :meth:`edit` or :meth:`clear`. Run in a parser's or a fixer's list, a collect with an :attr:`into` files its rows in the ``.ini`` file's
:class:`IniParseData` (:meth:`IniParseData.collected`)

.. warning::
    The rows are a snapshot of the graphs as they were when the collect ran, and nothing keeps them up to date.
    An edit run afterwards that renames, copies, moves or removes a section, or changes a value, leaves every
    row it touched describing what is no longer there -- and such a row still reads like a good one. Read the
    rows before any edit that changes the graphs they came from, or run the collect again

Parameters
----------
keys: Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Union[:class:`str`, List[:class:`str`], Callable[[:class:`str`], :class:`bool`]]]
    The keys to collect, keyed by which graph to search (``(.ini index, component, mod object)``) -- one key, a
    list searched in order, or a test of a key's NAME: every key of the graph's `KVPs`_ the test accepts is
    collected, in the order the keys first appear in the graph's `sections`_. The graphs given keys are searched
    before the graphs given a test

contextKeys: Optional[Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], List[:class:`str`]]]
    The keys whose state is recorded with each row, keyed by graph -- see :attr:`GraphCollect.Row.context`
    :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

into: :class:`str`
    The variable the rows are filed under in :class:`IniParseData` when this runs in a parser's or a fixer's list --
    empty files nothing. Also the step's :attr:`BaseIniGraphGroupEdit.name`, as a :class:`GraphVarApply` is named
    after its variable, until the step is named otherwise :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``""``

partPredicates: Optional[Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Callable[[:class:`SectionIterData`], :class:`Ranges`]]]
    Which order indices of each part to collect from, keyed by graph :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

valPredicates: Optional[Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Callable[[:class:`str`, :class:`str`, :class:`SectionIterData`], :class:`bool`]]]
    Which occurrences to collect, keyed by graph -- each takes the key, the value and the part's data
    :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

trackKeys: Union[:class:`bool`, Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], :class:`bool`]]
    Whether to track `KVPs`_ while searching -- one flag for every graph, or one per graph. A graph with
    ``contextKeys`` is always tracked :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

keysToTrack: Optional[Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Optional[Set[:class:`str`]]]]
    Which keys to track while searching each graph; ``None`` tracks every key. A graph's ``contextKeys`` are
    always tracked :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

withConditions: :class:`bool`
    Whether each row records the condition its part sits in -- the walk then solves a predicate per part
    :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

linked: :class:`bool`
    Whether to read the ``.ini`` files LINKED to the edited one (:meth:`IniFile.linkedInis`) rather than the edited
    one: for each graph named in ``keys``, the `sections`_ its mod object is classified as in each linked file, by
    the classification of the parser whose list runs the collect. Each row names its file
    (:attr:`GraphCollect.Row.iniFile`). Reads nothing outside a parser's list :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

everyGroup: :class:`bool`
    Whether every setting keyed by a graph applies in every group that holds that graph, rather than only in the
    group its index names -- as :attr:`ResRegCollect.everyGroup` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``
    )doc");

    py::class_<Row>(cls, "Row", R"doc(
One collected occurrence of a key
    )doc")
        .def_property_readonly("graphId", [](const Row& row) { return graphIdToPy(row.graphId); },
                               py::doc(R"doc(Tuple[:class:`int`, :class:`str`, :class:`str`]: The graph it was found in)doc"))
        .def_readonly("section", &Row::section, py::doc(R"doc(:class:`str`: The `section`_ it is in)doc"))
        .def_readonly("rootSection", &Row::rootSection,
                      py::doc(R"doc(:class:`str`: The root `section`_ the walk reached it from -- only with ``withConditions``, else empty)doc"))
        .def_readonly("partId", &Row::partId, py::doc(R"doc(:class:`int`: The id of its part within the `section`_)doc"))
        .def_readonly("line", &Row::line, py::doc(R"doc(:class:`int`: Its order index within the part)doc"))
        .def_readonly("key", &Row::key, py::doc(R"doc(:class:`str`: Its key)doc"))
        .def_readonly("value", &Row::value, py::doc(R"doc(:class:`str`: Its value)doc"))
        .def_readonly("context", &Row::context, py::doc(R"doc(
List[Tuple[:class:`str`, List[Tuple[Optional[:class:`int`], :class:`str`]]]]: What each of the graph's context keys
holds at the part, in the order they were named -- the key's occurrences in the part with their lines, or the value
carried in from earlier on the path with no line
        )doc"))
        .def_property_readonly("iniFile", [](const Row& row) { return row.iniFile; }, py::return_value_policy::reference,
                               py::doc(R"doc(Optional[:class:`IniFile`]: The ``.ini`` file the part is in, for a row a :attr:`GraphCollect.linked` collect read in a linked file; ``None`` for the edited file's own)doc"))
        .def_readonly("condition", &Row::condition,
                      py::doc(R"doc(Optional[:class:`Z3Predicate`]: The condition of the ``if`` blocks the part sits in -- only with ``withConditions``)doc"))
        .def_readonly("guards", &Row::guards, py::doc(R"doc(
List[:class:`str`]: The test of each ``if`` / ``else if`` branch the part sits in within its own `section`_, outermost
first, as written without its surrounding whitespace (``$swapvar == 1``); an ``else`` branch is recorded as ``else``. Unlike :attr:`condition`, this is
the text of the section alone -- the conditions of a caller's ``run =`` are not in it -- and it is always filled
        )doc"))
        .def_readonly("blocks", &Row::blocks, py::doc(R"doc(
List[:class:`int`]: Which branch of each ``if`` block the part sits in within its own `section`_, outermost first: the
position, among the section's parts, of the ``if`` / ``else if`` / ``else`` line that opens the branch. It names the
same branches as :attr:`guards`, but tells apart two branches whose tests read the same -- two parts share a branch
exactly when one's list starts with the other's. Always filled
        )doc"))
        .def_readonly("position", &Row::position, py::doc(R"doc(
:class:`int`: The part's position among its `section`_'s parts, counted from 0 as :attr:`blocks` counts them (an ``if``
line is a part too). Always filled
        )doc"))
        .def_static("conditioned", &Row::conditioned, py::arg("value"), py::arg("condition"), py::arg("key") = "", py::doc(R"doc(
A row of only a value, the condition it holds under and, optionally, a key -- for a value derived from a collected one
(the file a bound resource names, say) that keeps the collected row's condition, or a line to write under it
(:meth:`GraphCollect.templateOf`)

Parameters
----------
value: :class:`str`
    Its :attr:`value`

condition: Optional[:class:`Z3Predicate`]
    Its :attr:`condition`

Returns
-------
:class:`GraphCollect.Row`
    The row
        )doc"));

    using CollectCore = AGRC::GraphCollect<std::string, std::string>;
    cls.def_static("rowsOf", [](PyIniSectionGraph& graph, const std::string& key) { return CollectCore::rowsOf(graph, key); },
                   py::arg("graph"), py::arg("key"), py::doc(R"doc(
Every value of 'key' in 'graph', each as a row with the :attr:`Row.condition` it is taken under -- what a collect with
``withConditions`` files, read off one graph without a group

The graph's root `sections`_ first, then every `section`_ it reaches in the graph's own order: a reader that takes one
value takes the FIRST, and the root's own binding should win over a called list's. The value comes back stripped. A
merged master is several mods behind one .ini, so a buffer or register it binds is one of these rows per ``$swapvar``
branch

Parameters
----------
graph: :class:`IniSectionGraph`
    The graph to read -- :meth:`IniFile.sectionGraph` gives a file's

key: :class:`str`
    The key to read

Returns
-------
List[:class:`GraphCollect.Row`]
    The rows
    )doc"));

    cls.def_static("rowsOf", [](const std::vector<CollectCore::Row>& rows, const py::object& modObj,
                                const py::object& key, const std::optional<std::string>& value) {
        // one object or a list of them, one key or a list of them -- the list form of the core function either way
        std::vector<std::pair<std::string, std::string>> modObjs;
        if (py::isinstance<py::list>(modObj)) {
            modObjs = modObj.cast<std::vector<std::pair<std::string, std::string>>>();
        } else {
            modObjs.push_back(modObj.cast<std::pair<std::string, std::string>>());
        }
        std::optional<std::vector<std::string>> keys;
        if (py::isinstance<py::list>(key)) {
            keys = key.cast<std::vector<std::string>>();
        } else if (!key.is_none()) {
            keys = std::vector<std::string>{key.cast<std::string>()};
        }

        std::vector<CollectCore::Row> found;
        for (const CollectCore::Row* row : CollectCore::rowsOf(rows, modObjs, keys, value)) {
            found.push_back(*row);
        }
        return found;
    }, py::arg("rows"), py::arg("modObj"), py::arg("key") = py::none(), py::arg("value") = py::none(), py::doc(R"doc(
Of 'rows' (what a collect filed), the ones of the mod object 'modObj' -- and of those, the ones of 'key', if given, and of
'value', if given: eg. the ``handling = skip`` lines of an object. A key and a value are compared stripped and without
regard to case, as 3DMigoto reads them :raw-html:`<br />` :raw-html:`<br />`

'modObj' and 'key' may each be a LIST, keeping the rows of any of the objects and any of the keys -- eg. every texture
binding of an object's main and outline sections, ``rowsOf(rows, [body, bodyOutline], ["ps-t0", "ps-t1"])``. A row is
kept once, in its order in 'rows'

Parameters
----------
rows: List[:class:`GraphCollect.Row`]
    The rows, eg. a collect's :attr:`rows`

modObj: Union[Tuple[:class:`str`, :class:`str`], List[Tuple[:class:`str`, :class:`str`]]]
    The mod object whose rows to keep (a row's ``graphId`` without its .ini index), or a list of them

key: Optional[Union[:class:`str`, List[:class:`str`]]]
    The key whose rows to keep, a list of them, or ``None`` for every key. **Default**: ``None``

value: Optional[:class:`str`]
    The value whose rows to keep, or ``None`` for every value. **Default**: ``None``

Returns
-------
List[:class:`GraphCollect.Row`]
    The rows kept, in their order in 'rows'
    )doc"));

    cls.def_static("valueUnder", &CollectCore::valueUnder, py::arg("rows"), py::arg("fallback"), py::arg("query"), py::arg("z3Ctx"),
                   py::doc(R"doc(
The value of 'rows' that holds under 'query': the LAST whose condition can hold together with it -- 'rows' in the order
3DMigoto runs them, a later line overriding an earlier one (a binding the parser filled at the top of a section, then
the mod's own under a condition). The first row when there is only one row or no query, and when none is compatible;
'fallback' when 'rows' is empty

Parameters
----------
rows: List[:class:`GraphCollect.Row`]
    The values, each with its condition

fallback: :class:`str`
    What an empty 'rows' gives

query: Optional[:class:`Z3Predicate`]
    The condition asked about

z3Ctx: Optional[:class:`Z3Context`]
    The context the conditions are combined in

Returns
-------
:class:`str`
    The value
    )doc"));

    cls.def_static("onlyUnder", &CollectCore::onlyUnder, py::arg("rows"), py::arg("query"), py::arg("z3Ctx"), py::doc(R"doc(
The index of the ONE row of 'rows' whose condition can hold together with 'query' -- which branch a query belongs to.
A single row is index 0; ``-1`` when 'rows' is empty, when there are several rows and no query, or when no row or more
than one is compatible

Parameters
----------
rows: List[:class:`GraphCollect.Row`]
    The values, each with its condition

query: Optional[:class:`Z3Predicate`]
    The condition asked about

z3Ctx: Optional[:class:`Z3Context`]
    The context the conditions are combined in

Returns
-------
:class:`int`
    The index, or ``-1``
    )doc"));

    cls.def_static("anyUnder", &CollectCore::anyUnder, py::arg("rows"), py::arg("query"), py::arg("z3Ctx"), py::doc(R"doc(
Whether any row of 'rows' can hold under 'query' -- a row with no condition always can, and so can every row when
there is no query

Parameters
----------
rows: List[:class:`GraphCollect.Row`]
    The values, each with its condition

query: Optional[:class:`Z3Predicate`]
    The condition asked about

z3Ctx: Optional[:class:`Z3Context`]
    The context the conditions are combined in

Returns
-------
:class:`bool`
    Whether one can
    )doc"));

    cls.def_static("distinctRows", &CollectCore::distinctRows, py::arg("rows"), py::arg("excluding") = std::vector<Row>(), py::doc(R"doc(
The rows of 'rows' that are not lines of 'excluding', each line once (the first) -- a line being its key (stripped,
without regard to case, as 3DMigoto reads it), its value (stripped) and its condition: eg. the variables later sections
set, carried into a section that sets some of them already

Parameters
----------
rows: List[:class:`GraphCollect.Row`]
    The rows, in order

excluding: List[:class:`GraphCollect.Row`]
    Rows whose lines are left out :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``[]``

Returns
-------
List[:class:`GraphCollect.Row`]
    The rows kept, in order
    )doc"));

    cls.def_static("templateOf", [](const std::vector<Row>& rows, AGRC::Z3Context& z3Ctx, std::string name) {
        return CollectCore::templateOf(rows, z3Ctx, std::move(name));
    }, py::arg("rows"), py::arg("z3Ctx"), py::arg("name") = "", py::keep_alive<0, 2>(), py::doc(R"doc(
The lines of 'rows' written back as a `section`_: each row's ``key = value``, in order, under an ``if`` of its condition
(:meth:`IfPredPart.getIfPredStr`), consecutive rows of one condition in one ``if`` block. A row with no condition, or one
that holds in every state, is written with no ``if`` :raw-html:`<br />` :raw-html:`<br />`

The inverse of a collect with :attr:`withConditions`: what a mod writes under its ``if`` blocks, carried somewhere else
under the same states -- eg. lines put at the top of another `section`_ with :class:`RegIfTemplateAdd`. A row can be made
rather than collected (:meth:`GraphCollect.Row.conditioned`)

Parameters
----------
rows: List[:class:`GraphCollect.Row`]
    The lines, each with its condition

z3Ctx: :class:`Z3Context`
    The context the written ``if`` lines are parsed in

name: :class:`str`
    The name of the `section`_ :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``""``

Raises
------
ValueError
    A condition with no ``.ini`` predicate equivalent

Returns
-------
:class:`IfTemplate`
    The `section`_
    )doc"));

    cls.def_static("lastWord", &CollectCore::lastWord, py::arg("rows"), py::arg("where"), py::arg("key"), py::doc(R"doc(
The lines that bind what 'rows' bind, in order, each under its own condition, the later ones keeping the last word -- as
3DMigoto runs them. Where they hold together in every state of 'where' (:meth:`covers`), the first is written with no
condition (it binds whatever the later ones do not), and one value in all of them is one line; where they do not, they are
written as they are, and the states they miss bind nothing of theirs

Parameters
----------
rows: List[:class:`GraphCollect.Row`]
    The values bound, each with its condition, in the order they run

where: Optional[:class:`Z3Predicate`]
    The states asked about, or ``None`` for every state

key: :class:`str`
    The key each line binds, eg. ``ps-t0``

Returns
-------
List[:class:`GraphCollect.Row`]
    The lines, for :meth:`templateOf`
    )doc"));

    cls.def_static("whereUnless", &CollectCore::whereUnless, py::arg("rows"), py::arg("unless"), py::arg("value"), py::arg("key"),
                   py::arg("z3Ctx"), py::doc(R"doc(
The line ``key = value`` written where some row of 'rows' holds and no row of 'unless' does -- eg. a draw a `section`_
needs in the states where another `section`_ drew and it draws nothing itself

Each condition is moved into 'z3Ctx' first, and the line's condition is simplified, so an ``else if`` branch's negations
of the branches before it are evaluated away. A row with no condition holds in every state: one in 'rows' leaves the line
no condition but what 'unless' takes away, one in 'unless' leaves no state at all

Parameters
----------
rows: List[:class:`GraphCollect.Row`]
    The values, each with its condition

unless: List[:class:`GraphCollect.Row`]
    The values whose states are taken away, each with its condition

value: :class:`str`
    The value of the line

key: :class:`str`
    The key of the line, eg. ``drawindexed``

z3Ctx: :class:`Z3Context`
    The context the conditions are combined in -- it must outlive the result

Returns
-------
List[:class:`GraphCollect.Row`]
    The line, for :meth:`templateOf` -- or no line when 'rows' is empty or no state is left
    )doc"));

    cls.def_static("covers", &CollectCore::covers, py::arg("rows"), py::arg("where") = py::none(), py::doc(R"doc(
Whether in every state of 'where' some row of 'rows' holds -- eg. whether lines written at the top of a `section`_, each
under its own ``if``, bind something in every state the `section`_ draws in (:meth:`IniSectionGraph.usedWhere`). A row
with no condition holds in every state. A row whose condition belongs to another :class:`Z3Context` than 'where' (than
the first row with a condition, with no 'where') cannot be compared, and holds in none

Parameters
----------
rows: List[:class:`GraphCollect.Row`]
    The values, each with its condition

where: Optional[:class:`Z3Predicate`]
    The states asked about, or ``None`` for every state :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

Returns
-------
:class:`bool`
    Whether they cover them
    )doc"));

    cls.def_static("states", [](const std::vector<std::vector<Row>>& lists, AGRC::Z3Context* z3Ctx) {
        std::vector<const std::vector<Row>*> pointers;
        for (const std::vector<Row>& list : lists) {
            pointers.push_back(&list);
        }
        return CollectCore::states(pointers, z3Ctx);
    }, py::arg("lists"), py::arg("z3Ctx"), py::doc(R"doc(
The distinct states several branched values can be in together: starting from one state with no condition, each list
of more than one row splits every state by the rows whose conditions can hold with it (the two conditions combined and
simplified), and a state no row of a list splits is kept as it is. States are told apart by their rendered condition

A merged master binds a blend and each object's index buffer per branch, and two lists' branches go together when
their conditions can hold at once; an animated master may bind one blend for its whole range and a different index
buffer per frame, so every list counts

Parameters
----------
lists: List[List[:class:`GraphCollect.Row`]]
    The branched values

z3Ctx: Optional[:class:`Z3Context`]
    The context the conditions are combined in

Returns
-------
List[Optional[:class:`Z3Predicate`]]
    The states -- or a single ``None`` when nothing branches
    )doc"));

    cls.def(py::init([](py::object keys, py::object contextKeys, std::string into, py::object partPredicates,
                        py::object valPredicates, py::object trackKeys, py::object keysToTrack, bool withConditions,
                        bool everyGroup, bool linked) {
        auto result = std::make_unique<PyGraphCollect>(std::move(keys), std::move(contextKeys), std::move(into),
                                                       std::move(partPredicates), std::move(valPredicates),
                                                       std::move(trackKeys), std::move(keysToTrack));
        result->withConditions = withConditions;
        result->everyGroup = everyGroup;
        result->linked = linked;
        return result;
    }), py::arg("keys"), py::arg("contextKeys") = py::none(), py::arg("into") = std::string(),
        py::arg("partPredicates") = py::none(), py::arg("valPredicates") = py::none(), py::arg("trackKeys") = false,
        py::arg("keysToTrack") = py::none(), py::arg("withConditions") = false, py::arg("everyGroup") = false,
        py::arg("linked") = false);

    cls.def_property("keys", [](const PyGraphCollect& self) { return self.keysObj; }, [](PyGraphCollect& self, py::object value) { self.keysObj = std::move(value); self.refresh(); },
                      py::doc(R"doc(Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Union[:class:`str`, List[:class:`str`], Callable[[:class:`str`], :class:`bool`]]]: The keys to collect, keyed by graph)doc"))
       .def_property("contextKeys", [](const PyGraphCollect& self) { return self.contextKeysObj; }, [](PyGraphCollect& self, py::object value) { self.contextKeysObj = std::move(value); self.refresh(); },
                      py::doc(R"doc(Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], List[:class:`str`]]: The keys whose state is recorded with each row, keyed by graph)doc"))
       .def_property("partPredicates", [](const PyGraphCollect& self) { return self.partPredicatesObj; }, [](PyGraphCollect& self, py::object value) { self.partPredicatesObj = std::move(value); self.refresh(); },
                      py::doc(R"doc(Optional[Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Callable[[:class:`SectionIterData`], :class:`Ranges`]]]: Which order indices to collect from, keyed by graph)doc"))
       .def_property("valPredicates", [](const PyGraphCollect& self) { return self.valPredicatesObj; }, [](PyGraphCollect& self, py::object value) { self.valPredicatesObj = std::move(value); self.refresh(); },
                      py::doc(R"doc(Optional[Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Callable[[:class:`str`, :class:`str`, :class:`SectionIterData`], :class:`bool`]]]: Which occurrences to collect, keyed by graph)doc"))
       .def_property("trackKeys", [](const PyGraphCollect& self) { return self.trackKeysObj; }, [](PyGraphCollect& self, py::object value) { self.trackKeysObj = std::move(value); self.refresh(); },
                      py::doc(R"doc(Union[:class:`bool`, Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], :class:`bool`]]: Whether to track `KVPs`_ while searching)doc"))
       .def_property("keysToTrack", [](const PyGraphCollect& self) { return self.keysToTrackObj; }, [](PyGraphCollect& self, py::object value) { self.keysToTrackObj = std::move(value); self.refresh(); },
                      py::doc(R"doc(Optional[Dict[Tuple[:class:`int`, :class:`str`, :class:`str`], Optional[Set[:class:`str`]]]]: Which keys to track while searching each graph)doc"))
       .def_readwrite("into", &PyGraphCollect::into,
                      py::doc(R"doc(:class:`str`: The variable the rows are filed under in :class:`IniParseData` -- empty files nothing. The constructor names the step after it; setting it later leaves :attr:`name` as it was)doc"))
       .def_readwrite("withConditions", &PyGraphCollect::withConditions,
                      py::doc(R"doc(:class:`bool`: Whether each row records the condition its part sits in)doc"))
       .def_readwrite("linked", &PyGraphCollect::linked,
                      py::doc(R"doc(:class:`bool`: Whether the collect reads the ``.ini`` files linked to the edited one rather than the edited one)doc"))
       .def_readwrite("everyGroup", &PyGraphCollect::everyGroup,
                      py::doc(R"doc(:class:`bool`: Whether every setting keyed by a graph applies in every group that holds that graph)doc"));

    cls.def_property_readonly("rows", [](const PyGraphCollect& self) { return self.rows(); },
                              py::doc(R"doc(List[:class:`GraphCollect.Row`]: The rows the last :meth:`edit` collected, in the order they were found)doc"));

    cls.def("clear", [](PyGraphCollect& self) { self.Core::clear(); },
            py::doc(R"doc(Empties :attr:`rows`)doc"));

    const auto run = [](PyGraphCollect& self, py::list graphGroups, const std::string& modName) {
        self.refresh();
        PyIniGraphGroups groups(graphGroups);
        self.Core::edit(groups, nullptr, modName);
        return graphGroups;
    };

    cls.def("edit", [run](PyGraphCollect& self, py::list graphGroups, const py::object& modType, const std::string& modName) {
        (void)modType;
        return run(self, std::move(graphGroups), modName);
    }, py::arg("graphGroups"), py::arg("modType"), py::arg("modName") = "", py::doc(R"doc(
Collects the rows, replacing those of a previous run -- the groups are not changed

Parameters
----------
graphGroups: List[:class:`IniGraphGroup`]
    The group of graphs to search for each .ini file

modType: Optional[:class:`ModType`]
    The type of mod. Unused

modName: :class:`str`
    The name of the mod to fix to. Unused :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``""``

Returns
-------
List[:class:`IniGraphGroup`]
    The same list that was passed in
    )doc"));

    cls.def("editFromIni", [run](PyGraphCollect& self, py::list graphGroups, const py::object& ini, const py::object& modType,
                                 const std::string& modName) {
        (void)ini;
        (void)modType;
        return run(self, std::move(graphGroups), modName);
    }, py::arg("graphGroups"), py::arg("ini"), py::arg("modType"), py::arg("modName") = "", py::doc(R"doc(
:meth:`edit`, for a .ini file -- collecting reads nothing more from it

Parameters
----------
graphGroups: List[:class:`IniGraphGroup`]
    The group of graphs to search for each .ini file

ini: :class:`IniFile`
    The associated .ini file. Unused

modType: Optional[:class:`ModType`]
    The type of mod. Unused

modName: :class:`str`
    The name of the mod to fix to. Unused :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``""``

Returns
-------
List[:class:`IniGraphGroup`]
    The same list that was passed in
    )doc"));
}
