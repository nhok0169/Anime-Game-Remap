#ifndef AGRemapCore_TemplateParser_H
#define AGRemapCore_TemplateParser_H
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

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/BaseIniGraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniParsers/MigotoParser.h"
#include "AGRemapCore/model/strategies/iniParsers/IniFileParseContext.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseRows.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollectRow.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/ResEdit.h"


namespace AGRemapCore {
    /**
     * @brief
     @rst
     The base of a plain-C++ parser that parses one :cpp:class:`AGRemapCore::IniFile` by its classifiers and a list of
     steps -- the parser counterpart of :cpp:class:`TemplateFixer` :raw-html:`<br />` :raw-html:`<br />`

     A subclass sets up its classifiers and steps in its constructor -- or a factory builds one and hands it its list,
     as :cpp:func:`GIMIClassicParser::parser` does. This class supplies what every such parser needs and none of them
     is about:

     * the parse context: an :cpp:class:`IniFileParseContext` over the ``.ini`` file, owned here and installed as the
       parser's context
     * owning what the parser is built from: its :cpp:class:`GIMISectionClassifier`\\ s (:cpp:func:`ownClassifier`)
       and its edits (:cpp:func:`addCommandEdit`, :cpp:func:`ownStep`, :cpp:func:`ownResEdit`), which
       :cpp:class:`MigotoParser` itself only borrows

     The steps worth sharing between parsers are edits of their own -- a :cpp:class:`GraphCollect` of the standard rows
     (:cpp:struct:`IniParseRows`), a :cpp:class:`GraphVarApply` making a variable from them -- and
     another ``.ini`` of the mod is read through :cpp:func:`IniFile::linkedInis`. All of them live on
     :cpp:class:`MigotoParser`, so a parser built from `Python`_ on the bound ``MigotoParser`` has the same pieces; what is
     here is only the C++ ownership a `Python`_ list gives for free
     @endrst
     */
    class TemplateParser: public MigotoParser<> {
        public:
            /**
             * @brief
             @rst
             The texture overrides of 'ini' (``hash = <a game texture>`` / ``this = Resource...``): per `section`_
             with a ``hash``, its first ``this =`` in the `section`_ itself :raw-html:`<br />` :raw-html:`<br />`

             Each comes as its hash, lowercased, and the row of its ``this =``: the resource is
             :cpp:member:`GraphCollectRow::value`, and the `section`_'s own ``if`` blocks around it are
             :cpp:member:`GraphCollectRow::guards` and :cpp:member:`GraphCollectRow::condition` -- the
             `section`_ is its graph's root, so no caller adds a condition
             @endrst
             *
             * @param ini The ``.ini`` file
             *
             * @return The overrides, in the order of the `sections`_
             */
            static std::vector<std::pair<std::string, GraphCollectRow<>>> textureOverrides(IniFile& ini);

            /**
             * @brief A step of the parser
             */
            using GroupEdit = BaseIniGraphGroupEdit<>;

            /**
             * @brief Constructs a new parser
             *
             * @param iniFile The .ini file to parse
             * @param modTypeId The id of the mod type the parser is for, if any
             * @param modObjs The mod objects to parse. **Default**: none
             */
            TemplateParser(IniFile* iniFile, std::optional<int> modTypeId, std::vector<ModObj> modObjs = {});

            TemplateParser(const TemplateParser&) = delete;
            TemplateParser& operator=(const TemplateParser&) = delete;

            /**
             * @brief Keeps 'classifier' alive as long as the parser
             *
             * @param classifier The classifier
             *
             * @return The classifier, now owned here
             */
            Classifier& ownClassifier(std::unique_ptr<Classifier> classifier);

            /**
             * @brief Keeps 'step' alive as long as the parser, without running it -- for a step another edit runs
             *
             * @param step The step
             *
             * @return The step, now owned here
             */
            GroupEdit& ownStep(std::unique_ptr<GroupEdit> step);

            /**
             * @brief Keeps 'edit' alive as long as the parser -- for a resource edit a collect borrows
             *
             * @param edit The resource edit
             *
             * @return The edit, now owned here
             */
            BaseResEdit<>& ownResEdit(std::unique_ptr<BaseResEdit<>> edit);

            /**
             * @brief Owns 'step' and adds it to the end of :cpp:member:`MigotoParser::commandEdits`
             *
             * @param step The step
             *
             * @return The step, now owned here
             */
            GroupEdit& addCommandEdit(std::unique_ptr<GroupEdit> step);

            /**
             * @brief Keeps 'object' alive as long as the parser -- for what its steps borrow (a `section`_, a graph, a
             * `Z3`_ context)
             *
             * @param object The object
             */
            void keepAlive(std::shared_ptr<void> object);

        protected:
            /**
             * @brief The parse context over the .ini file being parsed
             */
            IniFileParseContext ctx_;

        private:
            std::vector<std::shared_ptr<void>> kept_;

            std::vector<std::unique_ptr<Classifier>> classifiers_;
            std::vector<std::unique_ptr<GroupEdit>> steps_;
            std::vector<std::unique_ptr<BaseResEdit<>>> resEdits_;
    };
}

#endif
