# Tools

The maintainer tooling under [`Tools/`](../../Tools) --- the builders, the CI pipeline, the script,
and the shared `AGRemapUtils` library they all sit on. Every other file in
[AI Agent Help](../README.md) is about the API and its C++ core; this one is about the layer that
*builds and ships* it.

Read this before touching anything under `Tools/`, and read
[Overview](../Overview/CLAUDE.md)'s "Working a feature or bug request here" first regardless.

## Nothing tests these tools, and they rot in one specific way

**Run the tool before you change it.** Not as a formality --- as the first step, expecting it to be
broken. There is no suite over `Tools/`, nothing in CI exercises most of it, and a tool can sit
broken for months because the only person who would notice is whoever next runs it.

On 2026-09-10 a session that set out to add one flag found **three separate tools that could not
run at all**, all broken by the same event: the API's package moved from `api/src/FixRaidenBoss2` to
`api/src/py/FixRaidenBoss2` when the C++ and Cython layers arrived, and nothing that pointed at the
old location was updated.

| What | How it failed | Nothing said so because |
| --- | --- | --- |
| `ScriptBuilder` | `import src.FixRaidenBoss2.main` --- `ModuleNotFoundError` on line 18 | it is only run when cutting a release |
| `APIMirrorBuilder` | `buildMirrorInit()` opened `<apiFolder>/__init__.py`, which no longer existed --- `FileNotFoundError` | same |
| `ScriptSrcFolder` | derived from the API's *module* path, so the script build's **output folder** silently moved to `script build/src/py/FixRaidenBoss2` | it is a path constant; nothing reads it until a build writes there |

The third is the shape to fear: not a crash, a **silently relocated output**. Two of these were
found only because the session happened to run the tool; the third only because the run then failed
one step later.

**So: `py -3 main.py --help` at minimum, and ideally a real run into a scratch directory, before you
form any opinion about what a tool does.** A tool whose paths point at a layout that has since moved
will often fail in a way that looks like *your* change broke it.

### The corollary: check the output, not the exit code

`APIMirrorBuilder` did not merely produce a stale `pyproject.toml` --- it produced one that **no TOML
parser would accept**: a duplicate `dependencies` key, entries re-quoted as `""numpy>=1.26.4""`, and
no comma between array entries (a single-dependency list hid that one for as long as there was only
one dependency). It exited 0 every time. `tomli` and `tomlkit` are installed in this dev environment
for exactly this kind of check, though deliberately **not** dependencies of `AGRemapUtils`.

## How a tool is put together

```
Tools/<Name>/
  main.py              the entry point, and the ONLY entry point
  README.md
  requirements.txt
  <Name>/              the package: constants/, exceptions/, CommandBuilder.py, ...
    constants/Paths.py
```

Two conventions carry real weight:

- **Every tool reaches its siblings by a path relative to the *current working directory*, not to
  `__file__`** --- `UtilitiesPath = os.path.join("..", "Utilities", "src", "AGRemapUtils")`, then
  `sys.path.insert`. This works only because every tool sits at the same depth directly under
  `Tools/`, which is also why the `CIPipeline` can run another tool's `main.py` as a subprocess and
  have that tool's relative paths still resolve. **Put a new tool directly under `Tools/`**; nesting
  it one level deeper breaks every sibling path it uses.
- **Anything that must survive a `chdir` is computed from `__file__`.** `APIBuilder` `os.chdir`s
  into the API during its build, so its `PathToProject` is an `os.path.abspath` off `__file__`.
  Mixing the two conventions in one file is how a tool ends up working from one directory and not
  another.

A tool's command uses `Utils.commands.BaseCommandBuilder`, which calls `_addArguments()` **from
inside its own `__init__`** --- so anything a subclass sets *after* `super().__init__()` arrives too
late to be read. Configuration for a command therefore lives on the **class**, not the instance;
`Utils.commands.BuildEnvCommandBuilder` is the worked example.

## `AGRemapUtils` is a published package

`Tools/Utilities` is on PyPI as `AGRemapUtils`, which constrains it in ways the other tools are not:

- **Keep its dependencies light.** They are `ordered-set` and `directory-tree`. The `.toml` handling
  in `Utils/toml/TomlFile.py` is deliberately text-based rather than pulling in a parser for this
  reason. Do not add a dependency casually.
- **`Utils/constants/toolStats.py` is the source of truth for versions**, and `ToolStatsUpdater`
  propagates them into each `pyproject.toml`. Bump the version *there* and run the updater --- hand
  editing a `.toml` is what left `toolStats.py` on 1.0.5 while `Tools/Utilities/pyproject.toml`
  said 1.0.6, so that running the updater would have silently **downgraded** it.

What lives in it that you are likely to want:

| Area | What |
| --- | --- |
| `files/SourceFile.py` | the keyword-section reader (below). `python/PyFile.py` subclasses it and adds import parsing |
| `credits/CreditsUpdater.py` | the credits walk behind `APIBuilder --addCredits` |
| `toml/TomlFile.py` | sections and whole `key = value` assignments as text, formatting and comments preserved. **Not a parser** --- do not read values out of it |
| `toolStatsUpdater/TomlUpdater.py` | writes name/version/dependencies. **Scoped to `[project]`** |
| `commands/` | `BaseCommandBuilder`, `BuildEnvCommandBuilder` |
| `pipeline/` | `Pipeline` and `Stage` |
| `scriptBuilder/ScriptBuilder.py` | the topological compile |

### `TomlUpdater` is scoped to `[project]` for a reason

Its version pattern used to be `(?<=version)\s*=.*`, matched against the whole file --- so a run
over the API's own `pyproject.toml` rewrote `cmake.version = ">=3.18"` into the software's version.
`ToolStatsUpdater` is CIPipeline's last stage, so that fired on every pipeline run. **Keys are not
unique across a `.toml` file; scope any edit to its section.**

## The keyword sections, and the trap in them

Source files across this repo are divided by comment keywords --- `##### Credits`,
`##### ExtImports`, `##### LocalImports`, `##### Script`, each with an `End` partner. `SourceFile`
reads them; `ScriptBuilder` concatenates the `Script` sections in topological order;
`--addCredits` rewrites the `Credits` ones.

**The keywords are matched as a SUBSTRING of a line, not as a whole line.** That is a feature --- it
is what lets `// ##### Credits` work in C++ with the same keyword table as python. It is also a
landmine:

> A comment reading `# ScriptEnv: The environment this script was built for` contains `# Script`,
> so it **opens a section that never closes**, and the build dies with
> `Missing closing keyword for type: Script`.

This repo's own `# Name: description` comment convention makes that easy to write by accident, and
it cost a build in the session that introduced it. `MissingKeyWord` and `InvalidKeyWordType` now name
the **file and line**, so the next occurrence is a five-second fix --- but the way to avoid it is to
not start a comment with `# Script`, `# Credits`, `# ExtImports` or `# LocalImports`.

The credits convention itself --- which files carry a block, the include-guard placement rule for
headers, and why `--addCredits` maintains blocks but cannot create one --- is in
[Overview](../Overview/CLAUDE.md)'s "Every source file in `api/src` carries a credits block".

## The script does not contain the API any more

**This is the biggest structural change in this layer, and old notes describing the script as "the
API flattened into one file" are stale (changed 2026-09-10).**

The API is a C++/Cython/python project, and a single `.py` file cannot carry a compiled extension
module. So the script *reaches* the API instead of containing it, and went from **31732 lines to
490**.

```
Tools/Script/          the script's own source -- a tool like any other
  Script/
    constants/         BuildEnvs (dev/prod), BuildData (the values compiled in)
    controller/        the options the script adds ON TOP OF the API's
    apiRefs/           BaseApiRef -> PathApiRef (dev) | PackageApiRef (prod)
Tools/ScriptBuilder/   compiles the above into 'script build/src/FixRaidenBoss2/AGRemap.py'
```

**Where an option goes depends on whose option it is.** An option about *remapping* belongs to the
API's `controller/CommandBuilder.py` and the script inherits it for free. An option about *how the
script gets the API* belongs in `Tools/Script`.

`--env/-e` on the `ScriptBuilder` decides how a build reaches the API, and **defaults to `dev`**:

- **`dev`** --- a path relative to the compiled script, worked out at build time and written with
  `/` rather than `os.sep` so a script compiled on one OS still finds the API on another.
- **`prod`** --- downloaded from pypi at runtime, the same shape as the API's own `PackageManager`.
  **It installs and imports the MIRROR, `AnimeGameRemap`, not `FixRaidenBoss2` (2026-10-05, the
  maintainer's call)**: the mirror re-exports the API and pins `FixRaidenBoss2==<its own version>`,
  so pip brings the API along and an upgrade of one moves both. `BuildData.ApiMirrorPackage`
  (`{{API Mirror Package}}`, filled from `APIMirrorStats.name`) is the prod name; `ApiPackage` stays
  `FixRaidenBoss2` for `dev`, which imports the repo's `api/src/py` directly -- the mirror's
  `__init__` is regenerated only by the pipeline, so routing dev through it would test a stale
  export list. The two packages share version numbers on pypi, so the 4.6.4 rule below holds for both.
  This build also gains `--disableUpdate/-dup` and `--preRelease/-pre`. **It updates the API on
  every run by default (2026-10-04)** -- users asked for that over the old opt-in `--update/-up`,
  which was there to avoid a download per run; `--disableUpdate` is the opt-out. **An installed
  version at or below `4.6.4` (the last pure-Python release) counts as NOT installed**
  (`PackageApiRef.isInstalled`), so it is upgraded even under `--disableUpdate`. The check uses
  `find_spec` + `importlib.metadata`, never an import -- importing the old version would leave it
  in `sys.modules` and the run would use it after pip upgraded the package. An API with no pip
  metadata (`PYTHONPATH=<repo>/api/src/py`) counts as installed.

Four things about that design are load-bearing and easy to undo by accident:

1. **The prod options are registered twice, deliberately.** The script must read them *before the
   API exists* --- one of them decides whether the API is downloaded at all --- so they go into a
   throwaway parser first, and then into the API's own command through `remapMain`'s `commandSetup`
   hook. That second registration is what puts them in the same `--help` as every API option, and
   what stops the API's parser rejecting them as unrecognised.
2. **The throwaway parser runs with `allow_abbrev=False`.** With abbreviations on, argparse matches
   a shortened form of an *API* option onto one of the script's and swallows it.
3. **Every placeholder in `BuildData.py` is a string.** That module has to be valid python *before*
   anything is filled in, because `ScriptBuilder` imports the package to work out the order to write
   it out in. A placeholder that is not itself parseable stops the script being built at all.
4. **`--help` does not fetch the API (2026-10-04).** The pre-parser also notes `-h/--help`, and when
   the API reference's `canShowFullHelp` says no -- a `prod` build whose package is not installed
   -- `remapMain` prints `CommandBuilder.printHelp`'s page of the script's own
   options, with the reference's `getHelpNote` underneath, and returns. Before this, asking for help
   on a fresh machine pip-installed the whole API first. Test it in a scratch `venv`; for an
   installed one without a download, see step 3 of the loop below.

**`script build/` is the end-user deliverable, so what is committed there must be a `prod` build.**
A `dev` build looks for `../../../api/src/py` on the user's machine, which exists on nobody else's.
This is why **the `CIPipeline` defaults to `prod` while the `ScriptBuilder` defaults to `dev`** --- the
pipeline writes what gets committed, and the ScriptBuilder on its own is what you reach for while
working *on* the script. Running the ScriptBuilder directly therefore leaves a non-shippable script
in a tracked folder; check `EnvName` in the compiled script before committing it.

### Changing the script: the loop, and seven things it will not tell you (2026-10-04)

A script request is usually small, and the whole loop is ten minutes once you know it:

1. Edit `Tools/Script/Script/...` (CRLF files; the `Edit` tool keeps them CRLF).
2. Compile a SHIPPABLE build: `cd Tools/ScriptBuilder && py -3 main.py --env prod`. In the Bash tool
   `python` is the Microsoft Store alias and prints "Python was not found" -- use `py -3`.
3. Run the compiled `script build/src/FixRaidenBoss2/AGRemap.py`, not `Tools/Script/main.py`: the
   latter is always the `dev` path and cannot show a `prod` behaviour. For "the API is not
   installed", use a scratch venv (`py -3.X -m venv <scratchpad>/venv`) -- do NOT trust a dev Python
   to lack it: on 2026-10-05 the Xeon's `py -3` had `AnimeGameRemap` 5.0.0 installed from pypi (a
   free test of the real installed path; `pip show AnimeGameRemap` first). For "the API IS installed"
   without a download, a prod build needs BOTH folders, since it imports the mirror:
   `PYTHONPATH="<repo>/apiMirror/src;<repo>/api/src/py"` (`;` on Windows) in front of `py -3.X`. **`3.X`
   must be the Python the API's `.pyd` was built for** -- read it off `ls api/src/py/FixRaidenBoss2/*.pyd`
   (`core.cp39-...` on the laptop, where `py -3.13` does not exist and fails with "No suitable
   Python runtime found"), not off this line. **Never
   run a `prod` script without `-h` in a venv lacking the API unless you mean it**: it pip-installs.
4. `git diff --stat` the compiled script: the three build stamps always change; anything else should
   be exactly your source change, and `EnvName = "prod"`.

What the code will not tell you:

* **The ScriptBuilder compiles only modules IMPORTED from `Script/main.py`** (it scans `sys.modules`
  after importing it). A new file that nothing imports is silently left out of the compiled script.
  Every file also needs the `##### Credits` / `ExtImports` / `LocalImports` / `Script` sections
  (copy the header of a sibling), and every module's names end up in ONE namespace in the flat file.
* **The compiled package's `__init__.py` exports are copied from `Tools/Script/Script/__init__.py`**,
  a hand-kept list. An internal helper (`CommandFormatter`) need not be added; a public class must.
* **The pre-parser's leftover arguments are thrown away.** The API's `CommandBuilder.parse()` reads
  `sys.argv` itself, so the script's pre-parser may recognise any flag (it notes `-h/--help`) without
  hiding it from the API -- and conversely, filtering `remainingArgs` changes nothing the API sees.
* **`--help` with the API installed goes through `load()` -> `prepare()`** before the API prints
  its help, so anything `prepare` downloads or updates also runs on a plain `-h`. The 2026-10-04
  default-update change did exactly that until `-h` was tested with the API on `PYTHONPATH` and a
  wall of pip output came back; `prepare` now skips the update when `args.help` is set. Test `-h`
  in BOTH states after touching `prepare`.
* **Test the download decision without the network: load the COMPILED script with
  `importlib.util.spec_from_file_location`, replace its `subprocess.run` with a recorder, and call
  `PackageApiRef.prepare` on a hand-made `argparse.Namespace`** (stub `isInstalled`, or
  `importlib.util.find_spec` + `importlib.metadata.version` for the version gate) -- a table of
  (installed, version, flags) -> pip calls in seconds. A real pip run from an agent shell failed
  with `CERTIFICATE_VERIFY_FAILED` on one machine and worked on the other (2026-10-20), and a
  failing pip does NOT raise (`subprocess.run` without `check`): the script falls through to
  whatever is importable, so a "clean" run says nothing about whether it updated.
* **pip is ALWAYS run as `[sys.executable, "-m", "pip", ...]` in a subprocess, never `pip.main`
  (2026-10-20).** An in-process `pip.main` prints "pip is being invoked by an old script wrapper",
  and pip 26.2 also leaves an audit hook in the caller that flags EVERY import made after the
  install. A user on Python 3.14 got 133 `DEPRECATION: Unexpected import of 'FixRaidenBoss2...'`
  lines, one per API module the script imported, and pip 26.3 turns that into an error
  (pypa/pip#13842). There were three sites: the script's `PackageApiRef`, the API's
  `tools/PackageManager.py` and AGRemapUtils' `PipUpdater`. Grep for `pip._internal` before adding a
  fourth. **The reproduction is cheap and real**: a scratch venv with `pip install -U pip` (>= 26.2),
  then run the COMPILED script from an empty folder (cwd is the mod folder, so nothing gets fixed),
  and count `^DEPRECATION` in its output. The previous build (`git show HEAD:<path>`) has to show the
  warnings in that same venv, or the zero from the new build proves nothing.
  A pip install's own "Failed to remove contents in a temporary directory" lines come from the
  user's temp folder permissions (sandboxed shells), not from us.
* **Renaming one of the script's own options touches seven hand-kept places**, none generated:
  the two enums (`CommandOpts` / `ShortCommandOpts`), `PackageApiRef`, the option tables in
  `api/README.md`, `apiMirror/README.md` and `Docs/src/commandOpts.rst`, the env tables in the
  `Script`, `ScriptBuilder` and `CIPipeline` READMEs, and this guide plus Documentation's line
  naming them. Grep the repo for the old long AND short form (`-up\b`) before calling it done,
  then recompile the `prod` script -- it is tracked and carries the old strings until you do.
* **The script cannot import anything from the API to build its own output** -- the point of a
  pre-API path is that the API may not exist. Strings the two share (the help description, the docs
  URL in `constants/Links.py`) are duplicated on purpose.

## The CIPipeline

Four stages, in order:

1. **Building API and Docs** --- `APIBuilder -d`
2. **Compiling Script** --- `ScriptBuilder`, handed the pipeline's `--env`
3. **Compiling API Mirror** --- `APIMirrorBuilder`
4. **Updating Software Metadata** --- `ToolStatsUpdater`

`--env/-e` is the same option as the ScriptBuilder's, **but defaults to `prod`** rather than `dev`
(see above), and is handed down **only to the stages that take one** --- today just the script. The `APIBuilder` deliberately does
*not* get it: its environments are a different set (`dev`/`core`/`cibuildwheel`), and the production
wheels come from cibuildwheel in the publish workflow rather than from the `APIBuilder`.

**The `APIBuilder`'s `--env` reaches CMake since 2026-10-04, and before that it did NOTHING.** It was parsed,
validated and stored, and no step read it -- every environment ran the same build, while its help promised
a core-only build. `CmakeBuildEnv` (`constants/BuildEnv.py`) now maps it onto the API's `BUILD_MODE` cache
option: `dev` -> `python_dev`, `cibuildwheel` -> `cibuildwheel`, `core` -> `core_sdk` (the CMake comment
says `coresdk`; the code compares `core_sdk`). Passing it exposed that **`core_sdk` had never configured**:
a STATIC `AGRemapCore` carries even its `PRIVATE` dependencies in its link interface, so CMake exports it
only alongside them, and every one of them is vendored with its own install switched off. The core's
`CMakeLists.txt` now collects them by walking the link graph (`agremap_collect_link_targets` -- the set is
per platform: Compressonator's SSE / AVX / AVX512 libraries on Windows, the no-SIMD stand-in elsewhere),
installs and exports them with the library, wraps their raw source-tree include paths as `BUILD_INTERFACE`
(CMake rejects those in a package), and ships `tsl/` and `compressonator.h`, which the public headers
include. `-e core` installs to `csdk` at the repo root, leaves the Python package's `.pyd` files alone (it
used to run `cleanInstalls()` on them first) and ignores `-d`. **The acceptance test is an OUTSIDE project**
-- `find_package(AGRemapCore)` against `csdk` + `cext/z3`, compile, link, run -- not a clean configure: the
configure passed one round before the install was usable. The README's "Environments" section has the recipe.

**Stage 1 changes what a pipeline run costs.** It compiles C++ and Cython, so it needs `cmake`,
`ninja` and `doxygen` on `PATH` and, on Windows, the MSVC environment already initialized in the
same shell --- the pipeline now fails at stage 1 where it used to run anywhere. And because it runs
with `-d`, **it regenerates the tracked `core/xml` and `core.pyi` on every run** (~966 files). See
[Building](../Building/CLAUDE.md)'s `-d` section for when to keep those; the short answer for a
tooling change is that you do not.

**Running it on Windows, done end to end on 2026-10-02 (the 12-thread laptop): ~10 minutes, exit 0.** Put the
whole run in a `.bat` -- `call "<vcvarsall.bat>" x64`, `cd /d <repo>\Tools\CIPipeline`, then
`<the Python in cbuild/CMakeCache.txt's _Python_EXECUTABLE> main.py` -- and launch it from the **PowerShell** tool
with `cmd /c "<path>.bat" > <log> 2>&1`, in the background. Locate `vcvarsall.bat` with a `find` rather than
trusting a path (it was VS 18 **Community** under `Program Files` here). A harmless `'vswhere.exe' is not
recognized` line comes out of vcvarsall; `where cl cmake ninja doxygen` in the `.bat` is the real check. Then
**read the artifacts, not the exit code**: the log should show ninja building and `Linking ... core.cpXX-*.pyd`,
and the `.pyd`'s mtime should be the run's. What a run with no source change leaves behind:

* `core/xml` -- byte-identical to the committed one (hundreds of files LOOK modified; `git diff --ignore-cr-at-eol`
  says none are), so a real diff there means the XML was stale.
* the build stamps (`Datetime Ran` / `Run Hash` / `Build Hash`) in `script build/.../AGRemap.py` and
  `apiMirror/src/AnimeGameRemap/{__init__,__main__}.py` -- the maintainer commits those.
* **ONE line of `core.pyi` that is noise**: `IniKeywords.MatchKeys` is a set, and the stub generator prints it in
  whatever order the run hashes it. The maintainer's call is to leave that line out of the commit.

Check `EnvName = "prod"` in the compiled script before committing it.

## `ModHashFixer`: the first tool aimed at a MOD AUTHOR rather than at us (2026-09-22)

`Tools/ModHashFixer` repairs a WuWa mod whose textures have "broken". WWMI binds textures by hash,
Wuthering Waves REHASHES a texture between game versions, and once the hash an author exported stops
matching anything the game emits the override never fires and the surface draws with the GAME's own
art. Nothing is corrupt. The tool resolves each stale hash BACKWARDS to the role it played and
FORWARDS to that role's current hash, out of the history the library already carries in
`data/HashData.cpp` -- so it needs no frame dump. It is the Wuthering Waves counterpart of what
ORFix does for GI every version, and the maintainer reports that roughly half the WuWa mods they
have are in this state with no tool on gamebanana that addresses it.

It follows the layout in "How a tool is put together" (`main.py`, `README.md`, `requirements.txt`, a
`ModHashFixer/` package) and carries a notebook at `WuWa/WuWaModHashFixer.ipynb`, in the shape the
other tools' notebooks use --- `%pip install -r ../requirements.txt`, then Option A (pypi) or
Option B (a checkout's `api/src/py`).

Four things in it are worth copying into the next tool of this kind:

* **It reports and writes nothing by default.** `--apply` writes, keeping one backup per `.ini`, and
  `--undo` restores. The write is byte-exact on everything it does not mean to change: the round
  trip was verified by md5 before believing it, and it preserves the file's own line endings.
* **It never guesses.** A hash it can resolve by neither route below is REPORTED as unrecognised and
  left alone. The same goes for geometry hashes (`vb0`, `cb4`, the shape-key pair), skipped by
  default because a mod whose `vb0` is stale does not draw AT ALL, a different symptom, and
  rewriting those on a mod that does draw breaks what works.
* **It detects the character from the hashes, never from the folder name**, because a mod folder is
  named after whatever its author or the downloader called it.
* **THE CHECKOUT MUST WIN OVER AN INSTALLED COPY, and the obvious import order gets that wrong.**
  Writing `try: import FixRaidenBoss2 / except ImportError: <add the checkout>` looks right and is
  not: a STALE `FixRaidenBoss2` installed on the machine imports perfectly well, the fallback never
  runs, and the failure surfaces as `AttributeError: no attribute 'WWMIBuilder'` from somewhere
  unrelated. That happened here on the first run. Put the checkout on `sys.path` when there is one,
  and then ASSERT the API is new enough with a message that says what to do about it.

<br>

## THE HASH HISTORY MISSES THE BODY AND THE LEGS BY CONSTRUCTION, SO THE FIXER HAS A SECOND ROUTE (2026-09-22)

The first version of `ModHashFixer` resolved a stale hash only through `HashData`, and the
maintainer's report on it was that a mod's **body and legs were still wrongly textured** after a run
that had reported fourteen fixes. They were not unlucky: the tool's own output already named them,
as `c7a7ec1b` and `f869e47c` among its *unrecognised*, and those are exactly component 3's and
component 4's diffuses.

**The gap is a property of how the history was built.** Chisa's older generations came from
`wwmiHashHistory.py`, which identifies a mod's texture by correlating it against the game's own at
~1.00 -- and that only fires for a file the mod ships UNCHANGED. A mod that REPAINTS the torso, which
is most of them, never matched. So the roles most likely to be missing from the history are precisely
the ones a mod is most likely to have replaced, and a run reports every accessory fixed while the
body stays broken. **When a coverage gap lands this neatly on the thing being complained about, the
sampling that produced the coverage is the thing to look at.**

The second route types the FILE instead, and lands where the hash cannot: WWMI names every export
`Components-<N> t=<hash>.dds`, so the component is free, and the pixels give mask / normal / diffuse.
`Tools/ModHashFixer/ModHashFixer/TextureTyper.py`, `--no-by-file` to switch it off, and anything it
resolves is reported apart from the history's answers because it is an inference where the history is
a record.

**THREE VERSIONS OF THAT RULE WERE WRITTEN AND THE FIRST TWO WERE WRONG, WHICH ONLY THE AUDIT SAID.**
The history is a free oracle here -- every hash it explains is a labelled example -- so the route can
be run on those same files and compared, which is `Tools/ModHashFixer/audit.py` and should be re-run
after any change to the typer. The scores, over 157 mod folders:

| rule | agree | abstain | **disagree** |
| --- | --- | --- | --- |
| type each file on its own, by thresholds | 176 | 135 | **24** |
| pair a component's files to its roles by layout correlation | 114 | 220 | **1** |
| ...plus: the file must be named for that section's own hash | 104 | 231 | 0 |
| **shipped**: layout first, then "the only file of its component that reads as a diffuse" | 208 | 398 | **0** |

Four things that took, each of which is the general lesson:

* **A rule calibrated on the GAME's textures does not hold on repaints of them.** Every one of the
  first 24 was a KIND confusion inside the right component -- a hair normal read as a hair mask, a
  lower diffuse as a lower normal. The thresholds were lifted from the prototype, where they score
  17 of 17 on Chisa's own textures, and a mod's art simply does not keep those statistics.
* **Correlation against the game's texture identifies a COPY, not a repaint.** It is the strongest
  evidence available and it abstains completely on a new outfit: all three of Chisa16's component-3
  textures score ~0.0 against all three of Chisa's, because the outfit has its own UVs. It earns its
  place as the first stage and could never have been the only one.
* **Ask the question about the COMPONENT, not the file.** "Is this a mask?" needs a threshold to be
  right in absolute terms; "is this the only one of this component's three textures that reads as a
  mask?" does not. Counting files against roles is the wrong form of it -- a component may ship MORE
  than its own three, and Chisa16's lower body carries the shared red detail map as a fourth -- so
  the claim is made per kind, and an extra that reads as a normal map costs only the normal map.
* **Two roles is a coin flip dressed as a deduction.** The one surviving disagreement was a hair mask
  and a hair normal swapped, in a component where only two roles were known, so the kind rule alone
  chose between the two pairings with nothing checking it. The route now requires the full
  diffuse/normal/mask triple of roles before it will pair anything.

**And a bug that the audit could not see, because the audit called the API directly.** `plan()`
resolved both hashes correctly in a harness and `main.py` reported them unrecognised on the same mod:
`_fileOfSection` normpaths its paths while a glob of the mod folder keeps the spelling of the
argument, so `C:/x/y\z.dds` and `C:\x\y\z.dds` never compared equal and the lookup found nothing.
A backslash path was passed in the harness and a forward-slash one on the command line. `TextureTyper.key`
is the single normal form now. **A harness that constructs its own input is not exercising the entry
point**, which is this repo's oldest lesson arriving in a new place.

The two answers it produces on Chisa16 were then confirmed by something nobody had noticed: that
mod's author labels each texture section in Chinese, `; c3漫反射` and `; c4漫反射` -- "c3 diffuse"
and "c4 diffuse" -- against `upperDiffuse` and `lowerDiffuse`. Worth grepping a mod for comments
before concluding a role cannot be checked.

<br>

## A DANGLING `filename` IS WORSE THAN A STALE HASH, AND IT LOOKS LIKE NOTHING (2026-09-22)

The round after the file route went in, the same mod's **stockings** were still wrong. A stale hash
means the override never fires; a resource naming a file the mod does not ship means it **fires and
binds nothing**, so the surface draws with the game's own art while every hash in the file reads
correctly and every check that follows a hash passes. `ResourceTexture15` named `Components-4
t=0c153c12.dds`, absent, while `Components-4 t=ffa1f581.dds` -- named for that section's own hash --
sat beside it referenced by nothing. `ModHashFixer.danglingRepairs` repairs exactly that shape, and
it must run BEFORE the hash work, because the file route types the file a section *names*.

**Two guards, each of which fired on a real mod on the first survey.** A file with anything after
the hash is excluded (`Components-4 t=21f813ba off.dds` is how a modder DISABLES a texture, and
Chisa13 has one beside a live one -- repairing to it switches back on what its author switched off);
and a file of the same NAME elsewhere in the tree is excluded, because the path is the author's
business. With both, the rule fires **twice in 157 mod folders**, which is the right order of
magnitude for something that rewrites somebody's mod.

**THE DIAGNOSIS WAS WRONG TWICE FIRST, BOTH TIMES FROM COMPARING AGAINST THE WRONG ATLAS.** The mod
ships a lower mask of **three flat blocks at exactly 50/25/25** where Chisa's own holds 92 distinct
values, and it was read as a placeholder -- "a flat mask is not a neutral mask", the guide's own
warning, and the reason my guard refusing it was called accidentally right. That was backwards. A
WWMI mod **replaces the mesh and its UVs**, so the mod's atlas is laid out nothing like the
character's, and the only meaningful question is whether the mask describes the MOD's art:

| mask | says bare skin over | ...of which the mod's art is flesh-coloured |
| --- | --- | --- |
| the mod's own `ffa1f581` | 8.1% of the atlas | **95.2%** |
| Chisa's own `3f0e6f21` (what the game was using) | 23.9% | **44.2%** |

The mod's blocky mask is *correct for its own blocky UV layout*; the game's is misaligned, and the
55.8% it calls skin that is not flesh is the stockings, shaded with subsurface scattering. **A
statistic about a texture is only as good as the atlas it is measured against** -- the same lesson
as Creating Remaps' screenshot-mask section, arriving via UV layout instead of screen pixels. Render
the mask's channel over the MOD's own diffuse and the answer is one glance.

<br>

## `Tools/Misc`: the scripts the guides mention that were born outside the repo

The remap prototypes, the identity-mod generator, the Yelan hand-experiment scripts and the
maintainer's hand-made reference `.ini` pair, the Linux build script, and two diagnostics
(`modTally.py`, `boneCentroids.py`) -- each written next to the mod it operated on, on the
maintainer's machine, and copied here so another machine can read and run them. Its
[README](../../Tools/Misc/README.md) maps each file to the guide that uses it and says which copy
is the live one. Same rule as the rest of this folder: nothing tests it, run before you change.

## `Tools/GameView`: the one tool that drives the game

Its usage lives in [Game View](../GameView/CLAUDE.md); what matters when CHANGING it:

- **It breaks the sibling-path convention on purpose.** Every path is off `__file__`
  (`GameView/config.py`), because its elevated helper runs it from wherever `pythonw` was started.
  It imports nothing from `Utilities`.
- **Test an input or capture change against a harmless window first.** `-w <regex>` drives any
  window: a 20-line Tk window that logs its key and mouse events (see the README's verification
  notes) proves a change before it touches the game. Then prove it against the game, since UIPI and
  raw input only show up there.
- **Agents take turns through `GameView/scheduler.py`** (2026-12-22). A new command that touches the game or
  `Mods/` goes in `INTERACTIVE` / `_needsTurn`, and it waits with `clock.sleep`, never `time.sleep`: a
  sleep is where a command can be cut, and whatever it changed must be put back in a `finally` that
  already covers that sleep. The rules are a pure state machine on an injected clock. A change to them needs
  a test that FAILS without it: two of the first splitting tests passed against a scheduler that
  charged time per task. Run the tests with
  `py -3 -m unittest discover -s tests` from `Tools/GameView`.
- **The helper re-runs `main.py` in a fresh child per request**, so an edit takes effect without
  restarting it. A change to `helper.py` itself does need a `helper stop` + `helper start`, and the
  start needs the user's UAC click.

## `Tools/ModInstaller`: downloaded archives into a mods folder

"Here are the Charlotte mods I downloaded, put them in" is
`py -3 Tools/ModInstaller/main.py <archive folder> <mods folder> Charlotte`: each `.zip` / `.rar`
(WinRAR) / `.7z` becomes `Charlotte<i>`, numbered after the highest one already in the mods folder
or its parent (parked mods), wrapper folders flattened. Run `--dryRun` first and show the plan.
A `.modInstall.json` in each folder records the archive's sha256, so a re-run installs only new
downloads. Standard library only; see its README for the edge cases it was checked against.

## Traps that each cost real time

- **PowerShell's `Select-Object -First N` kills the native process it is reading.** The command
  reports **exit 255 / -1** and truncated output, which reads exactly like the program crashing.
  `py -3 script.py --help | Select-Object -First 16` "failed"; the same command piped to `Out-String`
  exited 0. Capture to a variable and inspect it, rather than trimming a native command's pipeline.
  This is [Overview](../Overview/CLAUDE.md) habit 10 --- validate a failing check --- in its most
  routine form.
- **`python` and `py -3` are different interpreters on this machine.** Measured 2026-09-10: bare
  `python` is **3.9.13**, while `py -3` is **3.9.3** at
  `AppData\Local\Programs\Python\Python39\python.exe`. `Stage` used to spawn the bare name, so every
  pipeline stage ran under a different interpreter than the developer's; it uses `sys.executable`
  now. Anywhere you spawn python, spawn `sys.executable`.
- **A pipeline's own output can arrive after the subprocess output it labels.** The parent's `print`
  sits in a buffer while a stage's subprocess writes straight to the same handle. `Pipeline` flushes
  before handing off; anything else that interleaves its own logging with a subprocess needs to do
  the same, or the log misattributes every line.
- **Git operations here are slow enough to look hung.** Staging the 854-file credits change took over
  two minutes, and `APIBuilder`'s `cleanInstalls()` --- an `rglob` over `api/`, which includes the
  populated `extern/` submodules --- took **twelve**. Run them in the background rather than
  concluding something is stuck.
- **`APIBuilder` deletes installed binaries before it knows where it will install.** Unless `-i` is
  passed, `cleanInstalls()` removes every `.pyd`/`.so` under `api/` -- the live
  `FixRaidenBoss2` package included -- and `-f <folder>` only changes where the fresh ones go. A
  test build into a scratch install folder needs `-i -f <scratch>`. Its `--buildLocation` (`-bl`,
  or `AGREMAP_BUILD_LOCATION`) moves only `cbuild<suffix>`; `cext`/`cebuild` stay at the repo root,
  and a location that already holds a build tree configured at another path will not configure
  (2026-09-17).
- **`AGREMAP_CMAKE_ARGS` adds options to the API's CMake configure** (2026-09-18) --- e.g.
  `AGREMAP_CMAKE_ARGS=-DAGREMAP_SCCACHE=ON`, which is how CI compiles through sccache. It is split like
  a POSIX shell command line on every OS, so quote a value holding spaces and write paths with forward
  slashes. Only the API's configure reads it, never z3's (z3 is cached as a whole folder). The tool
  prints `Adding CMake options from AGREMAP_CMAKE_ARGS: ...` when it applies any; no line means none
  did. A quick way to test such a change without a full build: configure into a scratch location
  (`-i -bl <scratch>`) with an option whose effect shows up at configure time, and read
  `AGREMAP_...:BOOL` out of the scratch tree's `CMakeCache.txt`.
- **Do not `git add -A`, and quote every path.** Every path in this repo contains both spaces and
  parentheses. Stage explicit path lists, ideally from a python script with a real argument list ---
  see [Overview](../Overview/CLAUDE.md)'s operating norms for the submodule hazard (checking out a
  pre-2026-09-18 release ref) that makes `git add -A` genuinely dangerous here.
