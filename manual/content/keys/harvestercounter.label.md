---
key: HarvesterCounter.Label
summary: "The string-table label whose text comes before the numbers of the harvester counter."
see_also: ["system:sidebar", "system:power", "HarvesterCounter.Show"]
when_omitted:
  kind: value
  value: ""
---

HarvesterCounter.Label is a Phobos key. Set it in `[Sidebar]` of UIMD.INI. The label's text is printed directly before `active/total`; add a trailing space to the text in the string table to separate them. An empty value prints no label. A label the string table lacks prints its placeholder text.

```ini title="UIMD.INI"
[Sidebar]
HarvesterCounter.Label=GUI:Harvesters
```
