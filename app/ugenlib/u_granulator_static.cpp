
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

// ---- variant 0: u_granulator(1)
namespace tzplv_u_granulator_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_granulator_v0_funs;

typedef struct u_granulator_v0 {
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
	f32 v8;
	f32 v24;
	f64 v30;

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
	f32* bk20;
	f32* bk39;
	f32* bk81;
	f32* bk124;
	f32* bk167;
	f32* bk52;
	f64* bk31;
	f32* bk17;
	f32* bk55;
	f32* bk97;
	f32* bk140;
	f32* bk183;
	f64* bt155;
	f64* bt112;
	f64* bt69;
	f64* bt27;
	f32* bt37;
	f32* bt49;
	f32* bt64;
	f32* bt79;
	f32* bt91;
	f32* bt106;
	f32* bt122;
	f32* bt134;
	f32* bt149;

	// delays
	f32 *d0;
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

} u_granulator_v0;

u_granulator_v0* u_granulator_v0_alloc(int32_t maxBlock) {
	u_granulator_v0* p = (u_granulator_v0*)calloc(1, sizeof(u_granulator_v0));
	p->funs = u_granulator_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk20 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk39 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk81 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk124 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk167 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk52 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk31 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk17 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk55 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk97 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk140 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk183 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt155 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt112 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt69 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt27 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt37 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt49 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt64 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt79 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt91 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt106 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt122 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt134 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt149 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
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

tzpl_SErr u_granulator_v0_free(u_granulator_v0* p) {
	tzpl_SErr u_granulator_v0_uninit(u_granulator_v0* p);
	u_granulator_v0_uninit(p);
	free(p->bk20);
	free(p->bk39);
	free(p->bk81);
	free(p->bk124);
	free(p->bk167);
	free(p->bk52);
	free(p->bk31);
	free(p->bk17);
	free(p->bk55);
	free(p->bk97);
	free(p->bk140);
	free(p->bk183);
	free(p->bt155);
	free(p->bt112);
	free(p->bt69);
	free(p->bt27);
	free(p->bt37);
	free(p->bt49);
	free(p->bt64);
	free(p->bt79);
	free(p->bt91);
	free(p->bt106);
	free(p->bt122);
	free(p->bt134);
	free(p->bt149);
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

static inline void u_granulator_v0_gather(u_granulator_v0* p, i32 from, i32 count) {
}

static inline void u_granulator_v0_scatter(u_granulator_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_granulator_v0_init(u_granulator_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;
	static f32 z4[1] = {}; f32* in4 = z4; (void)in4;
	static f32 z5[1] = {}; f32* in5 = z5; (void)in5;

	// LOOP  0 [] Init 1
	p->v8 = (f32)(p->fs); // 2 Rate
	p->v24 = ((f32(((f32 const*)p->ins[5].chans[0])[0]) + 0.04f) * p->v8); // 15 Rate
	p->v30 = f64((f32)(p->sd)); // 37 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil(((f32(((f32 const*)p->ins[5].chans[0])[0]) + 0.05f) * (f32)(p->fs))))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0 = (f32*)calloc(d0_size, sizeof(f32));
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

tzpl_SErr u_granulator_v0_uninit(u_granulator_v0* p) {
	free(p->d0); p->d0 = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_granulator_v0_reset(u_granulator_v0* p) {
	u_granulator_v0_uninit(p);
	u_granulator_v0_init(p);
	return tzpl_errNone;
}

void u_granulator_v0_process(u_granulator_v0* p, i32 off, i32 n) {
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
	f32* __restrict r_in5 = (f32*)p->ins[5].chans[0];
	f32* __restrict r_bv20 = p->bk20;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv81 = p->bk81;
	f32* __restrict r_bv124 = p->bk124;
	f32* __restrict r_bv167 = p->bk167;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32* in5 = r_in5 + (bi) * 1;
		f32& bv20 = r_bv20[(bi) * pgS0];
		f32& bv39 = r_bv39[(bi) * pgS0];
		f32& bv81 = r_bv81[(bi) * pgS0];
		f32& bv124 = r_bv124[(bi) * pgS0];
		f32& bv167 = r_bv167[(bi) * pgS0];

		// LOOP  4 [0] Block 1
		bv20 = (std::min(in2[0], in5[0]) * p->v8); // 7 Rate
		bv39 = (0.7171758f * bv20); // 8 Rate
		bv81 = (0.9568629f * bv20); // 19 Rate
		bv124 = (0.22710314f * bv20); // 25 Rate
		bv167 = (0.47375545f * bv20); // 31 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_in5 = (f32*)p->ins[5].chans[0];
	f32* __restrict r_bv20 = p->bk20;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv81 = p->bk81;
	f32* __restrict r_bv124 = p->bk124;
	f32* __restrict r_bv167 = p->bk167;
		f32* in2 = r_in2 + (bi) * 1;
		f32* in5 = r_in5 + (bi) * 1;
		f32& bv20 = r_bv20[(bi) * pgS0];
		f32& bv39 = r_bv39[(bi) * pgS0];
		f32& bv81 = r_bv81[(bi) * pgS0];
		f32& bv124 = r_bv124[(bi) * pgS0];
		f32& bv167 = r_bv167[(bi) * pgS0];

		// LOOP  4 [0] Block 1
		bv20 = (std::min(in2[0], in5[0]) * p->v8); // 7 Rate
		bv39 = (0.7171758f * bv20); // 8 Rate
		bv81 = (0.9568629f * bv20); // 19 Rate
		bv124 = (0.22710314f * bv20); // 25 Rate
		bv167 = (0.47375545f * bv20); // 31 Rate

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv52 = p->bk52;
	f64* __restrict r_bv31 = p->bk31;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv52 = r_bv52[(bi) * pgS1];
		f64& bv31 = r_bv31[(bi) * pgS1];

		// LOOP  5 [0] Block 1
		bv52 = (p->v8 / in1[0]); // 11 Rate
		bv31 = (f64(in1[0]) * p->v30); // 38 Rate

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv52 = p->bk52;
	f64* __restrict r_bv31 = p->bk31;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv52 = r_bv52[(bi) * pgS1];
		f64& bv31 = r_bv31[(bi) * pgS1];

		// LOOP  5 [0] Block 1
		bv52 = (p->v8 / in1[0]); // 11 Rate
		bv31 = (f64(in1[0]) * p->v30); // 38 Rate

	}
	if (pg2 == 2) {
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv17 = p->bk17;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv97 = p->bk97;
	f32* __restrict r_bv140 = p->bk140;
	f32* __restrict r_bv183 = p->bk183;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv17 = r_bv17[(bi) * pgS2];
		f32& bv55 = r_bv55[(bi) * pgS2];
		f32& bv97 = r_bv97[(bi) * pgS2];
		f32& bv140 = r_bv140[(bi) * pgS2];
		f32& bv183 = r_bv183[(bi) * pgS2];

		// LOOP  6 [] Block 1
		bv17 = std::exp2((0.083333336f * in3[0])); // 13 Rate
		bv55 = (1.0f - bv17); // 14 Rate
		bv97 = (1.0f - bv17); // 21 Rate
		bv140 = (1.0f - bv17); // 27 Rate
		bv183 = (1.0f - bv17); // 33 Rate

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv17 = p->bk17;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv97 = p->bk97;
	f32* __restrict r_bv140 = p->bk140;
	f32* __restrict r_bv183 = p->bk183;
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv17 = r_bv17[(bi) * pgS2];
		f32& bv55 = r_bv55[(bi) * pgS2];
		f32& bv97 = r_bv97[(bi) * pgS2];
		f32& bv140 = r_bv140[(bi) * pgS2];
		f32& bv183 = r_bv183[(bi) * pgS2];

		// LOOP  6 [] Block 1
		bv17 = std::exp2((0.083333336f * in3[0])); // 13 Rate
		bv55 = (1.0f - bv17); // 14 Rate
		bv97 = (1.0f - bv17); // 21 Rate
		bv140 = (1.0f - bv17); // 27 Rate
		bv183 = (1.0f - bv17); // 33 Rate

	}
	{ // recurrence 6: block form (scan+wrap)
	f64* __restrict r_x = p->rc6_x;
	f64* __restrict r_a = p->rc6_a;
	f64* __restrict r_b = p->rc6_b;
	f64* __restrict r_w = p->rc6_w + 1;
	{
	f64* __restrict r_bv31 = p->bk31;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv31 = r_bv31[(bi) * pgS1];
		r_x[bi] = bv31;
	}
	}
	f64 s = p->d10;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv31 = p->bk31;
	f64* __restrict r_v155 = p->bt155;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv31 = r_bv31[(bi) * pgS1];
		f64& v155 = r_v155[bi];
		f64 rv = r_w[bi - 1];

		// LOOP 11 [5] Audio 1
		v155 = rv; // 29 FanOut
		f64 v160 = (v155 + bv31); // 51 FanOut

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
	f64* __restrict r_bv31 = p->bk31;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv31 = r_bv31[(bi) * pgS1];
		r_x[bi] = bv31;
	}
	}
	f64 s = p->d7;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv31 = p->bk31;
	f64* __restrict r_v112 = p->bt112;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv31 = r_bv31[(bi) * pgS1];
		f64& v112 = r_v112[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  9 [5] Audio 1
		v112 = rv; // 23 FanOut
		f64 v117 = (v112 + bv31); // 47 FanOut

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
	f64* __restrict r_bv31 = p->bk31;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv31 = r_bv31[(bi) * pgS1];
		r_x[bi] = bv31;
	}
	}
	f64 s = p->d4;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv31 = p->bk31;
	f64* __restrict r_v69 = p->bt69;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv31 = r_bv31[(bi) * pgS1];
		f64& v69 = r_v69[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  7 [5] Audio 1
		v69 = rv; // 17 FanOut
		f64 v74 = (v69 + bv31); // 43 FanOut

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
	f64* __restrict r_bv31 = p->bk31;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv31 = r_bv31[(bi) * pgS1];
		r_x[bi] = bv31;
	}
	}
	f64 s = p->d1;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv31 = p->bk31;
	f64* __restrict r_v27 = p->bt27;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv31 = r_bv31[(bi) * pgS1];
		f64& v27 = r_v27[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  2 [5] Audio 1
		v27 = rv; // 4 FanOut
		f64 v32 = (v27 + bv31); // 39 FanOut

	}
	}
	p->d1 = s;
	}
	{
	f32 l_d2 = p->d2;
	f32 l_d3 = p->d3;
	f32* __restrict r_bv39 = p->bk39;
	f64* __restrict r_v27 = p->bt27;
	f32* __restrict r_v37 = p->bt37;
	f32* __restrict r_v49 = p->bt49;
	f32* __restrict r_v64 = p->bt64;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv39 = r_bv39[(bi) * pgS0];
		f64& v27 = r_v27[bi];
		f32& v37 = r_v37[bi];
		f32& v49 = r_v49[bi];
		f32& v64 = r_v64[bi];

		// LOOP  3 [2 4] Audio 1
		v37 = f32(v27); // 5 FanOut
		v49 = (((std::abs((v37 - l_d2)) > 0.5f) > 0.0f) ? bv39 : l_d3); // 9 FanOut
		v64 = tzpl_sinpi(v37); // 56 FanOut
		l_d2 = v37; // 41
		l_d3 = v49; // 42

	}
	p->d2 = l_d2;
	p->d3 = l_d3;
	}
	{
	f32 l_d5 = p->d5;
	f32 l_d6 = p->d6;
	f32* __restrict r_bv81 = p->bk81;
	f64* __restrict r_v69 = p->bt69;
	f32* __restrict r_v79 = p->bt79;
	f32* __restrict r_v91 = p->bt91;
	f32* __restrict r_v106 = p->bt106;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv81 = r_bv81[(bi) * pgS0];
		f64& v69 = r_v69[bi];
		f32& v79 = r_v79[bi];
		f32& v91 = r_v91[bi];
		f32& v106 = r_v106[bi];

		// LOOP  8 [4 7] Audio 1
		v79 = f32(v69); // 18 FanOut
		v91 = (((std::abs((v79 - l_d5)) > 0.5f) > 0.0f) ? bv81 : l_d6); // 20 FanOut
		v106 = tzpl_sinpi(v79); // 57 FanOut
		l_d5 = v79; // 45
		l_d6 = v91; // 46

	}
	p->d5 = l_d5;
	p->d6 = l_d6;
	}
	{
	f32 l_d8 = p->d8;
	f32 l_d9 = p->d9;
	f32* __restrict r_bv124 = p->bk124;
	f64* __restrict r_v112 = p->bt112;
	f32* __restrict r_v122 = p->bt122;
	f32* __restrict r_v134 = p->bt134;
	f32* __restrict r_v149 = p->bt149;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv124 = r_bv124[(bi) * pgS0];
		f64& v112 = r_v112[bi];
		f32& v122 = r_v122[bi];
		f32& v134 = r_v134[bi];
		f32& v149 = r_v149[bi];

		// LOOP 10 [4 9] Audio 1
		v122 = f32(v112); // 24 FanOut
		v134 = (((std::abs((v122 - l_d8)) > 0.5f) > 0.0f) ? bv124 : l_d9); // 26 FanOut
		v149 = tzpl_sinpi(v122); // 58 FanOut
		l_d8 = v122; // 49
		l_d9 = v134; // 50

	}
	p->d8 = l_d8;
	p->d9 = l_d9;
	}
	{
	f32 l_d11 = p->d11;
	f32 l_d12 = p->d12;
	auto const l_v24 = p->v24;
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in4 = (f32*)p->ins[4].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_bv167 = p->bk167;
	f32* __restrict r_bv52 = p->bk52;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv97 = p->bk97;
	f32* __restrict r_bv140 = p->bk140;
	f32* __restrict r_bv183 = p->bk183;
	f64* __restrict r_v155 = p->bt155;
	f32* __restrict r_v37 = p->bt37;
	f32* __restrict r_v49 = p->bt49;
	f32* __restrict r_v64 = p->bt64;
	f32* __restrict r_v79 = p->bt79;
	f32* __restrict r_v91 = p->bt91;
	f32* __restrict r_v106 = p->bt106;
	f32* __restrict r_v122 = p->bt122;
	f32* __restrict r_v134 = p->bt134;
	f32* __restrict r_v149 = p->bt149;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in4 = r_in4 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32& bv167 = r_bv167[(bi) * pgS0];
		f32& bv52 = r_bv52[(bi) * pgS1];
		f32& bv55 = r_bv55[(bi) * pgS2];
		f32& bv97 = r_bv97[(bi) * pgS2];
		f32& bv140 = r_bv140[(bi) * pgS2];
		f32& bv183 = r_bv183[(bi) * pgS2];
		f64& v155 = r_v155[bi];
		f32& v37 = r_v37[bi];
		f32& v49 = r_v49[bi];
		f32& v64 = r_v64[bi];
		f32& v79 = r_v79[bi];
		f32& v91 = r_v91[bi];
		f32& v106 = r_v106[bi];
		f32& v122 = r_v122[bi];
		f32& v134 = r_v134[bi];
		f32& v149 = r_v149[bi];

		// LOOP 12 [0 3 4 5 6 8 10 11 13] Audio 1
		f32 v165 = f32(v155); // 30 FanOut
		f32 v177 = (((std::abs((v165 - l_d11)) > 0.5f) > 0.0f) ? bv167 : l_d12); // 32 FanOut
		f32 v192 = tzpl_sinpi(v165); // 59 FanOut
		out0[0] = (in0[0] + (in4[0] * ((((((tzpl_delay_cubic_z(p->d0, p->d0_wrpos, p->d0_mask, std::min(std::max(((v49 + ((v37 * bv52) * bv55)) + 2.0f), 2.0f), l_v24)) * (v64 * v64)) + (tzpl_delay_cubic_z(p->d0, p->d0_wrpos, p->d0_mask, std::min(std::max(((v91 + ((v79 * bv52) * bv97)) + 2.0f), 2.0f), l_v24)) * (v106 * v106))) + (tzpl_delay_cubic_z(p->d0, p->d0_wrpos, p->d0_mask, std::min(std::max(((v134 + ((v122 * bv52) * bv140)) + 2.0f), 2.0f), l_v24)) * (v149 * v149))) + (tzpl_delay_cubic_z(p->d0, p->d0_wrpos, p->d0_mask, std::min(std::max(((v177 + ((v165 * bv52) * bv183)) + 2.0f), 2.0f), l_v24)) * (v192 * v192))) * 0.6f) - in0[0]))); // 60 Sink outlet
		p->d0[p->d0_wrpos & p->d0_mask] = in0[0]; // 36
		l_d11 = v165; // 53
		l_d12 = v177; // 54

		++p->d0_wrpos;
	}
	p->d11 = l_d11;
	p->d12 = l_d12;
	}
	u_granulator_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_granulator_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_granulator_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_granulator_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_granulator_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_granulator_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_granulator_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_granulator_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_granulator_v0";
	def.funs = u_granulator_v0_funs;
	def.num_ins = 6;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"grainRate", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 1000.0, 12.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"spread", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.25, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"pitch", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {-24.0, 24.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"m", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"maxSpread", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_initRate}, 1, {0.0, 10.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_granulator_0

// ---- variant 1: u_granulator(2)
namespace tzplv_u_granulator_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_granulator_v1_funs;

typedef struct u_granulator_v1 {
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
	f32* bin5;

	// instance variables
	f32 v8;
	f64 v30;
	f32 v24[2];

	// block buffers (maxBlock rows)
	f32* bk20;
	f32* bk39;
	f32* bk81;
	f32* bk124;
	f32* bk167;
	f32* bk52;
	f64* bk31;
	f32* bk17;
	f32* bk55;
	f32* bk97;
	f32* bk140;
	f32* bk183;

	// delays
	f32 *d0[2];
	f64 d1[2];
	f32 d2[2];
	f32 d3[2];
	f64 d4[2];
	f32 d5[2];
	f32 d6[2];
	f64 d7[2];
	f32 d8[2];
	f32 d9[2];
	f64 d10[2];
	f32 d11[2];
	f32 d12[2];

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
	u32 pgv2[2];
	u32 pgv1[2];
	u32 pgv3[2];
	u32 pgv4[2];
	u8 pg_first;

} u_granulator_v1;

u_granulator_v1* u_granulator_v1_alloc(int32_t maxBlock) {
	u_granulator_v1* p = (u_granulator_v1*)calloc(1, sizeof(u_granulator_v1));
	p->funs = u_granulator_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin3 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin5 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk20 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk39 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk81 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk124 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk167 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk52 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk31 = (f64*)calloc((size_t)maxBlock * 4, sizeof(f64));
	p->bk17 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk55 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk97 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk140 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk183 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	return p;
}

tzpl_SErr u_granulator_v1_free(u_granulator_v1* p) {
	tzpl_SErr u_granulator_v1_uninit(u_granulator_v1* p);
	u_granulator_v1_uninit(p);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bin5);
	free(p->bk20);
	free(p->bk39);
	free(p->bk81);
	free(p->bk124);
	free(p->bk167);
	free(p->bk52);
	free(p->bk31);
	free(p->bk17);
	free(p->bk55);
	free(p->bk97);
	free(p->bk140);
	free(p->bk183);
	free(p);
	return tzpl_errNone;
}

static inline void u_granulator_v1_gather(u_granulator_v1* p, i32 from, i32 count) {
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
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[5].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin5[i * 4 + c] = src[i];
	}
}

static inline void u_granulator_v1_scatter(u_granulator_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_granulator_v1_init(u_granulator_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;
	f32* in5 = p->bin5; (void)in5;

	// LOOP  0 [] Init 2
	for (usize i = 0; i < 2; ++i) {
	}


	// LOOP  1 [] Init 1
	p->v8 = (f32)(p->fs); // 2 Rate
	p->v30 = f64((f32)(p->sd)); // 37 Rate


	// LOOP  7 [0 1] Init 2
	for (usize i = 0; i < 2; ++i) {
		p->v24[i] = ((f32(((f32 const*)p->ins[5].chans[i])[0]) + 0.04f) * p->v8); // 15 Rate
	}

	p->d0_wrpos = 0;
	f64 d0_max = 0;
	d0_max = std::max(d0_max, f64(((f32(((f32 const*)p->ins[5].chans[0])[0]) + 0.05f) * (f32)(p->fs))));
	d0_max = std::max(d0_max, f64(((f32(((f32 const*)p->ins[5].chans[1])[0]) + 0.05f) * (f32)(p->fs))));
	u64 d0_size = nextPowerOfTwo(4+u64(ceil(d0_max))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0[0] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[1] = (f32*)calloc(d0_size, sizeof(f32));
	p->d1[0] = 0.0f;
	p->d1[1] = 0.0f;
	p->d4[0] = 0.25f;
	p->d4[1] = 0.25f;
	p->d7[0] = 0.5f;
	p->d7[1] = 0.5f;
	p->d10[0] = 0.75f;
	p->d10[1] = 0.75f;
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv4, 0xff, sizeof(p->pgv4));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_granulator_v1_uninit(u_granulator_v1* p) {
	free(p->d0[0]); p->d0[0] = nullptr;
	free(p->d0[1]); p->d0[1] = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_granulator_v1_reset(u_granulator_v1* p) {
	u_granulator_v1_uninit(p);
	u_granulator_v1_init(p);
	return tzpl_errNone;
}

void u_granulator_v1_process(u_granulator_v1* p, i32 off, i32 n) {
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
	u8 pgd4 = 0;
	for (int c = 0; c < 2; ++c) {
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
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[5].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin5[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_in5 = p->bin5;
	f32* __restrict r_bv20 = p->bk20;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv81 = p->bk81;
	f32* __restrict r_bv124 = p->bk124;
	f32* __restrict r_bv167 = p->bk167;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 4;
		f32* in5 = r_in5 + (bi) * 4;
		f32* bv20 = r_bv20 + (bi) * pgS0 * 4;
		f32* bv39 = r_bv39 + (bi) * pgS0 * 4;
		f32* bv81 = r_bv81 + (bi) * pgS0 * 4;
		f32* bv124 = r_bv124 + (bi) * pgS0 * 4;
		f32* bv167 = r_bv167 + (bi) * pgS0 * 4;

		// LOOP  4 [0 1] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv20[i] = (std::min(in2[i], in5[i]) * p->v8); // 7 Rate
			bv39[i] = (0.34364536f * bv20[i]); // 8 Rate
			bv81[i] = (0.95290685f * bv20[i]); // 19 Rate
			bv124[i] = (0.2850056f * bv20[i]); // 25 Rate
			bv167[i] = (0.51821303f * bv20[i]); // 31 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_in5 = p->bin5;
	f32* __restrict r_bv20 = p->bk20;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv81 = p->bk81;
	f32* __restrict r_bv124 = p->bk124;
	f32* __restrict r_bv167 = p->bk167;
		f32* in2 = r_in2 + (bi) * 4;
		f32* in5 = r_in5 + (bi) * 4;
		f32* bv20 = r_bv20 + (bi) * pgS0 * 4;
		f32* bv39 = r_bv39 + (bi) * pgS0 * 4;
		f32* bv81 = r_bv81 + (bi) * pgS0 * 4;
		f32* bv124 = r_bv124 + (bi) * pgS0 * 4;
		f32* bv167 = r_bv167 + (bi) * pgS0 * 4;

		// LOOP  4 [0 1] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv20[i] = (std::min(in2[i], in5[i]) * p->v8); // 7 Rate
			bv39[i] = (0.34364536f * bv20[i]); // 8 Rate
			bv81[i] = (0.95290685f * bv20[i]); // 19 Rate
			bv124[i] = (0.2850056f * bv20[i]); // 25 Rate
			bv167[i] = (0.51821303f * bv20[i]); // 31 Rate
		}

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv52 = p->bk52;
	f64* __restrict r_bv31 = p->bk31;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv52 = r_bv52 + (bi) * pgS1 * 4;
		f64* bv31 = r_bv31 + (bi) * pgS1 * 4;

		// LOOP  5 [1] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv52[i] = (p->v8 / in1[i]); // 11 Rate
			bv31[i] = (f64(in1[i]) * p->v30); // 38 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv52 = p->bk52;
	f64* __restrict r_bv31 = p->bk31;
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv52 = r_bv52 + (bi) * pgS1 * 4;
		f64* bv31 = r_bv31 + (bi) * pgS1 * 4;

		// LOOP  5 [1] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv52[i] = (p->v8 / in1[i]); // 11 Rate
			bv31[i] = (f64(in1[i]) * p->v30); // 38 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv17 = p->bk17;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv97 = p->bk97;
	f32* __restrict r_bv140 = p->bk140;
	f32* __restrict r_bv183 = p->bk183;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 4;
		f32* bv17 = r_bv17 + (bi) * pgS2 * 4;
		f32* bv55 = r_bv55 + (bi) * pgS2 * 4;
		f32* bv97 = r_bv97 + (bi) * pgS2 * 4;
		f32* bv140 = r_bv140 + (bi) * pgS2 * 4;
		f32* bv183 = r_bv183 + (bi) * pgS2 * 4;

		// LOOP  6 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv17[i] = std::exp2((0.083333336f * in3[i])); // 13 Rate
			bv55[i] = (1.0f - bv17[i]); // 14 Rate
			bv97[i] = (1.0f - bv17[i]); // 21 Rate
			bv140[i] = (1.0f - bv17[i]); // 27 Rate
			bv183[i] = (1.0f - bv17[i]); // 33 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv17 = p->bk17;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv97 = p->bk97;
	f32* __restrict r_bv140 = p->bk140;
	f32* __restrict r_bv183 = p->bk183;
		f32* in3 = r_in3 + (bi) * 4;
		f32* bv17 = r_bv17 + (bi) * pgS2 * 4;
		f32* bv55 = r_bv55 + (bi) * pgS2 * 4;
		f32* bv97 = r_bv97 + (bi) * pgS2 * 4;
		f32* bv140 = r_bv140 + (bi) * pgS2 * 4;
		f32* bv183 = r_bv183 + (bi) * pgS2 * 4;

		// LOOP  6 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv17[i] = std::exp2((0.083333336f * in3[i])); // 13 Rate
			bv55[i] = (1.0f - bv17[i]); // 14 Rate
			bv97[i] = (1.0f - bv17[i]); // 21 Rate
			bv140[i] = (1.0f - bv17[i]); // 27 Rate
			bv183[i] = (1.0f - bv17[i]); // 33 Rate
		}

	}
	{
	alignas(32) f64 l_d1[2]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	alignas(32) f32 l_d2[2]; std::memcpy(l_d2, p->d2, sizeof l_d2);
	alignas(32) f32 l_d3[2]; std::memcpy(l_d3, p->d3, sizeof l_d3);
	alignas(32) f64 l_d4[2]; std::memcpy(l_d4, p->d4, sizeof l_d4);
	alignas(32) f32 l_d5[2]; std::memcpy(l_d5, p->d5, sizeof l_d5);
	alignas(32) f32 l_d6[2]; std::memcpy(l_d6, p->d6, sizeof l_d6);
	alignas(32) f64 l_d7[2]; std::memcpy(l_d7, p->d7, sizeof l_d7);
	alignas(32) f32 l_d8[2]; std::memcpy(l_d8, p->d8, sizeof l_d8);
	alignas(32) f32 l_d9[2]; std::memcpy(l_d9, p->d9, sizeof l_d9);
	alignas(32) f64 l_d10[2]; std::memcpy(l_d10, p->d10, sizeof l_d10);
	alignas(32) f32 l_d11[2]; std::memcpy(l_d11, p->d11, sizeof l_d11);
	alignas(32) f32 l_d12[2]; std::memcpy(l_d12, p->d12, sizeof l_d12);
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_in4 = (f32* const*)p->ins[4].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv81 = p->bk81;
	f32* __restrict r_bv124 = p->bk124;
	f32* __restrict r_bv167 = p->bk167;
	f32* __restrict r_bv52 = p->bk52;
	f64* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv97 = p->bk97;
	f32* __restrict r_bv140 = p->bk140;
	f32* __restrict r_bv183 = p->bk183;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv39 = r_bv39 + (bi) * pgS0 * 4;
		f32* bv81 = r_bv81 + (bi) * pgS0 * 4;
		f32* bv124 = r_bv124 + (bi) * pgS0 * 4;
		f32* bv167 = r_bv167 + (bi) * pgS0 * 4;
		f32* bv52 = r_bv52 + (bi) * pgS1 * 4;
		f64* bv31 = r_bv31 + (bi) * pgS1 * 4;
		f32* bv55 = r_bv55 + (bi) * pgS2 * 4;
		f32* bv97 = r_bv97 + (bi) * pgS2 * 4;
		f32* bv140 = r_bv140 + (bi) * pgS2 * 4;
		f32* bv183 = r_bv183 + (bi) * pgS2 * 4;

		// LOOP  3 [4 5 6 7 8] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f64 v27 = l_d1[i]; // 4 FanOut
			f32 v37 = f32(v27); // 5 FanOut
			f32 v49 = (((std::abs((v37 - l_d2[i])) > 0.5f) > 0.0f) ? bv39[i] : l_d3[i]); // 9 FanOut
			f64 v69 = l_d4[i]; // 17 FanOut
			f32 v79 = f32(v69); // 18 FanOut
			f32 v91 = (((std::abs((v79 - l_d5[i])) > 0.5f) > 0.0f) ? bv81[i] : l_d6[i]); // 20 FanOut
			f64 v112 = l_d7[i]; // 23 FanOut
			f32 v122 = f32(v112); // 24 FanOut
			f32 v134 = (((std::abs((v122 - l_d8[i])) > 0.5f) > 0.0f) ? bv124[i] : l_d9[i]); // 26 FanOut
			f64 v155 = l_d10[i]; // 29 FanOut
			f32 v165 = f32(v155); // 30 FanOut
			f32 v177 = (((std::abs((v165 - l_d11[i])) > 0.5f) > 0.0f) ? bv167[i] : l_d12[i]); // 32 FanOut
			f32 v64 = tzpl_sinpi(v37); // 56 FanOut
			f32 v106 = tzpl_sinpi(v79); // 57 FanOut
			f32 v149 = tzpl_sinpi(v122); // 58 FanOut
			f32 v192 = tzpl_sinpi(v165); // 59 FanOut
			r_out0[i][bi] = (r_in0[i][bi] + (r_in4[i][bi] * ((((((tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, std::min(std::max(((v49 + ((v37 * bv52[i]) * bv55[i])) + 2.0f), 2.0f), p->v24[i])) * (v64 * v64)) + (tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, std::min(std::max(((v91 + ((v79 * bv52[i]) * bv97[i])) + 2.0f), 2.0f), p->v24[i])) * (v106 * v106))) + (tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, std::min(std::max(((v134 + ((v122 * bv52[i]) * bv140[i])) + 2.0f), 2.0f), p->v24[i])) * (v149 * v149))) + (tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, std::min(std::max(((v177 + ((v165 * bv52[i]) * bv183[i])) + 2.0f), 2.0f), p->v24[i])) * (v192 * v192))) * 0.6f) - r_in0[i][bi]))); // 60 Sink outlet
			p->d0[i][p->d0_wrpos & p->d0_mask] = r_in0[i][bi]; // 36
			f64 v32 = (v27 + bv31[i]); // 39 FanOut
			l_d1[i] = (v32 - std::floor(v32)); // 40
			l_d2[i] = v37; // 41
			l_d3[i] = v49; // 42
			f64 v74 = (v69 + bv31[i]); // 43 FanOut
			l_d4[i] = (v74 - std::floor(v74)); // 44
			l_d5[i] = v79; // 45
			l_d6[i] = v91; // 46
			f64 v117 = (v112 + bv31[i]); // 47 FanOut
			l_d7[i] = (v117 - std::floor(v117)); // 48
			l_d8[i] = v122; // 49
			l_d9[i] = v134; // 50
			f64 v160 = (v155 + bv31[i]); // 51 FanOut
			l_d10[i] = (v160 - std::floor(v160)); // 52
			l_d11[i] = v165; // 53
			l_d12[i] = v177; // 54
		}

		++p->d0_wrpos;
	}
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	std::memcpy(p->d2, l_d2, sizeof l_d2);
	std::memcpy(p->d3, l_d3, sizeof l_d3);
	std::memcpy(p->d4, l_d4, sizeof l_d4);
	std::memcpy(p->d5, l_d5, sizeof l_d5);
	std::memcpy(p->d6, l_d6, sizeof l_d6);
	std::memcpy(p->d7, l_d7, sizeof l_d7);
	std::memcpy(p->d8, l_d8, sizeof l_d8);
	std::memcpy(p->d9, l_d9, sizeof l_d9);
	std::memcpy(p->d10, l_d10, sizeof l_d10);
	std::memcpy(p->d11, l_d11, sizeof l_d11);
	std::memcpy(p->d12, l_d12, sizeof l_d12);
	}
	u_granulator_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_granulator_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_granulator_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_granulator_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_granulator_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_granulator_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_granulator_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_granulator_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_granulator_v1";
	def.funs = u_granulator_v1_funs;
	def.num_ins = 6;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"grainRate", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 1000.0, 12.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"spread", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.25, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"pitch", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {-24.0, 24.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"m", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"maxSpread", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_initRate}, 1, {0.0, 10.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_granulator_1

// ---- the general body: any other arguments
namespace tzplv_u_granulator_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_granulator_g_funs;

typedef struct u_granulator_g {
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
	f32* bin4;
	f32* bin5;
	f32* bout0;

	// instance variables
	f32 v8;
	f64 v30;
	f32* v24;

	// block buffers (maxBlock rows)
	f32* bk20;
	f32* bk39;
	f32* bk81;
	f32* bk124;
	f32* bk167;
	f32* bk52;
	f64* bk31;
	f32* bk17;
	f32* bk55;
	f32* bk97;
	f32* bk140;
	f32* bk183;

	// delays
	f32** d0;
	f64* d1;
	f32* d2;
	f32* d3;
	f64* d4;
	f32* d5;
	f32* d6;
	f64* d7;
	f32* d8;
	f32* d9;
	f64* d10;
	f32* d11;
	f32* d12;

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
	u32* pgv2;
	u32* pgv1;
	u32* pgv3;
	u32* pgv4;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_granulator_g;

static void u_granulator_g_release(u_granulator_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bin4);
	free(p->bin5);
	free(p->bout0);
	free(p->bk20);
	free(p->bk39);
	free(p->bk81);
	free(p->bk124);
	free(p->bk167);
	free(p->bk52);
	free(p->bk31);
	free(p->bk17);
	free(p->bk55);
	free(p->bk97);
	free(p->bk140);
	free(p->bk183);
	free(p->v24);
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
	free(p->pgv2);
	free(p->pgv1);
	free(p->pgv3);
	free(p->pgv4);
	free(p);
}

u_granulator_g* u_granulator_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_granulator_g* p = (u_granulator_g*)calloc(1, sizeof(u_granulator_g));
	if (!p) return nullptr;
	p->funs = u_granulator_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin3 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin4 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin5 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk20 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk39 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk81 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk124 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk167 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk52 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk31 = (f64*)calloc((size_t)maxBlock * p->nd0p, sizeof(f64))) != nullptr;
	ok &= (p->bk17 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk55 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk97 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk140 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk183 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->v24 = (decltype(p->v24))voice_calloc((size_t)(p->nd0p), sizeof(*p->v24))) != nullptr;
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
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv2))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->pgv3 = (decltype(p->pgv3))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv3))) != nullptr;
	ok &= (p->pgv4 = (decltype(p->pgv4))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv4))) != nullptr;
	if (!ok) { u_granulator_g_release(p); return nullptr; }
	return p;
}

u_granulator_g* u_granulator_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_granulator_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_granulator_g_free(u_granulator_g* p) {
	tzpl_SErr u_granulator_g_uninit(u_granulator_g* p);
	u_granulator_g_uninit(p);
	u_granulator_g_release(p);
	return tzpl_errNone;
}

static inline void u_granulator_g_gather(u_granulator_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, from, count, p->bin3);
	tzpl::dsp::portToBlock((f32* const*)p->ins[4].chans, p->nd0, p->nd0p, from, count, p->bin4);
	tzpl::dsp::portToBlock((f32* const*)p->ins[5].chans, p->nd0, p->nd0p, from, count, p->bin5);
}

static inline void u_granulator_g_scatter(u_granulator_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_granulator_g_init(u_granulator_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;
	f32* in4 = p->bin4; (void)in4;
	f32* in5 = p->bin5; (void)in5;

	// LOOP  1 [] Init 1
	p->v8 = (f32)(p->fs); // 2 Rate
	p->v30 = f64((f32)(p->sd)); // 37 Rate


	// LOOP  7 [0 1] Init chans
	// SIMD 4x (padded)
	for (usize i = 0; i < (usize)p->nd0p; i += 4) {
		*(f32x4*)(&p->v24[i]) = ((f32(((f32 const*)p->ins[5].chans[i])[0]) + (f32x4)(0.04f)) * (f32x4)(p->v8)); // 15 Rate
	}

	p->d0_wrpos = 0;
	f64 d0_max = 0;
	for (usize c = 0; c < (usize)p->nd0; ++c) d0_max = std::max(d0_max, f64(((f32(((f32 const*)p->ins[5].chans[c])[0]) + 0.05f) * (f32)(p->fs))));
	u64 d0_size = nextPowerOfTwo(4+u64(ceil(d0_max))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	for (int c = 0; c < p->nd0p; ++c) p->d0[c] = c <= p->nd0 ? (f32*)calloc(d0_size, sizeof(f32)) : p->d0[p->nd0];
	for (int c = 0; c < p->nd0; ++c) p->d1[c] = 0.0f;
	for (int c = 0; c < p->nd0; ++c) p->d4[c] = 0.25f;
	for (int c = 0; c < p->nd0; ++c) p->d7[c] = 0.5f;
	for (int c = 0; c < p->nd0; ++c) p->d10[c] = 0.75f;
	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv3, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv4, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_granulator_g_uninit(u_granulator_g* p) {
	for (int c = 0; c < p->nd0p; ++c) { if (c <= p->nd0) free(p->d0[c]); p->d0[c] = nullptr; }
	return tzpl_errNone;
}

tzpl_SErr u_granulator_g_reset(u_granulator_g* p) {
	u_granulator_g_uninit(p);
	u_granulator_g_init(p);
	return tzpl_errNone;
}

void u_granulator_g_process(u_granulator_g* p, i32 off, i32 n) {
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
	u8 pgd4 = 0;
	for (int c = 0; c < p->nd0; ++c) {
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
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	if (p->pg_first || pgd2) tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	if (p->pg_first || pgd3) tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, off, n, p->bin3);
	tzpl::dsp::portToBlock((f32* const*)p->ins[4].chans, p->nd0, p->nd0p, off, n, p->bin4);
	tzpl::dsp::portToBlock((f32* const*)p->ins[5].chans, p->nd0, p->nd0p, off, n, p->bin5);
	if (pg0 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_in5 = p->bin5;
	f32* __restrict r_bv20 = p->bk20;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv81 = p->bk81;
	f32* __restrict r_bv124 = p->bk124;
	f32* __restrict r_bv167 = p->bk167;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* in5 = r_in5 + (bi) * p->nd0p;
		f32* bv20 = r_bv20 + (bi) * pgS0 * p->nd0p;
		f32* bv39 = r_bv39 + (bi) * pgS0 * p->nd0p;
		f32* bv81 = r_bv81 + (bi) * pgS0 * p->nd0p;
		f32* bv124 = r_bv124 + (bi) * pgS0 * p->nd0p;
		f32* bv167 = r_bv167 + (bi) * pgS0 * p->nd0p;

		// LOOP  4 [0 1] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv20[i]) = (min(*(f32x4*)(&in2[i]), *(f32x4*)(&in5[i])) * (f32x4)(p->v8)); // 7 Rate
			*(f32x4*)(&bv39[i]) = ((f32x4)(0.91853666f) * *(f32x4*)(&bv20[i])); // 8 Rate
			*(f32x4*)(&bv81[i]) = ((f32x4)(0.31863356f) * *(f32x4*)(&bv20[i])); // 19 Rate
			*(f32x4*)(&bv124[i]) = ((f32x4)(0.90442556f) * *(f32x4*)(&bv20[i])); // 25 Rate
			*(f32x4*)(&bv167[i]) = ((f32x4)(0.560142f) * *(f32x4*)(&bv20[i])); // 31 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_in5 = p->bin5;
	f32* __restrict r_bv20 = p->bk20;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv81 = p->bk81;
	f32* __restrict r_bv124 = p->bk124;
	f32* __restrict r_bv167 = p->bk167;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* in5 = r_in5 + (bi) * p->nd0p;
		f32* bv20 = r_bv20 + (bi) * pgS0 * p->nd0p;
		f32* bv39 = r_bv39 + (bi) * pgS0 * p->nd0p;
		f32* bv81 = r_bv81 + (bi) * pgS0 * p->nd0p;
		f32* bv124 = r_bv124 + (bi) * pgS0 * p->nd0p;
		f32* bv167 = r_bv167 + (bi) * pgS0 * p->nd0p;

		// LOOP  4 [0 1] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv20[i]) = (min(*(f32x4*)(&in2[i]), *(f32x4*)(&in5[i])) * (f32x4)(p->v8)); // 7 Rate
			*(f32x4*)(&bv39[i]) = ((f32x4)(0.91853666f) * *(f32x4*)(&bv20[i])); // 8 Rate
			*(f32x4*)(&bv81[i]) = ((f32x4)(0.31863356f) * *(f32x4*)(&bv20[i])); // 19 Rate
			*(f32x4*)(&bv124[i]) = ((f32x4)(0.90442556f) * *(f32x4*)(&bv20[i])); // 25 Rate
			*(f32x4*)(&bv167[i]) = ((f32x4)(0.560142f) * *(f32x4*)(&bv20[i])); // 31 Rate
		}

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv52 = p->bk52;
	f64* __restrict r_bv31 = p->bk31;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv52 = r_bv52 + (bi) * pgS1 * p->nd0p;
		f64* bv31 = r_bv31 + (bi) * pgS1 * p->nd0p;

		// LOOP  5 [1] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv52[i]) = ((f32x4)(p->v8) / *(f32x4*)(&in1[i])); // 11 Rate
			*(f64x4*)(&bv31[i]) = (convert<f64>(*(f32x4*)(&in1[i])) * (f64x4)(p->v30)); // 38 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv52 = p->bk52;
	f64* __restrict r_bv31 = p->bk31;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv52 = r_bv52 + (bi) * pgS1 * p->nd0p;
		f64* bv31 = r_bv31 + (bi) * pgS1 * p->nd0p;

		// LOOP  5 [1] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv52[i]) = ((f32x4)(p->v8) / *(f32x4*)(&in1[i])); // 11 Rate
			*(f64x4*)(&bv31[i]) = (convert<f64>(*(f32x4*)(&in1[i])) * (f64x4)(p->v30)); // 38 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv17 = p->bk17;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv97 = p->bk97;
	f32* __restrict r_bv140 = p->bk140;
	f32* __restrict r_bv183 = p->bk183;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* bv17 = r_bv17 + (bi) * pgS2 * p->nd0p;
		f32* bv55 = r_bv55 + (bi) * pgS2 * p->nd0p;
		f32* bv97 = r_bv97 + (bi) * pgS2 * p->nd0p;
		f32* bv140 = r_bv140 + (bi) * pgS2 * p->nd0p;
		f32* bv183 = r_bv183 + (bi) * pgS2 * p->nd0p;

		// LOOP  6 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv17[i]) = exp2(((f32x4)(0.083333336f) * *(f32x4*)(&in3[i]))); // 13 Rate
			*(f32x4*)(&bv55[i]) = ((f32x4)(1.0f) - *(f32x4*)(&bv17[i])); // 14 Rate
			*(f32x4*)(&bv97[i]) = ((f32x4)(1.0f) - *(f32x4*)(&bv17[i])); // 21 Rate
			*(f32x4*)(&bv140[i]) = ((f32x4)(1.0f) - *(f32x4*)(&bv17[i])); // 27 Rate
			*(f32x4*)(&bv183[i]) = ((f32x4)(1.0f) - *(f32x4*)(&bv17[i])); // 33 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv17 = p->bk17;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv97 = p->bk97;
	f32* __restrict r_bv140 = p->bk140;
	f32* __restrict r_bv183 = p->bk183;
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* bv17 = r_bv17 + (bi) * pgS2 * p->nd0p;
		f32* bv55 = r_bv55 + (bi) * pgS2 * p->nd0p;
		f32* bv97 = r_bv97 + (bi) * pgS2 * p->nd0p;
		f32* bv140 = r_bv140 + (bi) * pgS2 * p->nd0p;
		f32* bv183 = r_bv183 + (bi) * pgS2 * p->nd0p;

		// LOOP  6 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv17[i]) = exp2(((f32x4)(0.083333336f) * *(f32x4*)(&in3[i]))); // 13 Rate
			*(f32x4*)(&bv55[i]) = ((f32x4)(1.0f) - *(f32x4*)(&bv17[i])); // 14 Rate
			*(f32x4*)(&bv97[i]) = ((f32x4)(1.0f) - *(f32x4*)(&bv17[i])); // 21 Rate
			*(f32x4*)(&bv140[i]) = ((f32x4)(1.0f) - *(f32x4*)(&bv17[i])); // 27 Rate
			*(f32x4*)(&bv183[i]) = ((f32x4)(1.0f) - *(f32x4*)(&bv17[i])); // 33 Rate
		}

	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in4 = p->bin4;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv81 = p->bk81;
	f32* __restrict r_bv124 = p->bk124;
	f32* __restrict r_bv167 = p->bk167;
	f32* __restrict r_bv52 = p->bk52;
	f64* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv97 = p->bk97;
	f32* __restrict r_bv140 = p->bk140;
	f32* __restrict r_bv183 = p->bk183;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* in4 = r_in4 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f32* bv39 = r_bv39 + (bi) * pgS0 * p->nd0p;
		f32* bv81 = r_bv81 + (bi) * pgS0 * p->nd0p;
		f32* bv124 = r_bv124 + (bi) * pgS0 * p->nd0p;
		f32* bv167 = r_bv167 + (bi) * pgS0 * p->nd0p;
		f32* bv52 = r_bv52 + (bi) * pgS1 * p->nd0p;
		f64* bv31 = r_bv31 + (bi) * pgS1 * p->nd0p;
		f32* bv55 = r_bv55 + (bi) * pgS2 * p->nd0p;
		f32* bv97 = r_bv97 + (bi) * pgS2 * p->nd0p;
		f32* bv140 = r_bv140 + (bi) * pgS2 * p->nd0p;
		f32* bv183 = r_bv183 + (bi) * pgS2 * p->nd0p;

		// LOOP  3 [4 5 6 7 8] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f64x4 v27 = *(f64x4*)(&p->d1[i]); // 4 FanOut
			f32x4 v37 = convert<f32>(v27); // 5 FanOut
			f32x4 v49 = vsel(cmp01<i32>(cmp01<f32>(abs((v37 - *(f32x4*)(&p->d2[i]))) > (f32x4)(0.5f)) > (f32x4)(0.0f)), *(f32x4*)(&bv39[i]), *(f32x4*)(&p->d3[i])); // 9 FanOut
			f64x4 v69 = *(f64x4*)(&p->d4[i]); // 17 FanOut
			f32x4 v79 = convert<f32>(v69); // 18 FanOut
			f32x4 v91 = vsel(cmp01<i32>(cmp01<f32>(abs((v79 - *(f32x4*)(&p->d5[i]))) > (f32x4)(0.5f)) > (f32x4)(0.0f)), *(f32x4*)(&bv81[i]), *(f32x4*)(&p->d6[i])); // 20 FanOut
			f64x4 v112 = *(f64x4*)(&p->d7[i]); // 23 FanOut
			f32x4 v122 = convert<f32>(v112); // 24 FanOut
			f32x4 v134 = vsel(cmp01<i32>(cmp01<f32>(abs((v122 - *(f32x4*)(&p->d8[i]))) > (f32x4)(0.5f)) > (f32x4)(0.0f)), *(f32x4*)(&bv124[i]), *(f32x4*)(&p->d9[i])); // 26 FanOut
			f64x4 v155 = *(f64x4*)(&p->d10[i]); // 29 FanOut
			f32x4 v165 = convert<f32>(v155); // 30 FanOut
			f32x4 v177 = vsel(cmp01<i32>(cmp01<f32>(abs((v165 - *(f32x4*)(&p->d11[i]))) > (f32x4)(0.5f)) > (f32x4)(0.0f)), *(f32x4*)(&bv167[i]), *(f32x4*)(&p->d12[i])); // 32 FanOut
			f32x4 v64 = sinpi(v37); // 56 FanOut
			f32x4 v106 = sinpi(v79); // 57 FanOut
			f32x4 v149 = sinpi(v122); // 58 FanOut
			f32x4 v192 = sinpi(v165); // 59 FanOut
			*(f32x4*)&out0[i] = (*(f32x4*)(&in0[i]) + (*(f32x4*)(&in4[i]) * (((((([&]() -> f32x4 { auto _off = min(max(((v49 + ((v37 * *(f32x4*)(&bv52[i])) * *(f32x4*)(&bv55[i]))) + (f32x4)(2.0f)), (f32x4)(2.0f)), *(f32x4*)(&p->v24[i])); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 + 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 + 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 2) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if (p->d0_wrpos < _di1 + 2) _r[1] = 0; if (p->d0_wrpos < _di2 + 2) _r[2] = 0; if (p->d0_wrpos < _di3 + 2) _r[3] = 0; return _r; }() * (v64 * v64)) + ([&]() -> f32x4 { auto _off = min(max(((v91 + ((v79 * *(f32x4*)(&bv52[i])) * *(f32x4*)(&bv97[i]))) + (f32x4)(2.0f)), (f32x4)(2.0f)), *(f32x4*)(&p->v24[i])); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 + 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 + 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 2) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if (p->d0_wrpos < _di1 + 2) _r[1] = 0; if (p->d0_wrpos < _di2 + 2) _r[2] = 0; if (p->d0_wrpos < _di3 + 2) _r[3] = 0; return _r; }() * (v106 * v106))) + ([&]() -> f32x4 { auto _off = min(max(((v134 + ((v122 * *(f32x4*)(&bv52[i])) * *(f32x4*)(&bv140[i]))) + (f32x4)(2.0f)), (f32x4)(2.0f)), *(f32x4*)(&p->v24[i])); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 + 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 + 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 2) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if (p->d0_wrpos < _di1 + 2) _r[1] = 0; if (p->d0_wrpos < _di2 + 2) _r[2] = 0; if (p->d0_wrpos < _di3 + 2) _r[3] = 0; return _r; }() * (v149 * v149))) + ([&]() -> f32x4 { auto _off = min(max(((v177 + ((v165 * *(f32x4*)(&bv52[i])) * *(f32x4*)(&bv183[i]))) + (f32x4)(2.0f)), (f32x4)(2.0f)), *(f32x4*)(&p->v24[i])); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 + 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 + 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 2) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if (p->d0_wrpos < _di1 + 2) _r[1] = 0; if (p->d0_wrpos < _di2 + 2) _r[2] = 0; if (p->d0_wrpos < _di3 + 2) _r[3] = 0; return _r; }() * (v192 * v192))) * (f32x4)(0.6f)) - *(f32x4*)(&in0[i])))); // 60 Sink outlet
			f32x4 _dw0 = *(f32x4*)(&in0[i]); // 36 DelayWrite
			p->d0[i + 0][p->d0_wrpos & p->d0_mask] = _dw0[0];
			p->d0[i + 1][p->d0_wrpos & p->d0_mask] = _dw0[1];
			p->d0[i + 2][p->d0_wrpos & p->d0_mask] = _dw0[2];
			p->d0[i + 3][p->d0_wrpos & p->d0_mask] = _dw0[3];
			f64x4 v32 = (v27 + *(f64x4*)(&bv31[i])); // 39 FanOut
			*(f64x4*)(&p->d1[i]) = (v32 - floor(v32)); // 40 DelayWrite
			*(f32x4*)(&p->d2[i]) = v37; // 41 DelayWrite
			*(f32x4*)(&p->d3[i]) = v49; // 42 DelayWrite
			f64x4 v74 = (v69 + *(f64x4*)(&bv31[i])); // 43 FanOut
			*(f64x4*)(&p->d4[i]) = (v74 - floor(v74)); // 44 DelayWrite
			*(f32x4*)(&p->d5[i]) = v79; // 45 DelayWrite
			*(f32x4*)(&p->d6[i]) = v91; // 46 DelayWrite
			f64x4 v117 = (v112 + *(f64x4*)(&bv31[i])); // 47 FanOut
			*(f64x4*)(&p->d7[i]) = (v117 - floor(v117)); // 48 DelayWrite
			*(f32x4*)(&p->d8[i]) = v122; // 49 DelayWrite
			*(f32x4*)(&p->d9[i]) = v134; // 50 DelayWrite
			f64x4 v160 = (v155 + *(f64x4*)(&bv31[i])); // 51 FanOut
			*(f64x4*)(&p->d10[i]) = (v160 - floor(v160)); // 52 DelayWrite
			*(f32x4*)(&p->d11[i]) = v165; // 53 DelayWrite
			*(f32x4*)(&p->d12[i]) = v177; // 54 DelayWrite
		}

		++p->d0_wrpos;
	}
	}
	u_granulator_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_granulator_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_granulator_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_granulator_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_granulator_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_granulator_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_granulator_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_granulator_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_granulator_g";
	def.funs = u_granulator_g_funs;
	def.num_ins = 6;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"grainRate", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 1000.0, 12.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"spread", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.25, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"pitch", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {-24.0, 24.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"m", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"maxSpread", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_initRate}, 1, {0.0, 10.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_granulator_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	ins[4].dims[0] = (uint32_t)(1);
	ins[4].dims[1] = (uint32_t)(1);
	ins[4].dims[2] = (uint32_t)(1);
	ins[4].dims[3] = (uint32_t)(a[0]);
	ins[4].rank = 1;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	ins[5].dims[0] = (uint32_t)(1);
	ins[5].dims[1] = (uint32_t)(1);
	ins[5].dims[2] = (uint32_t)(1);
	ins[5].dims[3] = (uint32_t)(a[0]);
	ins[5].rank = 1;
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
	tzpl_ArgDefList list = {1, args, u_granulator_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_granulator_g_allocArgs};
	return list;
}



} // namespace tzplv_u_granulator_g

namespace {
struct u_granulator_Variants {
	tzpl_SynthDef defs[2];
	u_granulator_Variants() {
		defs[0] = tzplv_u_granulator_0::load();
		defs[1] = tzplv_u_granulator_1::load();
	}
};
u_granulator_Variants const& u_granulator_variants() { static u_granulator_Variants v; return v; }
const int64_t u_granulator_variantArgs[2][1] = {
	{1},
	{2},
};
int u_granulator_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_granulator_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_granulator_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_granulator_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_granulator_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_granulator_findVariant(a);
	if (k < 0) return tzplv_u_granulator_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_granulator_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_granulator_variants().defs[0];
	def.name = "u_granulator";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_granulator_shapes, u_granulator_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_granulator = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
