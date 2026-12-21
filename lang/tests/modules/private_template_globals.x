import private_globals_lib.*;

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

_reg println;
