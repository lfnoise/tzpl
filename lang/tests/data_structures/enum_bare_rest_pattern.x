-- Unqualified enum case patterns take a trailing `...` or `...rest`, as the
-- qualified Name.caseName(...) form does: the rest skips the remaining
-- fields, and a named rest binds them as a tuple.
enum Box { flat (Float, Float), solid (Float, Float, Float), none }

fn describe(b Box) String {
    match (b) {
        flat(w, ...): "flat w=" $ w toString;
        solid(w, d, ...rest): "solid " $ (w * d) toString $ " rest=" $ rest toString;
        none: "none";
    }
}
describe(Box.flat(2.0, 3.0)) println;
describe(Box.solid(4.0, 5.0, 6.0)) println;
describe(Box.none) println;

-- A rest with no fixed patterns, and one fixed pattern before it.
enum P { pair (Int, String), triple (Int, Int, Int) }
fn first(p P) Int {
    match (p) {
        pair(n, ...): n;
        triple(...): -1;
    }
}
first(P.pair(7, "x")) println;
first(P.triple(1, 2, 3)) println;

-- Bare and qualified forms agree, and mix in one match.
fn tail(p P) String {
    match (p) {
        triple(a, ...r): a toString $ " " $ r toString;
        P.pair(n, ...r): n toString $ " " $ r toString;
    }
}
tail(P.triple(1, 2, 3)) println;
tail(P.pair(4, "y")) println;

-- Generic enum with heap fields.
enum T<A> { node (A, A, A), leaf }
fn ends(t T<String>) String {
    match (t) {
        node(x, ...rest): x $ rest.1;
        leaf: "-";
    }
}
ends(T<String>.node("a", "b", "c")) println;
ends(T<String>.leaf) println;
