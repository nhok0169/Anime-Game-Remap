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

#ifndef AGRemapCore_GIMIComponentParser_H
#define AGRemapCore_GIMIComponentParser_H

#include <string>
#include <vector>

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniParseData/GIMIClassicParser.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseBuilder.h"

namespace AGRemapCore {
    /**
     * @brief
     @rst
     The PARSER of a GI skin made of SEVERAL components (YelanTranquil, BennettAdventure, ...), as ONE list of the
     library's edits over the skin's data table -- the counterpart of :cpp:class:`GIMIClassicParser` for the skin, which
     :cpp:func:`makeGIMIMergeFixer` remaps back onto its one-mesh character :raw-html:`<br />` :raw-html:`<br />`

     A row is the :cpp:struct:`Table` and nothing else:

     .. code-block:: cpp

        GIMIComponentParser::Table skin{};
        skin.modTypeId = ModTypeId::YelanTranquil;
        skin.downloadCharFolder = "YelanTranquil";
        skin.downloadVersionFolder = "5_7";
        skin.downloadPrefix = "YelanTranquil";
        skin.components = {body, bang, eye};
        return GIMIComponentParser::parser(skin);

     The parser first sorts the ``.ini``'s `sections`_ into the skin's objects -- ``(component, kind)`` for a buffer
     (``("Body", "blend")``) and ``(component, slot)`` for a drawn slot (``("Body", "A")``), one classifier per
     component because each component's hashes are filed under that COMPONENT's mod type name -- and then runs its
     list, each step named (:cpp:member:`BaseIniGraphGroupEdit::name`) and each rule a step of its own:

     ================== ================================================================================================
     step               what it does
     ================== ================================================================================================
     readRecolours      the ``this =`` overrides of the skin's textures, on every slot that draws them -- its own or, for a
                        slot with none, its donor's (``RecoloursVar``, #OwnOverridesVar)
     readAdoptions      the slots a linked ``.ini`` draws that this file, which binds the buffers, adopts (``AdoptedVar``)
     adopt              each adopted slot's `sections`_ copied into its graph
     everyFile          every game file of the table (#FilesVar)
     notRecoloured      less a texture a recolour replaces
     byName             (only with :cpp:member:`Table::downloadsByName`) each slot's textures moved onto the registers the
                        resource NAMES its own `section`_ binds say they belong to
     noRecolours        no recolours, for a recolour whose mesh a linked ``.ini`` draws
     remappable         whether the file has anything of the skin to remap (#RemappableVar,
                        :cpp:func:`IniParseData::hasRemappableContent`)
     noFiles            none, for a file with nothing to remap
     notUndrawn         less a slot the mod leaves undrawn (:cpp:func:`IniParseData::isUndrawn`)
     invent             a `section`_ for each object the mod has none for, referencing its files
     fill               each game file referenced where the mod leaves it out (:cpp:class:`RegFillMissing`)
     downloads          what the fix declares and fetches (``DownloadsVar``)
     bindRecolours      each recolour at the top of its slot's entry `section`_, above the downloads
     declareRefs        the linked ``.ini``'s resources this file binds, for the fix to declare (``RefsVar``)
     skipGameDraw       a component ``ib`` `section`_ that skips the game's draw, for a file with none
     raiseVertexLimit   a component vertex-limit `section`_, for a file with none
     ================== ================================================================================================

     ``invent``, ``fill`` and ``downloads`` run only when downloads are on. A step that DECIDES is a
     :cpp:class:`GraphVarApply`, reading and filing the parse data's variables (:cpp:func:`IniParseData::variables`); a
     step that EDITS builds the library's edits from those variables when it runs. The variables named ``...Var`` of
     :cpp:class:`GIMISteps` are what the fixer reads. To change a rule, hand :cpp:func:`parser` a rewrite of the list
     @endrst
     */
    class GIMIComponentParser {
        public:
            using Step = GIMIClassicParser::Step;
            using Steps = GIMIClassicParser::Steps;
            using KVPs = GIMIClassicParser::KVPs;
            using Rewrite = GIMIClassicParser::Rewrite;

            /**
             * @brief
             @rst
             One of the skin's game files a mod may leave out -- the classic record, with
             :cpp:member:`GIMIClassicParser::File::component` naming the object's component
             @endrst
             */
            using File = GIMIClassicParser::File;

            using Files = GIMIClassicParser::Files;

            /**
             * @brief One draw slot of one component
             */
            struct Slot {
                /**
                 * @brief The slot's name, eg. ``A``
                 */
                std::string name;

                /**
                 * @brief
                 @rst
                 The slot's ``match_first_index``, as a LITERAL :raw-html:`<br />` :raw-html:`<br />`

                 Deliberately not an :cpp:class:`Indices` row, for the reason ``IndexData.cpp``'s own
                 note records: :cpp:func:`ModMappedAssets::getKey` buckets every row holding a value by
                 version and searches only the newest bucket at or below the version asked, so a slot
                 filed as ``"0"`` at 5.7 would make the 5.7 bucket THE bucket for ``"0"`` and every
                 classic character's head -- index 0, filed at 4.0 -- would reverse-resolve to a slot
                 named ``A`` and fall out of its own parser. So the classifier here resolves a slot from
                 this literal, per component, rather than through the table
                 @endrst
                 */
                std::string index;

                std::string diffuseReg = "ps-t0";
                std::string lightMapReg = "ps-t1";

                /**
                 * @brief Empty when the slot's shader reads no normal map
                 */
                std::string normalMapReg;

                /**
                 * @brief ``true`` when this slot has no textures of its own and reads another's
                 */
                bool noTextures = false;

                /**
                 * @brief
                 @rst
                 The ``<Component>;<Slot>`` whose textures the GAME draws this slot with, for a slot
                 that binds none of its own -- empty for a slot that always has them
                 :raw-html:`<br />` :raw-html:`<br />`

                 A GIMI ``TextureOverride`` binds registers for the draw call its hash matches and no
                 other, so a slot whose own `section`_ declares no ``ps-t`` renders with whatever the
                 GAME had bound, however thoroughly the mod repainted the donor's atlas. Naming the
                 donor here is what lets those textures be DOWNLOADED rather than read out of the mod
                 :raw-html:`<br />` :raw-html:`<br />`

                 Reading the mod's own donor slot instead would put a repainted atlas under the game's
                 texture coordinates, so the slot samples other islands of it entirely
                 @endrst
                 */
                std::string textureDonor;

                /**
                 * @brief
                 @rst
                 Whether the donor's NORMAL MAP is downloaded too, at :cpp:member:`normalMapReg`
                 :raw-html:`<br />` :raw-html:`<br />`

                 Needed when the TARGET reads normal maps: CitlaliWhisperofStars -> Citlali keeps every
                 slot's normal map (``GIMIMergeFixerConfig::TargetLayout::NormalMap``), and without this a
                 borrowing slot fetches only the donor's diffuse and light map, so its draw reads whatever
                 normal map the game had bound. Off by default: a plain target drops the normal
                 map, and fetching one only to drop it is a download and a resource section for nothing
                 @endrst
                 */
                bool donorNormalMap = false;
            };

            /**
             * @brief One component of the skin -- its own buffers, its own hashes, its own draw slots
             */
            struct Component {
                /**
                 * @brief The component's name, eg. ``Body``
                 */
                std::string name;

                /**
                 * @brief
                 @rst
                 The mod type NAME its hashes are filed under in ``HashData``, eg. ``YelanTranquilBody``
                 :raw-html:`<br />` :raw-html:`<br />`

                 Not the same as the skin's own name: each component of a multi-component skin is a
                 :cpp:enum:`ModTypeId` of its own so the forward direction can target it, and its hashes
                 live under that name. This is why one classifier per component is needed rather than one
                 for the parser: a single hash filter can only name one of them
                 @endrst
                 */
                std::string modTypeName;

                /**
                 * @brief The component's draw slots, in draw order
                 */
                std::vector<Slot> slots;

                /**
                 * @brief This component's ``Texcoord.buf`` stride -- 20 with a second UV set, 12 without
                 */
                int texcoordStride = 20;

                /**
                 * @brief
                 @rst
                 The GAME model's vertex count for this component, for the downloaded blend's ``draw``
                 line. ``0`` leaves the line out :raw-html:`<br />` :raw-html:`<br />`

                 In the table rather than :cpp:class:`VertexCounts` because that table holds no
                 per-component counts: all of its rows carry an empty component column
                 @endrst
                 */
                long long vertexCount = 0;
            };

            /**
             * @brief
             @rst
             A skin's data table: where its game files are published, and its components and their slots
             @endrst
             */
            struct Table {
                /**
                 * @brief The mod type a ``.ini`` of this skin classifies as, eg. ``YelanTranquil``
                 */
                ModTypeId modTypeId;

                /**
                 * @brief The folder under ``Data/Mod Downloads/GI/``
                 */
                std::string downloadCharFolder;

                /**
                 * @brief The version subfolder, eg. ``5_7``
                 */
                std::string downloadVersionFolder;

                /**
                 * @brief The download file prefix -- NOT derivable from #downloadCharFolder
                 */
                std::string downloadPrefix;

                /**
                 * @brief Every component of the skin
                 */
                std::vector<Component> components;

                int positionStride = 40;
                int blendStride = 32;

                /**
                 * @brief
                 @rst
                 Whether the list has the ``byName`` step: a slot's texture downloads follow the resource NAMES its own
                 `section`_ binds, rather than the registers :raw-html:`<br />` :raw-html:`<br />`

                 A download is decided per register: a slot whose section leaves its diffuse register
                 unbound gets the game's diffuse there. A mod written in the GAME's register order binds
                 its textures elsewhere -- eg. a LumineHeaven mod whose Eye binds only ``ps-t1 = ...Diffuse``,
                 where the skin's own 6.x eye shader reads the diffuse -- so without this the slot gets the
                 game's diffuse at ``ps-t0`` AND keeps the mod's at ``ps-t1``, two textures both named a
                 diffuse, which the merge's :cpp:member:`GIMIMergeFixerConfig::texRegsByName` rightly refuses
                 to believe; read by position, the game's eye diffuse draws and the mod's becomes the light
                 map (dark eyes). :raw-html:`<br />` :raw-html:`<br />`

                 With this on, for every slot with textures of its own whose section binds at least one of the
                 slot's texture registers, and whose names are believed (every texture bound at those registers
                 names exactly one role, no two alike -- the merge's own rule): a role the mod binds under some
                 register gets no download, and a role it lacks whose register holds another role's texture
                 has its download moved onto a slot register the section leaves free, where the merge's
                 by-name reading then finds it. A slot that binds nothing, or binds in the slot's own order,
                 is untouched. Read off the section itself, not through ``run =``. **Default**: ``false``
                 @endrst
                 */
                bool downloadsByName = false;
            };

            /**
             * @brief
             @rst
             The game files of 'table', per component: for each slot its textures (its donor's, for a slot with none
             of its own) and its index buffer, then the component's blend, position and texcoord buffers -- in the order
             the fix declares them. No face diffuse: a 6.x skin's mods bind it at either register, and a download on one
             would overwrite the face a mod binds at the other
             @endrst
             */
            static Files files(const Table& table);

            /**
             * @brief The parse-data variable the ``everyFile`` .. ``notUndrawn`` steps file the files this parse references in
             */
            static inline const std::string FilesVar = "files";

            /**
             * @brief
             @rst
             The parse-data variable (a ``bool``) the ``remappable`` step files whether the ``.ini`` has anything of the
             skin to remap -- also set on the parse data, :cpp:func:`IniParseData::hasRemappableContent`
             @endrst
             */
            static inline const std::string RemappableVar = "remappable";

            /**
             * @brief The parse-data variable (a ``bool``) ``readRecolours`` files whether the file overrides any of the skin's textures itself
             */
            static inline const std::string OwnOverridesVar = "ownOverrides";

            GIMIComponentParser() = delete;

            /**
             * @brief
             @rst
             A parser factory for the skin of 'table': its list, or the list 'rewrite' makes of it
             @endrst
             */
            static IniParseBuilder::Factory parser(Table table, Rewrite rewrite = nullptr);

        private:
            class Parser;
    };
}

#endif
