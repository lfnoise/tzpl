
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

// ---- variant 0: u_chorus(1)
namespace tzplv_u_chorus_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_chorus_v0_funs;

typedef struct u_chorus_v0 {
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

	// delays
	f32 *d0;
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

} u_chorus_v0;

u_chorus_v0* u_chorus_v0_alloc(int32_t maxBlock) {
	u_chorus_v0* p = (u_chorus_v0*)calloc(1, sizeof(u_chorus_v0));
	p->funs = u_chorus_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk15 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk22 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk51 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk80 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt76 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt47 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt18 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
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

tzpl_SErr u_chorus_v0_free(u_chorus_v0* p) {
	tzpl_SErr u_chorus_v0_uninit(u_chorus_v0* p);
	u_chorus_v0_uninit(p);
	free(p->bk15);
	free(p->bk22);
	free(p->bk51);
	free(p->bk80);
	free(p->bt76);
	free(p->bt47);
	free(p->bt18);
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

static inline void u_chorus_v0_gather(u_chorus_v0* p, i32 from, i32 count) {
}

static inline void u_chorus_v0_scatter(u_chorus_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_chorus_v0_init(u_chorus_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;

	// LOOP  0 [] Init 1
	f32 v4 = (f32)(p->fs); // 1 FanOut
	f32 v11 = (0.018f * v4); // 2 FanOut
	p->v17 = (2.0f + v11); // 3 Rate
	p->v14 = (0.007f * v4); // 4 Rate
	p->v42 = (2.0f + v11); // 8 Rate
	p->v71 = (2.0f + v11); // 11 Rate
	p->v21 = f64((f32)(p->sd)); // 18 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil((0.035f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0 = (f32*)calloc(d0_size, sizeof(f32));
	p->d2 = 0.33f;
	p->d3 = 0.67f;
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_chorus_v0_uninit(u_chorus_v0* p) {
	free(p->d0); p->d0 = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_chorus_v0_reset(u_chorus_v0* p) {
	u_chorus_v0_uninit(p);
	u_chorus_v0_init(p);
	return tzpl_errNone;
}

void u_chorus_v0_process(u_chorus_v0* p, i32 off, i32 n) {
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

		// LOOP  8 [0] Block 1
		bv22 = (f64(in1[0]) * p->v21); // 19 Rate
		bv51 = (f64((in1[0] * 0.87f)) * p->v21); // 22 Rate
		bv80 = (f64((in1[0] * 1.13f)) * p->v21); // 25 Rate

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

		// LOOP  8 [0] Block 1
		bv22 = (f64(in1[0]) * p->v21); // 19 Rate
		bv51 = (f64((in1[0] * 0.87f)) * p->v21); // 22 Rate
		bv80 = (f64((in1[0] * 1.13f)) * p->v21); // 25 Rate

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

		// LOOP  5 [8] Audio 1
		v76 = rv; // 13 FanOut
		f64 v81 = (v76 + bv80); // 26 FanOut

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

		// LOOP  4 [8] Audio 1
		v47 = rv; // 10 FanOut
		f64 v52 = (v47 + bv51); // 23 FanOut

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

		// LOOP  2 [8] Audio 1
		v18 = rv; // 7 FanOut
		f64 v23 = (v18 + bv22); // 20 FanOut

	}
	}
	p->d1 = s;
	}
	{
	auto const l_v17 = p->v17;
	auto const l_v42 = p->v42;
	auto const l_v71 = p->v71;
	{ // delay 0 written for the block before its reads
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	u64 w = p->d0_wrpos;
	for (i32 bi = off; bi < off + n; ++bi, ++w) {
		f32* in0 = r_in0 + (bi) * 1;
		p->d0[w & p->d0_mask] = in0[0];
	}
	}
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_bv15 = p->bk15;
	f64* __restrict r_v76 = p->bt76;
	f64* __restrict r_v47 = p->bt47;
	f64* __restrict r_v18 = p->bt18;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in3 = r_in3 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32& bv15 = r_bv15[(bi) * pgS0];
		f64* v76 = r_v76 + (bi);
		f64* v47 = r_v47 + (bi);
		f64* v18 = r_v18 + (bi);

		// LOOP  6 [0 1 2 4 5 7] Audio 1
		*(f32x4u*)out0 = (*(f32x4u*)(in0) + (*(f32x4u*)(in3) * (((([&]() -> f32x4 { auto _off = ((f32x4)(l_v17) + ((pgS0 ? *(f32x4u*)(&bv15) : (f32x4)(bv15)) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * convert<f32>(*(f64x4u*)(v18))))))))); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[((p->d0_wrpos + 1) - _di1 + 1) & p->d0_mask], p->d0[((p->d0_wrpos + 2) - _di2 + 1) & p->d0_mask], p->d0[((p->d0_wrpos + 3) - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[(p->d0_wrpos - _di0) & p->d0_mask], p->d0[((p->d0_wrpos + 1) - _di1) & p->d0_mask], p->d0[((p->d0_wrpos + 2) - _di2) & p->d0_mask], p->d0[((p->d0_wrpos + 3) - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[((p->d0_wrpos + 1) - _di1 - 1) & p->d0_mask], p->d0[((p->d0_wrpos + 2) - _di2 - 1) & p->d0_mask], p->d0[((p->d0_wrpos + 3) - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[((p->d0_wrpos + 1) - _di1 - 2) & p->d0_mask], p->d0[((p->d0_wrpos + 2) - _di2 - 2) & p->d0_mask], p->d0[((p->d0_wrpos + 3) - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if ((p->d0_wrpos + 1) < _di1 + 2) _r[1] = 0; if ((p->d0_wrpos + 2) < _di2 + 2) _r[2] = 0; if ((p->d0_wrpos + 3) < _di3 + 2) _r[3] = 0; return _r; }() + [&]() -> f32x4 { auto _off = ((f32x4)(l_v42) + ((pgS0 ? *(f32x4u*)(&bv15) : (f32x4)(bv15)) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * convert<f32>(*(f64x4u*)(v47))))))))); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[((p->d0_wrpos + 1) - _di1 + 1) & p->d0_mask], p->d0[((p->d0_wrpos + 2) - _di2 + 1) & p->d0_mask], p->d0[((p->d0_wrpos + 3) - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[(p->d0_wrpos - _di0) & p->d0_mask], p->d0[((p->d0_wrpos + 1) - _di1) & p->d0_mask], p->d0[((p->d0_wrpos + 2) - _di2) & p->d0_mask], p->d0[((p->d0_wrpos + 3) - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[((p->d0_wrpos + 1) - _di1 - 1) & p->d0_mask], p->d0[((p->d0_wrpos + 2) - _di2 - 1) & p->d0_mask], p->d0[((p->d0_wrpos + 3) - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[((p->d0_wrpos + 1) - _di1 - 2) & p->d0_mask], p->d0[((p->d0_wrpos + 2) - _di2 - 2) & p->d0_mask], p->d0[((p->d0_wrpos + 3) - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if ((p->d0_wrpos + 1) < _di1 + 2) _r[1] = 0; if ((p->d0_wrpos + 2) < _di2 + 2) _r[2] = 0; if ((p->d0_wrpos + 3) < _di3 + 2) _r[3] = 0; return _r; }()) + [&]() -> f32x4 { auto _off = ((f32x4)(l_v71) + ((pgS0 ? *(f32x4u*)(&bv15) : (f32x4)(bv15)) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * convert<f32>(*(f64x4u*)(v76))))))))); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[((p->d0_wrpos + 1) - _di1 + 1) & p->d0_mask], p->d0[((p->d0_wrpos + 2) - _di2 + 1) & p->d0_mask], p->d0[((p->d0_wrpos + 3) - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[(p->d0_wrpos - _di0) & p->d0_mask], p->d0[((p->d0_wrpos + 1) - _di1) & p->d0_mask], p->d0[((p->d0_wrpos + 2) - _di2) & p->d0_mask], p->d0[((p->d0_wrpos + 3) - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[((p->d0_wrpos + 1) - _di1 - 1) & p->d0_mask], p->d0[((p->d0_wrpos + 2) - _di2 - 1) & p->d0_mask], p->d0[((p->d0_wrpos + 3) - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[((p->d0_wrpos + 1) - _di1 - 2) & p->d0_mask], p->d0[((p->d0_wrpos + 2) - _di2 - 2) & p->d0_mask], p->d0[((p->d0_wrpos + 3) - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if ((p->d0_wrpos + 1) < _di1 + 2) _r[1] = 0; if ((p->d0_wrpos + 2) < _di2 + 2) _r[2] = 0; if ((p->d0_wrpos + 3) < _di3 + 2) _r[3] = 0; return _r; }()) * (f32x4)(0.577f)) - *(f32x4u*)(in0)))); // 29 Sink outlet

		p->d0_wrpos += 4;
	}
	for (; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in3 = r_in3 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32& bv15 = r_bv15[(bi) * pgS0];
		f64& v76 = r_v76[bi];
		f64& v47 = r_v47[bi];
		f64& v18 = r_v18[bi];

		// LOOP  6 [0 1 2 4 5 7] Audio 1
		out0[0] = (in0[0] + (in3[0] * ((((tzpl_delay_cubic_z(p->d0, p->d0_wrpos, p->d0_mask, (l_v17 + (bv15 * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * f32(v18))))))))) + tzpl_delay_cubic_z(p->d0, p->d0_wrpos, p->d0_mask, (l_v42 + (bv15 * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * f32(v47)))))))))) + tzpl_delay_cubic_z(p->d0, p->d0_wrpos, p->d0_mask, (l_v71 + (bv15 * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * f32(v76)))))))))) * 0.577f) - in0[0]))); // 29 Sink outlet

		++p->d0_wrpos;
	}
	}
	}
	u_chorus_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_chorus_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_chorus_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_chorus_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_chorus_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_chorus_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_chorus_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_chorus_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_chorus_v0";
	def.funs = u_chorus_v0_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"rate", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 1000.0, 0.3, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"depth", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"m", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_chorus_0

// ---- variant 1: u_chorus(2)
namespace tzplv_u_chorus_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_chorus_v1_funs;

typedef struct u_chorus_v1 {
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

	// instance variables
	f32 v17;
	f32 v14;
	f32 v42;
	f32 v71;
	f64 v21;

	// block buffers (maxBlock rows)
	f32* bk15;
	f64* bk22;
	f64* bk51;
	f64* bk80;

	// delays
	f32 *d0[2];
	f64 d1[2];
	f64 d2[2];
	f64 d3[2];

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	// parameter groups: cached source versions
	u32 pgv2[2];
	u32 pgv1[2];
	u32 pgv3[2];
	u8 pg_first;

} u_chorus_v1;

u_chorus_v1* u_chorus_v1_alloc(int32_t maxBlock) {
	u_chorus_v1* p = (u_chorus_v1*)calloc(1, sizeof(u_chorus_v1));
	p->funs = u_chorus_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk15 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk22 = (f64*)calloc((size_t)maxBlock * 4, sizeof(f64));
	p->bk51 = (f64*)calloc((size_t)maxBlock * 4, sizeof(f64));
	p->bk80 = (f64*)calloc((size_t)maxBlock * 4, sizeof(f64));
	return p;
}

tzpl_SErr u_chorus_v1_free(u_chorus_v1* p) {
	tzpl_SErr u_chorus_v1_uninit(u_chorus_v1* p);
	u_chorus_v1_uninit(p);
	free(p->bin1);
	free(p->bin2);
	free(p->bk15);
	free(p->bk22);
	free(p->bk51);
	free(p->bk80);
	free(p);
	return tzpl_errNone;
}

static inline void u_chorus_v1_gather(u_chorus_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin2[i * 4 + c] = src[i];
	}
}

static inline void u_chorus_v1_scatter(u_chorus_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_chorus_v1_init(u_chorus_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;

	// LOOP  0 [] Init 1
	f32 v4 = (f32)(p->fs); // 1 FanOut
	f32 v11 = (0.018f * v4); // 2 FanOut
	p->v17 = (2.0f + v11); // 3 Rate
	p->v14 = (0.007f * v4); // 4 Rate
	p->v42 = (2.0f + v11); // 8 Rate
	p->v71 = (2.0f + v11); // 11 Rate
	p->v21 = f64((f32)(p->sd)); // 18 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil((0.035f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0[0] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[1] = (f32*)calloc(d0_size, sizeof(f32));
	p->d2[0] = 0.33f;
	p->d2[1] = 0.33f;
	p->d3[0] = 0.67f;
	p->d3[1] = 0.67f;
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_chorus_v1_uninit(u_chorus_v1* p) {
	free(p->d0[0]); p->d0[0] = nullptr;
	free(p->d0[1]); p->d0[1] = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_chorus_v1_reset(u_chorus_v1* p) {
	u_chorus_v1_uninit(p);
	u_chorus_v1_init(p);
	return tzpl_errNone;
}

void u_chorus_v1_process(u_chorus_v1* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd2 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pgd1 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pgd3 = 0;
	for (int c = 0; c < 2; ++c) {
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
	if (p->pg_first || pgd1) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 4 + c] = src[i];
	}
	if (p->pg_first || pgd2) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin2[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv15 = p->bk15;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv15 = r_bv15 + (bi) * pgS0 * 4;

		// LOOP  1 [0] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv15[i] = (p->v14 * in2[i]); // 6 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv15 = p->bk15;
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv15 = r_bv15 + (bi) * pgS0 * 4;

		// LOOP  1 [0] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv15[i] = (p->v14 * in2[i]); // 6 Rate
		}

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f64* __restrict r_bv22 = p->bk22;
	f64* __restrict r_bv51 = p->bk51;
	f64* __restrict r_bv80 = p->bk80;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f64* bv22 = r_bv22 + (bi) * pgS1 * 4;
		f64* bv51 = r_bv51 + (bi) * pgS1 * 4;
		f64* bv80 = r_bv80 + (bi) * pgS1 * 4;

		// LOOP  5 [0] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv22[i] = (f64(in1[i]) * p->v21); // 19 Rate
			bv51[i] = (f64((in1[i] * 0.87f)) * p->v21); // 22 Rate
			bv80[i] = (f64((in1[i] * 1.13f)) * p->v21); // 25 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f64* __restrict r_bv22 = p->bk22;
	f64* __restrict r_bv51 = p->bk51;
	f64* __restrict r_bv80 = p->bk80;
		f32* in1 = r_in1 + (bi) * 4;
		f64* bv22 = r_bv22 + (bi) * pgS1 * 4;
		f64* bv51 = r_bv51 + (bi) * pgS1 * 4;
		f64* bv80 = r_bv80 + (bi) * pgS1 * 4;

		// LOOP  5 [0] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv22[i] = (f64(in1[i]) * p->v21); // 19 Rate
			bv51[i] = (f64((in1[i] * 0.87f)) * p->v21); // 22 Rate
			bv80[i] = (f64((in1[i] * 1.13f)) * p->v21); // 25 Rate
		}

	}
	{
	alignas(32) f64 l_d1[2]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	alignas(32) f64 l_d2[2]; std::memcpy(l_d2, p->d2, sizeof l_d2);
	alignas(32) f64 l_d3[2]; std::memcpy(l_d3, p->d3, sizeof l_d3);
	auto const l_v17 = p->v17;
	auto const l_v42 = p->v42;
	auto const l_v71 = p->v71;
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_in3 = (f32* const*)p->ins[3].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_bv15 = p->bk15;
	f64* __restrict r_bv22 = p->bk22;
	f64* __restrict r_bv51 = p->bk51;
	f64* __restrict r_bv80 = p->bk80;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv15 = r_bv15 + (bi) * pgS0 * 4;
		f64* bv22 = r_bv22 + (bi) * pgS1 * 4;
		f64* bv51 = r_bv51 + (bi) * pgS1 * 4;
		f64* bv80 = r_bv80 + (bi) * pgS1 * 4;

		// LOOP  2 [0 1 4 5] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f64 v18 = l_d1[i]; // 7 FanOut
			f64 v47 = l_d2[i]; // 10 FanOut
			f64 v76 = l_d3[i]; // 13 FanOut
			r_out0[i][bi] = (r_in0[i][bi] + (r_in3[i][bi] * ((((tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, (l_v17 + (bv15[i] * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * f32(v18))))))))) + tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, (l_v42 + (bv15[i] * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * f32(v47)))))))))) + tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, (l_v71 + (bv15[i] * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * f32(v76)))))))))) * 0.577f) - r_in0[i][bi]))); // 29 Sink outlet
			p->d0[i][p->d0_wrpos & p->d0_mask] = r_in0[i][bi]; // 16
			f64 v23 = (v18 + bv22[i]); // 20 FanOut
			l_d1[i] = (v23 - std::floor(v23)); // 21
			f64 v52 = (v47 + bv51[i]); // 23 FanOut
			l_d2[i] = (v52 - std::floor(v52)); // 24
			f64 v81 = (v76 + bv80[i]); // 26 FanOut
			l_d3[i] = (v81 - std::floor(v81)); // 27
		}

		++p->d0_wrpos;
	}
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	std::memcpy(p->d2, l_d2, sizeof l_d2);
	std::memcpy(p->d3, l_d3, sizeof l_d3);
	}
	u_chorus_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_chorus_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_chorus_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_chorus_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_chorus_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_chorus_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_chorus_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_chorus_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_chorus_v1";
	def.funs = u_chorus_v1_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"rate", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 1000.0, 0.3, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"depth", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"m", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_chorus_1

// ---- the general body: any other arguments
namespace tzplv_u_chorus_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_chorus_g_funs;

typedef struct u_chorus_g {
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
	f32 v17;
	f32 v14;
	f32 v42;
	f32 v71;
	f64 v21;

	// block buffers (maxBlock rows)
	f32* bk15;
	f64* bk22;
	f64* bk51;
	f64* bk80;

	// delays
	f32** d0;
	f64* d1;
	f64* d2;
	f64* d3;

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	// parameter groups: cached source versions
	u32* pgv2;
	u32* pgv1;
	u32* pgv3;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_chorus_g;

static void u_chorus_g_release(u_chorus_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bout0);
	free(p->bk15);
	free(p->bk22);
	free(p->bk51);
	free(p->bk80);
	free(p->d0);
	free(p->d1);
	free(p->d2);
	free(p->d3);
	free(p->pgv2);
	free(p->pgv1);
	free(p->pgv3);
	free(p);
}

u_chorus_g* u_chorus_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_chorus_g* p = (u_chorus_g*)calloc(1, sizeof(u_chorus_g));
	if (!p) return nullptr;
	p->funs = u_chorus_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin3 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk15 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk22 = (f64*)calloc((size_t)maxBlock * p->nd0p, sizeof(f64))) != nullptr;
	ok &= (p->bk51 = (f64*)calloc((size_t)maxBlock * p->nd0p, sizeof(f64))) != nullptr;
	ok &= (p->bk80 = (f64*)calloc((size_t)maxBlock * p->nd0p, sizeof(f64))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->d2 = (decltype(p->d2))voice_calloc((size_t)(p->nd0p), sizeof(*p->d2))) != nullptr;
	ok &= (p->d3 = (decltype(p->d3))voice_calloc((size_t)(p->nd0p), sizeof(*p->d3))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv2))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->pgv3 = (decltype(p->pgv3))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv3))) != nullptr;
	if (!ok) { u_chorus_g_release(p); return nullptr; }
	return p;
}

u_chorus_g* u_chorus_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_chorus_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_chorus_g_free(u_chorus_g* p) {
	tzpl_SErr u_chorus_g_uninit(u_chorus_g* p);
	u_chorus_g_uninit(p);
	u_chorus_g_release(p);
	return tzpl_errNone;
}

static inline void u_chorus_g_gather(u_chorus_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, from, count, p->bin3);
}

static inline void u_chorus_g_scatter(u_chorus_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_chorus_g_init(u_chorus_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;

	// LOOP  0 [] Init 1
	f32 v4 = (f32)(p->fs); // 1 FanOut
	f32 v11 = (0.018f * v4); // 2 FanOut
	p->v17 = (2.0f + v11); // 3 Rate
	p->v14 = (0.007f * v4); // 4 Rate
	p->v42 = (2.0f + v11); // 8 Rate
	p->v71 = (2.0f + v11); // 11 Rate
	p->v21 = f64((f32)(p->sd)); // 18 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil((0.035f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	for (int c = 0; c < p->nd0p; ++c) p->d0[c] = c <= p->nd0 ? (f32*)calloc(d0_size, sizeof(f32)) : p->d0[p->nd0];
	for (int c = 0; c < p->nd0; ++c) p->d2[c] = 0.33f;
	for (int c = 0; c < p->nd0; ++c) p->d3[c] = 0.67f;
	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv3, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_chorus_g_uninit(u_chorus_g* p) {
	for (int c = 0; c < p->nd0p; ++c) { if (c <= p->nd0) free(p->d0[c]); p->d0[c] = nullptr; }
	return tzpl_errNone;
}

tzpl_SErr u_chorus_g_reset(u_chorus_g* p) {
	u_chorus_g_uninit(p);
	u_chorus_g_init(p);
	return tzpl_errNone;
}

void u_chorus_g_process(u_chorus_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd2 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pgd1 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pgd3 = 0;
	for (int c = 0; c < p->nd0; ++c) {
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
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	if (p->pg_first || pgd2) tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, off, n, p->bin3);
	if (pg0 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv15 = p->bk15;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv15 = r_bv15 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [0] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv15[i]) = ((f32x4)(p->v14) * *(f32x4*)(&in2[i])); // 6 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv15 = p->bk15;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv15 = r_bv15 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [0] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv15[i]) = ((f32x4)(p->v14) * *(f32x4*)(&in2[i])); // 6 Rate
		}

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f64* __restrict r_bv22 = p->bk22;
	f64* __restrict r_bv51 = p->bk51;
	f64* __restrict r_bv80 = p->bk80;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f64* bv22 = r_bv22 + (bi) * pgS1 * p->nd0p;
		f64* bv51 = r_bv51 + (bi) * pgS1 * p->nd0p;
		f64* bv80 = r_bv80 + (bi) * pgS1 * p->nd0p;

		// LOOP  5 [0] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f64x4*)(&bv22[i]) = (convert<f64>(*(f32x4*)(&in1[i])) * (f64x4)(p->v21)); // 19 Rate
			*(f64x4*)(&bv51[i]) = (convert<f64>((*(f32x4*)(&in1[i]) * (f32x4)(0.87f))) * (f64x4)(p->v21)); // 22 Rate
			*(f64x4*)(&bv80[i]) = (convert<f64>((*(f32x4*)(&in1[i]) * (f32x4)(1.13f))) * (f64x4)(p->v21)); // 25 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f64* __restrict r_bv22 = p->bk22;
	f64* __restrict r_bv51 = p->bk51;
	f64* __restrict r_bv80 = p->bk80;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f64* bv22 = r_bv22 + (bi) * pgS1 * p->nd0p;
		f64* bv51 = r_bv51 + (bi) * pgS1 * p->nd0p;
		f64* bv80 = r_bv80 + (bi) * pgS1 * p->nd0p;

		// LOOP  5 [0] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f64x4*)(&bv22[i]) = (convert<f64>(*(f32x4*)(&in1[i])) * (f64x4)(p->v21)); // 19 Rate
			*(f64x4*)(&bv51[i]) = (convert<f64>((*(f32x4*)(&in1[i]) * (f32x4)(0.87f))) * (f64x4)(p->v21)); // 22 Rate
			*(f64x4*)(&bv80[i]) = (convert<f64>((*(f32x4*)(&in1[i]) * (f32x4)(1.13f))) * (f64x4)(p->v21)); // 25 Rate
		}

	}
	{
	auto const l_v17 = p->v17;
	auto const l_v42 = p->v42;
	auto const l_v71 = p->v71;
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_bv15 = p->bk15;
	f64* __restrict r_bv22 = p->bk22;
	f64* __restrict r_bv51 = p->bk51;
	f64* __restrict r_bv80 = p->bk80;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f32* bv15 = r_bv15 + (bi) * pgS0 * p->nd0p;
		f64* bv22 = r_bv22 + (bi) * pgS1 * p->nd0p;
		f64* bv51 = r_bv51 + (bi) * pgS1 * p->nd0p;
		f64* bv80 = r_bv80 + (bi) * pgS1 * p->nd0p;

		// LOOP  2 [0 1 4 5] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f64x4 v18 = *(f64x4*)(&p->d1[i]); // 7 FanOut
			f64x4 v47 = *(f64x4*)(&p->d2[i]); // 10 FanOut
			f64x4 v76 = *(f64x4*)(&p->d3[i]); // 13 FanOut
			*(f32x4*)&out0[i] = (*(f32x4*)(&in0[i]) + (*(f32x4*)(&in3[i]) * (((([&]() -> f32x4 { auto _off = ((f32x4)(l_v17) + (*(f32x4*)(&bv15[i]) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * convert<f32>(v18)))))))); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 + 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 + 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 2) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if (p->d0_wrpos < _di1 + 2) _r[1] = 0; if (p->d0_wrpos < _di2 + 2) _r[2] = 0; if (p->d0_wrpos < _di3 + 2) _r[3] = 0; return _r; }() + [&]() -> f32x4 { auto _off = ((f32x4)(l_v42) + (*(f32x4*)(&bv15[i]) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * convert<f32>(v47)))))))); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 + 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 + 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 2) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if (p->d0_wrpos < _di1 + 2) _r[1] = 0; if (p->d0_wrpos < _di2 + 2) _r[2] = 0; if (p->d0_wrpos < _di3 + 2) _r[3] = 0; return _r; }()) + [&]() -> f32x4 { auto _off = ((f32x4)(l_v71) + (*(f32x4*)(&bv15[i]) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * convert<f32>(v76)))))))); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 + 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 + 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 2) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if (p->d0_wrpos < _di1 + 2) _r[1] = 0; if (p->d0_wrpos < _di2 + 2) _r[2] = 0; if (p->d0_wrpos < _di3 + 2) _r[3] = 0; return _r; }()) * (f32x4)(0.577f)) - *(f32x4*)(&in0[i])))); // 29 Sink outlet
			f32x4 _dw0 = *(f32x4*)(&in0[i]); // 16 DelayWrite
			p->d0[i + 0][p->d0_wrpos & p->d0_mask] = _dw0[0];
			p->d0[i + 1][p->d0_wrpos & p->d0_mask] = _dw0[1];
			p->d0[i + 2][p->d0_wrpos & p->d0_mask] = _dw0[2];
			p->d0[i + 3][p->d0_wrpos & p->d0_mask] = _dw0[3];
			f64x4 v23 = (v18 + *(f64x4*)(&bv22[i])); // 20 FanOut
			*(f64x4*)(&p->d1[i]) = (v23 - floor(v23)); // 21 DelayWrite
			f64x4 v52 = (v47 + *(f64x4*)(&bv51[i])); // 23 FanOut
			*(f64x4*)(&p->d2[i]) = (v52 - floor(v52)); // 24 DelayWrite
			f64x4 v81 = (v76 + *(f64x4*)(&bv80[i])); // 26 FanOut
			*(f64x4*)(&p->d3[i]) = (v81 - floor(v81)); // 27 DelayWrite
		}

		++p->d0_wrpos;
	}
	}
	u_chorus_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_chorus_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_chorus_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_chorus_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_chorus_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_chorus_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_chorus_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_chorus_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_chorus_g";
	def.funs = u_chorus_g_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"rate", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 1000.0, 0.3, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"depth", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"m", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_chorus_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	tzpl_ArgDefList list = {1, args, u_chorus_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_chorus_g_allocArgs};
	return list;
}



} // namespace tzplv_u_chorus_g

namespace {
struct u_chorus_Variants {
	tzpl_SynthDef defs[2];
	u_chorus_Variants() {
		defs[0] = tzplv_u_chorus_0::load();
		defs[1] = tzplv_u_chorus_1::load();
	}
};
u_chorus_Variants const& u_chorus_variants() { static u_chorus_Variants v; return v; }
const int64_t u_chorus_variantArgs[2][1] = {
	{1},
	{2},
};
int u_chorus_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_chorus_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_chorus_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_chorus_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_chorus_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_chorus_findVariant(a);
	if (k < 0) return tzplv_u_chorus_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_chorus_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_chorus_variants().defs[0];
	def.name = "u_chorus";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_chorus_shapes, u_chorus_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_chorus = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
