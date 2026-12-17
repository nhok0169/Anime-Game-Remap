#ifndef AGRemapCore_IniFile_H
#define AGRemapCore_IniFile_H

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

#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include <tsl/ordered_map.h>
#include <tsl/ordered_set.h>

#include "AGRemapCore/constants/DownloadMode.h"
#include "AGRemapCore/model/IniGraphGroup.h"
#include "AGRemapCore/model/iniresources/IniResource.h"
#include "AGRemapCore/model/Version.h"
#include "AGRemapCore/model/iftemplate/IfTemplate.h"
#include "AGRemapCore/model/strategies/ModType.h"
#include "AGRemapCore/model/strategies/iniClassifiers/BaseIniClassifier.h"
#include "AGRemapCore/tools/ObjectLifetime.h"
#include "AGRemapCore/tools/z3/Z3Context.h"
#include "AGRemapCore/tools/z3/Z3Predicate.h"
#include "AGRemapCore/view/BaseLogger.h"


namespace AGRemapCore {

    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    class BaseIniRemover;

    class IniSharedState;
    class IniParseData;

    /**
     * @brief
     @rst
     Class to handle ``.ini`` files
     @endrst
     */
    class IniFile {
        public:

            /**
             * @brief
             @rst
             What #parse produces, and what #getParseData caches -- the parsed
             :cpp:class:`IniGraphGroup`\s keyed by the :cpp:enum:`ModTypeId` of the
             :cpp:class:`ModType` whose parser produced them :raw-html:`<br />` :raw-html:`<br />`

             Move-only, since :cpp:class:`IniGraphGroup` is
             @endrst
             */
            using ParseData = std::unordered_map<int, std::vector<IniGraphGroup<>>>;

            /**
             * @brief
             @rst
             Constructs a new .ini file. Does not read anything from disk yet -- see #readFileLines
             @endrst
             *
             * @param file The file path to the .ini file. If this is ``std::nullopt``, 'txt' is
             *      used as the content of the .ini file instead
             * @param txt Used as the text content of the .ini file if 'file' is ``std::nullopt``
             * @param gameTypeIds
             @rst
             The specific games to filter classification on, if known -- passed through to
             :cpp:func:`BaseIniClassifier::classify`/:cpp:func:`BaseIniClassifier::checkIsFixedMod`
             as the corresponding :cpp:enum:`GameTypeId`\\s, for those ids that map to one (see
             :cpp:func:`GameTypeIdTools::getEnum`) :raw-html:`<br />` :raw-html:`<br />`

             Stored as plain ``int``\\s (not :cpp:enum:`GameTypeId` itself), matching this codebase's
             usual convention of keeping id-shaped config data as plain ints so a custom game id
             not registered in :cpp:enum:`GameTypeId` can still be stored, even though it won't
             actually narrow classification (the classifier's own API only accepts real
             :cpp:enum:`GameTypeId`\\s) :raw-html:`<br />` :raw-html:`<br />`

             ``std::nullopt`` means every game -- see :cpp:type:`GameTypeIdFilter` for why an
             **empty** set does not :raw-html:`<br />` :raw-html:`<br />`

             **Default**: ``std::nullopt``
             @endrst
             * @param filteredFromModTypeIds
             @rst
             The specific :cpp:enum:`ModTypeId`\\s (by id) to accept when classifying #modTypes. If
             this is ``std::nullopt``, every :cpp:enum:`ModTypeId` the classifier reports is
             accepted :raw-html:`<br />` :raw-html:`<br />`

             **Default**: ``std::nullopt``
             @endrst
             * @param forcedFromModTypeIds
             @rst
             The specific :cpp:enum:`ModTypeId`\\s (by id) to forcibly use for #modTypes, overriding
             whatever the classifier itself would have determined -- see #classify :raw-html:`<br />`
             :raw-html:`<br />`

             **Default**: ``std::nullopt``
             @endrst
             * @param overrideModTypes
             @rst
             :cpp:class:`ModType`\\s, keyed by their :cpp:enum:`ModTypeId`, that take precedence
             over the global registry (:cpp:func:`ModTypeIdTools::getModType`) when #classify
             resolves a classified/forced :cpp:enum:`ModTypeId` into an actual
             :cpp:class:`ModType` :raw-html:`<br />` :raw-html:`<br />`

             If this is ``std::nullopt``, treated the same as an empty map (nothing overridden)
             :raw-html:`<br />` :raw-html:`<br />`

             **Default**: ``std::nullopt``
             @endrst
             * @param iniClassifier
             @rst
             The classifier used to identify what mod(s) belong to this .ini file :raw-html:`<br />`
             :raw-html:`<br />`

             This is a non-owning pointer to a classifier owned elsewhere -- if this is ``nullptr``,
             uses the shared default classifier from :cpp:func:`GlobalIniClassifiers::classifier`
             instead :raw-html:`<br />` :raw-html:`<br />`

             **Default**: ``nullptr``
             @endrst
             * @param parseData
             @rst
             Pre-existing parse data for this ``.ini`` file, if some earlier pass already produced it
             -- see #getParseData :raw-html:`<br />` :raw-html:`<br />`

             ``std::nullopt`` (the default) means "not parsed yet", which is **distinct** from a
             present-but-empty map ("parsed, and it found nothing"): #fix re-parses only in the
             former case :raw-html:`<br />` :raw-html:`<br />`

             **Default**: ``std::nullopt``
             @endrst
             * @param downloadMode
             @rst
             The download mode used to handle file downloads -- see #downloadMode :raw-html:`<br />`
             :raw-html:`<br />`

             **Default**: :cpp:enumerator:`DownloadMode::Normal`
             @endrst
             * @param fromVersion
             @rst
             The game version the ``.ini`` file originates from -- see #fromVersion :raw-html:`<br />`
             :raw-html:`<br />`

             **Default**: ``std::nullopt``
             @endrst
             * @param toVersion
             @rst
             The game version to fix the ``.ini`` file *to* -- see #toVersion :raw-html:`<br />`
             :raw-html:`<br />`

             **Default**: ``std::nullopt``
             @endrst
             * @param filteredToModTypeIds
             @rst
             The ids of the target mod types to accept when fixing -- see #filteredToModTypeIds
             :raw-html:`<br />` :raw-html:`<br />`

             **Default**: ``std::nullopt``
             @endrst
             */
            explicit IniFile(std::optional<std::string> file = std::nullopt, std::string txt = "",
                                  std::optional<std::unordered_set<int>> gameTypeIds = std::nullopt,
                                  std::optional<std::unordered_set<int>> filteredFromModTypeIds = std::nullopt,
                                  std::optional<std::unordered_set<int>> forcedFromModTypeIds = std::nullopt,
                                  std::optional<std::unordered_map<int, ModType>> overrideModTypes = std::nullopt,
                                  BaseIniClassifier* iniClassifier = nullptr,
                                  std::optional<ParseData> parseData = std::nullopt,
                                  DownloadMode downloadMode = DownloadMode::Normal,
                                  std::optional<Version> fromVersion = std::nullopt,
                                  std::optional<Version> toVersion = std::nullopt,
                                  std::optional<std::unordered_set<int>> filteredToModTypeIds = std::nullopt);

            // Read through plain pointers by parsers, fixers and the Python binding -- see ObjectLifetime
            virtual ~IniFile() {
                ObjectLifetime::released(this);
            }

            /**
             * @brief
             @rst
             The game version the ``.ini`` file originates from, or ``std::nullopt`` to treat it as
             coming from the latest version :raw-html:`<br />` :raw-html:`<br />`

             This is what #parse hands to :cpp:func:`IniParseBuilder::build`, and so what decides
             *which* parser a version-dependent :cpp:member:`ModType::iniParseBuilder` picks for
             this particular file :raw-html:`<br />` :raw-html:`<br />`

             A plain, publicly mutable member rather than a getter/setter pair, matching
             #downloadMode :raw-html:`<br />` :raw-html:`<br />`

             .. note::
                Reassigning this after a parser has already been built for some mod type does
                **not** rebuild that parser -- #parse caches one parser per mod type. Call #clear
                first if the version needs to change mid-flight

             **Default**: ``std::nullopt``
             @endrst
             */
            std::optional<Version> fromVersion;

            /**
             * @brief
             @rst
             The game version to fix the ``.ini`` file **to**, or ``std::nullopt`` for the latest
             :raw-html:`<br />` :raw-html:`<br />`

             The counterpart to #fromVersion. Together they are the two version halves of the
             :cpp:type:`IniFixBuilder::ArgsRepo` key, so this decides *which* fixer a
             version-dependent :cpp:member:`ModType::iniFixBuilder` picks for each target mod
             :raw-html:`<br />` :raw-html:`<br />`

             Publicly mutable, with the same staleness caveat as #fromVersion: reassigning it after #fix has already built the
             fixers does not rebuild them -- call #clear first :raw-html:`<br />` :raw-html:`<br />`

             **Default**: ``std::nullopt``
             @endrst
             */
            std::optional<Version> toVersion;

            /**
             * @brief
             @rst
             The names of the target mod types to fix to, or ``std::nullopt`` for **all of them**
             :raw-html:`<br />` :raw-html:`<br />`

             One source mod routinely fixes to several targets (``Jean`` fixes to both ``JeanCN``
             and ``JeanSea``), and by default #fix runs the fixer for every target the
             :cpp:type:`IniFixBuilder::ArgsRepo` lists for it. Setting this narrows that fan-out to
             just the listed targets :raw-html:`<br />` :raw-html:`<br />`

             .. note::
                ``std::nullopt`` and an **empty set** mean different things: ``std::nullopt`` is
                "no filter, fix to every target", while an empty set filters *everything* out and so
                fixes to nothing

             .. note::
                :cpp:enum:`ModTypeId`\s, matching the constructor's 'filteredFromModTypeIds' on
                the *source* side -- both halves of the filter speak ids. The
                :cpp:type:`IniFixBuilder::ArgsRepo` is keyed by mod **name**, so #getFixers
                resolves each id through :cpp:func:`ModTypeIdTools::getName` before handing the
                filter to :cpp:func:`IniFixBuilder::buildAll`. An id that no
                :cpp:enum:`ModTypeId` recognizes contributes no name, and so matches nothing
                :raw-html:`<br />` :raw-html:`<br />`

             **Default**: ``std::nullopt``
             @endrst
             */
            std::optional<std::unordered_set<int>> filteredToModTypeIds;

            /**
             * @brief
             @rst
             The :cpp:enum:`ModTypeId`\s (by id) to fall back on when the classifier recognises
             nothing :raw-html:`<br />` :raw-html:`<br />`

             These come into play in exactly one situation: #classify ran the classifier, and the
             classifier recognised **no** mod type at all. In that case #getModTypes is built from
             these ids instead, exactly as it would have been from the classifier's own answer.
             Two situations it is deliberately **not** in play for:

             * a ``.ini`` file with #getForcedFromModTypeIds set -- the classifier is never
               consulted for mod types there, so there is nothing to fall back *from*
             * a ``.ini`` file the classifier **did** recognise, as a mod type that
               ``filteredFromModTypeIds`` then rejected -- that file was classified; the caller
               simply filtered its answer away, and handing it the fallback would quietly undo
               that filter

             :raw-html:`<br />`

             It also stops #classify forcing #isMod to ``false`` when a mod-type filter was
             supplied and nothing survived it -- having a fallback at all is precisely what lets a
             caller fix a file the classifier did not recognise :raw-html:`<br />`
             :raw-html:`<br />`

             .. note::
                **Ids**, not :cpp:class:`ModType`\s, for the same reason every other mod-type field
                here is: each is resolved through #getModTypes' own resolver, so an override
                registered after this was set is still honoured. An id naming nothing registered is
                skipped, exactly as it is on the forced path

             .. note::
                Ordered (``tsl::ordered_set``) rather than an ``std::unordered_set``: these land in
                #getModTypes, which is itself insertion-ordered, and #fix walks that map to build
                one fixer per mod type -- so a shuffled fallback set would reorder the fix's own
                output

             **Default**: empty, meaning no fallback
             @endrst
             */
            tsl::ordered_set<int> defaultModTypeIds;

            /**
             * @brief
             @rst
             Where this ``.ini`` file reports progress and problems, or ``nullptr`` for nowhere
             :raw-html:`<br />` :raw-html:`<br />`

             Optional on purpose, and ``nullptr`` by default: nothing here *needs* a view to do its
             work, so a caller with no interest in the narration -- a test, a batch job, anything
             embedding this as a library -- leaves it unset and every message is simply dropped
             rather than buffered :raw-html:`<br />` :raw-html:`<br />`

             A ``shared_ptr`` rather than a bare pointer, for the same reason
             :cpp:member:`RemapService::logger` is one: a :cpp:class:`BaseLogger` subclass defined
             in `Python`_ has to stay alive for exactly as long as this object holds it, whatever
             the `Python`_ side does with its own reference :raw-html:`<br />` :raw-html:`<br />`

             .. note::
                Set rather than passed -- there is no constructor parameter for it, matching
                #fromVersion and #defaultModTypeIds. A ``.ini`` file is routinely built before the
                caller has decided where its output should go
             @endrst
             */
            std::shared_ptr<BaseLogger> logger;

            /**
             * @brief
             @rst
             The ``.ini`` files this one is fixed among, as they read with no fix in them, or ``nullptr`` for none
             :raw-html:`<br />` :raw-html:`<br />`

             :cpp:class:`RemapService` sets it to the state of its run before it fixes this file; the parsers and
             fixers read another file only through it (#linkedInis). Set rather than passed, as #logger is
             @endrst
             */
            std::shared_ptr<IniSharedState> sharedState;

            /**
             * @brief
             @rst
             The download mode used to handle file downloads :raw-html:`<br />` :raw-html:`<br />`

             A plain, publicly mutable member rather than a getter/setter pair -- callers both read
             it (eg. :cpp:func:`RegFillMissing::editFromIni`) and reassign it between passes over
             the same ``.ini`` file :raw-html:`<br />` :raw-html:`<br />`

             **Default**: :cpp:enumerator:`DownloadMode::Normal`
             @endrst
             */
            DownloadMode downloadMode = DownloadMode::Normal;

            /**
             * @brief The file path to the .ini file, or ``std::nullopt`` if this .ini file has no
             *      backing file and is only ever driven by its in-memory text content
             */
            const std::optional<std::string>& getFile() const;

            /**
             * @brief
             @rst
             The line ending this ``.ini`` file was read with -- see the private ``lineEnding_``
             :raw-html:`<br />` :raw-html:`<br />`

             Public because the fix does not write through this class: every generated file goes out
             via :cpp:func:`IniFileFixContext::writeFixedFile`, which has to restore the same ending
             or a ``CRLF`` mod ends up half rewritten as ``LF``
             @endrst
             */
            const std::string& lineEnding() const;

            /**
             * @brief
             @rst
             The text content of the .ini file, as of the last call to #readFileLines (or the
             constructor's ``txt`` argument, if #getFile is ``std::nullopt``)
             @endrst
             */
            const std::string& getFileTxt() const;

            /**
             * @brief
             @rst
             The text lines of the .ini file, as of the last call to #readFileLines (or the
             constructor's ``txt`` argument, if #getFile is ``std::nullopt``) :raw-html:`<br />`
             :raw-html:`<br />`

             Each line ends with a newline character (``\\n``), except possibly the last line
             @endrst
             */
            const std::vector<std::string>& getFileLines() const;

            /**
             * @brief Whether the lines of the .ini file have been read at least once, either via
             *      #readFileLines or, for a file-less .ini file, the constructor's ``txt`` argument
             */
            bool fileLinesRead() const;

            /**
             * @brief
             @rst
             Reads the lines of the .ini file, similar to Python's `readlines`_ :raw-html:`<br />`
             :raw-html:`<br />`

             If #getFile is ``std::nullopt``, this does not read anything from disk and simply
             returns the existing value of #getFileLines instead :raw-html:`<br />` :raw-html:`<br />`

             .. _readlines: https://docs.python.org/3/tutorial/inputoutput.html#methods-of-file-objects
             @endrst
             *
             * @return The text lines read from the .ini file
             *
             * @throws std::runtime_error if #getFile holds a file path that cannot be opened
             */
            const std::vector<std::string>& readFileLines();

            /**
             * @brief
             @rst
             Replaces the text content of the ``.ini`` file, re-splitting it into #getFileLines
             :raw-html:`<br />` :raw-html:`<br />`

             The split is the same one `Python`_'s ``str.splitlines(keepends = True)`` does --
             every resulting line keeps its own trailing newline, except possibly the last one if
             'txt' does not end with one :raw-html:`<br />` :raw-html:`<br />`

             .. note::
                In-memory only -- nothing reaches disk until #write is called. This is deliberately
                the *text* counterpart of #readFileLines rather than a full invalidation: the
                parsed `sections`_ (#getIfTemplates) and the classification results are **not**
                recomputed, so a caller that rewrites the text and then wants either of those
                refreshed has to ask for it (#getIfTemplates with ``flush = true``, or #clear)

             .. note::
                Public specifically so a :cpp:class:`BaseIniRemover` can hand back the text it
                stripped a fix out of -- see :cpp:func:`RemapIniRemover::remove`. Unlike a fixer (which
                writes *new* files and reaches the ``.ini`` file through
                :cpp:class:`IniFixContext`), a remover edits the one file it was handed, in place,
                and :cpp:class:`BaseIniRemover` holds that file directly
             @endrst
             *
             * @param txt The new text content of the .ini file
             */
            void setFileTxt(std::string txt);

            /**
             * @brief
             @rst
             Writes the ``.ini`` file's text content back to disk :raw-html:`<br />` :raw-html:`<br />`

             It behaves as follows:

             #. A ``.ini`` file with no path (#getFile is ``std::nullopt``) writes nothing. If 'txt'
                was given it becomes the new #getFileTxt first (via #setFileTxt); either way the
                current #getFileTxt is what comes back
             #. Otherwise ``txt`` -- or #getFileTxt when 'txt' is ``std::nullopt`` -- is written to
                #getFile and returned
             #. Note the asymmetry, which is kept on purpose: writing an
                explicit 'txt' to a ``.ini`` file that *has* a path does **not** update #getFileTxt,
                only the file on disk
             @endrst
             *
             * @param txt The text to write. **Default**: ``std::nullopt``, meaning #getFileTxt
             *
             * @return The text that was written to the .ini file
             *
             * @throws std::runtime_error if #getFile holds a file path that cannot be opened for writing
             */
            std::string write(std::optional<std::string> txt = std::nullopt);

            /**
             * @brief
             @rst
             Whether 'line' is a `section`_ header -- after skipping leading whitespace, it starts
             with ``[`` :raw-html:`<br />` :raw-html:`<br />`

             This is 3DMigoto's own rule: a line that starts with ``[`` opens a new `section`_
             whether or not it has a closing ``]``, so a malformed header such as
             ``[Textrun = CommandList\global\ORFix\ORFix`` ends the `section`_ before it rather than
             being read as one of its keys :raw-html:`<br />` :raw-html:`<br />`

             .. note::
                Public because it is the *definition* of a `section`_ boundary this class parses by,
                and a :cpp:class:`BaseIniRemover` deleting `sections`_ out of #getFileLines has to
                cut on exactly the same boundaries #getIfTemplates was built from -- see
                :cpp:func:`RemapIniRemover::remove`. Re-deriving it there would be a silent correctness
                coupling waiting to drift
             @endrst
             *
             * @param line The line to test
             */
            static bool isSectionHeaderLine(const std::string& line);

            /**
             * @brief
             @rst
             Extracts the `section`_ name out of a ``[SectionName]`` header line -- the substring
             between the first ``[`` and the first ``]`` after it, trimmed of surrounding whitespace.
             As in 3DMigoto, a header with no ``]`` takes the rest of the line as its name, and
             anything after the ``]`` is ignored :raw-html:`<br />` :raw-html:`<br />`

             Falls back to the whole trimmed line when there is no ``[`` :raw-html:`<br />`
             :raw-html:`<br />`

             Public for the same reason as #isSectionHeaderLine -- the name this returns is the key
             #getIfTemplates files that `section`_ under
             @endrst
             *
             * @param line The header line to read the name out of
             */
            static std::string getSectionNameFromLine(const std::string& line);

            /**
             * @brief
             @rst
             Whether a `section`_ named 'name' declared again in the same ``.ini`` file is MERGED into
             its first declaration, rather than ignored :raw-html:`<br />` :raw-html:`<br />`

             This is 3DMigoto's rule for a file it includes (every mod's ``.ini``, each under a namespace
             of its own): a `section`_ whose name starts with one of 3DMigoto's section prefixes
             (``ShaderOverride``, ``ShaderRegex``, ``TextureOverride``, ``CustomShader``,
             ``CommandList``, ``BuiltInCustomShader``, ``BuiltInCommandList``, ``Resource``, ``Key``,
             ``Preset``, ``Include``) is namespaced, and a repeat of it is rejected -- the first
             declaration is the one that runs. Any other name (``[Constants]``, ``[Present]``,
             ``[ClearRenderTargetView]``, ...) cannot be namespaced, and a repeat's lines are appended
             to the first's. Names are compared without regard to case, as 3DMigoto compares them
             @endrst
             *
             * @param name The `section`_'s name
             */
            static bool mergesRepeatedSection(const std::string& name);

            /**
             * @brief
             @rst
             Classifies the .ini file, determining #isMod, #isFixed, and #modTypes -- reads the
             .ini file first via #readFileLines if it hasn't been read yet :raw-html:`<br />`
             :raw-html:`<br />`

             * If the constructor's ``forcedFromModTypeIds`` argument was ``std::nullopt``, calls the
               classifier's own :cpp:func:`BaseIniClassifier::classify` normally: #isMod/#isFixed are
               set from its result, and #modTypes is built from its ``modType`` map (filtered down
               to the constructor's ``filteredFromModTypeIds`` argument, when given), resolving each id
               to an actual :cpp:class:`ModType` via the constructor's ``overrideModTypes``/the
               global registry
             * If the constructor's ``forcedFromModTypeIds`` argument had a value, the classifier is
               never asked to classify a :cpp:enum:`ModTypeId` at all -- only
               :cpp:func:`BaseIniClassifier::checkIsFixedMod` is called, to set #isMod/#isFixed
               independently of any specific mod type, and #modTypes is instead built directly from
               ``forcedFromModTypeIds`` (each id resolved to a :cpp:class:`ModType` the same way),
               skipping the classifier's own classification entirely
             @endrst
             */
            void classify();

            /**
             * @brief
             @rst
             Retrieves all the :cpp:class:`IfTemplate`\\s for the .ini file, keyed by `section`_ name
             -- same as #readIfTemplates, but caches the result after the first call :raw-html:`<br />`
             :raw-html:`<br />`

             .. note::
                Every :cpp:class:`IfTemplate` returned shares the same :cpp:class:`Z3Context`
                (this instance's own #z3Ctx_), which is what lets a caller later combine predicates from different
                `sections`_ of the same .ini file (eg. building an :cpp:class:`IniSectionGraph` over
                them)

             .. note::
                The key/value parsing skips comments and blank lines, preserves each key's
                original **case** (keys are not lowercased), splits on the first ``=`` or ``:``,
                and preserves the order of duplicate keys. It deliberately has no
                ``%``-interpolation and no multi-line continuation (leading whitespace is stripped
                from every line before a section is parsed)

             .. note::
                A single pass over #fileLines_ builds every section's :cpp:class:`IfTemplate`
                incrementally as section boundaries are discovered, rather than one pass to find
                boundaries followed by a second pass per section to build the parts
             @endrst
             *
             * @param flush Whether to re-parse the :cpp:class:`IfTemplate`\\s instead of using the cached values. **Default**: ``false``
             *
             * @return The parsed :cpp:class:`IfTemplate`\\s, keyed by `section`_ name
             */
            const tsl::ordered_map<std::string, std::unique_ptr<IfTemplate<std::string, std::string>>>& getIfTemplates(bool flush = false);

            /**
             * @brief
             @rst
             The name of every `section`_, in the order the ``.ini`` file declared them
             :raw-html:`<br />` :raw-html:`<br />`

             That order is load-bearing rather than cosmetic -- see
             :cpp:func:`IniParseContext::sectionNames`, which this answers. It is also why
             #getIfTemplates is a ``tsl::ordered_map`` and not an ``std::unordered_map``

             :raw-html:`<br />`

             .. note::
                Reads the ``.ini`` file if it has not been read yet, exactly as #getIfTemplates does
             @endrst
             */
            std::vector<std::string> getSectionNames();

            /**
             * @brief
             @rst
             The resource `section`_ a binding's value names (``Resource...`` or ``ref Resource...``), under the name the
             file declares it by -- found without regard to case, as 3DMigoto reads a section name -- or empty when the
             file declares no such `section`_
             @endrst
             *
             * @param value The value of the binding
             * @return The `section`_'s name, as declared
             */
            std::string resourceNamed(const std::string& value);

            /**
             * @brief The `section`_ named 'name', or ``nullptr`` when there is none
             *
             * @param name The name to look up
             */
            IfTemplate<std::string, std::string>* getSection(const std::string& name);

            /**
             * @brief
             @rst
             The call graph from the `section`_ 'root': it and every `section`_ it reaches through ``run =``, over this
             file's own `sections`_ (borrowed, not copied) and in this file's :cpp:class:`Z3Context`, so every
             condition the graph reports combines with this file's others. A 'root' the file does not have gives an
             empty graph :raw-html:`<br />` :raw-html:`<br />`

             What a value of a `section`_ is under each branch of a merged mod is a walk of this graph:
             :cpp:func:`GraphCollect::rowsOf`
             @endrst
             *
             * @param root The `section`_ to start from
             *
             * @return The graph
             */
            IniSectionGraph<std::string, std::string> sectionGraph(const std::string& root);

            /**
             * @brief What #copyGraph copies out of a file
             */
            struct GraphCopy {
                /**
                 * @brief Every `section`_ of the graph, deep-copied, with its name, in this file's order
                 */
                std::vector<std::pair<std::string, std::unique_ptr<IfTemplate<std::string, std::string>>>> sections;

                /**
                 * @brief Each resource of this file the copies name, under its new name and with all its `KVPs`_, by name
                 */
                std::vector<std::pair<std::string, std::vector<std::pair<std::string, std::string>>>> resources;
            };

            /**
             * @brief
             @rst
             A copy of the call graph from the `section`_ 'root' (#sectionGraph), to paste into another ``.ini`` file
             :raw-html:`<br />` :raw-html:`<br />`

             The copies are deep: editing them never touches this file. Each value naming one of this file's resources
             (``ResourceX``, ``ref ResourceX``, or a field of a list of them) is renamed to the resource's name followed
             by 'resourceSuffix', and each such resource comes back under that name with every `KVP`_ it has here --
             another file cannot name this one's resources, so it declares them again as its own. With ``RemapRef`` (the
             default) as the suffix, an undo leaves the files they name alone. A 'root' the file does not have gives an
             empty copy
             @endrst
             *
             * @param root The `section`_ to start from
             * @param resourceSuffix What each copied resource's name is followed by. **Default**: ``RemapRef``
             *
             * @return The copied `sections`_ and the resources they name
             */
            GraphCopy copyGraph(const std::string& root, const std::string& resourceSuffix = "RemapRef");

            /**
             * @brief What a `section`_ carries for an object to be found by it, eg. its ``hash`` and ``match_first_index``
             */
            using Identity = std::vector<std::pair<std::string, std::string>>;

            /**
             * @brief Resources declared somewhere other than this file's text, each by name with its `KVPs`_ -- see #resourceKVPs
             */
            using Resources = std::vector<std::pair<std::string, std::vector<std::pair<std::string, std::string>>>>;

            /**
             * @brief
             @rst
             The `KVPs`_ of the resource a binding names (``ResourceX``, ``ref ResourceX``) -- every key of its `section`_
             here, found as 3DMigoto finds it, without regard to case (#resourceNamed); else of the resource of that name
             in 'elsewhere', eg. the game files a parser referenced for the fix to declare, or the resources an adoption
             copied in (#adoptions). ``std::nullopt`` when neither has it
             @endrst
             *
             * @param binding The value of the binding
             * @param elsewhere Resources declared somewhere other than this file's text. **Default**: none
             *
             * @return The resource's `KVPs`_, eg. its ``filename`` and ``format``
             */
            std::optional<std::vector<std::pair<std::string, std::string>>> resourceKVPs(const std::string& binding,
                                                                                          const Resources& elsewhere = {});

            /**
             * @brief
             @rst
             The file the resource a binding names reads (its ``filename``), as an absolute path from this file's folder
             -- the resource found as #resourceKVPs finds it. ``std::nullopt`` for no binding, ``null``, a resource
             neither here nor in 'elsewhere', or one with no ``filename``. Whether the file is on disk is not asked
             @endrst
             *
             * @param binding The value of the binding, eg. ``ResourceBodyIB`` or ``ref ResourceBodyIB``
             * @param elsewhere Resources declared somewhere other than this file's text. **Default**: none
             *
             * @return The file's absolute path
             */
            std::optional<std::string> resourcePath(const std::string& binding, const Resources& elsewhere = {});

            /**
             * @brief Whether a file draws an object's buffers itself -- see #adoptions
             */
            using BindsBuffers = std::function<bool(IniFile&)>;

            /**
             * @brief One object #adoptions copies in: which of the identities it is, and its copied `sections`_
             */
            struct Adoption {
                std::size_t identity;                      //!< the index of the object's identity in what #adoptions was given
                std::shared_ptr<GraphCopy> copy;           //!< its `section`_ in the linked file, with every one it reaches (#copyGraph)
                IniFile* source = nullptr;                 //!< the linked file it is adopted from
            };

            /**
             * @brief
             @rst
             The objects this file ADOPTS from its linked files (#linkedInis) -- for a mod whose objects are split across
             ``.ini`` files :raw-html:`<br />` :raw-html:`<br />`

             When 'bindsBuffers' says this file draws the buffers itself, each identity that no `section`_ here carries
             and a linked file that does NOT draw the buffers carries is adopted: that `section`_ with every one it
             reaches, copied (#copyGraph). A `section`_ is matched when each of the identity's keys has the given value (first value,
             stripped, compared without regard to case). A graph is not adopted when one of its `sections`_ is named here
             too, nor when another adoption already took one of them. An empty identity matches nothing
             @endrst
             *
             * @param identities What a `section`_ of each object carries
             * @param bindsBuffers Whether a file draws the buffers itself
             *
             * @return Each adopted object, in the order of 'identities'
             */
            std::vector<Adoption> adoptions(const std::vector<Identity>& identities, const BindsBuffers& bindsBuffers);

            /**
             * @brief
             @rst
             The reverse of #adoptions: which of 'identities' a linked file's #adoptions takes from this file -- the
             objects this file then leaves alone
             @endrst
             *
             * @param identities What a `section`_ of each object carries
             * @param bindsBuffers Whether a file draws the buffers itself
             *
             * @return The indices into 'identities' of the objects given away
             */
            std::vector<std::size_t> givenAway(const std::vector<Identity>& identities, const BindsBuffers& bindsBuffers);

            /**
             * @brief
             @rst
             Adds a `section`_, replacing any already stored under 'name' :raw-html:`<br />`
             :raw-html:`<br />`

             This file takes ownership; the returned pointer is borrowed and stays valid until the
             `section`_ is replaced or removed. A *new* name is appended to the declaration order
             #getSectionNames reports, which is what a parser synthesizing a `section`_ needs
             @endrst
             *
             * @param name The name to store it under
             * @param section The `section`_ to add
             *
             * @return The added `section`_
             */
            IfTemplate<std::string, std::string>* addSection(const std::string& name,
                                                              std::unique_ptr<IfTemplate<std::string, std::string>> section);

            /**
             * @brief Removes the `section`_ named 'name', if there is one
             *
             * @param name The name to remove
             */
            void removeSection(const std::string& name);

            /**
             * @brief
             @rst
             Every file download recorded for this ``.ini`` file, **owned** here :raw-html:`<br />`
             :raw-html:`<br />`

             Filled by a parser through :cpp:func:`IniParseContext::addFileDownload`. Emptied by
             #clear, with the same danger #getResources carries
             @endrst
             */
            const std::vector<std::unique_ptr<IniResource>>& getFileDownloads() const;

            /**
             * @copydoc getFileDownloads() const
             */
            std::vector<std::unique_ptr<IniResource>>& getFileDownloads();

            /**
             * @brief
             @rst
             Renames this ``.ini`` file aside as a backup :raw-html:`<br />` :raw-html:`<br />`

             The file keeps its folder and gains the ``RemapBKUP`` prefix and a ``.txt`` extension,
             so a mod loader stops seeing it as a ``.ini`` file at all. Does nothing when there is
             no path, or nothing at that path
             @endrst
             *
             * @param makeCopy Whether to leave a copy of the disabled file back at the original path. **Default**: ``false``
             *
             * @return Where the file was moved to, or ``std::nullopt`` if nothing was moved
             */
            std::optional<std::string> disableIni(bool makeCopy = false);

            /**
             * @brief
             @rst
             Puts the ``.ini`` file back to 'originalTxt' after a fix threw part-way through
             :raw-html:`<br />` :raw-html:`<br />`

             A fix **moves the file aside before it writes** -- \ref disableIni renames
             ``X.ini`` to ``RemapBKUPX.txt`` and does not copy it back -- so between that rename and
             the write there is no ``.ini`` file at all. Without this, an exception in that window
             would leave the mod with nothing: the rename done, the write never reached
             :raw-html:`<br />` :raw-html:`<br />`

             .. note::
                Restoring from **memory** rather than from the backup on disk is deliberate. The
                backup is not something to rely on: a run with ``keepBackups`` off deletes it, and
                the rename may itself have overwritten an older backup the modder was keeping.
                \ref getFileTxt is what the fix was working from anyway, so it is both the most
                faithful copy and the one that is always there

             .. note::
                ``noexcept``, because \ref fix calls it while unwinding -- see its own guard
             @endrst
             *
             * @param originalTxt The content the file had before the fix started
             */
            void restoreAfterFailedFix(const std::string& originalTxt) noexcept;

            /**
             * @brief Parses all the :cpp:class:`IfTemplate`\\s for the .ini file -- see #getIfTemplates for the cached version
             *
             @rst
             A `section`_ declared more than once is read as 3DMigoto reads it (see
             #mergesRepeatedSection): one :cpp:class:`IfTemplate`, under the first declaration's name,
             holding every declaration's lines when the name merges, and the first declaration's alone
             when it does not
             @endrst
             *
             * @return The parsed :cpp:class:`IfTemplate`\\s, keyed by `section`_ name
             */
            const tsl::ordered_map<std::string, std::unique_ptr<IfTemplate<std::string, std::string>>>& readIfTemplates();

            /**
             * @brief
             @rst
             Whether #classify has been called at least once :raw-html:`<br />` :raw-html:`<br />`

             Lets a caller (eg. :cpp:func:`IniFile::parse`) classify on first use without redundantly
             re-classifying afterwards
             @endrst
             */
            bool isClassified() const;

            /**
             * @brief
             @rst
             The types of mod the .ini file was classified (or forced) as, as of the last call to
             #classify, keyed by their :cpp:enum:`ModTypeId` -- empty if #classify hasn't been
             called, or found nothing :raw-html:`<br />` :raw-html:`<br />`

             This can hold more than one :cpp:class:`ModType` (see #modTypes)

             .. note::
                There is deliberately no singular ``getAvailableType`` alongside this: picking
                "the first" mod type out of this map would only ever be a guess. A :cpp:class:`BaseIniParser`/:cpp:class:`BaseIniFixer` does take a
                single :cpp:class:`ModType` -- but it is handed the one it is being built for, by
                :cpp:func:`fix`/:cpp:func:`parse` looping over this map, rather than asking the
                ``.ini`` file to choose
             @endrst
             */
            const tsl::ordered_map<int, ModType>& getModTypes() const;

            /**
             * @brief
             @rst
             Another ``.ini`` file of the same mod, read the way this one is, and classified :raw-html:`<br />`
             :raw-html:`<br />`

             The new file takes this one's #getModTypes as its mod types to choose from, and its #downloadMode,
             #fromVersion and #toVersion. A mod's files are one mod: a file beside the one being fixed that binds
             textures on the same draws, or a recolour in its own ``.ini``, is read as the same character's
             @endrst
             *
             * @param file The path to the other ``.ini`` file
             * @param forcedFromModTypeIds The ids of the mod types the new file is forced to be classified as, or
             *      ``std::nullopt`` to classify it among this file's mod types. **Default**: ``std::nullopt``
             *
             * @return The new file
             */
            std::unique_ptr<IniFile> sibling(const std::string& file,
                                             std::optional<std::unordered_set<int>> forcedFromModTypeIds = std::nullopt) const;

            /**
             * @brief
             @rst
             Another ``.ini`` file of the same mod, read the way this one is, and classified, from its text in
             'other' rather than from the disk -- see the other overload :raw-html:`<br />` :raw-html:`<br />`

             For a file of #sharedState: the disk may hold that file with a fix written into it by now
             @endrst
             *
             * @param other The other ``.ini`` file, read
             * @param forcedFromModTypeIds The ids of the mod types the new file is forced to be classified as, or
             *      ``std::nullopt`` to classify it among this file's mod types. **Default**: ``std::nullopt``
             *
             * @return The new file
             */
            std::unique_ptr<IniFile> sibling(const IniFile& other,
                                             std::optional<std::unordered_set<int>> forcedFromModTypeIds = std::nullopt) const;

            /**
             * @brief
             @rst
             The files of #sharedState linked to this one by what their text names -- see
             :cpp:func:`IniSharedState::linked` -- each as it reads with no fix in it. Empty with no #sharedState
             or no path
             @endrst
             */
            std::vector<IniFile*> linkedInis() const;

            /**
             * @brief
             @rst
             The state this file keeps for some of its variables, as another file reading them needs it -- see
             #varState
             @endrst
             */
            struct VarState {
                VarState() = default;
                VarState(const VarState&) = delete;
                VarState& operator=(const VarState&) = delete;
                VarState(VarState&&) = default;
                VarState& operator=(VarState&&) = default;

                /**
                 * @brief
                 @rst
                 Copies of the `sections`_ that hold the state, in the file's order and under their own names, each
                 cut to the lines that make it: a ``[Constants]`` keeps its declarations of #vars; every other
                 `section`_ keeps the lines assigning one of #vars, plus what decides when it runs -- in a ``[Key...]``
                 every line that assigns no other variable (``key``, ``type``, ``back``, ``condition``, ...), elsewhere
                 its ``hash``, ``match_...`` and ``condition`` lines. An ``if`` block left empty goes
                 @endrst
                 */
                std::vector<std::unique_ptr<IfTemplate<std::string, std::string>>> sections;

                /**
                 * @brief
                 @rst
                 The variables asked for, and every variable a line assigning one of them reads -- in its value or in
                 an ``if`` it sits under -- to the closure. Lowercased, as :cpp:func:`IniNamingTools::varsIn` gives them
                 @endrst
                 */
                std::set<std::string> vars;

                /**
                 * @brief
                 @rst
                 The #vars no ``[Constants]`` of the file declares -- 3DMigoto starts such a variable at 0
                 @endrst
                 */
                std::set<std::string> undeclared;
            };

            /**
             * @brief
             @rst
             The state this file keeps for 'vars': where they are declared and every `section`_ that assigns them --
             ``[Present]``, a key, a trigger on a hash -- with the variables those lines read in turn. A file with no
             ``namespace =`` names its variables after its path, so another file reads them only through a copy of
             this state, renamed (:cpp:class:`GraphVarRename`).

             Never a `section`_ that draws (one with ``match_first_index``) nor a ``[Resource...]``. Only the
             `sections`_ that keep a line are copied
             @endrst
             *
             * @param vars The variables, as :cpp:func:`IniNamingTools::varsIn` gives them
             *
             * @return The state
             */
            VarState varState(const std::set<std::string>& vars);

            /**
             * @brief
             @rst
             The values this file's variables can take, as one condition in #getZ3Ctx -- what tells a check that an
             ``if`` chain covering every value a key cycles through leaves no state for an ``else``. Built from the
             file's own lines on the first ask; #clear and #clearParse drop it :raw-html:`<br />` :raw-html:`<br />`

             Every value written to a variable of this file counts, whatever ``if`` it sits under (a superset of the
             values it takes, which is still sound):

             * a ``[Constants]`` declaration, ``global [persist] $x = v`` (a declaration with no value, and a variable
               no ``[Constants]`` declares, start at ``0``, 3DMigoto's default);
             * a ``[Key...]`` cycle, ``$x = a, b, c``;
             * any other assignment of a literal integer.

             An empty entry writes nothing: a cycle's blank step (``$x = 0, 1,``) leaves the variable as it is, and a line
             with no value (``$x`` alone, or ``$x =``) is one 3DMigoto ignores.

             Each variable is :cpp:func:`Z3Predicate::valuesOf` its values (runs of three or more as a range, the rest as
             equalities), for every spelling the file writes it in (`Z3`_ names are case-sensitive, 3DMigoto's are
             not), and the result is the AND over them. A variable gets NO constraint when any line assigns it
             something other than a literal integer (``$x = $x + 1``, ``$x = $y``, ``1.5``); a variable of another
             namespace (``$\\ns\\x``) is never one of this file's. Not a background assumption of #getZ3Ctx: a
             check that wants it ANDs it in
             @endrst
             *
             * @return The condition, or ``std::nullopt`` when no variable is constrained
             */
            const std::optional<Z3Predicate>& variableBounds();

            /**
             * @brief
             @rst
             The parse data of the parser this file built for 'modType' (filed under its :cpp:member:`ModType::modTypeId`),
             or ``nullptr`` when it built none -- what a step of a fixer's list reads the mod's values from, through
             :cpp:func:`IniParseData::variables`. Nothing is built here
             @endrst
             *
             * @param modType The mod type
             *
             * @return The parse data
             */
            IniParseData* parseDataOf(const ModType& modType);

            /**
             * @brief
             @rst
             The namespace this file declares -- a ``namespace = X`` line before its first `section`_, as
             3DMigoto reads it -- or ``std::nullopt``
             @endrst
             */
            std::optional<std::string> getNamespace();

            /**
             * @brief
             @rst
             The ``.ini`` files directly in 'folder' that the game loads: not one a modder turned off
             (:cpp:func:`IniNamingTools::isDisabled`), and not a copy a fix generated
             (:cpp:func:`IniNamingTools::isRemapCopyFile`)
             @endrst
             *
             * @param folder The folder
             * @param exclude A file to leave out, eg. the ``.ini`` file being read. **Default**: none
             *
             * @return Their full paths, sorted
             */
            static std::vector<std::string> loadedInis(const std::filesystem::path& folder,
                                                       const std::filesystem::path& exclude = {});

            /**
             * @brief
             @rst
             The result of the last #parse, or ``std::nullopt`` if this ``.ini`` file has never been
             parsed :raw-html:`<br />` :raw-html:`<br />`

             The empty-``optional`` state is meaningful: it is what tells #fix that it still has to
             run the parsers itself. A *present* but empty map means parsing already happened and
             simply produced nothing
             @endrst
             */
            const std::optional<ParseData>& getParseData() const;

            /**
             * @brief
             @rst
             The result of the last #parse -- the mutable overload, so a caller can hand the graphs
             to something that edits them in place
             @endrst
             */
            std::optional<ParseData>& getParseData();

            /**
             * @brief
             @rst
             Clears the text read in from the ``.ini`` file, and everything parsed from it: the
             :cpp:class:`IfTemplate`\s, the parsers and fixers built over them, and #getParseData
             :raw-html:`<br />` :raw-html:`<br />`

             The next #getIfTemplates, #parse or #fix reads the file again. A removal calls this after it
             writes the file back, so a fix in the same run works from the file without the fix it removed
             :raw-html:`<br />` :raw-html:`<br />`

             .. note::
                If #getFile is ``std::nullopt``, the default run of this (with 'eraseSourceTxt'
                ``false``) does **nothing**, because the constructor's ``txt`` is then this object's
                only source of data. Pass ``true`` to wipe that too
             @endrst
             *
             * @param eraseSourceTxt Whether to also erase the text of a file-less .ini file. **Default**: ``false``
             */
            void clearRead(bool eraseSourceTxt = false);

            /**
             * @brief
             @rst
             Clears all the saved data for the ``.ini`` file -- the read text and what was parsed from it (via
             #clearRead), the
             classification results (#isMod / #isFixed / #modTypes / #isClassified), the parsed
             :cpp:class:`IfTemplate`\s, the shared :cpp:class:`Z3Context`, and #getParseData
             :raw-html:`<br />` :raw-html:`<br />`

             .. note::
                The :cpp:class:`Z3Context` is **replaced with a fresh one** rather than cleared in
                place. The :cpp:class:`IfTemplate`\s are
                dropped first, since they hold predicates belonging to the old context
             @endrst
             *
             * @param eraseSourceTxt Whether to also erase the text of a file-less .ini file -- forwarded to #clearRead. **Default**: ``false``
             */
            void clear(bool eraseSourceTxt = false);

        private:
            /**
             * @brief Drops what was parsed from the read text: the built fixers and parsers, #getParseData and the
             * :cpp:class:`IfTemplate`\s -- in that order, since each borrows from the next
             */
            void clearParse();

        public:

            /**
             * @brief
             @rst
             Parses the ``.ini`` file once per classified :cpp:class:`ModType`, using a parser built
             from each one's own :cpp:member:`ModType::iniParseBuilder` :raw-html:`<br />`
             :raw-html:`<br />`

             In order:

             #. #classify the file, if it hasn't been classified yet
             #. Bail out if the file was classified as no known mod type at all
             #. Refresh the :cpp:class:`IfTemplate`\\s (see the 'flushIfTemplates' argument)
             #. For each entry of #getModTypes, build its parser from
                :cpp:member:`ModType::iniParseBuilder` -- passing that mod type's
                :cpp:member:`ModType::name` and this file's own #fromVersion, so a version-dependent
                builder picks the parser appropriate to this file -- then
                :cpp:func:`BaseIniParser::clear` and :cpp:func:`BaseIniParser::parse` it. A mod type
                with no builder at all is skipped

             :raw-html:`<br />`

             .. note::
                An :cpp:class:`IniFile` can be classified as several
                :cpp:class:`ModType`\\s at once (see #modTypes), so this parses once per mod type and
                keys the results by :cpp:enum:`ModTypeId`

             .. note::
                Step 4's built parsers are cached per mod type for the lifetime of this file (until
                #clear) -- a later #fix reuses
                the same parser rather than building a second one. Each is built already bound to
                this file, so nothing is rebound and two
                :cpp:class:`IniFile`\\s of the same mod type do not interfere. See
                :cpp:member:`ModType::iniParseBuilder`
             @endrst
             *
             * @param flushIfTemplates Whether to re-parse the :cpp:class:`IfTemplate`\\s instead of using the cached values. **Default**: ``true``
             *
             * @return
             @rst
             The parsed :cpp:class:`IniGraphGroup`\\s, keyed by the :cpp:enum:`ModTypeId` of the
             :cpp:class:`ModType` whose parser produced them -- empty if this bailed out at step 2,
             and missing an entry for any mod type skipped at step 4. Move-only, since
             :cpp:class:`IniGraphGroup` is
             @endrst
             */
            ParseData& parse(bool flushIfTemplates = true);

            /**
             * @brief
             @rst
             Fixes the ``.ini`` file once per classified :cpp:class:`ModType`, using a fixer built
             from each one's own :cpp:member:`ModType::iniFixBuilder`, and merges every result
             together :raw-html:`<br />` :raw-html:`<br />`

             For each entry of #getModTypes:

             #. Take that mod type's slice of #getParseData. **If there is none yet, parse it now**
                via a parser built from that mod type's own
                :cpp:member:`ModType::iniParseBuilder`, and cache the result into #getParseData --
                so a later call reuses it rather than re-parsing
             #. Build that mod type's fixer from :cpp:member:`ModType::iniFixBuilder` -- passing its
                :cpp:member:`ModType::name` and this file's own #fromVersion, so a version-dependent
                builder picks the fixer appropriate to this file -- bound to the parser from step 1.
                Skip the mod type if it has no fix builder, or if that parser could not be built
             #. Call :cpp:func:`BaseIniFixer::fix` with that parse data
             #. Merge the returned file-path/content pairs into the combined result

             :raw-html:`<br />`

             .. note::
                Merging is a plain overwrite: if two mod types both produce content for the *same*
                file path, the one visited later wins. #getModTypes is unordered, so don't rely on
                which that is -- in practice different mod types write different files

             .. note::
                Like #parse's parsers, step 2's built fixers are cached per mod type until #clear
                -- a second #fix reuses the same
                fixer rather than building another. Each is built already bound to this file's own
                parser, so nothing is rebound and two :cpp:class:`IniFile`\\s of the same mod type
                do not interfere

             .. note::
                This classifies the file first if needed, so it can be called without a preceding
                #parse
             @endrst
             *
             * @param keepBackup Whether to keep backups for the .ini file. **Default**: ``true``
             * @param fixOnly Whether to only fix the .ini file without undoing any fixes. **Default**: ``false``
             * @param hideOrig Whether to hide the mod for the original character. **Default**: ``false``
             *
             * @return
             @rst
             The new content of the fixed ``.ini`` file(s), keyed by the file path each one should be
             written to -- empty if nothing was classified, or if no classified mod type could build
             a fixer
             @endrst
             */
            std::unordered_map<std::string, std::string> fix(bool keepBackup = true, bool fixOnly = false, bool hideOrig = false);

            /**
             * @brief
             @rst
             Removes the fix from the ``.ini`` file, once per classified :cpp:class:`ModType`, using
             a remover obtained from each one's own :cpp:member:`ModType::iniRemoveBuilder`
             :raw-html:`<br />` :raw-html:`<br />`

             For each entry of #getModTypes: skip the mod type if it has no
             :cpp:member:`ModType::iniRemoveBuilder`, otherwise call
             :cpp:func:`IniRemoveBuilder::build` with this file -- which hands back a remover already
             bound to it -- and call :cpp:func:`BaseIniRemover::remove` on the result
             :raw-html:`<br />` :raw-html:`<br />`

             .. note::
                Unlike #parse and #fix, this returns a **single string** rather than a map keyed by
                :cpp:enum:`ModTypeId`. Each remover strips its own mod type's fix out of the *same*
                one ``.ini`` file and returns that file's whole new content, so the removers chain:
                the meaningful answer is the content left after the last one ran, not a set of
                independent per-mod-type results

             .. note::
                Exactly one of those passes -- whichever runs **last** -- is given
                :cpp:member:`IniRemovalContext::ignoreModType`, so it takes every `section`_ the fix
                boilerplate surrounds and every ``Remap``-named leftover outside it, whether or not
                it can be attributed to a mod type. Every earlier pass asks the strict question and
                takes only what is provably its own. Without that final sweep, a leftover carrying no
                usable ``hash`` would survive every pass -- see that member's own note. #getModTypes
                is unordered, so *which* mod type draws the sweep is arbitrary; that only ever
                matters if a caller is inspecting the removers rather than the file

             .. note::
                Unlike #parse and #fix, the remover is **not** cached on this file -- this asks
                :cpp:func:`IniRemoveBuilder::build` for a fresh one on every call. Nothing here
                needs it to survive the call (unlike a parser, whose parse data #fix reads back),
                and a remover holds a non-owning :cpp:class:`IniFile` pointer, so not keeping one
                is one fewer lifetime to reason about. A caller that needs the removed resources
                afterwards passes 'removedResources' instead

             .. note::
                An **unclassified** ``.ini`` file -- one with no #getModTypes at all -- falls back to
                a single global pass. That pass is the only one, and so the
                last one, and so it sweeps

             .. note::
                *Which* global builder that fallback pass comes from depends on 'readAllIni' and
                #getIsMod. A file the classifier says belongs to a mod but could not attribute to any
                :cpp:enum:`ModTypeId` (``isMod == true``, no mod types), on a call that asked for
                'readAllIni', gets :cpp:func:`GlobalIniRemoveBuilders::globalRemoveBuilder` -- ie. a
                :cpp:class:`GlobalRemapIniRemover`, the general-use remover for exactly that state.
                Anything else falls back to :cpp:func:`GlobalIniRemoveBuilders::removeBuilder`.
                Both passes end up sweeping, so this changes *which class* does the work
                rather than the outcome -- which matters to a caller that swapped either builder for
                one of its own, and to one inspecting the remover

             .. note::
                That fallback is keyed on having no mod types, **not** on none of them offering a
                remover. A :cpp:class:`ModType` whose :cpp:member:`ModType::iniRemoveBuilder` is
                ``nullptr`` is saying it has nothing to contribute to a removal, and this takes it at
                its word: a file whose every mod type says that is left untouched rather than swept
                by the global remover

             .. note::
                Reads the file first if it hasn't been read yet
             @endrst
             *
             * @param parse Whether to also parse for the ``*.RemapBlend.buf`` files that need to be removed. **Default**: ``false``
             * @param writeBack Whether to write back the new text content of the .ini file. **Default**: ``true``
             * @param readAllIni
             @rst
             Whether the caller is removing the fix from **every** ``.ini`` file it encountered
             rather than only the ones it could recognize -- the counterpart of ``RemapService``'s
             own ``readAllInis`` / the script's ``--all`` flag :raw-html:`<br />` :raw-html:`<br />`

             The only thing it decides here is which global builder the unclassified fallback pass
             comes from (see the note on that above): an ``isMod`` file with no mod types is swept by
             a :cpp:class:`GlobalRemapIniRemover` when this is set, and by the ordinary
             :cpp:func:`GlobalIniRemoveBuilders::removeBuilder` when it is not. It does
             **not** gate whether the removal happens -- that decision belongs to the caller
             :raw-html:`<br />` :raw-html:`<br />`

             **Default**: ``false``
             @endrst
             * @param keepBackups Whether to keep the ``RemapBKUP`` backup of the .ini file once its
             *      fix is removed -- see :cpp:member:`IniRemovalContext::keepBackups`. **Default**: ``true``
             * @param removedResources If not ``nullptr``, receives the resources the removers removed,
             *      keyed the same way as :cpp:func:`RemapIniRemover::getRemovedResources`. **Default**: ``nullptr``
             *
             * @return The new content of the .ini file
             */
            std::string removeFix(bool parse = false, bool writeBack = true, bool readAllIni = false,
                                  bool keepBackups = true,
                                  std::unordered_map<std::string, std::vector<std::unique_ptr<IniResource>>>* removedResources = nullptr);

            /**
             * @brief
             @rst
             Every resource model built for this ``.ini`` file, **owned** here :raw-html:`<br />` :raw-html:`<br />`

             Filled by a resource edit through :cpp:func:`IniResEditContext::storeResource`; see
             :cpp:class:`IniFileResEditContext`, which is what puts them here. Nothing in this class
             reads them back -- they are for the caller

             :raw-html:`<br />`

             .. danger::
                #clear empties this, and a :cpp:class:`ResEdit` identifies models it has already
                built by raw pointer. Clearing a ``.ini`` file mid-edit therefore dangles every one
                of them
             @endrst
             */
            const std::vector<std::unique_ptr<IniResource>>& getResources() const;

            /**
             * @copydoc getResources() const
             */
            std::vector<std::unique_ptr<IniResource>>& getResources();

            /**
             * @brief
             @rst
             Every **grouped** resource model this ``.ini`` file has built
             :raw-html:`<br />` :raw-html:`<br />`

             Its own list rather than part of #getResources, because
             :cpp:class:`IniGroupedResource` is deliberately not an :cpp:class:`IniResource`
             -- it is a separate root that merely *holds* them, so it cannot go in a
             ``vector`` of them
             :raw-html:`<br />` :raw-html:`<br />`

             Filled by :cpp:class:`ResGroupCollect` through its ``GroupedResBuilder::store``,
             and consumed by :cpp:func:`RemapService::fixResources`
             :raw-html:`<br />` :raw-html:`<br />`
             ``shared_ptr``, unlike #getResources' ``unique_ptr``, and that is not a style
             choice. A group's ``fixFunc`` is handed **the group itself**, and every group that
             exists is built from `Python`_ with a `Python`_ ``fixFunc`` -- so moving ownership
             out of `Python`_ leaves a disowned wrapper that raises on the first attribute the
             callback touches. Sharing it keeps both alive
             :raw-html:`<br />` :raw-html:`<br />`
             #clearModels empties this the same way it empties the other two
             @endrst
             */
            const std::vector<std::shared_ptr<IniGroupedResource>>& getGroupedResources() const;

            /**
             * @copydoc getGroupedResources() const
             */
            std::vector<std::shared_ptr<IniGroupedResource>>& getGroupedResources();

            /**
             * @brief
             @rst
             Empties every resource model this ``.ini`` file has built -- #getResources,
             #getGroupedResources and
             #getFileDownloads -- without touching the text read in from disk :raw-html:`<br />`
             :raw-html:`<br />`

             #clear itself ends with this. To drop the read text instead, see #clearRead

             .. danger::
                Same hazard as #clear: a :cpp:class:`ResEdit` identifies models it has already built
                by raw pointer, so calling this mid-edit dangles every one of them
             @endrst
             */
            void clearModels();

            /**
             * @brief
             @rst
             Every folder this ``.ini`` file references, as absolute paths, in the order first seen
             :raw-html:`<br />` :raw-html:`<br />`

             The parent folder of each resource's ``srcPath`` -- across both #getResources and
             #getFileDownloads -- deduplicated, plus the parent folder of the ``fixedPath`` of every
             one of those that is an :cpp:class:`IniFixResource` :raw-html:`<br />`
             :raw-html:`<br />`

             .. note::
                That second half is there because the fix **writes** files to a ``fixedPath``, so :cpp:func:`RemapService::fix`'s folder
                walk has to be able to reach that folder even when no source path points into it
             @endrst
             *
             * @return The absolute path to every referenced folder
             */
            std::vector<std::string> getReferencedFolders() const;

            /**
             * @brief
             @rst
             The one `Z3`_ context this ``.ini`` file owns :raw-html:`<br />` :raw-html:`<br />`

             Never ``nullptr``, and the address is stable for this object's lifetime: #clear
             *replaces the value* rather than reseating anything, so a context holding this pointer
             stays valid across one (though every predicate built against the old contents does not)
             @endrst
             */
            Z3Context* getZ3Ctx();

            /**
             * @brief
             @rst
             The folder the ``.ini`` file lives in, or an empty string when it has no path
             :raw-html:`<br />` :raw-html:`<br />`

             Derived from #getFile rather than stored
             @endrst
             */
            std::string getFolder() const;

            /**
             * @brief
             @rst
             Whether the ``.ini`` file belongs to a mod, as of the last #classify (``ini.isModIni``)
             @endrst
             */
            bool getIsMod() const;

            /**
             * @brief
             @rst
             Whether the ``.ini`` file has already been fixed (``ini._isFixed``)
             :raw-html:`<br />` :raw-html:`<br />`

             #classify owns this, and a fixer is not supposed to set it --
             :cpp:func:`IniFixContext::setIsFixed` is a no-op in both of its implementations for
             that reason. #setIsFixed exists only for a caller that drives several fixers by hand
             (eg. :cpp:class:`MultiModFixer`)
             @endrst
             */
            bool getIsFixed() const;

            /**
             * @copydoc getIsFixed() const
             *
             * @param newIsFixed Whether the .ini file has been fixed
             */
            void setIsFixed(bool newIsFixed);

        protected:

            /**
             * @brief Whether the .ini file belongs to a mod, as of the last call to #classify
             */
            bool isMod = false;

            /**
             * @brief Whether the .ini file has already been fixed, as of the last call to #classify
             */
            bool isFixed = false;

            /**
             * @brief
             @rst
             The types of mod the .ini file was classified (or forced) as, as of the last call to
             #classify, keyed by their :cpp:enum:`ModTypeId` :raw-html:`<br />` :raw-html:`<br />`

             This can hold more than one entry

             .. note::
                A ``tsl::ordered_map``, so iteration is **insertion order** -- which is what decides
                which mod type takes the ``.ini`` file's backup and which one hides the original
                (see #fix), rather than leaving it arbitrary
             @endrst
             */
            tsl::ordered_map<int, ModType> modTypes;

        private:
            std::vector<std::unique_ptr<IniResource>> resources_;
            std::vector<std::unique_ptr<IniResource>> fileDownloads_;
            std::vector<std::shared_ptr<IniGroupedResource>> groupedResources_;

            bool isClassified_ = false;

            /**
             * @brief
             @rst
             The line ending this file was read with, restored when it is written back
             :raw-html:`<br />` :raw-html:`<br />`

             #readFromDisk normalizes every ``\r\n``/``\r`` down to ``\n``, matching the
             universal-newline translation `Python`_'s text-mode ``open(path, "r")`` does
             :raw-html:`<br />` :raw-html:`<br />`

             The ending the file actually had is restored when it is written back, rather than
             writing the normalized text verbatim (which would reflow every line of a ``CRLF``
             file) or translating to ``os.linesep``. This is portable, and it leaves an ``LF`` file
             alone on Windows and a ``CRLF`` file alone on Linux, where translating on write would corrupt one of them. Defaults to
             ``"\n"`` for an ``.ini`` file built from raw text rather than read from disk
             @endrst
             */
            std::string lineEnding_ = "\n";

            // There is deliberately no parser_/fixer_ member: both are *built* per file, per mod
            // type, from the ModType's own builders, and this file owns the ones it built -- see
            // builtParsers_/builtFixers_. Removers are not cached at all -- removeFix() builds one
            // per call and lets it go (see removeFix's doc comment).
            std::optional<ParseData> parseData_;

            // The parser built for each classified ModType, keyed the same way modTypes/parseData_
            // are -- the analogue of the pure-Python original's own 'self._iniParser', widened to
            // one entry per mod type because a C++ IniFile can be classified as several at once.
            // Populated lazily by getParser(), and dropped by clear().
            //
            // Owned by this file rather than by the ModType, because a ModType is copied by value
            // into modTypes and describes a *kind* of mod: the built parser is bound to this one
            // file, so its lifetime belongs here. The built fixer holds a non-owning pointer into
            // it (BaseIniFixer::getParser), so this must outlive builtFixers_ -- which it does:
            // both are members of this class, both are only emptied by clear(), and clear() drops
            // the fixers first.
            std::unordered_map<int, std::shared_ptr<BaseIniParser<>>> builtParsers_;

            // The fixer built for each classified ModType, keyed identically -- the analogue of the
            // original's 'self._iniFixer'. Populated lazily by getFixer(), dropped by clear().
            // NOTE: a LIST per mod type rather than one fixer, because a source mod can fix to
            // several targets. Each entry is (toModName, fixer). An empty vector is a cached
            // "this mod type contributes nothing", not "not computed yet".
            std::unordered_map<int, std::vector<std::pair<std::string, std::shared_ptr<BaseIniFixer<>>>>> builtFixers_;

            // Returns the parser for one ModType, building it from that mod type's
            // ModType::iniParseBuilder (passing this file's own 'version') on first use and caching
            // it into builtParsers_ under 'modTypeId' afterwards. nullptr if that mod type has no
            // builder at all -- the equivalent of the original's '_getParser' returning None.
            //
            // 'modTypeId' is the key 'modType' is filed under in modTypes, which is not necessarily
            // ModType::modTypeId -- see the note in the implementation.
            BaseIniParser<>* getParser(int modTypeId, ModType& modType);

            // The fixer counterpart of getParser: builds from ModType::iniFixBuilder, binding the
            // result to that mod type's own built parser. nullptr if the mod type has no fix
            // builder, or if its parser could not be built -- the latter mirroring the original's
            // '_getFixer', which refuses to build while 'self._iniParser' is still None.
            // Returns ONE FIXER PER TARGET MOD, narrowed by filteredToModTypeIds when set.
            // Empty if the mod type has no fix builder, if its parser could not be built, or if the
            // filter excluded every target.
            const std::vector<std::pair<std::string, std::shared_ptr<BaseIniFixer<>>>>& getFixers(int modTypeId, ModType& modType);

            // Runs one ModType's parser against this file, returning what it produced -- or an
            // empty vector if that mod type has no parser. Shared by parse() and fix(), since fix()
            // parses on demand for any mod type with no cached parse data.
            std::vector<IniGraphGroup<>> parseModType(int modTypeId, ModType& modType);

            std::optional<std::string> file_;
            std::string fileTxt_;
            std::vector<std::string> fileLines_;
            bool fileLinesRead_ = false;

            std::optional<std::unordered_set<int>> gameTypeIds_;
            std::optional<std::unordered_set<int>> filteredFromModTypeIds_;
            std::optional<std::unordered_set<int>> forcedFromModTypeIds_;
            std::unordered_map<int, ModType> overrideModTypes_;

            BaseIniClassifier* iniClassifier_;

            bool ifTemplatesRead_ = false;
            tsl::ordered_map<std::string, std::unique_ptr<IfTemplate<std::string, std::string>>> sectionIfTemplates_;

            // Shared by every IfTemplate #readIfTemplates produces -- see #getIfTemplates' own doc
            // comment for why this needs to be shared rather than one-fresh-context-per-section.
            Z3Context z3Ctx_;

            // #variableBounds, built on the first ask (the outer optional: whether it was built)
            std::optional<std::optional<Z3Predicate>> variableBounds_;

            // Reads the raw bytes at 'path' as text, normalizing "\r\n"/"\r" line endings down to
            // "\n" (matching Python text-mode's universal newline translation), and stores the
            // result into fileTxt_/fileLines_/fileLinesRead_.
            void readFromDisk(const std::string& path);

            // Resolves 'modTypeId' to an actual ModType -- overrideModTypes_ takes precedence,
            // falling back to the global registry (ModTypeIdTools::getModType) otherwise.
            // std::nullopt if 'modTypeId' isn't in overrideModTypes_ and isn't registered globally
            // either.
            std::optional<ModType> getModType(int modTypeId) const;

            // Whether 'line' looks like an if/elif/else/endif conditional line -- after skipping
            // leading whitespace, starts with one of those 4 keywords (case-sensitive, matching the
            // pure-Python original's own uncompiled-with-IGNORECASE '_ifStructurePattern').
            static bool isConditionalLine(const std::string& line);

            // Strips every occurrence of the ";RemapFixHideOrig -->" marker (IniKeywords::
            // HideOriginalComment) from 'line' in place -- matches the pure-Python original's own
            // 'ignoreHideOriginal = True' behavior (always passed by readIfTemplates).
            //
            // This is no longer the no-op an earlier version of this comment described: now that
            // RemapIniFixContext::hideOriginalSections exists, a .ini file fixed with
            // 'hideOrig' really does carry the marker, and re-reading one has to see past it.
            // IniClassifier::classify strips it the same way, for the same reason.
            static void stripHideOriginalComment(std::string& line);
    };
}

#endif
