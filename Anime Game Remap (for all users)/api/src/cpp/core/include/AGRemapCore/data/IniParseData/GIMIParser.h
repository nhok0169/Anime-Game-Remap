#ifndef AGRemapCore_GIMIParser_H
#define AGRemapCore_GIMIParser_H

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

#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollectRow.h"
#include "AGRemapCore/data/IniParseData/TemplateParser.h"


namespace AGRemapCore {
    class IniFile;

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`~AGRemapCore::TemplateParser`

     The parser of a GI (GIMI) mod: a :cpp:class:`~AGRemapCore::TemplateParser` -- its objects, classifier and list of edits -- with
     what only a GI mod has to answer: whether a ``.ini`` binds some of a character's mesh (#meshKeys, #bindsMesh). :cpp:func:`GIMIClassicParser::parser` and
     :cpp:func:`GIMIClassicParser::componentParser` build one
     @endrst
     */
    class GIMIParser: public TemplateParser {
        public:
            using TemplateParser::TemplateParser;

            /**
             * @brief
             @rst
             The keys whose lines bind a GI mesh (#bindsMesh): its vertex
             buffers (``vb0``, ``vb1``, ``vb2`` -- a skin's ``vb2`` is its texcoord or blend), its ``ib``, a draw
             (:cpp:member:`IniKeywords::DrawCommands`) and the textures of a slot (:cpp:func:`TexRegLayout::registers`, and the register past
             them, ``ps-t<registers().size()>``, which a mod may write)
             @endrst
             */
            static const std::vector<std::string>& meshKeys();

            /**
             * @brief
             @rst
             Whether any of the mod objects 'objs' has a row of 'rows' at one of the #meshKeys: the mod binds some of
             the character's mesh -- a buffer, an ``ib``, a draw or a texture of a slot
             @endrst
             *
             * @param rows The rows a collect filed, eg. :cpp:func:`IniParseData::collected` of ``IniParseRows::Objs``
             * @param objs The mod objects of the mesh: the drawn objects and the buffers
             *
             * @return Whether any of them binds a #meshKeys key
             */
            static bool bindsMesh(const std::vector<GraphCollectRow<>>& rows, const std::vector<ModObj>& objs);

            /**
             * @brief
             @rst
             The hash type that names each of a GI mesh's shared objects on its own, in order: ``ib`` the shared draw
             call (:cpp:member:`GIMISteps::IbObj`), ``blend_vb``, ``position_vb`` and ``texcoord_vb`` its buffers, and
             ``draw_vb`` its ``VertexLimitRaise`` section (:cpp:member:`GIMISteps::OtherObj`) -- the keys of the hash
             data table (:cpp:func:`Data::getHashDataRows`) and the object kind each one is filed as
             @endrst
             *
             * @return ``(hash type, object kind)`` pairs, eg. ``("position_vb", "position")``
             */
            static const std::vector<std::pair<std::string, std::string>>& hashObjects();

            /**
             * @brief
             @rst
             The hash type of a GI mesh's index buffer, ``ib``: the key of its row in the hash data table
             (:cpp:func:`Data::getHashDataRows`), and the first of #hashObjects
             @endrst
             */
            static const std::string& ibHashKey();

            /**
             * @brief
             @rst
             The hash type of a GI character's face diffuse, ``tex_face_diffuse``: the key of its row in the hash data
             table (:cpp:func:`Data::getHashDataRows`). A fix swaps the face's registers by it
             @endrst
             */
            static const std::string& faceDiffuseHashKey();
    };
}

#endif
