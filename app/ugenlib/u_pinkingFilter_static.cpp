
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

// ---- variant 0: u_pinkingFilter(1)
namespace tzplv_u_pinkingFilter_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_pinkingFilter_v0_funs;

typedef struct u_pinkingFilter_v0 {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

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
	f32* rc3_x;
	f32* rc3_a;
	f32* rc3_b;
	f32* rc3_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1> ss3[1];
	u8 ssv3;
	f32* rc4_x;
	f32* rc4_a;
	f32* rc4_b;
	f32* rc4_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1> ss4[1];
	u8 ssv4;
	f32* rc5_x;
	f32* rc5_a;
	f32* rc5_b;
	f32* rc5_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1> ss5[1];
	u8 ssv5;
	f32* bt6;
	f32* bt13;
	f32* bt20;
	f32* bt27;
	f32* bt34;
	f32* bt41;

	// delays
	f32 d0;
	f32 d1;
	f32 d2;
	f32 d3;
	f32 d4;
	f32 d5;
	f32 d6;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	u64 d4_mask;
	u64 d5_mask;
	u64 d6_mask;
} u_pinkingFilter_v0;

u_pinkingFilter_v0* u_pinkingFilter_v0_alloc(int32_t maxBlock) {
	u_pinkingFilter_v0* p = (u_pinkingFilter_v0*)calloc(1, sizeof(u_pinkingFilter_v0));
	p->funs = u_pinkingFilter_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bt6 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt13 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt20 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt27 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt34 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt41 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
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
	p->rc3_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc3_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc3_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc3_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc4_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc4_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc4_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc4_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc5_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc5_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc5_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc5_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_pinkingFilter_v0_free(u_pinkingFilter_v0* p) {
	tzpl_SErr u_pinkingFilter_v0_uninit(u_pinkingFilter_v0* p);
	u_pinkingFilter_v0_uninit(p);
	free(p->bt6);
	free(p->bt13);
	free(p->bt20);
	free(p->bt27);
	free(p->bt34);
	free(p->bt41);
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
	free(p->rc3_x);
	free(p->rc3_a);
	free(p->rc3_b);
	free(p->rc3_w);
	free(p->rc4_x);
	free(p->rc4_a);
	free(p->rc4_b);
	free(p->rc4_w);
	free(p->rc5_x);
	free(p->rc5_a);
	free(p->rc5_b);
	free(p->rc5_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_pinkingFilter_v0_gather(u_pinkingFilter_v0* p, i32 from, i32 count) {
}

static inline void u_pinkingFilter_v0_scatter(u_pinkingFilter_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_pinkingFilter_v0_init(u_pinkingFilter_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	return tzpl_errNone;
}

tzpl_SErr u_pinkingFilter_v0_uninit(u_pinkingFilter_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_pinkingFilter_v0_reset(u_pinkingFilter_v0* p) {
	u_pinkingFilter_v0_uninit(p);
	u_pinkingFilter_v0_init(p);
	return tzpl_errNone;
}

void u_pinkingFilter_v0_process(u_pinkingFilter_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	{ // recurrence 0: block state space (1 states, 1 in, 1 out, 1 chans)
	if (false) {
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_v6 = p->bt6;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& v6 = r_v6[bi];

		// LOOP  0 [] Audio 1
		v6 = ((0.99886f * p->d0) + (in0[0] * 0.0555179f)); // 2 FanOut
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
			W n0 = W((((0.99886f) * s[0]) + (x[0] * (0.0555179f))));
			y[0] = W((((0.99886f) * s[0]) + (x[0] * (0.0555179f))));
			s[0] = n0;
		};
		if (rebuild) p->ss0[0] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
		f32 s[1] = {p->d0};
		f32 const* xin[1] = {(f32*)p->ins[0].chans[0] + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt6 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss0[0], step, s, xin, xinc, yout, yinc, n);
		p->d0 = s[0];
		p->ssv0 = 1;
	}
	}
	}
	{ // recurrence 5: block state space (1 states, 1 in, 1 out, 1 chans)
	if (false) {
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_v41 = p->bt41;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& v41 = r_v41[bi];

		// LOOP  5 [0] Audio 1
		v41 = ((-0.7616f * p->d5) - (in0[0] * 0.016898f)); // 12 FanOut
		p->d5 = v41; // 13

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv5;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((((-0.7616f) * s[0]) - (x[0] * (0.016898f))));
			y[0] = W((((-0.7616f) * s[0]) - (x[0] * (0.016898f))));
			s[0] = n0;
		};
		if (rebuild) p->ss5[0] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
		f32 s[1] = {p->d5};
		f32 const* xin[1] = {(f32*)p->ins[0].chans[0] + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt41 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss5[0], step, s, xin, xinc, yout, yinc, n);
		p->d5 = s[0];
		p->ssv5 = 1;
	}
	}
	}
	{ // recurrence 4: block state space (1 states, 1 in, 1 out, 1 chans)
	if (false) {
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_v34 = p->bt34;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& v34 = r_v34[bi];

		// LOOP  4 [0] Audio 1
		v34 = ((0.55f * p->d4) + (in0[0] * 0.5329522f)); // 10 FanOut
		p->d4 = v34; // 11

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv4;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((((0.55f) * s[0]) + (x[0] * (0.5329522f))));
			y[0] = W((((0.55f) * s[0]) + (x[0] * (0.5329522f))));
			s[0] = n0;
		};
		if (rebuild) p->ss4[0] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
		f32 s[1] = {p->d4};
		f32 const* xin[1] = {(f32*)p->ins[0].chans[0] + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt34 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss4[0], step, s, xin, xinc, yout, yinc, n);
		p->d4 = s[0];
		p->ssv4 = 1;
	}
	}
	}
	{ // recurrence 3: block state space (1 states, 1 in, 1 out, 1 chans)
	if (false) {
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_v27 = p->bt27;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& v27 = r_v27[bi];

		// LOOP  3 [0] Audio 1
		v27 = ((0.8665f * p->d3) + (in0[0] * 0.3104856f)); // 8 FanOut
		p->d3 = v27; // 9

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv3;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((((0.8665f) * s[0]) + (x[0] * (0.3104856f))));
			y[0] = W((((0.8665f) * s[0]) + (x[0] * (0.3104856f))));
			s[0] = n0;
		};
		if (rebuild) p->ss3[0] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
		f32 s[1] = {p->d3};
		f32 const* xin[1] = {(f32*)p->ins[0].chans[0] + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt27 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss3[0], step, s, xin, xinc, yout, yinc, n);
		p->d3 = s[0];
		p->ssv3 = 1;
	}
	}
	}
	{ // recurrence 2: block state space (1 states, 1 in, 1 out, 1 chans)
	if (false) {
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_v20 = p->bt20;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& v20 = r_v20[bi];

		// LOOP  2 [0] Audio 1
		v20 = ((0.969f * p->d2) + (in0[0] * 0.153852f)); // 6 FanOut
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
			W n0 = W((((0.969f) * s[0]) + (x[0] * (0.153852f))));
			y[0] = W((((0.969f) * s[0]) + (x[0] * (0.153852f))));
			s[0] = n0;
		};
		if (rebuild) p->ss2[0] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
		f32 s[1] = {p->d2};
		f32 const* xin[1] = {(f32*)p->ins[0].chans[0] + off * 1};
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
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_v13 = p->bt13;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& v13 = r_v13[bi];

		// LOOP  1 [0] Audio 1
		v13 = ((0.99332f * p->d1) + (in0[0] * 0.0750759f)); // 4 FanOut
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
			W n0 = W((((0.99332f) * s[0]) + (x[0] * (0.0750759f))));
			y[0] = W((((0.99332f) * s[0]) + (x[0] * (0.0750759f))));
			s[0] = n0;
		};
		if (rebuild) p->ss1[0] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
		f32 s[1] = {p->d1};
		f32 const* xin[1] = {(f32*)p->ins[0].chans[0] + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt13 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss1[0], step, s, xin, xinc, yout, yinc, n);
		p->d1 = s[0];
		p->ssv1 = 1;
	}
	}
	}
	{
	f32 l_d6 = p->d6;
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_v6 = p->bt6;
	f32* __restrict r_v13 = p->bt13;
	f32* __restrict r_v20 = p->bt20;
	f32* __restrict r_v27 = p->bt27;
	f32* __restrict r_v34 = p->bt34;
	f32* __restrict r_v41 = p->bt41;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32& v6 = r_v6[bi];
		f32& v13 = r_v13[bi];
		f32& v20 = r_v20[bi];
		f32& v27 = r_v27[bi];
		f32& v34 = r_v34[bi];
		f32& v41 = r_v41[bi];

		// LOOP  6 [0 1 2 3 4 5] Audio 1
		out0[0] = (((((((v6 + v13) + v20) + v27) + v34) + v41) + l_d6) + (in0[0] * 0.5362f)); // 15 Sink outlet
		l_d6 = (in0[0] * 0.115926f); // 14

	}
	p->d6 = l_d6;
	}
	u_pinkingFilter_v0_scatter(p, off, n);
}

tzpl_SynthFuns u_pinkingFilter_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_pinkingFilter_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkingFilter_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkingFilter_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkingFilter_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkingFilter_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_pinkingFilter_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_pinkingFilter_v0";
	def.funs = u_pinkingFilter_v0_funs;
	def.num_ins = 1;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_pinkingFilter_0

// ---- variant 1: u_pinkingFilter(2)
namespace tzplv_u_pinkingFilter_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_pinkingFilter_v1_funs;

typedef struct u_pinkingFilter_v1 {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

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
	f32* rc3_x;
	f32* rc3_a;
	f32* rc3_b;
	f32* rc3_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1> ss3[2];
	u8 ssv3;
	f32* rc4_x;
	f32* rc4_a;
	f32* rc4_b;
	f32* rc4_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1> ss4[2];
	u8 ssv4;
	f32* rc5_x;
	f32* rc5_a;
	f32* rc5_b;
	f32* rc5_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1> ss5[2];
	u8 ssv5;
	f32* bt6;
	f32* bt13;
	f32* bt20;
	f32* bt27;
	f32* bt34;
	f32* bt41;

	// delays
	f32 d0[2];
	f32 d1[2];
	f32 d2[2];
	f32 d3[2];
	f32 d4[2];
	f32 d5[2];
	f32 d6[2];

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	u64 d4_mask;
	u64 d5_mask;
	u64 d6_mask;
} u_pinkingFilter_v1;

u_pinkingFilter_v1* u_pinkingFilter_v1_alloc(int32_t maxBlock) {
	u_pinkingFilter_v1* p = (u_pinkingFilter_v1*)calloc(1, sizeof(u_pinkingFilter_v1));
	p->funs = u_pinkingFilter_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bt6 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt13 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt20 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt27 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt34 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt41 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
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
	p->rc3_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc3_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc3_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc3_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc4_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc4_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc4_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc4_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc5_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc5_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc5_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc5_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_pinkingFilter_v1_free(u_pinkingFilter_v1* p) {
	tzpl_SErr u_pinkingFilter_v1_uninit(u_pinkingFilter_v1* p);
	u_pinkingFilter_v1_uninit(p);
	free(p->bt6);
	free(p->bt13);
	free(p->bt20);
	free(p->bt27);
	free(p->bt34);
	free(p->bt41);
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
	free(p->rc3_x);
	free(p->rc3_a);
	free(p->rc3_b);
	free(p->rc3_w);
	free(p->rc4_x);
	free(p->rc4_a);
	free(p->rc4_b);
	free(p->rc4_w);
	free(p->rc5_x);
	free(p->rc5_a);
	free(p->rc5_b);
	free(p->rc5_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_pinkingFilter_v1_gather(u_pinkingFilter_v1* p, i32 from, i32 count) {
}

static inline void u_pinkingFilter_v1_scatter(u_pinkingFilter_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_pinkingFilter_v1_init(u_pinkingFilter_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	return tzpl_errNone;
}

tzpl_SErr u_pinkingFilter_v1_uninit(u_pinkingFilter_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_pinkingFilter_v1_reset(u_pinkingFilter_v1* p) {
	u_pinkingFilter_v1_uninit(p);
	u_pinkingFilter_v1_init(p);
	return tzpl_errNone;
}

void u_pinkingFilter_v1_process(u_pinkingFilter_v1* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	{ // recurrence 0: block state space (1 states, 1 in, 1 out, 2 chans)
	if (false) {
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_v6 = p->bt6;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v6 = r_v6 + (bi);

		// LOOP  0 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v6[(i) * mb] = ((0.99886f * p->d0[i]) + (r_in0[i][bi] * 0.0555179f)); // 2 FanOut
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
			W n0 = W((((0.99886f) * s[0]) + (x[0] * (0.0555179f))));
			y[0] = W((((0.99886f) * s[0]) + (x[0] * (0.0555179f))));
			s[0] = n0;
			};
			if (rebuild) p->ss0[c] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
			f32 s[1] = {p->d0[c]};
			f32 const* xin[1] = {(f32*)p->ins[0].chans[c] + off};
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
	{ // recurrence 5: block state space (1 states, 1 in, 1 out, 2 chans)
	if (false) {
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_v41 = p->bt41;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v41 = r_v41 + (bi);

		// LOOP  5 [0] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v41[(i) * mb] = ((-0.7616f * p->d5[i]) - (r_in0[i][bi] * 0.016898f)); // 12 FanOut
			p->d5[i] = v41[(i) * mb]; // 13
		}

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv5;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((((-0.7616f) * s[0]) - (x[0] * (0.016898f))));
			y[0] = W((((-0.7616f) * s[0]) - (x[0] * (0.016898f))));
			s[0] = n0;
			};
			if (rebuild) p->ss5[c] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
			f32 s[1] = {p->d5[c]};
			f32 const* xin[1] = {(f32*)p->ins[0].chans[c] + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt41 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss5[c], step, s, xin, xinc, yout, yinc, n);
			p->d5[c] = s[0];
		}
		p->ssv5 = 1;
	}
	}
	}
	{ // recurrence 4: block state space (1 states, 1 in, 1 out, 2 chans)
	if (false) {
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_v34 = p->bt34;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v34 = r_v34 + (bi);

		// LOOP  4 [0] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v34[(i) * mb] = ((0.55f * p->d4[i]) + (r_in0[i][bi] * 0.5329522f)); // 10 FanOut
			p->d4[i] = v34[(i) * mb]; // 11
		}

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv4;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((((0.55f) * s[0]) + (x[0] * (0.5329522f))));
			y[0] = W((((0.55f) * s[0]) + (x[0] * (0.5329522f))));
			s[0] = n0;
			};
			if (rebuild) p->ss4[c] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
			f32 s[1] = {p->d4[c]};
			f32 const* xin[1] = {(f32*)p->ins[0].chans[c] + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt34 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss4[c], step, s, xin, xinc, yout, yinc, n);
			p->d4[c] = s[0];
		}
		p->ssv4 = 1;
	}
	}
	}
	{ // recurrence 3: block state space (1 states, 1 in, 1 out, 2 chans)
	if (false) {
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_v27 = p->bt27;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v27 = r_v27 + (bi);

		// LOOP  3 [0] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v27[(i) * mb] = ((0.8665f * p->d3[i]) + (r_in0[i][bi] * 0.3104856f)); // 8 FanOut
			p->d3[i] = v27[(i) * mb]; // 9
		}

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv3;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((((0.8665f) * s[0]) + (x[0] * (0.3104856f))));
			y[0] = W((((0.8665f) * s[0]) + (x[0] * (0.3104856f))));
			s[0] = n0;
			};
			if (rebuild) p->ss3[c] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
			f32 s[1] = {p->d3[c]};
			f32 const* xin[1] = {(f32*)p->ins[0].chans[c] + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt27 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss3[c], step, s, xin, xinc, yout, yinc, n);
			p->d3[c] = s[0];
		}
		p->ssv3 = 1;
	}
	}
	}
	{ // recurrence 2: block state space (1 states, 1 in, 1 out, 2 chans)
	if (false) {
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_v20 = p->bt20;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v20 = r_v20 + (bi);

		// LOOP  2 [0] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v20[(i) * mb] = ((0.969f * p->d2[i]) + (r_in0[i][bi] * 0.153852f)); // 6 FanOut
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
			W n0 = W((((0.969f) * s[0]) + (x[0] * (0.153852f))));
			y[0] = W((((0.969f) * s[0]) + (x[0] * (0.153852f))));
			s[0] = n0;
			};
			if (rebuild) p->ss2[c] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
			f32 s[1] = {p->d2[c]};
			f32 const* xin[1] = {(f32*)p->ins[0].chans[c] + off};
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
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_v13 = p->bt13;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v13 = r_v13 + (bi);

		// LOOP  1 [0] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v13[(i) * mb] = ((0.99332f * p->d1[i]) + (r_in0[i][bi] * 0.0750759f)); // 4 FanOut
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
			W n0 = W((((0.99332f) * s[0]) + (x[0] * (0.0750759f))));
			y[0] = W((((0.99332f) * s[0]) + (x[0] * (0.0750759f))));
			s[0] = n0;
			};
			if (rebuild) p->ss1[c] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
			f32 s[1] = {p->d1[c]};
			f32 const* xin[1] = {(f32*)p->ins[0].chans[c] + off};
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
	{
	alignas(32) f32 l_d6[2]; std::memcpy(l_d6, p->d6, sizeof l_d6);
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v6 = p->bt6;
	f32* __restrict r_v13 = p->bt13;
	f32* __restrict r_v20 = p->bt20;
	f32* __restrict r_v27 = p->bt27;
	f32* __restrict r_v34 = p->bt34;
	f32* __restrict r_v41 = p->bt41;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v6 = r_v6 + (bi);
		f32* v13 = r_v13 + (bi);
		f32* v20 = r_v20 + (bi);
		f32* v27 = r_v27 + (bi);
		f32* v34 = r_v34 + (bi);
		f32* v41 = r_v41 + (bi);

		// LOOP  6 [0 1 2 3 4 5] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (((((((v6[(i) * mb] + v13[(i) * mb]) + v20[(i) * mb]) + v27[(i) * mb]) + v34[(i) * mb]) + v41[(i) * mb]) + l_d6[i]) + (r_in0[i][bi] * 0.5362f)); // 15 Sink outlet
			l_d6[i] = (r_in0[i][bi] * 0.115926f); // 14
		}

	}
	std::memcpy(p->d6, l_d6, sizeof l_d6);
	}
	u_pinkingFilter_v1_scatter(p, off, n);
}

tzpl_SynthFuns u_pinkingFilter_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_pinkingFilter_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkingFilter_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkingFilter_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkingFilter_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkingFilter_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_pinkingFilter_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_pinkingFilter_v1";
	def.funs = u_pinkingFilter_v1_funs;
	def.num_ins = 1;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_pinkingFilter_1

// ---- the general body: any other arguments
namespace tzplv_u_pinkingFilter_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_pinkingFilter_g_funs;

typedef struct u_pinkingFilter_g {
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
	f32* bin0;
	f32* bout0;

	// delays
	f32* d0;
	f32* d1;
	f32* d2;
	f32* d3;
	f32* d4;
	f32* d5;
	f32* d6;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	u64 d4_mask;
	u64 d5_mask;
	u64 d6_mask;
	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_pinkingFilter_g;

static void u_pinkingFilter_g_release(u_pinkingFilter_g* p) {
	free(p->bin0);
	free(p->bout0);
	free(p->d0);
	free(p->d1);
	free(p->d2);
	free(p->d3);
	free(p->d4);
	free(p->d5);
	free(p->d6);
	free(p);
}

u_pinkingFilter_g* u_pinkingFilter_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_pinkingFilter_g* p = (u_pinkingFilter_g*)calloc(1, sizeof(u_pinkingFilter_g));
	if (!p) return nullptr;
	p->funs = u_pinkingFilter_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->d2 = (decltype(p->d2))voice_calloc((size_t)(p->nd0p), sizeof(*p->d2))) != nullptr;
	ok &= (p->d3 = (decltype(p->d3))voice_calloc((size_t)(p->nd0p), sizeof(*p->d3))) != nullptr;
	ok &= (p->d4 = (decltype(p->d4))voice_calloc((size_t)(p->nd0p), sizeof(*p->d4))) != nullptr;
	ok &= (p->d5 = (decltype(p->d5))voice_calloc((size_t)(p->nd0p), sizeof(*p->d5))) != nullptr;
	ok &= (p->d6 = (decltype(p->d6))voice_calloc((size_t)(p->nd0p), sizeof(*p->d6))) != nullptr;
	if (!ok) { u_pinkingFilter_g_release(p); return nullptr; }
	return p;
}

u_pinkingFilter_g* u_pinkingFilter_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_pinkingFilter_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_pinkingFilter_g_free(u_pinkingFilter_g* p) {
	tzpl_SErr u_pinkingFilter_g_uninit(u_pinkingFilter_g* p);
	u_pinkingFilter_g_uninit(p);
	u_pinkingFilter_g_release(p);
	return tzpl_errNone;
}

static inline void u_pinkingFilter_g_gather(u_pinkingFilter_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
}

static inline void u_pinkingFilter_g_scatter(u_pinkingFilter_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_pinkingFilter_g_init(u_pinkingFilter_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	return tzpl_errNone;
}

tzpl_SErr u_pinkingFilter_g_uninit(u_pinkingFilter_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_pinkingFilter_g_reset(u_pinkingFilter_g* p) {
	u_pinkingFilter_g_uninit(p);
	u_pinkingFilter_g_init(p);
	return tzpl_errNone;
}

void u_pinkingFilter_g_process(u_pinkingFilter_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_out0 = p->bout0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;

		// LOOP  0 [] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f32x4 v6 = (((f32x4)(0.99886f) * *(f32x4*)(&p->d0[i])) + (*(f32x4*)(&in0[i]) * (f32x4)(0.0555179f))); // 2 FanOut
			*(f32x4*)(&p->d0[i]) = v6; // 3 DelayWrite
			f32x4 v13 = (((f32x4)(0.99332f) * *(f32x4*)(&p->d1[i])) + (*(f32x4*)(&in0[i]) * (f32x4)(0.0750759f))); // 4 FanOut
			*(f32x4*)(&p->d1[i]) = v13; // 5 DelayWrite
			f32x4 v20 = (((f32x4)(0.969f) * *(f32x4*)(&p->d2[i])) + (*(f32x4*)(&in0[i]) * (f32x4)(0.153852f))); // 6 FanOut
			*(f32x4*)(&p->d2[i]) = v20; // 7 DelayWrite
			f32x4 v27 = (((f32x4)(0.8665f) * *(f32x4*)(&p->d3[i])) + (*(f32x4*)(&in0[i]) * (f32x4)(0.3104856f))); // 8 FanOut
			*(f32x4*)(&p->d3[i]) = v27; // 9 DelayWrite
			f32x4 v34 = (((f32x4)(0.55f) * *(f32x4*)(&p->d4[i])) + (*(f32x4*)(&in0[i]) * (f32x4)(0.5329522f))); // 10 FanOut
			*(f32x4*)(&p->d4[i]) = v34; // 11 DelayWrite
			f32x4 v41 = (((f32x4)(-0.7616f) * *(f32x4*)(&p->d5[i])) - (*(f32x4*)(&in0[i]) * (f32x4)(0.016898f))); // 12 FanOut
			*(f32x4*)(&p->d5[i]) = v41; // 13 DelayWrite
			*(f32x4*)&out0[i] = (((((((v6 + v13) + v20) + v27) + v34) + v41) + *(f32x4*)(&p->d6[i])) + (*(f32x4*)(&in0[i]) * (f32x4)(0.5362f))); // 15 Sink outlet
			*(f32x4*)(&p->d6[i]) = (*(f32x4*)(&in0[i]) * (f32x4)(0.115926f)); // 14 DelayWrite
		}

	}
	}
	u_pinkingFilter_g_scatter(p, off, n);
}

tzpl_SynthFuns u_pinkingFilter_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_pinkingFilter_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkingFilter_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkingFilter_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkingFilter_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_pinkingFilter_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_pinkingFilter_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_pinkingFilter_g";
	def.funs = u_pinkingFilter_g_funs;
	def.num_ins = 1;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_pinkingFilter_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	(void)ins; (void)outs;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	ins[0].dims[0] = (uint32_t)(1);
	ins[0].dims[1] = (uint32_t)(1);
	ins[0].dims[2] = (uint32_t)(1);
	ins[0].dims[3] = (uint32_t)(a[0]);
	ins[0].rank = 1;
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
	tzpl_ArgDefList list = {1, args, u_pinkingFilter_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_pinkingFilter_g_allocArgs};
	return list;
}



} // namespace tzplv_u_pinkingFilter_g

namespace {
struct u_pinkingFilter_Variants {
	tzpl_SynthDef defs[2];
	u_pinkingFilter_Variants() {
		defs[0] = tzplv_u_pinkingFilter_0::load();
		defs[1] = tzplv_u_pinkingFilter_1::load();
	}
};
u_pinkingFilter_Variants const& u_pinkingFilter_variants() { static u_pinkingFilter_Variants v; return v; }
const int64_t u_pinkingFilter_variantArgs[2][1] = {
	{1},
	{2},
};
int u_pinkingFilter_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_pinkingFilter_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_pinkingFilter_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_pinkingFilter_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_pinkingFilter_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_pinkingFilter_findVariant(a);
	if (k < 0) return tzplv_u_pinkingFilter_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_pinkingFilter_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_pinkingFilter_variants().defs[0];
	def.name = "u_pinkingFilter";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_pinkingFilter_shapes, u_pinkingFilter_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_pinkingFilter = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
