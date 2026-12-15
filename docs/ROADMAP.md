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

## Phase 2: a lexer plugin (idea, not started)

Coloring each part of a component by its own rules needs a real lexer, and that means a Notepad++ plugin: a DLL written in C++.

Rough plan:

1. Start from the official plugin template: https://github.com/npp-plugins/plugintemplate
2. Write a lexer that tracks where it is (markup, `<script>`, `<style>`) and colors each region by its own rules
3. Add what a UDL cannot do, for example context-aware autocomplete and snippets
4. Offer it for Plugin Admin through [nppPluginList](https://github.com/notepad-plus-plus/nppPluginList)

Plugins in C++ worth reading first: [NppExec](https://github.com/d0vgan/nppexec) and [DSpellCheck](https://github.com/Predelnik/DSpellCheck).

## Later ideas

- Talk to `svelte-language-server` for real code intelligence
- A snippet library (`each` and `await` skeletons)
