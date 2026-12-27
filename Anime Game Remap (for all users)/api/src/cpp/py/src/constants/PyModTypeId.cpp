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

#include "PyModTypeId.h"

#include <optional>

#include <pybind11/stl.h>

#include "AGRemapCore/constants/ModTypeId.h"

namespace py = pybind11;
namespace AGRC = AGRemapCore;


void initCppModTypeId(pybind11::module_ &m) {
    // Registered under the bare 'ModTypeId' name (no 'Cpp' prefix) -- no pure-Python class of this
    // exact bare name exists to shadow (the pure-Python 'ModTypes' class is differently named), so
    // nothing to disambiguate from; see Architecture/CLAUDE.md's 'Cpp' prefix rule.
    py::enum_<AGRC::ModTypeId>(m, "ModTypeId", R"doc(
The names of the different types of mods this fix will fix from or fix to

.. tip::
    A mod type's name is :meth:`ModTypeIdTools.getName`
    )doc")
        .value("Aether", AGRC::ModTypeId::Aether, R"doc(Aether (the male Traveler) from GI)doc")
        .value("AetherHeaven", AGRC::ModTypeId::AetherHeaven, R"doc(Aether outfit skin (As Heaven and Earth Are Made Anew) from GI -- three skinned components (an unnamed main mesh, Bang, Eye))doc")
        .value("AetherHeavenMain", AGRC::ModTypeId::AetherHeavenMain, R"doc(AetherHeaven's main mesh (its component name is the empty string), as a fix target -- a skin of several components is fixed one component at a time, and each is a mod type for the tables' purposes)doc")
        .value("AetherHeavenBang", AGRC::ModTypeId::AetherHeavenBang, R"doc(AetherHeaven's Bang component, as a fix target)doc")
        .value("AetherHeavenEye", AGRC::ModTypeId::AetherHeavenEye, R"doc(AetherHeaven's Eye component, as a fix target)doc")

        .value("Amber", AGRC::ModTypeId::Amber, R"doc(Amber from GI)doc")

        .value("AmberCN", AGRC::ModTypeId::AmberCN, R"doc(Amber Chinese version from GI)doc")

        .value("Ayaka", AGRC::ModTypeId::Ayaka, R"doc(Ayaka from GI)doc")

        .value("AyakaSpringbloom", AGRC::ModTypeId::AyakaSpringbloom, R"doc(Ayaka Fontaine skin from GI)doc")

        .value("Arlecchino", AGRC::ModTypeId::Arlecchino, R"doc(Arlecchino from GI)doc")

        .value("ArlecchinoBoss", AGRC::ModTypeId::ArlecchinoBoss, R"doc(The first phase of the Arlecchino boss from GI)doc")

        .value("Barbara", AGRC::ModTypeId::Barbara, R"doc(Barbara from GI)doc")

        .value("BarbaraSummertime", AGRC::ModTypeId::BarbaraSummertime, R"doc(Barbara summer skin from GI)doc")

        .value("Bennett", AGRC::ModTypeId::Bennett, R"doc(Bennett from GI)doc")
        .value("BennettAdventure", AGRC::ModTypeId::BennettAdventure, R"doc(Bennett outfit skin (Adventure) from GI -- three components (Body, Bang, Eye))doc")
        .value("BennettAdventureBody", AGRC::ModTypeId::BennettAdventureBody, R"doc(BennettAdventure's Body component, as a fix target -- a skin of several components is fixed one component at a time, and each is a mod type for the tables' purposes)doc")
        .value("BennettAdventureBang", AGRC::ModTypeId::BennettAdventureBang, R"doc(BennettAdventure's Bang component, as a fix target)doc")
        .value("BennettAdventureEye", AGRC::ModTypeId::BennettAdventureEye, R"doc(BennettAdventure's Eye component, as a fix target)doc")
        .value("Charlotte", AGRC::ModTypeId::Charlotte, R"doc(Charlotte from GI)doc")
        .value("CharlotteHurlock", AGRC::ModTypeId::CharlotteHurlock, R"doc(Charlotte outfit skin (Hurlock) from GI -- four skinned components (Body, Bangs, Eyes, Camera))doc")
        .value("CharlotteHurlockBody", AGRC::ModTypeId::CharlotteHurlockBody, R"doc(CharlotteHurlock's Body component, as a fix target -- a skin of several components is fixed one component at a time, and each is a mod type for the tables' purposes)doc")
        .value("CharlotteHurlockBangs", AGRC::ModTypeId::CharlotteHurlockBangs, R"doc(CharlotteHurlock's Bangs component, as a fix target)doc")
        .value("CharlotteHurlockEyes", AGRC::ModTypeId::CharlotteHurlockEyes, R"doc(CharlotteHurlock's Eyes component, as a fix target)doc")
        .value("CharlotteHurlockCamera", AGRC::ModTypeId::CharlotteHurlockCamera, R"doc(CharlotteHurlock's Camera component, as a fix target)doc")
        .value("CherryHuTao", AGRC::ModTypeId::CherryHuTao, R"doc(Hu Tao Lantern Rite skin from GI)doc")
        .value("Citlali", AGRC::ModTypeId::Citlali, R"doc(Citlali from GI)doc")
        .value("CitlaliWhisperofStars", AGRC::ModTypeId::CitlaliWhisperofStars, R"doc(Citlali outfit skin (Whisper of Stars) from GI -- three skinned components (Body, Bangs, Eyes))doc")
        .value("CitlaliWhisperofStarsBody", AGRC::ModTypeId::CitlaliWhisperofStarsBody, R"doc(CitlaliWhisperofStars's Body component, as a fix target -- a skin of several components is fixed one component at a time, and each is a mod type for the tables' purposes)doc")
        .value("CitlaliWhisperofStarsBangs", AGRC::ModTypeId::CitlaliWhisperofStarsBangs, R"doc(CitlaliWhisperofStars's Bangs component, as a fix target)doc")
        .value("CitlaliWhisperofStarsEyes", AGRC::ModTypeId::CitlaliWhisperofStarsEyes, R"doc(CitlaliWhisperofStars's Eyes component, as a fix target)doc")

        .value("Diluc", AGRC::ModTypeId::Diluc, R"doc(Diluc from GI)doc")

        .value("DilucFlamme", AGRC::ModTypeId::DilucFlamme, R"doc(Diluc Red Dead of the Night skin from GI)doc")

        .value("Fischl", AGRC::ModTypeId::Fischl, R"doc(Fischl from GI)doc")

        .value("FischlHighness", AGRC::ModTypeId::FischlHighness, R"doc(Fischl summer skin from GI)doc")

        .value("Ganyu", AGRC::ModTypeId::Ganyu, R"doc(Ganyu from GI)doc")

        .value("GanyuTwilight", AGRC::ModTypeId::GanyuTwilight, R"doc(Ganyu Lantern Rite skin from GI)doc")

        .value("HuTao", AGRC::ModTypeId::HuTao, R"doc(HuTao from GI)doc")

        .value("Jean", AGRC::ModTypeId::Jean, R"doc(Jean from GI)doc")

        .value("JeanCN", AGRC::ModTypeId::JeanCN, R"doc(Jean Chinese version from GI)doc")

        .value("JeanSea", AGRC::ModTypeId::JeanSea, R"doc(Jean summer skin from GI)doc")

        .value("Kaeya", AGRC::ModTypeId::Kaeya, R"doc(Kaeya from GI)doc")

        .value("KaeyaSailwind", AGRC::ModTypeId::KaeyaSailwind, R"doc(KaeyaSailwind from GI)doc")

        .value("Keqing", AGRC::ModTypeId::Keqing, R"doc(Keqing from GI)doc")

        .value("KeqingOpulent", AGRC::ModTypeId::KeqingOpulent, R"doc(Keqing Lantern Rite skin from GI)doc")

        .value("Kirara", AGRC::ModTypeId::Kirara, R"doc(Kirara from GI)doc")

        .value("KiraraBoots", AGRC::ModTypeId::KiraraBoots, R"doc(Kirara summer skin from GI)doc")

        .value("Klee", AGRC::ModTypeId::Klee, R"doc(Klee from GI)doc")

        .value("KleeBlossomingStarlight", AGRC::ModTypeId::KleeBlossomingStarlight, R"doc(Klee summer skin from GI)doc")

        .value("Lisa", AGRC::ModTypeId::Lisa, R"doc(Lisa from GI)doc")

        .value("LisaStudent", AGRC::ModTypeId::LisaStudent, R"doc(Lisa Sumeru skin from GI)doc")

        .value("Lumine", AGRC::ModTypeId::Lumine, R"doc(Lumine (the female Traveler) from GI)doc")
        .value("LumineHeaven", AGRC::ModTypeId::LumineHeaven, R"doc(Lumine outfit skin (As Heaven and Earth Are Made Anew) from GI -- three skinned components (an unnamed main mesh, Bang, Eye))doc")
        .value("LumineHeavenMain", AGRC::ModTypeId::LumineHeavenMain, R"doc(LumineHeaven's main mesh (its component name is the empty string), as a fix target -- a skin of several components is fixed one component at a time, and each is a mod type for the tables' purposes)doc")
        .value("LumineHeavenBang", AGRC::ModTypeId::LumineHeavenBang, R"doc(LumineHeaven's Bang component, as a fix target)doc")
        .value("LumineHeavenEye", AGRC::ModTypeId::LumineHeavenEye, R"doc(LumineHeaven's Eye component, as a fix target)doc")

        .value("Mona", AGRC::ModTypeId::Mona, R"doc(Mona from GI)doc")

        .value("MonaCN", AGRC::ModTypeId::MonaCN, R"doc(Mona Chinese version from GI)doc")

        .value("Neuvillette", AGRC::ModTypeId::Neuvillette, R"doc(Neuvillette from GI)doc")
        .value("NeuvilletteMelusent", AGRC::ModTypeId::NeuvilletteMelusent, R"doc(Neuvillette outfit skin (Melusent Gift) from GI -- four skinned components (an unnamed main mesh, Coat, Bang, Eye))doc")
        .value("NeuvilletteMelusentMain", AGRC::ModTypeId::NeuvilletteMelusentMain, R"doc(NeuvilletteMelusent's main mesh (its component name is the empty string), as a fix target -- a skin of several components is fixed one component at a time, and each is a mod type for the tables' purposes)doc")
        .value("NeuvilletteMelusentCoat", AGRC::ModTypeId::NeuvilletteMelusentCoat, R"doc(NeuvilletteMelusent's Coat component, as a fix target)doc")
        .value("NeuvilletteMelusentBang", AGRC::ModTypeId::NeuvilletteMelusentBang, R"doc(NeuvilletteMelusent's Bang component, as a fix target)doc")
        .value("NeuvilletteMelusentEye", AGRC::ModTypeId::NeuvilletteMelusentEye, R"doc(NeuvilletteMelusent's Eye component, as a fix target)doc")
        .value("Nilou", AGRC::ModTypeId::Nilou, R"doc(Nilou from GI)doc")

        .value("NilouBreeze", AGRC::ModTypeId::NilouBreeze, R"doc(Nilou summer skin from GI)doc")

        .value("Ningguang", AGRC::ModTypeId::Ningguang, R"doc(Ningguang from GI)doc")

        .value("NingguangOrchid", AGRC::ModTypeId::NingguangOrchid, R"doc(Ningguang Lantern Rite from GI)doc")

        .value("Raiden", AGRC::ModTypeId::Raiden, R"doc(Ei from GI)doc")

        .value("RaidenBoss", AGRC::ModTypeId::RaidenBoss, R"doc(The first phase of the Raiden Shogun boss from GI)doc")

        .value("Rosaria", AGRC::ModTypeId::Rosaria, R"doc(Rosaria from GI)doc")

        .value("RosariaCN", AGRC::ModTypeId::RosariaCN, R"doc(Rosaria Chinese version from GI)doc")

        .value("Shenhe", AGRC::ModTypeId::Shenhe, R"doc(Shenhe from GI)doc")

        .value("ShenheFrostFlower", AGRC::ModTypeId::ShenheFrostFlower, R"doc(Shenhe Lantern Rite skin from GI)doc")

        .value("Xiangling", AGRC::ModTypeId::Xiangling, R"doc(Xiangling from GI)doc")

        .value("XianglingCheer", AGRC::ModTypeId::XianglingCheer, R"doc(Xiangling Lantern Rite skin from GI)doc")

        .value("Xingqiu", AGRC::ModTypeId::Xingqiu, R"doc(Xingqiu from GI)doc")

        .value("XingqiuBamboo", AGRC::ModTypeId::XingqiuBamboo, R"doc(Xingqiu Lantern Rite skin from GI)doc")

        .value("Yaoyao", AGRC::ModTypeId::Yaoyao, R"doc(Yaoyao from GI)doc")
        .value("YaoyaoBamboo", AGRC::ModTypeId::YaoyaoBamboo, R"doc(Yaoyao outfit skin (Rainlit Bamboo Reverie) from GI -- three skinned components (an unnamed main mesh, Bang, Eye))doc")
        .value("YaoyaoBambooMain", AGRC::ModTypeId::YaoyaoBambooMain, R"doc(YaoyaoBamboo's main mesh (its component name is the empty string), as a fix target -- a skin of several components is fixed one component at a time, and each is a mod type for the tables' purposes)doc")
        .value("YaoyaoBambooBang", AGRC::ModTypeId::YaoyaoBambooBang, R"doc(YaoyaoBamboo's Bang component, as a fix target)doc")
        .value("YaoyaoBambooEye", AGRC::ModTypeId::YaoyaoBambooEye, R"doc(YaoyaoBamboo's Eye component, as a fix target)doc")

        .value("Yelan", AGRC::ModTypeId::Yelan, R"doc(Yelan from GI)doc")

        .value("YelanTranquil", AGRC::ModTypeId::YelanTranquil, R"doc(Yelan summer skin (Tranquil Banquet) from GI -- three components (Body, Bang, Eye))doc")
        .value("YelanTranquilBody", AGRC::ModTypeId::YelanTranquilBody, R"doc(YelanTranquil's Body component, as a fix target -- a skin of several components is fixed one component at a time, and each is a mod type for the tables' purposes)doc")
        .value("YelanTranquilBang", AGRC::ModTypeId::YelanTranquilBang, R"doc(YelanTranquil's Bang component, as a fix target)doc")
        .value("YelanTranquilEye", AGRC::ModTypeId::YelanTranquilEye, R"doc(YelanTranquil's Eye component, as a fix target)doc")
        .value("Sanhua", AGRC::ModTypeId::Sanhua, R"doc(Sanhua from WuWa (Wuthering Waves) -- the first WWMI mod type; one merged skeleton whose draw slots are the 'type' column of Indices, IndexCounts, VGOffsets and VGCounts)doc")
        .value("SanhuaExorcist", AGRC::ModTypeId::SanhuaExorcist, R"doc(Sanhua's Exorcist skin from WuWa (WWMI-Assets' SanhuaSkin1))doc")
        .value("Chisa", AGRC::ModTypeId::Chisa, R"doc(Chisa from WuWa, the second WWMI pair; her asset tables come from a frame dump, since WWMI-Assets has neither her nor her skin)doc")
        .value("ChisaParfait", AGRC::ModTypeId::ChisaParfait, R"doc(Chisa's Parfait skin from WuWa)doc")
        .value("Lynae", AGRC::ModTypeId::Lynae, R"doc(Lynae from WuWa; her asset tables come from a frame dump, since WWMI-Assets has neither her nor her skin)doc")
        .value("LynaePeppermint", AGRC::ModTypeId::LynaePeppermint, R"doc(Lynae's Peppermint skin from WuWa)doc")
        .value("Changli", AGRC::ModTypeId::Changli, R"doc(Changli from WuWa; a mod may carry any of her three mesh generations (1.1, 1.2, 1.4 on))doc")
        .value("ChangliNymph", AGRC::ModTypeId::ChangliNymph, R"doc(Changli's Laurel Nymph skin from WuWa (WWMI-Assets' ChangliSkin1))doc")
        .value("Jinhsi", AGRC::ModTypeId::Jinhsi, R"doc(Jinhsi from WuWa (WWMI-Assets' Jinshi))doc")
        .value("JinhsiBlossom", AGRC::ModTypeId::JinhsiBlossom, R"doc(Jinhsi's Peach Blossom skin from WuWa (WWMI-Assets' JinshiSkin1); a mod may carry any of her three mesh generations (2.1, 2.2, 2.3 on))doc")
        .value("Mornye", AGRC::ModTypeId::Mornye, R"doc(Mornye from WuWa)doc")
        .value("MornyePlush", AGRC::ModTypeId::MornyePlush, R"doc(Mornye's Plush Dream skin from WuWa)doc")
        .value("Miyabi", AGRC::ModTypeId::Miyabi, R"doc(Hoshimi Miyabi from ZZZ: a Body, Hair, Legs, Face and HairShadow, each with its own bone palette)doc")
        .value("MiyabiBody", AGRC::ModTypeId::MiyabiBody, R"doc(Miyabi's Body component, as an asset-table name)doc")
        .value("MiyabiHair", AGRC::ModTypeId::MiyabiHair, R"doc(Miyabi's Hair component, as an asset-table name)doc")
        .value("MiyabiLegs", AGRC::ModTypeId::MiyabiLegs, R"doc(Miyabi's Legs component, as an asset-table name)doc")
        .value("MiyabiFace", AGRC::ModTypeId::MiyabiFace, R"doc(Miyabi's Face component, as an asset-table name)doc")
        .value("MiyabiHairShadow", AGRC::ModTypeId::MiyabiHairShadow, R"doc(Miyabi's HairShadow component, as an asset-table name)doc")
        .value("MiyabiBlossom", AGRC::ModTypeId::MiyabiBlossom, R"doc(Miyabi's Dignified Blossom skin from ZZZ: a Body, Dress, Hair, Face and HairShadow)doc")
        .value("MiyabiBlossomBody", AGRC::ModTypeId::MiyabiBlossomBody, R"doc(MiyabiBlossom's Body component, as an asset-table name)doc")
        .value("MiyabiBlossomDress", AGRC::ModTypeId::MiyabiBlossomDress, R"doc(MiyabiBlossom's Dress component, as an asset-table name)doc")
        .value("MiyabiBlossomHair", AGRC::ModTypeId::MiyabiBlossomHair, R"doc(MiyabiBlossom's Hair component, as an asset-table name)doc")
        .value("MiyabiBlossomFace", AGRC::ModTypeId::MiyabiBlossomFace, R"doc(MiyabiBlossom's Face component, as an asset-table name)doc")
        .value("MiyabiBlossomHairShadow", AGRC::ModTypeId::MiyabiBlossomHairShadow, R"doc(MiyabiBlossom's HairShadow component, as an asset-table name)doc");

    // Also bare-named -- no pure-Python 'ModTypeIdTools' class exists to shadow either.
    py::class_<AGRC::ModTypeIdTools>(m, "ModTypeIdTools", R"doc(
Tools for handling :class:`ModTypeId`
    )doc")
        .def_static("getEnum", &AGRC::ModTypeIdTools::getEnum, py::arg("value"), py::doc(R"doc(
Retrieves the corresponding :class:`ModTypeId` for some integer value, checking that the value
actually corresponds to one of :class:`ModTypeId`'s declared values

Parameters
----------
value: :class:`int`
    The integer value to convert

Returns
-------
Optional[:class:`ModTypeId`]
    The corresponding :class:`ModTypeId`, if 'value' is valid
        )doc"))

        .def_static("getName", &AGRC::ModTypeIdTools::getName, py::arg("value"), py::doc(R"doc(
Retrieves the corresponding name for a :class:`ModTypeId`

Parameters
----------
value: :class:`ModTypeId`
    The :class:`ModTypeId` to retrieve the name for

Returns
-------
:class:`str`
    The name for 'value'
        )doc"))

        .def_static("getModType", &AGRC::ModTypeIdTools::getModType, py::arg("modTypeId"), py::doc(R"doc(
Retrieves the :class:`ModType` registered for a :class:`ModTypeId`, if one has been registered
(via :meth:`registerModType`)

This is a plain lookup into a global registry shared by every caller of :class:`ModTypeIdTools` --
it never builds a :class:`ModType` itself. If a :class:`ModTypeId` is never registered, nothing
is ever built for it, since building one can be expensive; only a :class:`ModTypeId` that's actually
been registered (typically by whichever builder -- e.g. :class:`GIBuilder` -- actually owns it)
can be retrieved here

Parameters
----------
modTypeId: :class:`int`
    The integer id for the :class:`ModTypeId` to retrieve the registered :class:`ModType` for --
    stored/looked-up as-is, with no validation that it corresponds to one of :class:`ModTypeId`'s
    declared values, so a custom mod type using some id not registered in :class:`ModTypeId` can
    still be looked up here

Returns
-------
Optional[:class:`ModType`]
    The registered :class:`ModType`, if one exists for 'modTypeId'
        )doc"))

        .def_static("registerModType", &AGRC::ModTypeIdTools::registerModType, py::arg("modType"), py::doc(R"doc(
Registers a :class:`ModType` into the global registry, under the :class:`ModTypeId` it owns
(``modType.modTypeId``) :raw-html:`<br />` :raw-html:`<br />`

If a :class:`ModType` is already registered for that :class:`ModTypeId`, it gets overwritten with
the new one

Parameters
----------
modType: :class:`ModType`
    The :class:`ModType` to register
        )doc"))

        .def_static("findByName", &AGRC::ModTypeIdTools::findByName, py::arg("name"), py::arg("gameTypeId") = py::none(), py::doc(R"doc(
Finds the :class:`ModTypeId` whose registered :class:`ModType` name or alias maximally matches
some string, similar to how :meth:`BaseIniClassifier.classify`'s section-name reading searches
its own registered keywords

Only searches names/aliases of :class:`ModType` s that have actually been registered (via
:meth:`registerModType`) -- an unregistered :class:`ModTypeId` can never be found this way, even if
'name' textually matches what :meth:`getName` would return for it :raw-html:`<br />` :raw-html:`<br />`

If more than one registered :class:`ModTypeId` shares the maximally-matched name (or alias) -- after
filtering by 'gameTypeId', when given -- the match is ambiguous and ``None`` is returned rather than
guessing

Parameters
----------
name: :class:`str`
    The string to search for a registered :class:`ModType` name/alias within

gameTypeId: Optional[:class:`GameTypeId`]
    If provided, only considers a :class:`ModType` registered under this :class:`GameTypeId` (via
    ``modType.gameTypeId``) a candidate match :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

Returns
-------
Optional[:class:`ModTypeId`]
    The matched :class:`ModTypeId`, if exactly one unambiguous match was found
        )doc"))

        .def_static("clear", &AGRC::ModTypeIdTools::clear, py::doc(R"doc(
Clears the global registry -- every :class:`ModType` registered via :meth:`registerModType` is
forgotten, and :meth:`getModType`/:meth:`findByName` behave as if nothing was ever registered

Mirrors :meth:`HashTools.clear`/:meth:`CppHashTools.clear` -- meant for resetting shared global
state between independent uses (e.g. between unit tests)

.. note::
    The next thing to ask for the default classifier re-files the shipped mod types (see
    :meth:`GlobalModTypes.registerMissing`), so clearing does not permanently break classification
        )doc"))

        .def_static("generation", &AGRC::ModTypeIdTools::generation, py::doc(R"doc(
:class:`int`: How many times the registry has been emptied by :meth:`clear`

Starts at ``1`` and is bumped by every :meth:`clear`, so a caller that populated the registry can
tell whether the registry it populated is still the one being read. Deliberately not bumped by
:meth:`registerModType` -- it counts invalidations, not writes
        )doc"))

        .def_static("getHashRemapTargets", &AGRC::ModTypeIdTools::getHashRemapTargets, py::arg("value"), py::doc(R"doc(
Retrieves the mod types a given mod type's **hashes** can be remapped onto

This is the remap graph itself: one table, naming each target by :class:`ModTypeId` rather than by
a bare string

.. note::
    Two :class:`ModTypeId`\s -- ``RaidenBoss`` and ``ArlecchinoBoss`` -- only ever appear as
    *targets* and are never a source, which is why :class:`GIBuilder` has no factory for them

Parameters
----------
value: :class:`ModTypeId`
    The mod type to look up the remap targets of

Returns
-------
List[:class:`ModTypeId`]
    The mod types 'value' remaps onto, or an empty list if it remaps onto none
        )doc"))

        .def_static("getIndexRemapTargets", &AGRC::ModTypeIdTools::getIndexRemapTargets, py::arg("value"), py::doc(R"doc(
Retrieves the mod types a given mod type's **indices** can be remapped onto

Identical to :meth:`getHashRemapTargets` for every mod type but one: ``Raiden`` remaps by hash only

Parameters
----------
value: :class:`ModTypeId`
    The mod type to look up the remap targets of

Returns
-------
List[:class:`ModTypeId`]
    The mod types 'value' remaps onto, or an empty list if it remaps onto none
        )doc"));
}
