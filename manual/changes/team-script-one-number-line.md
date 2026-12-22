---
title: Read a team script line with one number the same way each time
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A script line without its second number, such as `21,` or `0,d`, took a leftover number, usually that of the line before it. For an attack line this decided what the team attacked, and nothing made it equal on two machines. The missing number is now 0, for which an attack line looks for any target, as in Yuri's Revenge.
