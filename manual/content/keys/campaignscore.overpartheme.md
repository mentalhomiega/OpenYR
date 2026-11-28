---
key: CampaignScore.OverParTheme
summary: The theme played behind the campaign score screen for a side when the mission was won in more than its par time.
see_also: ["CampaignScore.UnderParTheme", "system:music"]
when_omitted:
  kind: value
  value: SCORE
---

The screen plays the theme when it opens after a mission won in more than the par time for the difficulty, counted in whole seconds, the same test that picks the under-par or over-par title. A name that no theme has plays `SCORE`.
