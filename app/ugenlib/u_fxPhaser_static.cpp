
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

extern tzpl_SynthFuns u_fxPhaser_funs;

typedef struct u_fxPhaser {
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
	f32 v6;
	f64 v7;
	f32 v30;

	// block buffers (maxBlock rows)
	f64* rc0_x;
	f64* rc0_a;
	f64* rc0_b;
	f64* rc0_w;
	f64* bk8;
	f64* bt4;

	// delays
	f64 d0;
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
	u32 pgv1[1];
	u32 pgv2[1];
	u32 pgv3[1];
	u8 pg_first;

} u_fxPhaser;

u_fxPhaser* u_fxPhaser_alloc(int32_t maxBlock) {
	u_fxPhaser* p = (u_fxPhaser*)calloc(1, sizeof(u_fxPhaser));
	p->funs = u_fxPhaser_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk8 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt4 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	return p;
}

tzpl_SErr u_fxPhaser_free(u_fxPhaser* p) {
	tzpl_SErr u_fxPhaser_uninit(u_fxPhaser* p);
	u_fxPhaser_uninit(p);
	free(p->bk8);
	free(p->bt4);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxPhaser_gather(u_fxPhaser* p, i32 from, i32 count) {
}

static inline void u_fxPhaser_scatter(u_fxPhaser* p, i32 from, i32 count) {
}

tzpl_SErr u_fxPhaser_init(u_fxPhaser* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;

	// LOOP  2 [] Init 1
	p->v6 = (f32)(p->sd); // 3 Rate
	p->v7 = f64(p->v6); // 4 Rate
	p->v30 = (0.45f * (f32)(p->fs)); // 11 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxPhaser_uninit(u_fxPhaser* p) {
	return tzpl_errNone;
}

tzpl_SErr u_fxPhaser_reset(u_fxPhaser* p) {
	u_fxPhaser_uninit(p);
	u_fxPhaser_init(p);
	return tzpl_errNone;
}

void u_fxPhaser_process(u_fxPhaser* p, i32 off, i32 n) {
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
	u8 pgd3 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd2});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f64* __restrict r_bv8 = p->bk8;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv8 = r_bv8[(bi) * pgS0];

		// LOOP  1 [2] Block 1
		bv8 = (f64(in1[0]) * p->v7); // 5 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f64* __restrict r_bv8 = p->bk8;
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv8 = r_bv8[(bi) * pgS0];

		// LOOP  1 [2] Block 1
		bv8 = (f64(in1[0]) * p->v7); // 5 Rate

	}
	{ // recurrence 0: block form (scan+wrap)
	f64* __restrict r_x = p->rc0_x;
	f64* __restrict r_a = p->rc0_a;
	f64* __restrict r_b = p->rc0_b;
	f64* __restrict r_w = p->rc0_w + 1;
	{
	f64* __restrict r_bv8 = p->bk8;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv8 = r_bv8[(bi) * pgS0];
		r_x[bi] = bv8;
	}
	}
	f64 s = p->d0;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv8 = p->bk8;
	f64* __restrict r_v4 = p->bt4;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv8 = r_bv8[(bi) * pgS0];
		f64& v4 = r_v4[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  0 [1] Audio 1
		v4 = rv; // 1 FanOut
		f64 v9 = (v4 + bv8); // 6 FanOut

	}
	}
	p->d0 = s;
	}
	{
	alignas(32) f32 l_d1[2]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	alignas(32) f32 l_d2[2]; std::memcpy(l_d2, p->d2, sizeof l_d2);
	alignas(32) f32 l_d3[2]; std::memcpy(l_d3, p->d3, sizeof l_d3);
	alignas(32) f32 l_d4[2]; std::memcpy(l_d4, p->d4, sizeof l_d4);
	alignas(32) f32 l_d5[2]; std::memcpy(l_d5, p->d5, sizeof l_d5);
	alignas(32) f32 l_d6[2]; std::memcpy(l_d6, p->d6, sizeof l_d6);
	alignas(32) f32 l_d7[2]; std::memcpy(l_d7, p->d7, sizeof l_d7);
	auto const l_v30 = p->v30;
	auto const l_v6 = p->v6;
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f64* __restrict r_v4 = p->bt4;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32* in3 = r_in3 + (bi) * 1;
		f64& v4 = r_v4[bi];

		// LOOP  3 [4] Audio 2
	f32 v42[2];

		for (usize i = 0; i < 2; ++i) {
			v42[i] = (r_in0[i][bi] + (in2[0] * l_d1[i])); // 10 FanOut
		}


		// LOOP  5 [0 2] Audio 1
		f32 v34 = tzpl_tanpi((std::min((200.0f * std::pow(10.0f, (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * f32(v4)))))))), l_v30) * l_v6)); // 12 FanOut
		f32 v39 = ((1.0f - v34) / (1.0f + v34)); // 13 Broadcast


		// LOOP  6 [3 5 7] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v45 = (l_d2[i] - (v39 * v42[i])); // 14 FanOut
			f32 v46 = (v39 * v45); // 15 FanOut
			l_d2[i] = (v42[i] + v46); // 16
			f32 v51 = (l_d3[i] - v46); // 17 FanOut
			f32 v52 = (v39 * v51); // 18 FanOut
			l_d3[i] = (v45 + v52); // 19
			f32 v57 = (l_d4[i] - v52); // 20 FanOut
			f32 v58 = (v39 * v57); // 21 FanOut
			l_d4[i] = (v51 + v58); // 22
			f32 v63 = (l_d5[i] - v58); // 23 FanOut
			f32 v64 = (v39 * v63); // 24 FanOut
			l_d5[i] = (v57 + v64); // 25
			f32 v69 = (l_d6[i] - v64); // 26 FanOut
			f32 v70 = (v39 * v69); // 27 FanOut
			l_d6[i] = (v63 + v70); // 28
			f32 v75 = (l_d7[i] - v70); // 29 FanOut
			l_d7[i] = (v69 + (v39 * v75)); // 30
			l_d1[i] = v75; // 31
			r_out0[i][bi] = ((r_in0[i][bi] + (in3[0] * v75)) * 0.707f); // 33 Sink outlet
		}

	}
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	std::memcpy(p->d2, l_d2, sizeof l_d2);
	std::memcpy(p->d3, l_d3, sizeof l_d3);
	std::memcpy(p->d4, l_d4, sizeof l_d4);
	std::memcpy(p->d5, l_d5, sizeof l_d5);
	std::memcpy(p->d6, l_d6, sizeof l_d6);
	std::memcpy(p->d7, l_d7, sizeof l_d7);
	}
	u_fxPhaser_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxPhaser_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxPhaser_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxPhaser_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxPhaser_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxPhaser_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxPhaser_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxPhaser_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxPhaser";
	def.funs = u_fxPhaser_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"rate", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.05, 8.0, 0.4, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"feedback", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 0.9, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"depth", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxPhaser = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
