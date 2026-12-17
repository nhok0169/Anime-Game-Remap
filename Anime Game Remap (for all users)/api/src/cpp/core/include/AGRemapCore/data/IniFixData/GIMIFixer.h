#ifndef AGRemapCore_GIMIFixer_H
#define AGRemapCore_GIMIFixer_H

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

#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/data/IniFixData/TemplateFixer.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollectRow.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`~AGRemapCore::TemplateFixer`

     The fixer of a GI (GIMI) mod: a :cpp:class:`~AGRemapCore::TemplateFixer` -- its list of edits over the parser's graphs -- with
     what only GI's shaders and fix libraries ask of a fix: whether a ``run =`` calls ``ORFix`` / ``NNFix``
     (#isFixLibraryCall), GIMI's old reflection keys (#reflectionKeys), the face shader's two registers and whether a
     mod's face is in the older order (#faceLightMapReg, #faceDiffuseReg, #faceMoves), and the `TexFx`_ guard of a draw
     the fix leaves to the game (#texFxGuardSection). :cpp:func:`GIMIClassicFixer::fixer` builds one
     @endrst
     */
    class GIMIFixer: public TemplateFixer {
        public:
            using TemplateFixer::TemplateFixer;

            /**
             * @brief
             @rst
             Whether a ``run =`` value calls one of the fix libraries every remapped draw re-issues --
             :cpp:member:`IniKeywords::ORFixPath` or :cpp:member:`IniKeywords::NNFixPath` -- matched
             case-insensitively, as 3dmigoto matches a command list's path
             @endrst
             *
             * @param value The ``run =`` value
             */
            static bool isFixLibraryCall(const std::string& value);

            /**
             * @brief
             @rst
             The keys of GIMI's old reflection support: ``$CharacterIB`` and ``ResourceRef<Obj><Role>``, for each of the
             ``Head`` / ``Body`` / ``Dress`` / ``Extra`` objects and the ``Diffuse`` / ``LightMap`` / ``NormalMap`` roles. A
             pre-ORFix mod writes them beside an object's bindings for a global shader regex of its own, and they name the
             SOURCE's objects, so a remapped section carried with them aims that shader at the wrong draws: every remap
             removes them
             @endrst
             */
            static std::vector<std::string> reflectionKeys();

            /**
             * @brief Where GI 6.x's face shader reads a face's light map, ``ps-t0`` -- and where a face in the older order
             * binds its diffuse (#faceMoves). A register of the face shader, not of the fix libraries' layout (a face draw
             * calls no fix library)
             */
            static std::string faceLightMapReg();

            /**
             * @brief Where GI 6.x's face shader reads a face's diffuse, ``ps-t1`` -- the register #faceMoves swaps with
             * #faceLightMapReg for a face in the older order. A register of the face shader, as #faceLightMapReg is
             */
            static std::string faceDiffuseReg();

            /**
             * @brief
             @rst
             Whether a mod's face is in GI's older order, its diffuse at ``ps-t0`` where GI 6.x reads the face's light map,
             so the fix swaps ``ps-t0`` with ``faceReg`` -- the face binds a diffuse at ``ps-t0`` (by its resource's name), or
             binds nothing at ``faceReg`` (an older face of one texture). A face already in the 6.x order (its light map at
             ``ps-t0``, its diffuse at ``faceReg``) stays, and so does a face with nothing at ``ps-t0`` or a ``faceReg`` that is
             empty or ``ps-t0``
             @endrst

             \param rows    What a collect filed for the mod's objects (:cpp:class:`GraphCollect`)
             \param face    The face's mod object
             \param faceReg Where the target reads the face's diffuse
             */
            static bool faceMoves(const std::vector<GraphCollectRow<>>& rows, const std::pair<std::string, std::string>& face,
                                  const std::string& faceReg);

            /**
             * @brief
             @rst
             The text of a `section`_ that withdraws a `TexFx`_ request for one draw the fix leaves
             to the game: ``$\TexFx\use_default_shader = -1`` on that draw's ``hash`` and
             ``match_first_index``
             @endrst
             *
             * @param name The `section`_'s name
             * @param hash The draw's ``hash``
             * @param firstIndex The draw's ``match_first_index``
             */
            static std::string texFxGuardSection(const std::string& name, const std::string& hash, const std::string& firstIndex);

            /**
             * @brief
             @rst
             The lines of the `section`_ :cpp:func:`texFxGuardSection` writes: ``hash``, ``match_first_index`` and
             ``$\TexFx\use_default_shader = -1``
             @endrst
             *
             * @param hash The draw's ``hash``
             * @param firstIndex The draw's ``match_first_index``
             */
            static KVPs texFxGuardKeys(const std::string& hash, const std::string& firstIndex);
    };
}

#endif
