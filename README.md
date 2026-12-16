# Notepad++ Svelte Support

Syntax highlighting, code folding, autocomplete and a function list for **Svelte 5** components (`.svelte`) in Notepad++.

This is a User Defined Language (UDL): two XML files plus an autocomplete file and a function list parser, not a binary plugin. Nothing to compile, it works with a stock Notepad++.

| Dark mode | Light mode |
|---|---|
| ![A Svelte component in Notepad++ in dark mode](docs/screenshot-dark.png) | ![The same component in light mode](docs/screenshot-light.png) |

## Features

- Runes: `$state`, `$derived`, `$effect`, `$props`, `$bindable`, `$inspect`, `$host` and their variants (`$state.raw`, `$derived.by`, ...), also with a type argument (`$state<Item[]>`)
- Store references (`$count`, `$page.url`) in a color of their own
- Block syntax, highlighted and foldable: `{#if}` / `{:else}` / `{/if}`, `{#each}`, `{#await}`, `{#key}`, `{#snippet}`
- Special tags: `{@render}`, `{@html}`, `{@const}`, `{@debug}`, `{@attach}`
- Svelte elements such as `<svelte:head>` and `<svelte:window>`, and `:global` in styles
- Directives with any name: `bind:`, `on:`, `use:`, `transition:`, `in:`, `out:`, `animate:`, `class:`, `style:`, `let:`
- Tags and components: whatever follows a `<` is a tag (`<div>`, `<Counter>`), so a variable named `form` or `label` stays plain
- Comments (`//`, `/* */`, `<!-- -->`), strings, numbers (also with CSS units), JavaScript keywords, a few TypeScript keywords (`interface`, `enum`, `readonly`, `satisfies`, ...) and CSS properties
- Autocomplete file: call tips for the runes, completion for directives, event attributes and keywords
- Function list (`View` > `Function List`): the functions of the `<script>` block, also `async`, generator and arrow functions bound to a name, and the `{#snippet}` blocks of the markup
- A dark and a light variant. With both installed, Notepad++ uses the dark one in dark mode and the light one otherwise

Checked with Notepad++ 8.9.8.

## Installation

### From the UDL Collection

Svelte is part of the official [UDL Collection](https://github.com/notepad-plus-plus/userDefinedLanguages). Install the plugin **CollectionInterface** under `Plugins` > `Plugins Admin`, then pick **Svelte** (and **Svelte Light**) under `Plugins` > `CollectionInterface` > `Download`. It fetches the autocomplete file and the function list along with the language.

### With the script

```powershell
git clone https://github.com/Razluhk/svelteplugin
cd svelteplugin
.\scripts\install.cmd
```

You can also double-click `scripts\install.cmd`. It starts `install.ps1`, which copies

- both UDL files into the `userDefineLangs` folder of your Notepad++ settings, and
- the autocomplete file into the `autoCompletion` folder next to `notepad++.exe`, and
- the function list parser into the `functionList` folder whose `overrideMap.xml` Notepad++ uses (that of your settings if you have one, else that of the Notepad++ folder), with an entry for each variant in `overrideMap.xml`.

The second and third step need write access to the Notepad++ folder. If Notepad++ is installed under `Program Files`, start the script from an elevated prompt. Restart Notepad++ afterwards.

Options (they work with `install.cmd` and `install.ps1` alike):

| Option | Meaning |
|---|---|
| `-Theme Dark` or `-Theme Light` | Install one variant only. Use this if you have a dark theme without dark mode. |
| `-NppDir <folder>` | Folder that contains `notepad++.exe`, if the script does not find it. |
| `-ConfigDir <folder>` | Settings folder, if you use cloud settings or `-settingsDir`. |
| `-Uninstall` | Remove the files again. |

### By hand

1. Copy `udl\Svelte.xml` and `udl\Svelte-Light.xml` into `%APPDATA%\Notepad++\userDefineLangs`.
2. Copy `autocomplete\Svelte.xml` into the `autoCompletion` folder next to `notepad++.exe`, once as `Svelte.xml` and once as `Svelte Light.xml`. The file name has to match the name of the language.
3. Copy `functionList\Svelte_byRazluhk.xml` into the `functionList` folder next to `notepad++.exe` (or into `%APPDATA%\Notepad++\functionList`, if that folder has an `overrideMap.xml`), and add to the `<associationMap>` of that `overrideMap.xml`:
   ```xml
   <association id="Svelte_byRazluhk.xml" userDefinedLangName="Svelte"/>
   <association id="Svelte_byRazluhk.xml" userDefinedLangName="Svelte Light"/>
   ```
4. Restart Notepad++ and open a `.svelte` file.

More detail and troubleshooting: [docs/INSTALL.md](docs/INSTALL.md).

## Known limits

A UDL has one set of rules for the whole file. Markup, `<script>` and `<style>` share the same word lists, which has a few visible effects:

- Words such as `this`, `class` or `for` are colored in plain text as well. For that reason TypeScript words that are common in page text (`type`, `number`, `string`, `public`) are left out.
- `<` no longer ends a word. A tag that touches the text before it (`Item<span>`) is not colored, and neither is a comparison without spaces (`a<b`).
- A store whose name starts like `$state`, `$derived`, `$props` or `$bindable` (`$stateful`) gets the rune color.
- Braces in script code do not fold, only the Svelte blocks do. Block comments do not fold either, and the menu command Block Comment has no effect (the line comment command works).
- An opening brace that touches the next word (`{count}`) is not colored, the closing one is.
- `//` starts a comment everywhere, also in a URL without a scheme (`//cdn.example.com/x`) that is not inside quotes.
- An apostrophe in plain text colors the rest of the line as a string. A regular expression that contains a quote (`/['"]/`) starts a string as well.
- A word that ends in a colon is matched against the directives and the CSS properties wherever it stands: an object key such as `class:` or `color:` in script gets that color, and `transition:` in a style block gets the color of the directives.
- Numbers with separators (`1_000_000`) are not colored.
- CSS gets basic coloring only: properties are recognized, selectors such as `button:disabled` and names with a hyphen are not.
- Autocomplete offers the runes only if `$` counts as a word character (Settings > Preferences > Delimiter). The call tips work without that.

## Samples

The `samples/` folder contains two Svelte 5 components to try the highlighting with:

- [`Counter.svelte`](samples/Counter.svelte): runes, blocks, await, styles
- [`TodoList.svelte`](samples/TodoList.svelte): bindings, each blocks, events

## Uninstall

```powershell
.\scripts\install.cmd -Uninstall
```

## Development

```bash
# check that the XML files are well-formed (needs bash and python3)
./scripts/validate.sh
```

The two UDL files differ only in their colors, the language name and the `darkModeTheme` flag. Change the word lists in both.

## Roadmap

Coloring `<script>` as JavaScript and `<style>` as CSS needs a real lexer, which a UDL cannot provide. That lexer is now a Notepad++ plugin in [`plugin/`](plugin/README.md): it colors markup, script and style each by its own rules and has light and dark colors. It comes as a release for x86, x64 and ARM64 and is on its way into Plugins Admin. See [docs/ROADMAP.md](docs/ROADMAP.md).

## Contributing

Found a missing keyword or a wrong color? Pull requests are welcome: edit `udl/*.xml`, run `./scripts/validate.sh`, look at the samples in Notepad++.

## License

MIT, see [LICENSE](LICENSE).

## Credits

Inspired by the community language packs in the official [userDefinedLanguages](https://github.com/notepad-plus-plus/userDefinedLanguages) collection. The color palette follows VS Code Dark+ and Light+.
