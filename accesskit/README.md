# openmui-accesskit

A program's semantic tree for the system's screen reader. It reads the tree over `openmui.tree@0.1` ([SPEC §9](../SPEC.md)) and
says it in the words of [AccessKit](https://accesskit.dev), whose adapters serve UI Automation, NSAccessibility and AT-SPI.

| Part | What it is |
|---|---|
| `made`, `request_of` | a node and a request as AccessKit's structures, and back; as values they are the specification's (`describe`, `act_of`: S-19, S-20) |
| `Reading` | one conversation with a program: lines out, lines in |
| `View` | one window of it: the tree beneath a node, what changed in it, what is asked of it |

- **What a program says has bounds** (`Limits`: nodes, depth, a text, a line, and the bytes of all of it), and is told as one tree or not at all: no node has two
  places, and a child that was not told is left out.
- **What is asked carries its effect.** What is beyond the most a reader may do is not said to the program, and what only
  the person does at the device is never.
- **What is not a tree is not told.** Where a program gives a node two places, its window is a window alone from then on. An
  answer in several records counts when all of it has come.
- **What was chosen is done, or nothing.** A screen reader knows an action without a word of AccessKit's by the number of its name.
- **One thread.** An adapter asks on a thread of its own; whoever gives it `whole()` there holds a lock over the reading and its views.
- **It knows no window and no connection.** Whoever has them writes the lines and gives the updates to an adapter.
- A text field is its value: where its caret is, and where each line lies, the tree does not say yet.

It is a package of its own because the specification is the standard library alone. `mcpp test` here are its tests.
