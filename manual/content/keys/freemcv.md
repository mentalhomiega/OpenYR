---
key: FreeMCV
summary: Lets a crate give a construction vehicle to a house without a base.
see_also: ["system:crates", "system:phobos-general-keys"]
when_omitted:
  kind: value
  value: "yes"
---

Outside a campaign, a crate gives a free MCV to a house that has lost its base, whatever result the crate drew, unless [`UnitCrateType`](/keys/unitcratetype/) names another vehicle. With `no` the crate keeps its own result. `FreeMCV.CreditsThreshold` is the money the house needs, `1500` when omitted. A later conversion can still turn the MCV into money. [Outside a campaign](/systems/crates/#outside-a-campaign) lists the conditions.
