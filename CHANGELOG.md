# Changelog

All notable changes to this project will be documented in this file.

## [Unreleased]

### Fixed
- Comments: `//`, `/* */` and `<!-- -->` are now recognized correctly, including HTML comments over several lines
- Block syntax (`{#if}`, `{:else}`, `{/if}`, `{#each}`, `{#await}`, `{#key}`, `{#snippet}`) is now highlighted and folds; the single braces had taken precedence before
- Directives are matched by prefix, so `bind:`, `on:`, `use:`, `transition:`, `in:`, `out:`, `animate:`, `class:` and `style:` work with any name
- Special tags (`{@render}`, `{@html}`, `{@const}`, `{@debug}`, `{@attach}`) are highlighted
- Hexadecimal numbers such as `0x1F` are highlighted as a whole
- No more white boxes behind the text in dark mode: all styles set the foreground color only (`colorStyle="1"`)
- The dark and the light variant now share the same word lists

### Changed
- The dark variant is marked with `darkModeTheme="yes"`: with both files installed, Notepad++ uses the dark one in dark mode and the light one otherwise
- Braces in script code no longer fold (they would break the folding of the block syntax)

## [0.1.0] - 2026-05-10

### Added
- Initial UDL (User Defined Language) for Svelte 5
- Dark theme (`Svelte.xml`) — VSCode Dark+ inspired
- Light theme (`Svelte-Light.xml`) — VSCode Light+ inspired
- Code folding for Svelte block syntax (`{#if}`, `{#each}`, `{#await}`, `{#key}`, `{#snippet}`)
- Highlighting for Svelte 5 runes (`$state`, `$derived`, `$effect`, `$props`, `$bindable`, `$inspect`, `$host`)
- Highlighting for special tags (`{@render}`, `{@html}`, `{@const}`, `{@debug}`, `{@attach}`)
- Highlighting for directives (`bind:`, `on:`, `use:`, `transition:`, `class:`, `style:`)
- Autocomplete file with Svelte runes and block syntax
- PowerShell installer + uninstaller
- Sample `.svelte` files for testing
- XML validation script
- Documentation: README, INSTALL, ROADMAP
