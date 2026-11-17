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

#ifndef AGRemapCore_GIMISteps_H
#define AGRemapCore_GIMISteps_H

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/TemplateFixer.h"
#include "AGRemapCore/model/files/BufFile.h"
#include "AGRemapCore/model/strategies/iniFixers/IniFileFixContext.h"
#include "AGRemapCore/model/strategies/texEditors/TexCreator.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"


namespace AGRemapCore {
    class IniParseData;

    /**
     * @brief
     @rst
     The steps of a GIMI character's fix, one function per step: each builds ONE step of a fixer's list out of the
     library's own edits -- a :cpp:class:`GraphGroupEdit`, a :cpp:class:`GraphGroupRemap`, or an
     :cpp:class:`IterGraphGroupEdit` making one :cpp:class:`ResRegCollect` per group -- named after the step
     :raw-html:`<br />` :raw-html:`<br />`

     A character's fix is the list of these it returns from :cpp:func:`GIMISteps::fixer`, eg. Ayaka onto
     AyakaSpringbloom:

     .. code-block:: cpp

        using S = GIMISteps;
        const S::Splits objs = S::oneToOne({"head", "body", "dress"});

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::blendRemap(run),
                S::texEdit(run, objs, {"head", "ps-t0", "TransparentDiffuse", &makeHeadTransparent}),
                S::firstIndex(run, objs),
                S::removeRegs(run, {{"head", {"ps-t2"}}, {"body", {"ps-t3"}}}),
                ...
            };
        }, {"face"});

     The steps edit the target's objects. Which source object each one comes from is the row's
     :cpp:type:`GIMISteps::Splits`, handed to every step that needs it, and :cpp:func:`split` is the step that moves
     the graphs there. Every edit a step builds is owned by the fixer it runs in (:cpp:func:`GIMIFixer::keepAlive`)
     @endrst
     */
    class GIMISteps {
        public:
            using Step = BaseIniGraphGroupEdit<std::string, std::string>;
            using Steps = std::vector<Step*>;

            /**
             * @brief
             @rst
             Which of the target's objects each of the source's drawn objects becomes, in order:
             ``{{"head", {"head"}}, {"body", {"body", "dress"}}}``. An object claimed by several sources is written once
             per claim, each further claim in a copy of the ``.ini`` file (see :cpp:class:`GraphGroupRemap`)
             @endrst
             */
            using Splits = std::vector<std::pair<std::string, std::vector<std::string>>>;

            /**
             * @brief A check on a register's value: does an edit apply to this occurrence of the register?
             */
            using RegValCheck = std::function<bool(const std::string& val)>;

            /**
             * @brief
             @rst
             A register, optionally only where its value passes a check (eg. ``{"ps-t2", RegValChecks::isLightMap}``).
             A plain ``"ps-t2"`` is every occurrence
             @endrst
             */
            struct RegRef {
                RegRef(const char* reg): reg(reg) {}
                RegRef(std::string reg): reg(std::move(reg)) {}
                RegRef(std::string reg, RegValCheck check): reg(std::move(reg)), check(std::move(check)) {}

                std::string reg;
                RegValCheck check;
            };

            /**
             * @brief
             @rst
             One register renamed to one or more registers (``{"ps-t0", {"ps-t0", "ps-t1"}}``). With checks on the
             targets, 'keepIfNoneMatch' keeps an occurrence no target takes on its own register, rather than dropping it
             @endrst
             */
            struct RegRemapRule {
                RegRemapRule(std::string from, std::vector<RegRef> to, bool keepIfNoneMatch = false):
                    from(std::move(from)), to(std::move(to)), keepIfNoneMatch(keepIfNoneMatch) {}

                std::string from;
                std::vector<RegRef> to;
                bool keepIfNoneMatch = false;
            };

            using ObjRegs = std::vector<std::pair<std::string, std::vector<RegRef>>>;
            using ObjRemaps = std::vector<std::pair<std::string, std::vector<RegRemapRule>>>;
            using ObjPaths = std::vector<std::pair<std::string, std::vector<std::string>>>;
            using ObjVals = std::vector<std::pair<std::string, std::vector<std::pair<std::string, std::string>>>>;

            /**
             * @brief The texture one object binds at one register, edited (see :cpp:func:`texEdit`)
             */
            struct TexEdit {
                std::string obj;               //!< the target object whose register is read
                std::string reg;               //!< the register, where it sits BEFORE any register edit of the list
                std::string name;              //!< what the edit is called: the edited copy's file name carries it
                TexEditor::Filter filter;      //!< the edit
                bool compress = true;          //!< whether the copy is saved block-compressed
                std::string srcObj = "";       //!< only where 'obj' came from this source object. "" is everywhere
                std::string toReg = "";        //!< the register the copy is bound at, when not 'reg'
                RegValCheck check = nullptr;   //!< only a value passing it is edited
            };

            /**
             * @brief A texture made from nothing and bound at one object's register (see :cpp:func:`texAdd`)
             */
            struct TexAdd {
                std::string obj;
                std::string reg;
                std::string name;
                TexCreator creator;
            };

            /**
             * @brief
             @rst
             One of the game's own files a mod may leave out, which the parser references where it does (``RemapDL``) and
             :cpp:func:`declareDownloads` declares and fetches
             @endrst
             */
            struct Download {
                std::pair<std::string, std::string> obj;          //!< the mod object referencing it, eg. ``("", "head")``
                std::string reg;                                  //!< the register it is bound at
                std::string name;                                 //!< its name, eg. ``"HeadDiffuse"``: its graph is ``(IniGraphModObjKeywords::Download, name)``
                std::string resource;                             //!< the ``[Resource...RemapDL]`` `section`_ naming it
                std::vector<std::pair<std::string, std::string>> keys;  //!< that `section`_'s `KVPs`_ besides ``filename``
                std::string file;                                 //!< its file, relative to the ``.ini``
                std::string url;                                  //!< where it is downloaded from
            };

            /**
             * @brief
             @rst
             The parse-data variable (:cpp:func:`IniParseData::variables`) a parser files the downloads it references
             in, in the order their resources are declared: a ``std::vector`` of :cpp:struct:`Download`
             @endrst
             */
            static inline const std::string DownloadsVar = "downloads";

            /**
             * @brief
             @rst
             A `section`_ naming one of the mod's own files that no `section`_ of the ``.ini`` declares -- a texture a
             sibling ``.ini`` names, which the parser binds -- and :cpp:func:`declareDownloads` declares after the
             downloads. Its name carries ``RemapRef``, so an undo keeps the file
             @endrst
             */
            struct Ref {
                std::string name;                                       //!< the `section`_'s name: its graph is ``(IniGraphModObjKeywords::Download, name)``
                std::vector<std::pair<std::string, std::string>> keys;  //!< its `KVPs`_, ``filename`` included
            };

            /**
             * @brief
             @rst
             The parse-data variable a parser files the :cpp:struct:`Ref`\ s it binds in, in the order they are declared:
             a ``std::vector`` of :cpp:struct:`Ref`
             @endrst
             */
            static inline const std::string RefsVar = "refs";

            /**
             * @brief
             @rst
             The parse-data variable a parser files the copies of a sibling ``.ini``'s toggles in -- a ``[Constants]``
             declaring each copied variable and a copy of each key `section`_ that sets one -- for
             :cpp:func:`carryToggles` to declare in every ``.ini`` the fix writes: a ``std::vector`` of
             :cpp:struct:`Ref`, in the order they are declared
             @endrst
             */
            static inline const std::string CarriedVar = "carried";

            /**
             * @brief
             @rst
             A recolour the parser binds: a ``this =`` override of one of the character's textures, bound on the
             object that draws it, at the register its download would be bound at
             @endrst
             */
            struct Recolour {
                std::pair<std::string, std::string> obj;    //!< the mod object drawing the texture, eg. ``("", "head")``
                std::string reg;                            //!< the register it is bound at
                std::string resource;                       //!< the resource bound there
                std::string condition;                      //!< the override's own ``if`` blocks, as one condition; empty: always
            };

            /**
             * @brief
             @rst
             The parse-data variable a parser files the :cpp:struct:`Recolour`\ s it binds in, in the order they are
             bound: a ``std::vector`` of :cpp:struct:`Recolour`
             @endrst
             */
            static inline const std::string RecoloursVar = "recolours";

            /**
             * @brief
             @rst
             An object a mod draws from a sibling ``.ini`` of its folder, which the file binding the character's
             buffers adopts: the sibling's `section`_ for it, and every `section`_ that reaches through ``run =``,
             copied into the object's graph after the ``.ini`` is classified
             @endrst
             */
            struct Adoption {
                std::string obj;        //!< the object, eg. ``"dress"``
                std::string root;       //!< the sibling's `section`_ for it
                std::string sibling;    //!< the sibling ``.ini``'s path
            };

            /**
             * @brief
             @rst
             The parse-data variable a parser files the :cpp:struct:`Adoption`\ s of the ``.ini`` in: a
             ``std::vector`` of :cpp:struct:`Adoption`
             @endrst
             */
            static inline const std::string AdoptedVar = "adopted";

            /**
             * @brief
             @rst
             The parse-data variable a parser files the objects of the ``.ini`` a sibling adopts in -- the objects it
             leaves out of its own classification, so they are drawn once: a ``std::vector`` of object names
             @endrst
             */
            static inline const std::string GivenAwayVar = "givenAway";

            /**
             * @brief
             @rst
             The `KVPs`_ of the resource `section`_ named 'resource' that the parser referenced for the fix to declare --
             a :cpp:struct:`Download` (``filename`` first) or a :cpp:struct:`Ref` -- or ``std::nullopt`` when it
             referenced none of that name. For a reading that runs before :cpp:func:`declareDownloads` declares them
             @endrst
             */
            static std::optional<std::vector<std::pair<std::string, std::string>>> parsedResource(
                const IniParseData& data, const std::string& resource);

            /**
             * @brief
             @rst
             What the steps of one fix are built for: the fixer they run in, the ``.ini`` file and source mod type it
             fixes (:cpp:class:`IniFileFixContext`), and the mod it fixes to
             @endrst
             */
            struct Run {
                Run(TemplateFixer& fixer, IniFileFixContext ctx, std::string toModName):
                    fixer(fixer), ctx(std::move(ctx)), toModName(std::move(toModName)) {}

                // one per fixer, which owns it: its context holds the fixer's graph groups
                Run(const Run&) = delete;
                Run& operator=(const Run&) = delete;

                TemplateFixer& fixer;
                IniFileFixContext ctx;
                std::string toModName;

                /**
                 * @brief The name of the mod type being fixed (the source), or ``""`` when it is not known
                 */
                std::string fromModName() const;

                /**
                 * @brief The game version the fix is made for: the ``.ini`` file's ``toVersion``
                 */
                std::optional<Version> toVersion() const;

                /**
                 * @brief The game version the mod was made for: the ``.ini`` file's ``fromVersion``
                 */
                std::optional<Version> fromVersion() const;

                /**
                 * @brief The mod type being fixed (the source), or ``nullptr`` when it is not known
                 */
                const ModType* modType() const;

                /**
                 * @brief Keeps 'object' alive as long as the fixer -- eg. a part filter the list's edits borrow
                 */
                void keepAlive(std::shared_ptr<void> object);
            };

            GIMISteps() = delete;

            /**
             * @brief
             @rst
             A fixer factory whose fixer runs the list 'steps' builds for it, and nothing else. Its fixer also writes
             the sibling recolour state the parser carried (``CarriedVar``, its :cpp:func:`carryToggles` step) into every file it
             writes
             @endrst
             * @param steps Builds the list for one run
             * @param hiddenObjs
             @rst
             The objects whose original `sections`_ the fix comments out, because its own copy replaces them (eg.
             ``"face"``) -- :cpp:member:`GIMIFixer::hiddenModObjs`. **Default**: none
             @endrst
             * @param copyPreamble What a generated copy of the ``.ini`` opens with (:cpp:member:`GIMIFixer::copyPreamble`). **Default**: ``""``
             */
            static IniFixBuilder::Factory fixer(std::function<Steps(Run& run)> steps, std::vector<std::string> hiddenObjs = {},
                                                std::string copyPreamble = "");

            /**
             * @brief The splits of a fix whose drawn objects each stay themselves: ``{{obj, {obj}}, ...}``
             */
            static Splits oneToOne(const std::vector<std::string>& drawnObjs);

            /**
             * @brief The target's objects 'splits' lands on, in order of their first claim
             */
            static std::vector<std::string> targetsOf(const Splits& splits);

            /**
             * @brief
             @rst
             ``split``: each source object's graph moved to its targets (a :cpp:class:`GraphGroupRemap`, renaming each
             section as it copies it). When a target is claimed more than once, the ``ib`` / ``blend`` / ``position`` /
             ``texcoord`` / ``other`` / ``face`` graphs go into every group too
             @endrst
             */
            static Step* split(Run& run, const Splits& splits);

            /**
             * @brief
             @rst
             ``blendRemap``: the mod's blend buffer (``vb1`` of the `section`_ carrying a ``blend_vb`` hash), remapped
             onto the target's vertex groups by a :cpp:class:`VGRemapBlendReplace` -- in each group
             @endrst
             */
            static Step* blendRemap(Run& run);

            /**
             * @brief
             @rst
             ``declareDownloads``: each game file the parser referenced (:cpp:member:`DownloadsVar`) declared as its
             ``[Resource...RemapDL]`` `section`_ and fetched -- a :cpp:class:`ResRegCollect` and a
             :cpp:class:`FileDownloadCreate` per file -- then each of the mod's files it bound that the ``.ini`` does not
             declare (:cpp:member:`RefsVar`), a :cpp:class:`GraphCreate` of its `section`_. Each `section`_ is filed under
             ``(IniGraphModObjKeywords::Download, <its name>)`` in group 0, so every ``.ini`` the fix writes that references
             it declares it too. First in the list, before anything renames or splits the objects
             @endrst
             */
            static Step* declareDownloads(Run& run);

            /**
             * @brief
             @rst
             ``carryToggles``: the copies of a sibling ``.ini``'s toggles the parser filed (:cpp:member:`CarriedVar`),
             each a :cpp:class:`GraphCreate` of its `section`_ in every group, so every ``.ini`` the fix writes declares
             them. Last in the list, once every group exists
             @endrst
             */
            static Step* carryToggles(Run& run);

            /**
             * @brief ``positionEdit``: the mod's position buffer (``vb0`` of ``position``), edited by 'filter' -- in each group
             */
            static Step* positionEdit(Run& run, BufFile::Filter filter);

            /**
             * @brief
             @rst
             ``texEdit``: the texture of 'edit' (a :cpp:class:`TexReplace`) -- in each group where its object came from
             its source object
             @endrst
             */
            static Step* texEdit(Run& run, const Splits& splits, TexEdit edit);

            /**
             * @brief
             @rst
             ``firstIndex``: each target object's ``match_first_index``, the target's, looked up forward in the source's
             index table at :cpp:func:`Run::toVersion`. Only the `KVPs`_ of the window of the source object it came from
             are edited (:cpp:class:`GIMIObjPartFilter`)
             @endrst
             */
            static Step* firstIndex(Run& run, const Splits& splits);

            /**
             * @brief ``removeRegs``: every line of each register named for each target object goes (a :cpp:class:`RegRemove`)
             */
            static Step* removeRegs(Run& run, const ObjRegs& objRegs);

            /**
             * @brief ``srcRemoveRegs``: as :cpp:func:`removeRegs`, keyed by the SOURCE object a target came from
             */
            static Step* srcRemoveRegs(Run& run, const Splits& splits, const ObjRegs& srcObjRegs);

            /**
             * @brief
             @rst
             ``removeFixCalls``: the mod's own ``run =`` calls each target object makes go, so the fix can issue them
             again (:cpp:func:`fixCalls`): of ``ORFix`` and ``NNFix`` when 'libraries', of each of 'paths', and of any
             path under one of 'folders'
             @endrst
             */
            static Step* removeFixCalls(Run& run, const Splits& splits, bool libraries = true,
                                        std::vector<std::string> paths = {}, std::vector<std::string> folders = {});

            /**
             * @brief
             @rst
             ``remapRegs``: each target object's registers renamed together in one pass (a :cpp:class:`RegRemap`)
             @endrst
             */
            static Step* remapRegs(Run& run, const ObjRemaps& objRemaps);

            /**
             * @brief ``srcRemapRegs``: as :cpp:func:`remapRegs`, keyed by the SOURCE object a target came from
             */
            static Step* srcRemapRegs(Run& run, const Splits& splits, const ObjRemaps& srcObjRemaps);

            /**
             * @brief
             @rst
             ``rename``: every copied `section`_ takes its remap name -- each of 'drawnObjs', ``other`` and ``face`` by
             :cpp:func:`IniNamingTools::getRemapFixName`, ``ib`` / ``blend`` / ``position`` / ``texcoord`` by their own
             naming convention. A fix with a :cpp:func:`split` names no drawn object: the split renamed them
             @endrst
             */
            static Step* rename(Run& run, const std::vector<std::string>& drawnObjs);

            /**
             * @brief
             @rst
             ``moveDrawIndexed``: the shared ``drawindexed`` goes from the ``ib`` `sections`_ and a ``drawindexed = auto``
             is filled into each target object's (a :cpp:class:`RegFillMissing`; a part with ``handling = skip`` is left
             alone)
             @endrst
             */
            static Step* moveDrawIndexed(Run& run, const Splits& splits);

            /**
             * @brief
             @rst
             ``fixCalls``: each target object's fix library calls -- ``NNFix`` unless 'objPaths' names others for it.
             ``ORFix`` / ``NNFix`` are called once on each path before its draw (a :cpp:class:`RegDelimitedAdd`,
             :cpp:enumerator:`RegDelimitedAddMode::PerPath`); a `TexFx`_ call where the mod binds ``ps-t69`` / ``ps-t70``
             (a :cpp:class:`RegSurroundedAdd`)
             @endrst
             */
            static Step* fixCalls(Run& run, const Splits& splits, const ObjPaths& objPaths = {});

            /**
             * @brief
             @rst
             ``remapHashes``: every ``hash`` the target's (a :cpp:class:`RegAssetRemap` over the source's hash table) --
             in each target object and in ``ib`` / ``blend`` / ``position`` / ``texcoord`` / ``other`` a hash with no
             target becomes :cpp:member:`IniKeywords::HashNotFound`; the face keeps a hash with no target
             @endrst
             */
            static Step* remapHashes(Run& run, const Splits& splits);

            /**
             * @brief
             @rst
             ``newVals``: registers forced onto each target object's parts (eg. ``{{"dress", {{"ib", "null"}}}}``): an
             existing value is replaced, a part without the register gets none (a :cpp:class:`RegNewVals`)
             @endrst
             */
            static Step* newVals(Run& run, const ObjVals& objVals);

            /**
             * @brief ``faceSwap``: the face's diffuse and light map registers swapped (GI 6.x reads them the other way round)
             */
            static Step* faceSwap(Run& run, const std::string& diffuseReg = "ps-t0", const std::string& lightMapReg = "ps-t1");

            /**
             * @brief ``texAdd``: the texture of 'add' (a :cpp:class:`TexCreate`) -- in each group
             */
            static Step* texAdd(Run& run, TexAdd add);

        private:
            template <typename T>
            static T* keep(Run& run, std::unique_ptr<T> object);
    };
}

#endif
