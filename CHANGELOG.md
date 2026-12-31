# Changelog

Notable changes of every release of DOA Plugin for TeamSpeak 3 are listed here, in the format of [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [1.0.1] - 2027-01-01

### Added

- **Automatic updates:** When there is a new version, a window shows what is new in it. **Download and Install** gets it from GitHub, checks the file against its published SHA-256 checksum and installs it. Then TeamSpeak restarts, but only when you say so. You can also decide later or skip a version.

### Fixed

- TeamSpeak could crash when it was closed within three seconds after the plugin had looked for a new version or opened a link under **About**.

## [1.0.0] - 2027-01-01

The first public release, for the TeamSpeak 3 client 3.6 on Windows (64-bit).

### Added

- **Mass actions:** Poke, message, move, kick or ban everybody on a server or in a channel, after a look at the list of people. With a Trusted List and undo for mass bans and deleted channels.
- **Protection:** Anti Move, Stay Away, Anti Channel Join, Spam Blocker, Recording Alert.
- **Notifications:** For channels and friends.
- **Channels:** Automatic backup, Recreate Deleted Channels, Join When Free.
- **People:** Find Client, Nickname History, Client Notes, Follow, offline messages.
- **Ban List Manager** and **Chat Log**, both with a search and export.
- **Away and Auto Reply.**
- **Tools:** Connection History, Extra Info, Event Log, Query Console, Kick Old Self.
- **Themes:** Dark, Black and your own.
- **29 languages.**
- **New versions:** Once a day the plugin looks for a newer one and tells you in the chat. You can switch this off.

[1.0.1]: https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/tag/v1.0.1
[1.0.0]: https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/tag/v1.0.0
