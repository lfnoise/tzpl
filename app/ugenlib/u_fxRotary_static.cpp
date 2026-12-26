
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

using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_fxRotary_funs;

typedef struct u_fxRotary {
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

	// instance variables
	f32 v14;
	f32 v56;
	f32 v58;
	f32 v55;
	f32 v57;
	f32 v59;
	f32 v111;
	f32 v113;
	f32 v110;
	f32 v112;
	f32 v114;
	f64 v144;
	f32 v159;
	f32 v251;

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
	f32* bk17;
	f32* bt25;
	f32* bt30;
	f32* bt62;
	f32* bt117;
	f32* bt20;
	f64* bt233;
	f64* bt141;
	f32* bt5;
	f32* bt75;
	f32* bt130;
	f32* bt228;
	f32* bt229;
	f32* bt320;
	f32* bt321;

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

} u_fxRotary;

u_fxRotary* u_fxRotary_alloc(int32_t maxBlock) {
	u_fxRotary* p = (u_fxRotary*)calloc(1, sizeof(u_fxRotary));
	p->funs = u_fxRotary_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin0 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk17 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt25 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt30 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt20 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt233 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt141 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt75 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt229 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt321 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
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
	p->bt62 = p->bt25;
	p->bt117 = p->bt30;
	p->bt5 = p->bt20;
	p->bt130 = p->bt25;
	p->bt228 = p->bt30;
	p->bt320 = p->bt25;
	return p;
}

tzpl_SErr u_fxRotary_free(u_fxRotary* p) {
	tzpl_SErr u_fxRotary_uninit(u_fxRotary* p);
	u_fxRotary_uninit(p);
	free(p->bin0);
	free(p->bk17);
	free(p->bt25);
	free(p->bt30);
	free(p->bt20);
	free(p->bt233);
	free(p->bt141);
	free(p->bt75);
	free(p->bt229);
	free(p->bt321);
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

static inline void u_fxRotary_gather(u_fxRotary* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin0[i * 4 + c] = src[i];
	}
}

static inline void u_fxRotary_scatter(u_fxRotary* p, i32 from, i32 count) {
}

tzpl_SErr u_fxRotary_init(u_fxRotary* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;

	// LOOP  1 [] Init 1
	f32 v6 = (f32)(p->fs); // 2 FanOut
	p->v14 = std::pow(0.01f, (3.75f / v6)); // 3 Rate
	f32 v32 = (f32)(p->sd); // 11 FanOut
	f32 v34 = (5026.5483f * v32); // 12 FanOut
	f32 v36 = std::cos(v34); // 13 FanOut
	f32 v42 = (1.0f - v36); // 14 FanOut
	f32 v40 = ((std::sin(v34) * 1.4142135f) * 0.5f); // 15 FanOut
	f32 v54 = (1.0f / (1.0f + v40)); // 16 FanOut
	p->v56 = (v42 * v54); // 17 Rate
	p->v58 = ((-2.0f * v36) * v54); // 21 Rate
	p->v55 = ((v42 * 0.5f) * v54); // 22 Rate
	p->v57 = ((v42 * 0.5f) * v54); // 25 Rate
	p->v59 = ((1.0f - v40) * v54); // 26 Rate
	f32 v88 = (5026.5483f * v32); // 31 FanOut
	f32 v90 = std::cos(v88); // 32 FanOut
	f32 v96 = (1.0f + v90); // 33 FanOut
	f32 v94 = ((std::sin(v88) * 1.4142135f) * 0.5f); // 34 FanOut
	f32 v109 = (1.0f / (1.0f + v94)); // 35 FanOut
	p->v111 = (-v96 * v109); // 36 Rate
	p->v113 = ((-2.0f * v90) * v109); // 37 Rate
	p->v110 = ((v96 * 0.5f) * v109); // 38 Rate
	p->v112 = ((v96 * 0.5f) * v109); // 41 Rate
	p->v114 = ((1.0f - v94) * v109); // 42 Rate
	p->v144 = f64(v32); // 48 Rate
	p->v159 = (0.0009f * v6); // 51 Rate
	p->v251 = (0.0004f * v6); // 58 Rate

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

tzpl_SErr u_fxRotary_uninit(u_fxRotary* p) {
	free(p->d12); p->d12 = nullptr;
	free(p->d14); p->d14 = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_fxRotary_reset(u_fxRotary* p) {
	u_fxRotary_uninit(p);
	u_fxRotary_init(p);
	return tzpl_errNone;
}

void u_fxRotary_process(u_fxRotary* p, i32 off, i32 n) {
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
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin0[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv17 = p->bk17;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv17 = r_bv17[(bi) * pgS0];

		// LOOP  0 [] Block 1
		bv17 = -in1[0]; // 4 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv17 = p->bk17;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv17 = r_bv17[(bi) * pgS0];

		// LOOP  0 [] Block 1
		bv17 = -in1[0]; // 4 Rate

	}
	{ // recurrence 0: block form (affine)
	f32* __restrict r_x = p->rc0_x;
	f32* __restrict r_a = p->rc0_a;
	f32* __restrict r_b = p->rc0_b;
	f32* __restrict r_w = p->rc0_w + 1;
	{
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv17 = p->bk17;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv17 = r_bv17[(bi) * pgS0];
		r_a[bi] = (p->v14);
		r_b[bi] = ((in1[0]) + ((bv17) * (p->v14)));
	}
	}
	f32 s = p->d0;
	r_w[off - 1] = s;
	tzpl::dsp::scanAffineBlock(r_a + off, 1, r_b + off, 1, r_w + off, n, s);
	{
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv17 = p->bk17;
	f32* __restrict r_v20 = p->bt20;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv17 = r_bv17[(bi) * pgS0];
		f32& v20 = r_v20[bi];
		f32 rv = r_w[bi - 1];

		// LOOP  2 [0 1] Audio 1
		v20 = (in1[0] + (p->v14 * (bv17 + rv))); // 5 FanOut

	}
	}
	p->d0 = s;
	}
	{ // recurrence 1: block state space (1 states, 1 in, 1 out, 1 chans)
	if (false) {
	{
	f32* __restrict r_v25 = p->bt25;
	f32* __restrict r_v20 = p->bt20;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v25 = r_v25[bi];
		f32& v20 = r_v20[bi];

		// LOOP  3 [1 2] Audio 1
		v25 = (v20 + (p->v14 * (p->d1 - v20))); // 7 FanOut
		p->d1 = v25; // 8

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv1;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((x[0] + ((p->v14) * (s[0] - x[0]))));
			y[0] = W((x[0] + ((p->v14) * (s[0] - x[0]))));
			s[0] = n0;
		};
		if (rebuild) p->ss1[0] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
		f32 s[1] = {p->d1};
		f32 const* xin[1] = {p->bt20 + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt25 + off * 1};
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
	f32* __restrict r_v25 = p->bt25;
	f32* __restrict r_v30 = p->bt30;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v25 = r_v25[bi];
		f32& v30 = r_v30[bi];

		// LOOP  4 [1 3] Audio 1
		v30 = (v25 + (p->v14 * (p->d2 - v25))); // 9 FanOut
		p->d2 = v30; // 10

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv2;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((x[0] + ((p->v14) * (s[0] - x[0]))));
			y[0] = W((x[0] + ((p->v14) * (s[0] - x[0]))));
			s[0] = n0;
		};
		if (rebuild) p->ss2[0] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
		f32 s[1] = {p->d2};
		f32 const* xin[1] = {p->bt25 + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt30 + off * 1};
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
	f32* __restrict r_v30 = p->bt30;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v30 = r_v30[bi];
		r_x[bi] = (f64((v30 * 0.87f)) * p->v144);
	}
	}
	f64 s = p->d13;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f32* __restrict r_v30 = p->bt30;
	f64* __restrict r_v233 = p->bt233;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v30 = r_v30[bi];
		f64& v233 = r_v233[bi];
		f64 rv = r_w[bi - 1];

		// LOOP 13 [1 4] Audio 1
		v233 = rv; // 55 FanOut
		f64 v238 = (v233 + (f64((v30 * 0.87f)) * p->v144)); // 56 FanOut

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
	f32* __restrict r_v30 = p->bt30;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v30 = r_v30[bi];
		r_x[bi] = (f64(v30) * p->v144);
	}
	}
	f64 s = p->d11;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f32* __restrict r_v30 = p->bt30;
	f64* __restrict r_v141 = p->bt141;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v30 = r_v30[bi];
		f64& v141 = r_v141[bi];
		f64 rv = r_w[bi - 1];

		// LOOP 11 [1 4] Audio 1
		v141 = rv; // 47 FanOut
		f64 v146 = (v141 + (f64(v30) * p->v144)); // 49 FanOut

	}
	}
	p->d11 = s;
	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_v5 = p->bt5;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 4;
		f32& v5 = r_v5[bi];

		// LOOP  5 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
		}


		// LOOP  6 [5] Audio 1
		f32 v3 = reduce_rows<2, 1>(0, in0, [](f32 z, f32 x){ return (z + x); }); // 19 SeparateLoop
		v5 = (v3 * 0.7f); // 20 Broadcast

	}
	}
	{ // recurrence 5: block state space (2 states, 1 in, 1 out, 1 chans)
	if (false) {
	{
	f32* __restrict r_v117 = p->bt117;
	f32* __restrict r_v5 = p->bt5;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v117 = r_v117[bi];
		f32& v5 = r_v5[bi];

		// LOOP  9 [1 6] Audio 1
		v117 = ((p->v110 * v5) + p->d7); // 39 FanOut
		p->d7 = (((p->v111 * v5) - (p->v113 * v117)) + p->d8); // 40
		p->d8 = ((p->v112 * v5) - (p->v114 * v117)); // 43

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv5;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((p->v111) * x[0]) - ((p->v113) * (((p->v110) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((p->v112) * x[0]) - ((p->v114) * (((p->v110) * x[0]) + s[0]))));
			y[0] = W((((p->v110) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
		};
		if (rebuild) p->ss5[0] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
		f32 s[2] = {p->d7, p->d8};
		f32 const* xin[1] = {p->bt5 + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt117 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss5[0], step, s, xin, xinc, yout, yinc, n);
		p->d7 = s[0];
		p->d8 = s[1];
		p->ssv5 = 1;
	}
	}
	}
	{ // recurrence 3: block state space (2 states, 1 in, 1 out, 1 chans)
	if (false) {
	{
	f32* __restrict r_v62 = p->bt62;
	f32* __restrict r_v5 = p->bt5;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v62 = r_v62[bi];
		f32& v5 = r_v5[bi];

		// LOOP  7 [1 6] Audio 1
		v62 = ((p->v55 * v5) + p->d3); // 23 FanOut
		p->d3 = (((p->v56 * v5) - (p->v58 * v62)) + p->d4); // 24
		p->d4 = ((p->v57 * v5) - (p->v59 * v62)); // 27

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv3;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((p->v56) * x[0]) - ((p->v58) * (((p->v55) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((p->v57) * x[0]) - ((p->v59) * (((p->v55) * x[0]) + s[0]))));
			y[0] = W((((p->v55) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
		};
		if (rebuild) p->ss3[0] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
		f32 s[2] = {p->d3, p->d4};
		f32 const* xin[1] = {p->bt5 + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt62 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss3[0], step, s, xin, xinc, yout, yinc, n);
		p->d3 = s[0];
		p->d4 = s[1];
		p->ssv3 = 1;
	}
	}
	}
	{
	f32 l_d5 = p->d5;
	f32 l_d6 = p->d6;
	auto const l_v55 = p->v55;
	auto const l_v56 = p->v56;
	auto const l_v58 = p->v58;
	auto const l_v57 = p->v57;
	auto const l_v59 = p->v59;
	f32* __restrict r_v62 = p->bt62;
	f32* __restrict r_v75 = p->bt75;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v62 = r_v62[bi];
		f32& v75 = r_v75[bi];

		// LOOP  8 [1 7] Audio 1
		v75 = ((l_v55 * v62) + l_d5); // 28 FanOut
		l_d5 = (((l_v56 * v62) - (l_v58 * v75)) + l_d6); // 29
		l_d6 = ((l_v57 * v62) - (l_v59 * v75)); // 30

	}
	p->d5 = l_d5;
	p->d6 = l_d6;
	}
	{
	f32 l_d9 = p->d9;
	f32 l_d10 = p->d10;
	auto const l_v110 = p->v110;
	auto const l_v111 = p->v111;
	auto const l_v113 = p->v113;
	auto const l_v112 = p->v112;
	auto const l_v114 = p->v114;
	f32* __restrict r_v117 = p->bt117;
	f32* __restrict r_v130 = p->bt130;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v117 = r_v117[bi];
		f32& v130 = r_v130[bi];

		// LOOP 10 [1 9] Audio 1
		v130 = ((l_v110 * v117) + l_d9); // 44 FanOut
		l_d9 = (((l_v111 * v117) - (l_v113 * v130)) + l_d10); // 45
		l_d10 = ((l_v112 * v117) - (l_v114 * v130)); // 46

	}
	p->d9 = l_d9;
	p->d10 = l_d10;
	}
	{
	auto const l_v159 = p->v159;
	{ // delay 12 written for the block before its reads
	f32* __restrict r_v130 = p->bt130;
	u64 w = p->d12_wrpos;
	for (i32 bi = off; bi < off + n; ++bi, ++w) {
		f32& v130 = r_v130[bi];
		p->d12[w & p->d12_mask] = v130;
	}
	}
	{
	f64* __restrict r_v141 = p->bt141;
	f32* __restrict r_v228 = p->bt228;
	f32* __restrict r_v229 = p->bt229;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f64* v141 = r_v141 + (bi);
		f32* v228 = r_v228 + (bi);
		f32* v229 = r_v229 + (bi);

		// LOOP 12 [1 10 11] Audio 1
		f32x4 v151 = convert<f32>(*(f64x4u*)(v141)); // 52 FanOut
		f32x4 v174 = (v151 + (f32x4)(0.25f)); // 63 FanOut
		f32x4 v190 = ([&]() -> f32x4 { auto _off = ((f32x4)(2.0f) + ((f32x4)(l_v159) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * v151))))))); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d12[(p->d12_wrpos - _di0 + 1) & p->d12_mask], p->d12[((p->d12_wrpos + 1) - _di1 + 1) & p->d12_mask], p->d12[((p->d12_wrpos + 2) - _di2 + 1) & p->d12_mask], p->d12[((p->d12_wrpos + 3) - _di3 + 1) & p->d12_mask]}; f32x4 _s1 = f32x4{p->d12[(p->d12_wrpos - _di0) & p->d12_mask], p->d12[((p->d12_wrpos + 1) - _di1) & p->d12_mask], p->d12[((p->d12_wrpos + 2) - _di2) & p->d12_mask], p->d12[((p->d12_wrpos + 3) - _di3) & p->d12_mask]}; f32x4 _s2 = f32x4{p->d12[(p->d12_wrpos - _di0 - 1) & p->d12_mask], p->d12[((p->d12_wrpos + 1) - _di1 - 1) & p->d12_mask], p->d12[((p->d12_wrpos + 2) - _di2 - 1) & p->d12_mask], p->d12[((p->d12_wrpos + 3) - _di3 - 1) & p->d12_mask]}; f32x4 _s3 = f32x4{p->d12[(p->d12_wrpos - _di0 - 2) & p->d12_mask], p->d12[((p->d12_wrpos + 1) - _di1 - 2) & p->d12_mask], p->d12[((p->d12_wrpos + 2) - _di2 - 2) & p->d12_mask], p->d12[((p->d12_wrpos + 3) - _di3 - 2) & p->d12_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d12_wrpos < _di0 + 2) _r[0] = 0; if ((p->d12_wrpos + 1) < _di1 + 2) _r[1] = 0; if ((p->d12_wrpos + 2) < _di2 + 2) _r[2] = 0; if ((p->d12_wrpos + 3) < _di3 + 2) _r[3] = 0; return _r; }() * ((f32x4)(0.55f) + ((f32x4)(0.45f) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * (v174 - floor(v174)))))))))); // 64 FanOut
		f32x4 v195 = (sinpi(((f32x4)(2.0f) * v151)) * (f32x4)(0.85f)); // 65 FanOut
		f32x4 v199 = ((f32x4)(0.5f) + ((f32x4)(0.5f) * v195)); // 66 FanOut
		*(f32x4u*)(v228) = (v190 * ((f32x4)(1.0f) + (v199 * ((f32x4)(-0.003064942f) + (v199 * ((f32x4)(-1.1656365f) + ((f32x4)(0.1687015f) * v195))))))); // 67 Temp
		f32x4 v201 = ((f32x4)(1.0f) - v199); // 68 FanOut
		*(f32x4u*)(v229) = (v190 * ((f32x4)(1.0f) + (v201 * ((f32x4)(-0.003064942f) + (v201 * ((f32x4)(-1.3343381f) + (v201 * (f32x4)(0.337403f)))))))); // 69 Temp

		p->d12_wrpos += 4;
	}
	for (; bi < off + n; ++bi) {
		f64& v141 = r_v141[bi];
		f32& v228 = r_v228[bi];
		f32& v229 = r_v229[bi];

		// LOOP 12 [1 10 11] Audio 1
		f32 v151 = f32(v141); // 52 FanOut
		f32 v174 = (v151 + 0.25f); // 63 FanOut
		f32 v190 = (tzpl_delay_cubic_z(p->d12, p->d12_wrpos, p->d12_mask, (2.0f + (l_v159 * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * v151)))))))) * (0.55f + (0.45f * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * (v174 - std::floor(v174)))))))))); // 64 FanOut
		f32 v195 = (tzpl_sinpi((2.0f * v151)) * 0.85f); // 65 FanOut
		f32 v199 = (0.5f + (0.5f * v195)); // 66 FanOut
		v228 = (v190 * (1.0f + (v199 * (-0.003064942f + (v199 * (-1.1656365f + (0.1687015f * v195))))))); // 67 Temp
		f32 v201 = (1.0f - v199); // 68 FanOut
		v229 = (v190 * (1.0f + (v201 * (-0.003064942f + (v201 * (-1.3343381f + (v201 * 0.337403f))))))); // 69 Temp

		++p->d12_wrpos;
	}
	}
	}
	{
	auto const l_v251 = p->v251;
	{ // delay 14 written for the block before its reads
	f32* __restrict r_v75 = p->bt75;
	u64 w = p->d14_wrpos;
	for (i32 bi = off; bi < off + n; ++bi, ++w) {
		f32& v75 = r_v75[bi];
		p->d14[w & p->d14_mask] = v75;
	}
	}
	{
	f64* __restrict r_v233 = p->bt233;
	f32* __restrict r_v320 = p->bt320;
	f32* __restrict r_v321 = p->bt321;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f64* v233 = r_v233 + (bi);
		f32* v320 = r_v320 + (bi);
		f32* v321 = r_v321 + (bi);

		// LOOP 14 [1 8 13] Audio 1
		f32x4 v243 = convert<f32>(*(f64x4u*)(v233)); // 59 FanOut
		f32x4 v266 = (v243 + (f32x4)(0.25f)); // 71 FanOut
		f32x4 v282 = ([&]() -> f32x4 { auto _off = ((f32x4)(2.0f) + ((f32x4)(l_v251) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * v243))))))); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d14[(p->d14_wrpos - _di0 + 1) & p->d14_mask], p->d14[((p->d14_wrpos + 1) - _di1 + 1) & p->d14_mask], p->d14[((p->d14_wrpos + 2) - _di2 + 1) & p->d14_mask], p->d14[((p->d14_wrpos + 3) - _di3 + 1) & p->d14_mask]}; f32x4 _s1 = f32x4{p->d14[(p->d14_wrpos - _di0) & p->d14_mask], p->d14[((p->d14_wrpos + 1) - _di1) & p->d14_mask], p->d14[((p->d14_wrpos + 2) - _di2) & p->d14_mask], p->d14[((p->d14_wrpos + 3) - _di3) & p->d14_mask]}; f32x4 _s2 = f32x4{p->d14[(p->d14_wrpos - _di0 - 1) & p->d14_mask], p->d14[((p->d14_wrpos + 1) - _di1 - 1) & p->d14_mask], p->d14[((p->d14_wrpos + 2) - _di2 - 1) & p->d14_mask], p->d14[((p->d14_wrpos + 3) - _di3 - 1) & p->d14_mask]}; f32x4 _s3 = f32x4{p->d14[(p->d14_wrpos - _di0 - 2) & p->d14_mask], p->d14[((p->d14_wrpos + 1) - _di1 - 2) & p->d14_mask], p->d14[((p->d14_wrpos + 2) - _di2 - 2) & p->d14_mask], p->d14[((p->d14_wrpos + 3) - _di3 - 2) & p->d14_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d14_wrpos < _di0 + 2) _r[0] = 0; if ((p->d14_wrpos + 1) < _di1 + 2) _r[1] = 0; if ((p->d14_wrpos + 2) < _di2 + 2) _r[2] = 0; if ((p->d14_wrpos + 3) < _di3 + 2) _r[3] = 0; return _r; }() * ((f32x4)(0.8f) + ((f32x4)(0.2f) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * (v266 - floor(v266)))))))))); // 72 FanOut
		f32x4 v287 = (sinpi(((f32x4)(2.0f) * v243)) * (f32x4)(0.4f)); // 73 FanOut
		f32x4 v291 = ((f32x4)(0.5f) + ((f32x4)(0.5f) * v287)); // 74 FanOut
		*(f32x4u*)(v320) = (v282 * ((f32x4)(1.0f) + (v291 * ((f32x4)(-0.003064942f) + (v291 * ((f32x4)(-1.1656365f) + ((f32x4)(0.1687015f) * v287))))))); // 75 Temp
		f32x4 v293 = ((f32x4)(1.0f) - v291); // 76 FanOut
		*(f32x4u*)(v321) = (v282 * ((f32x4)(1.0f) + (v293 * ((f32x4)(-0.003064942f) + (v293 * ((f32x4)(-1.3343381f) + (v293 * (f32x4)(0.337403f)))))))); // 77 Temp

		p->d14_wrpos += 4;
	}
	for (; bi < off + n; ++bi) {
		f64& v233 = r_v233[bi];
		f32& v320 = r_v320[bi];
		f32& v321 = r_v321[bi];

		// LOOP 14 [1 8 13] Audio 1
		f32 v243 = f32(v233); // 59 FanOut
		f32 v266 = (v243 + 0.25f); // 71 FanOut
		f32 v282 = (tzpl_delay_cubic_z(p->d14, p->d14_wrpos, p->d14_mask, (2.0f + (l_v251 * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * v243)))))))) * (0.8f + (0.2f * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * (v266 - std::floor(v266)))))))))); // 72 FanOut
		f32 v287 = (tzpl_sinpi((2.0f * v243)) * 0.4f); // 73 FanOut
		f32 v291 = (0.5f + (0.5f * v287)); // 74 FanOut
		v320 = (v282 * (1.0f + (v291 * (-0.003064942f + (v291 * (-1.1656365f + (0.1687015f * v287))))))); // 75 Temp
		f32 v293 = (1.0f - v291); // 76 FanOut
		v321 = (v282 * (1.0f + (v293 * (-0.003064942f + (v293 * (-1.3343381f + (v293 * 0.337403f))))))); // 77 Temp

		++p->d14_wrpos;
	}
	}
	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v5 = p->bt5;
	f32* __restrict r_v228 = p->bt228;
	f32* __restrict r_v229 = p->bt229;
	f32* __restrict r_v320 = p->bt320;
	f32* __restrict r_v321 = p->bt321;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 4;
		f32* in2 = r_in2 + (bi) * 1;
		f32& v5 = r_v5[bi];
		f32& v228 = r_v228[bi];
		f32& v229 = r_v229[bi];
		f32& v320 = r_v320[bi];
		f32& v321 = r_v321[bi];

		// LOOP 16 [12] Audio 2
	f32 v230[2];

		v230[0] = v228;
		v230[1] = v229;

		// LOOP 17 [14] Audio 2
	f32 v322[2];

		v322[0] = v320;
		v322[1] = v321;

		// LOOP 18 [5 6 15 16 17] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (in0[i] + (in2[0] * ((v5 + ((v230[i] + v322[i]) - v5)) - in0[i]))); // 79 Sink outlet
		}

	}
	}
	u_fxRotary_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxRotary_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxRotary_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxRotary_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxRotary_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxRotary_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxRotary_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxRotary_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxRotary";
	def.funs = u_fxRotary_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"speed", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.1, 8.0, 0.7, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"mix", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_TagList loadTags() {
	static const char* tags[] = {"fx"};
	tzpl_TagList list;
	list.num_tags = 1;
	list.tags = tags;
	return list;
}


extern "C" const tzpl_StaticPlugin tzplp_u_fxRotary = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
