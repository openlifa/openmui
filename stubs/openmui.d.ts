// openmui — the script binding API (component-binding §5.2): what
// `import { … } from "openmui"` gives a script, written by hand and normative.
// The builders of the components a runtime registers are declared with it,
// one for each (core.d.ts for the Core profile, generated from the registry;
// a package's own from its contracts); a tool that type-checks an application
// puts them in this module beside what is here.
//
// Two tiers (D-158), one path: the everyday API first — state, expressions,
// regions, mounting, verbs, models, themes, messages — what most scripts
// need; then the full API — any element by its type name, the tree as the
// protocol sees it (`find`, `act`, `snapshot`), view documents — for what the
// first does not cover. The everyday calls are made of the full ones.
//
// ── the everyday API ─────────────────────────────────────────────────────

/** A value as JSON carries it: what signals, models, verbs and natives exchange. */
export type Json = null | boolean | number | string | Json[] | { [key: string]: Json };

/** A value, or an expression of one, or a signal holding one: what a property and an operator take.
 *  Text may also be a message (`tr("inbox.count", { count })`), and a list one of these for each of its items. */
export type Operand<T = unknown> = T | Expr<T> | Signal<T> | (unknown extends T ? Tr : [T] extends [string] ? Tr : [T] extends [readonly (infer Item)[]] ? readonly Operand<Item>[] : never);

/** An expression the runtime evaluates (CEL-compatible text, registry/expr.json), with the signals it reads.
 *  `T` documents what it gives; the language is typed when the runtime reads it, so any expression fits any property. */
export declare class Expr<T = unknown> {
    readonly text: string;
    readonly signals: readonly number[];
    /** A field of a map or a row: `row.field("title")` (a row also reads `row.title`). */
    field(name: string): Expr;
    /** An element of a list, or a value of a map: `list.at(0)`, `map.at("key")`. */
    at(index: Operand<number | string>): Expr;
    add(other: Operand): Expr;
    sub(other: Operand<number>): Expr<number>;
    mul(other: Operand<number>): Expr<number>;
    div(other: Operand<number>): Expr<number>;
    mod(other: Operand<number>): Expr<number>;
    eq(other: Operand): Expr<boolean>;
    ne(other: Operand): Expr<boolean>;
    lt(other: Operand): Expr<boolean>;
    le(other: Operand): Expr<boolean>;
    gt(other: Operand): Expr<boolean>;
    ge(other: Operand): Expr<boolean>;
    and(other: Operand<boolean>): Expr<boolean>;
    or(other: Operand<boolean>): Expr<boolean>;
    not(): Expr<boolean>;
    neg(): Expr<number>;
}

/** State the runtime holds; used in a property it is live, and a bindable property writes it back. */
export declare class Signal<T = unknown> {
    readonly handle: number;
    readonly expr: Expr<T>;
    get(): T;
    set(value: T): void;
    value: T;
    update(change: (value: T) => T): void;
    watch(listener: (value: T) => void): void;
    field(name: string): Expr;
    at(index: Operand<number | string>): Expr;
    add(other: Operand): Expr;
    sub(other: Operand<number>): Expr<number>;
    mul(other: Operand<number>): Expr<number>;
    div(other: Operand<number>): Expr<number>;
    mod(other: Operand<number>): Expr<number>;
    eq(other: Operand): Expr<boolean>;
    ne(other: Operand): Expr<boolean>;
    lt(other: Operand): Expr<boolean>;
    le(other: Operand): Expr<boolean>;
    gt(other: Operand): Expr<boolean>;
    ge(other: Operand): Expr<boolean>;
    and(other: Operand<boolean>): Expr<boolean>;
    or(other: Operand<boolean>): Expr<boolean>;
    not(): Expr<boolean>;
    neg(): Expr<number>;
}

/** What a signal holds, as a view document says it. */
export type SignalType = "bool" | "int" | "double" | "string" | "list" | "map" | "any";
/** A signal of the runtime; `key` keeps its value across a reload, and is its name in a view. `type`: in a view, where the
 *  initial value does not say it (a double that begins as 0). */
export declare function signal<T>(initial: T, key?: string, type?: SignalType): Signal<T>;
/** In a view: a signal that whoever shows it gives, by its name; `example` says what is in it. A map's fields are its own
 *  (`state.view`); one that is called as a signal's method is, is `state.field("value")`. */
export declare function given<T>(name: string, example: T, type?: SignalType): { at(index: Operand<number | string>): Row; field(name: string): Row } & Signal<T> & { readonly [field: string]: Row };

export declare function add(a: Operand, b: Operand): Expr;
export declare function sub(a: Operand<number>, b: Operand<number>): Expr<number>;
export declare function mul(a: Operand<number>, b: Operand<number>): Expr<number>;
export declare function div(a: Operand<number>, b: Operand<number>): Expr<number>;
export declare function mod(a: Operand<number>, b: Operand<number>): Expr<number>;
export declare function neg(a: Operand<number>): Expr<number>;
export declare function eq(a: Operand, b: Operand): Expr<boolean>;
export declare function ne(a: Operand, b: Operand): Expr<boolean>;
export declare function lt(a: Operand, b: Operand): Expr<boolean>;
export declare function le(a: Operand, b: Operand): Expr<boolean>;
export declare function gt(a: Operand, b: Operand): Expr<boolean>;
export declare function ge(a: Operand, b: Operand): Expr<boolean>;
export declare function and(a: Operand<boolean>, b: Operand<boolean>): Expr<boolean>;
export declare function or(a: Operand<boolean>, b: Operand<boolean>): Expr<boolean>;
export declare function not(a: Operand<boolean>): Expr<boolean>;
/** A built-in function of the expression language (registry/expr.json): `call("max", a, b)`. */
export declare function call(name: string, ...args: Operand[]): Expr;
/** `fmt("{} to go", remaining)`: text with the arguments in its braces. */
export declare function fmt(pattern: Operand<string>, ...args: Operand[]): Expr<string>;
/** In a view: an expression by its text, where the functions here do not reach. */
export declare function expr<T = unknown>(text: string): Expr<T>;
/** `select(cond, then, otherwise)`: one of two values as the condition says; either may be a message. */
export declare function select<T, U = T>(cond: Operand<boolean>, then: Operand<T> | Tr, otherwise: Operand<U> | Tr): Expr<T | U>;

/** A message by its key, its arguments by name (MessageFormat 2): `tr("inbox.count", { count })`. */
export declare class Tr {
    readonly key: string;
}
export declare function tr(key: string, args?: { [name: string]: Operand }): Tr;
/** Its key worked out, or a row all its arguments: `tr(select(seat.taken, "seat.taken", "seat.free"), seat)`. */
export declare function tr(key: Operand<string>, args?: Expr | { [name: string]: Operand }): Expr<string>;

/** A view: what a builder, `when`, `each` and `slot` make; `mount` shows one. */
export declare class Element {
    protected readonly __element: true;
}
export type View = Element;
/** What an element contains: elements, lists of them; `null`, `undefined` and `false` are left out. */
export type Children = View | null | undefined | false | readonly Children[];

/** A handler of an event: the event's arguments, and in a list the rows it sits in (`event.rows.row.key`). In a view, what is
 *  done, said: `run(…)`, `set(…)`, `emit(…)`, or a list of them, done in order. */
export type Handler<Args = {}> = ((event: Args & { readonly rows: any }) => void) | Does | readonly Does[];

/** How a property changes over time: a style's motion rule by name, or the transition itself. */
export type Animate = { [property: string]: string | { [field: string]: Json } };

/** A row of a model as a view of it reads it: each field an expression (`row.title`, `row.author.name`). */
export type Row = { at(index: Operand<number | string>): Row; field(name: string): Row } & Expr & { readonly [field: string]: Row };

/** What every node takes besides its own properties (spec S-8, the view schema's runtime properties).
 *  A length is in logical pixels or a theme's token (`gap: "m"`, `radius: "small"`, `padding: "xl"`).
 *  The layout and input properties that name a mode take a closed set of words, snake_case as written
 *  here and in view documents: a word outside the set is refused or reported, and does not type-check. */
export interface NodeProps {
    /** An explicit id: give one to anything a person or an agent operates; never display text. */
    id?: string;
    animate?: Animate;
    align?: Operand<"auto" | "start" | "end" | "center" | "stretch" | "baseline" | "flex_start">;
    alignContent?: Operand<"auto" | "start" | "end" | "center" | "stretch" | "baseline" | "flex_start">;
    alignItems?: Operand<"auto" | "start" | "end" | "center" | "stretch" | "baseline" | "flex_start">;
    alignSelf?: Operand<"auto" | "start" | "end" | "center" | "stretch" | "baseline" | "flex_start">;
    answer?: Operand;
    aspectRatio?: Operand<number>;
    autoColumns?: Operand;
    autoRows?: Operand;
    background?: Operand<string>;
    basis?: Operand<number | string>;
    borderColor?: Operand<string>;
    borderWidth?: Operand<number | string>;
    bottom?: Operand<number | string>;
    clip?: Operand<boolean>;
    column?: Operand;
    columnGap?: Operand<number | string>;
    columns?: Operand;
    /** Size containment (spec V-6): sized as if it were empty (`size`), or so along the row axis (`inline_size`). */
    contain?: Operand<"none" | "size" | "inline_size">;
    description?: Operand<string>;
    direction?: Operand<"row" | "column" | "row_reverse" | "column_reverse">;
    disabled?: Operand<boolean>;
    display?: Operand<"flex" | "grid" | "stack" | "none">;
    effect?: Operand;
    focusable?: Operand<boolean>;
    gap?: Operand<number | string>;
    glyphMotion?: Operand;
    gridFlow?: Operand<"row" | "column">;
    grow?: Operand<number>;
    height?: Operand<number | string>;
    justify?: Operand<"start" | "end" | "center" | "space_between" | "space_around" | "space_evenly">;
    justifySelf?: Operand<"auto" | "start" | "end" | "center" | "stretch" | "baseline" | "flex_start">;
    label?: Operand<string>;
    left?: Operand<number | string>;
    /** A heading's level, 1 to 6: its value in the semantic tree when its role is heading. */
    level?: Operand<number>;
    margin?: Operand;
    maxHeight?: Operand<number | string>;
    maxWidth?: Operand<number | string>;
    minHeight?: Operand<number | string>;
    minWidth?: Operand<number | string>;
    /** Its own motion (spec M-8): a recipe for its update slot (`"liquid"`), or a recipe a slot
     *  (`{ enter: "enter.drop", ambient: "breathe" }`); a recipe is a name, `{ use, curve, … }` or candidates. */
    motion?: string | { [slot: string]: Json };
    opacity?: Operand<number>;
    origin?: Operand;
    /** `fold`: what the row has no room for is left out whole, the lowest `priority` of its children first (spec V-8). */
    overflow?: Operand<"visible" | "clip" | "scroll" | "fold">;
    padding?: Operand;
    paddingBottom?: Operand<number | string>;
    paddingLeft?: Operand<number | string>;
    paddingRight?: Operand<number | string>;
    paddingTop?: Operand<number | string>;
    paddingX?: Operand<number | string>;
    paddingY?: Operand<number | string>;
    person?: Operand<boolean>;
    pixelEffect?: Operand;
    pointerEvents?: Operand<"auto" | "none" | "children">;
    position?: Operand<"relative" | "absolute">;
    /** When it leaves a row that folds: the lowest first; 0 never (spec V-8). */
    priority?: Operand<number>;
    radii?: Operand;
    radius?: Operand<number | string>;
    readonly?: Operand<boolean>;
    right?: Operand<number | string>;
    role?: Operand<string>;
    rotation?: Operand<number>;
    row?: Operand;
    rowGap?: Operand<number | string>;
    rows?: Operand;
    scale?: Operand<number>;
    selected?: Operand<boolean>;
    shadow?: Operand;
    shrink?: Operand<number>;
    themeScope?: Operand<string>;
    top?: Operand<number | string>;
    translateX?: Operand<number>;
    translateY?: Operand<number>;
    undoScope?: Operand<boolean>;
    verb?: Operand<string>;
    verbArgs?: Operand;
    visible?: Operand<boolean>;
    /** There only while the row it is in, which folds, has left something out (spec V-8). */
    whenFolded?: Operand<boolean>;
    width?: Operand<number | string>;
    windowArea?: Operand<string>;
    wrap?: Operand<"no_wrap" | "wrap" | "wrap_reverse" | boolean>;
    onActivate?: Handler<{ [field: string]: Json }>;
    onBlur?: Handler<{ [field: string]: Json }>;
    onCloseRequest?: Handler<{ [field: string]: Json }>;
    onFocus?: Handler<{ [field: string]: Json }>;
    onGamepadAxis?: Handler<{ [field: string]: Json }>;
    onGamepadConnect?: Handler<{ [field: string]: Json }>;
    onGamepadDisconnect?: Handler<{ [field: string]: Json }>;
    onGamepadDown?: Handler<{ [field: string]: Json }>;
    onGamepadUp?: Handler<{ [field: string]: Json }>;
    onHold?: Handler<{ [field: string]: Json }>;
    onKeyDown?: Handler<{ [field: string]: Json }>;
    onKeyUp?: Handler<{ [field: string]: Json }>;
    onPointerCancel?: Handler<{ [field: string]: Json }>;
    onPointerDown?: Handler<{ [field: string]: Json }>;
    onPointerEnter?: Handler<{ [field: string]: Json }>;
    onPointerLeave?: Handler<{ [field: string]: Json }>;
    onPointerMove?: Handler<{ [field: string]: Json }>;
    onPointerUp?: Handler<{ [field: string]: Json }>;
    onPreedit?: Handler<{ [field: string]: Json }>;
    onPress?: Handler<{ [field: string]: Json }>;
    onTextInput?: Handler<{ [field: string]: Json }>;
    onWheel?: Handler<{ [field: string]: Json }>;
}

/** A region shown while the condition holds, `otherwise` when it does not. */
export declare function when(cond: Operand<boolean>, then: Children, otherwise?: Children): View;
/** A view of every row of a model, kept by key; `where` filters by the row's own fields. In a view the rows may be a list that
 *  an expression gives (`group.items`). */
export declare function each(model: string | Model | Expr, body: (row: Row) => View, where?: Operand<boolean> | ((row: Row) => Operand<boolean>)): View;
/** A place another view fills: a view document mounted under its name, or `mount(name, …)`. */
export declare function slot(name: string): View;

/** What a slot shows: `mount("main", column({ … }, [ … ]))`. */
export declare function mount(slot: string, view: View): void;
/** How much a verb changes (openas §2.4, registry/effects.json): reading, a change that can be undone, one that cannot, or one outside the application. */
export type Effect = "read" | "reversible" | "irreversible" | "external";
export interface VerbOptions {
    effect?: Effect;
    summary?: string;
    /** Only a person may run it. */
    person?: boolean;
}
/** An operation of the application, by name, for a person's controls and for agents. */
export declare function verb(name: string, options: VerbOptions, run: (args: any) => Json | void): void;
export declare function verb(name: string, run: (args: any) => Json | void): void;
/** Runs a verb as the script; its answer, or an OmuiError. */
export declare function invoke(name: string, args?: { [name: string]: Json }): any;
/** One step of a task: a verb the application registered, or a node's action (`node` its path, `action` one of its actions), with its arguments; `dryRun`: only what it would do. */
export interface TaskStep {
    verb?: string;
    node?: string;
    action?: string;
    args?: { [name: string]: Json };
    dryRun?: boolean;
}
/** A task to begin with: something an agent new to the application can get done here, and the steps that do it, run as written. An OmuiError says why when it is refused: a name not lower-case words joined by hyphens, or taken; no summary or no step; a step neither a verb nor a node's action; a verb not registered or the person's alone; a step that needs an answer and is not a dry run. */
export declare function task(name: string, options: { summary: string; steps: TaskStep[] }): void;

/** A model of the runtime: rows a view shows with `each`, and an expression counts (`call("size", model("inbox"))`). */
export interface Model<T = any> extends Expr<T[]> {
    rows(): T[];
    splice(from: number, remove: number, rows?: T[]): void;
    push(rows: T[]): void;
    clear(): void;
}
export declare function model<T = any>(name: string): Model<T>;

// ── a view as data (0.6) ─────────────────────────────────────────────────
//
// A program shows what another brings — a plugin's place, a card — with no script of that one running: its module is
// evaluated once and gives a view document. It is written with the same builders. What it uses it declares; what an event
// does it says.
//
//     const open = given("open", "");
//     export default view("find", button({ id: "find.close", text: tr("close"), onActivated: [run("find.close"), set(open, "")] }));

/** What an event does, said and not run: by the runtime, where there is no script. A script may give it to a handler, too. */
export interface Does {
    readonly __does: true;
}
/** A verb invoked, its arguments by name. */
export declare function run(verb: string, args?: { [name: string]: Operand }): Does;
export declare function set<T>(signal: Signal<T>, value: Operand<T>): Does;
/** An event of the view's own, for whoever shows it. */
export declare function emit(event: string, args?: { [name: string]: Operand }): Does;
/** What the event brings, in the arguments of what it does: `run("note.rename", { to: event.value })`. */
export declare const event: Row;
/** The document a module's default export is. Its elements are made once; no function of the module's is called again. */
export declare function view(name: string, root: View): { readonly kind: "view"; readonly format: string; readonly value: Json };

/** The runtime's theme: a theme, then overlays — `theme("dark", "compact")`. */
export declare function theme(...layers: string[]): void;
export declare function theme(layers: readonly string[]): void;
export declare function log(...values: unknown[]): void;
/** Puts text on the person's clipboard, where the host has one and allows it now (a browser: in a handler of the person's input, as a press). Nothing is read back. */
export declare function copy(text: string): void;
/** How the link to the person's own agent stands: `state` unavailable (the host cannot), idle, waiting (for a bridge
 *  with `code`), paired (with `agent`, through omui `version` on `platform`), lost, expired or stopped; `error` the
 *  last thing the bridge refused. */
export interface AgentLink {
    readonly state: "unavailable" | "idle" | "waiting" | "paired" | "lost" | "expired" | "stopped";
    readonly code: string;
    readonly agent: string;
    readonly version: string;
    readonly platform: string;
    readonly error: string;
}
/** Starts looking for the person's own agent through a bridge on their machine and answers the pairing code to give it:
 *  the same code while it still looks, "" where the host cannot link one (a browser: in a handler of the person's input). */
export declare function linkAgent(): string;
/** How the link to the person's own agent stands: a signal the runtime keeps; read it, watch it, bind to its fields. */
export declare function agentLink(): Signal<AgentLink>;
/** What a call into the runtime refused, with its code. */
export declare class OmuiError extends Error {}

// ── the full API ─────────────────────────────────────────────────────────

/** An element of any registered type by its name: what the builders call. */
export declare function element(type: string, children: Children): View;
export declare function element(type: string, props?: NodeProps & { [property: string]: unknown }, children?: Children): View;

export declare function unmount(slot: string): void;
/** The view as a view document (JSON), as the runtime reads it. */
export declare function document(view: View): Json;

/** A node found by id or selector: its properties read and written. */
export interface Found {
    readonly handle: number;
    get(property: string): any;
    set(properties: { [property: string]: Json }): void;
}
export declare function find(selector: string | { [field: string]: Json }): Found;
/** An operation on the tree as an agent asks for one (protocol `act`). */
export declare function act(request: { [field: string]: Json }): any;
/** The semantic tree, or a part of it (protocol `snapshot`). */
export declare function snapshot(query?: { [field: string]: Json }): any;

/** The themes and overlays, and the composition in use. */
export declare function themes(): any;

export declare const nil: null;

