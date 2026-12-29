
#include "tzpl_plugin_abi.h"
#include "tzpl_matrix_transform.hpp"
#include "tzpl_random.hpp"
#include "tzpl_delay_interp.hpp"
#include "tzpl_dsp/scan.hpp"
#include "tzpl_dsp/state_space.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <array>
#include "tzpl_dsp/vec_types.hpp"

// ---- variant 0: u_pinkfe(1)
namespace tzplv_u_pinkfe_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_pinkfe_v0_funs;

typedef struct u_pinkfe_v0 {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	// instance variables
	RandState1 rgen0;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1> ss0[1];
	u8 ssv0;
	f32* rc1_x;
	f32* rc1_a;
	f32* rc1_b;
	f32* rc1_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1> ss1[1];
	u8 ssv1;
	f32* rc2_x;
	f32* rc2_a;
	f32* rc2_b;
	f32* rc2_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1> ss2[1];
	u8 ssv2;
	f32* bt6;
	f32* bt13;
	f32* bt20;
	f32* bt0;

	// delays
	f32 d0;
	f32 d1;
	f32 d2;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
} u_pinkfe_v0;

u_pinkfe_v0* u_pinkfe_v0_alloc(int32_t maxBlock) {
	u_pinkfe_v0* p = (u_pinkfe_v0*)calloc(1, sizeof(u_pinkfe_v0));
	p->funs = u_pinkfe_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bt6 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt13 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt20 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt0 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc1_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc2_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc2_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc2_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc2_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_pinkfe_v0_free(u_pinkfe_v0* p) {
	tzpl_SErr u_pinkfe_v0_uninit(u_pinkfe_v0* p);
	u_pinkfe_v0_uninit(p);
	free(p->bt6);
	free(p->bt13);
	free(p->bt20);
	free(p->bt0);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p->rc1_x);
	free(p->rc1_a);
	free(p->rc1_b);
	free(p->rc1_w);
	free(p->rc2_x);
	free(p->rc2_a);
	free(p->rc2_b);
	free(p->rc2_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_pinkfe_v0_gather(u_pinkfe_v0* p, i32 from, i32 count) {
}

static inline void u_pinkfe_v0_scatter(u_pinkfe_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_pinkfe_v0_init(u_pinkfe_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	arc4seedrand(p->rgen0);
	return tzpl_errNone;
}

tzpl_SErr u_pinkfe_v0_uninit(u_pinkfe_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_pinkfe_v0_reset(u_pinkfe_v0* p) {
	u_pinkfe_v0_uninit(p);
	u_pinkfe_v0_init(p);
	return tzpl_errNone;
}

void u_pinkfe_v0_process(u_pinkfe_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	{
	f32* __restrict r_v0 = p->bt0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v0 = r_v0[bi];

		// LOOP  0 [] Audio 1
		v0 = birandf(p->rgen0); // 1 FanOut

	}
	}
	{ // recurrence 2: block state space (1 states, 1 in, 1 out, 1 chans)
	if (false) {
	{
	f32* __restrict r_v20 = p->bt20;
	f32* __restrict r_v0 = p->bt0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v20 = r_v20[bi];
		f32& v0 = r_v0[bi];

		// LOOP  3 [0] Audio 1
		v20 = ((0.57f * p->d2) + (v0 * 1.0526913f)); // 6 FanOut
		p->d2 = v20; // 7

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv2;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((((0.57f) * s[0]) + (x[0] * (1.0526913f))));
			y[0] = W((((0.57f) * s[0]) + (x[0] * (1.0526913f))));
			s[0] = n0;
		};
		if (rebuild) p->ss2[0] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
		f32 s[1] = {p->d2};
		f32 const* xin[1] = {p->bt0 + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt20 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss2[0], step, s, xin, xinc, yout, yinc, n);
		p->d2 = s[0];
		p->ssv2 = 1;
	}
	}
	}
	{ // recurrence 1: block state space (1 states, 1 in, 1 out, 1 chans)
	if (false) {
	{
	f32* __restrict r_v13 = p->bt13;
	f32* __restrict r_v0 = p->bt0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v13 = r_v13[bi];
		f32& v0 = r_v0[bi];

		// LOOP  2 [0] Audio 1
		v13 = ((0.963f * p->d1) + (v0 * 0.2965164f)); // 4 FanOut
		p->d1 = v13; // 5

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv1;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((((0.963f) * s[0]) + (x[0] * (0.2965164f))));
			y[0] = W((((0.963f) * s[0]) + (x[0] * (0.2965164f))));
			s[0] = n0;
		};
		if (rebuild) p->ss1[0] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
		f32 s[1] = {p->d1};
		f32 const* xin[1] = {p->bt0 + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt13 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss1[0], step, s, xin, xinc, yout, yinc, n);
		p->d1 = s[0];
		p->ssv1 = 1;
	}
	}
	}
	{ // recurrence 0: block state space (1 states, 1 in, 1 out, 1 chans)
	if (false) {
	{
	f32* __restrict r_v6 = p->bt6;
	f32* __restrict r_v0 = p->bt0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v6 = r_v6[bi];
		f32& v0 = r_v0[bi];

		// LOOP  1 [0] Audio 1
		v6 = ((0.99765f * p->d0) + (v0 * 0.099046f)); // 2 FanOut
		p->d0 = v6; // 3

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv0;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((((0.99765f) * s[0]) + (x[0] * (0.099046f))));
			y[0] = W((((0.99765f) * s[0]) + (x[0] * (0.099046f))));
			s[0] = n0;
		};
		if (rebuild) p->ss0[0] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
		f32 s[1] = {p->d0};
		f32 const* xin[1] = {p->bt0 + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt6 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss0[0], step, s, xin, xinc, yout, yinc, n);
		p->d0 = s[0];
		p->ssv0 = 1;
	}
	}
	}
	{
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_v6 = p->bt6;
	f32* __restrict r_v13 = p->bt13;
	f32* __restrict r_v20 = p->bt20;
	f32* __restrict r_v0 = p->bt0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;
		f32& v6 = r_v6[bi];
		f32& v13 = r_v13[bi];
		f32& v20 = r_v20[bi];
		f32& v0 = r_v0[bi];

		// LOOP  4 [0 1 2 3] Audio 1
		out0[0] = (0.25f * (((v6 + v13) + v20) + (v0 * 0.1848f))); // 8 Sink outlet

	}
	}
	u_pinkfe_v0_scatter(p, off, n);
}

tzpl_SynthFuns u_pinkfe_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_pinkfe_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkfe_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkfe_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkfe_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkfe_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_pinkfe_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_pinkfe_v0";
	def.funs = u_pinkfe_v0_funs;
	def.num_ins = 0;
	def.num_outs = 1;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_pinkfe_0

// ---- variant 1: u_pinkfe(2)
namespace tzplv_u_pinkfe_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_pinkfe_v1_funs;

typedef struct u_pinkfe_v1 {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	// instance variables
	RandState1 rgen0;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1> ss0[2];
	u8 ssv0;
	f32* rc1_x;
	f32* rc1_a;
	f32* rc1_b;
	f32* rc1_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1> ss1[2];
	u8 ssv1;
	f32* rc2_x;
	f32* rc2_a;
	f32* rc2_b;
	f32* rc2_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1> ss2[2];
	u8 ssv2;
	f32* bt6;
	f32* bt13;
	f32* bt20;
	f32* bt0;

	// delays
	f32 d0[2];
	f32 d1[2];
	f32 d2[2];

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
} u_pinkfe_v1;

u_pinkfe_v1* u_pinkfe_v1_alloc(int32_t maxBlock) {
	u_pinkfe_v1* p = (u_pinkfe_v1*)calloc(1, sizeof(u_pinkfe_v1));
	p->funs = u_pinkfe_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bt6 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt13 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt20 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt0 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc1_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc2_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc2_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc2_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc2_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_pinkfe_v1_free(u_pinkfe_v1* p) {
	tzpl_SErr u_pinkfe_v1_uninit(u_pinkfe_v1* p);
	u_pinkfe_v1_uninit(p);
	free(p->bt6);
	free(p->bt13);
	free(p->bt20);
	free(p->bt0);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p->rc1_x);
	free(p->rc1_a);
	free(p->rc1_b);
	free(p->rc1_w);
	free(p->rc2_x);
	free(p->rc2_a);
	free(p->rc2_b);
	free(p->rc2_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_pinkfe_v1_gather(u_pinkfe_v1* p, i32 from, i32 count) {
}

static inline void u_pinkfe_v1_scatter(u_pinkfe_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_pinkfe_v1_init(u_pinkfe_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	arc4seedrand(p->rgen0);
	return tzpl_errNone;
}

tzpl_SErr u_pinkfe_v1_uninit(u_pinkfe_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_pinkfe_v1_reset(u_pinkfe_v1* p) {
	u_pinkfe_v1_uninit(p);
	u_pinkfe_v1_init(p);
	return tzpl_errNone;
}

void u_pinkfe_v1_process(u_pinkfe_v1* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	{
	f32* __restrict r_v0 = p->bt0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v0 = r_v0 + (bi);

		// LOOP  0 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v0[(i) * mb] = birandf(p->rgen0); // 1 FanOut
		}

	}
	}
	{ // recurrence 2: block state space (1 states, 1 in, 1 out, 2 chans)
	if (false) {
	{
	f32* __restrict r_v20 = p->bt20;
	f32* __restrict r_v0 = p->bt0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v20 = r_v20 + (bi);
		f32* v0 = r_v0 + (bi);

		// LOOP  3 [0] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v20[(i) * mb] = ((0.57f * p->d2[i]) + (v0[(i) * mb] * 1.0526913f)); // 6 FanOut
			p->d2[i] = v20[(i) * mb]; // 7
		}

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv2;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((((0.57f) * s[0]) + (x[0] * (1.0526913f))));
			y[0] = W((((0.57f) * s[0]) + (x[0] * (1.0526913f))));
			s[0] = n0;
			};
			if (rebuild) p->ss2[c] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
			f32 s[1] = {p->d2[c]};
			f32 const* xin[1] = {p->bt0 + c * mb + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt20 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss2[c], step, s, xin, xinc, yout, yinc, n);
			p->d2[c] = s[0];
		}
		p->ssv2 = 1;
	}
	}
	}
	{ // recurrence 1: block state space (1 states, 1 in, 1 out, 2 chans)
	if (false) {
	{
	f32* __restrict r_v13 = p->bt13;
	f32* __restrict r_v0 = p->bt0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v13 = r_v13 + (bi);
		f32* v0 = r_v0 + (bi);

		// LOOP  2 [0] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v13[(i) * mb] = ((0.963f * p->d1[i]) + (v0[(i) * mb] * 0.2965164f)); // 4 FanOut
			p->d1[i] = v13[(i) * mb]; // 5
		}

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv1;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((((0.963f) * s[0]) + (x[0] * (0.2965164f))));
			y[0] = W((((0.963f) * s[0]) + (x[0] * (0.2965164f))));
			s[0] = n0;
			};
			if (rebuild) p->ss1[c] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
			f32 s[1] = {p->d1[c]};
			f32 const* xin[1] = {p->bt0 + c * mb + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt13 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss1[c], step, s, xin, xinc, yout, yinc, n);
			p->d1[c] = s[0];
		}
		p->ssv1 = 1;
	}
	}
	}
	{ // recurrence 0: block state space (1 states, 1 in, 1 out, 2 chans)
	if (false) {
	{
	f32* __restrict r_v6 = p->bt6;
	f32* __restrict r_v0 = p->bt0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v6 = r_v6 + (bi);
		f32* v0 = r_v0 + (bi);

		// LOOP  1 [0] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v6[(i) * mb] = ((0.99765f * p->d0[i]) + (v0[(i) * mb] * 0.099046f)); // 2 FanOut
			p->d0[i] = v6[(i) * mb]; // 3
		}

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv0;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((((0.99765f) * s[0]) + (x[0] * (0.099046f))));
			y[0] = W((((0.99765f) * s[0]) + (x[0] * (0.099046f))));
			s[0] = n0;
			};
			if (rebuild) p->ss0[c] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
			f32 s[1] = {p->d0[c]};
			f32 const* xin[1] = {p->bt0 + c * mb + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt6 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss0[c], step, s, xin, xinc, yout, yinc, n);
			p->d0[c] = s[0];
		}
		p->ssv0 = 1;
	}
	}
	}
	{
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v6 = p->bt6;
	f32* __restrict r_v13 = p->bt13;
	f32* __restrict r_v20 = p->bt20;
	f32* __restrict r_v0 = p->bt0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v6 = r_v6 + (bi);
		f32* v13 = r_v13 + (bi);
		f32* v20 = r_v20 + (bi);
		f32* v0 = r_v0 + (bi);

		// LOOP  4 [0 1 2 3] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (0.25f * (((v6[(i) * mb] + v13[(i) * mb]) + v20[(i) * mb]) + (v0[(i) * mb] * 0.1848f))); // 8 Sink outlet
		}

	}
	}
	u_pinkfe_v1_scatter(p, off, n);
}

tzpl_SynthFuns u_pinkfe_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_pinkfe_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkfe_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkfe_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkfe_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkfe_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_pinkfe_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_pinkfe_v1";
	def.funs = u_pinkfe_v1_funs;
	def.num_ins = 0;
	def.num_outs = 1;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_pinkfe_1

// ---- the general body: any other arguments
namespace tzplv_u_pinkfe_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_pinkfe_g_funs;

typedef struct u_pinkfe_g {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bout0;

	// instance variables
	RandState1 rgen0;

	// delays
	f32* d0;
	f32* d1;
	f32* d2;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_pinkfe_g;

static void u_pinkfe_g_release(u_pinkfe_g* p) {
	free(p->bout0);
	free(p->d0);
	free(p->d1);
	free(p->d2);
	free(p);
}

u_pinkfe_g* u_pinkfe_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_pinkfe_g* p = (u_pinkfe_g*)calloc(1, sizeof(u_pinkfe_g));
	if (!p) return nullptr;
	p->funs = u_pinkfe_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->d2 = (decltype(p->d2))voice_calloc((size_t)(p->nd0p), sizeof(*p->d2))) != nullptr;
	if (!ok) { u_pinkfe_g_release(p); return nullptr; }
	return p;
}

u_pinkfe_g* u_pinkfe_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_pinkfe_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_pinkfe_g_free(u_pinkfe_g* p) {
	tzpl_SErr u_pinkfe_g_uninit(u_pinkfe_g* p);
	u_pinkfe_g_uninit(p);
	u_pinkfe_g_release(p);
	return tzpl_errNone;
}

static inline void u_pinkfe_g_gather(u_pinkfe_g* p, i32 from, i32 count) {
}

static inline void u_pinkfe_g_scatter(u_pinkfe_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_pinkfe_g_init(u_pinkfe_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	arc4seedrand(p->rgen0);
	return tzpl_errNone;
}

tzpl_SErr u_pinkfe_g_uninit(u_pinkfe_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_pinkfe_g_reset(u_pinkfe_g* p) {
	u_pinkfe_g_uninit(p);
	u_pinkfe_g_init(p);
	return tzpl_errNone;
}

void u_pinkfe_g_process(u_pinkfe_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	{
	f32* __restrict r_out0 = p->bout0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * p->nd0p;

		// LOOP  0 [] Audio chans
		for (usize i = 0; i < (usize)p->nd0; ++i) {
			f32 v0 = birandf(p->rgen0); // 1 FanOut
			f32 v6 = ((0.99765f * p->d0[i]) + (v0 * 0.099046f)); // 2 FanOut
			p->d0[i] = v6; // 3
			f32 v13 = ((0.963f * p->d1[i]) + (v0 * 0.2965164f)); // 4 FanOut
			p->d1[i] = v13; // 5
			f32 v20 = ((0.57f * p->d2[i]) + (v0 * 1.0526913f)); // 6 FanOut
			p->d2[i] = v20; // 7
			out0[i] = (0.25f * (((v6 + v13) + v20) + (v0 * 0.1848f))); // 8 Sink outlet
		}

	}
	}
	u_pinkfe_g_scatter(p, off, n);
}

tzpl_SynthFuns u_pinkfe_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_pinkfe_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkfe_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkfe_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkfe_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkfe_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_pinkfe_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_pinkfe_g";
	def.funs = u_pinkfe_g_funs;
	def.num_ins = 0;
	def.num_outs = 1;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_pinkfe_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	(void)ins; (void)outs;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	outs[0].dims[0] = (uint32_t)(1);
	outs[0].dims[1] = (uint32_t)(1);
	outs[0].dims[2] = (uint32_t)(1);
	outs[0].dims[3] = (uint32_t)(a[0]);
	outs[0].rank = 1;
	return tzpl_errNone;
}

tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = { {"chans", 1} };
	tzpl_ArgDefList list = {1, args, u_pinkfe_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_pinkfe_g_allocArgs};
	return list;
}



} // namespace tzplv_u_pinkfe_g

namespace {
struct u_pinkfe_Variants {
	tzpl_SynthDef defs[2];
	u_pinkfe_Variants() {
		defs[0] = tzplv_u_pinkfe_0::load();
		defs[1] = tzplv_u_pinkfe_1::load();
	}
};
u_pinkfe_Variants const& u_pinkfe_variants() { static u_pinkfe_Variants v; return v; }
const int64_t u_pinkfe_variantArgs[2][1] = {
	{1},
	{2},
};
int u_pinkfe_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_pinkfe_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_pinkfe_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_pinkfe_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_pinkfe_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_pinkfe_findVariant(a);
	if (k < 0) return tzplv_u_pinkfe_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_pinkfe_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_pinkfe_variants().defs[0];
	def.name = "u_pinkfe";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_pinkfe_shapes, u_pinkfe_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_pinkfe = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
