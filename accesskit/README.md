# openmui-accesskit

A program's semantic tree for the system's screen reader. It reads the tree over `openmui.tree@0.1` ([SPEC §9](../SPEC.md)) and
says it in the words of [AccessKit](https://accesskit.dev), whose adapters serve UI Automation, NSAccessibility and AT-SPI.

| Part | What it is |
|---|---|
| `describe`, `act_of` | a node as AccessKit models one, and a request as the node's own action. The words are the registry's `accesskit` columns (S-19, S-20); one that AccessKit has not does not compile |
| `made`, `request_of` | the same as AccessKit's structures |
| `Reading` | one conversation with a program: lines out, lines in |
| `View` | one window of it: the tree beneath a node, what changed in it, what is asked of it |

- **What a program says has bounds** (`Limits`: nodes, depth, text, a line), and is told as one tree or not at all: no node has two
  places, and a child that was not told is left out.
- **What is asked carries its effect.** What is beyond the most a reader may do is not said to the program, and what only
  the person does at the device is never.
- **It knows no window and no connection.** Whoever has them writes the lines and gives the updates to an adapter.
- A text field is its value: where its caret is, and where each line lies, the tree does not say yet.

It is a package of its own because the specification is the standard library alone. `mcpp test` here are its tests.
