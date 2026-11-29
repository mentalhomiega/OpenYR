---
key: SegmentLength
scope: lasertrailtype
summary: "The distance in leptons an object moves before its trail lays the next segment."
see_also: ["system:laser-trails", "IgnoreVertical"]
when_omitted:
  kind: value
  value: "128"
---

A trail lays a new straight segment once its object is more than this many leptons, measured in three dimensions, from where the last segment ended. A longer length draws fewer, longer segments; 256 leptons make one cell. See [Laser trails](/systems/laser-trails/#how-a-trail-is-drawn).
