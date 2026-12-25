# Svelte for Notepad++

[![Build](https://github.com/Razluhk/svelteplugin/actions/workflows/plugin.yml/badge.svg)](https://github.com/Razluhk/svelteplugin/actions/workflows/plugin.yml)
[![Latest release](https://img.shields.io/github/v/release/Razluhk/svelteplugin)](https://github.com/Razluhk/svelteplugin/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue)](LICENSE)

**Open a `.svelte` file in Notepad++ and see it in color.** Svelte 5 with runes, blocks and snippets, light and dark, with code folding.

| Dark mode | Light mode |
|---|---|
| ![A Svelte component in Notepad++ with the plugin, dark mode: script, markup and style each in their own colors](docs/plugin-dark.png) | ![The same component in light mode](docs/plugin-light.png) |

This is the plugin with [`Tip.svelte`](samples/Tip.svelte). There is also a variant without a DLL, the UDL, which [looks like this](docs/UDL.md).

## Which one do I need?

There are two forms. Take the **plugin**, unless you want the function list or nothing binary on your machine.

| | Plugin | UDL (User Defined Language) |
|---|---|---|
| What it is | a DLL for x86, x64 and ARM64 | XML files, nothing binary |
| `<script>` and `<style>` | colored as JavaScript/TypeScript and as CSS | share one set of words with the markup, see [known limits](docs/UDL.md#known-limits) |
| Folding | elements, Svelte blocks, braces, CSS rules, comments | Svelte blocks |
| Light and dark | both built in, switched from the `Plugins` menu | two variants, Notepad++ picks the one for its mode |
| Autocomplete | yes, with one extra file | yes |
| Function list | no, Notepad++ cannot bind one to a plugin's language | yes |
| Notepad++ | 8.4 or newer, checked with 8.9.8 | checked with 8.9.8 |

Do not install both: Notepad++ would open `.svelte` files with the UDL.

## Plugin

**From Plugins Admin:** open `Plugins` > `Plugins Admin`, search for **Svelte** and install it. The list ships with Notepad++ and Svelte joined it on 2026-12-19. If it does not show up yet, update Notepad++ or install by hand.

**By hand:**

1. Close Notepad++. If you use the Svelte UDL, [remove it](docs/INSTALL.md#uninstall) first.
2. Download the zip for your Notepad++ from the [latest release](https://github.com/Razluhk/svelteplugin/releases/latest). `?` > `Debug Info...` tells you whether it is x64, x86 or ARM64.
3. Unpack it into `<Notepad++ folder>\plugins\SvelteLexer\`, so that `SvelteLexer.dll` lies in that folder.
4. Start Notepad++ and open a `.svelte` file.

**Good to know:**

- Notepad++ does not switch the colors of a plugin's language with its theme. After switching between light and dark mode, use `Plugins` > `Svelte` > `Reset colors to the current mode...` and restart Notepad++.
- For autocomplete, copy `autocomplete\Svelte.xml` of this repository into the `autoCompletion` folder next to `notepad++.exe`.
- To remove the plugin, use the `Installed` tab of Plugins Admin, or close Notepad++ and delete the folder `plugins\SvelteLexer`. Your colors stay in `plugins\Config\SvelteLexer.xml` in the Notepad++ settings.

## UDL

**From the UDL Collection:** install the plugin **CollectionInterface** in Plugins Admin, then pick **Svelte** and **Svelte Light** under `Plugins` > `CollectionInterface` > `Download`.

**With the script:**

```powershell
git clone https://github.com/Razluhk/svelteplugin
cd svelteplugin
.\scripts\install.cmd
```

Restart Notepad++ afterwards. Options, the way by hand, uninstalling and troubleshooting are in [docs/INSTALL.md](docs/INSTALL.md), everything the UDL colors and its limits in [docs/UDL.md](docs/UDL.md).

## Feedback and code

A missing keyword or a wrong color? [Open an issue](https://github.com/Razluhk/svelteplugin/issues/new/choose) with a few lines of Svelte that show it. Pull requests are welcome, [CONTRIBUTING.md](CONTRIBUTING.md) says how to build and test.

To try the colors, open [`Tip.svelte`](samples/Tip.svelte), [`Counter.svelte`](samples/Counter.svelte) or [`TodoList.svelte`](samples/TodoList.svelte). How the plugin works inside is in [plugin/README.md](plugin/README.md), what is done and what may come in [docs/ROADMAP.md](docs/ROADMAP.md).

## License

MIT, see [LICENSE](LICENSE). Inspired by the language packs of the official [UDL Collection](https://github.com/notepad-plus-plus/userDefinedLanguages). The colors of the UDL follow VS Code Dark+ and Light+.
