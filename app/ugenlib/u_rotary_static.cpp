
#include "tzpl_plugin_abi.h"
#include "tzpl_matrix_transform.hpp"
#include "tzpl_random.hpp"
#include "tzpl_delay_interp.hpp"
#include "tzpl_dsp/scan.hpp"
#include "tzpl_dsp/state_space.hpp"
#include "tzpl_dsp/vec_types.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <array>

// ---- variant 0: u_rotary(1)
namespace tzplv_u_rotary_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_rotary_v0_funs;

typedef struct u_rotary_v0 {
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
	f32 v11;
	f32 v53;
	f32 v55;
	f32 v52;
	f32 v54;
	f32 v56;
	f32 v108;
	f32 v110;
	f32 v107;
	f32 v109;
	f32 v111;
	f64 v141;
	f32 v156;
	f32 v248;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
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
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss3[1];
	u8 ssv3;
	f32* rc5_x;
	f32* rc5_a;
	f32* rc5_b;
	f32* rc5_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss5[1];
	u8 ssv5;
	f64* rc7_x;
	f64* rc7_a;
	f64* rc7_b;
	f64* rc7_w;
	f64* rc8_x;
	f64* rc8_a;
	f64* rc8_b;
	f64* rc8_w;
	f32* bk14;
	f32* bt22;
	f32* bt27;
	f32* bt59;
	f32* bt114;
	f32* bt17;
	f64* bt230;
	f64* bt138;
	f32* bt72;
	f32* bt127;
	f32* bt225;
	f32* bt226;
	f32* bt317;
	f32* bt318;

	// delays
	f32 d0;
	f32 d1;
	f32 d2;
	f32 d3;
	f32 d4;
	f32 d5;
	f32 d6;
	f32 d7;
	f32 d8;
	f32 d9;
	f32 d10;
	f64 d11;
	f32 *d12;
	f64 d13;
	f32 *d14;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	u64 d4_mask;
	u64 d5_mask;
	u64 d6_mask;
	u64 d7_mask;
	u64 d8_mask;
	u64 d9_mask;
	u64 d10_mask;
	u64 d11_mask;
	u64 d12_wrpos;
	u64 d12_mask;
	u64 d13_mask;
	u64 d14_wrpos;
	u64 d14_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv2[1];
	u8 pg_first;

} u_rotary_v0;

u_rotary_v0* u_rotary_v0_alloc(int32_t maxBlock) {
	u_rotary_v0* p = (u_rotary_v0*)calloc(1, sizeof(u_rotary_v0));
	p->funs = u_rotary_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk14 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt22 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt27 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt59 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt114 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt17 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt230 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt138 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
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
	p->rc5_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc5_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc5_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc5_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc7_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc7_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc7_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc7_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	p->rc8_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc8_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc8_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc8_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	p->bt72 = p->bt22;
	p->bt127 = p->bt27;
	p->bt225 = p->bt59;
	p->bt226 = p->bt114;
	p->bt317 = p->bt27;
	p->bt318 = p->bt17;
	return p;
}

tzpl_SErr u_rotary_v0_free(u_rotary_v0* p) {
	tzpl_SErr u_rotary_v0_uninit(u_rotary_v0* p);
	u_rotary_v0_uninit(p);
	free(p->bk14);
	free(p->bt22);
	free(p->bt27);
	free(p->bt59);
	free(p->bt114);
	free(p->bt17);
	free(p->bt230);
	free(p->bt138);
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
	free(p->rc5_x);
	free(p->rc5_a);
	free(p->rc5_b);
	free(p->rc5_w);
	free(p->rc7_x);
	free(p->rc7_a);
	free(p->rc7_b);
	free(p->rc7_w);
	free(p->rc8_x);
	free(p->rc8_a);
	free(p->rc8_b);
	free(p->rc8_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_rotary_v0_gather(u_rotary_v0* p, i32 from, i32 count) {
}

static inline void u_rotary_v0_scatter(u_rotary_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_rotary_v0_init(u_rotary_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;

	// LOOP  1 [] Init 1
	f32 v3 = (f32)(p->fs); // 2 FanOut
	p->v11 = std::pow(0.01f, (3.75f / v3)); // 3 Rate
	f32 v29 = (f32)(p->sd); // 11 FanOut
	f32 v31 = (5026.5483f * v29); // 12 FanOut
	f32 v33 = std::cos(v31); // 13 FanOut
	f32 v39 = (1.0f - v33); // 14 FanOut
	f32 v37 = ((std::sin(v31) * 1.4142135f) * 0.5f); // 15 FanOut
	f32 v51 = (1.0f / (1.0f + v37)); // 16 FanOut
	p->v53 = (v39 * v51); // 17 Rate
	p->v55 = ((-2.0f * v33) * v51); // 19 Rate
	p->v52 = ((v39 * 0.5f) * v51); // 20 Rate
	p->v54 = ((v39 * 0.5f) * v51); // 23 Rate
	p->v56 = ((1.0f - v37) * v51); // 24 Rate
	f32 v85 = (5026.5483f * v29); // 29 FanOut
	f32 v87 = std::cos(v85); // 30 FanOut
	f32 v93 = (1.0f + v87); // 31 FanOut
	f32 v91 = ((std::sin(v85) * 1.4142135f) * 0.5f); // 32 FanOut
	f32 v106 = (1.0f / (1.0f + v91)); // 33 FanOut
	p->v108 = (-v93 * v106); // 34 Rate
	p->v110 = ((-2.0f * v87) * v106); // 35 Rate
	p->v107 = ((v93 * 0.5f) * v106); // 36 Rate
	p->v109 = ((v93 * 0.5f) * v106); // 39 Rate
	p->v111 = ((1.0f - v91) * v106); // 40 Rate
	p->v141 = f64(v29); // 46 Rate
	p->v156 = (0.0009f * v3); // 49 Rate
	p->v248 = (0.0004f * v3); // 56 Rate

	p->d12_wrpos = 0;
	u64 d12_size = nextPowerOfTwo(4+u64(ceil((0.004f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d12_mask = d12_size - 1;
	p->d12 = (f32*)calloc(d12_size, sizeof(f32));
	p->d14_wrpos = 0;
	u64 d14_size = nextPowerOfTwo(4+u64(ceil((0.003f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d14_mask = d14_size - 1;
	p->d14 = (f32*)calloc(d14_size, sizeof(f32));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_rotary_v0_uninit(u_rotary_v0* p) {
	free(p->d12); p->d12 = nullptr;
	free(p->d14); p->d14 = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_rotary_v0_reset(u_rotary_v0* p) {
	u_rotary_v0_uninit(p);
	u_rotary_v0_init(p);
	return tzpl_errNone;
}

void u_rotary_v0_process(u_rotary_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd2});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv14 = p->bk14;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv14 = r_bv14[(bi) * pgS0];

		// LOOP  0 [] Block 1
		bv14 = -in1[0]; // 4 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv14 = p->bk14;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv14 = r_bv14[(bi) * pgS0];

		// LOOP  0 [] Block 1
		bv14 = -in1[0]; // 4 Rate

	}
	{ // recurrence 3: block state space (2 states, 1 in, 1 out, 1 chans)
	if (false) {
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_v59 = p->bt59;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& v59 = r_v59[bi];

		// LOOP  5 [1] Audio 1
		v59 = ((p->v52 * in0[0]) + p->d3); // 21 FanOut
		p->d3 = (((p->v53 * in0[0]) - (p->v55 * v59)) + p->d4); // 22
		p->d4 = ((p->v54 * in0[0]) - (p->v56 * v59)); // 25

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv3;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((p->v53) * x[0]) - ((p->v55) * (((p->v52) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((p->v54) * x[0]) - ((p->v56) * (((p->v52) * x[0]) + s[0]))));
			y[0] = W((((p->v52) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
		};
		if (rebuild) p->ss3[0] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
		f32 s[2] = {p->d3, p->d4};
		f32 const* xin[1] = {(f32*)p->ins[0].chans[0] + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt59 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss3[0], step, s, xin, xinc, yout, yinc, n);
		p->d3 = s[0];
		p->d4 = s[1];
		p->ssv3 = 1;
	}
	}
	}
	{ // recurrence 5: block state space (2 states, 1 in, 1 out, 1 chans)
	if (false) {
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_v114 = p->bt114;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& v114 = r_v114[bi];

		// LOOP  7 [1 5] Audio 1
		v114 = ((p->v107 * in0[0]) + p->d7); // 37 FanOut
		p->d7 = (((p->v108 * in0[0]) - (p->v110 * v114)) + p->d8); // 38
		p->d8 = ((p->v109 * in0[0]) - (p->v111 * v114)); // 41

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv5;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((p->v108) * x[0]) - ((p->v110) * (((p->v107) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((p->v109) * x[0]) - ((p->v111) * (((p->v107) * x[0]) + s[0]))));
			y[0] = W((((p->v107) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
		};
		if (rebuild) p->ss5[0] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
		f32 s[2] = {p->d7, p->d8};
		f32 const* xin[1] = {(f32*)p->ins[0].chans[0] + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt114 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss5[0], step, s, xin, xinc, yout, yinc, n);
		p->d7 = s[0];
		p->d8 = s[1];
		p->ssv5 = 1;
	}
	}
	}
	{ // recurrence 0: block form (affine)
	f32* __restrict r_x = p->rc0_x;
	f32* __restrict r_a = p->rc0_a;
	f32* __restrict r_b = p->rc0_b;
	f32* __restrict r_w = p->rc0_w + 1;
	{
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv14 = p->bk14;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv14 = r_bv14[(bi) * pgS0];
		r_a[bi] = (p->v11);
		r_b[bi] = ((in1[0]) + ((bv14) * (p->v11)));
	}
	}
	f32 s = p->d0;
	r_w[off - 1] = s;
	tzpl::dsp::scanAffineBlock(r_a + off, 1, r_b + off, 1, r_w + off, n, s);
	{
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_v17 = p->bt17;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv14 = r_bv14[(bi) * pgS0];
		f32& v17 = r_v17[bi];
		f32 rv = r_w[bi - 1];

		// LOOP  2 [0 1] Audio 1
		v17 = (in1[0] + (p->v11 * (bv14 + rv))); // 5 FanOut

	}
	}
	p->d0 = s;
	}
	{ // recurrence 1: block state space (1 states, 1 in, 1 out, 1 chans)
	if (false) {
	{
	f32* __restrict r_v22 = p->bt22;
	f32* __restrict r_v17 = p->bt17;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v22 = r_v22[bi];
		f32& v17 = r_v17[bi];

		// LOOP  3 [1 2] Audio 1
		v22 = (v17 + (p->v11 * (p->d1 - v17))); // 7 FanOut
		p->d1 = v22; // 8

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv1;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((x[0] + ((p->v11) * (s[0] - x[0]))));
			y[0] = W((x[0] + ((p->v11) * (s[0] - x[0]))));
			s[0] = n0;
		};
		if (rebuild) p->ss1[0] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
		f32 s[1] = {p->d1};
		f32 const* xin[1] = {p->bt17 + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt22 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss1[0], step, s, xin, xinc, yout, yinc, n);
		p->d1 = s[0];
		p->ssv1 = 1;
	}
	}
	}
	{ // recurrence 2: block state space (1 states, 1 in, 1 out, 1 chans)
	if (false) {
	{
	f32* __restrict r_v22 = p->bt22;
	f32* __restrict r_v27 = p->bt27;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v22 = r_v22[bi];
		f32& v27 = r_v27[bi];

		// LOOP  4 [1 3] Audio 1
		v27 = (v22 + (p->v11 * (p->d2 - v22))); // 9 FanOut
		p->d2 = v27; // 10

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv2;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((x[0] + ((p->v11) * (s[0] - x[0]))));
			y[0] = W((x[0] + ((p->v11) * (s[0] - x[0]))));
			s[0] = n0;
		};
		if (rebuild) p->ss2[0] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
		f32 s[1] = {p->d2};
		f32 const* xin[1] = {p->bt22 + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt27 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss2[0], step, s, xin, xinc, yout, yinc, n);
		p->d2 = s[0];
		p->ssv2 = 1;
	}
	}
	}
	{ // recurrence 8: block form (scan+wrap)
	f64* __restrict r_x = p->rc8_x;
	f64* __restrict r_a = p->rc8_a;
	f64* __restrict r_b = p->rc8_b;
	f64* __restrict r_w = p->rc8_w + 1;
	{
	f32* __restrict r_v27 = p->bt27;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v27 = r_v27[bi];
		r_x[bi] = (f64((v27 * 0.87f)) * p->v141);
	}
	}
	f64 s = p->d13;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f32* __restrict r_v27 = p->bt27;
	f64* __restrict r_v230 = p->bt230;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v27 = r_v27[bi];
		f64& v230 = r_v230[bi];
		f64 rv = r_w[bi - 1];

		// LOOP 11 [1 4] Audio 1
		v230 = rv; // 53 FanOut
		f64 v235 = (v230 + (f64((v27 * 0.87f)) * p->v141)); // 54 FanOut

	}
	}
	p->d13 = s;
	}
	{ // recurrence 7: block form (scan+wrap)
	f64* __restrict r_x = p->rc7_x;
	f64* __restrict r_a = p->rc7_a;
	f64* __restrict r_b = p->rc7_b;
	f64* __restrict r_w = p->rc7_w + 1;
	{
	f32* __restrict r_v27 = p->bt27;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v27 = r_v27[bi];
		r_x[bi] = (f64(v27) * p->v141);
	}
	}
	f64 s = p->d11;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f32* __restrict r_v27 = p->bt27;
	f64* __restrict r_v138 = p->bt138;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v27 = r_v27[bi];
		f64& v138 = r_v138[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  9 [1 4] Audio 1
		v138 = rv; // 45 FanOut
		f64 v143 = (v138 + (f64(v27) * p->v141)); // 47 FanOut

	}
	}
	p->d11 = s;
	}
	{
	f32 l_d5 = p->d5;
	f32 l_d6 = p->d6;
	auto const l_v52 = p->v52;
	auto const l_v53 = p->v53;
	auto const l_v55 = p->v55;
	auto const l_v54 = p->v54;
	auto const l_v56 = p->v56;
	f32* __restrict r_v59 = p->bt59;
	f32* __restrict r_v72 = p->bt72;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v59 = r_v59[bi];
		f32& v72 = r_v72[bi];

		// LOOP  6 [1 5] Audio 1
		v72 = ((l_v52 * v59) + l_d5); // 26 FanOut
		l_d5 = (((l_v53 * v59) - (l_v55 * v72)) + l_d6); // 27
		l_d6 = ((l_v54 * v59) - (l_v56 * v72)); // 28

	}
	p->d5 = l_d5;
	p->d6 = l_d6;
	}
	{
	f32 l_d9 = p->d9;
	f32 l_d10 = p->d10;
	auto const l_v107 = p->v107;
	auto const l_v108 = p->v108;
	auto const l_v110 = p->v110;
	auto const l_v109 = p->v109;
	auto const l_v111 = p->v111;
	f32* __restrict r_v114 = p->bt114;
	f32* __restrict r_v127 = p->bt127;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v114 = r_v114[bi];
		f32& v127 = r_v127[bi];

		// LOOP  8 [1 7] Audio 1
		v127 = ((l_v107 * v114) + l_d9); // 42 FanOut
		l_d9 = (((l_v108 * v114) - (l_v110 * v127)) + l_d10); // 43
		l_d10 = ((l_v109 * v114) - (l_v111 * v127)); // 44

	}
	p->d9 = l_d9;
	p->d10 = l_d10;
	}
	{
	auto const l_v156 = p->v156;
	{ // delay 12 written for the block before its reads
	f32* __restrict r_v127 = p->bt127;
	u64 w = p->d12_wrpos;
	for (i32 bi = off; bi < off + n; ++bi, ++w) {
		f32& v127 = r_v127[bi];
		p->d12[w & p->d12_mask] = v127;
	}
	}
	{
	f64* __restrict r_v138 = p->bt138;
	f32* __restrict r_v225 = p->bt225;
	f32* __restrict r_v226 = p->bt226;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f64* v138 = r_v138 + (bi);
		f32* v225 = r_v225 + (bi);
		f32* v226 = r_v226 + (bi);

		// LOOP 10 [1 8 9] Audio 1
		f32x4 v148 = convert<f32>(*(f64x4u*)(v138)); // 50 FanOut
		f32x4 v171 = (v148 + (f32x4)(0.25f)); // 61 FanOut
		f32x4 v187 = ([&]() -> f32x4 { auto _off = ((f32x4)(2.0f) + ((f32x4)(l_v156) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * v148))))))); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d12[(p->d12_wrpos - _di0 + 1) & p->d12_mask], p->d12[((p->d12_wrpos + 1) - _di1 + 1) & p->d12_mask], p->d12[((p->d12_wrpos + 2) - _di2 + 1) & p->d12_mask], p->d12[((p->d12_wrpos + 3) - _di3 + 1) & p->d12_mask]}; f32x4 _s1 = f32x4{p->d12[(p->d12_wrpos - _di0) & p->d12_mask], p->d12[((p->d12_wrpos + 1) - _di1) & p->d12_mask], p->d12[((p->d12_wrpos + 2) - _di2) & p->d12_mask], p->d12[((p->d12_wrpos + 3) - _di3) & p->d12_mask]}; f32x4 _s2 = f32x4{p->d12[(p->d12_wrpos - _di0 - 1) & p->d12_mask], p->d12[((p->d12_wrpos + 1) - _di1 - 1) & p->d12_mask], p->d12[((p->d12_wrpos + 2) - _di2 - 1) & p->d12_mask], p->d12[((p->d12_wrpos + 3) - _di3 - 1) & p->d12_mask]}; f32x4 _s3 = f32x4{p->d12[(p->d12_wrpos - _di0 - 2) & p->d12_mask], p->d12[((p->d12_wrpos + 1) - _di1 - 2) & p->d12_mask], p->d12[((p->d12_wrpos + 2) - _di2 - 2) & p->d12_mask], p->d12[((p->d12_wrpos + 3) - _di3 - 2) & p->d12_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d12_wrpos < _di0 + 2) _r[0] = 0; if ((p->d12_wrpos + 1) < _di1 + 2) _r[1] = 0; if ((p->d12_wrpos + 2) < _di2 + 2) _r[2] = 0; if ((p->d12_wrpos + 3) < _di3 + 2) _r[3] = 0; return _r; }() * ((f32x4)(0.55f) + ((f32x4)(0.45f) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * (v171 - floor(v171)))))))))); // 62 FanOut
		f32x4 v192 = (sinpi(((f32x4)(2.0f) * v148)) * (f32x4)(0.85f)); // 63 FanOut
		f32x4 v196 = ((f32x4)(0.5f) + ((f32x4)(0.5f) * v192)); // 64 FanOut
		*(f32x4u*)(v225) = (v187 * ((f32x4)(1.0f) + (v196 * ((f32x4)(-0.003064942f) + (v196 * ((f32x4)(-1.1656365f) + ((f32x4)(0.1687015f) * v192))))))); // 65 Temp
		f32x4 v198 = ((f32x4)(1.0f) - v196); // 66 FanOut
		*(f32x4u*)(v226) = (v187 * ((f32x4)(1.0f) + (v198 * ((f32x4)(-0.003064942f) + (v198 * ((f32x4)(-1.3343381f) + (v198 * (f32x4)(0.337403f)))))))); // 67 Temp

		p->d12_wrpos += 4;
	}
	for (; bi < off + n; ++bi) {
		f64& v138 = r_v138[bi];
		f32& v225 = r_v225[bi];
		f32& v226 = r_v226[bi];

		// LOOP 10 [1 8 9] Audio 1
		f32 v148 = f32(v138); // 50 FanOut
		f32 v171 = (v148 + 0.25f); // 61 FanOut
		f32 v187 = (tzpl_delay_cubic_z(p->d12, p->d12_wrpos, p->d12_mask, (2.0f + (l_v156 * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * v148)))))))) * (0.55f + (0.45f * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * (v171 - std::floor(v171)))))))))); // 62 FanOut
		f32 v192 = (tzpl_sinpi((2.0f * v148)) * 0.85f); // 63 FanOut
		f32 v196 = (0.5f + (0.5f * v192)); // 64 FanOut
		v225 = (v187 * (1.0f + (v196 * (-0.003064942f + (v196 * (-1.1656365f + (0.1687015f * v192))))))); // 65 Temp
		f32 v198 = (1.0f - v196); // 66 FanOut
		v226 = (v187 * (1.0f + (v198 * (-0.003064942f + (v198 * (-1.3343381f + (v198 * 0.337403f))))))); // 67 Temp

		++p->d12_wrpos;
	}
	}
	}
	{
	auto const l_v248 = p->v248;
	{ // delay 14 written for the block before its reads
	f32* __restrict r_v72 = p->bt72;
	u64 w = p->d14_wrpos;
	for (i32 bi = off; bi < off + n; ++bi, ++w) {
		f32& v72 = r_v72[bi];
		p->d14[w & p->d14_mask] = v72;
	}
	}
	{
	f64* __restrict r_v230 = p->bt230;
	f32* __restrict r_v317 = p->bt317;
	f32* __restrict r_v318 = p->bt318;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f64* v230 = r_v230 + (bi);
		f32* v317 = r_v317 + (bi);
		f32* v318 = r_v318 + (bi);

		// LOOP 12 [1 6 11] Audio 1
		f32x4 v240 = convert<f32>(*(f64x4u*)(v230)); // 57 FanOut
		f32x4 v263 = (v240 + (f32x4)(0.25f)); // 69 FanOut
		f32x4 v279 = ([&]() -> f32x4 { auto _off = ((f32x4)(2.0f) + ((f32x4)(l_v248) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * v240))))))); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d14[(p->d14_wrpos - _di0 + 1) & p->d14_mask], p->d14[((p->d14_wrpos + 1) - _di1 + 1) & p->d14_mask], p->d14[((p->d14_wrpos + 2) - _di2 + 1) & p->d14_mask], p->d14[((p->d14_wrpos + 3) - _di3 + 1) & p->d14_mask]}; f32x4 _s1 = f32x4{p->d14[(p->d14_wrpos - _di0) & p->d14_mask], p->d14[((p->d14_wrpos + 1) - _di1) & p->d14_mask], p->d14[((p->d14_wrpos + 2) - _di2) & p->d14_mask], p->d14[((p->d14_wrpos + 3) - _di3) & p->d14_mask]}; f32x4 _s2 = f32x4{p->d14[(p->d14_wrpos - _di0 - 1) & p->d14_mask], p->d14[((p->d14_wrpos + 1) - _di1 - 1) & p->d14_mask], p->d14[((p->d14_wrpos + 2) - _di2 - 1) & p->d14_mask], p->d14[((p->d14_wrpos + 3) - _di3 - 1) & p->d14_mask]}; f32x4 _s3 = f32x4{p->d14[(p->d14_wrpos - _di0 - 2) & p->d14_mask], p->d14[((p->d14_wrpos + 1) - _di1 - 2) & p->d14_mask], p->d14[((p->d14_wrpos + 2) - _di2 - 2) & p->d14_mask], p->d14[((p->d14_wrpos + 3) - _di3 - 2) & p->d14_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d14_wrpos < _di0 + 2) _r[0] = 0; if ((p->d14_wrpos + 1) < _di1 + 2) _r[1] = 0; if ((p->d14_wrpos + 2) < _di2 + 2) _r[2] = 0; if ((p->d14_wrpos + 3) < _di3 + 2) _r[3] = 0; return _r; }() * ((f32x4)(0.8f) + ((f32x4)(0.2f) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * (v263 - floor(v263)))))))))); // 70 FanOut
		f32x4 v284 = (sinpi(((f32x4)(2.0f) * v240)) * (f32x4)(0.4f)); // 71 FanOut
		f32x4 v288 = ((f32x4)(0.5f) + ((f32x4)(0.5f) * v284)); // 72 FanOut
		*(f32x4u*)(v317) = (v279 * ((f32x4)(1.0f) + (v288 * ((f32x4)(-0.003064942f) + (v288 * ((f32x4)(-1.1656365f) + ((f32x4)(0.1687015f) * v284))))))); // 73 Temp
		f32x4 v290 = ((f32x4)(1.0f) - v288); // 74 FanOut
		*(f32x4u*)(v318) = (v279 * ((f32x4)(1.0f) + (v290 * ((f32x4)(-0.003064942f) + (v290 * ((f32x4)(-1.3343381f) + (v290 * (f32x4)(0.337403f)))))))); // 75 Temp

		p->d14_wrpos += 4;
	}
	for (; bi < off + n; ++bi) {
		f64& v230 = r_v230[bi];
		f32& v317 = r_v317[bi];
		f32& v318 = r_v318[bi];

		// LOOP 12 [1 6 11] Audio 1
		f32 v240 = f32(v230); // 57 FanOut
		f32 v263 = (v240 + 0.25f); // 69 FanOut
		f32 v279 = (tzpl_delay_cubic_z(p->d14, p->d14_wrpos, p->d14_mask, (2.0f + (l_v248 * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * v240)))))))) * (0.8f + (0.2f * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * (v263 - std::floor(v263)))))))))); // 70 FanOut
		f32 v284 = (tzpl_sinpi((2.0f * v240)) * 0.4f); // 71 FanOut
		f32 v288 = (0.5f + (0.5f * v284)); // 72 FanOut
		v317 = (v279 * (1.0f + (v288 * (-0.003064942f + (v288 * (-1.1656365f + (0.1687015f * v284))))))); // 73 Temp
		f32 v290 = (1.0f - v288); // 74 FanOut
		v318 = (v279 * (1.0f + (v290 * (-0.003064942f + (v290 * (-1.3343381f + (v290 * 0.337403f))))))); // 75 Temp

		++p->d14_wrpos;
	}
	}
	}
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v225 = p->bt225;
	f32* __restrict r_v226 = p->bt226;
	f32* __restrict r_v317 = p->bt317;
	f32* __restrict r_v318 = p->bt318;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32& v225 = r_v225[bi];
		f32& v226 = r_v226[bi];
		f32& v317 = r_v317[bi];
		f32& v318 = r_v318[bi];

		// LOOP 14 [10] Audio 2
	f32 v227[2];

		v227[0] = v225;
		v227[1] = v226;

		// LOOP 15 [12] Audio 2
	f32 v319[2];

		v319[0] = v317;
		v319[1] = v318;

		// LOOP 16 [5 13 14 15] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (in0[0] + (in2[0] * ((v227[i] + v319[i]) - in0[0]))); // 77 Sink outlet
		}

	}
	}
	u_rotary_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_rotary_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_rotary_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_rotary_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_rotary_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_rotary_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_rotary_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_rotary_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_rotary_v0";
	def.funs = u_rotary_v0_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"speed", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 1000.0, 0.7, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"m", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_rotary_0

// ---- variant 1: u_rotary(2)
namespace tzplv_u_rotary_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_rotary_v1_funs;

typedef struct u_rotary_v1 {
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

	// instance variables
	f32 v11;
	f32 v53;
	f32 v55;
	f32 v52;
	f32 v54;
	f32 v56;
	f32 v108;
	f32 v110;
	f32 v107;
	f32 v109;
	f32 v111;
	f64 v141;
	f32 v156;
	f32 v248;

	// block buffers (maxBlock rows)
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
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss3[2];
	u8 ssv3;
	f32* rc5_x;
	f32* rc5_a;
	f32* rc5_b;
	f32* rc5_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss5[2];
	u8 ssv5;
	f32* bk14;
	f32* bt22;
	f32* bt27;
	f32* bt59;
	f32* bt114;
	f32* bt225;
	f32* bt226;
	f32* bt317;
	f32* bt318;

	// delays
	f32 d0[2];
	f32 d1[2];
	f32 d2[2];
	f32 d3[2];
	f32 d4[2];
	f32 d5[2];
	f32 d6[2];
	f32 d7[2];
	f32 d8[2];
	f32 d9[2];
	f32 d10[2];
	f64 d11[2];
	f32 *d12[2];
	f64 d13[2];
	f32 *d14[2];

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	u64 d4_mask;
	u64 d5_mask;
	u64 d6_mask;
	u64 d7_mask;
	u64 d8_mask;
	u64 d9_mask;
	u64 d10_mask;
	u64 d11_mask;
	u64 d12_wrpos;
	u64 d12_mask;
	u64 d13_mask;
	u64 d14_wrpos;
	u64 d14_mask;
	// parameter groups: cached source versions
	u32 pgv1[2];
	u32 pgv2[2];
	u8 pg_first;

} u_rotary_v1;

u_rotary_v1* u_rotary_v1_alloc(int32_t maxBlock) {
	u_rotary_v1* p = (u_rotary_v1*)calloc(1, sizeof(u_rotary_v1));
	p->funs = u_rotary_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk14 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt22 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt27 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt59 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt114 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt225 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt226 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt317 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt318 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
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
	p->rc5_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc5_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc5_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc5_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_rotary_v1_free(u_rotary_v1* p) {
	tzpl_SErr u_rotary_v1_uninit(u_rotary_v1* p);
	u_rotary_v1_uninit(p);
	free(p->bin1);
	free(p->bk14);
	free(p->bt22);
	free(p->bt27);
	free(p->bt59);
	free(p->bt114);
	free(p->bt225);
	free(p->bt226);
	free(p->bt317);
	free(p->bt318);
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
	free(p->rc5_x);
	free(p->rc5_a);
	free(p->rc5_b);
	free(p->rc5_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_rotary_v1_gather(u_rotary_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
}

static inline void u_rotary_v1_scatter(u_rotary_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_rotary_v1_init(u_rotary_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;

	// LOOP  1 [] Init 1
	f32 v3 = (f32)(p->fs); // 2 FanOut
	p->v11 = std::pow(0.01f, (3.75f / v3)); // 3 Rate
	f32 v29 = (f32)(p->sd); // 11 FanOut
	f32 v31 = (5026.5483f * v29); // 12 FanOut
	f32 v33 = std::cos(v31); // 13 FanOut
	f32 v39 = (1.0f - v33); // 14 FanOut
	f32 v37 = ((std::sin(v31) * 1.4142135f) * 0.5f); // 15 FanOut
	f32 v51 = (1.0f / (1.0f + v37)); // 16 FanOut
	p->v53 = (v39 * v51); // 17 Rate
	p->v55 = ((-2.0f * v33) * v51); // 19 Rate
	p->v52 = ((v39 * 0.5f) * v51); // 20 Rate
	p->v54 = ((v39 * 0.5f) * v51); // 23 Rate
	p->v56 = ((1.0f - v37) * v51); // 24 Rate
	f32 v85 = (5026.5483f * v29); // 29 FanOut
	f32 v87 = std::cos(v85); // 30 FanOut
	f32 v93 = (1.0f + v87); // 31 FanOut
	f32 v91 = ((std::sin(v85) * 1.4142135f) * 0.5f); // 32 FanOut
	f32 v106 = (1.0f / (1.0f + v91)); // 33 FanOut
	p->v108 = (-v93 * v106); // 34 Rate
	p->v110 = ((-2.0f * v87) * v106); // 35 Rate
	p->v107 = ((v93 * 0.5f) * v106); // 36 Rate
	p->v109 = ((v93 * 0.5f) * v106); // 39 Rate
	p->v111 = ((1.0f - v91) * v106); // 40 Rate
	p->v141 = f64(v29); // 46 Rate
	p->v156 = (0.0009f * v3); // 49 Rate
	p->v248 = (0.0004f * v3); // 56 Rate

	p->d12_wrpos = 0;
	u64 d12_size = nextPowerOfTwo(4+u64(ceil((0.004f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d12_mask = d12_size - 1;
	p->d12[0] = (f32*)calloc(d12_size, sizeof(f32));
	p->d12[1] = (f32*)calloc(d12_size, sizeof(f32));
	p->d14_wrpos = 0;
	u64 d14_size = nextPowerOfTwo(4+u64(ceil((0.003f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d14_mask = d14_size - 1;
	p->d14[0] = (f32*)calloc(d14_size, sizeof(f32));
	p->d14[1] = (f32*)calloc(d14_size, sizeof(f32));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_rotary_v1_uninit(u_rotary_v1* p) {
	free(p->d12[0]); p->d12[0] = nullptr;
	free(p->d12[1]); p->d12[1] = nullptr;
	free(p->d14[0]); p->d14[0] = nullptr;
	free(p->d14[1]); p->d14[1] = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_rotary_v1_reset(u_rotary_v1* p) {
	u_rotary_v1_uninit(p);
	u_rotary_v1_init(p);
	return tzpl_errNone;
}

void u_rotary_v1_process(u_rotary_v1* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd2});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv14 = p->bk14;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv14 = r_bv14 + (bi) * pgS0 * 4;

		// LOOP  0 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv14[i] = -in1[i]; // 4 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv14 = p->bk14;
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv14 = r_bv14 + (bi) * pgS0 * 4;

		// LOOP  0 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv14[i] = -in1[i]; // 4 Rate
		}

	}
	{ // recurrence 3: block state space (2 states, 1 in, 1 out, 2 chans)
	if (false) {
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_v59 = p->bt59;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v59 = r_v59 + (bi);

		// LOOP  5 [1] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v59[(i) * mb] = ((p->v52 * r_in0[i][bi]) + p->d3[i]); // 21 FanOut
			p->d3[i] = (((p->v53 * r_in0[i][bi]) - (p->v55 * v59[(i) * mb])) + p->d4[i]); // 22
			p->d4[i] = ((p->v54 * r_in0[i][bi]) - (p->v56 * v59[(i) * mb])); // 25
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
			W n0 = W(((((p->v53) * x[0]) - ((p->v55) * (((p->v52) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((p->v54) * x[0]) - ((p->v56) * (((p->v52) * x[0]) + s[0]))));
			y[0] = W((((p->v52) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
			};
			if (rebuild) p->ss3[c] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
			f32 s[2] = {p->d3[c], p->d4[c]};
			f32 const* xin[1] = {(f32*)p->ins[0].chans[c] + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt59 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss3[c], step, s, xin, xinc, yout, yinc, n);
			p->d3[c] = s[0];
			p->d4[c] = s[1];
		}
		p->ssv3 = 1;
	}
	}
	}
	{ // recurrence 5: block state space (2 states, 1 in, 1 out, 2 chans)
	if (false) {
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_v114 = p->bt114;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v114 = r_v114 + (bi);

		// LOOP  7 [1 5] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v114[(i) * mb] = ((p->v107 * r_in0[i][bi]) + p->d7[i]); // 37 FanOut
			p->d7[i] = (((p->v108 * r_in0[i][bi]) - (p->v110 * v114[(i) * mb])) + p->d8[i]); // 38
			p->d8[i] = ((p->v109 * r_in0[i][bi]) - (p->v111 * v114[(i) * mb])); // 41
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
			W n0 = W(((((p->v108) * x[0]) - ((p->v110) * (((p->v107) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((p->v109) * x[0]) - ((p->v111) * (((p->v107) * x[0]) + s[0]))));
			y[0] = W((((p->v107) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
			};
			if (rebuild) p->ss5[c] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
			f32 s[2] = {p->d7[c], p->d8[c]};
			f32 const* xin[1] = {(f32*)p->ins[0].chans[c] + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt114 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss5[c], step, s, xin, xinc, yout, yinc, n);
			p->d7[c] = s[0];
			p->d8[c] = s[1];
		}
		p->ssv5 = 1;
	}
	}
	}
	{
	alignas(32) f32 l_d0[2]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	alignas(32) f32 l_d1[2]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	alignas(32) f32 l_d2[2]; std::memcpy(l_d2, p->d2, sizeof l_d2);
	alignas(32) f32 l_d5[2]; std::memcpy(l_d5, p->d5, sizeof l_d5);
	alignas(32) f32 l_d6[2]; std::memcpy(l_d6, p->d6, sizeof l_d6);
	alignas(32) f32 l_d9[2]; std::memcpy(l_d9, p->d9, sizeof l_d9);
	alignas(32) f32 l_d10[2]; std::memcpy(l_d10, p->d10, sizeof l_d10);
	alignas(32) f64 l_d11[2]; std::memcpy(l_d11, p->d11, sizeof l_d11);
	alignas(32) f64 l_d13[2]; std::memcpy(l_d13, p->d13, sizeof l_d13);
	auto const l_v11 = p->v11;
	auto const l_v156 = p->v156;
	auto const l_v248 = p->v248;
	auto const l_v52 = p->v52;
	auto const l_v53 = p->v53;
	auto const l_v55 = p->v55;
	auto const l_v54 = p->v54;
	auto const l_v56 = p->v56;
	auto const l_v141 = p->v141;
	auto const l_v107 = p->v107;
	auto const l_v108 = p->v108;
	auto const l_v110 = p->v110;
	auto const l_v109 = p->v109;
	auto const l_v111 = p->v111;
	{
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_v22 = p->bt22;
	f32* __restrict r_v27 = p->bt27;
	f32* __restrict r_v59 = p->bt59;
	f32* __restrict r_v114 = p->bt114;
	f32* __restrict r_v225 = p->bt225;
	f32* __restrict r_v226 = p->bt226;
	f32* __restrict r_v317 = p->bt317;
	f32* __restrict r_v318 = p->bt318;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv14 = r_bv14 + (bi) * pgS0 * 4;
		f32* v22 = r_v22 + (bi);
		f32* v27 = r_v27 + (bi);
		f32* v59 = r_v59 + (bi);
		f32* v114 = r_v114 + (bi);
		f32* v225 = r_v225 + (bi) * 4;
		f32* v226 = r_v226 + (bi) * 4;
		f32* v317 = r_v317 + (bi) * 4;
		f32* v318 = r_v318 + (bi) * 4;

		// LOOP  2 [0 1] Audio 2
	f32 v17[2];
	f64 v138[2];
	f64 v230[2];

		for (usize i = 0; i < 2; ++i) {
			v17[i] = (in1[i] + (l_v11 * (bv14[i] + l_d0[i]))); // 5 FanOut
			l_d0[i] = v17[i]; // 6
			v138[i] = l_d11[i]; // 45 FanOut
			f32 v148 = f32(v138[i]); // 50 FanOut
			f32 v171 = (v148 + 0.25f); // 61 FanOut
			f32 v187 = (tzpl_delay_cubic_z(p->d12[i], p->d12_wrpos, p->d12_mask, (2.0f + (l_v156 * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * v148)))))))) * (0.55f + (0.45f * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * (v171 - std::floor(v171)))))))))); // 62 FanOut
			v230[i] = l_d13[i]; // 53 FanOut
			f32 v240 = f32(v230[i]); // 57 FanOut
			f32 v263 = (v240 + 0.25f); // 69 FanOut
			f32 v279 = (tzpl_delay_cubic_z(p->d14[i], p->d14_wrpos, p->d14_mask, (2.0f + (l_v248 * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * v240)))))))) * (0.8f + (0.2f * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * (v263 - std::floor(v263)))))))))); // 70 FanOut
			f32 v192 = (tzpl_sinpi((2.0f * v148)) * 0.85f); // 63 FanOut
			f32 v196 = (0.5f + (0.5f * v192)); // 64 FanOut
			v225[i] = (v187 * (1.0f + (v196 * (-0.003064942f + (v196 * (-1.1656365f + (0.1687015f * v192))))))); // 65 Temp
			f32 v198 = (1.0f - v196); // 66 FanOut
			v226[i] = (v187 * (1.0f + (v198 * (-0.003064942f + (v198 * (-1.3343381f + (v198 * 0.337403f))))))); // 67 Temp
			f32 v284 = (tzpl_sinpi((2.0f * v240)) * 0.4f); // 71 FanOut
			f32 v288 = (0.5f + (0.5f * v284)); // 72 FanOut
			v317[i] = (v279 * (1.0f + (v288 * (-0.003064942f + (v288 * (-1.1656365f + (0.1687015f * v284))))))); // 73 Temp
			f32 v290 = (1.0f - v288); // 74 FanOut
			v318[i] = (v279 * (1.0f + (v290 * (-0.003064942f + (v290 * (-1.3343381f + (v290 * 0.337403f))))))); // 75 Temp
		}


		// LOOP  3 [1 2] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v22[(i) * mb] = (v17[i] + (l_v11 * (l_d1[i] - v17[i]))); // 7 FanOut
			l_d1[i] = v22[(i) * mb]; // 8
		}


		// LOOP  4 [1 3] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v27[(i) * mb] = (v22[(i) * mb] + (l_v11 * (l_d2[i] - v22[(i) * mb]))); // 9 FanOut
			l_d2[i] = v27[(i) * mb]; // 10
		}


		// LOOP  6 [1 2 4 5] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v72 = ((l_v52 * v59[(i) * mb]) + l_d5[i]); // 26 FanOut
			l_d5[i] = (((l_v53 * v59[(i) * mb]) - (l_v55 * v72)) + l_d6[i]); // 27
			l_d6[i] = ((l_v54 * v59[(i) * mb]) - (l_v56 * v72)); // 28
			f64 v143 = (v138[i] + (f64(v27[(i) * mb]) * l_v141)); // 47 FanOut
			l_d11[i] = (v143 - std::floor(v143)); // 48
			f64 v235 = (v230[i] + (f64((v27[(i) * mb] * 0.87f)) * l_v141)); // 54 FanOut
			l_d13[i] = (v235 - std::floor(v235)); // 55
			p->d14[i][p->d14_wrpos & p->d14_mask] = v72; // 59
		}


		// LOOP  8 [1 2 7] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v127 = ((l_v107 * v114[(i) * mb]) + l_d9[i]); // 42 FanOut
			l_d9[i] = (((l_v108 * v114[(i) * mb]) - (l_v110 * v127)) + l_d10[i]); // 43
			l_d10[i] = ((l_v109 * v114[(i) * mb]) - (l_v111 * v127)); // 44
			p->d12[i][p->d12_wrpos & p->d12_mask] = v127; // 52
		}

		++p->d12_wrpos;
		++p->d14_wrpos;
	}
	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	std::memcpy(p->d2, l_d2, sizeof l_d2);
	std::memcpy(p->d5, l_d5, sizeof l_d5);
	std::memcpy(p->d6, l_d6, sizeof l_d6);
	std::memcpy(p->d9, l_d9, sizeof l_d9);
	std::memcpy(p->d10, l_d10, sizeof l_d10);
	std::memcpy(p->d11, l_d11, sizeof l_d11);
	std::memcpy(p->d13, l_d13, sizeof l_d13);
	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_in2 = (f32* const*)p->ins[2].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v225 = p->bt225;
	f32* __restrict r_v226 = p->bt226;
	f32* __restrict r_v317 = p->bt317;
	f32* __restrict r_v318 = p->bt318;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v225 = r_v225 + (bi) * 4;
		f32* v226 = r_v226 + (bi) * 4;
		f32* v317 = r_v317 + (bi) * 4;
		f32* v318 = r_v318 + (bi) * 4;

		// LOOP 10 [2] Audio 4
	f32 v227[4];

		memcpy(v227 + 0, v225, 2 * sizeof(f32));
		memcpy(v227 + 2, v226, 2 * sizeof(f32));

		// LOOP 11 [2] Audio 4
	f32 v319[4];

		memcpy(v319 + 0, v317, 2 * sizeof(f32));
		memcpy(v319 + 2, v318, 2 * sizeof(f32));

		// LOOP 12 [5 9 10 11] Audio 4
		// SIMD 4x
		{ f32x4 _o = (f32x4{r_in0[0][bi], r_in0[1][bi], r_in0[0][bi], r_in0[1][bi]} + (f32x4{r_in2[0][bi], r_in2[1][bi], r_in2[0][bi], r_in2[1][bi]} * ((*(f32x4*)(&v227[0]) + *(f32x4*)(&v319[0])) - f32x4{r_in0[0][bi], r_in0[1][bi], r_in0[0][bi], r_in0[1][bi]}))); r_out0[0][bi] = _o[0]; r_out0[1][bi] = _o[1]; r_out0[2][bi] = _o[2]; r_out0[3][bi] = _o[3]; }; // 77 Sink outlet

	}
	}
	u_rotary_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_rotary_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_rotary_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_rotary_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_rotary_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_rotary_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_rotary_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_rotary_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_rotary_v1";
	def.funs = u_rotary_v1_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"speed", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 1000.0, 0.7, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"m", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 4}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_rotary_1

// ---- the general body: any other arguments
namespace tzplv_u_rotary_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_rotary_g_funs;

typedef struct u_rotary_g {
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
	f32* bout0;

	// instance variables
	f32 v11;
	f32 v53;
	f32 v55;
	f32 v52;
	f32 v54;
	f32 v56;
	f32 v108;
	f32 v110;
	f32 v107;
	f32 v109;
	f32 v111;
	f64 v141;
	f32 v156;
	f32 v248;

	// block buffers (maxBlock rows)
	f32* bk14;
	f32* bt225;
	f32* bt226;
	f32* bt317;
	f32* bt318;

	// delays
	f32* d0;
	f32* d1;
	f32* d2;
	f32* d3;
	f32* d4;
	f32* d5;
	f32* d6;
	f32* d7;
	f32* d8;
	f32* d9;
	f32* d10;
	f64* d11;
	f32** d12;
	f64* d13;
	f32** d14;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	u64 d4_mask;
	u64 d5_mask;
	u64 d6_mask;
	u64 d7_mask;
	u64 d8_mask;
	u64 d9_mask;
	u64 d10_mask;
	u64 d11_mask;
	u64 d12_wrpos;
	u64 d12_mask;
	u64 d13_mask;
	u64 d14_wrpos;
	u64 d14_mask;
	// parameter groups: cached source versions
	u32* pgv1;
	u32* pgv2;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans
	i32 nd1, nd1p; // 2*chans
	f32* s_v227;
	f32* s_v319;
	int* bm0; // chans -> 2*chans

} u_rotary_g;

static void u_rotary_g_release(u_rotary_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bout0);
	free(p->bk14);
	free(p->bt225);
	free(p->bt226);
	free(p->bt317);
	free(p->bt318);
	free(p->d0);
	free(p->d1);
	free(p->d2);
	free(p->d3);
	free(p->d4);
	free(p->d5);
	free(p->d6);
	free(p->d7);
	free(p->d8);
	free(p->d9);
	free(p->d10);
	free(p->d11);
	free(p->d12);
	free(p->d13);
	free(p->d14);
	free(p->pgv1);
	free(p->pgv2);
	free(p->s_v227);
	free(p->s_v319);
	free(p->bm0);
	free(p);
}

u_rotary_g* u_rotary_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_rotary_g* p = (u_rotary_g*)calloc(1, sizeof(u_rotary_g));
	if (!p) return nullptr;
	p->funs = u_rotary_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	p->nd1 = (i32)(2 * a[0]); p->nd1p = (p->nd1 + 3) & ~3; // 2*chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bk14 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bt225 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bt226 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bt317 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bt318 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->d2 = (decltype(p->d2))voice_calloc((size_t)(p->nd0p), sizeof(*p->d2))) != nullptr;
	ok &= (p->d3 = (decltype(p->d3))voice_calloc((size_t)(p->nd0p), sizeof(*p->d3))) != nullptr;
	ok &= (p->d4 = (decltype(p->d4))voice_calloc((size_t)(p->nd0p), sizeof(*p->d4))) != nullptr;
	ok &= (p->d5 = (decltype(p->d5))voice_calloc((size_t)(p->nd0p), sizeof(*p->d5))) != nullptr;
	ok &= (p->d6 = (decltype(p->d6))voice_calloc((size_t)(p->nd0p), sizeof(*p->d6))) != nullptr;
	ok &= (p->d7 = (decltype(p->d7))voice_calloc((size_t)(p->nd0p), sizeof(*p->d7))) != nullptr;
	ok &= (p->d8 = (decltype(p->d8))voice_calloc((size_t)(p->nd0p), sizeof(*p->d8))) != nullptr;
	ok &= (p->d9 = (decltype(p->d9))voice_calloc((size_t)(p->nd0p), sizeof(*p->d9))) != nullptr;
	ok &= (p->d10 = (decltype(p->d10))voice_calloc((size_t)(p->nd0p), sizeof(*p->d10))) != nullptr;
	ok &= (p->d11 = (decltype(p->d11))voice_calloc((size_t)(p->nd0p), sizeof(*p->d11))) != nullptr;
	ok &= (p->d12 = (decltype(p->d12))voice_calloc((size_t)(p->nd0p), sizeof(*p->d12))) != nullptr;
	ok &= (p->d13 = (decltype(p->d13))voice_calloc((size_t)(p->nd0p), sizeof(*p->d13))) != nullptr;
	ok &= (p->d14 = (decltype(p->d14))voice_calloc((size_t)(p->nd0p), sizeof(*p->d14))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv2))) != nullptr;
	ok &= (p->s_v227 = (decltype(p->s_v227))voice_calloc((size_t)(p->nd1p), sizeof(*p->s_v227))) != nullptr;
	ok &= (p->s_v319 = (decltype(p->s_v319))voice_calloc((size_t)(p->nd1p), sizeof(*p->s_v319))) != nullptr;
	ok &= (p->bm0 = (decltype(p->bm0))voice_calloc((size_t)(p->nd1p), sizeof(*p->bm0))) != nullptr;
	if (!ok) { u_rotary_g_release(p); return nullptr; }
	{ const int sd[4] = {1, 1, 1, p->nd0}; const int dd[4] = {1, 1, 1, p->nd1}; broadcast_map(p->bm0, sd, dd, p->nd1); }
	return p;
}

u_rotary_g* u_rotary_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_rotary_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_rotary_g_free(u_rotary_g* p) {
	tzpl_SErr u_rotary_g_uninit(u_rotary_g* p);
	u_rotary_g_uninit(p);
	u_rotary_g_release(p);
	return tzpl_errNone;
}

static inline void u_rotary_g_gather(u_rotary_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
}

static inline void u_rotary_g_scatter(u_rotary_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd1, p->nd1p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_rotary_g_init(u_rotary_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;

	// LOOP  1 [] Init 1
	f32 v3 = (f32)(p->fs); // 2 FanOut
	p->v11 = std::pow(0.01f, (3.75f / v3)); // 3 Rate
	f32 v29 = (f32)(p->sd); // 11 FanOut
	f32 v31 = (5026.5483f * v29); // 12 FanOut
	f32 v33 = std::cos(v31); // 13 FanOut
	f32 v39 = (1.0f - v33); // 14 FanOut
	f32 v37 = ((std::sin(v31) * 1.4142135f) * 0.5f); // 15 FanOut
	f32 v51 = (1.0f / (1.0f + v37)); // 16 FanOut
	p->v53 = (v39 * v51); // 17 Rate
	p->v55 = ((-2.0f * v33) * v51); // 19 Rate
	p->v52 = ((v39 * 0.5f) * v51); // 20 Rate
	p->v54 = ((v39 * 0.5f) * v51); // 23 Rate
	p->v56 = ((1.0f - v37) * v51); // 24 Rate
	f32 v85 = (5026.5483f * v29); // 29 FanOut
	f32 v87 = std::cos(v85); // 30 FanOut
	f32 v93 = (1.0f + v87); // 31 FanOut
	f32 v91 = ((std::sin(v85) * 1.4142135f) * 0.5f); // 32 FanOut
	f32 v106 = (1.0f / (1.0f + v91)); // 33 FanOut
	p->v108 = (-v93 * v106); // 34 Rate
	p->v110 = ((-2.0f * v87) * v106); // 35 Rate
	p->v107 = ((v93 * 0.5f) * v106); // 36 Rate
	p->v109 = ((v93 * 0.5f) * v106); // 39 Rate
	p->v111 = ((1.0f - v91) * v106); // 40 Rate
	p->v141 = f64(v29); // 46 Rate
	p->v156 = (0.0009f * v3); // 49 Rate
	p->v248 = (0.0004f * v3); // 56 Rate

	p->d12_wrpos = 0;
	u64 d12_size = nextPowerOfTwo(4+u64(ceil((0.004f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d12_mask = d12_size - 1;
	for (int c = 0; c < p->nd0p; ++c) p->d12[c] = c <= p->nd0 ? (f32*)calloc(d12_size, sizeof(f32)) : p->d12[p->nd0];
	p->d14_wrpos = 0;
	u64 d14_size = nextPowerOfTwo(4+u64(ceil((0.003f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d14_mask = d14_size - 1;
	for (int c = 0; c < p->nd0p; ++c) p->d14[c] = c <= p->nd0 ? (f32*)calloc(d14_size, sizeof(f32)) : p->d14[p->nd0];
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_rotary_g_uninit(u_rotary_g* p) {
	for (int c = 0; c < p->nd0p; ++c) { if (c <= p->nd0) free(p->d12[c]); p->d12[c] = nullptr; }
	for (int c = 0; c < p->nd0p; ++c) { if (c <= p->nd0) free(p->d14[c]); p->d14[c] = nullptr; }
	return tzpl_errNone;
}

tzpl_SErr u_rotary_g_reset(u_rotary_g* p) {
	u_rotary_g_uninit(p);
	u_rotary_g_init(p);
	return tzpl_errNone;
}

void u_rotary_g_process(u_rotary_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd2});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv14 = p->bk14;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv14 = r_bv14 + (bi) * pgS0 * p->nd0p;

		// LOOP  0 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv14[i]) = -*(f32x4*)(&in1[i]); // 4 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv14 = p->bk14;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv14 = r_bv14 + (bi) * pgS0 * p->nd0p;

		// LOOP  0 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv14[i]) = -*(f32x4*)(&in1[i]); // 4 Rate
		}

	}
	{
	auto const l_v11 = p->v11;
	auto const l_v52 = p->v52;
	auto const l_v53 = p->v53;
	auto const l_v55 = p->v55;
	auto const l_v54 = p->v54;
	auto const l_v56 = p->v56;
	auto const l_v107 = p->v107;
	auto const l_v108 = p->v108;
	auto const l_v110 = p->v110;
	auto const l_v109 = p->v109;
	auto const l_v111 = p->v111;
	auto const l_v141 = p->v141;
	auto const l_v156 = p->v156;
	auto const l_v248 = p->v248;
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_v225 = p->bt225;
	f32* __restrict r_v226 = p->bt226;
	f32* __restrict r_v317 = p->bt317;
	f32* __restrict r_v318 = p->bt318;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv14 = r_bv14 + (bi) * pgS0 * p->nd0p;
		f32* v225 = r_v225 + (bi) * p->nd0p;
		f32* v226 = r_v226 + (bi) * p->nd0p;
		f32* v317 = r_v317 + (bi) * p->nd0p;
		f32* v318 = r_v318 + (bi) * p->nd0p;

		// LOOP  2 [0 1] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f32x4 v17 = (*(f32x4*)(&in1[i]) + ((f32x4)(l_v11) * (*(f32x4*)(&bv14[i]) + *(f32x4*)(&p->d0[i])))); // 5 FanOut
			*(f32x4*)(&p->d0[i]) = v17; // 6 DelayWrite
			f32x4 v22 = (v17 + ((f32x4)(l_v11) * (*(f32x4*)(&p->d1[i]) - v17))); // 7 FanOut
			*(f32x4*)(&p->d1[i]) = v22; // 8 DelayWrite
			f32x4 v27 = (v22 + ((f32x4)(l_v11) * (*(f32x4*)(&p->d2[i]) - v22))); // 9 FanOut
			*(f32x4*)(&p->d2[i]) = v27; // 10 DelayWrite
			f32x4 v59 = (((f32x4)(l_v52) * *(f32x4*)(&in0[i])) + *(f32x4*)(&p->d3[i])); // 21 FanOut
			*(f32x4*)(&p->d3[i]) = ((((f32x4)(l_v53) * *(f32x4*)(&in0[i])) - ((f32x4)(l_v55) * v59)) + *(f32x4*)(&p->d4[i])); // 22 DelayWrite
			*(f32x4*)(&p->d4[i]) = (((f32x4)(l_v54) * *(f32x4*)(&in0[i])) - ((f32x4)(l_v56) * v59)); // 25 DelayWrite
			f32x4 v72 = (((f32x4)(l_v52) * v59) + *(f32x4*)(&p->d5[i])); // 26 FanOut
			*(f32x4*)(&p->d5[i]) = ((((f32x4)(l_v53) * v59) - ((f32x4)(l_v55) * v72)) + *(f32x4*)(&p->d6[i])); // 27 DelayWrite
			*(f32x4*)(&p->d6[i]) = (((f32x4)(l_v54) * v59) - ((f32x4)(l_v56) * v72)); // 28 DelayWrite
			f32x4 v114 = (((f32x4)(l_v107) * *(f32x4*)(&in0[i])) + *(f32x4*)(&p->d7[i])); // 37 FanOut
			*(f32x4*)(&p->d7[i]) = ((((f32x4)(l_v108) * *(f32x4*)(&in0[i])) - ((f32x4)(l_v110) * v114)) + *(f32x4*)(&p->d8[i])); // 38 DelayWrite
			*(f32x4*)(&p->d8[i]) = (((f32x4)(l_v109) * *(f32x4*)(&in0[i])) - ((f32x4)(l_v111) * v114)); // 41 DelayWrite
			f32x4 v127 = (((f32x4)(l_v107) * v114) + *(f32x4*)(&p->d9[i])); // 42 FanOut
			*(f32x4*)(&p->d9[i]) = ((((f32x4)(l_v108) * v114) - ((f32x4)(l_v110) * v127)) + *(f32x4*)(&p->d10[i])); // 43 DelayWrite
			*(f32x4*)(&p->d10[i]) = (((f32x4)(l_v109) * v114) - ((f32x4)(l_v111) * v127)); // 44 DelayWrite
			f64x4 v138 = *(f64x4*)(&p->d11[i]); // 45 FanOut
			f64x4 v143 = (v138 + (convert<f64>(v27) * (f64x4)(l_v141))); // 47 FanOut
			*(f64x4*)(&p->d11[i]) = (v143 - floor(v143)); // 48 DelayWrite
			f32x4 v148 = convert<f32>(v138); // 50 FanOut
			f32x4 v171 = (v148 + (f32x4)(0.25f)); // 61 FanOut
			f32x4 v187 = ([&]() -> f32x4 { auto _off = ((f32x4)(2.0f) + ((f32x4)(l_v156) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * v148))))))); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d12[i][(p->d12_wrpos - _di0 + 1) & p->d12_mask], p->d12[i + 1][(p->d12_wrpos - _di1 + 1) & p->d12_mask], p->d12[i + 2][(p->d12_wrpos - _di2 + 1) & p->d12_mask], p->d12[i + 3][(p->d12_wrpos - _di3 + 1) & p->d12_mask]}; f32x4 _s1 = f32x4{p->d12[i][(p->d12_wrpos - _di0) & p->d12_mask], p->d12[i + 1][(p->d12_wrpos - _di1) & p->d12_mask], p->d12[i + 2][(p->d12_wrpos - _di2) & p->d12_mask], p->d12[i + 3][(p->d12_wrpos - _di3) & p->d12_mask]}; f32x4 _s2 = f32x4{p->d12[i][(p->d12_wrpos - _di0 - 1) & p->d12_mask], p->d12[i + 1][(p->d12_wrpos - _di1 - 1) & p->d12_mask], p->d12[i + 2][(p->d12_wrpos - _di2 - 1) & p->d12_mask], p->d12[i + 3][(p->d12_wrpos - _di3 - 1) & p->d12_mask]}; f32x4 _s3 = f32x4{p->d12[i][(p->d12_wrpos - _di0 - 2) & p->d12_mask], p->d12[i + 1][(p->d12_wrpos - _di1 - 2) & p->d12_mask], p->d12[i + 2][(p->d12_wrpos - _di2 - 2) & p->d12_mask], p->d12[i + 3][(p->d12_wrpos - _di3 - 2) & p->d12_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d12_wrpos < _di0 + 2) _r[0] = 0; if (p->d12_wrpos < _di1 + 2) _r[1] = 0; if (p->d12_wrpos < _di2 + 2) _r[2] = 0; if (p->d12_wrpos < _di3 + 2) _r[3] = 0; return _r; }() * ((f32x4)(0.55f) + ((f32x4)(0.45f) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * (v171 - floor(v171)))))))))); // 62 FanOut
			f32x4 _dw12 = v127; // 52 DelayWrite
			p->d12[i + 0][p->d12_wrpos & p->d12_mask] = _dw12[0];
			p->d12[i + 1][p->d12_wrpos & p->d12_mask] = _dw12[1];
			p->d12[i + 2][p->d12_wrpos & p->d12_mask] = _dw12[2];
			p->d12[i + 3][p->d12_wrpos & p->d12_mask] = _dw12[3];
			f64x4 v230 = *(f64x4*)(&p->d13[i]); // 53 FanOut
			f64x4 v235 = (v230 + (convert<f64>((v27 * (f32x4)(0.87f))) * (f64x4)(l_v141))); // 54 FanOut
			*(f64x4*)(&p->d13[i]) = (v235 - floor(v235)); // 55 DelayWrite
			f32x4 v240 = convert<f32>(v230); // 57 FanOut
			f32x4 v263 = (v240 + (f32x4)(0.25f)); // 69 FanOut
			f32x4 v279 = ([&]() -> f32x4 { auto _off = ((f32x4)(2.0f) + ((f32x4)(l_v248) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * v240))))))); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d14[i][(p->d14_wrpos - _di0 + 1) & p->d14_mask], p->d14[i + 1][(p->d14_wrpos - _di1 + 1) & p->d14_mask], p->d14[i + 2][(p->d14_wrpos - _di2 + 1) & p->d14_mask], p->d14[i + 3][(p->d14_wrpos - _di3 + 1) & p->d14_mask]}; f32x4 _s1 = f32x4{p->d14[i][(p->d14_wrpos - _di0) & p->d14_mask], p->d14[i + 1][(p->d14_wrpos - _di1) & p->d14_mask], p->d14[i + 2][(p->d14_wrpos - _di2) & p->d14_mask], p->d14[i + 3][(p->d14_wrpos - _di3) & p->d14_mask]}; f32x4 _s2 = f32x4{p->d14[i][(p->d14_wrpos - _di0 - 1) & p->d14_mask], p->d14[i + 1][(p->d14_wrpos - _di1 - 1) & p->d14_mask], p->d14[i + 2][(p->d14_wrpos - _di2 - 1) & p->d14_mask], p->d14[i + 3][(p->d14_wrpos - _di3 - 1) & p->d14_mask]}; f32x4 _s3 = f32x4{p->d14[i][(p->d14_wrpos - _di0 - 2) & p->d14_mask], p->d14[i + 1][(p->d14_wrpos - _di1 - 2) & p->d14_mask], p->d14[i + 2][(p->d14_wrpos - _di2 - 2) & p->d14_mask], p->d14[i + 3][(p->d14_wrpos - _di3 - 2) & p->d14_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d14_wrpos < _di0 + 2) _r[0] = 0; if (p->d14_wrpos < _di1 + 2) _r[1] = 0; if (p->d14_wrpos < _di2 + 2) _r[2] = 0; if (p->d14_wrpos < _di3 + 2) _r[3] = 0; return _r; }() * ((f32x4)(0.8f) + ((f32x4)(0.2f) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * (v263 - floor(v263)))))))))); // 70 FanOut
			f32x4 _dw14 = v72; // 59 DelayWrite
			p->d14[i + 0][p->d14_wrpos & p->d14_mask] = _dw14[0];
			p->d14[i + 1][p->d14_wrpos & p->d14_mask] = _dw14[1];
			p->d14[i + 2][p->d14_wrpos & p->d14_mask] = _dw14[2];
			p->d14[i + 3][p->d14_wrpos & p->d14_mask] = _dw14[3];
			f32x4 v192 = (sinpi(((f32x4)(2.0f) * v148)) * (f32x4)(0.85f)); // 63 FanOut
			f32x4 v196 = ((f32x4)(0.5f) + ((f32x4)(0.5f) * v192)); // 64 FanOut
			*(f32x4*)(&v225[i]) = (v187 * ((f32x4)(1.0f) + (v196 * ((f32x4)(-0.003064942f) + (v196 * ((f32x4)(-1.1656365f) + ((f32x4)(0.1687015f) * v192))))))); // 65 Temp
			f32x4 v198 = ((f32x4)(1.0f) - v196); // 66 FanOut
			*(f32x4*)(&v226[i]) = (v187 * ((f32x4)(1.0f) + (v198 * ((f32x4)(-0.003064942f) + (v198 * ((f32x4)(-1.3343381f) + (v198 * (f32x4)(0.337403f)))))))); // 67 Temp
			f32x4 v284 = (sinpi(((f32x4)(2.0f) * v240)) * (f32x4)(0.4f)); // 71 FanOut
			f32x4 v288 = ((f32x4)(0.5f) + ((f32x4)(0.5f) * v284)); // 72 FanOut
			*(f32x4*)(&v317[i]) = (v279 * ((f32x4)(1.0f) + (v288 * ((f32x4)(-0.003064942f) + (v288 * ((f32x4)(-1.1656365f) + ((f32x4)(0.1687015f) * v284))))))); // 73 Temp
			f32x4 v290 = ((f32x4)(1.0f) - v288); // 74 FanOut
			*(f32x4*)(&v318[i]) = (v279 * ((f32x4)(1.0f) + (v290 * ((f32x4)(-0.003064942f) + (v290 * ((f32x4)(-1.3343381f) + (v290 * (f32x4)(0.337403f)))))))); // 75 Temp
		}

		++p->d12_wrpos;
		++p->d14_wrpos;
	}
	}
	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_v225 = p->bt225;
	f32* __restrict r_v226 = p->bt226;
	f32* __restrict r_v317 = p->bt317;
	f32* __restrict r_v318 = p->bt318;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd1p;
		f32* v225 = r_v225 + (bi) * p->nd0p;
		f32* v226 = r_v226 + (bi) * p->nd0p;
		f32* v317 = r_v317 + (bi) * p->nd0p;
		f32* v318 = r_v318 + (bi) * p->nd0p;

		// LOOP  4 [2] Audio 2*chans
	f32* v227 = p->s_v227;

		{ usize _off = 0;
		for (usize _o = 0; _o < 1; ++_o) memcpy(v227 + _o * (usize)p->nd1 + _off, v225 + _o * (usize)p->nd0, (size_t)(usize)p->nd0 * sizeof(f32));
		_off += (usize)p->nd0;
		for (usize _o = 0; _o < 1; ++_o) memcpy(v227 + _o * (usize)p->nd1 + _off, v226 + _o * (usize)p->nd0, (size_t)(usize)p->nd0 * sizeof(f32));
		_off += (usize)p->nd0;
		}

		// LOOP  5 [2] Audio 2*chans
	f32* v319 = p->s_v319;

		{ usize _off = 0;
		for (usize _o = 0; _o < 1; ++_o) memcpy(v319 + _o * (usize)p->nd1 + _off, v317 + _o * (usize)p->nd0, (size_t)(usize)p->nd0 * sizeof(f32));
		_off += (usize)p->nd0;
		for (usize _o = 0; _o < 1; ++_o) memcpy(v319 + _o * (usize)p->nd1 + _off, v318 + _o * (usize)p->nd0, (size_t)(usize)p->nd0 * sizeof(f32));
		_off += (usize)p->nd0;
		}

		// LOOP  6 [2 3 4 5] Audio 2*chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd1p; i += 4) {
			*(f32x4*)&out0[i] = (f32x4{in0[p->bm0[i]], in0[p->bm0[i + 1]], in0[p->bm0[i + 2]], in0[p->bm0[i + 3]]} + (f32x4{in2[p->bm0[i]], in2[p->bm0[i + 1]], in2[p->bm0[i + 2]], in2[p->bm0[i + 3]]} * ((*(f32x4*)(&v227[i]) + *(f32x4*)(&v319[i])) - f32x4{in0[p->bm0[i]], in0[p->bm0[i + 1]], in0[p->bm0[i + 2]], in0[p->bm0[i + 3]]}))); // 77 Sink outlet
		}

	}
	}
	u_rotary_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_rotary_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_rotary_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_rotary_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_rotary_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_rotary_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_rotary_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_rotary_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_rotary_g";
	def.funs = u_rotary_g_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"speed", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 1000.0, 0.7, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"m", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_rotary_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	if (2 * a[0] > 65536) return tzpl_errResourceLimit;
	outs[0].dims[0] = (uint32_t)(1);
	outs[0].dims[1] = (uint32_t)(1);
	outs[0].dims[2] = (uint32_t)(1);
	outs[0].dims[3] = (uint32_t)(2 * a[0]);
	outs[0].rank = 1;
	return tzpl_errNone;
}

tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = { {"chans", 1} };
	tzpl_ArgDefList list = {1, args, u_rotary_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_rotary_g_allocArgs};
	return list;
}



} // namespace tzplv_u_rotary_g

namespace {
struct u_rotary_Variants {
	tzpl_SynthDef defs[2];
	u_rotary_Variants() {
		defs[0] = tzplv_u_rotary_0::load();
		defs[1] = tzplv_u_rotary_1::load();
	}
};
u_rotary_Variants const& u_rotary_variants() { static u_rotary_Variants v; return v; }
const int64_t u_rotary_variantArgs[2][1] = {
	{1},
	{2},
};
int u_rotary_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_rotary_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_rotary_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_rotary_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_rotary_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_rotary_findVariant(a);
	if (k < 0) return tzplv_u_rotary_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_rotary_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_rotary_variants().defs[0];
	def.name = "u_rotary";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_rotary_shapes, u_rotary_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_rotary = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
