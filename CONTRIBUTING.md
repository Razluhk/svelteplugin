# Contributing

Thanks for helping. A few lines of Svelte that get the wrong color are already a good bug report, and focused pull requests are welcome.

## The UDL

1. Edit `udl/Svelte.xml` and `udl/Svelte-Light.xml`. The two differ only in their colors, the language name and the `darkModeTheme` flag, so change the word lists in both.
2. Check that the XML files are well-formed (needs bash and python3):

   ```bash
   ./scripts/validate.sh
   ```

3. Open the files in `samples/` in Notepad++ and look at the result, in dark and in light mode.

A UDL has limits that no word list can fix, they are listed in [docs/UDL.md](docs/UDL.md#known-limits).

## The plugin

1. Change the lexer in `plugin/src`. The build needs Visual Studio 2022 with "Desktop development with C++".
2. Build and test, for x64 and x86:

   ```bat
   plugin\build.cmd
   ```

3. New syntax gets a sample in `plugin/test/samples` and its expected result in `plugin/test/expected`. After a deliberate change, rewrite an expected file with `lexdump --write` and read the diff.

More about the tests and the layout of the code: [plugin/README.md](plugin/README.md).

## Pull requests

- Keep one change per pull request.
- Add a line to `CHANGELOG.md` if users will notice the change.
- By contributing you agree that your work is published under the [MIT license](LICENSE).

A security problem belongs in a private report, see [SECURITY.md](SECURITY.md).
