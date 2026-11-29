---
key: DiscardOn.Sequences
summary: "Infantry sequences that discard an effect with DiscardOn=sequence."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "none"
---

Write the sequence names of the art `Sequence` section, such as `Walk`, `Prone`, `FireUp`, `Deployed` or `Shovel`. Only infantry play sequences. [`DiscardOn.Sequences.Immediate`](/keys/discardon.sequences.immediate/#scope-attacheffecttype) decides whether the effect is discarded while a listed sequence plays or when it ends. See [Discard conditions](/systems/attached-effect-types/#discard-conditions).
