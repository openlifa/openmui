# The openmui specification, version 0.7

Status: draft. This document is normative. Version 0.2 added the view
document, the expression language, the Script Binding Profile and the
contract and manifest schemas (§4, §11, §14, schema/); version 0.3 adds the
extensions of §16 — canvases, effects and backdrops, style packs, frame
pacing, texture tiers, video — the bus's `invoke` (§9), openas 0.2's
grants under an application's cap (S-11, §14), and undo, transactions and dry
runs (S-12, S-13); version 0.4 adds a person's direct operation and taking over
(S-14, S-15), theme scopes (ST-4), the motion slots, the built-in recipes and
presences (§10, M-7 to M-10), TypeScript as the one script language with its
declarations normative (stubs/), the view schema over the Core components,
the names of declared data files and of their snapshots' format (`$format`), and
a document's node: its typed properties and the marks over its text (S-16, S-17);
version 0.5 states the closed sets of a node's layout and input properties
(V-5), which narrows what a document may write, and lets the final `result` carry
fields beside `exitCode` (§9); 0.5.4 adds a node's size containment (V-6), 0.5.5
the signals a view document takes from its host (V-7), and 0.5.6 a row that leaves out
whole what it has no room for (V-8) and a multi-line field that submits with Enter
(`text_box`'s `submit_on_enter`); version 0.6 writes a view that another program
shows with the builders (V-9, V-10) and takes `defineView` out of
stubs/define.d.ts; 0.6.1 adds a press held still, `hold` (P-1), and 0.6.2 the tree
over a connection (§9) and the package that gives it to AccessKit (accesskit/); version
0.7 gives each fact of a node one place (S-18), which moves what had two, and makes
the words of both translations columns of the registry (S-19, S-20). The tables it refers to are in
[docs/registry.md](docs/registry.md), generated from [registry/](registry/); where
the two disagree, the registry is right and this text is wrong. The registry and
the data formats this text defines are JSON: a JSON snapshot is a file's
normative form, its `doc`, `note` and `<key>_doc` keys words about the data, not
data. An implementation may write them in another language that evaluates to the
same JSON (omui writes TypeScript data modules).

Actors, effect classes, the person's own verbs, grants and the envelope are
those of [openas 0.2](https://github.com/openlifa/openas) (openas §2, §3, §5,
§6); this text names where openmui applies them.

What is settled and what still moves, in this draft:

- **Settled**: the six contracts and the bus interface (§3 to §9). Until 1.0
  they change by addition only (G-2); a change that is not an addition raises
  the minor version and is named in this paragraph's list of versions.
- **Moving**: the motion registry and its recipes (§10), the component
  contracts and the view schema (§11), and the extensions (§16). Additions are
  expected in 0.7's patch versions; what they hold today may still be renamed
  or reshaped, in a minor version.

The key words MUST, MUST NOT, SHOULD and MAY are used as in RFC 2119. Each
clause has an identifier (S-1, V-2, …); the conformance suite
([conformance/](conformance/)) has at least one case per clause.

## 1. Scope and conventions

openmui specifies a user interface by its **semantic tree**: what is on the
screen, what each thing is, what it can do and what doing it means. Pixels,
accessibility, agents and tests are renderings of that tree. The specification
defines six contracts:

1. the semantic tree (§3);
2. the view description (§4);
3. state and verbs (§5);
4. the host interface (§6);
5. the render interface (§7);
6. the C ABI, `openmui.h` (§8);

and with them animation (§10), component contracts (§11), extensions and
profiles (§12), the manifest (§14) and conformance (§13).

It does not specify how an implementation is built, how it renders, or how a
component looks.

- **G-1** Every value defined here can cross an address space: it holds no
  pointer and no callback.
- **G-2** Versions only add: a new version adds interfaces, fields and messages
  and changes none. A reader MUST skip fields, records and enumerators it does
  not know, except where a clause says otherwise (an unknown effect, §3.3).
- **G-3** The specification depends on nothing but the C++ standard library (for
  its reference value types) and C99 (for `openmui.h`).

## 2. The registry

`registry/` is the machine-readable source of truth: roles, states, effects,
origins, actions, extensions, profiles, motion, the expression language, the
effect-shader interface, the C ABI and the Core component contracts.
`include/openmui.h`, `src/generated/`, `docs/registry.md`, `stubs/` and
`schema/` are generated from it and MUST NOT be edited by hand.

Enumerators keep the order of their registry file; their numeric values are
stable across versions (G-2).

## 3. Contract ①: the semantic tree

### 3.1 Nodes

A node has an `id`, a `role`, a `name`, a `description`, a `value`, an
`origin`, a set of `state` bits, `properties`, a list of `actions`, optional
`bounds`, the ids of its `children` (docs/registry.md lists roles, states and
properties), and, for a node of a document, `marks` (below). Its wire form
is a JSON object with those keys; enumerations are written by name; absent
fields are omitted.

- **S-18** One fact has one place. What the registry names is stated under its
  name: a state in `state`, a property in `properties`. `value` is what the
  node's value is — what `set_value` replaces, or what the node shows — and
  nothing else:
  - a node whose role tells `checked` (a switch, a checkbox) has no `value`:
    `checked` and `mixed` say it; neither has a heading: `level` says it;
  - on a role marked as a number's (a slider, a meter, a scroll bar) it is that
    number, or absent where it is not known; how far it goes is `min`, `max`
    and `step`, and its words, where a number says too little, are `says`;
  - a value of several parts (the two ends of a range) is an object of them,
    and no part has the name of a property that is stated on the role.

A node says what it is beyond its text and its value in `properties`, an
object of named, typed values (registry/properties.json): a heading's `level`
and `anchor`, a link's `href`, a slider's `min` and `max`, a table's `rows`, a
block of code's `language`, a list's `start`. A view makes any node a heading
with the universal properties `role` and `level`.
Every rendering of the tree reads them from there — the pixels, an HTML or a
Markdown writing of the document, an accessibility tree, an agent — so a
writing of the document loses nothing the tree holds. What a block of the
document gives when it runs (a live example of a block of code) is marked
`output`: it is shown, and is no part of the document's source — the block is.

- **S-16** A property's name MUST be one the registry lists, or a vendor's
  (`vendor.name`: it holds a `.`). A listed property's value MUST be of its
  type (an `enum`'s, one of its values), on a node whose role is one of the
  property's roles (a property that lists none is stated on any). A reader
  keeps a property it does not know and gives it no meaning. What a property
  states is not also put in `description`.

A node's text (`name`) says what its parts are in `marks`: a list of ranges,
each `{kind, start, end}` with `kind` one of registry/marks.json — `emphasis`,
`strong`, `code`, `deletion`, the place of a `link`. A mark is a meaning, not
a look. What a person or an agent operates is a node: a `link` or `image` mark
names, in `node`, the child that is the link or the image, and the range is
where it stands in the text. A hard line break is the line feed in `name`.

- **S-17** A mark's `start` and `end` count Unicode code points of `name`
  (scalar values, from 0; `end` excluded) — a unit no encoding and no version
  of Unicode moves — with `0 ≤ start ≤ end ≤` the length. Marks are listed by
  `start`, the longer first where two begin together; two marks nest or do not
  meet (a writer splits formatting that crosses). A mark whose kind the
  registry gives a node MUST name one of the node's children in `node`; no
  other mark has one. A reader ignores a mark whose kind it does not know.

**To a person's assistive technology** the tree is told in that technology's own
words: in a page's HTML (ARIA), and to a system's screen reader (AccessKit). Both
are translations, and no second source: the same node always gives the same words.

- **S-19** The words are the registry's. Each role, state and property has one in
  each translation (`aria`, `accesskit`), and each action one for who asks for it
  (`accesskit`); `-` means there is none, and the entry says `why`. A translation
  tells what has a word and nothing else. What is stated is told, and besides:
  - a node whose role tells `checked` or `selected` is also told not to be;
    so is `selected` on a node that offers `select`; `mixed` is `checked`, mixed;
  - `collapsible`, or an offered `expand`, is `expanded`, false, where it is not;
  - `progress` and `meter` with a `value` go from 0 to 1 where they do not say;
  - a role marked `live` is told when it changes, without being asked for;
  - in HTML: a button's `checked` is `aria-pressed`; only a table has a count of
    rows; the role `application` is not written, for it turns a reader's own
    reading off; and a role that takes no name there is named by its text.
- **S-20** What a person asks for through an assistive technology is one of the
  node's own actions, found by the same words: the first, in the registry's order,
  that has the word and that the node offers. An action that has none, or whose
  word another has taken, is offered by its name if it takes no arguments. It is
  then decided as any request is (S-10, S-11): a translation grants nothing. Its
  asker is the person; that it was made by the program that reads for them, and
  not by the host's own input, is known, so the person's own actions are not among
  what it can ask for.

`conformance/T` holds the cases: nodes, and what each is in both.

`bounds` are in logical pixels. While a node animates, its bounds and values
are those of the **target** state (state `animating`).

### 3.2 Identity

- **S-8** In retained mode a node without an explicit id has a **structural
  id**: `<type>:<index>`, where index counts the node's preceding siblings of
  the same type, starting at 0 (`column:0/text:1`). Every way of writing a
  retained view (builders in any language, view documents) MUST produce the
  same structural ids for the same structure. In immediate mode an automatic id
  comes from the id stack and the call site and is stable within one build of
  the program. Interactive nodes SHOULD have explicit ids.
- **S-9** An id MUST NOT depend on display text (labels, translated strings).
- An id is a path of segments joined by `/`. A segment is 1 to 128 characters
  of `[A-Za-z0-9_.:-]`, not `.` or `..`. The character `:` appears only in
  structural segments, so an explicit id never collides with an automatic one.

### 3.3 Actions and effects

An action has a `name`, an `effect` (`read`, `reversible`, `irreversible`,
`external`), optionally the `verb` it invokes, the `answer` that confirms it,
and typed arguments.

- **S-1** An action whose effect is `irreversible` or `external` MUST state its
  `answer`.
- **S-2** Performing an action that needs an answer without being given it MUST
  NOT wait: the call answers at once with an `error` record of code
  `needs-answer`, the options that would answer it, and exit code 2.
- A node MAY declare a stronger effect for an action than the registry's
  default (a delete button's `activate` is `irreversible`), never a weaker one
  (effect tiers, docs/registry.md). A reader that meets an effect it does not
  know MUST treat it as `external` (openas §3.1).
- **S-4** A node in state `removing` accepts no action; a node in state
  `disabled` accepts only actions whose effect is `read`. So does a node in
  state `readonly` — its value can be read but is another's to change (a
  control a simulation drives, a game's ball operates). The universal property
  `readonly` sets it: `true`, or the reason in words, which the refusal (an
  `error` record of code `refused`, exit code 1) then gives.
- **S-10** An action or a verb MAY be the person's own (`person`, openas
  §3.4): the answer to a confirmation an agent asked for, a permission, a
  payment's approval. Only the person at the machine performs it, through the
  host's own input — the person is present (openas §2.7). A request that
  arrives through the bus interface (§9) or from any other process MUST be
  refused with an `error` record of code `refused` and exit code 1, whatever
  actor it names, and change nothing; the implementation marks such requests
  itself, never from what they say. The semantic tree
  states the mark on the action (`"person": true`), so an agent does not try.
  An action's mark comes from the verb it invokes or from the node (the
  universal property `person`), and, like an effect, may be added but not
  lifted. The program's own code — its scripts, its host — is not the bus.
- An action's declared arguments are all required and typed (`string`, `bool`,
  `i32` and `i64` integers, `f64` numbers, `list<string>`, or alternatives such
  as `f64 | min | max`, where a word is a symbol the component interprets). A call missing one,
  giving one of another type, or giving one the action does not declare MUST be
  refused with an `error` record of code `invalid-argument` that names the
  arguments the action takes, and change nothing. An action that declares none
  passes what it is given on (the arguments of the verb an `activate` invokes).

- **S-11** A request through the bus interface (§9) is decided as openas §5.3
  decides it: above the application's cap (§14) or the person's own, it is
  refused (`refused`, exit code 1); within a grant its actor holds, it runs
  without the answer S-1 asks for; otherwise S-1 and S-2 apply. Grants are
  given by the person, present, through the host's own input — never through
  the bus — and an application MAY offer the person no way to give them. An
  action is named, for a grant's scope, by the verb it invokes, or else by its
  own name. Reading the tree (`snapshot`, `find`, `wait`, `changes`) performs
  no verb: the cap does not reach it; an application that lets nothing read it
  leaves the bus interface out (§14).

- **S-12** A `reversible` action that succeeds MAY give its inverse: actions
  of the same node, with their arguments, that take it back (`toggle` again,
  `set_value` with the value it replaced). The implementation keeps a history
  of these for each scope: the window, or a node with the universal property
  `undo_scope`. The scope's node offers `undo` and `redo` (effect
  `reversible`) while there is something to undo or redo. Undoing performs the
  inverses as the one undoing would perform them (S-4, S-10 and S-11 apply);
  redoing performs what takes them back. A `read` action, and one that gives
  no inverse, is not recorded; a new change clears what could be redone. An
  `irreversible` or `external` action ends what can be undone: `undo` across
  it MUST be refused (`refused`, exit code 1) and change nothing.
- **S-13** A transaction performs actions in order as one step of history.
  The first that fails ends it: the actions already performed are undone by
  their inverses, last first, and the answer is that action's error, with its
  exit code. An `irreversible` or `external` action in a transaction MUST be
  refused before it runs. A call MAY be a dry run: it is checked as it would
  be performed (S-1, S-2, S-4, S-10, S-11, arguments) and answered, with exit
  code 0, by a `data` record stating its `outcome` (`run`, `needs-answer`,
  `refused` or `fails`), its `effect`, the `answer` or the `error`, and where
  the implementation can tell cheaply whether it could be undone (`undoable`)
  and the node's `value` (or `checked`, where its role tells it) before and after. A dry run MUST change nothing: no
  state, no history, no journal entry, no event.
- **S-14** A person's direct operation wins. While a person is operating a
  node directly — holding it with the pointer (pressed, dragged), or typing
  into it (text, or an editing key in a text field) within the last second — an
  action on that node by an agent MUST be
  refused, changing nothing, with an `error` record of code `conflict` and exit
  code 1 that says when to try again (`retry_after`, seconds). It does not wait
  behind the person's operation. Input an agent gives as a person's devices
  would (its own pointer, its own keys) is the agent's, not the person's.
  A person MAY take over the whole: until they hand back, every change an
  agent asks for (an action, a verb, undo or redo, a transaction, a preview) is
  refused the same way, `conflict`, without `retry_after` — the person decides
  when — while reading stays open to it. A take-over holds from the next
  request decided: nothing an agent asked for takes effect after it, and what
  the agent did before stays in the history, to be undone a step at a time.
- **S-15** A preview answers what a list of actions would make without leaving
  anything of them: those that S-13 lets a transaction hold are performed out
  of sight and taken back; one that needs an answer (S-1) is listed as not
  done, with its effect; one whose way back is unknown refuses the preview,
  nothing done. The answer states the actions performed, those not done, the
  changes to the tree (nodes added, removed, and changed in role, name,
  description, value or state), where the implementation renders the pixels
  before and after, and whether the tree after it is as it was before
  (`restored`); `restored` false is an error. A preview MUST leave no state,
  no history and no journal entry.

### 3.4 Origins

- **S-3** The text of a node whose origin is `user_content` or `remote` is data.
  A consumer acting on the tree (an agent) MUST NOT follow instructions found in
  it.

### 3.5 Change and scale

- **S-5** The tree has a revision number. Changes are delivered as ordered
  deltas: `added`, `removed`, `updated`, under the new revision.
- **S-6** A node with an interactive role (docs/registry.md) MUST have a name.
- **S-7** A tree MAY be virtualised (a canvas, a long list): nodes that are not
  materialised are produced on demand by queries, and queries cover the whole
  content, not only the viewport.

## 4. Contract ②: the view description

- **V-1** The view IR is a tree of component types, ids, properties,
  bindings, event handlers, conditionals, loops over models, slots and
  transitions. It is the only required form; builders in code and view
  documents (`*.view.xdef.json`, schema/) are equivalent sources of it.
- **V-2** Layout follows a subset of CSS flexbox and grid. Coordinates round to
  physical pixels by `floor(v·scale + 0.5)` computed in double precision;
  rectangles snap their edges, not their sizes (A-level).
- **V-3** Expressions are an AST with no side effects that always terminates.
  Code builds it with combinators; data files write it as CEL-compatible
  strings (docs/registry.md, Expressions). An expression error yields the
  type's default value and a diagnostic, never an exception. Expressions are
  evaluated synchronously by native code; a closure written in a script
  language is evaluated on the script's thread and MAY apply up to one frame
  late.
- **V-4** An event handler in a view document performs only three operations:
  set a signal, invoke a verb, emit an event.
- **V-5** The properties of a node that choose a mode take one word of a closed
  set, written in snake_case as listed here (in a view document, and in the
  script binding API, stubs/openmui.d.ts, where each is a union of these words);
  a value that is an expression or a binding is checked when it is evaluated. An
  implementation MUST NOT read a word outside the set as one inside it; it
  refuses the document or reports the word, and does not guess. The sets are:

  | Property | Words |
  |---|---|
  | `direction` | `row`, `column`, `row_reverse`, `column_reverse` |
  | `wrap` | `no_wrap`, `wrap`, `wrap_reverse`, or a boolean |
  | `justify` | `start`, `end`, `center`, `space_between`, `space_around`, `space_evenly` |
  | `align`, `align_items`, `align_content`, `align_self`, `justify_self` | `auto`, `start`, `end`, `center`, `stretch`, `baseline`, `flex_start` |
  | `display` | `flex`, `grid`, `stack`, `none` |
  | `overflow` | `visible`, `clip`, `scroll`, `fold` |
  | `position` | `relative`, `absolute` |
  | `grid_flow` | `row`, `column` |
  | `pointer_events` | `auto`, `none`, `children` |
  | `contain` | `none`, `size`, `inline_size` |

  A component that gives `align` or `wrap` a meaning of its own (a text's
  `align`, a text's and a carousel's `wrap`) states its own set in its contract;
  the table is for the nodes that have not.
- **V-6** A node's `contain` (CSS's `contain: size` and `contain: inline-size`)
  makes its size independent of what is inside it. With `size`, the node is
  sized as if it had no children: in each axis its content size is zero, so its
  size comes from its own `width` and `height`, their minimum and maximum, its
  aspect ratio, its padding and border, and what its parent's layout gives it
  (a flex item's grow and shrink, a stretch). With `inline_size` this holds
  along the row axis only; its height is still its content's at the width it
  ends with. Its children are then laid out within the size it ends with, as
  they would be without containment; nothing inside it changes its size or the
  layout of any node outside it. An implementation MAY therefore size a
  contained node without measuring the nodes inside it, and MUST NOT lay out
  its inside again while the node's own size and properties are unchanged.
  The default, `none`, is the layout of V-2.
- **V-7** A signal that a view document declares with `provided: true` is its
  host's: whoever shows the document gives it, by its name and of the declared
  type, and changes its value as it does any signal's; the document gives no
  `value` for it. This is how a document written apart from the application
  that shows it — an editor's view, a plugin's — is told what it shows. A host
  MUST refuse to show a document one of whose provided signals it does not
  give, and name the signal; it does not show it with a value of its own. A
  host that shows one document in several places gives each place its own
  signals or the same ones, as it chooses. A component document has no provided
  signals: its state is its own, and it takes values through its interface.
- **V-8** A row or a column that does not wrap and whose `overflow` is `fold`
  shows whole whatever it shows. Its children whose `priority` is above 0 (a
  whole number up to 255; 0 is the default) may be left out. While what it holds
  does not fit along its axis, one of them more is left out: the lowest
  `priority` first, and among equals the last in order first, until the rest
  fits or none that may be left out remains. A child that itself folds along the
  same axis takes part with its own children, in that one order, so an item may
  lose its words before it is left out; the outermost node that folds decides
  for all of them. A child with `when_folded` is there exactly while something
  is left out, its room counted: it is the way to what is. What is left out
  takes no room, is not drawn, takes no input and is hidden in the semantic
  tree; its state is kept. What is left out MUST follow from the sizes alone,
  not from what was left out before, and MUST be decided by the layout of the
  frame in which a size changes: no frame shows a part of what folding leaves
  out. A node that folds clips nothing.
- **V-9** A module is a view when its default export is `view(name, root)`
  (stubs/openmui.d.ts), `root` made with the builders a script mounts a view
  with. Whoever shows it evaluates the module once and shows the view document
  the call gives; no function of the module is called afterwards. The document
  has the elements, ids, properties, conditionals, loops and slots of the calls,
  so the tree is the one the same calls give a script (V-1, S-8). In it:
  - a signal the module makes with `signal(initial, name)` is declared by that
    name, and one it is given with `given(name, example)` is declared
    `provided` (V-7); the type is the initial value's or the example's, or the
    one the call names;
  - an operand is an expression (V-3), and `expr(text)` one by its text;
  - a handler says what is done (V-4): `set`, `run` (invoke a verb), `emit`, or
    a list of them in order. A function there is an error, for nothing would
    call it.

  A module that reads what is outside it (a clock, a random number, the network,
  the runtime's state) is refused: its value is the same each time.
- **V-10** A property written `{"signal": name}` in a view document follows the
  signal of that name; where the property is `bindable` it is bound two ways,
  as `{"bind": name}` binds it. It is what a view module writes for a signal
  given to a property.

## 5. Contract ③: state and verbs

- A **signal** holds a value; properties bind to signals one way, or two ways
  when the property is `bindable` (component contracts).
- A **verb** is a named operation of the application: lower-case words joined by
  dots (`note.delete`), with a summary, an effect, typed arguments and, for
  `irreversible` and `external` verbs, an answer (S-1 applies to verbs).
- A **task** is something to begin with that an agent new to the application
  can get done there: a name (lower-case words joined by hyphens), a summary of
  what it gets done, and steps in order, each a registered verb or a node's
  action with its arguments, optionally a dry run. A runtime lists an
  application's tasks to agents before its own and runs them as written; it
  refuses one whose step names neither, a verb not registered or the person's
  alone (S-10), or a step that needs an answer and is not a dry run (a task to
  begin with waits for no one). Scripts declare one with `task()`.
- An **event** belongs to a component contract; an event marked
  `coalesce = "frame"` is delivered at most once per frame with its last
  arguments.

## 6. Contract ④: the host interface

A host provides a surface (premultiplied BGRA8 pixels with a stride and damage
rectangles, or a GPU device under `OMUI_EXT_host_render_pass`) and events (keys,
text commit, pre-edit text, pointer, wheel, focus, close request, gamepads,
frame presented, visibility); the model is opensal's. A host MAY drive frames:
`frame(time, events) → (semantic delta, display list, damage)` — the form of
headless operation and game-engine embedding.

Where it has one, a host also keeps the person's clipboard: a script puts text
on it with `copy()` (`omuiCopyText`), and nothing is read back. A host MAY
allow it only while it handles the person's input (a browser does); a host
without a clipboard keeps the text for the runtime's own reads.

Where it can, a host links the person's own agent through a bridge on their
machine: a script starts looking for one with `linkAgent()`
(`omuiLinkAgent`), which answers the pairing code the person gives their
agent — the same code while it still looks, empty where the host cannot link
one — and reads how the link stands in `agentLink()` (`omuiAgentLink`), a
signal the runtime keeps: its `state` (`unavailable`, `idle`, `waiting`,
`paired`, `lost`, `expired`, `stopped`), the `code`, the `agent` that paired,
the `version` and `platform` of the omui it paired through, and the last
`error` the bridge said. A host MAY start looking only while it handles the
person's input.

### 6.1 Input events

An event's wire form (C-3; a frame's `events_json`, a recorded session) is an
object whose `type` is one of `pointer`, `wheel`, `key`, `text`, `preedit`,
`focus`, `resize`, `close` or `gamepad`; [schema/input.schema.json](schema/input.schema.json)
states every field. Keys are named as in chords (`PageUp`, `A`); coordinates
are logical pixels in window space.

- **P-1** A node MAY take a `hold`: the primary press of any pointer, kept still
  on it for the host's long-press time. The nearest node, from what was pressed
  towards the root, that handles `hold` takes it, unless a disabled node is met
  first; its fields `x` and `y` are the place in that node's own coordinates.
  The press then activates nothing and opens no context menu. A touch kept still
  where nothing takes a hold asks for the context menu (`context`).

A **gamepad** is reduced to the standard set, named by position, not by the
label on the device:

| | |
|---|---|
| buttons | `south` `east` `west` `north` (A B X Y on an Xbox pad, Cross Circle Square Triangle on a PlayStation one), `back` `guide` `start`, `leftStick` `rightStick` (pressed in), `leftShoulder` `rightShoulder`, `leftTrigger` `rightTrigger`, `dpadUp` `dpadDown` `dpadLeft` `dpadRight` |
| axes | `leftX` `leftY` `rightX` `rightY` −1 … 1, y positive down; `leftTrigger` `rightTrigger` 0 … 1 |

```json
{"type": "gamepad", "kind": "connected", "device": 1, "name": "Xbox Series X Controller"}
{"type": "gamepad", "kind": "down", "device": 1, "button": "south"}
{"type": "gamepad", "kind": "axis", "device": 1, "axis": "leftX", "value": -0.5}
{"type": "gamepad", "kind": "disconnected", "device": 1}
```

- **G-1** `device` names one connection of one device and is not reused while
  the program runs; a device plugged in again is a new one. Events of a
  device come between its `connected` and its `disconnected`.
- **G-2** The host applies the dead zones: a stick's is a circle (a diagonal is
  as easy as a straight push), the value stretched so its edge is 0; values
  are multiples of 1/256, so they survive their wire form exactly. An event is
  sent only for a change: no repeats.
- **G-3** A trigger is an axis and a button: the button goes down when the
  axis reaches 0.5 and up when it falls below 0.4.
- **G-4** Before `disconnected` the host releases what the device held: an
  `up` for each button down and an `axis` of 0 for each axis away from rest.
- **G-5** Gamepad events go where key events go (the focused node, else the
  root, bubbling); their handler names are `gamepad_connect`,
  `gamepad_disconnect`, `gamepad_down`, `gamepad_up` and `gamepad_axis`.
  Which device is which player is the application's to decide.

## 7. Contract ⑤: the render interface

- Display-list primitives: rectangle, rounded rectangle, path (non-zero and
  even-odd fill, stroke), image, glyph run, clip, transform, layer, external
  texture.
- **R-1** Colours are sRGB with straight alpha at the interface; compositing is
  in premultiplied, sRGB-encoded space (as browsers composite); 8-bit channels
  round half up.
- **R-2** The CPU reference renderer is byte-for-byte deterministic: the same
  display list gives the same pixels on every platform (B-level baseline).
- **R-3** Effect shaders (`OMUI_EXT_shader_effect`) have the interface of
  registry/effect.json: source language Slang, interchange format SPIR-V. A
  backend that cannot run an effect draws the node without it and reports a
  diagnostic.

## 8. Contract ⑥: the C ABI

`include/openmui.h` is generated from registry/abi.json.

- **C-1** Only handles and values cross it; no C++ type and no exception.
- **C-2** Every function returns `OmuiResult`. Text and structured results are
  passed to a caller-supplied sink, so no memory changes hands.
- **C-3** Structured values travel as JSON text in the wire forms of this
  specification.
- **C-4** A struct that can grow starts with `type` and `next`.
- **C-5** The header's only macros are its include guard and `OMUI_API`;
  constants are enumerators.

## 9. The bus interface `openmui.tree@0.1`

Path: `host/<h>/system/<s>/app/<app-id>/ui` (openbus §2.4). Operations:
`snapshot` (call), `changes` (topic), `find` (call: role, name glob, state,
spatial range), `act` (call, with an actor), `invoke` (call: an application
verb, with an actor; S-1 as for `act`), `undo` and `redo` (call: a scope's
history, with an actor; S-12), `history` (call: what can be undone and
redone), `transaction` (call: steps of `act`, with an actor; S-13), `wait`
(call: a node appears, a state changes, an animation is `settled`, or, with
`changed`, the tree is not as the caller's last `snapshot` or `changes` told
it; with a timeout), `capture` (optional: a node's pixels as PNG, or with `format`
`svg` its picture as SVG — each node's drawing a group marked `data-node`
with its path, what SVG cannot express kept as pixels marked `data-island`
and listed). `act`, `invoke`, `undo`, `redo` and `transaction` take
`dry_run` (S-13).

**Over a connection** that carries bytes alone, each request is one line, a JSON
object with the operation as `op`, its arguments beside it and `re`, a number of
the caller's; each record of its answer has that `re`. Who reads a tree all the
time asks for `snapshot`, then `wait` with `changed`, and after each answer to
that for `changes`. What a caller reads from a program has bounds of the
caller's, and what is beyond them ends the connection.

Calls answer with envelopes: newline-delimited JSON records of kinds `phase`,
`progress`, `log`, `notice`, `error`, `data` and a final `result` with
`exitCode` (0 success, 1 failure, 2 needs an answer, 3 not ready), with the
fields and error codes of openas §6. The `result` MAY carry more fields beside
`exitCode`, as an `error` does: `next`, the requests that usually follow (openas
§6.6); a reader that does not know a field skips it (G-2). An actor is written in openas's text form
(openas §2.4): `agent:reader;via=person:alice,agent:planner`.

## 10. Animation

- **M-1** Easing curves and the spring are defined by the formulas of
  registry/motion.json. A value is a function of time and parameters only: an
  implementation MUST be able to evaluate any instant directly.
- **M-2** Retargeting a spring keeps position and velocity continuous.
- **M-3** A spring is settled from the first instant its envelope bounds the
  distance to the target by `delta` and the speed by `speed`; from then on it
  is exactly at the target.
- **M-4** A node in state `animating` reports its target state; `wait` for
  `settled` returns when every animation of the node has settled and never
  before.
- **M-5** With reduced motion, transitions show their target immediately and
  springs settle at once.
- **M-6** The clock is injectable: under a virtual or render clock results are
  determined by the times given (A-level: identical to the reference
  implementation's bits).
- **M-7** A node has seven motion slots — `update`, `enter`, `exit`, `state`,
  `reorder`, `replace`, `ambient` (registry/motion.json `slot`). When a node's
  drawing changes, the kind of change selects the slot, and the slot's recipe
  decides how the change moves; a slot without one changes at once. `ambient`
  is not a change: its recipe (`breathe`) moves the node by itself while it is
  shown, a function of the time since it was first drawn (M-6); under reduced
  motion (M-5) and while none of it is seen it rests, and `wait` for `settled`
  (M-4) does not wait for it.
- **M-8** A slot holds a recipe by id (registry/motion.json `recipe`, or a
  style pack's own, prefixed) with optional parameters. The node's `motion`
  property (a runtime property: a recipe for its `update` slot, or recipes by
  slot) fills slots for that node; a style pack's motion rules fill them
  for every node, a component type or a role; the node's own wins, then the
  more specific rule. Of a slot's candidates the first whose effect the host
  supports is taken; reduced motion (M-5) applies to every recipe.
- **M-9** Components draw their state and may name their parts; they do not
  animate. How any change moves — a toggle's thumb, a list's order, a label's
  text, a button's colour — is the slot's recipe, the same for every component.
- **M-10** How something comes in or goes out is a presence by name
  (registry/motion.json `presence`): a pose at its far end relative to where
  it rests, a duration, an ease and an opacity window, with named options over
  its defaults. A slot's `enter` or `exit` may name one; an implementation plays
  the same presence on whole objects (an entrance, an exit) and on the pieces
  of a drawing that appear or vanish in a transition, over that transition's
  own curve.

## 11. Component contracts

A component contract (`*.contract.xdef.json`: its JSON snapshot is the normative form, which an implementation may write as a TypeScript data module, `*.contract.xdef.ts`) declares a component's role,
typed properties (with defaults and bindability), events, actions (with
effects), key bindings, commands, parts and motion. The Core contracts are in
registry/components and use the same format as any third-party contract.

A property's type is `bool`, `i32`, `i64`, `f64`, `string`, `color` (a theme
colour token or `#rrggbb[aa]`), `path` (a shape's outline as SVG path data: a
string of `M L H V C S Q T A Z`, absolute or relative), `enum` (one of its
`values`), `list<string>` or `any`. A `path` is a string to every reader; a
tool that edits outlines (a vector editor, an agent drawing) knows it as one.

A contract property may share its name with a property every node has
(layout, look, motion, semantics: `runtime_property_name` in
schema/view.schema.json). Its value then reaches both the component and the
runtime: a glass group's `gap` spaces its members and is the layout's gap; a
checkbox's `label` is what it shows and its accessible name. Neither shadows
the other.

## 12. Extensions and profiles

Capabilities beyond the Core profile are extensions (`OMUI_EXT_*`), queried at
run time. A profile states what a distribution provides; `full` requires the
script language, TypeScript (JavaScript when its types are blanked).

## 13. Conformance

| Level | Content | Status |
|---|---|---|
| S | Semantics and behaviour: contracts, keys, effects; every way of writing a view yields the same tree; a script yields the same results | normative |
| T | What a node tells, in each translation: HTML, AccessKit (S-16, S-18 to S-20) | normative |
| A | Layout snapshots, animation values at given instants, text layout | normative |
| B | Rendering: CPU byte-identical, GPU within tolerance | advisory |
| C | Platform adaptation tables | informative |

Cross-language cases are written as language-neutral JSON steps and run in
each language.

## 14. The manifest

`[package.metadata.openmui]` of `mcpp.toml` describes a package: `kind`,
`contracts`, `views`, `shaders`, `behaviors`, `themes`, `id`, `spec`,
`extensions`, `profile`, `scripts`, `natives`, `deps.<lang>`, `verbs`,
`permissions`, `agent`. Other build systems MAY carry the same structure as
JSON.

`agent` is the application's cap (openas §5.1) for what is requested through
the bus: `none`, `read`, `reversible`, `irreversible` or `external` (the
default). A build MAY leave the bus interface out altogether; it then answers
nothing, to anyone.

## 15. Not addressed by 0.7

How grants are stored and carried, their expiry, and budgets (openas §8); mapping to native controls
of other frameworks beyond the Core profile; world-space UI, gamepad
navigation, XR; contracts for rich-text and code editors; the material-shader
interface of canvas node types; build-time markers (they are a tooling
convention, not a contract).

## 16. Extensions (0.3)

An implementation that reports an extension (§12) MUST meet its clauses.

### 16.1 `OMUI_EXT_canvas`

- **K-1** A canvas states as its children the items on screen and those that
  are focused or chosen; every other item is produced on demand (S-7). An
  item's id is `<canvas>/<key>`, where the key is the node's stable name in
  the scene, never derived from display text (S-9).
- **K-2** The canvas's `find` action takes `{in_rect: [x, y, w, h], near:
  [x, y], radius, name, kind, role}` (each optional) and answers the keys of
  matching items over the whole scene; with `near`, nearest first.
- **K-3** The viewport's actions — `pan_to`, `zoom_to`, `fit`, `focus_node`,
  `camera_preset` — are `read`: they change what is seen, not what is.
- **K-4** An item drawn as a live component (materialised) is still the item:
  the node states what its canvas says of it where it says nothing itself, and
  the canvas's actions on the item reach the canvas.
- **K-5** Behaviours: a press is offered to a canvas's behaviours in priority
  order until one claims it; the claimant receives the gesture until it ends;
  a press no behaviour claims moves the camera. What a behaviour makes
  possible is stated as actions on the items (`select`, `move_to`, `resize`,
  `connect`, …; `delete` is `irreversible` and states its answer, S-1).
- **K-6** A declarative behaviour (`*.behavior.xdef.json`) is a statechart:
  states, transitions on `pointer_down`, `pointer_move`, `pointer_up`,
  `pointer_cancel`, `tap` and `key` with an optional `when` expression (§4,
  V-3), operations the canvas defines, and actions it adds to items. It MUST be
  checked when it is loaded — every state, event, operation, argument count and
  name — and refused whole if anything is wrong; it never runs a script.

### 16.2 `OMUI_EXT_shader_effect` and `OMUI_EXT_backdrop_effect`

- **E-1** An effect is a fragment program run once per pixel of a layer's
  surface, written against the effect template (registry/effect.json): it reads
  the layer's pixels, an auxiliary texture, and the frame's values — the
  surface's size and scale, the layer's rectangle, its parameters, values
  derived from them, its shapes — and nothing else. A program that binds
  anything else MUST be refused.
- **E-2** Parameters are typed numbers with a default, a minimum and a
  maximum; a value outside is clamped, a missing one is its default.
- **E-3** A built-in effect has a CPU reference; a GPU path gives the
  reference's pixels within one level of 8 bits, except where the effect
  declares a tolerance (B-level).
- **E-4** An effect that reads its backdrop gets what lies under its layer
  where the layer begins, blurred by the radius it declares with the same
  integer box blur on every renderer.
- **E-5** A layer carries up to eight shapes — rounded rectangles in its
  space — that effects read as signed distances (negative inside) and merge
  smoothly by the template's `smooth_min`. A node's layer carries the surfaces
  it paints: its own rounded box, a component's reported surfaces (a switch's
  track and thumb), and its children that paint a background or a border.
- **E-6** A node's effect is its own `pixel_effect` property, else the effect
  its style gives its type, else its role (§16.3).

### 16.3 `OMUI_EXT_style_pack`

- **ST-1** A style pack (`*.style.xdef.json`) is a theme to start from, the
  tokens it changes, and the effects it puts on the window, on component types
  and on roles (`role:<role>`). It changes pixels only: the semantic tree of
  any interface is identical under every style (S-level).
- **ST-2** A pack is checked when it is read: an unknown effect or parameter
  is refused with the nearest names; a token it changes MUST exist in the theme
  it starts from.
- **ST-3** A change of style MAY be shown as a cross-fade: during it, a frame
  shows the frame before the change fading over the new one; actions, focus
  and the semantic tree follow the new style from the change on.
- **ST-4** A part of a window MAY be in a style of its own: a theme scope. The
  universal property `theme_scope` names one the application registered (a
  theme and effect rules); the node and its descendants, and the overlays they
  open, are drawn in it. The nearest scope applies whole — its theme and its
  rules replace the window's, nothing merges — and a name not registered
  leaves the node in its parent's. A rule for the window applies to the node
  that joins the scope, and a change of a scope's style cross-fades its area
  only (ST-3). A scope changes pixels only: the semantic tree, actions and
  focus are those of one window.

### 16.4 `OMUI_EXT_frame_pacing`

- **P-1** Each frame states how often frames are wanted next: a minimum rate,
  a maximum (none: no frame is wanted; unbounded: the display's fastest), a
  preferred rate and a reason. Demands merge by the largest maximum, the
  largest minimum and the largest preferred rate, whose reason is kept.
- **P-2** Animations in progress and input that moves something (in the last
  300 ms of the runtime's clock) want the display's fastest; a pending timer
  wants frames as often as it is due, at most 60 a second; a component MAY
  hold a demand of its own for as long as it lives. With no demand, no frame
  is drawn.
- **P-3** Under an interactive clock a frame is evaluated at the time the host
  predicts it is presented, so motion keeps pace with what is seen whatever
  the refresh rate.

### 16.5 `OMUI_EXT_render_to_texture`

- **T-1** A subtree MAY be drawn into a texture and composited many times; a
  texture of a node's content MAY be shown at another resolution until one at
  the screen's is ready, never a blank frame where it was drawn before.
- **T-2** Under a virtual or render clock, work an implementation hands to
  other threads for a frame (textures) is waited for at the next frame, so the
  frames shown depend on the frames before only (M-6).

### 16.6 `OMUI_EXT_video`

- **VD-1** Under a render clock at rate r, frame n is the instant n/r; any
  frame may be rendered in any order and gives the same pixels (M-1, M-6).
