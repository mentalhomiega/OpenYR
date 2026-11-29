---
key: SelfHealing
scope: shieldtype
label: Shield self-healing amount
see_also: ["system:shields", "SelfHealing.RestartInCombat"]
when_omitted:
  kind: value
  value: "0.0"
---

The strength a shield that is up regains each [`SelfHealing.Rate`](/keys/selfhealing.rate/#scope-shieldtype), up to full. A value from -1 to 1, such as `10%`, is that share of the full strength, rounded to the nearest point; any other value is a number of points, with its fraction dropped. A negative value drains the shield instead and can break it. 0 turns self-healing off. See [Recovering](/systems/shields/#recovering).
