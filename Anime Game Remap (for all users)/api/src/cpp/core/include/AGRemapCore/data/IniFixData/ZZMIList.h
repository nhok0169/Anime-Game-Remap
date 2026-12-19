#ifndef AG_REMAP_ZZMI_LIST_H
#define AG_REMAP_ZZMI_LIST_H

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

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/model/buffers/BufElementType.h"
#include "AGRemapCore/model/strategies/iniFixers/IniFixBuilder.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/BaseIniGraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollectRow.h"
#include "AGRemapCore/model/strategies/iniParsers/BaseIniParser.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseBuilder.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     The fix of a Zenless Zone Zero (ZZMI) pair as ONE parser list and, for each target component, ONE fixer list,
     written out once in ``ZZMIList.cpp`` over the pair's :cpp:struct:`Table` :raw-html:`<br />` :raw-html:`<br />`

     A ZZZ character is several COMPONENTS, each a mesh of its own (its own ``Position.buf`` / ``Texcoord.buf`` /
     ``Blend.buf`` and bone palette), and so is its skin. Each source component lands on one target component
     (:cpp:member:`Table::routes`), so the fix is one fixer per TARGET component, each keeping only its own component's
     graphs and writing its own block :raw-html:`<br />` :raw-html:`<br />`

     The parser reads the mod: three collects (every line of every section; each ``drawindexed`` of a component's
     sections, with the ``ib`` and ``vb0`` bound when it runs) and then one named :cpp:class:`GraphVarApply` per
     decision over them. Each fixer turns those decisions into the edits of its list, around one
     :cpp:class:`GraphGroupRemap`. ``Tools/Misc/Prototypes/miyabiList.py`` is the same list in Python
     @endrst
     */
    class ZZMIList {
        public:
            using Step = BaseIniGraphGroupEdit<std::string, std::string>;
            using Steps = std::vector<Step*>;
            using ModObj = Step::ModObj;
            using GraphId = Step::GraphId;
            using Row = GraphCollectRow<std::string, std::string>;
            using Rows = std::vector<Row>;
            using Pair = std::pair<std::string, std::string>;

            template <typename V>
            using Ordered = std::vector<std::pair<std::string, V>>;      //!< a table keyed in its written order

            // ---- ZZMI's facts: the game's, not a pair's

            /**
             * @brief The hash types that name a component's graphs, and the object each sorts into, in order
             */
            static const std::vector<Pair>& hashKinds();

            /**
             * @brief ZZMI's own texture slots: ``Resource\ZZMI\LightMap = ref ResourceX``
             */
            static const std::string ZZMITexture;

            /**
             * @brief The command list ZZMI binds a draw's textures with
             */
            static const std::string SetTextures;

            /**
             * @brief Each texture role's name in a file or a ``Resource\ZZMI\<Role>`` slot
             */
            static const std::map<std::string, std::string>& roleNames();

            /**
             * @brief What a pre-skin pass captures its stream-out with: ``ResourceX = copy so0``
             */
            static const std::vector<std::string>& preSkinOutputs();

            /**
             * @brief The red levels a light map's material bands sit at
             */
            static const std::vector<int>& bandLevels();

            /**
             * @brief How far off a band's level a light map texel may be and still be on it
             */
            static constexpr int BandTolerance = 8;

            /**
             * @brief The bytes of a vertex in a ``Position.buf``
             */
            static constexpr int PositionStride = 40;

            /**
             * @brief The bytes of a vertex in a ``Blend.buf``
             */
            static constexpr int BlendStride = 32;

            /**
             * @brief
             @rst
             A ``Texcoord.buf`` layout by its stride: 20 bytes is ``COLOR, TEXCOORD0 (half2), TEXCOORD1 (float2),
             TEXCOORD2 (half2)``; 24 appends a ``TEXCOORD3 (half2)`` that equals ``TEXCOORD0`` on most vertices -- so
             narrowing drops it and widening copies ``TEXCOORD0`` into it (:cpp:func:`texcoordFill`)
             @endrst
             */
            static std::vector<std::unique_ptr<BufElementType>> texcoordLayout(int stride);

            /**
             * @brief The element a widened texcoord fills each new element from
             */
            static const std::unordered_map<std::string, std::string>& texcoordFill();

            // ---- the pair

            /**
             * @brief A texture role a component carries: its hash type, its role, and whether a role the mod recolours
             * by no hash gets her game texture
             */
            struct Texture {
                std::string hashType;       //!< its hash type, eg. ``tex_a_diffuse``
                std::string role;           //!< its role, eg. ``diffuse``
                bool fallback = true;       //!< whether a mod that recolours it by no hash gets her game texture
            };

            /**
             * @brief A component's draw slot: the first index each side draws it at, and the target's index count
             */
            struct Slot {
                std::string source;             //!< the source's first index
                std::string target;             //!< the target's first index
                std::size_t indexCount = 0;     //!< the target's index count
            };

            /**
             * @brief An object the source's game draws for its own outfit only, which the target never draws
             */
            struct Extra {
                std::string name;               //!< its name in the download folder, after the source's
                std::string ib;                 //!< the ib the game draws it with: the hash a mod skips it by
                std::size_t vertices = 0;       //!< its vertex count
                std::size_t indices = 0;        //!< its index count
            };

            /**
             * @brief
             @rst
             A register bound to a frozen copy of the source's, one per pass: (the pass's ``filter_index``, the file). The
             copy is the game version's: a run takes the newest of :cpp:member:`versions` at or below its target version (the
             newest when none is given) from that version's download folder, and binds nothing below the oldest
             @endrst
             */
            struct Frozen {
                std::string reg;                                    //!< the register, eg. ``ps-cb3``
                std::vector<Pair> perPass;                          //!< per pass: its ``filter_index`` and the file's name
                std::vector<std::string> versions;                  //!< the game versions a copy was taken at, each in its own download folder
            };

            /**
             * @brief
             @rst
             A game texture of the source's that every draw of hers reads and that the target's draws read their own of (her
             matcap): bound at its register in each drawn copy of a component, from her download ``<source><Role>.dds`` in the
             extras' version folder
             @endrst
             */
            struct GameTexture {
                std::string role;                                   //!< its role, eg. ``matcap``
                std::string reg;                                    //!< the register her shaders read it at, eg. ``ps-t7``
            };

            /**
             * @brief
             @rst
             A pixel shader told apart by a ``filter_index``: its section's label, the target's draw whose pixel shader it is
             (a :cpp:class:`DrawPasses` row ``<object>`` / ``<pass>.ps``, read at the run's target version), and its index
             @endrst
             */
            struct Pass {
                std::string label;              //!< its ``ShaderOverride`` section's label
                std::string object;             //!< the target's draw that runs it, as ZZMI names it, eg. ``BodyA``
                std::string drawPass;           //!< which of that draw's passes, eg. ``main`` or ``outline``
                std::string filterIndex;        //!< the ``filter_index`` the fix gives it
            };

            /**
             * @brief
             @rst
             The pair's own data: what it decides. The fields marked NO TABLE YET are game data waiting for a versioned
             table (each is a proposed row of one)
             @endrst
             */
            struct Table {
                ModTypeId source{};                             //!< the source character
                ModTypeId target{};                             //!< the target skin
                Ordered<std::string> routes;                    //!< each source component's target component
                std::vector<Pair> cross;                        //!< (first, second): a first-component mesh the mod draws from the second's slot goes back to the first's
                std::map<std::string, std::map<int, int>> bandMoves;    //!< a component's light map bands onto the target's
                Ordered<std::vector<Texture>> textures;         //!< the texture roles each component carries

                // ---- game data with NO TABLE YET
                Ordered<Ordered<Slot>> slots;                   //!< each component's draw slots -- IndexData / IndexCountData
                std::map<std::string, std::pair<int, int>> texcoordStrides;   //!< each component's (source, target) texcoord stride
                std::map<std::string, std::string> roleRegs;    //!< each role's register on the main shader -- TextureRegisters
                Ordered<std::vector<Extra>> extras;             //!< each component's extra objects -- HashData / VertexCountData / IndexCountData
                Ordered<std::vector<Frozen>> frozen;            //!< each component's frozen registers, per game version
                Ordered<std::vector<GameTexture>> gameTextures; //!< each component's game textures of hers, by register -- TextureRegisters
                std::vector<std::string> downloads;             //!< the download folders: game, character, version (of the extras)

                // ---- the pair's choices over versioned tables
                std::vector<Pass> passes;                       //!< the passes extras and frozen registers are drawn in: their shaders are DrawPasses rows
            };

            // ---- the types of the parser's decisions, which the fixer reads

            using Position = std::tuple<std::string, std::size_t, long long>;   //!< where a line is written: (section, part position, line)
            using Range = std::optional<std::pair<long long, long long>>;       //!< the index range a draw draws: none for whatever is bound

            /**
             * @brief A draw: the ib and vb0 bound when it runs, and the index range it draws
             */
            struct DrawState {
                std::optional<std::string> ib;
                std::optional<std::string> vb0;
                Range range;
            };

            using Hashes = std::map<Pair, std::optional<std::string>>;          //!< sourceHashes: (component, hash type) -> lower-case hash
            using Names = std::vector<std::string>;                             //!< own, texLists
            using Values = std::map<Pair, std::string>;                         //!< firstValue: (section, key) -> its first value
            using ByComponent = std::map<std::string, std::vector<std::string>>;    //!< onIb, drawn, firstSlotDrawn, drawCounts
            using DrawStates = std::map<Position, DrawState>;                   //!< drawState
            using Strides = std::map<std::string, int>;                         //!< strides
            using BoundIbs = std::map<std::string, std::set<std::string>>;      //!< boundIbs
            using Ranges = std::map<std::string, std::map<std::string, std::vector<Range>>>;   //!< ranges
            using Positions = std::map<Pair, std::set<Position>>;               //!< doubled, crossDraws, crossLines
            using Sets = std::map<Pair, std::set<std::string>>;                 //!< preSkinned, crossIbs
            using Lists = std::map<Pair, std::vector<std::string>>;             //!< crossSections, crossRecolours
            using Counts = std::map<std::string, std::optional<long long>>;     //!< vertexCount
            using Skips = std::map<Pair, Rows>;                                 //!< skips
            using Gates = std::map<Pair, std::optional<std::vector<std::string>>>;   //!< gates

            /**
             * @brief The parser's decision 'name', of type T (it throws if the parser filed none)
             */
            template <typename T>
            static const T& found(const BaseIniParser<>* parser, const std::string& name);

            /**
             * @brief The parser factory of 'table'
             */
            static IniParseBuilder::Factory parser(Table table);

            /**
             * @brief The fixer factory of 'table': one factory for every target component, each fixer finding its
             * source component from the target it fixes to
             */
            static IniFixBuilder::Factory fixer(Table table);
    };
}

#include "AGRemapCore/data/IniFixData/ZZMIList.tpp"

#endif
