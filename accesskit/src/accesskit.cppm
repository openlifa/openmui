// openmui.accesskit --- a program's semantic tree for the system's screen reader.
//
//     Reading reading;                                     // one conversation, openmui.tree@0.1 (SPEC.md, clause 9)
//     while (auto line = reading.says()) connection.write(*line);
//     if (auto heard = reading.hears(line); !heard) ...    // what a program must not say: the conversation ends
//
//     View view{reading, "app"};                           // one window: the node its picture is of
//     adapter.update_if_active(view.whole());              // AccessKit's adapter for the system
//     adapter.update_if_active(view.changed());
//     view.asks(request_of(asked), Effect::reversible);    // what the screen reader wants done
//
// What comes from a program is not to be trusted: it has bounds, and what is told AccessKit is always one tree.
export module openmui.accesskit;

export import openmui.spec;
export import :update;
export import :reading;
