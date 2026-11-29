---
key: ClonedAs
summary: "The type a cloning structure releases when it copies this object."
see_also: [ClonedAt, Cloning, CloningFacility]
when_omitted:
  kind: value
  value: "this type"
---

`ClonedAs` is an Ares key for an infantry or vehicle type. When a cloning vat, a [`CloningFacility=yes`](/keys/cloningfacility/) structure or a structure in [`ClonedAt`](/keys/clonedat/) copies an object of this type as a factory releases it, the copy is of the type named here. The named type must be of the same kind: an infantry type for infantry, a vehicle type for a vehicle; another kind, or a name that matches no type, leaves the copy as this type.

```ini title="rulesmd.ini"
[E1] ; an InfantryType
ClonedAs=E2
```
