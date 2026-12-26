-- ugenlib/wrap.x
-- What graphugens' wrappers share: the values a wrapper takes (a G or a
-- number), and how a wrapper adds its library node.
--
-- A library def has a `chans` argument and every input `chans` wide. A
-- wrapper makes its node as wide as the least common multiple of its
-- arguments' widths, synthc's broadcasting rule: a 1-channel frequency into
-- a 2-channel filter makes a 2-channel filter, a 2-channel and a 3-channel
-- signal make 6 channels. The engine repeats each narrower source across
-- the wider input, as synthc repeats an operand.

import audio_engine.*;
import graphdef.*;

-- What a wrapper's argument may be: a G, or a constant.
constraint AsGConst = Float | Int | [Float];
constraint AsG = G | AsGConst;

fn asG(x G) G = x;
fn asG(x Float) G = g(x);
fn asG(x Int) G = g(x);
fn asG(x [Float]) G = g(x);

-- The width a node fed with `args` is made at.
fn broadcastWidth(args [G]) Dim {
    var w = 1 asDim;
    for (a : args) { w = broadcastDim(w, a width); }
    w
}

-- Add a node of library def `def` (u_<name>) fed with `args` in port order,
-- made as
-- wide as they broadcast to (and at least `minWidth`: a noise source's
-- shape); its outputs.
fn libUgenOuts(def String, args [G], minWidth Dim) [G] {
    let w = broadcastDim(broadcastWidth(args), minWidth);
    let n = (w isNumber && w value == 1) ? node(def) : nodeN(def, [w]);
    var i = 0;
    while (i < args length) {
        n input(i, args[i]);
        i = i + 1;
    }
    var outs [G] = [];
    var k = 0;
    while (k < defPortNames(def, true) length) { outs push!(n out(k)); k = k + 1; }
    outs
}

fn libUgenOuts(def String, args [G]) [G] = libUgenOuts(def, args, 1 asDim);

-- The same, at least `count` outputs: a def that is not registered (an
-- error defGraph reports) gives constants, so a wrapper returning a tuple
-- does not fail before then.
fn libUgenOuts(def String, args [G], minWidth Dim, count Int) [G] {
    var outs = libUgenOuts(def, args, minWidth);
    while (outs length < count) { outs push!(g(0.0)); }
    outs
}

-- The same, its first output.
fn libUgen(def String, args [G], minWidth Dim) G {
    let outs = libUgenOuts(def, args, minWidth);
    outs isEmpty ? g(0.0) : outs[0]
}
fn libUgen(def String, args [G]) G = libUgen(def, args, 1 asDim);
