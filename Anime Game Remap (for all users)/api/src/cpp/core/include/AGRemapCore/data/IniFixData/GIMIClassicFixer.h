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

#ifndef AGRemapCore_GIMIClassicFixer_H
#define AGRemapCore_GIMIClassicFixer_H

#include <array>
#include <functional>
#include <unordered_map>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/TemplateFixer.h"
#include "AGRemapCore/model/files/BufFile.h"
#include "AGRemapCore/model/iniresources/VGSplitGroupResource.h"
#include "AGRemapCore/model/strategies/texEditors/TexCreator.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/MaterialBandRemapFilter.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     The FIXER of a classic-shape GI character (one mesh, its drawn objects told apart by ``ib`` +
     ``match_first_index``), as ONE list of the library's edits over the fix's data table
     :raw-html:`<br />` :raw-html:`<br />`

     Every classic fix runs the same list; only its :cpp:struct:`Table` differs -- which target objects the source's
     drawn objects become, which registers go or move, which textures are edited or made. A row is the table:

     .. code-block:: cpp

        GIMIClassicFixer::Table t{};
        t.splits = GIMIClassicFixer::oneToOne({"head", "body", "dress"});
        t.texEdits = {{"head", "ps-t0", "TransparentDiffuse", &makeHeadTransparent}};
        t.removeRegs = {{"head", {"ps-t2"}}, {"body", {"ps-t3"}}};
        return GIMIClassicFixer::fixer(t);

     The list, each step named (:cpp:member:`BaseIniGraphGroupEdit::name`) and each a library edit:

     ================= =================================================================================================
     step              what it does
     ================= =================================================================================================
     declareDownloads  each game file in the parser's :cpp:member:`GIMIClassicParser::FilesVar`, declared and fetched
                       (:cpp:class:`ResRegCollect` + :cpp:class:`FileDownloadCreate`), then each resource in its
                       :cpp:member:`GIMIClassicParser::AdoptedRefsVar` (:cpp:class:`GraphCreate`)
     split             each source object's graph moved to its targets (:cpp:class:`GraphGroupRemap`) -- when some source
                       object becomes another or several targets; otherwise it moves nothing
     blendRemap        the blend buffer onto the target's vertex groups (:cpp:class:`VGRemapBlendReplace`)
     positionEdit      the position buffer through #Table::positionEdit (:cpp:class:`PositionEditReplace`)
     texEdit           one step per #Table::texEdits entry (:cpp:class:`TexReplace`)
     firstIndex        each target object's ``match_first_index``, the target's (:cpp:class:`RegNewVals`)
     removeRegs        #Table::removeRegs (:cpp:class:`RegRemove`)
     srcRemoveRegs     #Table::srcRemoveRegs, keyed by the source object a target came from
     removeFixCalls    the mod's own ``ORFix`` / ``NNFix`` calls and #Table::removeFixCallPaths (:cpp:class:`RegRemove`)
     remapRegs         #Table::remapRegs (:cpp:class:`RegRemap`)
     srcRemapRegs      #Table::srcRemapRegs, keyed by the source object a target came from
     rename            every copied `section`_ its remap name (:cpp:class:`GraphRename`): the drawn objects when nothing was
                       split (a split renames them as it moves them), the shared objects, the face and each texture override
     moveDrawIndexed   the shared ``drawindexed`` off the ``ib`` `sections`_, ``drawindexed = auto`` on each drawn object
     fixCalls          each drawn object's fix library calls (#Table::fixCalls; ``NNFix`` for an object it does not name)
     remapHashes       every ``hash`` the target's (:cpp:class:`RegAssetRemap`)
     newVals           #Table::newVals (:cpp:class:`RegNewVals`)
     faceSwap          the face's ``ps-t0`` and ``ps-t1`` swapped: GI 6.x reads its diffuse at ``ps-t1``
     texAdd            one step per #Table::texAdds entry (:cpp:class:`TexCreate`)
     ================= =================================================================================================

     A fix that leaves a step out -- a 4.0 fix has no ``removeFixCalls``, ``moveDrawIndexed`` or ``faceSwap`` -- is the
     table handed through :cpp:func:`TemplateFixer::withList` with :cpp:func:`without`, which is also how any other change
     to the list is made. ``Tools/Misc/Prototypes/amberList.py`` is this list in `Python`_
     @endrst
     */
    class GIMIClassicFixer {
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
             * @brief The texture one object binds at one register, edited (a ``texEdit`` step)
             */
            struct TexEdit {
                std::string obj;               //!< the target object whose register is read -- or a texture override's object (``tex_<obj>_<role>``, ``face``) at ``this``
                std::string reg;               //!< the register, where it sits BEFORE any register edit of the list
                std::string name;              //!< what the edit is called: the edited copy's file name carries it
                TexEditor::Filter filter;      //!< the edit
                bool compress = true;          //!< whether the copy is saved block-compressed
                std::string srcObj = "";       //!< only where 'obj' came from this source object. "" is everywhere
                std::string toReg = "";        //!< the register the copy is bound at, when not 'reg'
                RegValCheck check = nullptr;   //!< only a value passing it is edited
            };

            /**
             * @brief A texture made from nothing and bound at one object's register (a ``texAdd`` step)
             */
            /**
             * @brief One slot of a component of a skin, and the target object it is drawn through
             */
            struct Slot {
                std::string name;          //!< the slot, eg. ``"A"``
                std::string target;        //!< the target's object, eg. ``"body"`` -- a second slot onto one object is drawn from a copy of the ``.ini``
                std::string splitFrom;     //!< ``splits``: the slot of its component it is split off (a copy of its sections, taking the triangles whose texel of #splitRole is in #splitRanges -- :cpp:class:`IbSplitGroupResource`); empty, an ordinary slot
                std::string splitRole = "lightmap"; //!< ``splits``: the role of the texture tested, ``"diffuse"`` or ``"lightmap"``
                std::vector<std::pair<std::uint8_t, std::uint8_t>> splitRanges; //!< ``splits``: the alpha ranges, inclusive, that take a triangle
            };

            /**
             * @brief Where a component of a skin is moved to the target's height, as its position is merged (see :cpp:member:`Component::offset`)
             */
            struct Offset {
                std::array<float, 3> offset{};    //!< how far, ``(x, y, z)``
                std::array<float, 2> fade{};      //!< whole at or below the first height, nothing at or above the second; ``(0, 0)``, no fade (:cpp:func:`VGComponentSplit::offsetPositionLine`)
                bool onlyWithGameFace = false;    //!< only where the mod draws the game's face: a mod hiding it brings its own, and its eyes sit where that face has them
            };

            /**
             * @brief One component of a skin of several components (see :cpp:member:`Table::components`)
             */
            struct Component {
                std::string name;          //!< the component, eg. ``"Body"``
                std::string modTypeName;   //!< the mod type name its hashes and vertex groups are filed under, eg. ``"YelanTranquilBody"``
                long long vertexCount = 0; //!< the game model's vertex count, for a component the mod does not carry
                std::vector<Slot> slots;   //!< its slots
                std::optional<Offset> offset; //!< where it is moved to the target's height, as its position is merged; none, not moved
                int texcoordStride = 12;   //!< ``splits``: the byte size of one vertex of its own Texcoord, for a split slot's UVs (a colour, the UVs, a second UV set past 12)
                std::vector<VGPushAway> pushAway; //!< ``bufferMerge``: pushes of its vertices by their weight share on the pushes' groups (:cpp:member:`VGMergeComponentFiles::pushAway`)
                std::unordered_map<long long, std::vector<std::pair<long long, double>>> splitGroups; //!< ``bufferMerge``: its groups whose weight is shared between several target bones (:cpp:member:`VGMergeComponentSpec::splitGroups`)
            };

            struct TexAdd {
                std::string obj;
                std::string reg;
                std::string name;
                TexCreator creator;
            };

            /**
             * @brief
             @rst
             A classic fix's data table: where the source's drawn objects go, and the registers and textures that
             change on the way. Each field is what one step of the list reads; an empty field makes its step change
             nothing
             @endrst
             */
            struct Table {
                Splits splits;                                  //!< the source's drawn objects onto the target's (:cpp:func:`oneToOne` when each stays itself)
                std::vector<std::string> hiddenObjs = {"face"}; //!< the objects whose own `sections`_ the fix comments out, its copy replacing them (:cpp:member:`GIMIFixer::hiddenModObjs`)
                std::string copyPreamble;                       //!< what a generated copy of the ``.ini`` opens with (:cpp:member:`GIMIFixer::copyPreamble`)
                BufFile::Filter positionEdit;                   //!< ``positionEdit``: each line of the position buffer edited, or empty for none
                std::vector<TexEdit> texEdits;                  //!< ``texEdit``: the textures edited, in order
                ObjRegs removeRegs;                             //!< ``removeRegs``: the registers each TARGET object loses
                ObjRegs srcRemoveRegs;                          //!< ``srcRemoveRegs``: the registers each target loses, by the SOURCE object it came from
                std::vector<std::string> removeFixCallPaths;    //!< ``removeFixCalls``: the ``run =`` paths removed besides ``ORFix`` / ``NNFix``
                ObjRemaps remapRegs;                            //!< ``remapRegs``: each TARGET object's registers renamed
                ObjRemaps srcRemapRegs;                         //!< ``srcRemapRegs``: each target's registers renamed, by the SOURCE object it came from
                ObjPaths fixCalls;                              //!< ``fixCalls``: a drawn object's library calls; one it does not name calls ``NNFix``, an empty list none
                ObjVals newVals;                                //!< ``newVals``: registers forced onto each target object's parts
                std::vector<TexAdd> texAdds;                    //!< ``texAdd``: the textures made, in order

                /**
                 * @brief
                 @rst
                 A SKIN OF SEVERAL COMPONENTS onto the target's one mesh, in merge order (the first takes vertex offset
                 0) -- in place of #splits. Its list is ``Tools/Misc/Prototypes/yelanList.py``'s fixer step for step: the
                 decisions off the mod's lines beside the parser's (:cpp:class:`GIMIClassicParser`'s ``targetNormalMap``,
                 ``normalLayout``, ``byName``, ``fetched`` ...), the game files it fetched declared, every slot onto the
                 target's layout, the light map bands (#bands), the components' buffers MERGED into one set
                 (``bufferMerge``: :cpp:class:`ResGroupCollect` + :cpp:class:`VGMergeGroupResource`), the hashes and
                 indices, each slot onto its target object by :cpp:class:`GraphGroupRemap` (a second slot on one object in
                 a copy of the ``.ini``), the draws and the fix library. Empty for a classic character
                 @endrst
                 */
                std::vector<Component> components;
                std::vector<MaterialBandRemapFilter::Band> bands; //!< ``lightMaps``: the skin's light map bands onto the target's; empty for none
                std::map<std::string, std::vector<TexEditor::Filter>> diffuseEdits; //!< ``diffuseEdits``: a skin's diffuse edited, per TARGET object it is drawn through, by these filters in order; empty for none
                std::string faceReg = "ps-t1";                  //!< where the target reads the face diffuse
                int positionStride = 40;                        //!< the byte size of one position vertex
                int blendStride = 32;                           //!< the byte size of one blend vertex
                int texcoordStride = 0;                         //!< ``bufferMerge``: the TARGET's texcoord stride, the merged texcoord's; 0, the widest component's
                long long texcoordPadFrom = -1;                 //!< ``bufferMerge``: where a widened texcoord line's padding is copied from (a byte offset into it); -1, zeros
                std::vector<std::string> sideMeshes;            //!< a skin's side meshes (unskinned draws of no mod object), by hash type: a mod's section on one is carried onto the target's (the parser's table names them too)
                std::vector<std::string> texFxGuards;           //!< the target's objects no slot lands on, guarded where the mod calls TexFx: its outline draw would serve the pending request by drawing its whole ib
                std::vector<std::pair<std::string, std::string>> notOutlined; //!< ``outlineGates``: the slots, as (component, slot), drawn only outside the target's outline pass (``if vs != `` :cpp:member:`IniKeywords::ORFixOutlineFilter`) -- a skin slot its own outline shaders draw, which the target's would draw wrong
            };

            GIMIClassicFixer() = delete;

            /**
             * @brief The fixer factory of 'table': a :cpp:class:`TemplateFixer` running the list above over it
             */
            static IniFixBuilder::Factory fixer(Table table);

            /**
             * @brief
             @rst
             A list rewrite for :cpp:func:`TemplateFixer::withList`: the list without the steps named 'names'
             @endrst
             */
            static std::function<Steps(TemplateFixer& fixer, Steps steps)> without(std::vector<std::string> names);

            /**
             * @brief The splits of a fix whose drawn objects each stay themselves: ``{{obj, {obj}}, ...}``
             */
            static Splits oneToOne(const std::vector<std::string>& drawnObjs);

            /**
             * @brief The target's objects 'splits' lands on, in order of their first claim
             */
            static std::vector<std::string> targetsOf(const Splits& splits);
    };
}

#endif
