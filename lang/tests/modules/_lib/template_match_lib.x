-- Templates whose parameters name this module's constraint, enum, struct
-- and alias: an importer matches them without importing those names.
constraint Num3 = Int | Float;
enum Curve { lin, exp }
struct Box { v Int }
type Count = Int;

fn pick<T: Num3>(x T) Int = 7;
fn pickC(x Num3) Int = 8;
fn withCurve<T: Num3>(x T, c Curve = Curve.exp) Int = c == Curve.exp ? 9 : 10;
fn counted<T: Num3>(x T, n Count) Int = n;
fn whereC<T>(x T) Int where T: Num3 = 11;
fn boxOf<T: Num3>(x T) Box = Box { v: 13 };
