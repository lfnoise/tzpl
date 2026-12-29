-- A trailing `...` allows fewer patterns than fields, not more, and a
-- single-field case takes one pattern, in both the bare and qualified forms.
enum Shape { circle Float, rect(Float, Float) }
fn f(s Shape) Float {
    match (s) {
        rect(a, b, c, ...): a;
        Shape.rect(a, b, c, ...): a;
        circle(x, ...): x;
    }
}
f(Shape.circle(1.0)) println;
