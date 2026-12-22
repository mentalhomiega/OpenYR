---
title: Show and change the player name in the online lobby
category: feature
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- MentalHomiega
---

The built-in online lobby has a **Your Name** field. It holds the name the skirmish and local network screens use, up to 16 characters, and a change there is kept for all of them. A player who never set a name sees the one the lobby uses, `Commander`.

Enter, or leaving the field, asks the chat server for the new name. The server allows letters, digits and a few signs, so a space becomes `_`, other characters are left out and the name is cut to 15. The line at the top right shows the result, such as "Online as Red_Baron". A name somebody else uses is refused with a line in the chat, and the old one stays until the lobby is opened again. **Join** and **Host game** wait for the server's answer and need a name.
