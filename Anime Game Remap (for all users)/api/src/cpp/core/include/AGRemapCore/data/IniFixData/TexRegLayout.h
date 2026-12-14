#ifndef AGRemapCore_TexRegLayout_H
#define AGRemapCore_TexRegLayout_H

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

#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollectRow.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegRemove.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     Builds the register edits that put each bound texture on the register its **name** says
     :raw-html:`<br />` :raw-html:`<br />`

     ``NNFix`` and ``ORFix`` do not re-slot a REGISTER, they read a ROLE out of a fixed one
     (``CommandListReference``: the normal map from ``ps-t0``, the diffuse from ``ps-t1``, the light
     map from ``ps-t2``), so a `section`_ handed to one has to have its textures there. **A mod
     dumped straight from the game does not**: the game's own draw of a GI 6.x character binds the
     light map, normal map and diffuse in that order, and a CitlaliWhisperofStars mod is written
     exactly that way while Citlali's own mods are written in ``ORFix``'s order. Carried across
     unchanged and handed to ``ORFix``, every role comes out of the wrong slot -- a wrong-textured
     model whose every downloaded slot looks right (2026-09-22) :raw-html:`<br />`
     :raw-html:`<br />`

     Which texture is which comes from the resource NAME, through :cpp:class:`RegValChecks` --
     whose header records why the pixels are deliberately not consulted. A binding naming no role
     is left where it is, so a mod already written in the fix's layout is untouched and this
     subsumes a positional shift rather than running beside it
     @endrst
     */
    class TexRegLayout {
        public:

            TexRegLayout() = delete;

            static inline const std::string NormalMap = "normalmap";   //!< the role of a normal map
            static inline const std::string Diffuse = "diffuse";       //!< the role of a diffuse
            static inline const std::string LightMap = "lightmap";     //!< the role of a light map

            /**
             * @brief
             @rst
             A register per role -- empty for a role this layout has no slot for
             @endrst
             */
            struct Roles {

                /**
                 * @brief The register the normal map belongs on, empty when the layout has none
                 */
                std::string normalMap;

                /**
                 * @brief The register the diffuse belongs on
                 */
                std::string diffuse;

                /**
                 * @brief The register the light map belongs on
                 */
                std::string lightMap;

                /**
                 * @brief The register of role 'role' (``"normalmap"``, ``"diffuse"`` or ``"lightmap"``) -- empty for another
                 */
                const std::string& of(const std::string& role) const;
            };

            /**
             * @brief
             @rst
             How one draw's textures are bound, read off what it binds: the layout and whether its NAMES can be believed
             (:cpp:func:`read`)
             @endrst
             */
            struct Reading {
                bool normalMap = false;     //!< bound in the normal-map layout (normal map / diffuse / light map at ``ps-t0`` / ``ps-t1`` / ``ps-t2``), else the plain one
                bool named = false;         //!< every binding NAMES a role (:cpp:func:`roleOf`), no two the same -- each can be moved by its name
                Roles roles;                //!< the register of each role in that layout (:cpp:func:`fixLibraryRoles`)
                std::vector<std::string> regs;  //!< the registers it found a binding at, in order -- empty where the draw binds none

                /**
                 * @brief
                 @rst
                 Whether the line ``key = value`` binds role 'role' (``"normalmap"``, ``"diffuse"`` or ``"lightmap"``): where
                 the names can be believed (#named), a line at one of #regs whose resource NAMES the role
                 (:cpp:func:`roleOf`); else a line at the register #roles gives the role. A key is compared stripped and
                 without regard to case, as 3DMigoto reads it
                 @endrst
                 */
                bool bindsRole(const std::string& role, const std::string& key, const std::string& value) const;
            };

            /**
             * @brief
             @rst
             The ``ps-t`` registers a GI character's shader reads its textures out of, as
             ``ORFix`` (with a normal map) or ``NNFix`` (without) expects them
             @endrst
             *
             * @param normalMap Whether the layout carries a normal map -- ``ORFix``'s, rather than ``NNFix``'s
             */
            static Roles fixLibraryRoles(bool normalMap);

            /**
             * @brief
             @rst
             The ``ps-t`` registers the fix libraries read textures out of, in order: ``ps-t0``, ``ps-t1``, ``ps-t2`` -- the
             registers of #fixLibraryRoles' normal-map layout
             @endrst
             */
            static const std::vector<std::string>& registers();

            /**
             * @brief
             @rst
             The one register of #registers the plain layout (#fixLibraryRoles without a normal map) leaves free: ``ps-t2``.
             A slot bound in the plain layout keeps its normal map there, and a shift up onto the normal-map layout
             (#shift, with this as the plain layout's normal map) is then a rotation that turns it onto ``ps-t0``
             @endrst
             */
            static const std::string& plainFree();

            /**
             * @brief
             @rst
             How a draw's textures move BY POSITION from one layout to another (:cpp:func:`shift`): the registers to drop,
             then the moves -- run as one :cpp:class:`RegRemove` and then one :cpp:class:`RegRemap`
             @endrst
             */
            struct Shift {
                std::vector<std::string> removed;                           //!< the registers of a role the other layout has no register for
                std::vector<std::pair<std::string, std::string>> moves;     //!< each role's register in 'from' and in 'to', where they differ
            };

            /**
             * @brief
             @rst
             How a draw bound in layout 'from' is moved by position onto layout 'to', role by role (diffuse, light map,
             normal map): a role's register in 'from' moves to its register in 'to', and one 'to' has no register for is
             removed. Onto a plain layout a normal-map draw loses its normal map and moves down; onto a normal-map layout a
             plain draw moves up, with a 'from' that names where the plain draw keeps a normal map, if anywhere
             @endrst
             *
             * @param from The layout the draw is bound in, eg. ``fixLibraryRoles(true)``
             * @param to The layout to move it onto, eg. ``fixLibraryRoles(false)``
             */
            static Shift shift(const Roles& from, const Roles& to);

            /**
             * @brief
             @rst
             The texture role a resource's NAME says -- ``"normalmap"``, ``"lightmap"`` or ``"diffuse"``, in that precedence
             (the same tests as #byName) -- or none
             @endrst
             */
            static std::optional<std::string> roleOf(const std::string& resource);

            /**
             * @brief
             @rst
             How a draw's textures are bound, read off its first binding at each register :raw-html:`<br />` :raw-html:`<br />`

             The normal-map layout where it binds a register only that layout has (``ps-t2``) or names a role where only that
             layout puts it (a diffuse at ``ps-t1``); the plain one where it names a role where only the plain layout puts it;
             else 'normalMapByDefault'. With 'unreadSaysNothing', a binding whose name says a texture neither layout reads
             -- a metal map or a shadow ramp, which an older GIMI export binds at ``ps-t2`` / ``ps-t3`` -- says nothing of
             the layout; without it, every binding at a register only the normal-map layout has says that layout, whatever
             it is named (a mod may name its textures one role off: a normal map called a diffuse, a light map called a
             shadow). The names can be believed (:cpp:member:`Reading::named`) where every binding names
             one role and no two the same. A register is read stripped and without regard to case, as 3DMigoto reads it,
             and :cpp:member:`Reading::regs` holds it so
             @endrst
             *
             * @param bindings Each register the draw binds and the resource its first binding there names, eg. ``("ps-t0", "ResourceBodyDiffuse")``
             * @param normalMapByDefault The layout where the bindings do not say
             * @param unreadSaysNothing Whether a binding named as a metal map or a shadow ramp says nothing of the layout. **Default**: ``true``
             */
            static Reading read(const std::vector<std::pair<std::string, std::string>>& bindings, bool normalMapByDefault,
                                bool unreadSaysNothing = true);

            /**
             * @brief
             @rst
             How mod object 'obj' binds its textures, read off collected rows (:cpp:func:`GraphCollect::rowsOf`): its first
             binding at each of 'regs', the resource it names, handed to #read :raw-html:`<br />` :raw-html:`<br />`
             An object that binds none of 'regs' (an empty :cpp:member:`Reading::regs`) is read as #read reads no
             bindings -- 'normalMapByDefault', no names to believe; a caller whose object draws with another's textures
             reads that one instead :raw-html:`<br />` :raw-html:`<br />`

             A binding of a resource in 'placedRoles' -- one the fix PLACED on the object, a game file it filled in or a
             recolour by texture hash, rather than one of the mod's own -- is left out, and read only where the object binds
             nothing of its own: then as the role 'placedRoles' gives it (a placed diffuse at ``ps-t1`` says the normal-map
             layout, at ``ps-t0`` the plain one; an empty role says nothing). And an object that calls ``NNFix`` itself and
             no ``ORFix`` is on the plain layout whatever it binds: ``NNFix`` reads only ``ps-t0`` and ``ps-t1`` :raw-html:`<br />` :raw-html:`<br />`

             An object that binds none of 'regs' and draws with another's textures names that one as its 'donor': it is
             then read as the donor is, with the donor's own default layout
             @endrst
             *
             * @param rows The rows, eg. a collect's with conditions
             * @param obj The mod object whose rows are read
             * @param regs The texture registers, in order, eg. ``{"ps-t0", "ps-t1", "ps-t2"}``
             * @param normalMapByDefault The layout where the bindings do not say
             * @param placedRoles The role of each resource placed on the object (``"normalmap"``, ``"diffuse"``,
             *     ``"lightmap"`` or empty), by name. **Default**: none
             * @param donor The mod object whose textures 'obj' draws with when it binds none of its own, or
             *     ``std::nullopt`` for none. **Default**: ``std::nullopt``
             * @param donorNormalMapByDefault The layout where the donor's bindings do not say, or ``std::nullopt`` for
             *     'normalMapByDefault'. **Default**: ``std::nullopt``
             * @param unreadSaysNothing Whether a binding named as a metal map or a shadow ramp says nothing of the layout
             *     (see #read). **Default**: ``true``
             */
            static Reading readRows(const std::vector<GraphCollectRow<>>& rows, const std::pair<std::string, std::string>& obj,
                                    const std::vector<std::string>& regs, bool normalMapByDefault,
                                    const std::unordered_map<std::string, std::string>& placedRoles = {},
                                    const std::optional<std::pair<std::string, std::string>>& donor = std::nullopt,
                                    std::optional<bool> donorNormalMapByDefault = std::nullopt, bool unreadSaysNothing = true);

            /**
             * @brief
             @rst
             The :cpp:class:`RegRemap` rules that send every occurence of 'fromRegs' to the register
             'roles' gives its NAME's role, leaving a value that names none exactly where it is
             :raw-html:`<br />` :raw-html:`<br />`

             The checks are made mutually exclusive rather than taken raw: a
             :cpp:class:`RegRemap` sends a `KVP`_ to EVERY destination whose check passes, and a
             fix's own generated names can compose two roles (a diffuse edited as a light map is
             ``<obj>Diffuse<target>LightMapRemapTex``), which would otherwise land on two registers.
             Precedence: normal map, then light map, then diffuse
             @endrst
             *
             * @param roles Which register each role belongs on -- see \ref fixLibraryRoles
             * @param fromRegs The registers a mod may have bound, all of which are considered
             */
            static std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>> byName(
                const Roles& roles, const std::vector<std::string>& fromRegs);

            /**
             * @brief
             @rst
             The :cpp:class:`RegRemove` keys that drop a NORMAL MAP wherever it is bound -- for a
             target layout that has no slot for one :raw-html:`<br />` :raw-html:`<br />`

             By name rather than by position, for the same reason as \\ref byName: a mod written in
             the game's own order does not keep its normal map at ``ps-t0``
             @endrst
             *
             * @param fromRegs The registers a mod may have bound
             */
            static std::vector<std::pair<std::string, std::optional<RegRemove<>::RemoveKeyCheck>>> removeNormalMap(
                const std::vector<std::string>& fromRegs);
    };
}

#endif
