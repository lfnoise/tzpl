-- A template's body reads and writes this module's private globals, and a
-- global this module imports, when an importer instantiates it.
import constants.*;

constraint Num2 = Int | Float;

var _reg = [Int]();
var _n = 0;

fn record<T: Num2>(x T) Int { _reg push!(1); _reg length }
fn recordShaped(x Num2 = 2) Int { _reg push!(1); _reg length }
fn bump<T: Num2>(x T) Int { _n = _n + 1; _n }
fn viaLambda<T: Num2>(x T) Int { let f = fn() Int { _reg length }; f() }
fn recorded() Int = _reg length;
fn tauPlus<T: Num2>(x T) Float = TAU + 1.0;

-- Through a template of this module: its instance is made while the outer
-- body is checked, and reads the globals in this module's scope too.
fn _tauTimes<T: Num2>(x T) Float = TAU * 2.0;
fn _regLen<T: Num2>(x T) Int = _reg length;
fn nestedTau<T: Num2>(x T) Float = _tauTimes(x) + 1.0;
fn nestedReg<T: Num2>(x T) Int = _regLen(x);
