# Security

The plugin is a DLL that runs inside Notepad++ and reads every `.svelte` file you open. A file that crashes Notepad++ or makes the plugin read or write where it should not is a security problem, and I am glad about every report.

## Reporting a vulnerability

Please do not open a public issue. Use GitHub's private reporting instead: on the repository page, "Security", then "Report a vulnerability". Add the file that triggers the problem, or the smallest piece of it that still does.

A problem in Notepad++ itself belongs to the [Notepad++ project](https://github.com/notepad-plus-plus/notepad-plus-plus/security).

## Supported versions

I fix problems in the latest release.

## Checking a download

Release files are built by [GitHub Actions](.github/workflows/plugin.yml) from the tagged source. The `id` of each entry in `nppPluginList-entries.json`, attached to the release, is the SHA-256 of its zip.
