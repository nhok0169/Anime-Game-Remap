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

#ifndef AGRemapCore_GIMIClassicParser_H
#define AGRemapCore_GIMIClassicParser_H

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/BaseIniGraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollectRow.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseBuilder.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     The PARSER of a classic-shape GI character (one mesh, its drawn objects told apart by ``ib`` +
     ``match_first_index``), as ONE list of the library's edits over the character's data table
     :raw-html:`<br />` :raw-html:`<br />`

     Every classic character parses the same way; only its :cpp:struct:`Table` differs -- where its game files are
     published, which objects it draws, its buffer strides. A row is the table and nothing else:

     .. code-block:: cpp

        GIMIClassicParser::Table amber{};
        amber.modTypeId = ModTypeId::Amber;
        amber.folder = "Amber";
        amber.version = "4_0";
        amber.prefix = "Amber";
        amber.drawnObjs = {"head", "body"};
        amber.texcoordStride = 12;
        return GIMIClassicParser::parser(amber);

     The parser first sorts the ``.ini``'s `sections`_ into the character's objects by their hashes, and then runs ONE
     list of the library's edits, each step named (:cpp:member:`BaseIniGraphGroupEdit::name`) and each rule a step of
     its own: #parser's for a classic character, #componentParser's for a skin of several components -- each lists its
     steps. The fix reads what they leave in the parse data's variables #FilesVar and #AdoptedRefsVar.
     :raw-html:`<br />` :raw-html:`<br />`

     #bindingParser is the earlier list, which binds each recolour in place of its download: kept for the characters a
     skin is made from, whose split fix (``makeGIMIComponentFixer``) reads the bound recolours and the variables of
     :cpp:class:`GIMISteps`:

     ==================== ================================================================================================
     step                 what it does
     ==================== ================================================================================================
     readRecolours        the ``this =`` overrides of the character's textures (``RecoloursVar``, #NeedsModelVar,
                          #OwnOverridesVar)
     readAdoptions        the objects a linked ``.ini`` draws that this file, which binds the buffers, adopts
                          (``AdoptedVar``)
     adopt                each adopted object's `sections`_ copied into its graph
     everyFile            every game file of the table (#FilesVar)
     notRecoloured        less a texture a plain recolour replaces
     notUndrawn           less an object the mod leaves undrawn (it skips the game's draw and has no section for it)
     notSiblingSupplied   less the model's files, when a linked ``.ini`` binds the buffers
     notUnneeded          less an object's ib no state of the mod draws without (all its files, if it never draws)
     noFiles              none, for a file with nothing of the character to remap
     noRecolours          no recolours, for the same file
     recolourOnly         whether the file is a recolour, whose downloads ARE the mesh it draws (#RecolourOnlyVar)
     invent               a `section`_ for each object the mod has none for, referencing its files (#InventedVar)
     fill                 each game file referenced where the mod leaves it out (``DownloadsVar``)
     bindPlain            each plain recolour at the top of its object's entry `section`_
     toggledBound         which toggled recolours replace a download (#ToggledBoundVar)
     bindToggled          each of those in place of the download, under its own ``if``
     declareRefs          the linked ``.ini``'s resources this file binds, for the fix to declare (``RefsVar``)
     skipGameDraw         for a recolour: the game's draw turned off (its ``ib`` skipped)
     raiseVertexLimit     for a recolour: the vertex limit raised
     ==================== ================================================================================================

     A step that DECIDES is a :cpp:class:`GraphVarApply`, reading and filing the parse data's variables
     (:cpp:func:`IniParseData::variables`); a step that EDITS builds the library's edits (:cpp:class:`RegFillMissing`,
     :cpp:class:`RegIfTemplateAdd`, :cpp:class:`RegRemove`, :cpp:class:`GraphCreate`) from those variables when it runs.
     To change a rule, hand :cpp:func:`parser` a rewrite of the list
     @endrst
     */
    class GIMIClassicParser {
        public:
            using Step = BaseIniGraphGroupEdit<std::string, std::string>;
            using Steps = std::vector<Step*>;
            using KVPs = std::vector<std::pair<std::string, std::string>>;

            /**
             * @brief
             @rst
             One of the game's own files a mod may leave out: where the parser references it, and where it is fetched
             from (``Data/Mod Downloads/GI/<folder>/<version>/<prefix><file><ext>``)
             @endrst
             */
            struct File {
                std::string obj;            //!< the mod object it is for: a drawn object, ``"face"``, ``"blend"``, ``"position"`` or ``"texcoord"``
                std::string reg;            //!< the register it is referenced at, eg. ``"ps-t0"``, ``"ib"``, ``"vb0"`` -- for a texture of a skin, given per mod by #componentParser's ``atLayout`` step
                std::string role;           //!< what it is: ``"diffuse"``, ``"lightmap"``, ``"normalmap"``, ``"ib"``, ``"blend"``, ``"position"`` or ``"texcoord"``
                std::string name;           //!< what the ``.ini`` calls it: ``Resource<Mod><name>RemapDL``
                std::string file;           //!< the middle of its file name, eg. ``"HeadDiffuse"``
                std::string ext;            //!< its extension, eg. ``".dds"``
                std::string folder;         //!< the character's folder under ``Data/Mod Downloads/GI/``
                std::string version;        //!< the version folder inside it, eg. ``"4_0"``
                std::string prefix;         //!< the prefix every file in that folder carries
                KVPs resourceKVPs;          //!< the `KVPs`_ of its resource `section`_ besides ``filename``
                KVPs refKVPs;               //!< the `KVPs`_ written after a reference to it (the blend's draw)

                /**
                 * @brief
                 @rst
                 Whether it is referenced once at the top of each root `section`_ that does not bind its register on
                 every path (a texture or an index buffer), rather than on every part that lacks it (a buffer)
                 @endrst
                 */
                bool perSection = false;

                /**
                 * @brief Other registers any of which, bound in the object's `section`_, mean the mod brings this file's set itself
                 */
                std::vector<std::string> covers;

                /**
                 * @brief
                 @rst
                 The component of a skin of several components whose object #obj is (:cpp:func:`GIMIClassicParser::componentParser`):
                 the mod object is ``(component, obj)``. Empty for a classic character, whose objects are ``("", obj)``
                 @endrst
                 */
                std::string component;

                /**
                 * @brief
                 @rst
                 The texture object it stands for, ``(component, tex_<slot>_<role>)`` -- a texture of a skin of several
                 components (:cpp:member:`Table::components`), whose slot may draw with another slot's textures. Empty
                 otherwise
                 @endrst
                 */
                std::pair<std::string, std::string> texture;

                /**
                 * @brief
                 @rst
                 What binds it in place of its download (#componentParser's ``boundByMod``), each a row: the register, the
                 resource and the ``if`` the mod writes it under -- a recolour's ``this =``, or what a donor slot binds the
                 role with. Empty for a file only downloaded
                 @endrst
                 */
                std::vector<GraphCollectRow<>> bindings;

                /**
                 * @brief Its path under the download folder: ``GI/<folder>/<version>/<prefix><file><ext>``
                 */
                std::string urlPath() const;

                /**
                 * @brief Where it is fetched from: the download folder, then #urlPath
                 */
                std::string url() const;

                /**
                 * @brief The name it is saved under in the mod's folder
                 */
                std::string fixedName() const;

                /**
                 * @brief
                 @rst
                 The resource the parser references it by, and the fix declares it as: ``Resource<Source><name>RemapDL``
                 @endrst
                 *
                 * @param source The mod's character, eg. ``"Amber"``
                 */
                std::string reference(const std::string& source) const;
            };

            using Files = std::vector<File>;

            /**
             * @brief
             @rst
             Which registers ONE object's downloaded textures hang off, when they are not the usual ``ps-t0`` /
             ``ps-t1``: a 4.0-era object reads its diffuse from ``ps-t1`` and its light map from ``ps-t2``, with a normal
             map at ``ps-t0`` -- and it varies per object as well as per version (Kirara's head against her body)
             @endrst
             */
            struct ObjRegs {
                std::string obj;                       //!< the drawn object, eg. ``"head"``
                std::string diffuseReg = "ps-t0";      //!< where its diffuse hangs off
                std::string lightMapReg = "ps-t1";     //!< where its light map hangs off
                std::string normalMapReg;              //!< where its normal map hangs off, or empty for none (the usual case)

                /**
                 * @brief
                 @rst
                 Registers ANY of which, bound in the object's `section`_, mean its textures are the mod's own, so none
                 is referenced -- for a character whose mods write one object in more than one register layout. Empty
                 (the default) keeps each texture's own one-register test
                 @endrst
                 */
                std::vector<std::string> coverRegs;
            };

            /**
             * @brief
             @rst
             One slot of a component: one draw of the component's index buffer, told apart by its ``match_first_index``, whose
             shader reads a normal map or not -- the normal-map layout (normal map / diffuse / light map at ``ps-t0`` /
             ``ps-t1`` / ``ps-t2``) or the plain one (diffuse / light map at ``ps-t0`` / ``ps-t1``,
             :cpp:func:`TexRegLayout::fixLibraryRoles`)
             @endrst
             */
            struct Slot {
                std::string name;                      //!< the slot, eg. ``"A"``
                std::string index;                     //!< its ``match_first_index`` on the source, a literal
                bool normalMap = false;                //!< whether its shader reads a normal map
                std::pair<std::string, std::string> donor; //!< ``(component, slot)`` whose textures it draws with -- every one of them -- when it has none of its own
            };

            /**
             * @brief
             @rst
             One component of a skin of several components (YelanTranquil's ``Body``, ``Bang``, ``Eye``): a mesh of its
             own, with its own hashes and vertex groups, drawn as one or more slots
             @endrst
             */
            struct Component {
                std::string name;                      //!< the component, eg. ``"Body"``
                std::string modTypeName;               //!< the mod type name its hashes are filed under, eg. ``"YelanTranquilBody"``
                int texcoordStride = 0;                //!< the byte size of one of its texcoord vertices
                long long vertexCount = 0;             //!< the game model's vertex count, for its downloaded blend's draw
                std::vector<Slot> slots;               //!< its slots
            };

            /**
             * @brief
             @rst
             A classic character's data table: where its files are published, which objects it draws, and the few
             ways a character's files differ from the usual set :raw-html:`<br />` :raw-html:`<br />`

             A skin of SEVERAL components (#components) parses the same way, its objects ``(component, slot)``, each
             component's buffers ``(component, kind)`` and each slot's textures ``(component, tex_<slot>_<role>)`` -- the
             texture overrides as objects, as a classic character's are. Its recolour of a texture is bound on the slots
             that draw it (:cpp:member:`File::resource`), because the target's draws never bind the skin's own textures
             @endrst
             */
            struct Table {
                ModTypeId modTypeId;                       //!< the character, for the vertex count the downloaded blend is drawn with
                std::string folder;                        //!< the character's folder under ``Data/Mod Downloads/GI/``, eg. ``"Amber"``
                std::string version;                       //!< the version folder inside it, eg. ``"4_0"``
                std::string prefix;                        //!< the prefix every file in that folder carries -- not always the folder's name
                std::vector<std::string> drawnObjs;        //!< the objects that draw, in the order the game draws them
                int texcoordStride = 0;                    //!< the byte size of one texcoord vertex, per character
                std::vector<ObjRegs> objRegs;              //!< the objects whose textures are not at ``ps-t0`` / ``ps-t1``
                std::vector<std::string> objsWithoutLightMap; //!< drawn objects with no light map to download
                bool face = true;                          //!< whether the face diffuse is downloaded at all
                std::string faceVersion;                   //!< the face diffuse's version folder, when not #version
                std::string facePrefix;                    //!< the face diffuse's file prefix, when not #prefix
                int positionStride = 40;                   //!< the byte size of one position vertex
                int blendStride = 32;                      //!< the byte size of one blend vertex
                std::vector<Component> components;         //!< a skin of several components, in merge order; empty for a classic character (#drawnObjs)
                bool targetNormalMap = false;              //!< a skin's: its target reads a normal map (normal map / diffuse / light map at ``ps-t0`` / ``ps-t1`` / ``ps-t2`` under ``ORFix``), filed for the fix (\ref TargetNormalMapVar)
                std::vector<std::string> sideMeshes;       //!< a skin's side meshes (unskinned draws of no mod object), by hash type, each an object ``("", <type>)`` classified by its hash alone -- among a skin's own rows, or a character's mesh the skin he is split onto has its own of
                bool bindRecolours = false;                //!< a drawn object's recolour by texture hash is bound on the object (steps ``recoloured <obj>`` and ``bindRecolours``), its download kept while some state binds no recolour -- for a fix whose target has no counterpart of the texture's hash (a classic character split onto a skin); else the fix remaps the override's hash
            };

            /**
             * @brief
             @rst
             The game files of 'table': per drawn object its normal map (where #ObjRegs names one), diffuse, light map
             and index buffer; then the face diffuse; then the blend, position and texcoord buffers -- in the order the
             fix declares them
             @endrst
             */
            static Files files(const Table& table);

            /**
             * @brief The parse-data variable the first files step (``everyFile``) and the filters after it file the files this parse references in, in the order the fix declares them
             */
            static inline const std::string FilesVar = "files";

            /**
             * @brief
             @rst
             The parse-data variable (an :cpp:type:`IniFile::Resources`) the ``adoptedRefs`` step files the resources a linked
             ``.ini``'s adopted `sections`_ bind in -- renamed ``<name>RemapRef``, for the fix to declare
             @endrst
             */
            static inline const std::string AdoptedRefsVar = "adoptedRefs";

            /**
             * @brief
             @rst
             :cpp:func:`componentParser`'s decisions the fix reads too, each a parse-data variable: ``targetNormalMap`` (a ``bool``,
             :cpp:member:`Table::targetNormalMap`), ``normalLayout`` and ``byName`` (the slots bound in the normal-map
             layout, and whose bound resources' NAMES can be believed: a ``std::set`` of ``(component, slot)``), ``fetched``
             (the game files downloaded: a ``std::set`` of :cpp:func:`fileKey`), ``gameDraw`` (the character's own draw
             sections the parser invented: a ``std::set`` of ``(component, kind)``), ``downloadsOn`` and ``linkedBuffers``
             (each a ``bool``)
             @endrst
             */
            static inline const std::string TargetNormalMapVar = "targetNormalMap";
            static inline const std::string NormalLayoutVar = "normalLayout";      //!< see #TargetNormalMapVar
            static inline const std::string ByNameVar = "byName";                  //!< see #TargetNormalMapVar
            static inline const std::string FetchedVar = "fetched";                //!< see #TargetNormalMapVar
            static inline const std::string GameDrawVar = "gameDraw";              //!< see #TargetNormalMapVar
            static inline const std::string DownloadsOnVar = "downloadsOn";        //!< see #TargetNormalMapVar
            static inline const std::string LinkedBuffersVar = "linkedBuffers";    //!< see #TargetNormalMapVar

            /**
             * @brief
             @rst
             What a file of #componentParser is known by in its decisions: ``(<component><obj>@<role>, <name>)`` -- one row
             of its table, and the game file it names
             @endrst
             *
             * @param file The file
             */
            static std::pair<std::string, std::string> fileKey(const File& file);

            /**
             * @brief
             @rst
             The parse-data variable (a ``bool``) the ``recolourOnly`` step (of #componentParser and #bindingParser) files
             whether the ``.ini`` is a RECOLOUR in: it overrides textures of the character and draws none of its mesh, so
             the downloads ARE the mesh it draws
             @endrst
             */
            static inline const std::string RecolourOnlyVar = "recolourOnly";

            /**
             * @brief
             @rst
             The parse-data variable (a ``bool``) #bindingParser's ``readRecolours`` files whether one of the file's own
             recolours is of a texture only this character draws -- so a file with nothing else needs the character's model
             @endrst
             */
            static inline const std::string NeedsModelVar = "needsModel";

            /**
             * @brief The parse-data variable (a ``bool``) #bindingParser's ``readRecolours`` files whether the file overrides any of the character's textures itself
             */
            static inline const std::string OwnOverridesVar = "ownOverrides";

            /**
             * @brief
             @rst
             The parse-data variable #bindingParser's ``invent`` step files the downloads of the `sections`_ it invented in, for
             ``fill`` to leave those objects alone and file after its own: a ``std::vector`` of
             :cpp:struct:`GIMISteps::Download`
             @endrst
             */
            static inline const std::string InventedVar = "invented";

            /**
             * @brief
             @rst
             The parse-data variable #bindingParser's ``toggledBound`` step files the toggled recolours that replace a download in:
             a ``std::vector`` of :cpp:struct:`Toggled`
             @endrst
             */
            static inline const std::string ToggledBoundVar = "toggledBound";

            /**
             * @brief A toggled recolour that replaces a download: the recolour, and the download it replaces
             */
            struct Toggled {
                GIMISteps::Recolour recolour;      //!< the recolour
                std::string download;              //!< the ``RemapDL`` resource bound at its register before it
            };

            /**
             * @brief
             @rst
             A rewrite of a parser's list: given the list (each step named) and a function keeping an object alive as
             long as the parser, the list to run instead
             @endrst
             */
            using Rewrite = std::function<Steps(Steps steps, const std::function<void(std::shared_ptr<void>)>& keepAlive)>;

            GIMIClassicParser() = delete;

            /**
             * @brief
             @rst
             A parser factory for the character of 'table': a plain parser whose classifier is the default one
             (:cpp:func:`GIMISectionClassifier::buildDefaultClassifier`), with this character's names for its shared
             objects, and ONE list of the library's edits -- or the list 'rewrite' makes of it:

             ================== ==================================================================================================
             step               what it does
             ================== ==================================================================================================
             givenAway          the objects of this file a linked ``.ini`` that binds the buffers adopts (:cpp:func:`IniFile::givenAway`)
             giveAway           those objects' `sections`_ dropped here
             adoptions          the objects a linked ``.ini`` draws that this file, which binds the buffers, adopts: each one's
                                `sections`_ copied out of that file (:cpp:func:`IniFile::copyGraph`)
             adoptedRefs        the resources those `sections`_ bind, for the fix to declare (#AdoptedRefsVar)
             adopt              each adopted object's `sections`_ put in its graph
             collect            every line of every object, with the ``if`` it sits under (:cpp:member:`IniParseRows::Objs`)
             everyFile          every game file of the table (#FilesVar)
             drawsMesh          none, for a file that binds none of the character's mesh (icons, a watcher, a recolour)
             notRecoloured      less a texture the mod recolours by hash: left to the game, where the remapped override
                                replaces it -- with :cpp:member:`Table::bindRecolours`, a drawn object's only where every
                                state binds a recolour
             notUndrawn         less an object the mod leaves undrawn (it skips the game's draw and has no section for it)
             notSiblingSupplied less the model's files, when a linked ``.ini`` binds the buffers
             notUnneeded        less an object's ib no state of the mod draws without (all its files, if it never draws)
             filledFirst        the files of the objects the mod has `sections`_ of first: the order the fix declares them in
             invent             a `section`_ for each object the mod has none for, carrying its hash (and
                                ``match_first_index``) and the references to its files -- one step per object
             recoloured <obj>   with :cpp:member:`Table::bindRecolours`: the lines binding a drawn object's recolours by texture
                                hash, at each texture's register under the override's own ``if`` (:cpp:func:`GraphCollect::lastWord`)
             bindRecolours      ...put at the top of the object's root `sections`_ (:cpp:class:`RegIfTemplateAdd`)
             fill               each game file referenced where the mod leaves it out (:cpp:class:`RegFillMissing`), above
                                those lines where some state binds no recolour
             ================== ==================================================================================================

             ``invent`` and ``fill`` run only when downloads are on; the fix declares and fetches each game file the ``files`` it
             leaves reference. A texture override (``hash = <her texture>`` / ``this =``)
             is an object of its own, named by its hash type, for the fix to remap its hash. ``Tools/Misc/Prototypes/
             amberList.py`` is this list in `Python`_
             @endrst
             */
            static IniParseBuilder::Factory parser(Table table, Rewrite rewrite = nullptr);

            /**
             * @brief
             @rst
             The parser of a skin of several components (a table with :cpp:member:`Table::components`; #parser hands such a
             table here), ONE list: what a linked ``.ini`` gives away and adopts (``givenAway``, ``giveAway``,
             ``adoptions``, ``adopted``, ``adoptedRefs``, ``adopt``), the mod's lines (``collect``), the facts and
             the layouts off them (``downloadsOn``, ``linkedBuffers``, ``bindsMesh``, ``targetNormalMap``, ``normalLayout``,
             ``byName``), which game files the mod needs one rule at a time (``everyFile``, ``recolourOnly``, ``drawsMesh``,
             ``atLayout``, ``notSelfBound``, ``boundByMod``, ``notUndrawn``, ``readByTarget``, ``notSiblingSupplied``), what
             binds each (``fetched``, ``bound <row>``, ``gameDraw``, ``invented``), then the edits: ``invent``, ``fetch`` and
             ``bind``. The skin lists in ``Tools/Misc/Prototypes`` (``yelanList.py`` ...) each carry the steps of it their own pair needs,
             under the same names and in this order
             @endrst
             */
            static IniParseBuilder::Factory componentParser(Table table, Rewrite rewrite = nullptr);

            /**
             * @brief
             @rst
             The parser of the earlier shape, which binds each recolour in place of the download it replaces (the
             ``readRecolours`` .. ``raiseVertexLimit`` steps of the class's table): for a character whose fix is a
             multi-component template (:cpp:func:`makeGIMIComponentFixer`), which reads the bound recolours rather than
             remapping their hashes
             @endrst
             */
            static IniParseBuilder::Factory bindingParser(Table table, Rewrite rewrite = nullptr);

        private:
            class Parser;
    };
}

#endif
