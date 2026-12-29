-- Fraction and Complex globals and dynamic variables are GC roots: they are
-- stored boxed (an Obj*), and their slots were not marked as roots, so a
-- collection freed the box and later allocations reused it.
let f = 7/9;
let c = Complex(1.5, 2.5);
var `df = 3/11;
var `dc = Complex(-1.0, 4.0);

fn churn() Void {
    for (r : (1..4)) {
        var junk = [Fraction]();
        var cs = [Complex]();
        for (i : (1..20000)) {
            junk push!(i / (i + 7));
            cs push!(Complex(i toFloat, 1.0));
            if (junk length > 500) { junk = [Fraction](); cs = [Complex](); }
        }
        gc();
    }
}

churn();
println(f);
println(c);
println(`df);
println(`dc);
