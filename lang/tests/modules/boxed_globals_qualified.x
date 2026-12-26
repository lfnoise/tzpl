-- A module's Fraction and Complex globals read qualified (m.k) are unboxed
-- like unqualified reads: a qualified read used to load the box's pointer
-- as the value (it printed as a pointer over 1).
import boxed_globals_lib as m;
import boxed_globals_lib.*;

println(m.kFrac);
println(kFrac);
println(m.kCplx);
println(m.kInt);
println(m.useFrac(2.0));
println(m.kFrac == kFrac);
