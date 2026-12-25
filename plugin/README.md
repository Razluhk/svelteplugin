# Svelte lexer plugin for Notepad++

A Notepad++ plugin that makes **Svelte** a language of its own, with a lexer that knows whether it is in the markup, in `<script>` or in `<style>`. Markup, Svelte blocks, expressions, the JavaScript/TypeScript of `<script>` and the CSS of `<style>` are lexed and fold. Light and dark colors are built in. It is released for x86, x64 and ARM64 and listed in Plugins Admin; how to install it is in the [README of the repository](../README.md#install-the-plugin). How it was built, stage by stage: [docs/ROADMAP.md](../docs/ROADMAP.md).

## Build

Needs Visual Studio 2022 with "Desktop development with C++" (it brings CMake).

```bat
plugin\build.cmd
```

It builds `SvelteLexer.dll` for x64 and x86 in Release and runs the tests. The DLLs end up in `plugin\build\x64\Release` and `plugin\build\Win32\Release`.

## Release

The version is set in `CMakeLists.txt` (`project(SvelteLexer VERSION ...)`) and becomes the file version of the DLL, which Plugins Admin compares with its list.

The text of the release is the part of `CHANGELOG.md` for this version. Start that part with one plain sentence that says what users get, the lists come after it.

1. Push a tag `v<version>`. The workflow `Plugin` builds and tests all three architectures and creates a draft release with `SvelteLexer_x86.zip`, `SvelteLexer_x64.zip`, `SvelteLexer_arm64.zip` and `nppPluginList-entries.json` (the zips' sha256 as `id`)
2. Publish the draft release
3. In a fork of [nppPluginList](https://github.com/notepad-plus-plus/nppPluginList): `python plugin\add_to_plugin_list.py nppPluginList-entries.json <clone>` adds or updates the entry in `src\pl.x86.json`, `pl.x64.json` and `pl.arm64.json` at its sorted place, then open a pull request

`package.py zip` packs a single DLL the same way locally (the zip is reproducible), `package.py entries` writes the entries for a folder of zips.

## Try it

1. Close Notepad++. Remove the Svelte UDL first (`scripts\install.cmd -Uninstall`, or delete `Svelte*.xml` in `userDefineLangs`): when both are installed, Notepad++ opens `.svelte` files with the UDL
2. Copy `SvelteLexer.dll` into `<Notepad++ folder>\plugins\SvelteLexer\`
3. Start Notepad++ and open a `.svelte` file. The language is "Svelte" in the `Language` menu, the colors are under `Settings` > `Style Configurator` > `Svelte`

### Colors

Notepad++ loads a lexer only together with its style file, `plugins\Config\SvelteLexer.xml`. On its first start the plugin writes that file into the plugin settings folder Notepad++ reports (`%APPDATA%\Notepad++\plugins\Config`, or the Notepad++ folder of a portable copy), with the light or the dark colors depending on the mode Notepad++ is in. The dark colors are those of Notepad++'s own dark theme for HTML, JavaScript and CSS. An existing file is never overwritten at startup, so your changes in the Style Configurator stay.

Notepad++ does not switch the colors of a plugin's language with its theme ([notepad-plus-plus#12190](https://github.com/notepad-plus-plus/notepad-plus-plus/issues/12190)). After switching between light and dark mode, use `Plugins` > `Svelte` > `Reset colors to the current mode...` and restart Notepad++.

### Autocomplete and function list

- Autocomplete: Notepad++ looks for the file by the name of the language, so `autocomplete\Svelte.xml` of this repository works for the plugin too. Copy it as `Svelte.xml` into the `autoCompletion` folder next to `notepad++.exe` (the UDL installer does that as well).
- Function list: not available for the plugin. Notepad++ binds function list parsers to the number of a built-in language or to the name of a UDL; a plugin's language gets a number that depends on the Notepad++ version and on the other plugins, so no parser can be bound to it reliably. The UDL keeps its function list.

## Tests

`lexdump` loads the DLL the way Notepad++ does, lexes and folds a file and prints the style runs and fold level of each line:

```bat
plugin\build\x64\Release\lexdump.exe --dll plugin\build\x64\Release\SvelteLexer.dll plugin\test\samples\Counter.svelte
```

`ctest` runs it with `--check` for every file in `test/samples` against `test/expected`. After a deliberate change of the lexer, rewrite an expected file with `--write <file>` and review the diff. Each run also restarts the lexer at every line, once with the same lexer and once with a new one, and fails if that gives other styles or fold levels than lexing the whole file.

To look at the result in color, render expected files as an HTML page with the colors of `config/SvelteLexer.xml`:

```bat
py plugin\test\preview.py plugin\config\SvelteLexer.xml preview.html plugin\test\expected\Markup.txt
```

## Layout

- `src/PluginMain.cpp`: plugin and Lexilla exports (`src/SvelteLexer.def` lists them)
- `src/SvelteLexer.cpp`: the lexer. It works line by line; the nesting at the end of each line (tags, expressions, script, comments, fold level) is a `State`, interned per lexer, and the line state holds its id, so Scintilla can restart at any line
- `src/Styles.h`: the style numbers (never renumber)
- `src/NppPlugin.h`: the few plugin interface structures, written from the documented interface so the plugin stays MIT licensed
- `config/SvelteLexer.xml`, `config/SvelteLexer-dark.xml`: style names and colors, written by `config/make_configs.py` from one table and embedded in the DLL. `ctest` checks both against the lexer's styles
- `third_party/`: Scintilla and Lexilla interface headers with their license (taken from the Notepad++ repository)

## License

MIT, like the rest of the repository. The headers in `third_party/` keep their own license, see the `License.txt` next to them.
