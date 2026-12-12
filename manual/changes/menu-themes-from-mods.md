---
title: A mod can give the modern menus its own look
category: feature
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit:
- MentalHomiega
---

A mod can declare a `[MenuTheme]` section in its `mod.ini` with colours, a title logo, menu music, button and panel pictures, sounds, a font, and optionally a background. The modern menus then show that look over their own layout. It can also read the colours of a CnCNet client's `DTACnCNetClient.ini`. A player can turn the theme off with the new **Use the mod's menu theme** setting, and a mod can force it either way with `Force=`. The Classic menu style is not affected, and a mod without the section changes nothing. The logo is centred over the main menu's panel at 120 percent of its width, and `LogoAlign`, `LogoOffset`, `LogoScale` and `LogoGap` tune it.
