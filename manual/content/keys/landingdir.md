---
key: LandingDir
summary: "The facing at which an aircraft lands, from 0 to 255."
see_also: ["system:aircraft-keys"]
when_omitted:
  kind: value
  value: "PoseDir"
---

`LandingDir` is a Phobos key. With a number below zero, an aircraft that needs no airfield keeps the facing it has.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
LandingDir=160
```
