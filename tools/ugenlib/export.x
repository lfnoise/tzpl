-- tools/ugenlib/export.x: define the whole ugen library. Run by gen_cpp.sh
-- with TZPL_UGENLIB_GEN=1 and TZPL_STATIC_PLUGIN_OUT=<dir>, so each def is
-- written as <dir>/u_<name>_static.cpp instead of being compiled.
import ugenlib.gen.*;

let failed = defineLibrary() await;
if (failed isEmpty) { println("UGENLIB EXPORT OK"); }
else { println("UGENLIB EXPORT FAILED: " $ failed toString); }
