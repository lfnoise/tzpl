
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

extern tzpl_SynthFuns u_fxTremolo_funs;

typedef struct u_fxTremolo {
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
	f64 v6;

	// block buffers (maxBlock rows)
	f64* rc0_x;
	f64* rc0_a;
	f64* rc0_b;
	f64* rc0_w;
	f64* bk7;
	f64* bt3;
	f32* bt25;

	// delays
	f64 d0;

	u64 d0_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv2[1];
	u8 pg_first;

} u_fxTremolo;

u_fxTremolo* u_fxTremolo_alloc(int32_t maxBlock) {
	u_fxTremolo* p = (u_fxTremolo*)calloc(1, sizeof(u_fxTremolo));
	p->funs = u_fxTremolo_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk7 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt3 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt25 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	return p;
}

tzpl_SErr u_fxTremolo_free(u_fxTremolo* p) {
	tzpl_SErr u_fxTremolo_uninit(u_fxTremolo* p);
	u_fxTremolo_uninit(p);
	free(p->bk7);
	free(p->bt3);
	free(p->bt25);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxTremolo_gather(u_fxTremolo* p, i32 from, i32 count) {
}

static inline void u_fxTremolo_scatter(u_fxTremolo* p, i32 from, i32 count) {
}

tzpl_SErr u_fxTremolo_init(u_fxTremolo* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;

	// LOOP  2 [] Init 1
	p->v6 = f64((f32)(p->sd)); // 3 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxTremolo_uninit(u_fxTremolo* p) {
	return tzpl_errNone;
}

tzpl_SErr u_fxTremolo_reset(u_fxTremolo* p) {
	u_fxTremolo_uninit(p);
	u_fxTremolo_init(p);
	return tzpl_errNone;
}

void u_fxTremolo_process(u_fxTremolo* p, i32 off, i32 n) {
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
	f64* __restrict r_bv7 = p->bk7;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv7 = r_bv7[(bi) * pgS0];

		// LOOP  1 [2] Block 1
		bv7 = (f64(in1[0]) * p->v6); // 4 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f64* __restrict r_bv7 = p->bk7;
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv7 = r_bv7[(bi) * pgS0];

		// LOOP  1 [2] Block 1
		bv7 = (f64(in1[0]) * p->v6); // 4 Rate

	}
	{ // recurrence 0: block form (scan+wrap)
	f64* __restrict r_x = p->rc0_x;
	f64* __restrict r_a = p->rc0_a;
	f64* __restrict r_b = p->rc0_b;
	f64* __restrict r_w = p->rc0_w + 1;
	{
	f64* __restrict r_bv7 = p->bk7;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv7 = r_bv7[(bi) * pgS0];
		r_x[bi] = bv7;
	}
	}
	f64 s = p->d0;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv7 = p->bk7;
	f64* __restrict r_v3 = p->bt3;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv7 = r_bv7[(bi) * pgS0];
		f64& v3 = r_v3[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  0 [1] Audio 1
		v3 = rv; // 1 FanOut
		f64 v8 = (v3 + bv7); // 5 FanOut

	}
	}
	p->d0 = s;
	}
	{
	for (i32 bi = off; bi < off + n; ++bi) {

		// LOOP  3 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
		}

	}
	}
	{
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f64* __restrict r_v3 = p->bt3;
	f32* __restrict r_v25 = p->bt25;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f32* in2 = r_in2 + (bi) * 1;
		f64* v3 = r_v3 + (bi);
		f32* v25 = r_v25 + (bi);

		// LOOP  5 [0 4] Audio 1
		*(f32x4u*)(v25) = ((f32x4)(1.0f) - (*(f32x4u*)(in2) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * convert<f32>(*(f64x4u*)(v3))))))))); // 9 Broadcast

	}
	for (; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f64& v3 = r_v3[bi];
		f32& v25 = r_v25[bi];

		// LOOP  5 [0 4] Audio 1
		v25 = (1.0f - (in2[0] * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * f32(v3)))))))); // 9 Broadcast

	}
	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v25 = p->bt25;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v25 = r_v25[bi];

		// LOOP  6 [3 5] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (r_in0[i][bi] * v25); // 10 Sink outlet
		}

	}
	}
	u_fxTremolo_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxTremolo_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxTremolo_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxTremolo_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxTremolo_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxTremolo_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxTremolo_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxTremolo_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxTremolo";
	def.funs = u_fxTremolo_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"rate", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.1, 20.0, 5.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"depth", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.6, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxTremolo = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
