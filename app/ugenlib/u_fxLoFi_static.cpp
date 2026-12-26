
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

extern tzpl_SynthFuns u_fxLoFi_funs;

typedef struct u_fxLoFi {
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
	f64 v8;

	// block buffers (maxBlock rows)
	f64* rc0_x;
	f64* rc0_a;
	f64* rc0_b;
	f64* rc0_w;
	f64* bk9;
	f32* bk27;
	i32* bk29;
	f32* bk32;
	f64* bt5;
	f64* bt12;
	i32* bt21;

	// delays
	f64 d0;
	f32 d1[2];

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv2[1];
	u8 pg_first;

} u_fxLoFi;

u_fxLoFi* u_fxLoFi_alloc(int32_t maxBlock) {
	u_fxLoFi* p = (u_fxLoFi*)calloc(1, sizeof(u_fxLoFi));
	p->funs = u_fxLoFi_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk9 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk27 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk29 = (i32*)calloc((size_t)maxBlock * 1, sizeof(i32));
	p->bk32 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt5 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt12 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt21 = (i32*)calloc((size_t)maxBlock * 1, sizeof(i32));
	p->rc0_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	return p;
}

tzpl_SErr u_fxLoFi_free(u_fxLoFi* p) {
	tzpl_SErr u_fxLoFi_uninit(u_fxLoFi* p);
	u_fxLoFi_uninit(p);
	free(p->bk9);
	free(p->bk27);
	free(p->bk29);
	free(p->bk32);
	free(p->bt5);
	free(p->bt12);
	free(p->bt21);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxLoFi_gather(u_fxLoFi* p, i32 from, i32 count) {
}

static inline void u_fxLoFi_scatter(u_fxLoFi* p, i32 from, i32 count) {
}

tzpl_SErr u_fxLoFi_init(u_fxLoFi* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;

	// LOOP  3 [] Init 1
	p->v8 = f64((f32)(p->sd)); // 4 Rate

	p->d0 = 0.999999f;
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxLoFi_uninit(u_fxLoFi* p) {
	return tzpl_errNone;
}

tzpl_SErr u_fxLoFi_reset(u_fxLoFi* p) {
	u_fxLoFi_uninit(p);
	u_fxLoFi_init(p);
	return tzpl_errNone;
}

void u_fxLoFi_process(u_fxLoFi* p, i32 off, i32 n) {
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
	f64* __restrict r_bv9 = p->bk9;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv9 = r_bv9[(bi) * pgS0];

		// LOOP  2 [3] Block 1
		bv9 = (f64(in1[0]) * p->v8); // 5 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f64* __restrict r_bv9 = p->bk9;
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv9 = r_bv9[(bi) * pgS0];

		// LOOP  2 [3] Block 1
		bv9 = (f64(in1[0]) * p->v8); // 5 Rate

	}
	if (pg1 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv27 = p->bk27;
	i32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv32 = p->bk32;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv27 = r_bv27[(bi) * pgS1];
		i32& bv29 = r_bv29[(bi) * pgS1];
		f32& bv32 = r_bv32[(bi) * pgS1];

		// LOOP  6 [] Block 1
		bv27 = std::exp2((1.0f - in2[0])); // 14 Rate
		bv29 = (bv27 == 0.0f); // 15 Rate
		bv32 = (1.0f / bv27); // 16 Rate

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv27 = p->bk27;
	i32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv32 = p->bk32;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv27 = r_bv27[(bi) * pgS1];
		i32& bv29 = r_bv29[(bi) * pgS1];
		f32& bv32 = r_bv32[(bi) * pgS1];

		// LOOP  6 [] Block 1
		bv27 = std::exp2((1.0f - in2[0])); // 14 Rate
		bv29 = (bv27 == 0.0f); // 15 Rate
		bv32 = (1.0f / bv27); // 16 Rate

	}
	{ // recurrence 0: block form (scan+wrap)
	f64* __restrict r_x = p->rc0_x;
	f64* __restrict r_a = p->rc0_a;
	f64* __restrict r_b = p->rc0_b;
	f64* __restrict r_w = p->rc0_w + 1;
	{
	f64* __restrict r_bv9 = p->bk9;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv9 = r_bv9[(bi) * pgS0];
		r_x[bi] = bv9;
	}
	}
	f64 s = p->d0;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv9 = p->bk9;
	f64* __restrict r_v5 = p->bt5;
	f64* __restrict r_v12 = p->bt12;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv9 = r_bv9[(bi) * pgS0];
		f64& v5 = r_v5[bi];
		f64& v12 = r_v12[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  0 [2] Audio 1
		v5 = rv; // 1 FanOut
		f64 v10 = (v5 + bv9); // 6 FanOut
		v12 = (v10 - std::floor(v10)); // 7 FanOut

	}
	}
	p->d0 = s;
	}
	{
	f64* __restrict r_v5 = p->bt5;
	f64* __restrict r_v12 = p->bt12;
	i32* __restrict r_v21 = p->bt21;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& v5 = r_v5[bi];
		f64& v12 = r_v12[bi];
		i32& v21 = r_v21[bi];

		// LOOP  4 [0] Audio 1
		v21 = ((std::abs(f32((v12 - v5))) > 0.5f) > 0.0f); // 9 Broadcast

	}
	}
	{
	alignas(32) f32 l_d1[2]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_bv27 = p->bk27;
	i32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv32 = p->bk32;
	i32* __restrict r_v21 = p->bt21;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv27 = r_bv27[(bi) * pgS1];
		i32& bv29 = r_bv29[(bi) * pgS1];
		f32& bv32 = r_bv32[(bi) * pgS1];
		i32& v21 = r_v21[bi];

		// LOOP  5 [4 6] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v23 = (v21 ? r_in0[i][bi] : l_d1[i]); // 11 FanOut
			l_d1[i] = v23; // 12
			r_out0[i][bi] = (bv29 ? v23 : (bv27 * std::round((bv32 * v23)))); // 17 Sink outlet
		}

	}
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	}
	u_fxLoFi_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxLoFi_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxLoFi_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxLoFi_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxLoFi_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxLoFi_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxLoFi_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxLoFi_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxLoFi";
	def.funs = u_fxLoFi_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"rate", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {500.0, 20000.0, 8000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"bits", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {2.0, 16.0, 8.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxLoFi = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
