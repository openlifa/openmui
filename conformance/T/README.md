# CTS level T: what a node tells, in each translation

`told.cases.xdef.json` is written in no language. Each case is a node in its wire form ([SPEC §3.1](../../SPEC.md)) and what it has to be in the two translations of the tree (S-19):

| Key | What it is |
|---|---|
| `aria` | the node's attributes in HTML, and no others: role, name, what it tells, whether it takes the focus |
| `accesskit` | the node's properties in AccessKit, by their names there; `actions` what a screen reader can ask of it, `custom` what it can ask by name |
| `asked` | what a screen reader asks (`by`, with a `number`, a `text`, a `custom` index or a `point`), and which of the node's own actions that is, with its arguments (`does`, `args`); `does` null: none |
| `refused` | the clause `check` finds the node to break; such a case has no translation |

Every implementation of a translation passes the cases of its column. Here that is `tests/told_test.cpp` (HTML, and `refused`) and `accesskit/tests/told_test.cpp` (AccessKit, and `asked`).
