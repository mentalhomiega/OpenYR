---
title: Start a match without interface style warnings in the log
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

Every match wrote seven warnings about interface styles to the log. Six came from the message list, whose place and font size were still empty when its page loaded, and one from the briefing page.
