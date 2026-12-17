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
#include "AGRemapCore/data/IniFixData/GIMISteps.h"
#include "AGRemapCore/data/IniFixData/GIMIFixer.h"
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
     faceRows          what the mod writes for its face, each line with the ``if`` it sits under (:cpp:class:`GraphCollect`)
     faceMoves         whether the face's diffuse sits where GI 6.x reads its light map (:cpp:func:`GIMIFixer::faceMoves`)
     split             each source object's graph moved to its targets (:cpp:class:`GraphGroupRemap`) -- when some source
                       object becomes another or several targets; otherwise it moves nothing
     blendRemap        the blend buffer onto the target's vertex groups (:cpp:class:`VGRemapBlendReplace`)
     positionEdit      the position buffer through #Table::positionEdit (:cpp:class:`PositionEditReplace`)
     texEdit           one step per #Table::texEdits entry (:cpp:class:`TexReplace`)
     firstIndex        each target object's ``match_first_index``, the target's (:cpp:class:`RegNewVals`)
     removeRegs        #Table::removeRegs (:cpp:class:`RegRemove`)
     reflectionKeys    GIMI's old reflection keys (:cpp:func:`GIMIFixer::reflectionKeys`), off each drawn object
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
     faceSwap          the face's diffuse and light map registers swapped, where ``faceMoves`` says the mod's face is in
                       the older order (GI 6.x reads its diffuse at ``ps-t1``)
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
                std::pair<std::string, std::string> donor; //!< ``(component, slot)`` whose textures it draws with when it has none of its own (the parser's slot's, :cpp:member:`GIMIClassicParser::Slot::donor`): where it binds nothing but those and is drawn through its donor's target object, it keeps them unedited (``ownTextures``); empty, none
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

            /**
             * @brief
             @rst
             One component of a SKIN the classic character is split onto (see :cpp:member:`Table::splitInto`): the slot it
             draws the mod through. It draws every source object it keeps a triangle of, which the split decides off the
             mod's own files
             @endrst
             */
            struct SplitComponent {
                std::string name;              //!< the component, eg. ``"Body"``
                std::string modTypeName;       //!< the mod type name its hashes and vertex groups are filed under, eg. ``"YelanTranquilBody"``
                std::string slot;              //!< the slot it draws the mod through, eg. ``"C"``
                std::string index;             //!< the slot's ``match_first_index`` (the skin's slot indices are not in the index table: see ``IndexData``)
                bool negativeIndex = false;    //!< it draws every vertex of the mod, each bone of another component a sentinel (:cpp:member:`VGComponentSpec::negativeIndex`)
                bool normalMap = false;        //!< its slot reads ``ORFix``'s layout, a normal map at ``ps-t0``; else ``NNFix``'s
                bool face = false;             //!< it carries the face
                int texcoordStride = 0;        //!< the width, in bytes, its split texcoord is written at -- each line resized to it before :cpp:member:`Table::splitTexcoordLine`, and its section's ``stride`` saying so; ``0``, the mod's own
                std::vector<std::string> registers; //!< the texture registers its slot reads: every other ``ps-t`` binding of the slot removed, each kept one bound once (:cpp:class:`RegRestrict`); empty, every binding kept
                std::map<std::string, std::pair<std::string, std::string>> objSlots; //!< an object it draws through ANOTHER of its slots: the object, and that slot and its ``match_first_index`` -- else #slot and #index
                std::optional<Offset> offset;  //!< ``bufferSplit``: where its split position is moved to the target's height (one moved only with the game's face stays where the mod hides that face: the decision ``skipsGameFace``); empty, not moved
                std::unordered_map<long long, long long> standIns; //!< ``bufferSplit``: a source group it does not own, onto the bone of its own that stands in for it (:cpp:member:`VGComponentSpec::secondary`); a group its own row maps is left to the row
                std::size_t overlapRings = 0;  //!< ``bufferSplit``: how many rings of its neighbours' triangles it draws as well, to cover a seam that opens as the skin poses (:cpp:member:`VGComponentSpec::overlapRings`)
                std::unordered_map<long long, std::vector<std::pair<long long, double>>> splitGroups; //!< ``bufferSplit``: source groups whose weight it shares among several of its bones (:cpp:member:`VGComponentSpec::splitGroups`)
                std::vector<VGPushAway> pushAway; //!< ``bufferSplit``: its vertices pushed away from a point by their weight share on each push's groups (:cpp:member:`VGSplitGroupConfig::pushAway`)
                std::optional<std::string> vgComponent; //!< the component its vertex group rows name as their target (eg. ``""``, a skin's unnamed main mesh); empty, #name
                std::vector<std::string> mirroredObjs; //!< ``bufferSplit``: the source objects whose triangles it also draws mirrored, a back face for single-layer cloth its shader lights from inside (:cpp:member:`VGComponentSpec::mirroredIbs`)
                float mirrorOffset = 0.005f;   //!< ``bufferSplit``: how far a mirrored twin sits behind its triangle (:cpp:member:`VGSplitGroupConfig::mirrorOffset`)
                float mirrorBackedReach = 0.0f; //!< ``bufferSplit``: a triangle with a layer facing the other way within this reach behind it gets no twin (:cpp:member:`VGComponentSpec::mirrorBackedReach`); ``0``, every triangle one
                bool mirrorBackUV = false;     //!< ``bufferSplit``: its mirrored twins read the second UVs, as a two-sided source shader textures a back face (:cpp:member:`VGSplitGroupConfig::mirrorBackUV`)
                std::vector<std::string> innerOutlineObjs; //!< ``bufferSplit``: the source objects whose inner layers draw no outline in its split (:cpp:member:`VGSplitGroupConfig::innerOutline`, at :cpp:class:`InnerLayerOutline`'s defaults); empty, none
                bool dropTexFx = false;        //!< ``dropTexFx``: its slots lose the mod's `TexFx`_ calls and its ``ps-t69`` / ``ps-t70``, which its shaders do not serve
                float seeThrough = 0.0f;       //!< ``seeThrough``: the opacity a draw the mod's `TexFx`_ mask marks see-through is blended at, through a ``CustomShader`` of its own; ``0``, none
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
                std::vector<std::string> hiddenObjs = {GIMISteps::FaceObj}; //!< the objects whose own `sections`_ the fix comments out, its copy replacing them (:cpp:member:`MigotoFixer::hiddenModObjs`)
                std::string copyPreamble;                       //!< what a generated copy of the ``.ini`` opens with (:cpp:member:`MigotoFixer::copyPreamble`)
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
                 0) -- in place of #splits. Its list carries every step a skin's pair may need, each switched by the table; the skin
                 lists in ``Tools/Misc/Prototypes`` (``yelanList.py`` ...) each carry the steps their own pair needs, under
                 the same names and in this order: the
                 decisions off the mod's lines beside the parser's (:cpp:class:`GIMIClassicParser`'s ``targetNormalMap``,
                 ``normalLayout``, ``byName``, ``fetched`` ...), the game files it fetched declared, every slot onto the
                 target's layout, the light map bands (#bands), the components' buffers MERGED into one set
                 (``bufferMerge``: :cpp:class:`ResGroupCollect` + :cpp:class:`VGMergeGroupResource`), the hashes and
                 indices, each slot onto its target object by :cpp:class:`GraphGroupRemap` (a second slot on one object in
                 a copy of the ``.ini``), the draws and the fix library. Empty for a classic character
                 @endrst
                 */
                std::vector<Component> components;
                /**
                 * @brief
                 @rst
                 The skin of several components the source is SPLIT onto, one fixer for the whole skin -- in place of
                 #splits. Each of #splitObjs goes in an ``.ini`` of its own (the first the mod's file, each later one a copy),
                 moved onto the slot of every component drawing it; the mod's buffers are split per component and per state
                 of its toggles (:cpp:class:`ResGroupCollect` + :cpp:class:`VGSplitGroupResource`). The list's steps, in order:
                 the decisions (``fixRows``, ``faceMoves``, ``skipsGameFace``, ``noBuffers``, ``undrawn``, ``unkept`` and ``unkept <component>``
                 -- the objects each component keeps no triangle of, read off the split of the mod's files --, ``hidden``,
                 ``normalLayout``, ``plainLayout``, ``ownCallPlain``, ``callsLibrary``, ``byName`` -- the objects whose bindings' resource names
                 each say one distinct role --, ``seeThrough`` -- the draws a component's #SplitComponent::seeThrough blends --),
                 ``overrides`` (each recolour by texture hash's own section:
                 the parser bound it on its object), ``writeNothing``, ``declareDownloads``, ``split``,
                 ``unkept`` (each component's graphs out of the files of the objects it keeps nothing of), ``byName`` (each binding
                 a resource name places onto its register), ``texEdits`` (#bands, then #diffuseEdits), ``ownCallPlain``, ``shift``, ``normalMap``,
                 ``texFxLayout``, ``dropTexFx``, ``bufferSplit``, ``kept`` / ``draw``, ``seeThrough``, ``drawRanges``,
                 ``seeThroughShaders``, ``trim``, ``firstIndex``, ``draws``, ``reflectionKeys``, ``removeFixCalls``, ``fixCalls``,
                 ``remapHashes`` and ``renames`` (#sideMeshes among them), ``faceSwap``, ``hide`` and ``undrawnCopies``. The
                 `Python`_ lists ``Tools/Misc/Prototypes/yelanTranquilList.py``, ``bennettToAdventureList.py``,
                 ``charlotteToHurlockList.py``, ``citlaliToWhisperList.py``, ``neuvilletteToMelusentList.py``,
                 ``lumineToHeavenList.py``, ``aetherToHeavenList.py`` and ``yaoyaoToBambooList.py`` are this list
                 for eight skins. Empty for any other fix
                 @endrst
                 */
                std::vector<SplitComponent> splitInto;
                std::vector<std::string> splitObjs;             //!< ``splitInto``: the source's drawn objects, in draw order
                VGSplitGroupConfig::LineEdit splitTexcoordLine; //!< ``splitInto``: each line of a component's split texcoord edited (:cpp:func:`VGComponentSplit::fitTexcoordLine`), or empty for none
                Colour flatNormalMap = Colour(55, 55, 255, 255); //!< ``splitInto``: the flat normal map made for a component whose slot reads one
                bool splitDrawOnlyWhenUndrawn = false;          //!< ``splitInto``: a slot section gets ``drawindexed = auto`` only when the mod's own section draws on NO path (:cpp:member:`RegFillMissing::onlyWhenAbsent`) -- off, wherever some path lacks a draw, which draws every variant of an ``if`` / ``else if`` chain with no ``else`` at once, and a section drawing through a called ``CustomShader`` twice
                bool splitUnreadSaysNothing = false;            //!< ``splitInto``: a mod's binding named as a metal map or a shadow ramp says nothing of its section's layout (:cpp:func:`TexRegLayout::readRows`'s 'unreadSaysNothing') -- a source whose older exports bind them at ``ps-t2`` / ``ps-t3``; off, anything at ``ps-t2`` says the normal-map layout, whatever it is named (a mod may name its textures one role off)
                std::vector<std::string> bandObjs;              //!< ``splitInto``: the source objects whose light map takes #bands; empty, every one
                std::vector<std::string> splitHidden;           //!< ``splitInto``: the skin's components (mod type names) whose own draw is hidden whatever the mod draws -- components no vertex of the source reaches
                std::map<std::string, std::vector<std::string>> splitGuards; //!< ``splitInto``: per skin component (mod type name), its slots (``match_first_index``) nothing lands on: where the mod calls `TexFx`_, each withdraws the request the mod's draw made, which that slot's own outline draw would serve
                std::vector<MaterialBandRemapFilter::Band> bands; //!< ``lightMaps`` (with #splitInto, ``texEdits``): the skin's light map bands onto the target's; empty for none
                std::map<std::string, std::vector<TexEditor::Filter>> diffuseEdits; //!< ``diffuseEdits`` (with #splitInto, ``texEdits``): a skin's diffuse edited, per TARGET object it is drawn through (with #splitInto, per SOURCE object), by these filters in order; empty for none
                bool diffuseEditsCompressed = true;             //!< ``splitInto``: whether each diffuse #diffuseEdits writes is saved block-compressed (BC7); off, uncompressed -- an alpha a target shader reads as a code (a glow, a cut-out) is exact only uncompressed
                std::string faceReg = GIMIFixer::faceDiffuseReg();  //!< where the target reads the face diffuse
                int positionStride = 40;                        //!< the byte size of one position vertex
                int blendStride = 32;                           //!< the byte size of one blend vertex
                int texcoordStride = 0;                         //!< ``bufferMerge``: the TARGET's texcoord stride, the merged texcoord's; 0, the widest component's
                long long texcoordPadFrom = -1;                 //!< ``bufferMerge``: where a widened texcoord line's padding is copied from (a byte offset into it); -1, zeros
                std::vector<std::string> sideMeshes;            //!< a skin's side meshes (unskinned draws of no mod object), by hash type: a mod's section on one is carried onto the target's hash, under the fix's name (the parser's table names them too)
                std::vector<std::pair<std::string, std::string>> notOutlined; //!< ``outlineGate``: the slots, as (component, slot), drawn only outside the target's outline pass (``if vs != `` :cpp:member:`IniKeywords::ORFixOutlineFilter`) -- a skin slot its own outline shaders draw, which the target's would draw wrong
            };

            GIMIClassicFixer() = delete;

            /**
             * @brief The fixer factory of 'table': a :cpp:class:`TemplateFixer` running the list above over it
             */
            static IniFixBuilder::Factory fixer(Table table);

            /**
             * @brief
             @rst
             The elements of a GI texcoord buffer of 'stride' bytes a vertex, in order, as an
             :cpp:member:`IbSplitConfig::texcoordLayout`: a colour (``COLOR``, ``R8G8B8A8_UNORM``) and the UVs
             (``TEXCOORD``, ``R32G32_FLOAT``), and past 12 bytes a second UV set (``TEXCOORD1``)
             @endrst
             */
            static std::vector<std::pair<std::string, std::string>> texcoordLayout(int stride);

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
