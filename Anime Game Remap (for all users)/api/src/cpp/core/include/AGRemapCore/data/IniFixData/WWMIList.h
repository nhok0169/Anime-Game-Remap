#ifndef AG_REMAP_WWMI_LIST_H
#define AG_REMAP_WWMI_LIST_H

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
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "AGRemapCore/model/strategies/iniFixers/IniFixBuilder.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/BaseIniGraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollect.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseBuilder.h"
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/model/strategies/ModType.h"
#include "AGRemapCore/model/Version.h"
#include "AGRemapCore/tools/z3/Z3Predicate.h"


namespace AGRemapCore {
    class IniFile;
    class TextureFile;
    class TemplateParser;
    class TemplateFixer;
    class Z3Context;

    /**
     * @brief
     @rst
     The fix of a Wuthering Waves (WWMI) pair as ONE parser list and ONE fixer list, written out once in
     ``WWMIList.cpp``, over the pair's :cpp:struct:`Table`. Every pair runs the same shared steps; a rule only one
     pair has is a step of that pair's own (:cpp:struct:`Own`), inserted at one of the list's named places, never a
     switch in the shared list. Every hash, register, pass, shader and vertex group is read from the versioned asset
     tables at the run's versions. ``Tools/Misc/Prototypes/*ListTarget.py`` are the same lists in Python
     @endrst
     */
    class WWMIList {
        public:
            using Step = BaseIniGraphGroupEdit<std::string, std::string>;
            using Steps = std::vector<Step*>;
            using ModObj = Step::ModObj;
            using GraphId = Step::GraphId;
            using Row = GraphCollectRow<std::string, std::string>;
            using Rows = std::vector<Row>;
            using Pair = std::pair<std::string, std::string>;

            // ---- the types of the list's decisions (variables), which a pair's own steps read too
            using ObjSet = std::set<ModObj>;                                    //!< merged's kin: drawing, undrawn, drawn
            using Draws = std::map<ModObj, std::vector<std::string>>;           //!< each component's own draws
            using Roots = std::map<ModObj, std::set<std::string>>;              //!< each component's root sections
            using ByComponent = std::map<std::string, std::vector<std::string>>;    //!< texKeys, late
            using SourceRegs = std::map<std::string, std::vector<Pair>>;        //!< component -> (register, role), in order
            using PassTags = std::map<std::string, std::vector<Pair>>;          //!< component -> (stage, tag)
            using Where = std::map<ModObj, std::optional<Z3Predicate>>;         //!< drawnWhere
            using Starts = std::map<std::string, std::optional<Z3Predicate>>;   //!< a linked file -> its starting values
            using LinkedFiles = std::map<Pair, std::string>;                    //!< (component, role) -> file
            using Identified = std::vector<std::tuple<std::string, std::string, std::optional<Z3Predicate>>>;  //!< (role, resource, condition)
            using Bindings = std::map<Pair, Rows>;                              //!< (component, role) -> rows
            using FlatLines = std::map<Pair, std::set<std::string>>;            //!< (component, register) -> flat values
            using StrayLines = std::map<Pair, std::set<std::string>>;           //!< (component, register) -> the values the lists do not take
            using PairSet = std::set<Pair>;                                     //!< flatLeft
            using LineRegs = std::vector<std::tuple<std::string, std::string, std::string, std::string>>;  //!< (section, kind, register, role)
            using ListLines = std::map<Pair, Rows>;                             //!< (section, kind) -> its lines

            /**
             * @brief A role the mod binds on a draw: the mod's role, and that draw's name for it (the same by default)
             */
            struct Role {
                Role(const char* role): role(role), onDraw(role) {}
                Role(std::string role): role(role), onDraw(std::move(role)) {}
                Role(std::string role, std::string onDraw): role(std::move(role)), onDraw(std::move(onDraw)) {}

                std::string role;           //!< the mod's role
                std::string onDraw;         //!< the draw's name for it
            };

            /**
             * @brief A target section's texture list on its slot's main pass
             */
            struct MainList {
                std::string who;            //!< whose draw's registers it binds: the source's or the target's
                std::string component;      //!< that draw's component
                std::vector<Role> roles;    //!< the mod's roles on it
            };

            /**
             * @brief A texture the fix makes: its size, the target's slot and its MaterialColours colour there
             */
            struct Created {
                int width = 16;
                int height = 16;
                std::string slot;
                std::string colour;
            };

            /**
             * @brief
             @rst
             A source component's draws taken by a second section on another slot: those with more than #share of their
             vertices on texels of #codeRole's code map carrying #flag (``MaterialCodes``)
             @endrst
             */
            struct Reroute {
                std::string component;      //!< the source component
                std::string slot;           //!< the target slot
                std::string codeRole;       //!< the code map's role
                std::string flag;           //!< the flag (``<codeRole>.flags.<flag>``)
                double share = 0;           //!< the share of a draw's vertices on flagged texels that takes it
                bool gameMap = false;       //!< whether her game code map stands in for a mod without one
            };

            struct FixerRun;

            /**
             * @brief An edit of one of her textures, wherever a list or a line of the mod's binds it
             */
            struct TexEdit {
                std::string name;           //!< the edit's name, in its resource and its file: a file two edits share is edited once for each

                /**
                 * @brief The edit's filter, built from the run's tables
                 */
                std::function<std::function<void(TextureFile&)>(const FixerRun&)> filter;
                std::string component;      //!< the one component whose binding of the role it edits; empty: every one
            };

            template <typename V>
            using Ordered = std::vector<std::pair<std::string, V>>;      //!< a table keyed in its written order

            /**
             * @brief The pair's own data: what it decides, never game data (that is read from the tables)
             */
            struct Table {
                ModTypeId source{};                     //!< the source character
                ModTypeId target{};                     //!< the target character
                Ordered<std::string> slots;             //!< each source component's target slot
                std::vector<std::string> sameFile;      //!< a second section on its slot, in the mod's own file
                Ordered<MainList> main;                 //!< each target section's list on its slot's main pass
                Ordered<Ordered<std::vector<Role>>> other;   //!< its lists on the slot's other passes, by pass
                Ordered<std::vector<std::string>> overlayRoles;  //!< a component's roles bound at her own registers for a draw with her own shader (an overlay over its own draw, or a pass drawn with her game shader) where the target slot has no register for them
                Ordered<Created> created;               //!< the roles the fix makes
                std::vector<std::string> gameOnly;      //!< roles left to the game whatever the mod binds
                std::vector<std::string> gameLeft;      //!< roles with no stand-in (the target draws its own)
                std::vector<std::string> flatLeft;      //!< roles a flat file of the mod's leaves to the game
                std::vector<std::string> extraDownloads;   //!< her game textures a step reads besides the lists'
                Ordered<Reroute> reroutes;              //!< the draw reroutes
                int influences = 0;                     //!< the target's blend width (0: the mod's own) -- no table yet
                std::map<long long, std::vector<long long>> anchorChains;   //!< source bones whose chain is pinned to its root
                bool currentPoseInCb3Only = false;      //!< the target's draws read the current pose only from cb3 -- no table yet
                bool extraPoseWhereMarked = false;      //!< the target has a see-through pass whose ``vs-cb3`` is its camera: a pose is bound there only over one (:cpp:member:`WWMISections::Skeleton::extraPoseWhereMarked`) -- no table yet
                Ordered<TexEdit> texEdits;              //!< her texture edits, by role
                bool shapeKeysReordered = false;        //!< her shape keys are written in the target's order (``ShapeKeyRemaps``): the game drives them by slot
                std::vector<std::string> hiddenMeshes;   //!< the target's own meshes (``HashData`` types) the mod's outfit replaces, skipped while the mod is enabled
                std::map<std::string, std::string> targetLabels;   //!< each target slot's name in a hide section's comment
            };

            /**
             * @brief The names the rules talk about, derived from the table (a pair's #Own::derive adds its own)
             */
            struct Names {
                explicit Names(const Table& table);

                std::string source;                     //!< the source's name
                std::string target;                     //!< the target's name

                std::vector<ModObj> sourceObjs;
                Ordered<std::string> slotOf;            //!< every target section's slot
                std::map<std::string, std::string> sourceOf;    //!< ...and the component it is drawn from
                std::map<std::string, std::vector<std::string>> reroutesOf;
                std::map<std::string, int> number;      //!< a slot number, by source or target name
                std::map<std::string, ModObj> targetObj;
                std::vector<ModObj> targetObjs;
                std::vector<ModObj> hashOnly;

                /**
                 * @brief A list line: (target section, list kind, whose draw, that draw's component, its name for the role, the mod's role)
                 */
                struct Line {
                    std::string section, kind, who, component, onDraw, role;
                };
                std::vector<Line> lines;
                std::vector<std::pair<std::string, std::string>> roles;     //!< (source component, role)
                std::vector<std::pair<std::string, std::string>> lists;     //!< (target section, kind)
                std::map<std::string, std::string> suffix;
                std::map<std::pair<std::string, std::string>, std::string> listName;
                std::map<std::pair<std::string, std::string>, std::string> linesName;
                std::map<std::string, std::string> refName;
                Ordered<std::string> download;
                std::map<std::string, std::string> made;
                std::string texcoord;
                std::vector<GraphId> fileGraphs;        //!< the fix's files beside the mod's mesh
                std::map<std::string, std::string> ownShaderOf;     //!< a component a pair's step draws with her own game shader
            };

            /**
             * @brief What a step of the parser list is built from: the run, the tables, the names
             */
            struct ParserRun {
                IniFile* iniFile = nullptr;
                TemplateParser* parser = nullptr;
                Z3Context* z3 = nullptr;
                std::optional<Version> from;
                std::optional<Version> to;
                const ModType* source = nullptr;
                const ModType* target = nullptr;
                const Table* table = nullptr;
                const Names* names = nullptr;

                /**
                 * @brief 'step', owned by the parser, named 'name'
                 */
                Step* named(const std::string& name, std::unique_ptr<Step> step);
            };

            /**
             * @brief What a step of the fixer list is built from: the run, the tables, the names, the parser's decisions
             * and the fixer's registries a pair's #Own::fixer may change
             */
            struct FixerRun {
                IniFile* iniFile = nullptr;
                TemplateFixer* fixer = nullptr;
                const TemplateParser* parser = nullptr;
                Z3Context* z3 = nullptr;
                std::optional<Version> from;
                std::optional<Version> to;
                const ModType* source = nullptr;
                const ModType* target = nullptr;
                const Table* table = nullptr;
                const Names* names = nullptr;
                std::string toModName;

                /**
                 * @brief The parser's decision 'name', of type T (it throws if the parser filed none)
                 */
                template <typename T>
                const T& found(const std::string& name) const;

                /**
                 * @brief The list after which the own lists of component 'c''s section run
                 */
                const std::string& afterSharedList(const std::string& c) const;

                /**
                 * @brief
                 @rst
                 For an edit of role 'role' of component 'component' that reads another of its textures: what gives, for the file
                 being edited, the file of role 'other' drawn beside it -- the mod's (its own or a linked .ini's) under the same
                 condition, else her game texture the fix fetches; empty where neither is there. A file drawn beside several takes the
                 first
                 @endrst
                 */
                std::function<std::string(const std::string&)> besides(const std::string& component, const std::string& role, const std::string& other) const;

                /**
                 * @brief
                 @rst
                 For an edit of a mask whose green is metalness: what gives each texel the metalness the source's shader adds to it for
                 its material (``<codes>.metalness.<material>`` in ``MaterialCodes``; no row: nothing), less what the target's shader adds
                 for the material's new number. It throws if the main pass's list of 'component' binds no 'codes'
                 @endrst
                 * @param component The source's component
                 * @param mask The mask's role
                 * @param codes The role of the code map drawn beside it
                 * @param numbers The target's number of each of the 16 materials
                 * @return The filter
                 */
                std::function<void(TextureFile&)> carryMetalness(const std::string& component, const std::string& mask, const std::string& codes,
                                                                const std::vector<std::uint8_t>& numbers) const;

                /**
                 * @brief
                 @rst
                 For an edit of a normal map whose alpha is roughness: what gives each texel the roughness the source's shader adds to it
                 for its material (``<codes>.roughness.<material>`` in ``MaterialCodes``; no row: nothing), less what the target's shader
                 adds for the material's new number. It throws if the main pass's list of 'component' binds no 'codes'
                 @endrst
                 * @param component The source's component
                 * @param normal The normal map's role
                 * @param mask The role of the mask drawn beside it, whose alpha says which of the code map's two materials a texel is
                 * @param codes The role of the code map drawn beside it
                 * @param numbers The target's number of each of the 16 materials
                 * @return The filter
                 */
                std::function<void(TextureFile&)> carryRoughness(const std::string& component, const std::string& normal, const std::string& mask,
                                                                 const std::string& codes, const std::vector<std::uint8_t>& numbers) const;

                /**
                 * @brief
                 @rst
                 For an edit of the shade ramp drawn beside a code map: what makes the target's shader shade a material as the source's
                 does :raw-html:`<br />` :raw-html:`<br />`

                 A body shader shades cloth by a colour of its own (``<codes>.shade`` in ``MaterialColours``) mixed with one of the
                 ramp's five rows: ``<codes>.ramp.<material>`` in ``MaterialCodes`` is the row, ``<codes>.ramp.<material>.percent``
                 how much of it. The row the target's shader reads for 'number' becomes the one that mixes to the source's shade,
                 as near as a colour can: 0 to 255. It throws if the main pass's list of 'component' binds no 'codes'
                 @endrst
                 * @param component The source's component
                 * @param codes The role of the code map drawn beside the ramp
                 * @param material The source's material
                 * @param number The target's number of it
                 * @return The filter
                 */
                std::function<void(TextureFile&)> carryShade(const std::string& component, const std::string& codes, long long material, long long number) const;

                /**
                 * @brief 'step', owned by the fixer, named 'name'
                 */
                Step* named(const std::string& name, std::unique_ptr<Step> step);

                /**
                 * @brief 'object', owned by the fixer
                 */
                template <typename T>
                T* keep(std::unique_ptr<T> object);

                // the run's tables and values (the fixer's setup)
                std::vector<std::string> targetSlots;
                bool past256 = false;
                std::map<std::string, std::string> hash;            //!< each downloaded role's hash
                std::map<std::string, std::string> folderOf;        //!< ...its download folder
                std::map<std::string, std::string> fileOf;          //!< ...its file
                std::map<std::string, std::string> standIn;         //!< a role's stand-in
                std::string blendFile;
                std::string meshFolder;
                std::string afterShared;                            //!< the list after which a section's own lists run
                std::map<std::string, std::string> afterSharedOf;   //!< ...of a component whose blend remap has a table of its own
                std::map<int, std::string> mergeList;               //!< each target slot's merge list, by its number
                std::map<std::string, std::map<std::string, std::string>> move;   //!< a mod line's register -> the target's

                // the registries a pair's own setup changes
                std::vector<GraphId> fixGraphs;         //!< graphs the remap writes into every file
                std::vector<GraphId> boundGraphs;       //!< graphs a game texture or a made one may be bound in
                std::vector<ModObj> hashedObjs;         //!< target objects whose hashes are remapped
                std::set<std::string> keepsRabbitFX;    //!< target sections keeping RabbitFX
                std::set<std::string> ownLists;         //!< shared lists not rebound
                std::set<std::string> ownBlends;        //!< blends not remapped
                std::map<std::pair<std::string, std::string>, std::optional<std::string>> guardOf;  //!< a list's guard (nullopt: none)
                std::map<std::string, std::vector<std::pair<std::string, std::string>>> stashedOf;   //!< what a hidden slot stashes
                std::map<ModObj, std::string> ownMeshes;    //!< components drawn from a mesh of their own -> its blend
                std::vector<std::pair<GraphId, std::vector<GraphId>>> moreRemaps;   //!< further slot remap entries
            };

            /**
             * @brief A pair's own fixer steps, each inserted at one named place of the shared list -- empty, none
             */
            struct FixerHooks {
                std::function<void(Steps&)> files;          //!< its files beside the mod's mesh
                std::function<void(Steps&)> calls;          //!< after the merge calls
                std::function<void(Steps&)> lines;          //!< after the list lines
                std::function<void(Steps&)> sections;       //!< after the texture lists
                std::function<void(Steps&)> bindings;       //!< after the list calls
                std::function<void(Steps&)> resources;      //!< after the downloads and made textures
                std::function<void(Steps&)> remapped;       //!< after the slot remap
                std::function<void(Steps&)> end;            //!< after the blend
            };

            /**
             * @brief
             @rst
             A pair's own steps, each inserted at one named place of the shared list -- empty, none
             @endrst
             */
            struct Own {
                std::function<void(Names&)> derive;                         //!< names of its own
                std::function<void(ParserRun&, Steps&)> parserFacts;        //!< after the shared facts off the .ini
                std::function<void(ParserRun&, Steps&)> parserFilters;      //!< with the undrawn filter
                std::function<void(ParserRun&, Steps&)> parserEnd;          //!< after the bindings

                /**
                 * @brief Per fix: its own values and registries (it may change the run's), then its steps by place
                 */
                std::function<FixerHooks(FixerRun&)> fixer;
            };

            /**
             * @brief The file the resource 'resource' names, where it exists beside 'ini'
             */
            static std::optional<std::string> existing(IniFile* ini, const std::string& resource);

            /**
             * @brief The parser factory of 'table' with 'own''s steps
             */
            static IniParseBuilder::Factory parser(Table table, Own own = {});

            /**
             * @brief The fixer factory of 'table' with 'own''s steps
             */
            static IniFixBuilder::Factory fixer(Table table, Own own = {});
    };
}

#include "AGRemapCore/data/IniFixData/WWMIList.tpp"

#endif
