---
title: Tell every player why a match does not start
category: fix
release: 0.2.0
targets:
- type: system
  id: network-packet-validation
  effect: changed
credit:
- MentalHomiega
---

When the players of an online match do not run the same game, every one of them now gets the message that names the difference. A PC that opened its network more than ten seconds after another never got that PC's report: it waited on the first frame and then said that the other player does not respond. A report that arrives late is now answered, and it is judged while the first frame waits. The match also no longer runs behind the message.
