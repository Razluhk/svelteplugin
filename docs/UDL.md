# The UDL: what it colors, and its limits

The UDL (User Defined Language) is the variant without a DLL: two XML files, an autocomplete file and a function list parser. How to install it: [INSTALL.md](INSTALL.md). For JavaScript in `<script>` and CSS in `<style>` by their own rules, use the [plugin](../README.md#install-the-plugin).

| Dark mode | Light mode |
|---|---|
| ![A Svelte component in Notepad++ with the UDL in dark mode](screenshot-dark.png) | ![The same component in light mode](screenshot-light.png) |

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
