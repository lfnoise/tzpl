-- ugenlib/entry.x
-- The types of the ugen library's manifest (ugenlib/manifest.x): an entry
-- per ugen, its ports, and the whole defs registered as they are.

import synthdef.*;

struct UPort {
    name String,
    spec Option<ControlSpec>,   -- none: a plain inlet
    initOnly Bool,              -- with a spec: an init-only control
}

struct UEntry {
    name String,
    ins [UPort],
    outs [String],
    body fn([S]) [S],
}

fn sigPort(name String) UPort = UPort { name, Option<ControlSpec>.none, false };
fn ctlPort(name String, spec ControlSpec) UPort = UPort { name, Option<ControlSpec>.some(spec), false };
fn initPort(name String, spec ControlSpec) UPort = UPort { name, Option<ControlSpec>.some(spec), true };

-- A def registered as it is: a graph function with its own inputs and no
-- chans argument (the fx* effects, the instruments), with its tags.
struct UWhole {
    name String,
    graph GraphFn,
    tags [String],
}
