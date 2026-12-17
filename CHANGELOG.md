# Changelog

All notable changes to this project will be documented in this file.

## [0.4.1] - 2026-12-17

### Added
- Comments between attributes, which Svelte allows since 5.53: `//` to the end of the line and `/* ... */`, also over several lines. Before, each word of such a comment got the color of an attribute
- `$state.eager` (Svelte 5.41) is colored as a rune like `$state.raw`
- A test sample with syntax from Svelte 5.30 to 5.61 (`plugin/test/samples/Svelte5Newer.svelte`)

## [0.4.0] - 2026-12-16

### Added
- A lexer plugin for Notepad++ (`plugin/`, `SvelteLexer.dll` for x86, x64 and ARM64). It makes Svelte a language of its own and colors each part of a component by its own rules: the markup with Svelte blocks, directives and expressions, the JavaScript and TypeScript of `<script>` and of every expression, and the CSS of `<style>`. Elements, blocks, braces, rules and comments fold. It brings light and dark colors and writes its style file on the first start; `Plugins` > `Svelte` > `Reset colors to the current mode...` writes it again after a switch between light and dark mode
- Most limits of the UDL do not apply to the plugin: keywords used as names (`class:` in an object, `obj.class`), an apostrophe in text, URLs, `{count}`, numbers such as `1_000`, folding of braces in script
- A GitHub Actions workflow that builds and tests the plugin for x86, x64 and ARM64 and drafts a release with the zips and the entries for Notepad++'s plugin list

### Known limits of the plugin
- No function list: Notepad++ binds function list parsers to built-in languages and UDL names only
- If the Svelte UDL is installed as well, Notepad++ opens `.svelte` files with the UDL. Remove the UDL when you use the plugin

## [0.3.1] - 2026-12-16

### Fixed
- Fold markers sat one line too low in files with LF line ends, below any block comment (`<!-- -->` or `/* */`) that closed at the end of a line. Notepad++ counts such a line twice. The block comments are now defined as delimiters with the comment style, which avoids that
- A URL outside of quotes (`https://svelte.dev` in text, `url(https://...)` in CSS) no longer turns the rest of the line into a comment
- A number directly in front of a closing tag (`<td>5</td>`) is colored again, which was lost in 0.3.0
- A price such as `$5.00` in text is colored as a number instead of as a store
- `grid-template-columns`, a `style="..."` attribute and the words `script`, `style` and `template` in text no longer get the color of the script tag. `context` is no longer colored either, because it is a common variable name (`lang` and `module` still are)

### Added
- A function list for `View` > `Function List`: functions of the `<script>` block (also `async`, generator and named arrow functions) and `{#snippet}` blocks. `install.ps1` copies the parser and registers it in `overrideMap.xml` for both variants, `-Uninstall` takes both out again
- More CSS units for numbers: viewport units (`dvh`, `svh`, `lvw`, ...), container units (`cqw`, `cqh`, ...), `cm`, `mm`, `in`, `pc`, `lh`, `rlh`, `ex`, `rad` and `turn`
- The `let:` directive

### Changed
- As a result the menu command Block Comment has no effect in Svelte files, and block comments over several lines no longer fold. Line comments (`//`) are unchanged

## [0.3.0] - 2026-12-15

### Changed
- Tags are recognized by the `<` in front of them instead of by a word list. Components (`<Counter>`) and any other tag are colored, and a variable named `form`, `label` or `main` is no longer taken for a tag. Closing tags are colored as a whole
- `$state`, `$derived`, `$props` and `$bindable` are matched by prefix, so a rune with a type argument (`$state<Item[]>`) stays a rune

### Added
- Store references (`$count`, `$page.url`, `$$props`) get the color of the directives
- TypeScript keywords: `interface`, `enum`, `implements`, `readonly`, `declare`, `satisfies`, `keyof`, `namespace`

## [0.2.0] - 2026-12-15

### Fixed
- Comments: `//`, `/* */` and `<!-- -->` are now recognized correctly, including HTML comments over several lines
- Block syntax (`{#if}`, `{:else}`, `{/if}`, `{#each}`, `{#await}`, `{#key}`, `{#snippet}`) is now highlighted and folds; the single braces had taken precedence before
- Directives are matched by prefix, so `bind:`, `on:`, `use:`, `transition:`, `in:`, `out:`, `animate:`, `class:` and `style:` work with any name
- Special tags (`{@render}`, `{@html}`, `{@const}`, `{@debug}`, `{@attach}`) are highlighted
- Hexadecimal numbers such as `0x1F` are highlighted as a whole
- No more white boxes behind the text in dark mode: all styles set the foreground color only (`colorStyle="1"`)
- The dark and the light variant now share the same word lists
- A single-quoted string ends at the line end at the latest, so an apostrophe in plain text no longer colors the following lines
- CSS properties are matched by prefix, so `color:red` without a space is recognized
- A closing brace ends a word again, so numbers and keywords right before it are recognized (`{#if count > 10}`, `{done === true}`)
- `scripts/validate.sh` no longer crashes on a Windows console (it printed emoji) and keeps its LF line endings on checkout
- Docs: corrected the autocomplete folder, removed steps that pointed to settings Notepad++ does not have, fixed dead links in the roadmap

### Changed
- The dark variant is marked with `darkModeTheme="yes"`: with both files installed, Notepad++ uses the dark one in dark mode and the light one otherwise
- Braces in script code no longer fold (they would break the folding of the block syntax)
- The colon is no longer an operator of its own (the directives need it), so `a?b:c` or `button:disabled` are read as one word
- The one-letter tags `i`, `b` and `u` left the tag list: they colored ordinary variables
- The installer installs both variants by default, installs the autocomplete file for both language names, finds Notepad++ through the registry and no longer closes a running Notepad++
- `uninstall.ps1` is a thin wrapper around `install.ps1 -Uninstall`
- The samples use English texts

### Added
- Svelte elements (`<svelte:head>`, `<svelte:window>`, `<svelte:boundary>`, ...) and `:global` are highlighted
- Numbers with a CSS unit (`4px`, `0.5rem`, `200ms`, `90deg`, `1fr`) are highlighted as numbers
- `scripts/install.cmd` for machines where PowerShell does not run script files by default
- Installer options `-NppDir`, `-ConfigDir` and `-Uninstall`
- A list of known limits in the README

## [0.1.0] - 2026-05-10

### Added
- Initial UDL (User Defined Language) for Svelte 5
- Dark theme (`Svelte.xml`), VSCode Dark+ inspired
- Light theme (`Svelte-Light.xml`), VSCode Light+ inspired
- Code folding for Svelte block syntax (`{#if}`, `{#each}`, `{#await}`, `{#key}`, `{#snippet}`)
- Highlighting for Svelte 5 runes (`$state`, `$derived`, `$effect`, `$props`, `$bindable`, `$inspect`, `$host`)
- Highlighting for special tags (`{@render}`, `{@html}`, `{@const}`, `{@debug}`, `{@attach}`)
- Highlighting for directives (`bind:`, `on:`, `use:`, `transition:`, `class:`, `style:`)
- Autocomplete file with Svelte runes and block syntax
- PowerShell installer + uninstaller
- Sample `.svelte` files for testing
- XML validation script
- Documentation: README, INSTALL, ROADMAP
