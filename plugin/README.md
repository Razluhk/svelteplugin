# Svelte lexer plugin for Notepad++ (work in progress)

A Notepad++ plugin that makes **Svelte** a language of its own, with a lexer that knows whether it is in the markup, in `<script>` or in `<style>`. It is not usable yet: so far the lexer gives every character the default style. Progress and the next stages: [docs/ROADMAP.md](../docs/ROADMAP.md). Until it is done, use the UDL in the root of this repository.

## Build

Needs Visual Studio 2022 with "Desktop development with C++" (it brings CMake).

```bat
plugin\build.cmd
```

It builds `SvelteLexer.dll` for x64 and x86 in Release and runs the tests. The DLLs end up in `plugin\build\x64\Release` and `plugin\build\Win32\Release`.

## Try it

1. Close Notepad++. Remove the Svelte UDL first (`scripts\install.cmd -Uninstall`), otherwise two languages claim `.svelte`
2. Copy `SvelteLexer.dll` into `<Notepad++ folder>\plugins\SvelteLexer\`
3. Copy `config\SvelteLexer.xml` into `<Notepad++ folder>\plugins\Config\`
4. Start Notepad++ and open a `.svelte` file. The language is "Svelte" in the `Language` menu, the colors are under `Settings` > `Style Configurator` > `Svelte`

## Tests

`lexdump` loads the DLL the way Notepad++ does, lexes and folds a file and prints the style runs and fold level of each line:

```bat
plugin\build\x64\Release\lexdump.exe --dll plugin\build\x64\Release\SvelteLexer.dll plugin\test\samples\Counter.svelte
```

`ctest` runs it with `--check` for every file in `test/samples` against `test/expected`. After a deliberate change of the lexer, rewrite an expected file with `--write <file>` and review the diff. Each run also restarts the lexer at every line and fails if that gives other styles or fold levels than lexing the whole file.

## Layout

- `src/PluginMain.cpp`: plugin and Lexilla exports (`src/SvelteLexer.def` lists them)
- `src/SvelteLexer.cpp`: the lexer, `src/Styles.h`: its style numbers (never renumber)
- `src/NppPlugin.h`: the few plugin interface structures, written from the documented interface so the plugin stays MIT licensed
- `config/SvelteLexer.xml`: style names and colors for Notepad++
- `third_party/`: Scintilla and Lexilla interface headers with their license (taken from the Notepad++ repository)

## License

MIT, like the rest of the repository. The headers in `third_party/` keep their own license, see the `License.txt` next to them.
