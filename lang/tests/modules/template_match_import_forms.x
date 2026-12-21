-- Imported templates match in their own module's scope, whatever the form
-- of import, and a caller's own declaration of the same name does not hide
-- the library's.
import template_match_lib.{pick, pickC, withCurve, counted, whereC, boxOf};
import template_match_lib as t;

-- The caller's own Num3 and Box differ from the library's.
constraint Num3 = String;
struct Box { s String }

pick(1) println;
pickC(1.5) println;
withCurve(1) println;
counted(1, 12) println;
whereC(2) println;
(boxOf(1)).v println;

t.pick(1) println;
t.pickC(1.5) println;
t.withCurve(2.5) println;
t.counted(1, 12) println;
t.whereC(2) println;

Box { s: "the caller's Box" } .s println;
