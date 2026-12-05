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

#include "AGRemapCore/model/strategies/iniFixers/IniFixBuilder.h"

#include "AGRemapCore/constants/StrategyOverrides.h"

#include "AGRemapCore/model/iftemplate/IfTemplateRender.h"
#include "AGRemapCore/model/strategies/iniFixers/MigotoFixer.h"
#include "AGRemapCore/model/strategies/iniFixers/IniFileFixContext.h"
#include "AGRemapCore/model/strategies/iniParsers/BaseIniParser.h"

#include <utility>

#include "AGRemapCore/model/strategies/iniParsers/BaseIniParser.h"


namespace AGRemapCore {
    namespace {
        // A MigotoFixer that owns the context it fixes through -- the same arrangement
        // IniParseBuilder::defaultFactory uses for its parser, and for the same reason: MigotoFixer
        // holds a bare Context* and a Factory hands back only the fixer, so something has to keep
        // one alive for exactly as long as it. The context is declared after the base so it is
        // constructed before the constructor body, where setCtx can take its address.
        class OwnedContextMigotoFixer: public MigotoFixer<> {
            public:
                OwnedContextMigotoFixer(BaseIniParser<>* parser, const std::string& toModName,
                                       std::optional<int> modTypeId):
                    MigotoFixer<>(parser, nullptr, {},
                                 // THE target for this fixer, not all of the mod type's. buildAll
                                 // fans out one fixer per target precisely so each handles one, and
                                 // MigotoFixer::getFix loops over getModsToFix() -- leaving it unset
                                 // falls through to IniFileFixContext::modsToFix(), which is empty,
                                 // and the fix loop then runs zero times.
                                 toModName.empty() ? std::optional<std::vector<std::string>>(std::nullopt)
                                                   : std::optional<std::vector<std::string>>({toModName}),
                                 nullptr, makeConfig()),
                    // 'modTypeId' rather than the .ini file alone: without it the context cannot
                    // resolve which mod type this fixer is FOR (see IniFixBuilder::Factory's own
                    // note), which is the whole reason it is threaded through here.
                    ctx_(parser != nullptr ? parser->getIniFile() : nullptr, modTypeId) {
                    this->setCtx(&ctx_);
                }

            private:
                // The .ini file comes off the parser rather than being passed in, because that is
                // all a Factory is given. IniParseBuilder's own default parser calls setIniFile for
                // exactly this to work.
                static FixerConfig makeConfig() {
                    FixerConfig config{};
                    config.sectionToStr = &renderIfTemplate;
                    return config;
                }

                IniFileFixContext ctx_;
        };
    }

    IniFixBuilder::Factory IniFixBuilder::defaultFactory() {
        // A real MigotoFixer rather than a do-nothing BaseIniFixer, mirroring the pure-Python
        // ModType.__init__'s own "IniFixBuilder(MigotoFixer)" default -- the bare base was a
        // divergence, the same one IniParseBuilder::defaultFactory had on the parse side.
        //
        // It is handed renderIfTemplate as its sectionToStr: without one, MigotoFixer::groupToStr
        // returns an empty string and the fixer builds its groups correctly and then renders
        // NOTHING. That callback is the whole reason IfTemplate has no toStr of its own.
        return [](BaseIniParser<>* parser, const std::string& toModName, std::optional<int> modTypeId) {
            return std::make_shared<OwnedContextMigotoFixer>(parser, toModName, modTypeId);
        };
    }

    IniFixBuilder::IniFixBuilder(): factory_(defaultFactory()) {}

    IniFixBuilder::IniFixBuilder(Factory factory): factory_(std::move(factory)) {
        // Mirrors the pure-Python original's null-fallback -- an empty std::function is this API's
        // version of being handed None.
        if (!factory_) {
            factory_ = defaultFactory();
        }
    }

    IniFixBuilder::IniFixBuilder(std::shared_ptr<const ArgsRepo> builderArgs, bool errorOnNotFound):
        builderArgs_(std::move(builderArgs)), errorOnNotFound_(errorOnNotFound) {
        // The two flavours are mutually exclusive, so factory_ is only populated when there is no
        // table to resolve against -- which is also what makes a nullptr table degrade to the
        // default-constructor behaviour rather than crashing in build().
        if (builderArgs_ == nullptr) {
            factory_ = defaultFactory();
        }
    }

    const std::shared_ptr<const IniFixBuilder::ArgsRepo>& IniFixBuilder::getBuilderArgs() const {
        return builderArgs_;
    }

    bool IniFixBuilder::getErrorOnNotFound() const {
        return errorOnNotFound_;
    }

    IniFixBuilder::Factory IniFixBuilder::factoryOf(const std::string& fromModName, const std::string& toModName,
                                                    const std::optional<Version>& fromVersion,
                                                    const std::optional<Version>& toVersion) const {
        // See IniParseBuilder::build -- a runtime override takes precedence over the table.
        if (!StrategyOverrides::empty()) {
            std::optional<Factory> overridden = StrategyOverrides::findFixer(fromModName, toModName,
                                                                             fromVersion);
            if (overridden.has_value() && *overridden) {
                return *overridden;
            }
        }

        if (builderArgs_ == nullptr) {
            return factory_;
        }

        // Non-version columns in relative order: fromModName, then toModName. Version columns in
        // relative order: fromVersion, then toVersion.
        std::optional<Factory> found = builderArgs_->get({fromModName, toModName}, {fromVersion, toVersion},
                                                          errorOnNotFound_);

        // Reached only when errorOnNotFound_ is false (get() would have thrown otherwise), or when
        // a row exists but holds an empty std::function -- both are "nothing usable was found".
        if (!found.has_value() || !*found) {
            return defaultFactory();
        }
        return *found;
    }

    std::shared_ptr<BaseIniFixer<>> IniFixBuilder::build(BaseIniParser<>* parser, const std::string& fromModName,
                                                        const std::string& toModName,
                                                        const std::optional<Version>& fromVersion,
                                                        const std::optional<Version>& toVersion,
                                                        std::optional<int> modTypeId) const {
        // A fixed-factory builder ignores the key arguments, the target's name included -- unless an override
        // answers for them first
        const bool fixed = builderArgs_ == nullptr
                           && (StrategyOverrides::empty()
                               || !StrategyOverrides::findFixer(fromModName, toModName, fromVersion).has_value());
        return factoryOf(fromModName, toModName, fromVersion, toVersion)(parser, fixed ? std::string() : toModName,
                                                                          modTypeId);
    }

    std::vector<std::pair<std::string, std::shared_ptr<BaseIniFixer<>>>> IniFixBuilder::buildAll(
            BaseIniParser<>* parser, const std::string& fromModName,
            const std::optional<Version>& fromVersion, const std::optional<Version>& toVersion,
            const std::optional<std::unordered_set<std::string>>& filteredToModNames,
            std::optional<int> modTypeId) const {
        std::vector<std::pair<std::string, std::shared_ptr<BaseIniFixer<>>>> result;

        // A fixed-factory builder has no targets to fan out over. One entry under the empty name
        // keeps callers uniform -- see buildAll's own note.
        if (builderArgs_ == nullptr) {
            result.emplace_back(std::string(), factory_(parser, std::string(), modTypeId));
            return result;
        }

        // fromModName fixed, toModName free (std::nullopt) -- that free axis is what getAll fans
        // out over, resolving toVersion independently per target mod.
        std::vector<std::pair<std::vector<std::string>, Factory>> matches =
            builderArgs_->getAll({fromModName, std::nullopt}, {fromVersion, toVersion});

        // Targets the built-in table has no row for at all, so a brand-new remap can be
        // prototyped and not just an existing one replaced. Collected before the loop so an
        // overridden target is built exactly once, by the override, whichever side named it.
        std::vector<std::string> overriddenTargets;
        if (!StrategyOverrides::empty()) {
            overriddenTargets = StrategyOverrides::fixerTargets(fromModName);
        }

        result.reserve(matches.size() + overriddenTargets.size());
        for (std::pair<std::vector<std::string>, Factory>& match : matches) {
            // getAll hands back the full non-version key, so the target name is the second value.
            const std::string& toModName = match.first[1];

            if (filteredToModNames.has_value() && filteredToModNames->count(toModName) == 0) {
                continue;
            }

            // An override for this target replaces the table's factory; the target itself still
            // comes from the table, so it is not added twice.
            std::optional<Factory> overridden;
            if (!overriddenTargets.empty()) {
                overridden = StrategyOverrides::findFixer(fromModName, toModName, fromVersion);
                for (auto it = overriddenTargets.begin(); it != overriddenTargets.end(); ++it) {
                    if (*it == toModName) {
                        overriddenTargets.erase(it);
                        break;
                    }
                }
            }

            const Factory& chosen = (overridden.has_value() && *overridden) ? *overridden : match.second;
            std::shared_ptr<BaseIniFixer<>> fixer = chosen ? chosen(parser, toModName, modTypeId)
                                                          : defaultFactory()(parser, toModName, modTypeId);
            result.emplace_back(toModName, std::move(fixer));
        }

        // Whatever is left named only an override.
        for (const std::string& toModName : overriddenTargets) {
            if (filteredToModNames.has_value() && filteredToModNames->count(toModName) == 0) {
                continue;
            }

            std::optional<Factory> overridden = StrategyOverrides::findFixer(fromModName, toModName,
                                                                             fromVersion);
            if (!overridden.has_value() || !*overridden) {
                continue;
            }

            result.emplace_back(toModName, (*overridden)(parser, toModName, modTypeId));
        }

        return result;
    }
}
