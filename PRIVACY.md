# Privacy

DOA Plugin for TeamSpeak 3 has no accounts, no ads and no tracking.

## On your computer

The plugin keeps what it remembers in the folder `%APPDATA%\TS3Client\doa-plugin`. It sends these files nowhere.

- **Chat log:** server, channel and private messages and pokes, also those other people write. It is on from the start. On the settings page **Chat Logger** you can switch it off, choose the servers and limit how much is kept.
- **People:** the nicknames and unique IDs of the people you have seen, with the dates and the server. A name goes when you have not seen it for two years. Your notes about people stay until you delete them.
- **Connection history:** the servers you were on, with their address, your nickname and the dates.
- **Channel backups, settings, friends and the Trusted List.**
- **ServerQuery passwords:** kept when you ask for it, or when you create one in TeamSpeak's ServerQuery Login window. They are encrypted for your Windows account.
- **The plugin's own log:** what it did and which errors it had, for 14 days. Nicknames, channel names and server addresses can be in it.

Apart from the passwords, the files are not encrypted: whoever can use your Windows account can read them. They stay when you remove the plugin, until you delete the folder.

## On the internet

The plugin itself connects to these places:

- **The TeamSpeak servers you connect to.** For the connection history it looks up their addresses the way TeamSpeak does. The Query Console connects to the server you enter there; that connection is not encrypted, because ServerQuery has no encryption.
- **yamakoglu.com**, the developer's own site: before the plugin looks for a newer version, and when you press one of the two GitHub buttons in **General Options**, it asks where that page is now. It sends its name and version and the name of the link, and nothing about you. If there is no answer, it uses the address it knows.
- **GitHub:** once a day, the plugin asks for the newest version. It sends its name and version. If you press **Download and Install**, it downloads the new version from there. Without that, it downloads and installs nothing.

Like every server, yamakoglu.com and GitHub see your IP address. To stop the daily questions, switch off **Look for a new version once a day** in **DOA Plugin › General Options**.

Links open in your browser, and the rules of those sites apply there.

## Why is yamakoglu.com asked for addresses?

It protects the links against a change of address.

For each of these links, the plugin's source code already trusts one address, and the plugin still asks yamakoglu.com for it. If the answer is the address the plugin expects, it is used directly. If it is another one than the source code has, the plugin shows it to you, asks you to check it, and uses it only if you confirm.

This keeps the links valid if, for example, this repository on GitHub moves. You can think of it as a link shortener.

## Contact

[huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)
