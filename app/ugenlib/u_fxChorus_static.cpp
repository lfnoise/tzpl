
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

extern tzpl_SynthFuns u_fxChorus_funs;

typedef struct u_fxChorus {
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
	f32 v17;
	f32 v14;
	f32 v42;
	f32 v71;
	f64 v21;

	// block buffers (maxBlock rows)
	f64* rc0_x;
	f64* rc0_a;
	f64* rc0_b;
	f64* rc0_w;
	f64* rc1_x;
	f64* rc1_a;
	f64* rc1_b;
	f64* rc1_w;
	f64* rc2_x;
	f64* rc2_a;
	f64* rc2_b;
	f64* rc2_w;
	f32* bk15;
	f64* bk22;
	f64* bk51;
	f64* bk80;
	f64* bt76;
	f64* bt47;
	f64* bt18;
	f32* bt39;
	f32* bt68;
	f32* bt97;

	// delays
	f32 *d0[2];
	f64 d1;
	f64 d2;
	f64 d3;

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	// parameter groups: cached source versions
	u32 pgv2[1];
	u32 pgv1[1];
	u32 pgv3[1];
	u8 pg_first;

} u_fxChorus;

u_fxChorus* u_fxChorus_alloc(int32_t maxBlock) {
	u_fxChorus* p = (u_fxChorus*)calloc(1, sizeof(u_fxChorus));
	p->funs = u_fxChorus_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk15 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk22 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk51 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk80 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt76 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt47 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt18 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt39 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt68 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt97 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	p->rc1_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc1_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc1_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc1_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	p->rc2_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc2_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc2_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc2_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	return p;
}

tzpl_SErr u_fxChorus_free(u_fxChorus* p) {
	tzpl_SErr u_fxChorus_uninit(u_fxChorus* p);
	u_fxChorus_uninit(p);
	free(p->bk15);
	free(p->bk22);
	free(p->bk51);
	free(p->bk80);
	free(p->bt76);
	free(p->bt47);
	free(p->bt18);
	free(p->bt39);
	free(p->bt68);
	free(p->bt97);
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

static inline void u_fxChorus_gather(u_fxChorus* p, i32 from, i32 count) {
}

static inline void u_fxChorus_scatter(u_fxChorus* p, i32 from, i32 count) {
}

tzpl_SErr u_fxChorus_init(u_fxChorus* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;

	// LOOP  0 [] Init 1
	f32 v4 = (f32)(p->fs); // 1 FanOut
	f32 v11 = (0.018f * v4); // 2 FanOut
	p->v17 = (2.0f + v11); // 3 Rate
	p->v14 = (0.007f * v4); // 4 Rate
	p->v42 = (2.0f + v11); // 9 Rate
	p->v71 = (2.0f + v11); // 13 Rate
	p->v21 = f64((f32)(p->sd)); // 21 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil((0.035f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0[0] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[1] = (f32*)calloc(d0_size, sizeof(f32));
	p->d2 = 0.33f;
	p->d3 = 0.67f;
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxChorus_uninit(u_fxChorus* p) {
	free(p->d0[0]); p->d0[0] = nullptr;
	free(p->d0[1]); p->d0[1] = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_fxChorus_reset(u_fxChorus* p) {
	u_fxChorus_uninit(p);
	u_fxChorus_init(p);
	return tzpl_errNone;
}

void u_fxChorus_process(u_fxChorus* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd2 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pgd1 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pgd3 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv15 = p->bk15;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv15 = r_bv15[(bi) * pgS0];

		// LOOP  1 [0] Block 1
		bv15 = (p->v14 * in2[0]); // 6 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv15 = p->bk15;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv15 = r_bv15[(bi) * pgS0];

		// LOOP  1 [0] Block 1
		bv15 = (p->v14 * in2[0]); // 6 Rate

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f64* __restrict r_bv22 = p->bk22;
	f64* __restrict r_bv51 = p->bk51;
	f64* __restrict r_bv80 = p->bk80;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv22 = r_bv22[(bi) * pgS1];
		f64& bv51 = r_bv51[(bi) * pgS1];
		f64& bv80 = r_bv80[(bi) * pgS1];

		// LOOP 11 [0] Block 1
		bv22 = (f64(in1[0]) * p->v21); // 22 Rate
		bv51 = (f64((in1[0] * 0.87f)) * p->v21); // 25 Rate
		bv80 = (f64((in1[0] * 1.13f)) * p->v21); // 28 Rate

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f64* __restrict r_bv22 = p->bk22;
	f64* __restrict r_bv51 = p->bk51;
	f64* __restrict r_bv80 = p->bk80;
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv22 = r_bv22[(bi) * pgS1];
		f64& bv51 = r_bv51[(bi) * pgS1];
		f64& bv80 = r_bv80[(bi) * pgS1];

		// LOOP 11 [0] Block 1
		bv22 = (f64(in1[0]) * p->v21); // 22 Rate
		bv51 = (f64((in1[0] * 0.87f)) * p->v21); // 25 Rate
		bv80 = (f64((in1[0] * 1.13f)) * p->v21); // 28 Rate

	}
	{ // recurrence 2: block form (scan+wrap)
	f64* __restrict r_x = p->rc2_x;
	f64* __restrict r_a = p->rc2_a;
	f64* __restrict r_b = p->rc2_b;
	f64* __restrict r_w = p->rc2_w + 1;
	{
	f64* __restrict r_bv80 = p->bk80;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv80 = r_bv80[(bi) * pgS1];
		r_x[bi] = bv80;
	}
	}
	f64 s = p->d3;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv80 = p->bk80;
	f64* __restrict r_v76 = p->bt76;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv80 = r_bv80[(bi) * pgS1];
		f64& v76 = r_v76[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  7 [11] Audio 1
		v76 = rv; // 15 FanOut
		f64 v81 = (v76 + bv80); // 29 FanOut

	}
	}
	p->d3 = s;
	}
	{ // recurrence 1: block form (scan+wrap)
	f64* __restrict r_x = p->rc1_x;
	f64* __restrict r_a = p->rc1_a;
	f64* __restrict r_b = p->rc1_b;
	f64* __restrict r_w = p->rc1_w + 1;
	{
	f64* __restrict r_bv51 = p->bk51;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv51 = r_bv51[(bi) * pgS1];
		r_x[bi] = bv51;
	}
	}
	f64 s = p->d2;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv51 = p->bk51;
	f64* __restrict r_v47 = p->bt47;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv51 = r_bv51[(bi) * pgS1];
		f64& v47 = r_v47[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  5 [11] Audio 1
		v47 = rv; // 11 FanOut
		f64 v52 = (v47 + bv51); // 26 FanOut

	}
	}
	p->d2 = s;
	}
	{ // recurrence 0: block form (scan+wrap)
	f64* __restrict r_x = p->rc0_x;
	f64* __restrict r_a = p->rc0_a;
	f64* __restrict r_b = p->rc0_b;
	f64* __restrict r_w = p->rc0_w + 1;
	{
	f64* __restrict r_bv22 = p->bk22;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv22 = r_bv22[(bi) * pgS1];
		r_x[bi] = bv22;
	}
	}
	f64 s = p->d1;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv22 = p->bk22;
	f64* __restrict r_v18 = p->bt18;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv22 = r_bv22[(bi) * pgS1];
		f64& v18 = r_v18[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  2 [11] Audio 1
		v18 = rv; // 7 FanOut
		f64 v23 = (v18 + bv22); // 23 FanOut

	}
	}
	p->d1 = s;
	}
	{
	auto const l_v17 = p->v17;
	auto const l_v42 = p->v42;
	auto const l_v71 = p->v71;
	f32* __restrict r_bv15 = p->bk15;
	f64* __restrict r_v76 = p->bt76;
	f64* __restrict r_v47 = p->bt47;
	f64* __restrict r_v18 = p->bt18;
	f32* __restrict r_v39 = p->bt39;
	f32* __restrict r_v68 = p->bt68;
	f32* __restrict r_v97 = p->bt97;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f32& bv15 = r_bv15[(bi) * pgS0];
		f64* v76 = r_v76 + (bi);
		f64* v47 = r_v47 + (bi);
		f64* v18 = r_v18 + (bi);
		f32* v39 = r_v39 + (bi);
		f32* v68 = r_v68 + (bi);
		f32* v97 = r_v97 + (bi);

		// LOOP  3 [0 1 2] Audio 1
		*(f32x4u*)(v39) = ((f32x4)(l_v17) + ((pgS0 ? *(f32x4u*)(&bv15) : (f32x4)(bv15)) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * convert<f32>(*(f64x4u*)(v18))))))))); // 8 Broadcast


		// LOOP  6 [0 1 5] Audio 1
		*(f32x4u*)(v68) = ((f32x4)(l_v42) + ((pgS0 ? *(f32x4u*)(&bv15) : (f32x4)(bv15)) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * convert<f32>(*(f64x4u*)(v47))))))))); // 12 Broadcast


		// LOOP  8 [0 1 7] Audio 1
		*(f32x4u*)(v97) = ((f32x4)(l_v71) + ((pgS0 ? *(f32x4u*)(&bv15) : (f32x4)(bv15)) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * convert<f32>(*(f64x4u*)(v76))))))))); // 16 Broadcast

	}
	for (; bi < off + n; ++bi) {
		f32& bv15 = r_bv15[(bi) * pgS0];
		f64& v76 = r_v76[bi];
		f64& v47 = r_v47[bi];
		f64& v18 = r_v18[bi];
		f32& v39 = r_v39[bi];
		f32& v68 = r_v68[bi];
		f32& v97 = r_v97[bi];

		// LOOP  3 [0 1 2] Audio 1
		v39 = (l_v17 + (bv15 * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * f32(v18)))))))); // 8 Broadcast


		// LOOP  6 [0 1 5] Audio 1
		v68 = (l_v42 + (bv15 * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * f32(v47)))))))); // 12 Broadcast


		// LOOP  8 [0 1 7] Audio 1
		v97 = (l_v71 + (bv15 * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * f32(v76)))))))); // 16 Broadcast

	}
	}
	{
	{ // delay 0 written for the block before its reads
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	u64 w = p->d0_wrpos;
	for (i32 bi = off; bi < off + n; ++bi, ++w) {
		p->d0[0][w & p->d0_mask] = r_in0[0][bi];
		p->d0[1][w & p->d0_mask] = r_in0[1][bi];
	}
	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v39 = p->bt39;
	f32* __restrict r_v68 = p->bt68;
	f32* __restrict r_v97 = p->bt97;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f32* in3 = r_in3 + (bi) * 1;
		f32* v39 = r_v39 + (bi);
		f32* v68 = r_v68 + (bi);
		f32* v97 = r_v97 + (bi);

		// LOOP  9 [3 6 8 10] Audio 2
		for (usize i = 0; i < 2; ++i) {
			*(f32x4u*)(r_out0[i] + bi) = (*(f32x4u*)(r_in0[i] + bi) + (*(f32x4u*)(in3) * (((([&]() -> f32x4 { auto _off = *(f32x4u*)(v39); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if ((p->d0_wrpos + 1) < _di1 + 2) _r[1] = 0; if ((p->d0_wrpos + 2) < _di2 + 2) _r[2] = 0; if ((p->d0_wrpos + 3) < _di3 + 2) _r[3] = 0; return _r; }() + [&]() -> f32x4 { auto _off = *(f32x4u*)(v68); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if ((p->d0_wrpos + 1) < _di1 + 2) _r[1] = 0; if ((p->d0_wrpos + 2) < _di2 + 2) _r[2] = 0; if ((p->d0_wrpos + 3) < _di3 + 2) _r[3] = 0; return _r; }()) + [&]() -> f32x4 { auto _off = *(f32x4u*)(v97); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if ((p->d0_wrpos + 1) < _di1 + 2) _r[1] = 0; if ((p->d0_wrpos + 2) < _di2 + 2) _r[2] = 0; if ((p->d0_wrpos + 3) < _di3 + 2) _r[3] = 0; return _r; }()) * (f32x4)(0.577f)) - *(f32x4u*)(r_in0[i] + bi)))); // 32 Sink outlet
		}

		p->d0_wrpos += 4;
	}
	for (; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 1;
		f32& v39 = r_v39[bi];
		f32& v68 = r_v68[bi];
		f32& v97 = r_v97[bi];

		// LOOP  9 [3 6 8 10] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (r_in0[i][bi] + (in3[0] * ((((tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, v39) + tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, v68)) + tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, v97)) * 0.577f) - r_in0[i][bi]))); // 32 Sink outlet
		}

		++p->d0_wrpos;
	}
	}
	}
	u_fxChorus_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxChorus_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxChorus_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxChorus_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxChorus_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxChorus_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxChorus_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxChorus_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxChorus";
	def.funs = u_fxChorus_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"rate", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.05, 3.0, 0.3, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"depth", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"mix", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxChorus = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
