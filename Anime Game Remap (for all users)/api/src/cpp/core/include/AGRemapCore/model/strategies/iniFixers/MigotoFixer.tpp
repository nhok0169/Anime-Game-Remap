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

#ifndef AGRemapCore_MigotoFixer_TPP
#define AGRemapCore_MigotoFixer_TPP

#include <cctype>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "MigotoFixer.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/tools/StringTools.h"


namespace AGRemapCore {
    namespace MigotoFixerDetail {
        // Whether 'txt' names something this software already wrote. Matched anywhere in the name
        // rather than as a suffix, and case-insensitively (by grapheme, through StringTools, so a
        // non-ASCII mod object name lowers correctly too) -- the same convention
        // MigotoParser::classifyByTextureOverrideName uses to refuse to classify its own output.
        inline bool hasRemapKeyword(const std::string& txt) {
            return StringTools::toLower(txt).find(StringTools::toLower(IniKeywords::Remap)) != std::string::npos;
        }

        // Splits rendered .ini text into its preamble (before the first section) and its sections, each
        // as (lowered name, whole text from its header up to the next header). Byte-wise on the ASCII
        // delimiters '\n' and '[' / ']', which is what a section header is.
        inline std::pair<std::string, std::vector<std::pair<std::string, std::string>>> splitSections(const std::string& txt) {
            std::vector<std::size_t> starts;
            for (std::size_t at = 0; at < txt.size(); at = txt.find('\n', at), at = (at == std::string::npos) ? txt.size() : at + 1) {
                if (txt[at] == '[') {
                    starts.push_back(at);
                }
            }

            std::pair<std::string, std::vector<std::pair<std::string, std::string>>> result;
            result.first = txt.substr(0, starts.empty() ? txt.size() : starts.front());
            for (std::size_t k = 0; k < starts.size(); ++k) {
                const std::size_t end = (k + 1 < starts.size()) ? starts[k + 1] : txt.size();
                const std::string text = txt.substr(starts[k], end - starts[k]);
                const std::size_t close = text.find(']');
                const std::string name = (close == std::string::npos) ? text : text.substr(1, close - 1);
                result.second.emplace_back(StringTools::toLower(name), text);
            }
            return result;
        }

        // 'block' without the sections 'accumulated' already declares WORD FOR WORD (trailing blank
        // lines aside). Several fixers write into one .ini -- one per target component -- and each
        // renders the parser's download resources its sections bind, so a skin of four components
        // declared every download four times: 3DMigoto warns "Duplicate section" and drops the
        // repeats' lines as "entry outside of section". A same-named section with DIFFERENT text is
        // kept, so a real conflict still shows.
        // A section's text split into its body (header and keys) and its tail: the trailing comment and
        // blank lines, which belong to whatever follows -- the next fixer's heading, as often as not.
        inline std::pair<std::string, std::string> sectionBodyAndTail(const std::string& text) {
            // Line by line from the end. `end` is where the line being looked at stops (just past its
            // newline, or the end of the text); each step moves it back to where that line STARTS,
            // which is strictly smaller -- the first version searched from end - 1, found the newline
            // AT end - 1, and looped forever on the empty "line" after a trailing newline.
            std::size_t end = text.size();
            while (end > 0) {
                const std::size_t lineEnd = (text[end - 1] == '\n') ? end - 1 : end;
                const std::size_t newline = (lineEnd == 0) ? std::string::npos : text.rfind('\n', lineEnd - 1);
                const std::size_t lineStart = (newline == std::string::npos) ? 0 : newline + 1;
                const std::string_view line = StringTools::strip(std::string_view(text).substr(lineStart, lineEnd - lineStart));
                if (lineStart == 0 || !(line.empty() || line.front() == ';')) {
                    break;
                }
                end = lineStart;
            }
            return {std::string(StringTools::rstrip(std::string_view(text).substr(0, end))), text.substr(end)};
        }

        inline std::string dropRepeatedSections(const std::string& accumulated, const std::string& block) {
            if (accumulated.empty()) {
                return block;
            }

            std::unordered_map<std::string, std::string> declared;
            for (const auto& [name, text] : splitSections(accumulated).second) {
                declared.emplace(name, sectionBodyAndTail(text).first);
            }

            auto [preamble, sections] = splitSections(block);
            std::string result = preamble;
            bool dropped = false;
            for (const auto& [name, text] : sections) {
                auto [body, tail] = sectionBodyAndTail(text);
                auto found = declared.find(name);
                if (found != declared.end() && found->second == body) {
                    dropped = true;
                    // The tail only when it says something (the next block's heading); a blank one is the
                    // gap before the dropped section's successor, and kept, each dropped section left an
                    // empty line behind (Jean's JeanSea block: six in a row).
                    if (!StringTools::strip(tail).empty()) {
                        result += tail;
                    }
                    continue;
                }
                result += text;
            }
            return dropped ? std::string(StringTools::rstrip(result)) : block;
        }
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename FixerBase>
    MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::MigotoFixer(typename Core::Parser* parser, Context* ctx,
                                                              std::vector<GroupEdit*> graphGroupEdits,
                                                              std::optional<std::vector<std::string>> modsToFix,
                                                              MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>* prevFixer,
                                                              FixerConfig config):
        Base(), graphGroupEdits(std::move(graphGroupEdits)), modsToFix(std::move(modsToFix)),
        prevFixer(prevFixer), ctx_(ctx), config_(std::move(config)) {
        // Not forwarded through Base's own constructor: a FixerBase supplied by the pybind11 layer
        // takes a py::object there, and 'nullptr' would quietly become a null py::object rather
        // than an unbound parser. setParser does the same work either way.
        this->setParser(parser);
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename FixerBase>
    typename MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::Context* MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::ctx() const {
        return ctx_;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename FixerBase>
    void MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::setCtx(Context* ctx) {
        ctx_ = ctx;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename FixerBase>
    typename MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::GraphGroups*
    MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::graphGroups() const {
        return graphGroups_.get();
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename FixerBase>
    const typename MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::FixerConfig&
    MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::config() const {
        return config_;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename FixerBase>
    const typename MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::FixTargets&
    MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::fixTargets() const {
        return fixTargets_;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename FixerBase>
    const std::vector<std::string>& MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::fixedContents() const {
        return fixedContents_;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename FixerBase>
    std::vector<std::string> MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::getModsToFix() const {
        if (modsToFix.has_value()) {
            return *modsToFix;
        }

        if (ctx_ == nullptr) {
            return {};
        }

        return ctx_->modsToFix();
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename FixerBase>
    void MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::clear() {
        Base::clear();
        graphGroups_.reset();
        fixTargets_.clear();
        fixedContents_.clear();
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename FixerBase>
    void MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::applyGraphGroupEdits(const std::string& modName) {
        if (graphGroups_ == nullptr) {
            return;
        }

        for (GroupEdit* edit : graphGroupEdits) {
            if (edit != nullptr) {
                // nullptr for both collaborators -- see this method's own note.
                edit->runVariables = this->getParser() == nullptr ? nullptr : &this->getParser()->parseData().variables();
                if (!edit->whenOpen()) {
                    continue;
                }
                edit->editFromIni(*graphGroups_, nullptr, nullptr, modName);
                if (const auto* result = dynamic_cast<const IParseResult*>(edit); result != nullptr && this->getParser() != nullptr) {
                    result->fileInto(this->getParser()->parseData());
                }
            }
        }
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename FixerBase>
    typename MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::FixTargets
    MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::getFix(ParseData& parseData, bool onlyEditObjGraphs) {
        if (ctx_ == nullptr) {
            return {};
        }

        if (prevFixer != nullptr) {
            // The previous fixer has already done its own edit pass; take its groups over outright
            // rather than rebuilding from the parse data, then leave it empty. Same handover the
            // pure-Python original does, just as a pointer move instead of a shared list.
            prevFixer->getFix(parseData, true);
            graphGroups_ = std::move(prevFixer->graphGroups_);
            prevFixer->clear();
        } else {
            graphGroups_ = ctx_->makeGraphGroups();
            graphGroups_->insertGroup(0);

            for (GraphGroup& srcGroup : parseData) {
                for (const ModObj& modObj : srcGroup.modObjs()) {
                    Graph* srcGraph = srcGroup.getGraph(modObj);
                    if (srcGraph == nullptr) {
                        continue;
                    }

                    // Every graph is copied, not just the command ones -- see this class's own note.
                    graphGroups_->addGraph(0, modObj, graphGroups_->deepcopyGraph(*srcGraph));
                }
            }
        }

        // Snapshotted here, between building the groups and running any edit over them -- see
        // preEditSectionNames_ for why the post-edit names are the wrong ones to hide by.
        snapshotPreEditSectionNames();

        // The mod type being fixed FROM. modTypeName() is RemapIniFixContext's rather than
        // IniFixContext's -- which is what this class's Context typedef is -- so it is asked for
        // rather than assumed. Both real implementations are RemapIniFixContexts; one that is not
        // simply goes unnamed.
        const auto* remapCtx = dynamic_cast<const RemapIniFixContext<K, V, KeyHash, KeyEqual>*>(ctx_);
        const std::optional<std::string> fromModType =
            (remapCtx == nullptr) ? std::nullopt : remapCtx->modTypeName();

        const std::vector<std::string> modsBeingFixedTo = getModsToFix();
        const bool canName = (ctx_ != nullptr) && fromModType.has_value() && !fromModType->empty();

        // No targets at all is a normal state, not an empty run: IniFixBuilder fans one fixer out
        // per target only on its table-driven path, while a fixed-factory builder "has no targets
        // to fan out over" and hands back a single fixer under the empty name -- which leaves
        // 'modsToFix' unset and this list empty. The fix still happens; there is simply no second
        // mod to name, so the line says what it can rather than nothing at all.
        if (canName && modsBeingFixedTo.empty()) {
            ctx_->log("Fixing the .ini file for " + *fromModType);
        }

        for (const std::string& modName : modsBeingFixedTo) {
            // One line per target: a single .ini file is fixed onto several mods, and which one is
            // running is exactly what a reader needs when only one of them goes wrong.
            if (canName) {
                ctx_->log("Fixing the .ini file from " + *fromModType + " to " + modName);
            }

            applyGraphGroupEdits(modName);
        }

        if (onlyEditObjGraphs) {
            return {};
        }

        FixTargets result;
        std::size_t groupCount = (graphGroups_ == nullptr) ? 0 : graphGroups_->size();
        for (std::size_t i = 0; i < groupCount; ++i) {
            result.push_back(ctx_->fixedFilePath(i));
        }

        return result;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename FixerBase>
    std::string MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::labelTargetBlock(const std::string& content) const {
        const std::vector<std::string> targets = getModsToFix();

        // Nothing to name, or nothing to name it over. Both are normal: a fixed-factory builder
        // leaves 'modsToFix' unset (see getFix's own note), and a group can render empty.
        if (targets.empty() || content.empty()) {
            return content;
        }

        // Only the FIRST target names the block. A fixer reaches this with more than one only if
        // something built it that way by hand -- IniFixBuilder::buildAll fans one fixer out per
        // target precisely so each has exactly one, which is what makes this label meaningful.
        const Heading heading(targets.front(), IniBoilerPlate::DefaultModHeadingSideLen,
                               IniBoilerPlate::DefaultModHeadingSideChar);

        return "; " + heading.open() + "\n" + content + "\n\n; " + heading.close();
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename FixerBase>
    std::string MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::fixKey(
            std::size_t groupInd, const std::optional<std::string>& fixedFilePath) const {
        if (fixedFilePath.has_value()) {
            return *fixedFilePath;
        }

        // No file to write to -- an .ini file built from raw text. The fix still exists and still
        // needs a key, so fall back to the group index, which is unique per group.
        return std::to_string(groupInd);
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename FixerBase>
    std::string MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::groupToStr(std::size_t groupInd) const {
        std::string result;
        if (graphGroups_ == nullptr || !config_.sectionToStr || groupInd >= graphGroups_->size()) {
            return result;
        }

        bool first = true;

        // ONE definition per section name across the whole group. A texture edit gets a resource
        // graph of its own (see buildTexEdits), and on a merge the same source texture is edited
        // once per target it lands on -- so two graphs in this loop can carry a section of the same
        // name, and both used to be written into the file:
        //
        //     [ResourceAyakaSpringBloomBodyLightMap...RemapTex]
        //     filename = AyakaBodyRemapTexHfW MQC.dds
        //
        //     [ResourceAyakaSpringBloomBodyLightMap...RemapTex]
        //     filename = AyakaBodyRemapTexHfW MQC.dds
        //
        // A section defined twice is one definition and one dead one, whichever 3dmigoto keeps, and
        // no check here can see it: both sections exist and both name a file that exists. Note this
        // only skips an EXACT repeat -- see IniSectionGraph::toStr on why a disagreeing one is left
        // alone rather than silently resolved.
        std::unordered_map<std::string, std::string> emitted;

        for (const ModObj& modObj : graphGroups_->modObjs(groupInd)) {
            Graph* graph = graphGroups_->getGraph(groupInd, modObj);
            if (graph == nullptr) {
                continue;
            }

            std::string current = graph->toStr(config_.sectionToStr, true, &emitted);
            if (current.empty()) {
                continue;
            }

            if (!first) {
                result += "\n\n";
            }

            result += current;
            first = false;
        }

        // A COPY DECLARES THE RESOURCES IT REFERENCES (2026-09-25). The parser's download resources
        // are graphs of group 0 only, and 3DMigoto resolves a resource within its own .ini file --
        // so a generated copy binding one (`ps-t1 = Resource<Obj>DiffuseRemapDL`, for an object the
        // mod ships no texture of) referenced a section its file does not have: "Unrecognised
        // entry", and the object drew with whatever that register held before (Neuvillette2 on
        // NeuvilletteMelusent, the dress drawn through the Coat's copy). Only what the copy names,
        // as a whole name: a collected buffer's resource starts with its download's name too.
        if (groupInd > 0 && graphGroups_->size() > 0) {
            const std::string lowered = StringTools::toLower(result);
            const auto references = [&lowered](const std::string& name) {
                const std::string needle = StringTools::toLower(name);
                for (std::size_t at = lowered.find(needle); at != std::string::npos; at = lowered.find(needle, at + 1)) {
                    const std::size_t end = at + needle.size();
                    const char next = (end < lowered.size()) ? lowered[end] : '\n';
                    if (!(std::isalnum(static_cast<unsigned char>(next)) || next == '_' || next == '.')) {
                        return true;
                    }
                }
                return false;
            };

            // And not only the downloads (2026-11-20): every graph of group 0 that holds only Resource sections -- a
            // merged buffer's index buffer, an edited texture -- is the fix's own, declared once in group 0 and bound
            // wherever its slot lands. YelanTranquil's Eye, in a copy since slice A, bound its merged ib and its
            // band-edited light map from YelanTranquil.ini. A classified object's graph always holds the override it
            // was classified by, so it never qualifies.
            const auto onlyResources = [](Graph& graph) {
                bool any = false;
                for (const auto& section : graph.sections()) {
                    if (!StringTools::startsWith(StringTools::toLower(section.first), "resource")) {
                        return false;
                    }
                    any = true;
                }
                return any;
            };

            for (const ModObj& modObj : graphGroups_->modObjs(0)) {
                Graph* graph = graphGroups_->getGraph(0, modObj);
                if (graph == nullptr || (modObj.first != IniGraphModObjKeywords::Download && !onlyResources(*graph))) {
                    continue;
                }

                bool referenced = false;
                for (const auto& section : graph->sections()) {
                    referenced = referenced || (emitted.count(section.first) == 0 && references(section.first));
                }
                if (!referenced) {
                    continue;
                }

                std::string current = graph->toStr(config_.sectionToStr, true, &emitted);
                if (current.empty()) {
                    continue;
                }

                if (!first) {
                    result += "\n\n";
                }

                result += current;
                first = false;
            }
        }

        return result;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename FixerBase>
    void MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::snapshotPreEditSectionNames() {
        preEditSectionNames_.clear();
        if (graphGroups_ == nullptr) {
            return;
        }

        std::size_t groupCount = graphGroups_->size();
        preEditSectionNames_.resize(groupCount);

        for (std::size_t groupInd = 0; groupInd < groupCount; ++groupInd) {
            for (const ModObj& modObj : graphGroups_->modObjs(groupInd)) {
                Graph* graph = graphGroups_->getGraph(groupInd, modObj);
                if (graph == nullptr) {
                    continue;
                }

                std::vector<std::string>& names = preEditSectionNames_[groupInd][modObj];
                for (const auto& section : graph->sections()) {
                    names.push_back(section.first);
                }
            }
        }
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename FixerBase>
    std::unordered_set<std::string> MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::touchedSectionNames() const {
        std::unordered_set<std::string> result;

        for (const auto& group : preEditSectionNames_) {
            for (const auto& entry : group) {
                const ModObj& modObj = entry.first;

                if (modObj.first == IniGraphModObjKeywords::Download) {
                    continue;
                }

                // A mod object either half of whose name carries the 'remap' keyword is one this
                // software wrote rather than one the original mod shipped -- see this method's
                // own note.
                if (MigotoFixerDetail::hasRemapKeyword(modObj.first) || MigotoFixerDetail::hasRemapKeyword(modObj.second)) {
                    continue;
                }

                result.insert(entry.second.begin(), entry.second.end());
            }
        }

        return result;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename FixerBase>
    std::unordered_set<std::string> MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::hiddenSectionNames() const {
        std::unordered_set<std::string> result;
        if (hiddenModObjs.empty()) {
            return result;
        }

        for (const auto& group : preEditSectionNames_) {
            // Driven by the group's own mod objects rather than by hiddenModObjs, so an object
            // named here that this .ini file does not have is simply never reached -- see this
            // method's own note.
            for (const auto& entry : group) {
                if (hiddenModObjs.find(entry.first) == hiddenModObjs.end()) {
                    continue;
                }

                result.insert(entry.second.begin(), entry.second.end());
            }
        }

        return result;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename FixerBase>
    typename MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::FixResult
    MigotoFixer<K, V, KeyHash, KeyEqual, FixerBase>::fixImpl(ParseData& parseData, bool keepBackup, bool fixOnly, bool hideOrig,
                                                            bool withBoilerPlate, bool withSrc, IniFixingContext fixingCtx) {
        FixResult result;
        if (ctx_ == nullptr) {
            return result;
        }

        // Only the first mod type's fixers take the backup, for the mirror image of the reason only
        // the last one hides: disabling the existing .ini file moves it aside on disk, and a later
        // pass doing it again would be backing up a file the first pass already moved. The
        // pure-Python original never had to say so -- one .ini file, one fixer, one pass -- which is
        // why IniFixingContext::isFirstModType defaults to true.
        bool backingUp = keepBackup && fixingCtx.isFirstModType;

        // NOT gated on 'fixOnly'. A backup is what --deleteBackup deletes and what the tips
        // tell a user to look for, so every run that rewrites an .ini file owes them one -- the
        // pure-Python script writes a RemapBKUP on a plain fix too. Gating it behind fixOnly meant
        // a normal run silently produced none, while still happily deleting them on request.
        //
        // 'fixOnly' only decides the WORDING: that mode is the one that leaves an existing fixed
        // file in place, so it is the only one with an "old stinky ini" to talk about.
        fixTargets_ = getFix(parseData, false);
        fixedContents_.clear();

        // NO GROUPS, BUT SECTIONS OF ITS OWN TO WRITE (2026-09-24). A fixer that draws nothing ends
        // with no groups and so no targets -- and appendedSections, which belong to no group, went
        // with them. The owner of a multi-component fix's hidden components is the LAST component's
        // fixer, and when that component is the one a mod leaves empty (a skin's Eye, under a mod
        // that paints its eyes on the head), the hide sections were built and never written: the
        // skin's own bangs drew over the mod's hair (NeuvilletteMelusent, Neuvillette5). The mod's
        // own file is the target they belong to.
        if (fixTargets_.empty() && !appendedSections.empty() && ctx_ != nullptr) {
            fixTargets_.push_back(ctx_->fixedFilePath(0));
        }

        // THE BACKUP ONLY ONCE THERE IS SOMETHING TO WRITE IN ITS PLACE (2026-09-26). Disabling moves
        // the .ini file aside, and only the writes below put a file back -- so a fixer with no target
        // (a texture-only recolour that defers to its mesh sibling, a multi-component fixer that gave
        // up) left the user's mod WITHOUT that .ini: NeuvilletteMelusent1's tex.ini vanished on the
        // first fix, every later run drew the game's textures, and nothing said so (it was even
        // counted fixed). getFix only builds text, so it does not care where the file is.
        if (backingUp && !fixTargets_.empty() && ctx_->fixedFileExists()) {
            if (fixOnly) {
                ctx_->log("Cleaning up and disabling the OLD STINKY ini");
            }

            ctx_->disableIni();
        }

        // Hiding comes *after* the fix is built, not before: which sections to comment out is
        // #touchedSectionNames, and there is nothing to read that off until the groups exist. The
        // pure-Python original orders it the same way for the same reason -- its own fixer fills
        // the .ini file's '_remappedSectionNames' while rendering, and only then does
        // 'ini.hideOriginalSections()' run over whatever landed in there.
        //
        // The .ini file's own text is saved first and put back at the end, so hiding only ever
        // affects the copy that goes into the fix.
        //
        // Only the last mod type's fixers do it, too. Several fixers chain over one .ini file -- one
        // per mod type it was classified as, and one per target mod each of those fixes to -- and
        // hiding rewrites the *file's* text rather than only adding to this fixer's own output. Doing
        // it on every pass would have each one hide the original for a fix that a later pass then
        // overwrites; see IniFixingContext::isLastModType.
        // Two independent reasons to hide, unioned into one pass: the user's own hideOrig (which
        // hides everything this fix touched) and this fixer's own hiddenModObjs (which hides the
        // objects its fix replaces rather than adds to). Both are gated on isLastModType for the
        // same reason -- see hiddenModObjs' own note for how the two differ.
        std::unordered_set<std::string> toHide;
        if (fixingCtx.isLastModType) {
            if (hideOrig) {
                toHide = touchedSectionNames();
            }

            for (const std::string& sectionName : hiddenSectionNames()) {
                toHide.insert(sectionName);
            }
        }

        bool hiding = !toHide.empty();

        std::string uncommentedTxt;
        if (hiding) {
            uncommentedTxt = ctx_->fileTxt();
            ctx_->hideOriginalSections(toHide);
        }

        std::string srcTxt = ctx_->fileTxt();

        // The copies may hide more of the mod's own text than the mod's own file does -- see
        // copyHiddenSectionNames. Built off the same uncommented text, with both sets hidden.
        std::string copySrcTxt = srcTxt;
        const bool copiesHideMore = !copyHiddenSectionNames.empty() && fixTargets_.size() > 1;
        if (copiesHideMore) {
            if (!hiding) {
                uncommentedTxt = ctx_->fileTxt();
                hiding = true;
            }

            std::unordered_set<std::string> copyHide = toHide;
            copyHide.insert(copyHiddenSectionNames.begin(), copyHiddenSectionNames.end());
            ctx_->setFileTxt(uncommentedTxt);
            ctx_->hideOriginalSections(copyHide);
            copySrcTxt = ctx_->fileTxt();
        }

        // A COPY THAT REPEATS THE MOD'S OWN FILE IS NOT WRITTEN (2026-10-08). A copy exists to draw an
        // object the mod's own file cannot (see copyPreamble); one whose every section is already in
        // group 0, word for word, draws nothing new and only declares the same hashes a second time.
        // A file that draws none of the mesh hits this whenever its fixer splits objects:
        // CherryHutao6's textures.ini, which only watches the position hash, came out as a
        // texturesRemapFix1.ini repeating that watcher. Dropped from fixTargets_ too, which stays
        // parallel to fixedContents_.
        const std::string group0Txt = (fixTargets_.size() > 1) ? groupToStr(0) : std::string();
        FixTargets keptTargets;

        for (std::size_t i = 0; i < fixTargets_.size(); ++i) {
            std::string content = groupToStr(i);
            if (i > 0 && StringTools::strip(MigotoFixerDetail::dropRepeatedSections(group0Txt, content)).empty()) {
                continue;
            }
            keptTargets.push_back(fixTargets_[i]);

            // ---- one .ini file, several fixers ----
            //
            // This fixer renders the file's WHOLE new content, and IniFile::fix keeps the last
            // content it is handed for a given path. With one fixer per file that is right; with
            // two it would silently throw the first away. So each fixer contributes its own block
            // to a shared accumulator and renders everything in it, which makes the last render the
            // complete one -- see IniFixingContext::priorFixBlocks for the whole story.
            //
            // Deliberately BEFORE the boilerplate and the source text: those wrap the accumulated
            // blocks once, not once per fixer, so the file gets one credit header rather than one
            // per target.
            const std::string blockKey = fixKey(i, fixTargets_[i]);

            // The fix's own sections, which belong to no copied object -- see appendedSections. Group
            // 0 only: this is written once per .ini file, not once per generated copy.
            //
            // INSIDE the fix's block, before the boilerplate wraps it. Appended after the closing
            // line, these sections sat outside every region the remover takes whole, so undoing a
            // fix left them behind -- a skip on one of the skin's own ib hashes, which then hid that
            // component of the unmodded skin.
            // Appended text without what the file already declares word for word, when asked
            const auto appendTo = [this](const std::string& content, const std::string& appended) {
                const std::string kept = (appendedSectionsDropRepeats && !content.empty())
                    ? MigotoFixerDetail::dropRepeatedSections(content, appended) : appended;
                if (content.empty()) {
                    return kept;
                }
                return StringTools::strip(kept).empty() ? content
                                                        : std::string(StringTools::rstrip(content)) + "\n\n" + kept;
            };

            if ((i == 0 || appendedSectionsInCopies) && !appendedSections.empty()) {
                content = appendTo(content, appendedSections);
            }

            // ...and what belongs to this one file -- see appendedSectionsPerGroup
            const auto ownSections = appendedSectionsPerGroup.find(i);
            if (ownSections != appendedSectionsPerGroup.end() && !ownSections->second.empty()) {
                content = appendTo(content, ownSections->second);
            }

            // The target's heading AFTER the appended sections, so they sit inside its `; ***** X *****` block
            // with the fix's other sections -- labelled first, they landed after the block's closing line
            // (the component template's hide and side-mesh sections, 2026-09-26).
            if (fixingCtx.labelTargets) {
                content = labelTargetBlock(content);
            }

            if (fixingCtx.priorFixBlocks != nullptr) {
                std::string& accumulated = (*fixingCtx.priorFixBlocks)[blockKey];

                content = MigotoFixerDetail::dropRepeatedSections(accumulated, content);
                if (content.empty()) {
                    content = accumulated;
                } else if (!accumulated.empty()) {
                    content = accumulated + "\n\n" + content;
                }

                accumulated = content;
            }

            if (withBoilerPlate) {
                content = ctx_->addFixBoilerPlate(content);
            }

            if (withSrc) {
                // rstrip'd first: the separator below is added on EVERY run, while the removal that
                // precedes it does not take the previous run's trailing whitespace back out. Left
                // alone, each fix appends another blank line to the same .ini file -- small, but it
                // grows without bound and makes two runs of the same fix differ byte for byte.
                content = std::string(StringTools::rstrip(i == 0 ? srcTxt : copySrcTxt)) + "\n\n" + content;
            }

            // Copies only. Index 0 is the mod's own .ini file -- it was already there and needs no
            // note explaining its existence; every later index is a file this fix invented.
            //
            // Outermost, after the boilerplate and the source text, so it is the first thing in the
            // file rather than buried under a section the reader has to scroll past.
            if (i > 0 && !copyPreamble.empty()) {
                content = copyPreamble + "\n\n" + content;
            }

            fixedContents_.push_back(content);

            // Two separate questions, and only the first can be unanswerable: an .ini file built
            // from raw text has nowhere to write, but its fix still belongs in the result.
            const std::optional<std::string>& target = fixTargets_[i];
            if (target.has_value()) {
                ctx_->writeFixedFile(*target, content);
            }

            result[fixKey(i, target)] = content;
        }
        fixTargets_ = std::move(keptTargets);

        if (hiding) {
            ctx_->setFileTxt(std::move(uncommentedTxt));
        }

        ctx_->setIsFixed(true);
        return result;
    }
}

#endif
