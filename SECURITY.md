# Security Policy

## Reporting a Vulnerability

If you find a security problem in **DOA Plugin for TeamSpeak 3**, please **do not open a public issue**.

Report it privately instead: open the **Security** tab of [huseyinymk/doa-plugin-for-teamspeak-3](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/security/advisories/new) and choose **Report a vulnerability**. If that does not work for you, write to [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com).

Please include:

- The version of DOA Plugin (**DOA Plugin › General Options**, under **About**) and of TeamSpeak.
- The steps to reproduce it, or a minimal example.
- What an attacker can do with it: which data, permission or person is affected.

Reports are looked at as soon as possible. A fix comes with a new release, and you are named in the security advisory if you wish.

## Checking a Download

GitHub builds every release from the public source code and signs a record of it. The [GitHub CLI](https://cli.github.com) checks a file against that record:

```powershell
gh attestation verify .\doa_plugin-<version>.ts3_plugin --repo huseyinymk/doa-plugin-for-teamspeak-3
```

Without it: the release page shows the SHA-256 checksum of the file, and `Get-FileHash .\doa_plugin-<version>.ts3_plugin` in PowerShell shows the one of your download. Both have to be the same. An update from inside the plugin makes this comparison itself.

## Supported Versions

Only the latest release receives security fixes.

## Scope

**In scope**, for example:

- Something another person on a server can do to you through the plugin: a nickname, a channel name, a message or a poke that runs code, loads a picture from the internet, shows a false link or makes TeamSpeak crash.
- Data that leaves your computer, or that somebody else can read: the chat log, notes, the connection history, saved ServerQuery passwords.
- Files the plugin reads: imported bans, restored settings, channel backups.
- A protection or mass action that hits people it should leave out.
- The build of the published plugin file, the update from inside the plugin, and what the plugin asks on the internet ([Privacy](PRIVACY.md)).

**Out of scope:** the TeamSpeak client and server themselves. Please report those to TeamSpeak.
