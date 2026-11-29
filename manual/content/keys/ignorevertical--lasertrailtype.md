---
key: IgnoreVertical
scope: lasertrailtype
summary: "With yes, a segment that moved mostly up or down is not drawn."
see_also: ["system:laser-trails", "SegmentLength"]
when_omitted:
  kind: value
  value: "no"
---

With `yes`, a due segment is drawn only when the object moved more than 16 leptons across the ground along one of the map's axes; a segment from a climb or a fall still moves the trail on, but leaves a gap. See [Laser trails](/systems/laser-trails/#how-a-trail-is-drawn).
