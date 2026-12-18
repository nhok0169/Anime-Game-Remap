#ifndef AGRemapCore_DownloadTools_H
#define AGRemapCore_DownloadTools_H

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

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/model/Version.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseDownloadData.h"
#include "AGRemapCore/model/strategies/iniParsers/MigotoParser.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     The parts of a character's downloads that are the same for **every** character
     :raw-html:`<br />` :raw-html:`<br />`

     Almost every character needs downloads -- the default `blend`_/position/texcoord buffers and
     head/body textures a mod may be missing -- and before this existed, all of it was spelled out
     again per parser: the GitHub base URL, the :cpp:class:`DownloadData::DownloadConfig`, the
     ``RemapDL`` naming, the resource `KVPs`_ and the ``std::unique_ptr`` bookkeeping. That is a lot
     of identical code to get subtly wrong forty times over :raw-html:`<br />` :raw-html:`<br />`

     What is deliberately **not** here is anything a character actually chooses: which mod objects
     have downloads, which register each hangs off, the strides, and the file names. Those live in
     the character's own ``<Name>Parser.cpp``, which is where somebody adding a character will be
     looking
     @endrst
     */
    class DownloadTools {
        public:
            /**
             * @brief
             @rst
             The **concrete** download class. :cpp:class:`IniParseDownloadData` is the abstract base
             and has no ``DownloadConfig`` of its own, which is a trap worth spelling out once here
             rather than rediscovering per parser
             @endrst
             */
            using Download = DownloadData<>;

            /**
             * @brief The mod object a download is registered against
             */
            using ModObj = MigotoParser<>::ModObj;

            /**
             * @brief The per-mod-object, per-register download map \ref DownloadStore fills in
             */
            using Downloads = MigotoParser<>::Downloads;

            /**
             * @brief A resource `section`_'s `KVPs`_ -- ``type``/``stride``/``format`` and friends
             */
            using KVPs = std::vector<std::pair<std::string, std::string>>;

            DownloadTools() = delete;

            /**
             * @brief
             @rst
             Where every downloadable default part is published -- the same location as the
             `Python`_ package's ``GithubDownloadFolder`` (``data/FileDownloadData.py``)
             :raw-html:`<br />` :raw-html:`<br />`

             The environment variable ``AGREMAP_DOWNLOAD_FOLDER``, when set, replaces it for the
             whole run, eg. ``file:///C:/Anime-Game-Remap/Data/Mod%20Downloads`` to fetch from a
             local checkout
             @endrst
             */
            static const std::string& downloadFolder();

            /**
             * @brief
             @rst
             One row out of :cpp:class:`VertexCountData`, by its ``(version, mod name, component)``
             key :raw-html:`<br />` :raw-html:`<br />`

             ``VertexCountData.h`` exposes only the raw row list -- there is no lookup helper -- so
             this is a small scan over it
             @endrst
             *
             * @param version The game version the row is keyed under, eg. ``"4.0"``
             * @param modName The name of the mod type, eg. ``"Amber"``
             * @param component The component the count belongs to, usually ``""``
             *
             * @return The vertex count, or ``0`` when there is no such row -- which produces a
             *      visibly wrong ``draw = 0,0`` rather than a silently plausible one
             */
            static long long vertexCountOf(const std::string& version, const std::string& modName,
                                            const std::string& component);

            /**
             * @brief
             @rst
             The ``.ini``-domain customization points every download shares -- the plain-``std::string``
             counterpart of what the `pybind11`_ layer supplies for its own ``py::object``
             instantiation. ``filename`` is the register naming a resource's file, and both
             conversions are the identity because ``K`` and ``V`` already *are* ``std::string`` here
             @endrst
             */
            static Download::DownloadConfig makeConfig();

            /**
             * @brief
             @rst
             One downloadable part :raw-html:`<br />` :raw-html:`<br />`

             .. note::
                'fixedName' is what the file is saved as locally, and must carry
                :cpp:member:`IniKeywords::RemapDL` -- that is how the remover later recognises a
                file this software downloaded rather than one the modder shipped. Build it with
                \ref fixedFileName rather than by hand
             @endrst
             *
             * @param name The name for the kind of download, folded into the resource `section`_'s name
             * @param urlPath The path under \ref downloadFolder, eg. ``"GI/Amber/4_0/AmberBlend.buf"``
             * @param fixedName What the downloaded file is saved as locally
             * @param resourceKVPs The `KVPs`_ of the resource `section`_ this creates. **Default**: none
             * @param downloadRefKVPs The `KVPs`_ written after the reference to this download. **Default**: none
             * @param refToSection
             @rst
             Whether the download is referenced once from the top of each root `section`_ the
             register does not fully cover, instead of from every part missing it :raw-html:`<br />` :raw-html:`<br />`

             This is the download-side spelling of
             :cpp:enumerator:`RegFillMissingMode::TopdownCover`, and both end up asking
             :cpp:func:`IniSectionGraph::rootsAreFullyCovered`.

             .. warning::
                :cpp:func:`DownloadData::addToSection` does **not** write ``downloadRefKVPs`` --
                only :cpp:func:`DownloadData::addToPart` does. A download that needs them must
                stay per-part.

             **Default**: ``false``
             @endrst
             */
            static std::unique_ptr<Download> make(const std::string& name, const std::string& urlPath,
                                                   const std::string& fixedName, KVPs resourceKVPs = {},
                                                   KVPs downloadRefKVPs = {}, bool refToSection = false);

            /**
             * @brief
             @rst
             ``<prefix><kind><RemapDL><ext>`` -- eg. ``"AmberBlendRemapDL.buf"``
             @endrst
             *
             * @param prefix The character's own file prefix, eg. ``"Amber"``
             * @param kind What the file holds, eg. ``"Blend"``
             * @param ext The file extension, **including** the dot
             */
            static std::string fixedFileName(const std::string& prefix, const std::string& kind,
                                              const std::string& ext);

            /**
             * @brief
             @rst
             ``<modName><RemapDL><thing><.ini stem>`` -- the name of a file a fix writes for ONE ``.ini`` file: two
             ``.ini`` files in one folder writing the same name would have an undo of one delete the other's. The stem
             keeps letters, digits, ``_`` and every non-ASCII character (a stem in another script must not collapse to
             nothing)
             @endrst
             *
             * @param modName The mod the fix is for, eg. ``"MiyabiBlossomDress"``
             * @param thing What the file holds, eg. ``"Diffuse"``
             * @param iniFile The ``.ini`` file's path
             */
            static std::string perIniName(const std::string& modName, const std::string& thing, const std::string& iniFile);

            /**
             * @brief
             @rst
             ``GI/<charFolder>/<versionFolder>/<prefix><kind><ext>`` -- the path under
             \ref downloadFolder a download is fetched from :raw-html:`<br />` :raw-html:`<br />`

             .. note::
                'charFolder' and 'prefix' are **separate arguments on purpose**, and composing one
                from the other is the mistake to avoid: ``Raiden/`` holds ``RaidenShogun``-prefixed
                files, and ``AyakaSpringbloom/4_0`` uses a different prefix from the same
                character's ``5_4``. See CreatingRemaps' "The download assets"
             @endrst
             */
            static std::string urlPath(const std::string& charFolder, const std::string& versionFolder,
                                        const std::string& prefix, const std::string& kind,
                                        const std::string& ext);

            /**
             * @brief
             @rst
             ``<game>/<charFolder>/<versionFolder>/<prefix><kind><ext>`` -- the six-argument form
             with the game folder spelled out. The five-argument form is this with ``"GI"``; a WuWa
             download passes ``"WuWa"`` (eg. ``WuWa/Sanhua/2_5/SanhuaTexture89ba19a1.dds`` -- a WWMI
             character's textures are filed by the hash the game binds them under, so 'kind' is
             ``"Texture" + hash`` there)
             @endrst
             */
            static std::string urlPath(const std::string& game, const std::string& charFolder,
                                        const std::string& versionFolder, const std::string& prefix,
                                        const std::string& kind, const std::string& ext);

            /**
             * @brief
             @rst
             The folder a game version's downloads are filed in: the version with its dots as underscores, eg.
             ``3_7`` for ``3.7`` -- so a download's folder is read off the version of the asset row it comes from
             (a texture's :cpp:class:`Hashes` row, say) rather than written out
             @endrst
             *
             * @param version The game version
             */
            static std::string versionFolder(const Version& version);

            /**
             * @brief The whole URL of a download: \ref downloadFolder, then \ref urlPath's six-argument form
             */
            static std::string url(const std::string& game, const std::string& charFolder,
                                   const std::string& versionFolder, const std::string& prefix,
                                   const std::string& kind, const std::string& ext);

            /**
             * @brief A plain buffer resource's `KVPs`_ -- ``type = Buffer`` and the given stride
             *
             * @param stride The byte size of one vertex in the buffer
             */
            static KVPs bufResourceKVPs(int stride);

            /**
             * @brief An index buffer resource's `KVPs`_ -- ``type = Buffer`` and a 32-bit uint format
             */
            static KVPs ibResourceKVPs();

    };


    /**
     * @brief
     @rst
     Owns the :cpp:class:`DownloadData` objects a parser hands out by pointer
     :raw-html:`<br />` :raw-html:`<br />`

     :cpp:member:`MigotoParser::downloads` holds **borrowed** pointers, so something has to keep the
     objects alive for exactly as long as the parser. Hold one of these as a parser member,
     declared **before** anything that reads ``downloads``, and add through it
     @endrst
     */
    class DownloadStore {
        public:
            using Download = DownloadTools::Download;
            using ModObj = DownloadTools::ModObj;
            using Downloads = DownloadTools::Downloads;

            /**
             * @brief Registers 'download' under ('modObj', 'reg') in 'downloads', and keeps it alive here
             *
             * @param downloads The parser's own borrowed-pointer map
             * @param modObj The mod object whose graph references this download
             * @param reg The register the download is referenced from, eg. ``"ps-t0"``
             * @param download The download to register -- ownership moves here
             */
            void add(Downloads& downloads, const ModObj& modObj, const std::string& reg,
                      std::unique_ptr<Download> download);

        private:
            std::vector<std::unique_ptr<Download>> owned_;
    };
}

#endif
