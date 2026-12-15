#ifndef AGRemapPyBind_PyGIMISectionClassifier_H
#define AGRemapPyBind_PyGIMISectionClassifier_H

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

#include "../../iftemplate/PyIfContentPart.h"  // reuses PyObjectHash/PyObjectEqual
#include "AGRemapCore/model/strategies/iniParsers/GIMISectionClassifier.h"
#include "AGRemapCore/model/strategies/iniParsers/WWMISectionClassifier.h"


namespace py = pybind11;
namespace AGRC = AGRemapCore;


/**
 * @brief The core :cpp:class:`AGRemapCore::GIMISectionClassifier` specialization this binds
 */
using PyGIMISectionClassifierCore = AGRC::GIMISectionClassifier<std::string, std::string>;


/**
 * @brief
 @rst
 The `pybind11`_-facing ``GIMISectionClassifier`` -- a real subclass rather than a plain alias,
 because it keeps the caller's own `Python`_ objects for every constructor argument and re-derives
 the core members from them at the start of every :meth:`classify` :raw-html:`<br />`
 :raw-html:`<br />`

 That is option 3 of the three ways a binding can hold a `Python`_-supplied container (see this
 project's own architecture notes), and it is forced here rather than chosen: ``MigotoParser``'s own
 test suite builds a default classifier and then *assigns into*
 ``hashKeyOnlyToModObj``/``indexKeyToModObj`` afterwards, so a parse-once-at-construction binding
 would silently ignore everything the caller set up. Keeping the raw dicts also preserves object
 identity and honours in-place mutation, exactly as the pure-Python original did
 @endrst
 */
class PyGIMISectionClassifier: public PyGIMISectionClassifierCore {
    public:
        using Core = PyGIMISectionClassifierCore;
        using ModObj = Core::ModObj;

        /**
         * @brief Constructs a new classifier
         *
         * @param hashKeyOnlyToModObj The Python ``Dict[str, Tuple[str, str]]`` of mod objects identified by a ``hash`` alone
         * @param hashes The Python ``Hashes``
         * @param indexKeyToModObj The Python ``Dict[str, Dict[Tuple[str, str], Tuple[str, str]]]`` of mod objects that need a ``match_first_index`` too, or ``None``
         * @param indices The Python ``Indices``, or ``None``
         * @param version The version of the .ini file, or ``None``
         * @param hashNonVersionVals The filter values used when searching 'hashes'
         * @param indexNonVersionVals The filter values used when searching 'indices'
         * @param literalIndexToModObj The Python ``literalIndexToModObj`` dict, or ``None``
         * @param modTypeHashKeyToModObj The Python ``modTypeHashKeyToModObj`` dict, or ``None``
         */
        PyGIMISectionClassifier(py::object hashKeyOnlyToModObj, py::object hashes, py::object indexKeyToModObj,
                                 py::object indices, py::object version, py::object hashNonVersionVals,
                                 py::object indexNonVersionVals, py::object literalIndexToModObj = py::none(),
                                 py::object modTypeHashKeyToModObj = py::none());

        /**
         * @brief The exact Python object given for ``hashKeyOnlyToModObj``
         */
        py::object hashKeyOnlyToModObjObj;

        /**
         * @brief The exact Python object given for ``indexKeyToModObj``
         */
        py::object indexKeyToModObjObj;

        /**
         * @brief The exact Python object given for ``literalIndexToModObj``
         */
        py::object literalIndexToModObjObj;

        /**
         * @brief The exact Python object given for ``modTypeHashKeyToModObj``
         */
        py::object modTypeHashKeyToModObjObj;

        /**
         * @brief The exact Python object given for ``hashes``
         */
        py::object hashesObj;

        /**
         * @brief The exact Python object given for ``indices``
         */
        py::object indicesObj;

        /**
         * @brief The exact Python object given for ``version``
         */
        py::object versionObj;

        /**
         * @brief The exact Python object given for ``hashNonVersionVals``
         */
        py::object hashNonVersionValsObj;

        /**
         * @brief The exact Python object given for ``indexNonVersionVals``
         */
        py::object indexNonVersionValsObj;

        /**
         * @brief
         @rst
         Re-derives every core member from the `Python`_ objects above -- see this class's own note
         @endrst
         */
        void refresh();

        /**
         * @brief #refresh, then classify -- the Python-visible ``classify``
         *
         * @param sectionName The name of the `section`_ the part belongs to
         * @param section The `section`_ the part belongs to, or ``None``
         * @param partKeys The current state of the `KVPs`_ for the part
         *
         * @return The classified mod objects, as a Python ``List[Tuple[str, str]]``
         */
        py::list classifyFromPy(const std::string &sectionName, const py::object &section, const py::object &partKeys);

        /**
         * @brief The .ini-domain customization points every Python-facing classifier uses
         */
        static Core::ClassifierConfig makeConfig();
};


/**
 * @brief
 @rst
 The `pybind11`_-facing ``WWMISectionClassifier``: a :cpp:class:`PyGIMISectionClassifier` -- its tables kept as `Python`_
 objects, re-read at every classification -- built from :cpp:func:`AGRemapCore::WWMISectionClassifier::setupOf`, which
 classifies as :cpp:func:`AGRemapCore::WWMISectionClassifier::classifyPart` does
 @endrst
 */
class PyWWMISectionClassifier: public PyGIMISectionClassifier {
    public:
        using WWMICore = AGRC::WWMISectionClassifier;

        /**
         * @brief Builds the classifier of one character -- see :cpp:class:`AGRemapCore::WWMISectionClassifier`
         */
        static std::unique_ptr<PyWWMISectionClassifier> make(py::object modType, py::object version, std::vector<std::string> components,
                                                             std::vector<std::string> roles, std::vector<std::pair<std::string, std::string>> hashOnly,
                                                             std::vector<std::string> remapNames);

        PyWWMISectionClassifier(py::object hashKeyOnlyToModObj, py::object hashes, py::object indexKeyToModObj, py::object indices,
                                py::object version, py::object hashNonVersionVals, py::object indexNonVersionVals);

        /**
         * @brief Every object the classifier files -- :cpp:member:`AGRemapCore::WWMISectionClassifier::objects`
         */
        std::vector<ModObj> objects;

        /**
         * @brief Every ``vb0`` hash the character has had, lowercased
         */
        std::unordered_set<std::string> vb0s;

        /**
         * @brief The names a `section`_ of a previous fix carries
         */
        std::vector<std::string> remapNames;

        /**
         * @brief :cpp:func:`AGRemapCore::WWMISectionClassifier::classifyPart`, over the tables re-read from `Python`_
         */
        py::list classifyPartFromPy(const std::string &sectionName, const py::object &section, const py::object &part, const py::object &kvps);
};


void initCppGIMISectionClassifier(pybind11::module_ &m);

#endif
