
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

extern tzpl_SynthFuns u_fxEcho_funs;

typedef struct u_fxEcho {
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
	f32 v2;
	f32 v10;
	f32 v28;
	f32 v34;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	f32* bk13;
	f32* bk30;
	f32* bt14;
	f32* bt37;

	// delays
	f32 d0;
	f32 *d1[2];

	u64 d0_mask;
	u64 d1_wrpos;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv2[1];
	u32 pgv3[1];
	u8 pg_first;

} u_fxEcho;

u_fxEcho* u_fxEcho_alloc(int32_t maxBlock) {
	u_fxEcho* p = (u_fxEcho*)calloc(1, sizeof(u_fxEcho));
	p->funs = u_fxEcho_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk13 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk30 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt14 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt37 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_fxEcho_free(u_fxEcho* p) {
	tzpl_SErr u_fxEcho_uninit(u_fxEcho* p);
	u_fxEcho_uninit(p);
	free(p->bk13);
	free(p->bk30);
	free(p->bt14);
	free(p->bt37);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxEcho_gather(u_fxEcho* p, i32 from, i32 count) {
}

static inline void u_fxEcho_scatter(u_fxEcho* p, i32 from, i32 count) {
}

tzpl_SErr u_fxEcho_init(u_fxEcho* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;

	// LOOP  1 [] Init 1
	p->v2 = (f32)(p->fs); // 2 Rate
	p->v10 = std::pow(0.01f, (5.0f / p->v2)); // 3 Rate
	p->v28 = (p->v2 * p->v10); // 7 Rate
	p->v34 = (2.0f * p->v2); // 9 Rate

	p->d1_wrpos = 0;
	u64 d1_size = nextPowerOfTwo(4+u64(ceil(((2.0f * (f32)(p->fs)) + 4.0f)))+u64(p->maxBlock));
	p->d1_mask = d1_size - 1;
	p->d1[0] = (f32*)calloc(d1_size, sizeof(f32));
	p->d1[1] = (f32*)calloc(d1_size, sizeof(f32));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxEcho_uninit(u_fxEcho* p) {
	free(p->d1[0]); p->d1[0] = nullptr;
	free(p->d1[1]); p->d1[1] = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_fxEcho_reset(u_fxEcho* p) {
	u_fxEcho_uninit(p);
	u_fxEcho_init(p);
	return tzpl_errNone;
}

void u_fxEcho_process(u_fxEcho* p, i32 off, i32 n) {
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
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_bv30 = p->bk30;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv13 = r_bv13[(bi) * pgS0];
		f32& bv30 = r_bv30[(bi) * pgS0];

		// LOOP  0 [1] Block 1
		bv13 = -in1[0]; // 4 Rate
		bv30 = (p->v2 * in1[0]); // 8 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_bv30 = p->bk30;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv13 = r_bv13[(bi) * pgS0];
		f32& bv30 = r_bv30[(bi) * pgS0];

		// LOOP  0 [1] Block 1
		bv13 = -in1[0]; // 4 Rate
		bv30 = (p->v2 * in1[0]); // 8 Rate

	}
	{ // recurrence 0: block form (affine)
	f32* __restrict r_x = p->rc0_x;
	f32* __restrict r_a = p->rc0_a;
	f32* __restrict r_b = p->rc0_b;
	f32* __restrict r_w = p->rc0_w + 1;
	{
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv13 = p->bk13;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv13 = r_bv13[(bi) * pgS0];
		r_a[bi] = (p->v10);
		r_b[bi] = ((in1[0]) + ((bv13) * (p->v10)));
	}
	}
	f32 s = p->d0;
	r_w[off - 1] = s;
	tzpl::dsp::scanAffineBlock(r_a + off, 1, r_b + off, 1, r_w + off, n, s);
	{
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_v14 = p->bt14;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv13 = r_bv13[(bi) * pgS0];
		f32& v14 = r_v14[bi];
		f32 rv = r_w[bi - 1];

		// LOOP  2 [0 1] Audio 1
		v14 = (bv13 + rv); // 5 FanOut

	}
	}
	p->d0 = s;
	}
	{
	auto const l_v28 = p->v28;
	auto const l_v34 = p->v34;
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_v14 = p->bt14;
	f32* __restrict r_v37 = p->bt37;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv30 = r_bv30[(bi) * pgS0];
		f32& v14 = r_v14[bi];
		f32& v37 = r_v37[bi];

		// LOOP  3 [0 1 2] Audio 1
		v37 = std::min(std::max(((l_v28 * v14) + bv30), 2.0f), l_v34); // 10 Broadcast

	}
	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v37 = p->bt37;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32* in3 = r_in3 + (bi) * 1;
		f32& v37 = r_v37[bi];

		// LOOP  4 [3 5 6] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v38 = tzpl_delay_linear_z(p->d1[i], p->d1_wrpos, p->d1_mask, v37); // 11 FanOut
			p->d1[i][p->d1_wrpos & p->d1_mask] = (r_in0[i][bi] + (in2[0] * v38)); // 15
			r_out0[i][bi] = (r_in0[i][bi] + (in3[0] * (v38 - r_in0[i][bi]))); // 17 Sink outlet
		}

		++p->d1_wrpos;
	}
	}
	u_fxEcho_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxEcho_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxEcho_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxEcho_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxEcho_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxEcho_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxEcho_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxEcho_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxEcho";
	def.funs = u_fxEcho_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"time", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.02, 2.0, 0.4, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"feedback", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 0.95, 0.4, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"mix", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.35, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxEcho = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
