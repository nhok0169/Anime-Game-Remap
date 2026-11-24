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

// -----------------------------------------------------------------------------
// Standalone test for IniSectionGraph::uncoveredWhere / usedWhere and GraphCollect::covers.
//
// The .ini here belongs to no game: a line `bind = yes` is a binding that covers, `bind = no` one that replaces it without
// covering, `use` reads the state at its line and `mark` reads it at the end of the walk. Each case is one the two older
// answers get wrong: IfContentPartColouring forgets a binding made inside an `if` once the block ends (case 3), and
// isKeyFullyCover / the GraphTools must-dataflow neither read line order (case 2) nor see two `if`s on one variable go
// together (case 5).
//
// Compile directly (after `vcvarsall.bat x64`), as IniSectionGraph_RunQuery_test.cpp is. Exits non-zero on any failure.
// -----------------------------------------------------------------------------

#include <cstdio>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

#include <tsl/ordered_map.h>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/constants/LineUse.h"
#include "AGRemapCore/model/IniSectionGraph.h"
#include "AGRemapCore/model/iftemplate/IfTemplate.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollect.h"
#include "AGRemapCore/tools/z3/Z3Context.h"
#include "AGRemapCore/tools/z3/Z3Predicate.h"

namespace AGRC = AGRemapCore;

namespace {
    int failures = 0;

    void check(bool condition, const std::string& description) {
        std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", description.c_str());
        if (!condition) {
            ++failures;
        }
    }

    using Section = AGRC::IfTemplate<std::string, std::string>;
    using Graph = AGRC::IniSectionGraph<std::string, std::string>;
    using KVPs = tsl::ordered_map<std::string, std::vector<std::pair<long long, std::string>>>;
    using RawPart = std::pair<int, std::variant<std::string, KVPs>>;
    using Line = std::pair<std::string, std::string>;

    AGRC::IfTemplateRunConfig<std::string, std::string> runConfig() {
        return AGRC::IfTemplateRunConfig<std::string, std::string>{
            AGRC::IniKeywords::Run,
            [](const std::string& val) { return val; },
            [](const std::string& name) { return name; }};
    }

    // a section written as text: a line holding a space-free "if ...", "else if ...", "else" or "endif" is a branch, any
    // other "key = value" a line of a part
    std::vector<RawPart> parts(const std::vector<std::string>& lines) {
        std::vector<RawPart> raw;
        KVPs current;
        long long index = 0;
        int id = 0;
        auto flush = [&]() {
            if (!current.empty()) {
                raw.emplace_back(id++, current);
                current = KVPs();
                index = 0;
            }
        };
        for (const std::string& line : lines) {
            if (line.rfind("if ", 0) == 0 || line.rfind("else", 0) == 0 || line == "endif") {
                flush();
                raw.emplace_back(id++, line);
                continue;
            }
            const std::size_t eq = line.find(" = ");
            const std::string key = eq == std::string::npos ? line : line.substr(0, eq);
            const std::string value = eq == std::string::npos ? "" : line.substr(eq + 3);
            current[key].emplace_back(index++, value);
        }
        flush();
        return raw;
    }

    struct Ini {
        AGRC::Z3Context z3;
        std::vector<std::unique_ptr<Section>> owned;
        std::unordered_map<std::string, Section*> sections;

        void add(const std::string& name, const std::vector<std::string>& lines) {
            owned.push_back(Section::build(parts(lines), runConfig(), name, nullptr, &z3));
            sections[name] = owned.back().get();
        }

        std::unique_ptr<Graph> graph(const std::string& root) {
            return std::make_unique<Graph>(sections, std::vector<std::string>{root}, runConfig(), true, false, &z3);
        }
    };

    AGRC::LineUse useOf(const std::string& key, const std::string&) {
        return key == "use" ? AGRC::LineUse::Here : key == "mark" ? AGRC::LineUse::AtEnd : AGRC::LineUse::Unused;
    }

    std::optional<bool> bindingOf(const std::string& key, const std::string& value) {
        return key == "bind" ? std::optional<bool>(value == "yes") : std::nullopt;
    }

    // whether every use of the section 'root' of 'ini' is covered
    bool coveredAll(Ini& ini, const std::string& root, bool endIfUnused = false) {
        return !ini.graph(root)->uncoveredWhere(useOf, bindingOf, endIfUnused).isSatisfiable();
    }

    void testOrder() {
        std::printf("\ntestOrder\n");
        Ini a;
        a.add("TextureOverrideA", {"bind = yes", "use"});
        check(coveredAll(a, "TextureOverrideA"), "1. a binding before the use covers it");

        Ini b;
        b.add("TextureOverrideB", {"use", "bind = yes"});
        check(!coveredAll(b, "TextureOverrideB"), "2. a binding after the use does not");

        Ini c;
        c.add("TextureOverrideC", {"bind = yes", "bind = no", "use"});
        check(!coveredAll(c, "TextureOverrideC"), "3. the last binding decides: one that does not cover replaces it");

        Ini d;
        d.add("TextureOverrideD", {"bind = yes", "use", "bind = no", "use"});
        check(!coveredAll(d, "TextureOverrideD"), "4. a second use after a replacing binding is uncovered");
    }

    void testBranches() {
        std::printf("\ntestBranches\n");
        Ini a;
        a.add("TextureOverrideA", {"if $x == 0", "bind = yes", "else", "bind = yes", "endif", "use"});
        check(coveredAll(a, "TextureOverrideA"), "5. an if / else that binds in both branches covers the use after it");

        Ini b;
        b.add("TextureOverrideB", {"if $x == 0", "bind = yes", "endif", "use"});
        check(!coveredAll(b, "TextureOverrideB"), "6. an if with no else leaves the other states uncovered");

        Ini c;
        c.add("TextureOverrideC", {"if $x == 1", "bind = yes", "endif", "if $x == 1", "use", "endif"});
        check(coveredAll(c, "TextureOverrideC"), "7. two ifs on one variable go together");

        Ini d;
        d.add("TextureOverrideD", {"if $x == 0", "bind = yes", "else if $x == 1", "bind = yes", "endif", "use"});
        check(!coveredAll(d, "TextureOverrideD"), "8. a chain with no else keeps the state where none of its tests holds");

        Ini e;
        e.add("TextureOverrideE", {"if $x == 0", "bind = yes", "else if $x == 0", "bind = no", "else", "bind = yes", "endif", "use"});
        check(coveredAll(e, "TextureOverrideE"), "9. an else if never runs where an earlier branch's test holds");
    }

    void testCalls() {
        std::printf("\ntestCalls\n");
        Ini a;
        a.add("TextureOverrideA", {"run = CommandListA", "use"});
        a.add("CommandListA", {"bind = yes"});
        check(coveredAll(a, "TextureOverrideA"), "10. a call binds at its line");

        Ini b;
        b.add("TextureOverrideB", {"use", "run = CommandListB"});
        b.add("CommandListB", {"bind = yes"});
        check(!coveredAll(b, "TextureOverrideB"), "11. a call after the use binds too late");

        Ini c;
        c.add("TextureOverrideC", {"if $x == 1", "run = CommandListC", "endif", "use"});
        c.add("CommandListC", {"bind = yes"});
        check(!coveredAll(c, "TextureOverrideC"), "12. a call under an if binds only where its caller runs");

        Ini d;
        d.add("TextureOverrideD", {"run = CommandListD", "use", "bind = no", "run = CommandListD", "use"});
        d.add("CommandListD", {"bind = yes"});
        check(coveredAll(d, "TextureOverrideD"), "13. a list called from two places is walked at each");

        Ini e;
        e.add("TextureOverrideE", {"bind = yes", "run = CommandListE"});
        e.add("CommandListE", {"use", "run = CommandListF"});
        e.add("CommandListF", {"run = CommandListE"});
        check(coveredAll(e, "TextureOverrideE"), "14. a call cycle is cut");
    }

    void testEnd() {
        std::printf("\ntestEnd\n");
        Ini a;
        a.add("TextureOverrideA", {"mark", "bind = yes"});
        check(coveredAll(a, "TextureOverrideA"), "15. a read at the end sees a binding written after its line");

        Ini b;
        b.add("TextureOverrideB", {"if $x == 1", "mark", "endif", "if $x == 1", "bind = yes", "endif"});
        check(coveredAll(b, "TextureOverrideB"), "16. a read at the end is asked only where its line runs");

        Ini c;
        c.add("TextureOverrideC", {"if $x == 1", "bind = yes", "endif"});
        check(coveredAll(c, "TextureOverrideC"), "17. no use: nothing to cover");
        check(!coveredAll(c, "TextureOverrideC", true), "18. no use and endIfUnused: the end reads every state");

        Ini d;
        d.add("TextureOverrideD", {"if $x == 1", "use", "endif"});
        AGRC::Z3Predicate used = d.graph("TextureOverrideD")->usedWhere(useOf);
        check(used.isSatisfiable() && (!used).isSatisfiable(), "19. usedWhere: the states the use runs in, and only those");
    }

    void testCovers() {
        std::printf("\ntestCovers\n");
        using Row = AGRC::GraphCollect<>::Row;
        Ini a;
        a.add("TextureOverrideA", {"if $x == 1", "use", "endif"});
        a.add("TextureOverrideB", {"if $x == 1", "bind = yes", "else", "bind = yes", "endif"});
        AGRC::Z3Predicate used = a.graph("TextureOverrideA")->usedWhere(useOf);
        // a row's condition: the binding's branch, read off the walk of the second section
        std::vector<AGRC::Z3Predicate> branches;
        std::unique_ptr<Graph> bindGraph = a.graph("TextureOverrideB");          // alive while it is walked
        auto walk = bindGraph->iterByQuery();
        while (walk.next()) {
            if (!walk.value().part->getVals("bind").empty()) {
                branches.push_back(walk.value().query);
            }
        }
        check(branches.size() == 2, "20. the two branches read off the walk");
        if (branches.size() != 2) {
            return;
        }
        Row first, second, plain;
        first.condition = branches[0];
        second.condition = branches[1];
        check(AGRC::GraphCollect<>::covers({first}, used), "21. covers: a row holding where the section draws");
        check(!AGRC::GraphCollect<>::covers({second}, used), "22. covers: a row holding only elsewhere");
        check(!AGRC::GraphCollect<>::covers({first}), "23. covers: one branch is not every state");
        check(AGRC::GraphCollect<>::covers({first, second}), "24. covers: both branches are");
        check(AGRC::GraphCollect<>::covers({plain}, used), "25. covers: a row with no condition holds everywhere");
        check(!AGRC::GraphCollect<>::covers({}, used), "26. covers: no row covers a satisfiable state");

        Ini elsewhere;                                  // its own Z3Context
        elsewhere.add("TextureOverrideC", {"if $x == 1", "bind = yes", "else", "bind = yes", "endif"});
        Row foreign;
        std::unique_ptr<Graph> otherGraph = elsewhere.graph("TextureOverrideC");
        auto walkOther = otherGraph->iterByQuery();
        while (walkOther.next()) {
            foreign.condition = walkOther.value().query;
        }
        check(!AGRC::GraphCollect<>::covers({foreign}, used), "27. covers: a row of another context holds in no state");
    }
}


int main() {
    testOrder();
    testBranches();
    testCalls();
    testEnd();
    testCovers();

    std::printf("\n%s\n", failures == 0 ? "ALL PASSED (0 failure(s))"
                                         : (std::to_string(failures) + " test(s) FAILED").c_str());
    return failures == 0 ? 0 : 1;
}
