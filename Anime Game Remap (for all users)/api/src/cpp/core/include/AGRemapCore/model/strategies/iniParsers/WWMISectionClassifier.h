#ifndef AGRemapCore_WWMISectionClassifier_H
#define AGRemapCore_WWMISectionClassifier_H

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
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "AGRemapCore/model/iftemplate/IfContentPart.h"
#include "AGRemapCore/model/strategies/iniParsers/GIMISectionClassifier.h"


namespace AGRemapCore {

    class ModType;

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`~AGRemapCore::GIMISectionClassifier`

     Classifies the `sections`_ of a Wuthering Waves (WWMI) mod into the objects of one character, by what each `section`_
     matches :raw-html:`<br />` :raw-html:`<br />`

     * a component: the character's ``vb0`` hash and the component's ``match_first_index`` (her :cpp:class:`Indices` rows)
     * an object a hash names alone: her bone data ``cb4``, her shape keys, a mesh of its own (:cpp:func:`hashOnlyObjects`)
     * a texture role (``(texture, <role>)``): an override of any hash the role has had, in any version
     * a WATCHER (``("", "watch")``): a `section`_ of her ``vb0`` with no ``match_first_index``, which watches the
       character rather than drawing a component
     * any other texture (``(texture, "")``): a ``TextureOverride`` of a hash her tables do not know

     A `section`_ a previous fix wrote (:cpp:func:`IniNamingTools::looksRemapped` over #remapNames) is never a watcher or
     an unknown texture. #classifyPart is the classification, which a parser runs as an object target function
     @endrst
     */
    class WWMISectionClassifier: public GIMISectionClassifier<std::string, std::string> {
        public:
            using Base = GIMISectionClassifier<std::string, std::string>;
            using ContentPart = IfContentPart<std::string, std::string>;

            /**
             * @brief What a classifier of one character is built from: its base tables and its own objects
             */
            struct Setup {
                /**
                 * @brief The objects a hash names alone (:cpp:member:`GIMISectionClassifier::hashKeyOnlyToModObj`)
                 */
                std::unordered_map<std::string, ModObj> hashKeyOnlyToModObj;

                /**
                 * @brief The components, by ``vb0`` and ``match_first_index`` (:cpp:member:`GIMISectionClassifier::indexKeyToModObj`)
                 */
                std::unordered_map<std::string, IndexModObjs> indexKeyToModObj;

                /**
                 * @brief Every ``vb0`` hash the character has had, lowercased (#vb0s)
                 */
                std::unordered_set<std::string> vb0s;

                /**
                 * @brief Every object the classifier files (#objects)
                 */
                std::vector<ModObj> objects;
            };

            /**
             * @brief
             @rst
             The objects of a WWMI character a hash names alone, by hash type: ``cb4`` her bone data (``boneData``), and
             ``shapekey_offsets`` / ``shapekey_scale`` her shape keys (``shapekeyOffsets`` / ``shapekeyScale``). A hash type
             of a mesh of its own (one ending in ``Mesh``, eg. ``blindfoldMesh``) is an object of the same name too
             (#defaultHashOnly)
             @endrst
             *
             * @return Each hash type and its object's name
             */
            static const std::vector<std::pair<std::string, std::string>>& hashOnlyObjects();

            /**
             * @brief The object of a section that watches the character rather than drawing a component: ``("", "watch")``
             *
             * @return The object
             */
            static const ModObj& watchObj();

            /**
             * @brief
             @rst
             The objects a hash names alone for one character: #hashOnlyObjects, then each hash type of a mesh of its own
             (ending in ``Mesh``) her hash rows have, under its own name
             @endrst
             *
             * @param modType The character
             *
             * @return Each hash type and its object's name
             */
            static std::vector<std::pair<std::string, std::string>> defaultHashOnly(const ModType& modType);

            /**
             * @brief
             @rst
             The texture roles of a character at a version: every role of her :cpp:class:`TextureKinds` rows
             (:cpp:func:`ModType::getTextureKinds`)
             @endrst
             *
             * @param modType The character
             * @param version The game version, or ``std::nullopt`` for the newest
             *
             * @return The roles
             */
            static std::vector<std::string> defaultRoles(const ModType& modType, const std::optional<Version>& version = std::nullopt);

            /**
             * @brief
             @rst
             The names a `section`_ of a previous fix of the character carries: her own, then each mod she is fixed to
             (:cpp:func:`ModType::getModsToFix`), sorted
             @endrst
             *
             * @param modType The character
             *
             * @return The names
             */
            static std::vector<std::string> defaultRemapNames(const ModType& modType);

            /**
             * @brief
             @rst
             What a classifier of one character is built from: her components by ``vb0`` and ``match_first_index``, the
             objects of 'hashOnly', and each hash type of hers whose role (:cpp:func:`Hashes::generationOf`) is one of
             'roles' as that role's texture -- over her hash rows of every version
             @endrst
             *
             * @param modType The character
             * @param components Her components, eg. ``component0``
             * @param roles The texture roles to file overrides under
             * @param hashOnly Each hash type an object is named by alone, and the object's name
             *
             * @return The setup
             */
            static Setup setupOf(const ModType& modType, const std::vector<std::string>& components, const std::vector<std::string>& roles,
                                 const std::vector<std::pair<std::string, std::string>>& hashOnly);

            /**
             * @brief Builds the classifier of one character
             *
             * @param modType The character -- her hash and index tables
             * @param version The game version her mods are read at, or ``std::nullopt`` for the newest
             * @param components Her components, eg. ``component0``
             * @param roles The texture roles to file overrides under
             * @param hashOnly Each hash type an object is named by alone, and the object's name
             * @param remapNames The names a `section`_ of a previous fix carries
             */
            WWMISectionClassifier(ModType& modType, std::optional<Version> version, const std::vector<std::string>& components,
                                  const std::vector<std::string>& roles, const std::vector<std::pair<std::string, std::string>>& hashOnly,
                                  std::vector<std::string> remapNames);

            /**
             * @brief
             @rst
             The classifier of one character with her defaults: her slots (:cpp:member:`WWMINames::SlotPrefix` ``0`` ..
             :cpp:func:`ModType::getComponentCount`), 'roles' or else #defaultRoles, #defaultHashOnly and #defaultRemapNames
             @endrst
             *
             * @param modType The character
             * @param version The game version her mods are read at, or ``std::nullopt`` for the newest
             * @param roles The texture roles to file overrides under, or ``std::nullopt`` for #defaultRoles
             *
             * @return The classifier
             */
            static std::unique_ptr<WWMISectionClassifier> buildDefaultClassifier(ModType& modType, std::optional<Version> version = std::nullopt,
                                                                                 std::optional<std::vector<std::string>> roles = std::nullopt);

            /**
             * @brief Every object the classifier files, components first -- the objects of the parser it classifies for
             */
            std::vector<ModObj> objects;

            /**
             * @brief Every ``vb0`` hash the character has had, lowercased
             */
            std::unordered_set<std::string> vb0s;

            /**
             * @brief The names a `section`_ of a previous fix carries
             */
            std::vector<std::string> remapNames;

            /**
             * @brief
             @rst
             The objects one part of a `section`_ belongs to -- see the class's own note. What a parser runs as an object
             target function (the part's ``hash`` values, the `section`_'s ``match_first_index``, the part's `KVPs`_)
             @endrst
             *
             * @param sectionName The name of the `section`_
             * @param section The `section`_
             * @param part The part
             * @param kvps The state of the `KVPs`_ at the part, or ``nullptr`` when the walk tracks none
             *
             * @return The objects
             */
            std::vector<ModObj> classifyPart(const std::string& sectionName, Section* section, const ContentPart* part, const Colouring* kvps) const;

            /**
             * @brief
             @rst
             #classifyPart for any :cpp:class:`GIMISectionClassifier` holding a WWMI character's tables -- for a classifier
             whose tables live elsewhere (the `Python`_ one keeps them as `Python`_ objects)
             @endrst
             *
             * @param classifier The classifier of the components, hash-only objects and texture roles
             * @param vb0s Every ``vb0`` hash the character has had, lowercased
             * @param remapNames The names a `section`_ of a previous fix carries
             * @param sectionName The name of the `section`_
             * @param section The `section`_
             * @param part The part
             * @param kvps The state of the `KVPs`_ at the part, or ``nullptr``
             *
             * @return The objects
             */
            static std::vector<ModObj> classifyPart(const Base& classifier, const std::unordered_set<std::string>& vb0s,
                                                    const std::vector<std::string>& remapNames, const std::string& sectionName,
                                                    Section* section, const ContentPart* part, const Colouring* kvps);
    };
}

#endif
