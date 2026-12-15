#ifndef AGRemapPyBind_PyTexEdit_H
#define AGRemapPyBind_PyTexEdit_H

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

#include <string>

#include <pybind11/pybind11.h>

#include "PyResEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/TexEdit.h"


namespace py = pybind11;
namespace AGRC = AGRemapCore;


/**
 * @brief
 @rst
 The `pybind11`_-facing :cpp:class:`AGRemapCore::TexCreate` -- the core class builds the resource
 (:cpp:func:`AGRemapCore::TexCreate::makeResModel`); the `section`_ is built through `Python`_, which has to own
 it, and both stay overridable from a `Python`_ subclass
 @endrst
 */
class PyTexCreate: public PyResCreateMixin<AGRC::TexCreate<std::string, std::string>> {
    public:

        /**
         * @brief The exact Python :class:`TexCreator` given, which the core class's ``texCreator`` holds too
         */
        py::object texCreatorObj;

        /**
         * @brief
         @rst
         The exact `Python`_ function given for creating the texture, or ``None`` -- the core class's ``fixFunc``
         calls it
         @endrst
         */
        py::object fixFuncObj;

        /**
         * @brief Constructs a new texture-creating resource edit
         *
         * @param resModObj The Python tuple id of the mod object holding the resource's graph
         * @param texName The name for the type of texture
         * @param texCreator The Python :class:`TexCreator` for the texture file
         * @param resType The name of the type of resource
         * @param fixFunc A custom Python function for creating the texture, or ``None``
         */
        PyTexCreate(py::object resModObj, std::string texName, py::object texCreator, std::string resType, py::object fixFunc);

        // Not copyable: the core class owns the sections it builds, and pybind11 would otherwise instantiate a copy
        PyTexCreate(const PyTexCreate&) = delete;
        PyTexCreate& operator=(const PyTexCreate&) = delete;

        /**
         * @brief Sets the creator, keeping the Python object given -- see \ref texCreatorObj
         */
        void setTexCreator(py::object creator);

        /**
         * @brief Sets the custom function, keeping the Python object given -- see \ref fixFuncObj
         */
        void setFixFunc(py::object fixFunc);

        py::object pySelf() const override;
        void buildResModel(const std::string &resType, const std::string &srcPath, const std::string &fixedPath,
                            const std::string &modName, const std::string &fileKey, Context &ctx) override;
};


/**
 * @brief
 @rst
 The `pybind11`_-facing :cpp:class:`AGRemapCore::TexReplace` -- the core class builds the resource
 (:cpp:func:`AGRemapCore::TexReplace::makeResModel`), and a `Python`_ subclass may still override how
 @endrst
 */
class PyTexReplace: public PyResEditMixin<AGRC::TexReplace<std::string, std::string>> {
    public:

        /**
         * @brief The exact Python :class:`TexEditor` given, which the core class's ``texEditor`` holds too
         */
        py::object texEditorObj;

        /**
         * @brief
         @rst
         The exact `Python`_ function given for editing the texture, or ``None`` -- the core class's ``fixFunc``
         calls it
         @endrst
         */
        py::object fixFuncObj;

        /**
         * @brief Sets the editor, keeping the Python object given -- see \ref texEditorObj
         */
        void setTexEditor(py::object editor);

        /**
         * @brief Sets the custom function, keeping the Python object given -- see \ref fixFuncObj
         */
        void setFixFunc(py::object fixFunc);

        /**
         * @brief Constructs a new texture-editing resource edit
         *
         * @param resModObj The Python tuple id of the mod object holding the resource's graph
         * @param texEditor The Python :class:`TexEditor` for the texture file
         * @param resType The name of the type of resource
         * @param fixFunc A custom Python function for editing the texture, or ``None``
         * @param resSubType The name of the subtype of the resource, or ``None``
         */
        PyTexReplace(py::object resModObj, py::object texEditor, std::string resType, py::object fixFunc,
                      const py::object &resSubType, std::string modObj = "");

        py::object pySelf() const override;
        void buildResModel(const std::string &resType, const std::string &srcPath, const std::string &fixedPath,
                            const std::string &modName, const std::string &fileKey, Context &ctx) override;
};


void initCppTexCreate(pybind11::module_ &m);

void initCppTexReplace(pybind11::module_ &m);

#endif
