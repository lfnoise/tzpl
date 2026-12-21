-- The library synths (instruments.x voicers, effects.x fx*) and the extra
-- graphs of the retired synthc_prod_diff.x: the analysis-dump corpus for
-- production graphs.

import synthdef.*;
import synthc.compile.*;
import common_ugens.*;
import filters.*;
import effects.*;
import instruments.*;

fn arith() S { (inlet(FLOAT32, 4) * 0.5 + 0.5) sin * [0.1, 0.2, 0.3, 0.4] |> outlet }
-- An affine source into a biquad: the source's map folds into the filter's
-- coefficients, which puts offsets in its step. The block state space finds
-- its matrices by stepping unit states and inputs, so it is linear only and
-- must not take this cycle (forms equivalence, with the controls held).
fn affineBiquad() S {
	110.0 lfsaw * 0.3 |> rlpf(control("freq", espec(10.0, 20000.0, 800.0)), control("rq", lspec(0.0, 2.0, 0.3))) |> outlet
}
fn echoTest() S {
	let x = inlet(FLOAT32, 4); let d = delayVar(); d init(2, 0.0);
	let r = d read(2); d write(x + r * 0.5); (x + r) |> outlet
}

dumpCorpus([
	("lib_wtLead", wtLead()),
	("lib_ksPluck", ksPluck()),
	("lib_ksPluck12", ksPluck(12)),
	("lib_resonBank", resonBank()),
	("lib_smpPerc", smpPerc()),
	("lib_smpLoopTail", smpLoopTail()),
	("lib_smpLoopEnv", smpLoopEnv()),
	("arith", arith),
	("echo", echoTest),
	("affineBiquad", affineBiquad),
	("fxTremolo", fxTremolo),
	("fxVibrato", fxVibrato),
	("fxFlanger", fxFlanger),
	("fxChorus", fxChorus),
	("fxPhaser", fxPhaser),
	("fxWah", fxWah),
	("fxAutoWah", fxAutoWah),
	("fxRotary", fxRotary),
	("fxEcho", fxEcho),
	("fxPingPong", fxPingPong),
	("fxMultiTap", fxMultiTap),
	("fxMatrixDelay", fxMatrixDelay),
	("fxDiffuser", fxDiffuser),
	("fxReverb", fxReverb),
	("fxSympathetic", fxSympathetic),
	("fxCompressor", fxCompressor),
	("fxLimiter", fxLimiter),
	("fxExpander", fxExpander),
	("fxNoiseGate", fxNoiseGate),
	("fxBooster", fxBooster),
	("fxSwell", fxSwell),
	("fxDistortion", fxDistortion),
	("fxLoFi", fxLoFi),
	("fxFilter", fxFilter),
	("fxPitchShift", fxPitchShift),
	("fxGranulator", fxGranulator),
	("fxFormant", fxFormant),
]);
