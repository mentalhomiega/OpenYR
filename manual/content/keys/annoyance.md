---
key: Annoyance
summary: Makes a team that is under way stop and regroup when one of its members is damaged.
see_also: [Suicide, Stray, "system:base-attacked"]
when_omitted:
  kind: value
  value: "no"
---

`Annoyance=yes` makes a team that is under way stop and regroup when one of its members is damaged. A team is under way once it has started running its script. A team that is still gathering, or that was sent back to regroup, is not under way. With or without this setting, damage to such a team drops its center and marks it to reform, so once it starts it gathers on a new center before running its script. [Answering damage](/systems/ai-team-execution/#answering-damage) covers both cases.

A team that is under way responds only under **all of** these conditions:

- the attacker is not a member of the team;
- the team's most recently joined member, which need not be the member that was hit, is not an aircraft and has a primary weapon;
- the attacker is not already the team's current target.

The attacker may be an ally. When the conditions hold, a team with this setting drops its center and reforms. It stops running its script, gathers on a newly computed center, and then resumes the script line it was on. It does not take the attacker as its target. A team without this setting carries on as before.

With [`TeamRetaliate=yes`](/keys/teamretaliate/) in `[General]`, a team with no current target also takes an attacker that is not allied as its target, whatever this setting says.

[`Suicide=yes`](/keys/suicide/#scope-teamtype) switches off the whole response to damage, including this setting.
