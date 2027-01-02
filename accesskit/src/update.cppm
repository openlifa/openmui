// openmui.accesskit:update --- AccessKit's own structures, for whoever has a window to serve (AccessKit's adapters for UI
// Automation, NSAccessibility and AT-SPI).
export module openmui.accesskit:update;

import std;
import mcpplibs.mwrap.accesskit;
import openmui.spec;

export namespace omui::accesskit {

// A node, which the caller gives to an update. `scale` is the window's physical pixels to a logical one: the root has it.
[[nodiscard]] accesskit_node* made(const Node& node, float scale = 1, bool root = false);
// What the system asks, for `act_of`. The request stays the caller's to free.
[[nodiscard]] Request request_of(const accesskit_action_request& asked);

}  // namespace omui::accesskit
