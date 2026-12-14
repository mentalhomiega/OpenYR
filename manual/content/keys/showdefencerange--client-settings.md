---
key: ShowDefenceRange
scope: client-settings
label: Show defence range when selected
see_also: [InterfaceStyle]
when_omitted:
  kind: computed
  note: '`yes` when [`InterfaceStyle`](/keys/interfacestyle/#scope-client-settings) is `Modern` (its default), `no` for the Classic interface.'
---

`ShowDefenceRange=yes` draws a ring at the range of a selected defence's primary weapon. The ring shows only for your own structures, and only while they have power. A structure whose type has its own radial indicator, such as the Gap Generator, keeps that indicator and draws no second ring.

The **Show defence range when selected** switch on the Debug tab of the settings sets the key. The tab shows only while [Debug mode](/keys/debugmode/) is on; a stored value still applies while it is hidden.
