# Third-party notices

DOA Plugin for TeamSpeak 3 itself is licensed under GPL-3.0-only (see [LICENSE](LICENSE)). The following belongs to others and is not covered by that license.

## Part of this repository

**TeamSpeak 3 Client Plugin SDK** (`third_party/ts3client-pluginsdk`)
Copyright (c) TeamSpeak Systems GmbH. All rights reserved.
An unmodified copy of TeamSpeak's public helper repository, <https://github.com/teamspeak/ts3client-pluginsdk>, at the commit named in `SDK_VERSION.md`. The plugin needs its headers to be compiled. TeamSpeak is a trademark of TeamSpeak Systems GmbH.

`plugins/doa_plugin/src/core/variable_names.h` is generated from these headers: it lists the names of TeamSpeak's variables.

**GitHub's mark** from Octicons (`third_party/octicons`)
The icon on the button that opens this project's page on GitHub, unmodified, from <https://github.com/primer/octicons>. It is also part of the plugin file. The mark is a trademark of GitHub, Inc.

```
MIT License

Copyright (c) 2026 GitHub Inc.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## Used, but not part of this repository or of the plugin file

**Qt 5.15.2**, Copyright (C) The Qt Company Ltd. and other contributors, GNU Lesser General Public License version 3, <https://www.qt.io>.
The plugin links to it dynamically and uses the copy that comes with the TeamSpeak client, including its SQLite driver. Building needs Qt's development files.

**Segoe Fluent Icons / Segoe MDL2 Assets**, Microsoft.
The icons in the menus are drawn with this font of Windows. It is not copied.

**TeamSpeak's own styles.**
The themes read TeamSpeak's chat style and templates (info panel, tool tips) from the user's TeamSpeak folder and add their colors. Nothing of them is copied into this repository.
