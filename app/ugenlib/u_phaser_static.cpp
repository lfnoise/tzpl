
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

// ---- variant 0: u_phaser(1)
namespace tzplv_u_phaser_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_phaser_v0_funs;

typedef struct u_phaser_v0 {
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
	f64 v9;
	f32 v31;

	// block buffers (maxBlock rows)
	f64* rc0_x;
	f64* rc0_a;
	f64* rc0_b;
	f64* rc0_w;
	f64* bk10;
	f32* bk26;
	f64* bt6;

	// delays
	f64 d0;
	f32 d1;
	f32 d2;
	f32 d3;
	f32 d4;
	f32 d5;
	f32 d6;
	f32 d7;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	u64 d4_mask;
	u64 d5_mask;
	u64 d6_mask;
	u64 d7_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv4[1];
	u32 pgv2[1];
	u32 pgv3[1];
	u32 pgv5[1];
	u8 pg_first;

} u_phaser_v0;

u_phaser_v0* u_phaser_v0_alloc(int32_t maxBlock) {
	u_phaser_v0* p = (u_phaser_v0*)calloc(1, sizeof(u_phaser_v0));
	p->funs = u_phaser_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk10 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk26 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt6 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	return p;
}

tzpl_SErr u_phaser_v0_free(u_phaser_v0* p) {
	tzpl_SErr u_phaser_v0_uninit(u_phaser_v0* p);
	u_phaser_v0_uninit(p);
	free(p->bk10);
	free(p->bk26);
	free(p->bt6);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_phaser_v0_gather(u_phaser_v0* p, i32 from, i32 count) {
}

static inline void u_phaser_v0_scatter(u_phaser_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_phaser_v0_init(u_phaser_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;
	static f32 z4[1] = {}; f32* in4 = z4; (void)in4;
	static f32 z5[1] = {}; f32* in5 = z5; (void)in5;

	// LOOP  2 [] Init 1
	p->v8 = (f32)(p->sd); // 3 Rate
	p->v9 = f64(p->v8); // 4 Rate
	p->v31 = (0.45f * (f32)(p->fs)); // 14 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv4, 0xff, sizeof(p->pgv4));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv5, 0xff, sizeof(p->pgv5));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_phaser_v0_uninit(u_phaser_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_phaser_v0_reset(u_phaser_v0* p) {
	u_phaser_v0_uninit(p);
	u_phaser_v0_init(p);
	return tzpl_errNone;
}

void u_phaser_v0_process(u_phaser_v0* p, i32 off, i32 n) {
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
	u8 pgd4 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[4].isConst[c];
		u32 v = p->ins[4].version[c];
		u8 d = !k ? 2 : (v != p->pgv4[c] ? 1 : 0);
		if (d > pgd4) pgd4 = d;
		p->pgv4[c] = k ? v : 0xffffffffu;
	}
	u8 pgd2 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pgd3 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pgd5 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[5].isConst[c];
		u32 v = p->ins[5].version[c];
		u8 d = !k ? 2 : (v != p->pgv5[c] ? 1 : 0);
		if (d > pgd5) pgd5 = d;
		p->pgv5[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd4});
	u8 pg2 = std::max<u8>({p->pg_first, pgd2});
	u8 pg3 = std::max<u8>({p->pg_first, pgd3});
	u8 pg4 = std::max<u8>({p->pg_first, pgd3, pgd2});
	u8 pg5 = std::max<u8>({p->pg_first, pgd5});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	i32 pgS5 = pg5 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f64* __restrict r_bv10 = p->bk10;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv10 = r_bv10[(bi) * pgS0];

		// LOOP  1 [2] Block 1
		bv10 = (f64(in1[0]) * p->v9); // 5 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f64* __restrict r_bv10 = p->bk10;
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv10 = r_bv10[(bi) * pgS0];

		// LOOP  1 [2] Block 1
		bv10 = (f64(in1[0]) * p->v9); // 5 Rate

	}
	if (pg4 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv26 = p->bk26;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv26 = r_bv26[(bi) * pgS4];

		// LOOP  7 [5 6] Block 1
		bv26 = (in3[0] / in2[0]); // 13 Rate

		}
	} else if (pg4 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv26 = p->bk26;
		f32* in2 = r_in2 + (bi) * 1;
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv26 = r_bv26[(bi) * pgS4];

		// LOOP  7 [5 6] Block 1
		bv26 = (in3[0] / in2[0]); // 13 Rate

	}
	{ // recurrence 0: block form (scan+wrap)
	f64* __restrict r_x = p->rc0_x;
	f64* __restrict r_a = p->rc0_a;
	f64* __restrict r_b = p->rc0_b;
	f64* __restrict r_w = p->rc0_w + 1;
	{
	f64* __restrict r_bv10 = p->bk10;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv10 = r_bv10[(bi) * pgS0];
		r_x[bi] = bv10;
	}
	}
	f64 s = p->d0;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv10 = p->bk10;
	f64* __restrict r_v6 = p->bt6;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv10 = r_bv10[(bi) * pgS0];
		f64& v6 = r_v6[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  0 [1] Audio 1
		v6 = rv; // 1 FanOut
		f64 v11 = (v6 + bv10); // 6 FanOut

	}
	}
	p->d0 = s;
	}
	{
	f32 l_d1 = p->d1;
	f32 l_d2 = p->d2;
	f32 l_d3 = p->d3;
	f32 l_d4 = p->d4;
	f32 l_d5 = p->d5;
	f32 l_d6 = p->d6;
	f32 l_d7 = p->d7;
	auto const l_v31 = p->v31;
	auto const l_v8 = p->v8;
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_in4 = (f32*)p->ins[4].chans[0];
	f32* __restrict r_in5 = (f32*)p->ins[5].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_bv26 = p->bk26;
	f64* __restrict r_v6 = p->bt6;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32* in4 = r_in4 + (bi) * 1;
		f32* in5 = r_in5 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32& bv26 = r_bv26[(bi) * pgS4];
		f64& v6 = r_v6[bi];

		// LOOP  3 [0 2 4 5 7 8] Audio 1
		f32 v43 = (in0[0] + (in4[0] * l_d1)); // 10 FanOut
		f32 v35 = tzpl_tanpi((std::min((in2[0] * std::pow(bv26, (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * f32(v6)))))))), l_v31) * l_v8)); // 15 FanOut
		f32 v40 = ((1.0f - v35) / (1.0f + v35)); // 16 FanOut
		f32 v46 = (l_d2 - (v40 * v43)); // 17 FanOut
		f32 v47 = (v40 * v46); // 18 FanOut
		l_d2 = (v43 + v47); // 19
		f32 v52 = (l_d3 - v47); // 20 FanOut
		f32 v53 = (v40 * v52); // 21 FanOut
		l_d3 = (v46 + v53); // 22
		f32 v58 = (l_d4 - v53); // 23 FanOut
		f32 v59 = (v40 * v58); // 24 FanOut
		l_d4 = (v52 + v59); // 25
		f32 v64 = (l_d5 - v59); // 26 FanOut
		f32 v65 = (v40 * v64); // 27 FanOut
		l_d5 = (v58 + v65); // 28
		f32 v70 = (l_d6 - v65); // 29 FanOut
		f32 v71 = (v40 * v70); // 30 FanOut
		l_d6 = (v64 + v71); // 31
		f32 v76 = (l_d7 - v71); // 32 FanOut
		l_d7 = (v70 + (v40 * v76)); // 33
		l_d1 = v76; // 34
		out0[0] = ((in0[0] + (in5[0] * v76)) * 0.707f); // 36 Sink outlet

	}
	p->d1 = l_d1;
	p->d2 = l_d2;
	p->d3 = l_d3;
	p->d4 = l_d4;
	p->d5 = l_d5;
	p->d6 = l_d6;
	p->d7 = l_d7;
	}
	u_phaser_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_phaser_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_phaser_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_phaser_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_phaser_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_phaser_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_phaser_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_phaser_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_phaser_v0";
	def.funs = u_phaser_v0_funs;
	def.num_ins = 6;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"rate", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 1000.0, 0.4, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"minFreq", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 200.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"maxFreq", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 2000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"fb", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"depth", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_phaser_0

// ---- variant 1: u_phaser(2)
namespace tzplv_u_phaser_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_phaser_v1_funs;

typedef struct u_phaser_v1 {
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
	f32 v8;
	f64 v9;
	f32 v31;

	// block buffers (maxBlock rows)
	f64* bk10;
	f32* bk26;

	// delays
	f64 d0[2];
	f32 d1[2];
	f32 d2[2];
	f32 d3[2];
	f32 d4[2];
	f32 d5[2];
	f32 d6[2];
	f32 d7[2];

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	u64 d4_mask;
	u64 d5_mask;
	u64 d6_mask;
	u64 d7_mask;
	// parameter groups: cached source versions
	u32 pgv1[2];
	u32 pgv4[2];
	u32 pgv2[2];
	u32 pgv3[2];
	u32 pgv5[2];
	u8 pg_first;

} u_phaser_v1;

u_phaser_v1* u_phaser_v1_alloc(int32_t maxBlock) {
	u_phaser_v1* p = (u_phaser_v1*)calloc(1, sizeof(u_phaser_v1));
	p->funs = u_phaser_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin3 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk10 = (f64*)calloc((size_t)maxBlock * 4, sizeof(f64));
	p->bk26 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	return p;
}

tzpl_SErr u_phaser_v1_free(u_phaser_v1* p) {
	tzpl_SErr u_phaser_v1_uninit(u_phaser_v1* p);
	u_phaser_v1_uninit(p);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bk10);
	free(p->bk26);
	free(p);
	return tzpl_errNone;
}

static inline void u_phaser_v1_gather(u_phaser_v1* p, i32 from, i32 count) {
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

static inline void u_phaser_v1_scatter(u_phaser_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_phaser_v1_init(u_phaser_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;

	// LOOP  2 [] Init 1
	p->v8 = (f32)(p->sd); // 3 Rate
	p->v9 = f64(p->v8); // 4 Rate
	p->v31 = (0.45f * (f32)(p->fs)); // 14 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv4, 0xff, sizeof(p->pgv4));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv5, 0xff, sizeof(p->pgv5));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_phaser_v1_uninit(u_phaser_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_phaser_v1_reset(u_phaser_v1* p) {
	u_phaser_v1_uninit(p);
	u_phaser_v1_init(p);
	return tzpl_errNone;
}

void u_phaser_v1_process(u_phaser_v1* p, i32 off, i32 n) {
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
	u8 pgd4 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[4].isConst[c];
		u32 v = p->ins[4].version[c];
		u8 d = !k ? 2 : (v != p->pgv4[c] ? 1 : 0);
		if (d > pgd4) pgd4 = d;
		p->pgv4[c] = k ? v : 0xffffffffu;
	}
	u8 pgd2 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pgd3 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pgd5 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[5].isConst[c];
		u32 v = p->ins[5].version[c];
		u8 d = !k ? 2 : (v != p->pgv5[c] ? 1 : 0);
		if (d > pgd5) pgd5 = d;
		p->pgv5[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd4});
	u8 pg2 = std::max<u8>({p->pg_first, pgd2});
	u8 pg3 = std::max<u8>({p->pg_first, pgd3});
	u8 pg4 = std::max<u8>({p->pg_first, pgd3, pgd2});
	u8 pg5 = std::max<u8>({p->pg_first, pgd5});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	i32 pgS5 = pg5 == 2;
	if (p->pg_first || pgd1) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin2[i * 4 + c] = src[i];
	}
	if (p->pg_first || pgd3) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[3].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin3[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f64* __restrict r_bv10 = p->bk10;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f64* bv10 = r_bv10 + (bi) * pgS0 * 4;

		// LOOP  1 [2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv10[i] = (f64(in1[i]) * p->v9); // 5 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f64* __restrict r_bv10 = p->bk10;
		f32* in1 = r_in1 + (bi) * 4;
		f64* bv10 = r_bv10 + (bi) * pgS0 * 4;

		// LOOP  1 [2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv10[i] = (f64(in1[i]) * p->v9); // 5 Rate
		}

	}
	if (pg4 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv26 = p->bk26;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 4;
		f32* in3 = r_in3 + (bi) * 4;
		f32* bv26 = r_bv26 + (bi) * pgS4 * 4;

		// LOOP  6 [4 5] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv26[i] = (in3[i] / in2[i]); // 13 Rate
		}

		}
	} else if (pg4 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv26 = p->bk26;
		f32* in2 = r_in2 + (bi) * 4;
		f32* in3 = r_in3 + (bi) * 4;
		f32* bv26 = r_bv26 + (bi) * pgS4 * 4;

		// LOOP  6 [4 5] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv26[i] = (in3[i] / in2[i]); // 13 Rate
		}

	}
	{
	alignas(32) f64 l_d0[2]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	alignas(32) f32 l_d1[2]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	alignas(32) f32 l_d2[2]; std::memcpy(l_d2, p->d2, sizeof l_d2);
	alignas(32) f32 l_d3[2]; std::memcpy(l_d3, p->d3, sizeof l_d3);
	alignas(32) f32 l_d4[2]; std::memcpy(l_d4, p->d4, sizeof l_d4);
	alignas(32) f32 l_d5[2]; std::memcpy(l_d5, p->d5, sizeof l_d5);
	alignas(32) f32 l_d6[2]; std::memcpy(l_d6, p->d6, sizeof l_d6);
	alignas(32) f32 l_d7[2]; std::memcpy(l_d7, p->d7, sizeof l_d7);
	auto const l_v31 = p->v31;
	auto const l_v8 = p->v8;
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_in2 = p->bin2;
	f32* const* __restrict r_in4 = (f32* const*)p->ins[4].chans;
	f32* const* __restrict r_in5 = (f32* const*)p->ins[5].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f64* __restrict r_bv10 = p->bk10;
	f32* __restrict r_bv26 = p->bk26;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 4;
		f64* bv10 = r_bv10 + (bi) * pgS0 * 4;
		f32* bv26 = r_bv26 + (bi) * pgS4 * 4;

		// LOOP  0 [1 2 3 4 6 7] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f64 v6 = l_d0[i]; // 1 FanOut
			f64 v11 = (v6 + bv10[i]); // 6 FanOut
			l_d0[i] = (v11 - std::floor(v11)); // 7
			f32 v43 = (r_in0[i][bi] + (r_in4[i][bi] * l_d1[i])); // 10 FanOut
			f32 v35 = tzpl_tanpi((std::min((in2[i] * std::pow(bv26[i], (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * f32(v6)))))))), l_v31) * l_v8)); // 15 FanOut
			f32 v40 = ((1.0f - v35) / (1.0f + v35)); // 16 FanOut
			f32 v46 = (l_d2[i] - (v40 * v43)); // 17 FanOut
			f32 v47 = (v40 * v46); // 18 FanOut
			l_d2[i] = (v43 + v47); // 19
			f32 v52 = (l_d3[i] - v47); // 20 FanOut
			f32 v53 = (v40 * v52); // 21 FanOut
			l_d3[i] = (v46 + v53); // 22
			f32 v58 = (l_d4[i] - v53); // 23 FanOut
			f32 v59 = (v40 * v58); // 24 FanOut
			l_d4[i] = (v52 + v59); // 25
			f32 v64 = (l_d5[i] - v59); // 26 FanOut
			f32 v65 = (v40 * v64); // 27 FanOut
			l_d5[i] = (v58 + v65); // 28
			f32 v70 = (l_d6[i] - v65); // 29 FanOut
			f32 v71 = (v40 * v70); // 30 FanOut
			l_d6[i] = (v64 + v71); // 31
			f32 v76 = (l_d7[i] - v71); // 32 FanOut
			l_d7[i] = (v70 + (v40 * v76)); // 33
			l_d1[i] = v76; // 34
			r_out0[i][bi] = ((r_in0[i][bi] + (r_in5[i][bi] * v76)) * 0.707f); // 36 Sink outlet
		}

	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	std::memcpy(p->d2, l_d2, sizeof l_d2);
	std::memcpy(p->d3, l_d3, sizeof l_d3);
	std::memcpy(p->d4, l_d4, sizeof l_d4);
	std::memcpy(p->d5, l_d5, sizeof l_d5);
	std::memcpy(p->d6, l_d6, sizeof l_d6);
	std::memcpy(p->d7, l_d7, sizeof l_d7);
	}
	u_phaser_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_phaser_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_phaser_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_phaser_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_phaser_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_phaser_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_phaser_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_phaser_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_phaser_v1";
	def.funs = u_phaser_v1_funs;
	def.num_ins = 6;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"rate", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 1000.0, 0.4, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"minFreq", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 200.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"maxFreq", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 2000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"fb", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"depth", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_phaser_1

// ---- the general body: any other arguments
namespace tzplv_u_phaser_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_phaser_g_funs;

typedef struct u_phaser_g {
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
	f64 v9;
	f32 v31;

	// block buffers (maxBlock rows)
	f64* bk10;
	f32* bk26;

	// delays
	f64* d0;
	f32* d1;
	f32* d2;
	f32* d3;
	f32* d4;
	f32* d5;
	f32* d6;
	f32* d7;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	u64 d4_mask;
	u64 d5_mask;
	u64 d6_mask;
	u64 d7_mask;
	// parameter groups: cached source versions
	u32* pgv1;
	u32* pgv4;
	u32* pgv2;
	u32* pgv3;
	u32* pgv5;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_phaser_g;

static void u_phaser_g_release(u_phaser_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bin4);
	free(p->bin5);
	free(p->bout0);
	free(p->bk10);
	free(p->bk26);
	free(p->d0);
	free(p->d1);
	free(p->d2);
	free(p->d3);
	free(p->d4);
	free(p->d5);
	free(p->d6);
	free(p->d7);
	free(p->pgv1);
	free(p->pgv4);
	free(p->pgv2);
	free(p->pgv3);
	free(p->pgv5);
	free(p);
}

u_phaser_g* u_phaser_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_phaser_g* p = (u_phaser_g*)calloc(1, sizeof(u_phaser_g));
	if (!p) return nullptr;
	p->funs = u_phaser_g_funs;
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
	ok &= (p->bk10 = (f64*)calloc((size_t)maxBlock * p->nd0p, sizeof(f64))) != nullptr;
	ok &= (p->bk26 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->d2 = (decltype(p->d2))voice_calloc((size_t)(p->nd0p), sizeof(*p->d2))) != nullptr;
	ok &= (p->d3 = (decltype(p->d3))voice_calloc((size_t)(p->nd0p), sizeof(*p->d3))) != nullptr;
	ok &= (p->d4 = (decltype(p->d4))voice_calloc((size_t)(p->nd0p), sizeof(*p->d4))) != nullptr;
	ok &= (p->d5 = (decltype(p->d5))voice_calloc((size_t)(p->nd0p), sizeof(*p->d5))) != nullptr;
	ok &= (p->d6 = (decltype(p->d6))voice_calloc((size_t)(p->nd0p), sizeof(*p->d6))) != nullptr;
	ok &= (p->d7 = (decltype(p->d7))voice_calloc((size_t)(p->nd0p), sizeof(*p->d7))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->pgv4 = (decltype(p->pgv4))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv4))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv2))) != nullptr;
	ok &= (p->pgv3 = (decltype(p->pgv3))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv3))) != nullptr;
	ok &= (p->pgv5 = (decltype(p->pgv5))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv5))) != nullptr;
	if (!ok) { u_phaser_g_release(p); return nullptr; }
	return p;
}

u_phaser_g* u_phaser_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_phaser_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_phaser_g_free(u_phaser_g* p) {
	tzpl_SErr u_phaser_g_uninit(u_phaser_g* p);
	u_phaser_g_uninit(p);
	u_phaser_g_release(p);
	return tzpl_errNone;
}

static inline void u_phaser_g_gather(u_phaser_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, from, count, p->bin3);
	tzpl::dsp::portToBlock((f32* const*)p->ins[4].chans, p->nd0, p->nd0p, from, count, p->bin4);
	tzpl::dsp::portToBlock((f32* const*)p->ins[5].chans, p->nd0, p->nd0p, from, count, p->bin5);
}

static inline void u_phaser_g_scatter(u_phaser_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_phaser_g_init(u_phaser_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;
	f32* in4 = p->bin4; (void)in4;
	f32* in5 = p->bin5; (void)in5;

	// LOOP  2 [] Init 1
	p->v8 = (f32)(p->sd); // 3 Rate
	p->v9 = f64(p->v8); // 4 Rate
	p->v31 = (0.45f * (f32)(p->fs)); // 14 Rate

	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv4, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv3, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv5, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_phaser_g_uninit(u_phaser_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_phaser_g_reset(u_phaser_g* p) {
	u_phaser_g_uninit(p);
	u_phaser_g_init(p);
	return tzpl_errNone;
}

void u_phaser_g_process(u_phaser_g* p, i32 off, i32 n) {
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
	u8 pgd4 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[4].isConst[c];
		u32 v = p->ins[4].version[c];
		u8 d = !k ? 2 : (v != p->pgv4[c] ? 1 : 0);
		if (d > pgd4) pgd4 = d;
		p->pgv4[c] = k ? v : 0xffffffffu;
	}
	u8 pgd2 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pgd3 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pgd5 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[5].isConst[c];
		u32 v = p->ins[5].version[c];
		u8 d = !k ? 2 : (v != p->pgv5[c] ? 1 : 0);
		if (d > pgd5) pgd5 = d;
		p->pgv5[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd4});
	u8 pg2 = std::max<u8>({p->pg_first, pgd2});
	u8 pg3 = std::max<u8>({p->pg_first, pgd3});
	u8 pg4 = std::max<u8>({p->pg_first, pgd3, pgd2});
	u8 pg5 = std::max<u8>({p->pg_first, pgd5});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	i32 pgS5 = pg5 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	if (p->pg_first || pgd3) tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, off, n, p->bin3);
	tzpl::dsp::portToBlock((f32* const*)p->ins[4].chans, p->nd0, p->nd0p, off, n, p->bin4);
	tzpl::dsp::portToBlock((f32* const*)p->ins[5].chans, p->nd0, p->nd0p, off, n, p->bin5);
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f64* __restrict r_bv10 = p->bk10;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f64* bv10 = r_bv10 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f64x4*)(&bv10[i]) = (convert<f64>(*(f32x4*)(&in1[i])) * (f64x4)(p->v9)); // 5 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f64* __restrict r_bv10 = p->bk10;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f64* bv10 = r_bv10 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f64x4*)(&bv10[i]) = (convert<f64>(*(f32x4*)(&in1[i])) * (f64x4)(p->v9)); // 5 Rate
		}

	}
	if (pg4 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv26 = p->bk26;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* bv26 = r_bv26 + (bi) * pgS4 * p->nd0p;

		// LOOP  6 [4 5] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv26[i]) = (*(f32x4*)(&in3[i]) / *(f32x4*)(&in2[i])); // 13 Rate
		}

		}
	} else if (pg4 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv26 = p->bk26;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* bv26 = r_bv26 + (bi) * pgS4 * p->nd0p;

		// LOOP  6 [4 5] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv26[i]) = (*(f32x4*)(&in3[i]) / *(f32x4*)(&in2[i])); // 13 Rate
		}

	}
	{
	auto const l_v31 = p->v31;
	auto const l_v8 = p->v8;
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_in4 = p->bin4;
	f32* __restrict r_in5 = p->bin5;
	f32* __restrict r_out0 = p->bout0;
	f64* __restrict r_bv10 = p->bk10;
	f32* __restrict r_bv26 = p->bk26;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* in4 = r_in4 + (bi) * p->nd0p;
		f32* in5 = r_in5 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f64* bv10 = r_bv10 + (bi) * pgS0 * p->nd0p;
		f32* bv26 = r_bv26 + (bi) * pgS4 * p->nd0p;

		// LOOP  0 [1 2 3 4 6 7] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f64x4 v6 = *(f64x4*)(&p->d0[i]); // 1 FanOut
			f64x4 v11 = (v6 + *(f64x4*)(&bv10[i])); // 6 FanOut
			*(f64x4*)(&p->d0[i]) = (v11 - floor(v11)); // 7 DelayWrite
			f32x4 v43 = (*(f32x4*)(&in0[i]) + (*(f32x4*)(&in4[i]) * *(f32x4*)(&p->d1[i]))); // 10 FanOut
			f32x4 v35 = tanpi((min((*(f32x4*)(&in2[i]) * pow(*(f32x4*)(&bv26[i]), ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * convert<f32>(v6)))))))), (f32x4)(l_v31)) * (f32x4)(l_v8))); // 15 FanOut
			f32x4 v40 = (((f32x4)(1.0f) - v35) / ((f32x4)(1.0f) + v35)); // 16 FanOut
			f32x4 v46 = (*(f32x4*)(&p->d2[i]) - (v40 * v43)); // 17 FanOut
			f32x4 v47 = (v40 * v46); // 18 FanOut
			*(f32x4*)(&p->d2[i]) = (v43 + v47); // 19 DelayWrite
			f32x4 v52 = (*(f32x4*)(&p->d3[i]) - v47); // 20 FanOut
			f32x4 v53 = (v40 * v52); // 21 FanOut
			*(f32x4*)(&p->d3[i]) = (v46 + v53); // 22 DelayWrite
			f32x4 v58 = (*(f32x4*)(&p->d4[i]) - v53); // 23 FanOut
			f32x4 v59 = (v40 * v58); // 24 FanOut
			*(f32x4*)(&p->d4[i]) = (v52 + v59); // 25 DelayWrite
			f32x4 v64 = (*(f32x4*)(&p->d5[i]) - v59); // 26 FanOut
			f32x4 v65 = (v40 * v64); // 27 FanOut
			*(f32x4*)(&p->d5[i]) = (v58 + v65); // 28 DelayWrite
			f32x4 v70 = (*(f32x4*)(&p->d6[i]) - v65); // 29 FanOut
			f32x4 v71 = (v40 * v70); // 30 FanOut
			*(f32x4*)(&p->d6[i]) = (v64 + v71); // 31 DelayWrite
			f32x4 v76 = (*(f32x4*)(&p->d7[i]) - v71); // 32 FanOut
			*(f32x4*)(&p->d7[i]) = (v70 + (v40 * v76)); // 33 DelayWrite
			*(f32x4*)(&p->d1[i]) = v76; // 34 DelayWrite
			*(f32x4*)&out0[i] = ((*(f32x4*)(&in0[i]) + (*(f32x4*)(&in5[i]) * v76)) * (f32x4)(0.707f)); // 36 Sink outlet
		}

	}
	}
	u_phaser_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_phaser_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_phaser_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_phaser_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_phaser_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_phaser_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_phaser_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_phaser_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_phaser_g";
	def.funs = u_phaser_g_funs;
	def.num_ins = 6;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"rate", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 1000.0, 0.4, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"minFreq", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 200.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"maxFreq", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 2000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"fb", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"depth", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_phaser_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	tzpl_ArgDefList list = {1, args, u_phaser_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_phaser_g_allocArgs};
	return list;
}



} // namespace tzplv_u_phaser_g

namespace {
struct u_phaser_Variants {
	tzpl_SynthDef defs[2];
	u_phaser_Variants() {
		defs[0] = tzplv_u_phaser_0::load();
		defs[1] = tzplv_u_phaser_1::load();
	}
};
u_phaser_Variants const& u_phaser_variants() { static u_phaser_Variants v; return v; }
const int64_t u_phaser_variantArgs[2][1] = {
	{1},
	{2},
};
int u_phaser_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_phaser_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_phaser_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_phaser_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_phaser_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_phaser_findVariant(a);
	if (k < 0) return tzplv_u_phaser_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_phaser_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_phaser_variants().defs[0];
	def.name = "u_phaser";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_phaser_shapes, u_phaser_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_phaser = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
