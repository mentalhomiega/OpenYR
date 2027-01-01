---
key: PowerPlantEnhancer.PowerPlants
summary: "Lists the power plants that make more power because of this structure."
see_also: [PowerPlantEnhancer.Range, Power]
when_omitted:
  kind: value
  value: "no power plant"
---

`PowerPlantEnhancer.PowerPlants` is a Phobos key. [`PowerPlantEnhancer.Amount`](/keys/powerplantenhancer.amount/) and [`PowerPlantEnhancer.Factor`](/keys/powerplantenhancer.factor/) set how much more. The structure must be powered on and belong to the same house as the plant.

```ini title="rulesmd.ini"
[GATECH]
PowerPlantEnhancer.PowerPlants=GAPOWR
PowerPlantEnhancer.Amount=100
```
