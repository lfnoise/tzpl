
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

extern tzpl_SynthFuns u_fxGranulator_funs;

typedef struct u_fxGranulator {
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
	f32 v5;
	f32 v22;
	f64 v28;

	// block buffers (maxBlock rows)
	f64* rc0_x;
	f64* rc0_a;
	f64* rc0_b;
	f64* rc0_w;
	f64* rc2_x;
	f64* rc2_a;
	f64* rc2_b;
	f64* rc2_w;
	f64* rc4_x;
	f64* rc4_a;
	f64* rc4_b;
	f64* rc4_w;
	f64* rc6_x;
	f64* rc6_a;
	f64* rc6_b;
	f64* rc6_w;
	f32* bk19;
	f32* bk37;
	f32* bk79;
	f32* bk122;
	f32* bk165;
	f32* bk50;
	f64* bk29;
	f32* bk15;
	f32* bk53;
	f32* bk95;
	f32* bk138;
	f32* bk181;
	f64* bt153;
	f64* bt110;
	f64* bt67;
	f64* bt25;
	f32* bt60;
	f32* bt63;
	f32* bt102;
	f32* bt105;
	f32* bt145;
	f32* bt148;
	f32* bt188;
	f32* bt191;

	// delays
	f32 *d0[2];
	f64 d1;
	f32 d2;
	f32 d3;
	f64 d4;
	f32 d5;
	f32 d6;
	f64 d7;
	f32 d8;
	f32 d9;
	f64 d10;
	f32 d11;
	f32 d12;

	u64 d0_wrpos;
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
	u64 d12_mask;
	// parameter groups: cached source versions
	u32 pgv2[1];
	u32 pgv1[1];
	u32 pgv3[1];
	u32 pgv4[1];
	u8 pg_first;

} u_fxGranulator;

u_fxGranulator* u_fxGranulator_alloc(int32_t maxBlock) {
	u_fxGranulator* p = (u_fxGranulator*)calloc(1, sizeof(u_fxGranulator));
	p->funs = u_fxGranulator_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk19 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk37 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk79 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk122 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk165 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk50 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk29 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk15 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk53 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk95 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk138 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk181 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt153 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt110 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt67 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt25 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt60 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt63 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt102 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt105 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt145 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt148 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt188 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt191 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	p->rc2_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc2_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc2_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc2_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	p->rc4_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc4_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc4_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc4_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	p->rc6_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc6_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc6_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc6_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	return p;
}

tzpl_SErr u_fxGranulator_free(u_fxGranulator* p) {
	tzpl_SErr u_fxGranulator_uninit(u_fxGranulator* p);
	u_fxGranulator_uninit(p);
	free(p->bk19);
	free(p->bk37);
	free(p->bk79);
	free(p->bk122);
	free(p->bk165);
	free(p->bk50);
	free(p->bk29);
	free(p->bk15);
	free(p->bk53);
	free(p->bk95);
	free(p->bk138);
	free(p->bk181);
	free(p->bt153);
	free(p->bt110);
	free(p->bt67);
	free(p->bt25);
	free(p->bt60);
	free(p->bt63);
	free(p->bt102);
	free(p->bt105);
	free(p->bt145);
	free(p->bt148);
	free(p->bt188);
	free(p->bt191);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p->rc2_x);
	free(p->rc2_a);
	free(p->rc2_b);
	free(p->rc2_w);
	free(p->rc4_x);
	free(p->rc4_a);
	free(p->rc4_b);
	free(p->rc4_w);
	free(p->rc6_x);
	free(p->rc6_a);
	free(p->rc6_b);
	free(p->rc6_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxGranulator_gather(u_fxGranulator* p, i32 from, i32 count) {
}

static inline void u_fxGranulator_scatter(u_fxGranulator* p, i32 from, i32 count) {
}

tzpl_SErr u_fxGranulator_init(u_fxGranulator* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;
	static f32 z4[1] = {}; f32* in4 = z4; (void)in4;

	// LOOP  0 [] Init 1
	p->v5 = (f32)(p->fs); // 1 Rate
	p->v22 = (1.04f * p->v5); // 14 Rate
	p->v28 = f64((f32)(p->sd)); // 40 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil((1.05f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0[0] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[1] = (f32*)calloc(d0_size, sizeof(f32));
	p->d1 = 0.0f;
	p->d4 = 0.25f;
	p->d7 = 0.5f;
	p->d10 = 0.75f;
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv4, 0xff, sizeof(p->pgv4));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxGranulator_uninit(u_fxGranulator* p) {
	free(p->d0[0]); p->d0[0] = nullptr;
	free(p->d0[1]); p->d0[1] = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_fxGranulator_reset(u_fxGranulator* p) {
	u_fxGranulator_uninit(p);
	u_fxGranulator_init(p);
	return tzpl_errNone;
}

void u_fxGranulator_process(u_fxGranulator* p, i32 off, i32 n) {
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
	u8 pgd4 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[4].isConst[c];
		u32 v = p->ins[4].version[c];
		u8 d = !k ? 2 : (v != p->pgv4[c] ? 1 : 0);
		if (d > pgd4) pgd4 = d;
		p->pgv4[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3});
	u8 pg3 = std::max<u8>({p->pg_first, pgd4});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv19 = p->bk19;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv79 = p->bk79;
	f32* __restrict r_bv122 = p->bk122;
	f32* __restrict r_bv165 = p->bk165;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv19 = r_bv19[(bi) * pgS0];
		f32& bv37 = r_bv37[(bi) * pgS0];
		f32& bv79 = r_bv79[(bi) * pgS0];
		f32& bv122 = r_bv122[(bi) * pgS0];
		f32& bv165 = r_bv165[(bi) * pgS0];

		// LOOP  4 [0] Block 1
		bv19 = (std::min(in2[0], 1.0f) * p->v5); // 6 Rate
		bv37 = (0.13855769f * bv19); // 7 Rate
		bv79 = (0.3948522f * bv19); // 19 Rate
		bv122 = (0.33199292f * bv19); // 26 Rate
		bv165 = (0.14008833f * bv19); // 33 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv19 = p->bk19;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv79 = p->bk79;
	f32* __restrict r_bv122 = p->bk122;
	f32* __restrict r_bv165 = p->bk165;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv19 = r_bv19[(bi) * pgS0];
		f32& bv37 = r_bv37[(bi) * pgS0];
		f32& bv79 = r_bv79[(bi) * pgS0];
		f32& bv122 = r_bv122[(bi) * pgS0];
		f32& bv165 = r_bv165[(bi) * pgS0];

		// LOOP  4 [0] Block 1
		bv19 = (std::min(in2[0], 1.0f) * p->v5); // 6 Rate
		bv37 = (0.13855769f * bv19); // 7 Rate
		bv79 = (0.3948522f * bv19); // 19 Rate
		bv122 = (0.33199292f * bv19); // 26 Rate
		bv165 = (0.14008833f * bv19); // 33 Rate

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv50 = p->bk50;
	f64* __restrict r_bv29 = p->bk29;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv50 = r_bv50[(bi) * pgS1];
		f64& bv29 = r_bv29[(bi) * pgS1];

		// LOOP  5 [0] Block 1
		bv50 = (p->v5 / in1[0]); // 10 Rate
		bv29 = (f64(in1[0]) * p->v28); // 41 Rate

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv50 = p->bk50;
	f64* __restrict r_bv29 = p->bk29;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv50 = r_bv50[(bi) * pgS1];
		f64& bv29 = r_bv29[(bi) * pgS1];

		// LOOP  5 [0] Block 1
		bv50 = (p->v5 / in1[0]); // 10 Rate
		bv29 = (f64(in1[0]) * p->v28); // 41 Rate

	}
	if (pg2 == 2) {
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv15 = p->bk15;
	f32* __restrict r_bv53 = p->bk53;
	f32* __restrict r_bv95 = p->bk95;
	f32* __restrict r_bv138 = p->bk138;
	f32* __restrict r_bv181 = p->bk181;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv15 = r_bv15[(bi) * pgS2];
		f32& bv53 = r_bv53[(bi) * pgS2];
		f32& bv95 = r_bv95[(bi) * pgS2];
		f32& bv138 = r_bv138[(bi) * pgS2];
		f32& bv181 = r_bv181[(bi) * pgS2];

		// LOOP  6 [] Block 1
		bv15 = std::exp2((0.083333336f * in3[0])); // 12 Rate
		bv53 = (1.0f - bv15); // 13 Rate
		bv95 = (1.0f - bv15); // 21 Rate
		bv138 = (1.0f - bv15); // 28 Rate
		bv181 = (1.0f - bv15); // 35 Rate

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv15 = p->bk15;
	f32* __restrict r_bv53 = p->bk53;
	f32* __restrict r_bv95 = p->bk95;
	f32* __restrict r_bv138 = p->bk138;
	f32* __restrict r_bv181 = p->bk181;
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv15 = r_bv15[(bi) * pgS2];
		f32& bv53 = r_bv53[(bi) * pgS2];
		f32& bv95 = r_bv95[(bi) * pgS2];
		f32& bv138 = r_bv138[(bi) * pgS2];
		f32& bv181 = r_bv181[(bi) * pgS2];

		// LOOP  6 [] Block 1
		bv15 = std::exp2((0.083333336f * in3[0])); // 12 Rate
		bv53 = (1.0f - bv15); // 13 Rate
		bv95 = (1.0f - bv15); // 21 Rate
		bv138 = (1.0f - bv15); // 28 Rate
		bv181 = (1.0f - bv15); // 35 Rate

	}
	{ // recurrence 6: block form (scan+wrap)
	f64* __restrict r_x = p->rc6_x;
	f64* __restrict r_a = p->rc6_a;
	f64* __restrict r_b = p->rc6_b;
	f64* __restrict r_w = p->rc6_w + 1;
	{
	f64* __restrict r_bv29 = p->bk29;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv29 = r_bv29[(bi) * pgS1];
		r_x[bi] = bv29;
	}
	}
	f64 s = p->d10;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv29 = p->bk29;
	f64* __restrict r_v153 = p->bt153;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv29 = r_bv29[(bi) * pgS1];
		f64& v153 = r_v153[bi];
		f64 rv = r_w[bi - 1];

		// LOOP 11 [5] Audio 1
		v153 = rv; // 31 FanOut
		f64 v158 = (v153 + bv29); // 54 FanOut

	}
	}
	p->d10 = s;
	}
	{ // recurrence 4: block form (scan+wrap)
	f64* __restrict r_x = p->rc4_x;
	f64* __restrict r_a = p->rc4_a;
	f64* __restrict r_b = p->rc4_b;
	f64* __restrict r_w = p->rc4_w + 1;
	{
	f64* __restrict r_bv29 = p->bk29;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv29 = r_bv29[(bi) * pgS1];
		r_x[bi] = bv29;
	}
	}
	f64 s = p->d7;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv29 = p->bk29;
	f64* __restrict r_v110 = p->bt110;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv29 = r_bv29[(bi) * pgS1];
		f64& v110 = r_v110[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  9 [5] Audio 1
		v110 = rv; // 24 FanOut
		f64 v115 = (v110 + bv29); // 50 FanOut

	}
	}
	p->d7 = s;
	}
	{ // recurrence 2: block form (scan+wrap)
	f64* __restrict r_x = p->rc2_x;
	f64* __restrict r_a = p->rc2_a;
	f64* __restrict r_b = p->rc2_b;
	f64* __restrict r_w = p->rc2_w + 1;
	{
	f64* __restrict r_bv29 = p->bk29;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv29 = r_bv29[(bi) * pgS1];
		r_x[bi] = bv29;
	}
	}
	f64 s = p->d4;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv29 = p->bk29;
	f64* __restrict r_v67 = p->bt67;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv29 = r_bv29[(bi) * pgS1];
		f64& v67 = r_v67[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  7 [5] Audio 1
		v67 = rv; // 17 FanOut
		f64 v72 = (v67 + bv29); // 46 FanOut

	}
	}
	p->d4 = s;
	}
	{ // recurrence 0: block form (scan+wrap)
	f64* __restrict r_x = p->rc0_x;
	f64* __restrict r_a = p->rc0_a;
	f64* __restrict r_b = p->rc0_b;
	f64* __restrict r_w = p->rc0_w + 1;
	{
	f64* __restrict r_bv29 = p->bk29;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv29 = r_bv29[(bi) * pgS1];
		r_x[bi] = bv29;
	}
	}
	f64 s = p->d1;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv29 = p->bk29;
	f64* __restrict r_v25 = p->bt25;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv29 = r_bv29[(bi) * pgS1];
		f64& v25 = r_v25[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  2 [5] Audio 1
		v25 = rv; // 3 FanOut
		f64 v30 = (v25 + bv29); // 42 FanOut

	}
	}
	p->d1 = s;
	}
	{
	f32 l_d2 = p->d2;
	f32 l_d3 = p->d3;
	auto const l_v22 = p->v22;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv50 = p->bk50;
	f32* __restrict r_bv53 = p->bk53;
	f64* __restrict r_v25 = p->bt25;
	f32* __restrict r_v60 = p->bt60;
	f32* __restrict r_v63 = p->bt63;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv37 = r_bv37[(bi) * pgS0];
		f32& bv50 = r_bv50[(bi) * pgS1];
		f32& bv53 = r_bv53[(bi) * pgS2];
		f64& v25 = r_v25[bi];
		f32& v60 = r_v60[bi];
		f32& v63 = r_v63[bi];

		// LOOP  3 [0 2 4 5 6] Audio 1
		f32 v35 = f32(v25); // 4 FanOut
		f32 v47 = (((std::abs((v35 - l_d2)) > 0.5f) > 0.0f) ? bv37 : l_d3); // 8 FanOut
		v60 = std::min(std::max(((v47 + ((v35 * bv50) * bv53)) + 2.0f), 2.0f), l_v22); // 15 Broadcast
		f32 v62 = tzpl_sinpi(v35); // 59 FanOut
		v63 = (v62 * v62); // 60 Broadcast
		l_d2 = v35; // 44
		l_d3 = v47; // 45

	}
	p->d2 = l_d2;
	p->d3 = l_d3;
	}
	{
	f32 l_d5 = p->d5;
	f32 l_d6 = p->d6;
	auto const l_v22 = p->v22;
	f32* __restrict r_bv79 = p->bk79;
	f32* __restrict r_bv50 = p->bk50;
	f32* __restrict r_bv95 = p->bk95;
	f64* __restrict r_v67 = p->bt67;
	f32* __restrict r_v102 = p->bt102;
	f32* __restrict r_v105 = p->bt105;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv79 = r_bv79[(bi) * pgS0];
		f32& bv50 = r_bv50[(bi) * pgS1];
		f32& bv95 = r_bv95[(bi) * pgS2];
		f64& v67 = r_v67[bi];
		f32& v102 = r_v102[bi];
		f32& v105 = r_v105[bi];

		// LOOP  8 [0 4 5 6 7] Audio 1
		f32 v77 = f32(v67); // 18 FanOut
		f32 v89 = (((std::abs((v77 - l_d5)) > 0.5f) > 0.0f) ? bv79 : l_d6); // 20 FanOut
		v102 = std::min(std::max(((v89 + ((v77 * bv50) * bv95)) + 2.0f), 2.0f), l_v22); // 22 Broadcast
		f32 v104 = tzpl_sinpi(v77); // 61 FanOut
		v105 = (v104 * v104); // 62 Broadcast
		l_d5 = v77; // 48
		l_d6 = v89; // 49

	}
	p->d5 = l_d5;
	p->d6 = l_d6;
	}
	{
	f32 l_d8 = p->d8;
	f32 l_d9 = p->d9;
	auto const l_v22 = p->v22;
	f32* __restrict r_bv122 = p->bk122;
	f32* __restrict r_bv50 = p->bk50;
	f32* __restrict r_bv138 = p->bk138;
	f64* __restrict r_v110 = p->bt110;
	f32* __restrict r_v145 = p->bt145;
	f32* __restrict r_v148 = p->bt148;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv122 = r_bv122[(bi) * pgS0];
		f32& bv50 = r_bv50[(bi) * pgS1];
		f32& bv138 = r_bv138[(bi) * pgS2];
		f64& v110 = r_v110[bi];
		f32& v145 = r_v145[bi];
		f32& v148 = r_v148[bi];

		// LOOP 10 [0 4 5 6 9] Audio 1
		f32 v120 = f32(v110); // 25 FanOut
		f32 v132 = (((std::abs((v120 - l_d8)) > 0.5f) > 0.0f) ? bv122 : l_d9); // 27 FanOut
		v145 = std::min(std::max(((v132 + ((v120 * bv50) * bv138)) + 2.0f), 2.0f), l_v22); // 29 Broadcast
		f32 v147 = tzpl_sinpi(v120); // 63 FanOut
		v148 = (v147 * v147); // 64 Broadcast
		l_d8 = v120; // 52
		l_d9 = v132; // 53

	}
	p->d8 = l_d8;
	p->d9 = l_d9;
	}
	{
	f32 l_d11 = p->d11;
	f32 l_d12 = p->d12;
	auto const l_v22 = p->v22;
	f32* __restrict r_bv165 = p->bk165;
	f32* __restrict r_bv50 = p->bk50;
	f32* __restrict r_bv181 = p->bk181;
	f64* __restrict r_v153 = p->bt153;
	f32* __restrict r_v188 = p->bt188;
	f32* __restrict r_v191 = p->bt191;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv165 = r_bv165[(bi) * pgS0];
		f32& bv50 = r_bv50[(bi) * pgS1];
		f32& bv181 = r_bv181[(bi) * pgS2];
		f64& v153 = r_v153[bi];
		f32& v188 = r_v188[bi];
		f32& v191 = r_v191[bi];

		// LOOP 12 [0 4 5 6 11] Audio 1
		f32 v163 = f32(v153); // 32 FanOut
		f32 v175 = (((std::abs((v163 - l_d11)) > 0.5f) > 0.0f) ? bv165 : l_d12); // 34 FanOut
		v188 = std::min(std::max(((v175 + ((v163 * bv50) * bv181)) + 2.0f), 2.0f), l_v22); // 36 Broadcast
		f32 v190 = tzpl_sinpi(v163); // 65 FanOut
		v191 = (v190 * v190); // 66 Broadcast
		l_d11 = v163; // 56
		l_d12 = v175; // 57

	}
	p->d11 = l_d11;
	p->d12 = l_d12;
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
	f32* __restrict r_in4 = (f32*)p->ins[4].chans[0];
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v60 = p->bt60;
	f32* __restrict r_v63 = p->bt63;
	f32* __restrict r_v102 = p->bt102;
	f32* __restrict r_v105 = p->bt105;
	f32* __restrict r_v145 = p->bt145;
	f32* __restrict r_v148 = p->bt148;
	f32* __restrict r_v188 = p->bt188;
	f32* __restrict r_v191 = p->bt191;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f32* in4 = r_in4 + (bi) * 1;
		f32* v60 = r_v60 + (bi);
		f32* v63 = r_v63 + (bi);
		f32* v102 = r_v102 + (bi);
		f32* v105 = r_v105 + (bi);
		f32* v145 = r_v145 + (bi);
		f32* v148 = r_v148 + (bi);
		f32* v188 = r_v188 + (bi);
		f32* v191 = r_v191 + (bi);

		// LOOP 13 [3 8 10 12 14] Audio 2
		for (usize i = 0; i < 2; ++i) {
			*(f32x4u*)(r_out0[i] + bi) = (*(f32x4u*)(r_in0[i] + bi) + (*(f32x4u*)(in4) * (((((([&]() -> f32x4 { auto _off = *(f32x4u*)(v60); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if ((p->d0_wrpos + 1) < _di1 + 2) _r[1] = 0; if ((p->d0_wrpos + 2) < _di2 + 2) _r[2] = 0; if ((p->d0_wrpos + 3) < _di3 + 2) _r[3] = 0; return _r; }() * *(f32x4u*)(v63)) + ([&]() -> f32x4 { auto _off = *(f32x4u*)(v102); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if ((p->d0_wrpos + 1) < _di1 + 2) _r[1] = 0; if ((p->d0_wrpos + 2) < _di2 + 2) _r[2] = 0; if ((p->d0_wrpos + 3) < _di3 + 2) _r[3] = 0; return _r; }() * *(f32x4u*)(v105))) + ([&]() -> f32x4 { auto _off = *(f32x4u*)(v145); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if ((p->d0_wrpos + 1) < _di1 + 2) _r[1] = 0; if ((p->d0_wrpos + 2) < _di2 + 2) _r[2] = 0; if ((p->d0_wrpos + 3) < _di3 + 2) _r[3] = 0; return _r; }() * *(f32x4u*)(v148))) + ([&]() -> f32x4 { auto _off = *(f32x4u*)(v188); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 + 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 - 1) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 1) - _di1 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 2) - _di2 - 2) & p->d0_mask], p->d0[i][((p->d0_wrpos + 3) - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if ((p->d0_wrpos + 1) < _di1 + 2) _r[1] = 0; if ((p->d0_wrpos + 2) < _di2 + 2) _r[2] = 0; if ((p->d0_wrpos + 3) < _di3 + 2) _r[3] = 0; return _r; }() * *(f32x4u*)(v191))) * (f32x4)(0.6f)) - *(f32x4u*)(r_in0[i] + bi)))); // 67 Sink outlet
		}

		p->d0_wrpos += 4;
	}
	for (; bi < off + n; ++bi) {
		f32* in4 = r_in4 + (bi) * 1;
		f32& v60 = r_v60[bi];
		f32& v63 = r_v63[bi];
		f32& v102 = r_v102[bi];
		f32& v105 = r_v105[bi];
		f32& v145 = r_v145[bi];
		f32& v148 = r_v148[bi];
		f32& v188 = r_v188[bi];
		f32& v191 = r_v191[bi];

		// LOOP 13 [3 8 10 12 14] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (r_in0[i][bi] + (in4[0] * ((((((tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, v60) * v63) + (tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, v102) * v105)) + (tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, v145) * v148)) + (tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, v188) * v191)) * 0.6f) - r_in0[i][bi]))); // 67 Sink outlet
		}

		++p->d0_wrpos;
	}
	}
	}
	u_fxGranulator_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxGranulator_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxGranulator_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxGranulator_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxGranulator_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxGranulator_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxGranulator_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxGranulator_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxGranulator";
	def.funs = u_fxGranulator_funs;
	def.num_ins = 5;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"rate", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {1.0, 100.0, 12.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"spread", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.25, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"pitch", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {-24.0, 24.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxGranulator = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
