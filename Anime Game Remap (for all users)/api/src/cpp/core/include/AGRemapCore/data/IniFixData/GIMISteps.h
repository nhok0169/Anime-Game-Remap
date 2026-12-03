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

#ifndef AGRemapCore_GIMISteps_H
#define AGRemapCore_GIMISteps_H

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/data/IniFixData/TemplateFixer.h"


namespace AGRemapCore {
    class IniParseData;

    /**
     * @brief
     @rst
     What a GI parser files for its fixer to read: the records and the parse-data variables
     (:cpp:func:`IniParseData::variables`) they are filed in, and the one step that declares what they reference,
     :cpp:func:`declareDownloads`. :cpp:class:`GIMIClassicParser` files them, and :cpp:class:`GIMIClassicFixer` and
     :cpp:func:`makeGIMIComponentFixer` read them
     @endrst
     */
    class GIMISteps {
        public:
            using Step = BaseIniGraphGroupEdit<std::string, std::string>;

            /**
             * @brief
             @rst
             One of the game's own files a mod may leave out, which the parser references where it does (``RemapDL``) and
             :cpp:func:`declareDownloads` declares and fetches
             @endrst
             */
            struct Download {
                std::pair<std::string, std::string> obj;          //!< the mod object referencing it, eg. ``("", "head")``
                std::string reg;                                  //!< the register it is bound at
                std::string name;                                 //!< its name, eg. ``"HeadDiffuse"``: its graph is ``(IniGraphModObjKeywords::Download, name)``
                std::string resource;                             //!< the ``[Resource...RemapDL]`` `section`_ naming it
                std::vector<std::pair<std::string, std::string>> keys;  //!< that `section`_'s `KVPs`_ besides ``filename``
                std::string file;                                 //!< its file, relative to the ``.ini``
                std::string url;                                  //!< where it is downloaded from
            };

            /**
             * @brief
             @rst
             The parse-data variable (:cpp:func:`IniParseData::variables`) a parser files the downloads it references
             in, in the order their resources are declared: a ``std::vector`` of :cpp:struct:`Download`
             @endrst
             */
            static inline const std::string DownloadsVar = "downloads";

            /**
             * @brief
             @rst
             A `section`_ naming one of the mod's own files that no `section`_ of the ``.ini`` declares -- a texture a
             sibling ``.ini`` names, which the parser binds -- and :cpp:func:`declareDownloads` declares after the
             downloads. Its name carries ``RemapRef``, so an undo keeps the file
             @endrst
             */
            struct Ref {
                std::string name;                                       //!< the `section`_'s name: its graph is ``(IniGraphModObjKeywords::Download, name)``
                std::vector<std::pair<std::string, std::string>> keys;  //!< its `KVPs`_, ``filename`` included
            };

            /**
             * @brief
             @rst
             The parse-data variable a parser files the :cpp:struct:`Ref`\ s it binds in, in the order they are declared:
             a ``std::vector`` of :cpp:struct:`Ref`
             @endrst
             */
            static inline const std::string RefsVar = "refs";

            /**
             * @brief
             @rst
             A recolour the parser binds: a ``this =`` override of one of the character's textures, bound on the
             object that draws it, at the register its download would be bound at
             @endrst
             */
            struct Recolour {
                std::pair<std::string, std::string> obj;    //!< the mod object drawing the texture, eg. ``("", "head")``
                std::string reg;                            //!< the register it is bound at
                std::string resource;                       //!< the resource bound there
                std::string condition;                      //!< the override's own ``if`` blocks, as one condition; empty: always
            };

            /**
             * @brief
             @rst
             The parse-data variable a parser files the :cpp:struct:`Recolour`\ s it binds in, in the order they are
             bound: a ``std::vector`` of :cpp:struct:`Recolour`
             @endrst
             */
            static inline const std::string RecoloursVar = "recolours";

            /**
             * @brief
             @rst
             An object a mod draws from a sibling ``.ini`` of its folder, which the file binding the character's
             buffers adopts: the sibling's `section`_ for it, and every `section`_ that reaches through ``run =``,
             copied into the object's graph after the ``.ini`` is classified
             @endrst
             */
            struct Adoption {
                std::string obj;        //!< the object, eg. ``"dress"``
                std::string root;       //!< the sibling's `section`_ for it
                std::string sibling;    //!< the sibling ``.ini``'s path
                std::string component;  //!< the object's component, for a skin of several (:cpp:func:`GIMIClassicParser::componentParser`); empty for a classic character
            };

            /**
             * @brief
             @rst
             The parse-data variable a parser files the :cpp:struct:`Adoption`\ s of the ``.ini`` in: a
             ``std::vector`` of :cpp:struct:`Adoption`
             @endrst
             */
            static inline const std::string AdoptedVar = "adopted";

            /**
             * @brief
             @rst
             The parse-data variable a parser files the objects of the ``.ini`` a sibling adopts in -- the objects it
             leaves out of its own classification, so they are drawn once: a ``std::vector`` of object names
             @endrst
             */
            static inline const std::string GivenAwayVar = "givenAway";

            /**
             * @brief
             @rst
             The names a GI parser gives the objects every GI character shares, each identified by a hash of its own
             with no ``match_first_index``: the shared draw call's index buffer, the blend, position and texcoord
             buffers, the ``VertexLimitRaise`` `section`_ (``other``) and the face's own diffuse (``face``). A skin of
             several components names its buffers the same way, under each component's name
             @endrst
             */
            static inline const std::string IbObj = "ib";
            static inline const std::string BlendObj = "blend";         //!< See :cpp:member:`IbObj`
            static inline const std::string PositionObj = "position";   //!< See :cpp:member:`IbObj`
            static inline const std::string TexcoordObj = "texcoord";   //!< See :cpp:member:`IbObj`
            static inline const std::string OtherObj = "other";         //!< See :cpp:member:`IbObj`
            static inline const std::string FaceObj = "face";           //!< See :cpp:member:`IbObj`

            /**
             * @brief
             @rst
             The objects of a GI character's mesh buffers, in order: :cpp:member:`IbObj`, :cpp:member:`BlendObj`,
             :cpp:member:`PositionObj`, :cpp:member:`TexcoordObj`
             @endrst
             */
            static inline const std::vector<std::string> BufferObjs = {IbObj, BlendObj, PositionObj, TexcoordObj};

            /**
             * @brief
             @rst
             Every object a GI character shares, each named by a hash of its own, in order: the :cpp:member:`BufferObjs`, then :cpp:member:`OtherObj`
             and :cpp:member:`FaceObj`
             @endrst
             */
            static inline const std::vector<std::string> SharedObjs = {IbObj, BlendObj, PositionObj, TexcoordObj,
                                                                       OtherObj, FaceObj};

            /**
             * @brief
             @rst
             The `KVPs`_ of the resource `section`_ named 'resource' that the parser referenced for the fix to declare --
             a :cpp:struct:`Download` (``filename`` first) or a :cpp:struct:`Ref` -- or ``std::nullopt`` when it
             referenced none of that name. For a reading that runs before :cpp:func:`declareDownloads` declares them
             @endrst
             */
            static std::optional<std::vector<std::pair<std::string, std::string>>> parsedResource(
                const IniParseData& data, const std::string& resource);

            GIMISteps() = delete;

            /**
             * @brief
             @rst
             ``declareDownloads``: each game file 'fixer''s parser referenced (:cpp:member:`DownloadsVar`) declared as
             its ``[Resource...RemapDL]`` `section`_ and fetched -- a :cpp:class:`ResRegCollect` and a
             :cpp:class:`FileDownloadCreate` per file -- then each of the mod's files it bound that the ``.ini`` does not
             declare (:cpp:member:`RefsVar`), a :cpp:class:`GraphCreate` of its `section`_. Each `section`_ is filed under
             ``(IniGraphModObjKeywords::Download, <its name>)`` in group 0, so every ``.ini`` the fix writes that references
             it declares it too. First in a fixer's list, before anything renames or splits the objects. The step and its
             edits are owned by 'fixer'
             @endrst
             */
            static Step* declareDownloads(TemplateFixer& fixer);
    };
}

#endif
