---
title: Keep a cell occupied when a hover vehicle is blocked at it
category: fix
release: 0.2.0
targets:
- type: system
  id: transports
  effect: changed
breaking: false
credit:
- MentalHomiega
---

A hover vehicle that found its next cell taken by a standing vehicle marked that cell as free. Other vehicles were then sent onto the standing one, and a computer team could gather around it for ever and block the road. The cell now stays occupied, as in Yuri's Revenge.
