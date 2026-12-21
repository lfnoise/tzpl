import private_globals_lib.{record, recordShaped, bump, viaLambda, recorded, tauPlus, nestedTau, nestedReg};
import private_globals_lib as g;

-- The caller's own global of the same name stays separate.
var _reg = "the caller's _reg";

-- One private list, shared by every instance and the module's own function.
record(1) println;
record(2.5) println;
recordShaped() println;
recordShaped(0.5) println;
viaLambda(0) println;
recorded() println;

-- A template assigns a private global.
bump(1) println;
bump(1.0) println;

-- A global the library imports, which this file does not.
tauPlus(0) println;

-- The same, through a template the library's template calls.
nestedTau(0) println;
nestedReg(1.5) println;

_reg println;

-- The same, called through the module's name.
g.record(3) println;
g.bump(2) println;
g.recorded() println;
