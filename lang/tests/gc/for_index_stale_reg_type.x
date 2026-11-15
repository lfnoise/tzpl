-- A for loop over an array keeps its length and its index in hidden
-- registers that never get a type of their own. A register handed out again
-- must not still carry the type of an earlier tenant: here the temporaries
-- of the `fmt` arguments (Strings) sit where the loop's index lands, and if
-- that type stuck, every stack map inside the loop would list the Int index
-- as an object and the collector would trace it. The stack maps inside the
-- loop must root xs, label and acc, but not the loop's length or index.

fn tag(n Int) String = "<" $ n toString $ ">";

fn describe(xs [Int], name String) String {
    var parts [String] = [];
    for (x : xs) { parts push!(x toString); }
    var label = "\n" $ tag(1) $ "%^ [%^] %^ %^\n" fmt(tag(xs length), parts join(" "), name, tag(2));
    var acc = "";
    for (x : xs) {
        acc = acc $ tag(x);
    }
    label $ acc
}

disassemble(describe);
describe([1, 2, 3], "n") println;
