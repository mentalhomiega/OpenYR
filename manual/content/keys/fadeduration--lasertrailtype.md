---
key: FadeDuration
scope: lasertrailtype
summary: "The frames each segment of the trail takes to fade out."
see_also: ["system:laser-trails", "SegmentLength"]
when_omitted:
  kind: value
  value: "64"
---

Each segment starts at full strength and fades to nothing over this many frames, so a longer duration leaves a longer trail behind a moving object. See [Laser trails](/systems/laser-trails/#how-a-trail-is-drawn).
