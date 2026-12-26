-- Globals of the two types a global holds boxed (Fraction, Complex), read
-- qualified, unqualified and from a template.
let kFrac = 1/60;
let kCplx = Complex(0.5, -2.0);
let kInt = 60;
fn useFrac(x) = x * kFrac;
