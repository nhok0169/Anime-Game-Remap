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

#ifndef AGRemapCore_GIMIParseSteps_H
#define AGRemapCore_GIMIParseSteps_H

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/BaseIniGraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseBuilder.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     The steps of a GIMI character's PARSER, one function per step -- the parser counterpart of :cpp:class:`GIMISteps`
     :raw-html:`<br />` :raw-html:`<br />`

     A character's parser sorts the ``.ini``'s `sections`_ into its objects by their hashes (its drawn objects share
     one ``ib`` hash and are told apart by ``match_first_index``; ``blend`` / ``position`` / ``texcoord`` / ``ib`` /
     ``other`` / ``face`` each have a hash of their own), and then runs the list its row returns, eg. Amber's:

     .. code-block:: cpp

        using P = GIMIParseSteps;
        P::StandardFiles amber{ModTypeId::Amber, "Amber", "4_0", "Amber", {"head", "body"}, 12};
        const P::Files files = P::standardDownloads(amber);

        return P::parser(amber.modTypeId, amber.drawnObjs, [files](P::Run& run) {
            return P::Steps{
                P::readRecolours(run, files),
                P::readAdoptions(run),
                P::adopt(run),
                P::chooseDownloads(run, files),
                P::fillDownloads(run),
                P::bindRecolours(run),
                P::declareRefs(run),
                P::recolourDraw(run),
            };
        });

     A step that DECIDES something reads the ``.ini`` and files a record in the parse data
     (:cpp:func:`IniParseData::variables`): it is a :cpp:class:`GraphVarApply`. A step that EDITS the graphs builds
     the library's edits from those records -- :cpp:class:`RegFillMissing`, :cpp:class:`RegIfTemplateAdd`,
     :cpp:class:`RegRemove`, :cpp:class:`GraphCreate` -- when it runs. The records are what the fixer reads
     (:cpp:class:`GIMISteps`): ``DownloadsVar``, ``RefsVar``, ``CarriedVar``, ``RecoloursVar``, ``AdoptedVar``,
     ``GivenAwayVar``, and this class's #FilesVar and #RecolourOnlyVar
     @endrst
     */
    class GIMIParseSteps {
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
                std::string reg;            //!< the register it is referenced at, eg. ``"ps-t0"``, ``"ib"``, ``"vb0"``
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
                 * @brief Its path under the download folder: ``GI/<folder>/<version>/<prefix><file><ext>``
                 */
                std::string urlPath() const;

                /**
                 * @brief The name it is saved under in the mod's folder
                 */
                std::string fixedName() const;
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
             What :cpp:func:`standardDownloads` builds a character's table from: where its files are published, which
             objects it draws, and the few ways a character's files differ from the usual set
             @endrst
             */
            struct StandardFiles {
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
            };

            /**
             * @brief
             @rst
             The usual table: per drawn object its normal map (where #ObjRegs names one), diffuse, light map and index
             buffer; then the face diffuse; then the blend, position and texcoord buffers -- in the order the fix
             declares them
             @endrst
             */
            static Files standardDownloads(const StandardFiles& standard);

            /**
             * @brief The file of 'files' for (obj, reg), or ``nullptr``
             */
            static File* find(Files& files, const std::string& obj, const std::string& reg);

            /**
             * @brief Removes from 'files' the file of (obj, reg), or every file of 'obj' when 'reg' is empty
             */
            static void drop(Files& files, const std::string& obj, const std::string& reg = "");

            /**
             * @brief
             @rst
             The parse-data variable :cpp:func:`chooseDownloads` files the :cpp:struct:`File`\ s this parse references
             in, for :cpp:func:`fillDownloads`
             @endrst
             */
            static inline const std::string FilesVar = "files";

            /**
             * @brief
             @rst
             The parse-data variable (a ``bool``) :cpp:func:`chooseDownloads` files whether the ``.ini`` is a RECOLOUR in:
             it overrides textures of the character and draws none of its mesh, so the downloads ARE the mesh it draws
             @endrst
             */
            static inline const std::string RecolourOnlyVar = "recolourOnly";

            class Parser;

            /**
             * @brief
             @rst
             What the steps of one parser are built for: the parser they run in, the character it parses and the
             objects it draws. One per parser, which owns it
             @endrst
             */
            struct Run {
                Run(Parser& parser, ModTypeId modTypeId, std::vector<std::string> drawnObjs, long long vertexCount):
                    parser(parser), modTypeId(modTypeId), drawnObjs(std::move(drawnObjs)), vertexCount(vertexCount) {}

                Run(const Run&) = delete;
                Run& operator=(const Run&) = delete;

                Parser& parser;
                ModTypeId modTypeId;
                std::vector<std::string> drawnObjs;
                long long vertexCount;               //!< the game model's vertex count
            };

            GIMIParseSteps() = delete;

            /**
             * @brief
             @rst
             A parser factory for a character drawing 'drawnObjs' (lowercase, in the order the game draws them),
             whose parser classifies the ``.ini`` and then runs the list 'steps' builds for it
             @endrst
             */
            static IniParseBuilder::Factory parser(ModTypeId modTypeId, std::vector<std::string> drawnObjs,
                                                   std::function<Steps(Run& run)> steps);

            /**
             * @brief Keeps 'object' alive as long as the parser 'run' is for -- eg. the `Python`_ objects of a list built in `Python`_
             */
            static void keepAlive(Run& run, std::shared_ptr<void> object);

            /**
             * @brief
             @rst
             ``readRecolours``: the ``this =`` overrides of the character's own textures, this file's and -- for a
             file that draws the mesh -- its linked ``.ini`` files'. Each override is bound at the register 'files'
             references its texture at, plain or under its own ``if`` blocks (a sibling's toggle is carried under a
             copy of its variable). Files ``RecoloursVar`` and ``CarriedVar``
             @endrst
             */
            static Step* readRecolours(Run& run, Files files);

            /**
             * @brief
             @rst
             ``readAdoptions``: for a file that binds the position buffer, each drawn object it has no `section`_ for
             and a linked ``.ini`` does -- which this file adopts. Files ``AdoptedVar``
             @endrst
             */
            static Step* readAdoptions(Run& run);

            /**
             * @brief
             @rst
             ``adopt``: each adopted object's `sections`_ copied from its ``.ini``, renamed, into the object's graph
             (a :cpp:class:`GraphCreate`)
             @endrst
             */
            static Step* adopt(Run& run);

            /**
             * @brief
             @rst
             ``chooseDownloads``: which of 'files' this parse references -- less a texture a plain recolour replaces,
             an object the mod leaves undrawn, the buffers a sibling binds, and what no state of the mod draws
             without. A file with nothing of the character to remap references none and binds no recolour. Files
             #FilesVar and #RecolourOnlyVar
             @endrst
             */
            static Step* chooseDownloads(Run& run, Files files);

            /**
             * @brief
             @rst
             ``fillDownloads``: each file of #FilesVar referenced where the mod leaves it out (a
             :cpp:class:`RegFillMissing`), and a `section`_ for an object the mod has none for. Files ``DownloadsVar``
             for the fixer to declare and fetch
             @endrst
             */
            static Step* fillDownloads(Run& run);

            /**
             * @brief
             @rst
             ``bindRecolours``: each recolour of ``RecoloursVar`` bound at the top of its object's entry `section`_
             (a :cpp:class:`RegIfTemplateAdd`); a toggled one in place of the download for its register, under its
             ``if`` blocks
             @endrst
             */
            static Step* bindRecolours(Run& run);

            /**
             * @brief
             @rst
             ``declareRefs``: the resources of a linked ``.ini`` the recolours and adoptions name, for the fixer to
             declare as this file's own. Files ``RefsVar``
             @endrst
             */
            static Step* declareRefs(Run& run);

            /**
             * @brief
             @rst
             ``recolourDraw``: for a recolour (#RecolourOnlyVar), the `sections`_ that turn the game's draw off, as a
             mesh mod writes them -- the ``ib`` skipped and the vertex limit raised
             @endrst
             */
            static Step* recolourDraw(Run& run, int positionStride = 40);
    };
}

#endif
