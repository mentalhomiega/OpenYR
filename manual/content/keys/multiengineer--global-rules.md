---
key: MultiEngineer
scope: global-rules
label: Multi engineer
when_omitted:
  kind: value
  value: "no"
  note: The stock rules set `no`.
---

`MultiEngineer` sets the starting state of the Multi Engineer option on the skirmish setup screen. The screen shows this value until a match starts from it. With the option off, one engineer captures a structure at any strength. With it on, an engineer damages a structure that is too strong to be captured: one above [`EngineerCaptureLevel`](/keys/engineercapturelevel/) where the rules set that key or [`EngineerDamage`](/keys/engineerdamage/), and one above [`ConditionRed`](/keys/conditionred/) where they set neither. In a campaign one engineer always captures. [Damaging it instead](/systems/capture/#damaging-it-instead) describes both rules.
