# Roadmap

## Phase 1: UDL (User Defined Language), done

- XML only, nothing to compile
- Syntax highlighting for runes, blocks, special tags and directives
- Code folding for the Svelte block syntax
- Autocomplete file with call tips for the Svelte 5 runes
- Dark and light variant
- Installer script

Limits of a UDL:

- One set of rules for the whole file: HTML, CSS and JavaScript are colored by the same word lists
- No context: inside `<script>` it cannot behave like JavaScript, inside `<style>` not like CSS
- Autocomplete works on keywords, it knows nothing about the code

## Phase 2: a lexer plugin, done

Coloring each part of a component by its own rules needs a real lexer, and that means a Notepad++ plugin: a DLL written in C++. It lives in [`plugin/`](../plugin/README.md) and registers "Svelte" as a language of its own through the Lexilla interface (`GetLexerCount`, `GetLexerName`, `CreateLexer`), like the lexers built into Notepad++.

Stages:

1. Done: the DLL with the plugin and Lexilla exports, an `ILexer5` that describes its 30 styles, the style file `plugins\Config\SvelteLexer.xml`, x64 and x86 builds. Notepad++ 8.9.8 loads it and opens `.svelte` files with it.
2. Done: `lexdump`, a test program that loads the DLL like Notepad++, lexes the samples in `plugin/test/samples` and compares with `plugin/test/expected`. It also restarts the lexer at every line, as Scintilla does after an edit, and expects the same result.
3. Done: markup. Tags (also over several lines), attributes, directives, quoted and unquoted values, `{...}` expressions in text and in values, Svelte blocks and special tags, HTML comments, character references. Folding of elements, blocks, braces and comments; an element folds from the line of its name.
4. Done: script, in `<script>` and in every expression. JavaScript and TypeScript keywords (not after a `.`, not as a name in front of `:`), strings, template literals with nested `${...}`, regular expressions told apart from division, numbers (`1_000`, `0x1F`, `2.5e3`, `10n`), runes with their members (`$state.raw`, `$derived.by`), stores, block comments. `</script>` ends the region wherever it stands, as in HTML.
5. Done: style. Selectors with classes, ids, attributes and combinators, pseudo classes and elements, `:global(...)`, at-rules with their prelude (`@media`, `@keyframes`, `@import`), properties and custom properties, values, numbers with unit or `%`, hex colors, `!important`, strings, `url(...)` without quotes, comments, nested rules (`&:hover { }`). Folding of rules and comments.
6. Done: light and dark colors. The plugin writes its style file on the first start, for the mode Notepad++ is in, and `Plugins` > `Svelte` > `Reset colors to the current mode...` writes it again. Every style sets both colors, because Notepad++ shows a style without `fgColor` in white. Autocomplete works with the existing file, found by the language name. A function list is not possible for a plugin language: Notepad++ binds parsers only to built-in language numbers and UDL names.
7. Done: `.github/workflows/plugin.yml` builds and tests x86 and x64 on `windows-2022` and ARM64 natively on `windows-11-arm`, packs one zip per architecture (`plugin/package.py`) and drafts a release on a `v*` tag, with the entries for [nppPluginList](https://github.com/notepad-plus-plus/nppPluginList) attached. `plugin/add_to_plugin_list.py` puts those entries into a clone of nppPluginList. The zips pass nppPluginList's own `validator.py`. The plugin is released since 0.4.0 and in the plugin list since 2026-12-19 ([nppPluginList#1339](https://github.com/notepad-plus-plus/nppPluginList/pull/1339))

## Later ideas

- Talk to `svelte-language-server` for real code intelligence
- A snippet library (`each` and `await` skeletons)
