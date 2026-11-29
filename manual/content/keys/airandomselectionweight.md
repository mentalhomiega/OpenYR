---
key: AIRandomSelectionWeight
summary: "This country's share of a computer player's random country pick."
see_also: [RandomSelectionWeight, Multiplay]
when_omitted:
  kind: computed
  note: "The country's `RandomSelectionWeight`."
---

`AIRandomSelectionWeight` is an Ares key for a country with `Multiplay=yes`. A computer player whose country the match leaves open gets a country picked in proportion to this weight, in place of the country's [`RandomSelectionWeight`](/keys/randomselectionweight/); 0 keeps computer players off the country. A value below 0 leaves `RandomSelectionWeight` in charge.

```ini title="rulesmd.ini"
[YuriCountry] ; a country
AIRandomSelectionWeight=3
```
