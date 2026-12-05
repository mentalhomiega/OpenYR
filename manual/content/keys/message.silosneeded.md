---
key: Message.SilosNeeded
summary: The CSF label printed with the silos needed warning.
see_also: [Refinery.UseStorage, Storage, "system:tiberium"]
when_omitted:
  kind: value
  value: none
  note: No text is printed.
---

`Message.SilosNeeded` names a string table label in `[General]`. Its text is printed in the message list for the player whenever the silos needed warning plays, which happens when the house's free storage falls below 30 units while it has more than 50 in all, as [Credits and storage](/systems/tiberium/#credits-and-storage) describes. A label whose text is empty prints an empty line, which is the way to turn the message off in a map whose rules set it. An Ares key.
