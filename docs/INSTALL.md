# Installing the UDL

This page is about the UDL. The plugin is installed from Plugins Admin or by hand, see the [README](../README.md#install-the-plugin). Use one of the two, not both.

## From the UDL Collection

Svelte is part of the official [UDL Collection](https://github.com/notepad-plus-plus/userDefinedLanguages). Install the plugin **CollectionInterface** under `Plugins` > `Plugins Admin`, then pick **Svelte** (and **Svelte Light**) under `Plugins` > `CollectionInterface` > `Download`. It fetches the autocomplete file and the function list along with the language.

## With the script

```powershell
git clone https://github.com/Razluhk/svelteplugin
cd svelteplugin
.\scripts\install.cmd
```

`install.cmd` starts `install.ps1` and works on machines where PowerShell does not run script files by default. If your execution policy allows scripts, you can call `.\scripts\install.ps1` directly.

What the script does:

1. It looks for the Notepad++ folder (registry, then `Program Files`) and for the settings folder (`%APPDATA%\Notepad++`, or the Notepad++ folder for a portable copy).
2. It copies `udl\Svelte.xml` and `udl\Svelte-Light.xml` into `userDefineLangs` in the settings folder.
3. It copies `autocomplete\Svelte.xml` into `autoCompletion` in the Notepad++ folder, as `Svelte.xml` and as `Svelte Light.xml`.
4. It copies `functionList\Svelte_byRazluhk.xml` into the `functionList` folder whose `overrideMap.xml` Notepad++ reads (the one in the settings folder if it exists, else the one in the Notepad++ folder) and adds an `<association>` line for each variant there. Comments and layout of the file stay as they are, and `-Uninstall` removes exactly these lines.

It does not close Notepad++. Restart it yourself, the files are read at startup.

Options:

```powershell
.\scripts\install.cmd -Theme Light                 # one variant only (Dark or Light)
.\scripts\install.cmd -NppDir 'D:\Tools\Notepad++' # folder that contains notepad++.exe
.\scripts\install.cmd -ConfigDir 'D:\NppSettings'  # settings folder (cloud settings, -settingsDir)
.\scripts\install.cmd -Uninstall                   # remove the files again
```

If Notepad++ is installed under `Program Files`, the autocomplete step needs an elevated prompt, and so does the function list step when it writes next to `notepad++.exe`. Without it the script installs the highlighting, warns about the autocomplete file and ends with exit code 1.

## By hand

### Step 1: UDL (syntax highlighting)

Copy `udl\Svelte.xml` and `udl\Svelte-Light.xml` into `%APPDATA%\Notepad++\userDefineLangs` and restart Notepad++.

Or import them one by one:

1. Menu `Language` > `User Defined Language` > `Define your language...`
2. Click **Import...** and select the file
3. Restart Notepad++

After the restart `.svelte` files use the language **Svelte** in dark mode and **Svelte Light** otherwise. To switch by hand, pick it at the bottom of the `Language` menu.

### Step 2: Autocomplete

1. Find the folder that contains `notepad++.exe`, usually `C:\Program Files\Notepad++`
2. Copy `autocomplete\Svelte.xml` into its `autoCompletion` folder
3. Copy it a second time under the name `Svelte Light.xml` (the file name has to match the name of the language)
4. Restart Notepad++
5. Switch it on: `Settings` > `Preferences` > `Auto-Completion` > **Enable auto-completion on each input**, with function completion included

### Step 3: Function list

1. Find the `functionList` folder that holds the `overrideMap.xml` Notepad++ reads: `%APPDATA%\Notepad++\functionList` if it has one, else the `functionList` folder next to `notepad++.exe`
2. Copy `functionList\Svelte_byRazluhk.xml` into it
3. Open `overrideMap.xml` there and add these two lines inside `<associationMap>`:
   ```xml
   <association id="Svelte_byRazluhk.xml" userDefinedLangName="Svelte"/>
   <association id="Svelte_byRazluhk.xml" userDefinedLangName="Svelte Light"/>
   ```
4. Restart Notepad++ and open `View` > `Function List`

## Uninstall

```powershell
.\scripts\install.cmd -Uninstall
```

Installed by hand: delete the files you copied and take the two `<association>` lines out of `overrideMap.xml` again.

## Troubleshooting

**The language does not show up**
Notepad++ reads the files only at startup. Close all Notepad++ windows and start it again. Check that the files are in the `userDefineLangs` folder of the settings folder Notepad++ really uses.

**The text is hard to read (light on white, or dark on dark)**
The variant does not fit the background. Notepad++ chooses by dark mode, not by theme: if you use a dark theme without dark mode, install the dark variant only (`-Theme Dark`).

**Fonts or colors look different than expected**
The UDL sets text colors only. Background and font come from your theme, and the "Enable global ..." options in `Settings` > `Style Configurator...` > `Global Styles` > `Global override` change user defined languages too.

**Autocomplete does not trigger**
It has to be enabled under `Settings` > `Preferences` > `Auto-Completion`. The file has to be in the `autoCompletion` folder next to `notepad++.exe` and named like the language. The runes are offered only if `$` is a word character (`Settings` > `Preferences` > `Delimiter`); the call tips appear without that.

**The function list stays empty**
The parser is found through `overrideMap.xml`. If `%APPDATA%\Notepad++\functionList\overrideMap.xml` exists, Notepad++ ignores the one next to `notepad++.exe`, so the entries have to be in the first one. The names in `userDefinedLangName` have to match the language names exactly (`Svelte`, `Svelte Light`).

**`<script>` and `<style>` are not colored like JavaScript and CSS files**
That is a limit of a UDL: one set of rules for the whole file. See the [known limits](UDL.md#known-limits), or use the [plugin](../README.md#install-the-plugin).
