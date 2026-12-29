-- A remainder taken twice simplifies (synthc/rewrite.x, issue #17):
-- (x - f(x)) - g(x - f(x)) becomes x - g(x), for f and g each one of floor,
-- ceil and round. Each of the nine is compiled with rewrites on, where
-- only g is left, and off, where f and g both are.
import synthdef.*;
import synthc.compile.*;
import common_ugens.*;

fn check(what String, ok Bool) Void { println((ok ? "PASS " : "FAIL ") $ what); }

fn calls(cpp String, op String) Int = (cpp split(op $ "(") length) - 1;

fn rounding(s S, op String) S = match (op) {
    "floor": s floor;
    "ceil": s ceil;
    _: s round;
};

let ops = ["floor", "ceil", "round"];
for (f : ops) {
    for (g : ops) {
        let gf = fn() S {
            let x = phasor(3.0) * 7.3 - 2.0;
            let r = x - x rounding(f);
            r - r rounding(g) |> outlet
        };
        let on = compileToCpp(makeGraph(gf), "rr_on");
        let off = compileToCpp(makeGraph(gf), "rr_off", false);
        var nOn = 0;
        var nOff = 0;
        for (op : ops) { nOn = nOn + calls(on, op); nOff = nOff + calls(off, op); }
        check("(x - %^(x)) - %^(...) is x - %^(x) (rounding calls: %^ rewritten, %^ not)"
                  fmt(f, g, g, nOn, nOff),
              nOn == 1 && calls(on, g) == 1 && nOff == 2);
    }
}
