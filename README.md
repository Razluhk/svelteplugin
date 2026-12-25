<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/banner-dark.png">
  <img src="docs/banner-light.png" alt="Svelte for Notepad++: the same file, plain at the left and in color at the right">
</picture>

[![Build](https://github.com/Razluhk/svelteplugin/actions/workflows/plugin.yml/badge.svg)](https://github.com/Razluhk/svelteplugin/actions/workflows/plugin.yml)
[![Latest release](https://img.shields.io/github/v/release/Razluhk/svelteplugin)](https://github.com/Razluhk/svelteplugin/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue)](LICENSE)

**Notepad++ has no idea what a `.svelte` file is. Let's fix that.** You get Svelte 5 in color, runes and snippets included, light or dark. And you can fold away what's in your way.

The picture is [`Tip.svelte`](samples/Tip.svelte) without and with the plugin. Don't want a DLL? There's a UDL too, [it looks like this](docs/UDL.md).

## Plugin or UDL?

Short answer: take the **plugin**. Go for the **UDL** (User Defined Language) if you want the function list, or no DLL on your machine.

| | Plugin | UDL |
|---|---|---|
| What it is | a small DLL for x64, x86 and ARM64 | just XML files |
| `<script>` and `<style>` | colored like real JavaScript/TypeScript and CSS | one word list for everything, so it has [some quirks](docs/UDL.md#known-limits) |
| What folds | elements, Svelte blocks, braces, CSS rules, comments | Svelte blocks |
| Light and dark | both, you switch in the `Plugins` menu | both, Notepad++ picks the right one |
| Autocomplete | yes, with one extra file | yes |
| Function list | no, Notepad++ can't do that for plugins | yes |
| Notepad++ | 8.4 and up, tested with 8.9.8 | tested with 8.9.8 |

Pick one, not both. If both are there, the UDL wins.

Here's the plugin with a whole file:

| Dark mode | Light mode |
|---|---|
| ![A Svelte component in Notepad++ with the plugin, dark mode: script, markup and style each in their own colors](docs/plugin-dark.png) | ![The same component in light mode](docs/plugin-light.png) |

## Install the plugin

**The easy way:** open `Plugins` > `Plugins Admin`, search for **Svelte**, install, done.

Can't find it? Svelte joined the list on 2026-12-19, and the list comes with Notepad++. Update Notepad++, or do it by hand:

1. Close Notepad++. Already using the Svelte UDL? [Remove it](docs/INSTALL.md#uninstall) first.
2. Grab the zip for your Notepad++ from the [latest release](https://github.com/Razluhk/svelteplugin/releases/latest). Not sure which one? `?` > `Debug Info...` tells you.
3. Unpack it into `<Notepad++ folder>\plugins\SvelteLexer\`, so `SvelteLexer.dll` sits right in there.
4. Start Notepad++ and open a `.svelte` file. That's it.

**Once it's running**

- **Switched between light and dark?** Hit `Plugins` > `Svelte` > `Reset colors to the current mode...` and restart Notepad++. It doesn't do that by itself for plugins.
- **Want autocomplete?** Copy `autocomplete\Svelte.xml` from this repo into the `autoCompletion` folder next to `notepad++.exe`.
- **Want it gone?** Remove it in Plugins Admin under `Installed`, or close Notepad++ and delete `plugins\SvelteLexer`. Your colors stay in `plugins\Config\SvelteLexer.xml` in the Notepad++ settings.

## Install the UDL

**The easy way:** install **CollectionInterface** from Plugins Admin, then pick **Svelte** and **Svelte Light** under `Plugins` > `CollectionInterface` > `Download`.

**With the script:**

```powershell
git clone https://github.com/Razluhk/svelteplugin
cd svelteplugin
.\scripts\install.cmd
```

Restart Notepad++ and you're set.

Something not working, or you'd rather copy the files yourself? [docs/INSTALL.md](docs/INSTALL.md) has you covered. What the UDL colors, and where it gives up: [docs/UDL.md](docs/UDL.md).

## Wrong color? Missing keyword?

[Tell me](https://github.com/Razluhk/svelteplugin/issues/new/choose) and paste a few lines of Svelte that show it. Want to fix it yourself? Even better, [CONTRIBUTING.md](CONTRIBUTING.md) shows you how to build and test.

Just want to look around? Try [`Tip.svelte`](samples/Tip.svelte), [`Counter.svelte`](samples/Counter.svelte) and [`TodoList.svelte`](samples/TodoList.svelte), see [how the plugin works inside](plugin/README.md), or [what might come next](docs/ROADMAP.md).

## License

[MIT](LICENSE). Inspired by the language packs in the official [UDL Collection](https://github.com/notepad-plus-plus/userDefinedLanguages). The UDL borrows its colors from VS Code Dark+ and Light+.
