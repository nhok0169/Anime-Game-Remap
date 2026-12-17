#ifndef AGRemapCore_BaseIniPartEdit_H
#define AGRemapCore_BaseIniPartEdit_H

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


#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace AGRemapCore {
    class GraphEditVariables;

    /**
     * @brief
     @rst
     Base class for a filter that edits some part of a ``.ini`` file :raw-html:`<br />`
     :raw-html:`<br />`

     .. note::
        There is no common ``edit``/``editFromIni`` declared here: every subclass takes genuinely different arguments and returns a different type
        (:cpp:class:`BaseIniGraphEdit` edits an :cpp:class:`IniSectionGraph`,
        :cpp:class:`BaseRegEdit` edits an :cpp:class:`IfContentPart`,
        :cpp:class:`BaseIniGraphGroupEdit` edits a whole vector of
        :cpp:class:`IniGraphGroup`\\s) -- so each of those declares its own **typed**
        ``edit``/``editFromIni`` pair instead, and only #clear (which really is common) lives here
     @endrst
     */
    class BaseIniPartEdit {
        public:
            virtual ~BaseIniPartEdit() = default;

            /**
             * @brief Clears any saved state information. No-op by default
             */
            virtual void clear();

            /**
             * @brief
             @rst
             What the edit borrows that nothing else keeps alive -- eg. the `Python`_ objects an edit built in `Python`_
             holds (its tables, its adapters) -- kept as long as the edit
             @endrst
             */
            std::vector<std::shared_ptr<void>> owned;

            /**
             * @brief
             @rst
             The variables of the list the edit runs in -- a parser's or a fixer's parse data
             (:cpp:func:`IniParseData::variables`) -- set by the parser or fixer before each run, for an edit that takes a
             value by a variable's name (eg. :cpp:member:`RegNewVals::fromVariables`). ``nullptr`` outside a list
             @endrst
             */
            const GraphEditVariables* runVariables = nullptr;

            /**
             * @brief
             @rst
             The decision of the list that runs this edit: the name of a variable in #runVariables -- a ``bool``, true to
             run, or a set of objects that #onlyWhenKey must be in: ``std::set<std::pair<std::string, std::string>>``, or
             one per .ini group (``std::set<std::tuple<long long, std::string, std::string>>``, in it in any group).
             A list is the same for every mod and its decisions pick, per mod, which of its edits run -- eg. one fill per
             row of a pair's table, run only for the rows a decision kept. The parser or fixer running the list skips an
             edit whose gate is closed (#whenOpen). **Default**: empty, always runs
             @endrst
             */
            std::string onlyWhen;

            /**
             * @brief
             @rst
             What must be in the set #onlyWhen names for the edit to run; unused when #onlyWhen names a ``bool``.
             **Default**: none
             @endrst
             */
            std::optional<std::pair<std::string, std::string>> onlyWhenKey;

            /**
             * @brief
             @rst
             Whether the edit runs, by #onlyWhen and #onlyWhenKey against #runVariables: always with no #onlyWhen, never
             when its variable is missing or of another type
             @endrst
             *
             * @return Whether the edit runs
             */
            bool whenOpen() const;
    };
}

#endif
