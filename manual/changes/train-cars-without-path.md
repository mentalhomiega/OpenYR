---
title: Keep a train's cars in step when the engine finds no path
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

When the engine of a moving train found no way ahead, its cars were ordered to a neighboring cell picked by leftover memory. The same game could then go differently on two computers and lose sync. The cars now keep the orders they have until the engine has a path. This differs from Yuri's Revenge, which has the fault.
