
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

// ---- variant 0: u_pling(1)
namespace tzplv_u_pling_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_pling_v0_funs;

typedef struct u_pling_v0 {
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
	f32 v4;
	f32 v12;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 2, 1> ss0[1];
	u8 ssv0;
	f32* rc1_x;
	f32* rc1_a;
	f32* rc1_b;
	f32* rc1_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 2, 1> ss1[1];
	u8 ssv1;
	f32* bk7;
	f32* bk21;
	f32* bk17;
	f32* bk37;
	f32* bk51;
	f32* bk47;
	f32* bt32;
	f32* bt62;
	f32* bt23;

	// delays
	f32 d0[2];
	f32 d1[2];
	f32 d3[2];

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_wrpos;
	u64 d1_mask;
	u64 d3_wrpos;
	u64 d3_mask;
	// parameter groups: cached source versions
	u32 pgv3[1];
	u32 pgv1[1];
	u32 pgv2[1];
	u8 pg_first;

} u_pling_v0;

u_pling_v0* u_pling_v0_alloc(int32_t maxBlock) {
	u_pling_v0* p = (u_pling_v0*)calloc(1, sizeof(u_pling_v0));
	p->funs = u_pling_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk7 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk21 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk17 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk37 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk51 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk47 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt32 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt62 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt23 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc1_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_pling_v0_free(u_pling_v0* p) {
	tzpl_SErr u_pling_v0_uninit(u_pling_v0* p);
	u_pling_v0_uninit(p);
	free(p->bk7);
	free(p->bk21);
	free(p->bk17);
	free(p->bk37);
	free(p->bk51);
	free(p->bk47);
	free(p->bt32);
	free(p->bt62);
	free(p->bt23);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p->rc1_x);
	free(p->rc1_a);
	free(p->rc1_b);
	free(p->rc1_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_pling_v0_gather(u_pling_v0* p, i32 from, i32 count) {
}

static inline void u_pling_v0_scatter(u_pling_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_pling_v0_init(u_pling_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;

	// LOOP  3 [] Init 1
	p->v4 = (f32)(p->fs); // 5 Rate
	p->v12 = (f32)(p->sd); // 8 Rate

	p->d0_wrpos = 0;
	p->d0_mask = 1;
	p->d1_wrpos = 0;
	p->d1_mask = 1;
	p->d3_wrpos = 0;
	p->d3_mask = 1;
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_pling_v0_uninit(u_pling_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_pling_v0_reset(u_pling_v0* p) {
	u_pling_v0_uninit(p);
	u_pling_v0_init(p);
	return tzpl_errNone;
}

void u_pling_v0_process(u_pling_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd3 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pgd1 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pgd2 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd3});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3, pgd1});
	u8 pg3 = std::max<u8>({p->pg_first, pgd2});
	u8 pg4 = std::max<u8>({p->pg_first, pgd2, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv21 = p->bk21;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv7 = r_bv7[(bi) * pgS0];
		f32& bv21 = r_bv21[(bi) * pgS0];

		// LOOP  2 [3] Block 1
		bv7 = (1.0f / (in3[0] * p->v4)); // 6 Rate
		bv21 = -std::pow(0.001f, (bv7 + bv7)); // 10 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv21 = p->bk21;
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv7 = r_bv7[(bi) * pgS0];
		f32& bv21 = r_bv21[(bi) * pgS0];

		// LOOP  2 [3] Block 1
		bv7 = (1.0f / (in3[0] * p->v4)); // 6 Rate
		bv21 = -std::pow(0.001f, (bv7 + bv7)); // 10 Rate

	}
	if (pg2 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv17 = p->bk17;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv7 = r_bv7[(bi) * pgS0];
		f32& bv17 = r_bv17[(bi) * pgS2];

		// LOOP  5 [2 3 4] Block 1
		bv17 = ((2.0f * std::pow(0.001f, bv7)) * std::cos(((in1[0] * 6.2831855f) * p->v12))); // 9 Rate

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv17 = p->bk17;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv7 = r_bv7[(bi) * pgS0];
		f32& bv17 = r_bv17[(bi) * pgS2];

		// LOOP  5 [2 3 4] Block 1
		bv17 = ((2.0f * std::pow(0.001f, bv7)) * std::cos(((in1[0] * 6.2831855f) * p->v12))); // 9 Rate

	}
	if (pg3 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv51 = p->bk51;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv37 = r_bv37[(bi) * pgS3];
		f32& bv51 = r_bv51[(bi) * pgS3];

		// LOOP  7 [3] Block 1
		bv37 = (1.0f / (in2[0] * p->v4)); // 14 Rate
		bv51 = -std::pow(0.001f, (bv37 + bv37)); // 16 Rate

		}
	} else if (pg3 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv51 = p->bk51;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv37 = r_bv37[(bi) * pgS3];
		f32& bv51 = r_bv51[(bi) * pgS3];

		// LOOP  7 [3] Block 1
		bv37 = (1.0f / (in2[0] * p->v4)); // 14 Rate
		bv51 = -std::pow(0.001f, (bv37 + bv37)); // 16 Rate

	}
	if (pg4 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv47 = p->bk47;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv37 = r_bv37[(bi) * pgS3];
		f32& bv47 = r_bv47[(bi) * pgS4];

		// LOOP  8 [3 4 7] Block 1
		bv47 = ((2.0f * std::pow(0.001f, bv37)) * std::cos(((in1[0] * 6.2831855f) * p->v12))); // 15 Rate

		}
	} else if (pg4 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv47 = p->bk47;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv37 = r_bv37[(bi) * pgS3];
		f32& bv47 = r_bv47[(bi) * pgS4];

		// LOOP  8 [3 4 7] Block 1
		bv47 = ((2.0f * std::pow(0.001f, bv37)) * std::cos(((in1[0] * 6.2831855f) * p->v12))); // 15 Rate

	}
	{
	for (i32 bi = off; bi < off + n; ++bi) {

		// LOOP  0 [] Audio 1
	}
	}
	{
	alignas(32) f32 l_d0[2]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	u64 l_d0_wrpos = p->d0_wrpos;
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_v23 = p->bt23;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& v23 = r_v23[bi];

		// LOOP  1 [0] Audio 1
		v23 = (l_d0_wrpos >= u64(2) ? l_d0[(l_d0_wrpos - u64(2)) & 1] : 0.0f); // 2 FanOut
		l_d0[l_d0_wrpos & 1] = in0[0]; // 3

		++l_d0_wrpos;
	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	p->d0_wrpos = l_d0_wrpos;
	}
	{ // recurrence 0: block state space (2 states, 2 in, 1 out, 1 chans)
	if (pgS2 || pgS0) {
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv17 = p->bk17;
	f32* __restrict r_v32 = p->bt32;
	f32* __restrict r_v23 = p->bt23;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& bv21 = r_bv21[(bi) * pgS0];
		f32& bv17 = r_bv17[(bi) * pgS2];
		f32& v32 = r_v32[bi];
		f32& v23 = r_v23[bi];

		// LOOP  6 [0 1 2 5] Audio 1
		v32 = (((0.5f * (in0[0] - v23)) + (bv17 * (p->d1_wrpos >= u64(1) ? p->d1[(p->d1_wrpos - u64(1)) & 1] : 0.0f))) + (bv21 * (p->d1_wrpos >= u64(2) ? p->d1[(p->d1_wrpos - u64(2)) & 1] : 0.0f))); // 11 FanOut
		p->d1[p->d1_wrpos & 1] = v32; // 12

		++p->d1_wrpos;
	}
	}
	} else {
	{
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv17 = p->bk17;
		i32 bi = off;
		f32& bv21 = r_bv21[(bi) * pgS0];
		f32& bv17 = r_bv17[(bi) * pgS2];
		bool rebuild = !p->ssv0 || pg2 == 1 || pg0 == 1;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((0.5f) * (x[0] - x[1])) + ((bv17) * s[0])) + ((bv21) * s[1])));
			y[0] = W(((((0.5f) * (x[0] - x[1])) + ((bv17) * s[0])) + ((bv21) * s[1])));
			s[1] = s[0];
			s[0] = n0;
		};
		if (rebuild) p->ss0[0] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 2, 1>::build(step);
		f32 s[2] = {(p->d1_wrpos >= u64(1) ? p->d1[(p->d1_wrpos - u64(1)) & 1] : 0.0f), (p->d1_wrpos >= u64(2) ? p->d1[(p->d1_wrpos - u64(2)) & 1] : 0.0f)};
		f32 const* xin[2] = {(f32*)p->ins[0].chans[0] + off * 1, p->bt23 + off * 1};
		int xinc[2] = {1, 1};
		f32* yout[1] = {p->bt32 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss0[0], step, s, xin, xinc, yout, yinc, n);
		p->d1[(p->d1_wrpos + u64(n) - u64(1)) & 1] = s[0];
		p->d1[(p->d1_wrpos + u64(n) - u64(2)) & 1] = s[1];
		p->d1_wrpos += u64(n);
		p->ssv0 = 1;
	}
	}
	}
	{ // recurrence 1: block state space (2 states, 2 in, 1 out, 1 chans)
	if (pgS4 || pgS3) {
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_bv51 = p->bk51;
	f32* __restrict r_bv47 = p->bk47;
	f32* __restrict r_v62 = p->bt62;
	f32* __restrict r_v23 = p->bt23;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& bv51 = r_bv51[(bi) * pgS3];
		f32& bv47 = r_bv47[(bi) * pgS4];
		f32& v62 = r_v62[bi];
		f32& v23 = r_v23[bi];

		// LOOP  9 [0 1 7 8] Audio 1
		v62 = (((0.5f * (in0[0] - v23)) + (bv47 * (p->d3_wrpos >= u64(1) ? p->d3[(p->d3_wrpos - u64(1)) & 1] : 0.0f))) + (bv51 * (p->d3_wrpos >= u64(2) ? p->d3[(p->d3_wrpos - u64(2)) & 1] : 0.0f))); // 17 FanOut
		p->d3[p->d3_wrpos & 1] = v62; // 18

		++p->d3_wrpos;
	}
	}
	} else {
	{
	f32* __restrict r_bv51 = p->bk51;
	f32* __restrict r_bv47 = p->bk47;
		i32 bi = off;
		f32& bv51 = r_bv51[(bi) * pgS3];
		f32& bv47 = r_bv47[(bi) * pgS4];
		bool rebuild = !p->ssv1 || pg4 == 1 || pg3 == 1;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((0.5f) * (x[0] - x[1])) + ((bv47) * s[0])) + ((bv51) * s[1])));
			y[0] = W(((((0.5f) * (x[0] - x[1])) + ((bv47) * s[0])) + ((bv51) * s[1])));
			s[1] = s[0];
			s[0] = n0;
		};
		if (rebuild) p->ss1[0] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 2, 1>::build(step);
		f32 s[2] = {(p->d3_wrpos >= u64(1) ? p->d3[(p->d3_wrpos - u64(1)) & 1] : 0.0f), (p->d3_wrpos >= u64(2) ? p->d3[(p->d3_wrpos - u64(2)) & 1] : 0.0f)};
		f32 const* xin[2] = {(f32*)p->ins[0].chans[0] + off * 1, p->bt23 + off * 1};
		int xinc[2] = {1, 1};
		f32* yout[1] = {p->bt62 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss1[0], step, s, xin, xinc, yout, yinc, n);
		p->d3[(p->d3_wrpos + u64(n) - u64(1)) & 1] = s[0];
		p->d3[(p->d3_wrpos + u64(n) - u64(2)) & 1] = s[1];
		p->d3_wrpos += u64(n);
		p->ssv1 = 1;
	}
	}
	}
	{
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_v32 = p->bt32;
	f32* __restrict r_v62 = p->bt62;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;
		f32& v32 = r_v32[bi];
		f32& v62 = r_v62[bi];

		// LOOP 10 [6 9] Audio 1
		out0[0] = (v32 - v62); // 19 Sink outlet

	}
	}
	u_pling_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_pling_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_pling_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_pling_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_pling_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_pling_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_pling_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_pling_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_pling_v0";
	def.funs = u_pling_v0_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"freq", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {10.0, 20000.0, 1000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"atkTime", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 30.0, 0.01, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"dcyTime", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 30.0, 1.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_pling_0

// ---- variant 1: u_pling(2)
namespace tzplv_u_pling_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_pling_v1_funs;

typedef struct u_pling_v1 {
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
	f32* bin1;
	f32* bin2;
	f32* bin3;

	// instance variables
	f32 v4;
	f32 v12;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 2, 1> ss0[2];
	u8 ssv0;
	f32* rc1_x;
	f32* rc1_a;
	f32* rc1_b;
	f32* rc1_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 2, 1> ss1[2];
	u8 ssv1;
	f32* bk7;
	f32* bk21;
	f32* bk17;
	f32* bk37;
	f32* bk51;
	f32* bk47;
	f32* bt32;
	f32* bt62;
	f32* bt23;

	// delays
	f32 d0[2][2];
	f32 d1[2][2];
	f32 d3[2][2];

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_wrpos;
	u64 d1_mask;
	u64 d3_wrpos;
	u64 d3_mask;
	// parameter groups: cached source versions
	u32 pgv3[2];
	u32 pgv1[2];
	u32 pgv2[2];
	u8 pg_first;

} u_pling_v1;

u_pling_v1* u_pling_v1_alloc(int32_t maxBlock) {
	u_pling_v1* p = (u_pling_v1*)calloc(1, sizeof(u_pling_v1));
	p->funs = u_pling_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin3 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk7 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk21 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk17 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk37 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk51 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk47 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt32 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt62 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt23 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc1_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_pling_v1_free(u_pling_v1* p) {
	tzpl_SErr u_pling_v1_uninit(u_pling_v1* p);
	u_pling_v1_uninit(p);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bk7);
	free(p->bk21);
	free(p->bk17);
	free(p->bk37);
	free(p->bk51);
	free(p->bk47);
	free(p->bt32);
	free(p->bt62);
	free(p->bt23);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p->rc1_x);
	free(p->rc1_a);
	free(p->rc1_b);
	free(p->rc1_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_pling_v1_gather(u_pling_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin2[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[3].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin3[i * 4 + c] = src[i];
	}
}

static inline void u_pling_v1_scatter(u_pling_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_pling_v1_init(u_pling_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;

	// LOOP  3 [] Init 1
	p->v4 = (f32)(p->fs); // 5 Rate
	p->v12 = (f32)(p->sd); // 8 Rate

	p->d0_wrpos = 0;
	p->d0_mask = 1;
	p->d1_wrpos = 0;
	p->d1_mask = 1;
	p->d3_wrpos = 0;
	p->d3_mask = 1;
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_pling_v1_uninit(u_pling_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_pling_v1_reset(u_pling_v1* p) {
	u_pling_v1_uninit(p);
	u_pling_v1_init(p);
	return tzpl_errNone;
}

void u_pling_v1_process(u_pling_v1* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd3 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pgd1 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pgd2 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd3});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3, pgd1});
	u8 pg3 = std::max<u8>({p->pg_first, pgd2});
	u8 pg4 = std::max<u8>({p->pg_first, pgd2, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	if (p->pg_first || pgd1) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 4 + c] = src[i];
	}
	if (p->pg_first || pgd2) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin2[i * 4 + c] = src[i];
	}
	if (p->pg_first || pgd3) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[3].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin3[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv21 = p->bk21;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 4;
		f32* bv7 = r_bv7 + (bi) * pgS0 * 4;
		f32* bv21 = r_bv21 + (bi) * pgS0 * 4;

		// LOOP  2 [3] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv7[i] = (1.0f / (in3[i] * p->v4)); // 6 Rate
			bv21[i] = -std::pow(0.001f, (bv7[i] + bv7[i])); // 10 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv21 = p->bk21;
		f32* in3 = r_in3 + (bi) * 4;
		f32* bv7 = r_bv7 + (bi) * pgS0 * 4;
		f32* bv21 = r_bv21 + (bi) * pgS0 * 4;

		// LOOP  2 [3] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv7[i] = (1.0f / (in3[i] * p->v4)); // 6 Rate
			bv21[i] = -std::pow(0.001f, (bv7[i] + bv7[i])); // 10 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv17 = p->bk17;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv7 = r_bv7 + (bi) * pgS0 * 4;
		f32* bv17 = r_bv17 + (bi) * pgS2 * 4;

		// LOOP  5 [2 3 4] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv17[i] = ((2.0f * std::pow(0.001f, bv7[i])) * std::cos(((in1[i] * 6.2831855f) * p->v12))); // 9 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv17 = p->bk17;
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv7 = r_bv7 + (bi) * pgS0 * 4;
		f32* bv17 = r_bv17 + (bi) * pgS2 * 4;

		// LOOP  5 [2 3 4] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv17[i] = ((2.0f * std::pow(0.001f, bv7[i])) * std::cos(((in1[i] * 6.2831855f) * p->v12))); // 9 Rate
		}

	}
	if (pg3 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv51 = p->bk51;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv37 = r_bv37 + (bi) * pgS3 * 4;
		f32* bv51 = r_bv51 + (bi) * pgS3 * 4;

		// LOOP  7 [3] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv37[i] = (1.0f / (in2[i] * p->v4)); // 14 Rate
			bv51[i] = -std::pow(0.001f, (bv37[i] + bv37[i])); // 16 Rate
		}

		}
	} else if (pg3 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv51 = p->bk51;
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv37 = r_bv37 + (bi) * pgS3 * 4;
		f32* bv51 = r_bv51 + (bi) * pgS3 * 4;

		// LOOP  7 [3] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv37[i] = (1.0f / (in2[i] * p->v4)); // 14 Rate
			bv51[i] = -std::pow(0.001f, (bv37[i] + bv37[i])); // 16 Rate
		}

	}
	if (pg4 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv47 = p->bk47;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv37 = r_bv37 + (bi) * pgS3 * 4;
		f32* bv47 = r_bv47 + (bi) * pgS4 * 4;

		// LOOP  8 [3 4 7] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv47[i] = ((2.0f * std::pow(0.001f, bv37[i])) * std::cos(((in1[i] * 6.2831855f) * p->v12))); // 15 Rate
		}

		}
	} else if (pg4 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv47 = p->bk47;
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv37 = r_bv37 + (bi) * pgS3 * 4;
		f32* bv47 = r_bv47 + (bi) * pgS4 * 4;

		// LOOP  8 [3 4 7] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv47[i] = ((2.0f * std::pow(0.001f, bv37[i])) * std::cos(((in1[i] * 6.2831855f) * p->v12))); // 15 Rate
		}

	}
	{
	for (i32 bi = off; bi < off + n; ++bi) {

		// LOOP  0 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
		}

	}
	}
	{
	alignas(32) f32 l_d0[2][2]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	u64 l_d0_wrpos = p->d0_wrpos;
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_v23 = p->bt23;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v23 = r_v23 + (bi);

		// LOOP  1 [0] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v23[(i) * mb] = (l_d0_wrpos >= u64(2) ? l_d0[(l_d0_wrpos - u64(2)) & 1][i] : 0.0f); // 2 FanOut
			l_d0[l_d0_wrpos & 1][i] = r_in0[i][bi]; // 3
		}

		++l_d0_wrpos;
	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	p->d0_wrpos = l_d0_wrpos;
	}
	{ // recurrence 0: block state space (2 states, 2 in, 1 out, 2 chans)
	if (pgS2 || pgS0) {
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv17 = p->bk17;
	f32* __restrict r_v32 = p->bt32;
	f32* __restrict r_v23 = p->bt23;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv21 = r_bv21 + (bi) * pgS0 * 4;
		f32* bv17 = r_bv17 + (bi) * pgS2 * 4;
		f32* v32 = r_v32 + (bi);
		f32* v23 = r_v23 + (bi);

		// LOOP  6 [0 1 2 5] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v32[(i) * mb] = (((0.5f * (r_in0[i][bi] - v23[(i) * mb])) + (bv17[i] * (p->d1_wrpos >= u64(1) ? p->d1[(p->d1_wrpos - u64(1)) & 1][i] : 0.0f))) + (bv21[i] * (p->d1_wrpos >= u64(2) ? p->d1[(p->d1_wrpos - u64(2)) & 1][i] : 0.0f))); // 11 FanOut
			p->d1[p->d1_wrpos & 1][i] = v32[(i) * mb]; // 12
		}

		++p->d1_wrpos;
	}
	}
	} else {
	{
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv17 = p->bk17;
		i32 bi = off;
		f32* bv21 = r_bv21 + (bi) * pgS0 * 4;
		f32* bv17 = r_bv17 + (bi) * pgS2 * 4;
		bool rebuild = !p->ssv0 || pg2 == 1 || pg0 == 1;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((0.5f) * (x[0] - x[1])) + ((bv17[c]) * s[0])) + ((bv21[c]) * s[1])));
			y[0] = W(((((0.5f) * (x[0] - x[1])) + ((bv17[c]) * s[0])) + ((bv21[c]) * s[1])));
			s[1] = s[0];
			s[0] = n0;
			};
			if (rebuild) p->ss0[c] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 2, 1>::build(step);
			f32 s[2] = {(p->d1_wrpos >= u64(1) ? p->d1[(p->d1_wrpos - u64(1)) & 1][c] : 0.0f), (p->d1_wrpos >= u64(2) ? p->d1[(p->d1_wrpos - u64(2)) & 1][c] : 0.0f)};
			f32 const* xin[2] = {(f32*)p->ins[0].chans[c] + off, p->bt23 + c * mb + off};
			int xinc[2] = {1, 1};
			f32* yout[1] = {p->bt32 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss0[c], step, s, xin, xinc, yout, yinc, n);
			p->d1[(p->d1_wrpos + u64(n) - u64(1)) & 1][c] = s[0];
			p->d1[(p->d1_wrpos + u64(n) - u64(2)) & 1][c] = s[1];
		}
		p->d1_wrpos += u64(n);
		p->ssv0 = 1;
	}
	}
	}
	{ // recurrence 1: block state space (2 states, 2 in, 1 out, 2 chans)
	if (pgS4 || pgS3) {
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_bv51 = p->bk51;
	f32* __restrict r_bv47 = p->bk47;
	f32* __restrict r_v62 = p->bt62;
	f32* __restrict r_v23 = p->bt23;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv51 = r_bv51 + (bi) * pgS3 * 4;
		f32* bv47 = r_bv47 + (bi) * pgS4 * 4;
		f32* v62 = r_v62 + (bi);
		f32* v23 = r_v23 + (bi);

		// LOOP  9 [0 1 7 8] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v62[(i) * mb] = (((0.5f * (r_in0[i][bi] - v23[(i) * mb])) + (bv47[i] * (p->d3_wrpos >= u64(1) ? p->d3[(p->d3_wrpos - u64(1)) & 1][i] : 0.0f))) + (bv51[i] * (p->d3_wrpos >= u64(2) ? p->d3[(p->d3_wrpos - u64(2)) & 1][i] : 0.0f))); // 17 FanOut
			p->d3[p->d3_wrpos & 1][i] = v62[(i) * mb]; // 18
		}

		++p->d3_wrpos;
	}
	}
	} else {
	{
	f32* __restrict r_bv51 = p->bk51;
	f32* __restrict r_bv47 = p->bk47;
		i32 bi = off;
		f32* bv51 = r_bv51 + (bi) * pgS3 * 4;
		f32* bv47 = r_bv47 + (bi) * pgS4 * 4;
		bool rebuild = !p->ssv1 || pg4 == 1 || pg3 == 1;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((0.5f) * (x[0] - x[1])) + ((bv47[c]) * s[0])) + ((bv51[c]) * s[1])));
			y[0] = W(((((0.5f) * (x[0] - x[1])) + ((bv47[c]) * s[0])) + ((bv51[c]) * s[1])));
			s[1] = s[0];
			s[0] = n0;
			};
			if (rebuild) p->ss1[c] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 2, 1>::build(step);
			f32 s[2] = {(p->d3_wrpos >= u64(1) ? p->d3[(p->d3_wrpos - u64(1)) & 1][c] : 0.0f), (p->d3_wrpos >= u64(2) ? p->d3[(p->d3_wrpos - u64(2)) & 1][c] : 0.0f)};
			f32 const* xin[2] = {(f32*)p->ins[0].chans[c] + off, p->bt23 + c * mb + off};
			int xinc[2] = {1, 1};
			f32* yout[1] = {p->bt62 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss1[c], step, s, xin, xinc, yout, yinc, n);
			p->d3[(p->d3_wrpos + u64(n) - u64(1)) & 1][c] = s[0];
			p->d3[(p->d3_wrpos + u64(n) - u64(2)) & 1][c] = s[1];
		}
		p->d3_wrpos += u64(n);
		p->ssv1 = 1;
	}
	}
	}
	{
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v32 = p->bt32;
	f32* __restrict r_v62 = p->bt62;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v32 = r_v32 + (bi);
		f32* v62 = r_v62 + (bi);

		// LOOP 10 [6 9] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (v32[(i) * mb] - v62[(i) * mb]); // 19 Sink outlet
		}

	}
	}
	u_pling_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_pling_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_pling_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_pling_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_pling_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_pling_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_pling_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_pling_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_pling_v1";
	def.funs = u_pling_v1_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"freq", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {10.0, 20000.0, 1000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"atkTime", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 30.0, 0.01, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"dcyTime", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 30.0, 1.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_pling_1

// ---- the general body: any other arguments
namespace tzplv_u_pling_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_pling_g_funs;

typedef struct u_pling_g {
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
	f32* bin1;
	f32* bin2;
	f32* bin3;
	f32* bout0;

	// instance variables
	f32 v4;
	f32 v12;

	// block buffers (maxBlock rows)
	f32* bk7;
	f32* bk21;
	f32* bk17;
	f32* bk37;
	f32* bk51;
	f32* bk47;

	// delays
	f32* d0; // [2][chans]
	f32* d1; // [2][chans]
	f32* d3; // [2][chans]

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_wrpos;
	u64 d1_mask;
	u64 d3_wrpos;
	u64 d3_mask;
	// parameter groups: cached source versions
	u32* pgv3;
	u32* pgv1;
	u32* pgv2;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_pling_g;

static void u_pling_g_release(u_pling_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bout0);
	free(p->bk7);
	free(p->bk21);
	free(p->bk17);
	free(p->bk37);
	free(p->bk51);
	free(p->bk47);
	free(p->d0);
	free(p->d1);
	free(p->d3);
	free(p->pgv3);
	free(p->pgv1);
	free(p->pgv2);
	free(p);
}

u_pling_g* u_pling_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_pling_g* p = (u_pling_g*)calloc(1, sizeof(u_pling_g));
	if (!p) return nullptr;
	p->funs = u_pling_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin3 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk7 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk21 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk17 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk37 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk51 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk47 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)((size_t)2 * p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)((size_t)2 * p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->d3 = (decltype(p->d3))voice_calloc((size_t)((size_t)2 * p->nd0p), sizeof(*p->d3))) != nullptr;
	ok &= (p->pgv3 = (decltype(p->pgv3))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv3))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv2))) != nullptr;
	if (!ok) { u_pling_g_release(p); return nullptr; }
	return p;
}

u_pling_g* u_pling_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_pling_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_pling_g_free(u_pling_g* p) {
	tzpl_SErr u_pling_g_uninit(u_pling_g* p);
	u_pling_g_uninit(p);
	u_pling_g_release(p);
	return tzpl_errNone;
}

static inline void u_pling_g_gather(u_pling_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, from, count, p->bin3);
}

static inline void u_pling_g_scatter(u_pling_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_pling_g_init(u_pling_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;

	// LOOP  2 [] Init 1
	p->v4 = (f32)(p->fs); // 5 Rate
	p->v12 = (f32)(p->sd); // 8 Rate

	p->d0_wrpos = 0;
	p->d0_mask = 1;
	p->d1_wrpos = 0;
	p->d1_mask = 1;
	p->d3_wrpos = 0;
	p->d3_mask = 1;
	memset(p->pgv3, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_pling_g_uninit(u_pling_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_pling_g_reset(u_pling_g* p) {
	u_pling_g_uninit(p);
	u_pling_g_init(p);
	return tzpl_errNone;
}

void u_pling_g_process(u_pling_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd3 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pgd1 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pgd2 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd3});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3, pgd1});
	u8 pg3 = std::max<u8>({p->pg_first, pgd2});
	u8 pg4 = std::max<u8>({p->pg_first, pgd2, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	if (p->pg_first || pgd2) tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	if (p->pg_first || pgd3) tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, off, n, p->bin3);
	if (pg0 == 2) {
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv21 = p->bk21;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* bv7 = r_bv7 + (bi) * pgS0 * p->nd0p;
		f32* bv21 = r_bv21 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv7[i]) = ((f32x4)(1.0f) / (*(f32x4*)(&in3[i]) * (f32x4)(p->v4))); // 6 Rate
			*(f32x4*)(&bv21[i]) = -pow((f32x4)(0.001f), (*(f32x4*)(&bv7[i]) + *(f32x4*)(&bv7[i]))); // 10 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv21 = p->bk21;
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* bv7 = r_bv7 + (bi) * pgS0 * p->nd0p;
		f32* bv21 = r_bv21 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv7[i]) = ((f32x4)(1.0f) / (*(f32x4*)(&in3[i]) * (f32x4)(p->v4))); // 6 Rate
			*(f32x4*)(&bv21[i]) = -pow((f32x4)(0.001f), (*(f32x4*)(&bv7[i]) + *(f32x4*)(&bv7[i]))); // 10 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv17 = p->bk17;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv7 = r_bv7 + (bi) * pgS0 * p->nd0p;
		f32* bv17 = r_bv17 + (bi) * pgS2 * p->nd0p;

		// LOOP  4 [1 2 3] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv17[i]) = (((f32x4)(2.0f) * pow((f32x4)(0.001f), *(f32x4*)(&bv7[i]))) * cos(((*(f32x4*)(&in1[i]) * (f32x4)(6.2831855f)) * (f32x4)(p->v12)))); // 9 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv17 = p->bk17;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv7 = r_bv7 + (bi) * pgS0 * p->nd0p;
		f32* bv17 = r_bv17 + (bi) * pgS2 * p->nd0p;

		// LOOP  4 [1 2 3] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv17[i]) = (((f32x4)(2.0f) * pow((f32x4)(0.001f), *(f32x4*)(&bv7[i]))) * cos(((*(f32x4*)(&in1[i]) * (f32x4)(6.2831855f)) * (f32x4)(p->v12)))); // 9 Rate
		}

	}
	if (pg3 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv51 = p->bk51;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv37 = r_bv37 + (bi) * pgS3 * p->nd0p;
		f32* bv51 = r_bv51 + (bi) * pgS3 * p->nd0p;

		// LOOP  5 [2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv37[i]) = ((f32x4)(1.0f) / (*(f32x4*)(&in2[i]) * (f32x4)(p->v4))); // 14 Rate
			*(f32x4*)(&bv51[i]) = -pow((f32x4)(0.001f), (*(f32x4*)(&bv37[i]) + *(f32x4*)(&bv37[i]))); // 16 Rate
		}

		}
	} else if (pg3 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv51 = p->bk51;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv37 = r_bv37 + (bi) * pgS3 * p->nd0p;
		f32* bv51 = r_bv51 + (bi) * pgS3 * p->nd0p;

		// LOOP  5 [2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv37[i]) = ((f32x4)(1.0f) / (*(f32x4*)(&in2[i]) * (f32x4)(p->v4))); // 14 Rate
			*(f32x4*)(&bv51[i]) = -pow((f32x4)(0.001f), (*(f32x4*)(&bv37[i]) + *(f32x4*)(&bv37[i]))); // 16 Rate
		}

	}
	if (pg4 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv47 = p->bk47;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv37 = r_bv37 + (bi) * pgS3 * p->nd0p;
		f32* bv47 = r_bv47 + (bi) * pgS4 * p->nd0p;

		// LOOP  6 [2 3 5] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv47[i]) = (((f32x4)(2.0f) * pow((f32x4)(0.001f), *(f32x4*)(&bv37[i]))) * cos(((*(f32x4*)(&in1[i]) * (f32x4)(6.2831855f)) * (f32x4)(p->v12)))); // 15 Rate
		}

		}
	} else if (pg4 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv47 = p->bk47;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv37 = r_bv37 + (bi) * pgS3 * p->nd0p;
		f32* bv47 = r_bv47 + (bi) * pgS4 * p->nd0p;

		// LOOP  6 [2 3 5] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv47[i]) = (((f32x4)(2.0f) * pow((f32x4)(0.001f), *(f32x4*)(&bv37[i]))) * cos(((*(f32x4*)(&in1[i]) * (f32x4)(6.2831855f)) * (f32x4)(p->v12)))); // 15 Rate
		}

	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv17 = p->bk17;
	f32* __restrict r_bv51 = p->bk51;
	f32* __restrict r_bv47 = p->bk47;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f32* bv21 = r_bv21 + (bi) * pgS0 * p->nd0p;
		f32* bv17 = r_bv17 + (bi) * pgS2 * p->nd0p;
		f32* bv51 = r_bv51 + (bi) * pgS3 * p->nd0p;
		f32* bv47 = r_bv47 + (bi) * pgS4 * p->nd0p;

		// LOOP  0 [1 4 5 6] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f32x4 v23 = (p->d0_wrpos >= u64(2) ? *(f32x4*)(&p->d0[((p->d0_wrpos - u64(2)) & 1) * p->nd0p + i]) : (f32x4)(0.0f)); // 2 FanOut
			*(f32x4*)(&p->d0[(p->d0_wrpos & 1) * p->nd0p + i]) = *(f32x4*)(&in0[i]); // 3 DelayWrite
			f32x4 v32 = ((((f32x4)(0.5f) * (*(f32x4*)(&in0[i]) - v23)) + (*(f32x4*)(&bv17[i]) * (p->d1_wrpos >= u64(1) ? *(f32x4*)(&p->d1[((p->d1_wrpos - u64(1)) & 1) * p->nd0p + i]) : (f32x4)(0.0f)))) + (*(f32x4*)(&bv21[i]) * (p->d1_wrpos >= u64(2) ? *(f32x4*)(&p->d1[((p->d1_wrpos - u64(2)) & 1) * p->nd0p + i]) : (f32x4)(0.0f)))); // 11 FanOut
			*(f32x4*)(&p->d1[(p->d1_wrpos & 1) * p->nd0p + i]) = v32; // 12 DelayWrite
			f32x4 v62 = ((((f32x4)(0.5f) * (*(f32x4*)(&in0[i]) - v23)) + (*(f32x4*)(&bv47[i]) * (p->d3_wrpos >= u64(1) ? *(f32x4*)(&p->d3[((p->d3_wrpos - u64(1)) & 1) * p->nd0p + i]) : (f32x4)(0.0f)))) + (*(f32x4*)(&bv51[i]) * (p->d3_wrpos >= u64(2) ? *(f32x4*)(&p->d3[((p->d3_wrpos - u64(2)) & 1) * p->nd0p + i]) : (f32x4)(0.0f)))); // 17 FanOut
			*(f32x4*)(&p->d3[(p->d3_wrpos & 1) * p->nd0p + i]) = v62; // 18 DelayWrite
			*(f32x4*)&out0[i] = (v32 - v62); // 19 Sink outlet
		}

		++p->d0_wrpos;
		++p->d1_wrpos;
		++p->d3_wrpos;
	}
	}
	u_pling_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_pling_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_pling_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_pling_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_pling_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_pling_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_pling_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_pling_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_pling_g";
	def.funs = u_pling_g_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"freq", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {10.0, 20000.0, 1000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"atkTime", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 30.0, 0.01, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"dcyTime", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 30.0, 1.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_pling_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	(void)ins; (void)outs;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	ins[0].dims[0] = (uint32_t)(1);
	ins[0].dims[1] = (uint32_t)(1);
	ins[0].dims[2] = (uint32_t)(1);
	ins[0].dims[3] = (uint32_t)(a[0]);
	ins[0].rank = 1;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	ins[1].dims[0] = (uint32_t)(1);
	ins[1].dims[1] = (uint32_t)(1);
	ins[1].dims[2] = (uint32_t)(1);
	ins[1].dims[3] = (uint32_t)(a[0]);
	ins[1].rank = 1;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	ins[2].dims[0] = (uint32_t)(1);
	ins[2].dims[1] = (uint32_t)(1);
	ins[2].dims[2] = (uint32_t)(1);
	ins[2].dims[3] = (uint32_t)(a[0]);
	ins[2].rank = 1;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	ins[3].dims[0] = (uint32_t)(1);
	ins[3].dims[1] = (uint32_t)(1);
	ins[3].dims[2] = (uint32_t)(1);
	ins[3].dims[3] = (uint32_t)(a[0]);
	ins[3].rank = 1;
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
	tzpl_ArgDefList list = {1, args, u_pling_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_pling_g_allocArgs};
	return list;
}



} // namespace tzplv_u_pling_g

namespace {
struct u_pling_Variants {
	tzpl_SynthDef defs[2];
	u_pling_Variants() {
		defs[0] = tzplv_u_pling_0::load();
		defs[1] = tzplv_u_pling_1::load();
	}
};
u_pling_Variants const& u_pling_variants() { static u_pling_Variants v; return v; }
const int64_t u_pling_variantArgs[2][1] = {
	{1},
	{2},
};
int u_pling_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_pling_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_pling_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_pling_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_pling_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_pling_findVariant(a);
	if (k < 0) return tzplv_u_pling_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_pling_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_pling_variants().defs[0];
	def.name = "u_pling";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_pling_shapes, u_pling_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_pling = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
