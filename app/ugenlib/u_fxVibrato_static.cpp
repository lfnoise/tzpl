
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

extern tzpl_SynthFuns u_fxVibrato_funs;

typedef struct u_fxVibrato {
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
	f32 v3;
	f64 v30;

	// block buffers (maxBlock rows)
	f64* rc0_x;
	f64* rc0_a;
	f64* rc0_b;
	f64* rc0_w;
	f64* bk31;
	f32* bk45;
	f32* bk51;
	f64* bt27;
	f32* bt52;

	// delays
	f32 *d0[2];
	f64 d1;

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv2[1];
	u32 pgv1[1];
	u8 pg_first;

} u_fxVibrato;

u_fxVibrato* u_fxVibrato_alloc(int32_t maxBlock) {
	u_fxVibrato* p = (u_fxVibrato*)calloc(1, sizeof(u_fxVibrato));
	p->funs = u_fxVibrato_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk31 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk45 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk51 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt27 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt52 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	return p;
}

tzpl_SErr u_fxVibrato_free(u_fxVibrato* p) {
	tzpl_SErr u_fxVibrato_uninit(u_fxVibrato* p);
	u_fxVibrato_uninit(p);
	free(p->bk31);
	free(p->bk45);
	free(p->bk51);
	free(p->bt27);
	free(p->bt52);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxVibrato_gather(u_fxVibrato* p, i32 from, i32 count) {
}

static inline void u_fxVibrato_scatter(u_fxVibrato* p, i32 from, i32 count) {
}

tzpl_SErr u_fxVibrato_init(u_fxVibrato* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;

	// LOOP  0 [] Init 1
	p->v3 = (f32)(p->fs); // 1 Rate
	p->v30 = f64((f32)(p->sd)); // 11 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil((0.102f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0[0] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[1] = (f32*)calloc(d0_size, sizeof(f32));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxVibrato_uninit(u_fxVibrato* p) {
	free(p->d0[0]); p->d0[0] = nullptr;
	free(p->d0[1]); p->d0[1] = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_fxVibrato_reset(u_fxVibrato* p) {
	u_fxVibrato_uninit(p);
	u_fxVibrato_init(p);
	return tzpl_errNone;
}

void u_fxVibrato_process(u_fxVibrato* p, i32 off, i32 n) {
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd2, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	if (pg1 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f64* __restrict r_bv31 = p->bk31;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv31 = r_bv31[(bi) * pgS1];

		// LOOP  2 [0] Block 1
		bv31 = (f64(in1[0]) * p->v30); // 12 Rate

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f64* __restrict r_bv31 = p->bk31;
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv31 = r_bv31[(bi) * pgS1];

		// LOOP  2 [0] Block 1
		bv31 = (f64(in1[0]) * p->v30); // 12 Rate

	}
	if (pg2 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv45 = p->bk45;
	f32* __restrict r_bv51 = p->bk51;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv45 = r_bv45[(bi) * pgS2];
		f32& bv51 = r_bv51[(bi) * pgS2];

		// LOOP  3 [0 1 2] Block 1
		bv45 = (p->v3 * std::min((std::max((-1.0f + std::exp2((0.083333336f * in2[0]))), 0.0f) / (6.2831855f * std::max(in1[0], 0.01f))), 0.05f)); // 4 Rate
		bv51 = (bv45 + 2.0f); // 5 Rate

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv45 = p->bk45;
	f32* __restrict r_bv51 = p->bk51;
		f32* in1 = r_in1 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv45 = r_bv45[(bi) * pgS2];
		f32& bv51 = r_bv51[(bi) * pgS2];

		// LOOP  3 [0 1 2] Block 1
		bv45 = (p->v3 * std::min((std::max((-1.0f + std::exp2((0.083333336f * in2[0]))), 0.0f) / (6.2831855f * std::max(in1[0], 0.01f))), 0.05f)); // 4 Rate
		bv51 = (bv45 + 2.0f); // 5 Rate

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

		// LOOP  4 [2] Audio 1
		v27 = rv; // 6 FanOut
		f64 v32 = (v27 + bv31); // 13 FanOut

	}
	}
	p->d1 = s;
	}
	{
	f32* __restrict r_bv45 = p->bk45;
	f32* __restrict r_bv51 = p->bk51;
	f64* __restrict r_v27 = p->bt27;
	f32* __restrict r_v52 = p->bt52;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f32& bv45 = r_bv45[(bi) * pgS2];
		f32& bv51 = r_bv51[(bi) * pgS2];
		f64* v27 = r_v27 + (bi);
		f32* v52 = r_v52 + (bi);

		// LOOP  5 [3 4] Audio 1
		*(f32x4u*)(v52) = ((pgS2 ? *(f32x4u*)(&bv51) : (f32x4)(bv51)) + ((pgS2 ? *(f32x4u*)(&bv45) : (f32x4)(bv45)) * sinpi(((f32x4)(2.0f) * convert<f32>(*(f64x4u*)(v27)))))); // 7 Broadcast

	}
	for (; bi < off + n; ++bi) {
		f32& bv45 = r_bv45[(bi) * pgS2];
		f32& bv51 = r_bv51[(bi) * pgS2];
		f64& v27 = r_v27[bi];
		f32& v52 = r_v52[bi];

		// LOOP  5 [3 4] Audio 1
		v52 = (bv51 + (bv45 * tzpl_sinpi((2.0f * f32(v27))))); // 7 Broadcast

	}
	}
	{
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v52 = p->bt52;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v52 = r_v52[bi];

		// LOOP  6 [5] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, v52); // 15 Sink outlet
			p->d0[i][p->d0_wrpos & p->d0_mask] = r_in0[i][bi]; // 10
		}

		++p->d0_wrpos;
	}
	}
	}
	u_fxVibrato_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxVibrato_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxVibrato_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxVibrato_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxVibrato_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxVibrato_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxVibrato_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxVibrato_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxVibrato";
	def.funs = u_fxVibrato_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"rate", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.1, 12.0, 5.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"depth", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 12.0, 0.3, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxVibrato = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
