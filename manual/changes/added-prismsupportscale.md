---
title: Add PrismSupportScale for Ares prism networks
category: feature
release: 0.2.0
targets:
- type: key
  id: PrismSupportScale
  effect: added
credit:
- MentalHomiega
---

[`PrismSupportScale`](/keys/prismsupportscale/) sets how much of each supporter's modifier an Ares prism network adds, 50% by default. Reference runs of Mental Omega with Ares showed about half the damage gain that the full modifier gives. Set `PrismSupportScale=100%` for the previous behavior. The stock network is unchanged.
