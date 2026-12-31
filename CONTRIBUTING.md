# Contributing to DOA Plugin for TeamSpeak 3

Thank you for your interest in **DOA Plugin for TeamSpeak 3**!

## How You Can Help

Clear, detailed **GitHub Issues** help the most:

- **Something does not work:** use the [Bug Report](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues/new?template=bug_report.yml) form.
- **You miss something:** use the [Feature Request](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues/new?template=feature_request.yml) form.
- **A text reads wrong in your language:** use the [Translation](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues/new?template=translation.yml) form. The translations were not checked by native speakers of every language, so corrections are very welcome.
- **A security problem:** report it privately, see [SECURITY.md](SECURITY.md).

Issues are public. Remove nicknames, server addresses and message texts that are not yours to share.

## Pull Requests

Outside pull requests are **not accepted** in this repository. All changes are developed and tested in one place, with a real TeamSpeak client and a local test server. If you have a fix, please describe it in an issue.

## Your Own Version

You may change the plugin for yourself and share your version under the same license. A changed version you share needs [a name and a logo of its own](TRADEMARKS.md). Please also put your own addresses into `plugins/doa_plugin/src/logic/project_link.h` (source code, releases, website and the server that is asked about them), so that nobody takes one for the other. The README explains [how to build it](README.md#building-from-source). `.\scripts\build.ps1 -Test` runs the unit tests.

## License

DOA Plugin is licensed under the GNU General Public License, version 3 only ([LICENSE](LICENSE), GPL-3.0-only). Whoever passes on the plugin, changed or not, keeps the notices and provides the matching source code.
