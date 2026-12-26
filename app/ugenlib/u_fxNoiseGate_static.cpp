
#include "tzpl_plugin_abi.h"
#include "tzpl_matrix_transform.hpp"
#include "tzpl_random.hpp"
#include "tzpl_delay_interp.hpp"
#include "tzpl_dsp/vec_types.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <array>

using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_fxNoiseGate_funs;

typedef struct u_fxNoiseGate {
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
	f32 v23;
	f32 v14;

	// block buffers (maxBlock rows)
	f32* bk49;
	f32* bk43;
	f32* bt4;
	f32* bt56;

	// delays
	f32 d0;
	f32 d1;

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv3[1];
	u32 pgv2[1];
	u8 pg_first;

} u_fxNoiseGate;

u_fxNoiseGate* u_fxNoiseGate_alloc(int32_t maxBlock) {
	u_fxNoiseGate* p = (u_fxNoiseGate*)calloc(1, sizeof(u_fxNoiseGate));
	p->funs = u_fxNoiseGate_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk49 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk43 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt4 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt56 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	return p;
}

tzpl_SErr u_fxNoiseGate_free(u_fxNoiseGate* p) {
	tzpl_SErr u_fxNoiseGate_uninit(u_fxNoiseGate* p);
	u_fxNoiseGate_uninit(p);
	free(p->bk49);
	free(p->bk43);
	free(p->bt4);
	free(p->bt56);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxNoiseGate_gather(u_fxNoiseGate* p, i32 from, i32 count) {
}

static inline void u_fxNoiseGate_scatter(u_fxNoiseGate* p, i32 from, i32 count) {
}

tzpl_SErr u_fxNoiseGate_init(u_fxNoiseGate* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;

	// LOOP  2 [] Init 1
	p->v6 = (f32)(p->fs); // 5 Rate
	p->v23 = std::pow(0.01f, (20.0f / p->v6)); // 6 Rate
	p->v14 = std::pow(0.01f, (1000.0f / p->v6)); // 7 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxNoiseGate_uninit(u_fxNoiseGate* p) {
	return tzpl_errNone;
}

tzpl_SErr u_fxNoiseGate_reset(u_fxNoiseGate* p) {
	u_fxNoiseGate_uninit(p);
	u_fxNoiseGate_init(p);
	return tzpl_errNone;
}

void u_fxNoiseGate_process(u_fxNoiseGate* p, i32 off, i32 n) {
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
	u8 pgd3 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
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
	u8 pg1 = std::max<u8>({p->pg_first, pgd3});
	u8 pg2 = std::max<u8>({p->pg_first, pgd2});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	if (pg1 == 2) {
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv49 = p->bk49;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv49 = r_bv49[(bi) * pgS1];

		// LOOP  4 [2] Block 1
		bv49 = std::pow(0.01f, (1.0f / (in3[0] * p->v6))); // 14 Rate

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv49 = p->bk49;
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv49 = r_bv49[(bi) * pgS1];

		// LOOP  4 [2] Block 1
		bv49 = std::pow(0.01f, (1.0f / (in3[0] * p->v6))); // 14 Rate

	}
	if (pg2 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv43 = p->bk43;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv43 = r_bv43[(bi) * pgS2];

		// LOOP  5 [2] Block 1
		bv43 = std::pow(0.01f, (1.0f / (in2[0] * p->v6))); // 16 Rate

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv43 = p->bk43;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv43 = r_bv43[(bi) * pgS2];

		// LOOP  5 [2] Block 1
		bv43 = std::pow(0.01f, (1.0f / (in2[0] * p->v6))); // 16 Rate

	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_v4 = p->bt4;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v4 = r_v4 + (bi) * 4;

		// LOOP  0 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v4[i] = std::abs(r_in0[i][bi]); // 2 Temp
		}

	}
	}
	{
	f32 l_d0 = p->d0;
	f32 l_d1 = p->d1;
	auto const l_v14 = p->v14;
	auto const l_v23 = p->v23;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv49 = p->bk49;
	f32* __restrict r_bv43 = p->bk43;
	f32* __restrict r_v4 = p->bt4;
	f32* __restrict r_v56 = p->bt56;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv49 = r_bv49[(bi) * pgS1];
		f32& bv43 = r_bv43[(bi) * pgS2];
		f32* v4 = r_v4 + (bi) * 4;
		f32& v56 = r_v56[bi];

		// LOOP  1 [0 2 3 4 5] Audio 1
		f32 v5 = reduce_rows<2, 1>(0, v4, [](f32 z, f32 x){ return std::max(z, x); }); // 3 FanOut
		f32 v24 = l_d0; // 4 FanOut
		f32 v30 = (v5 + (((v5 > v24) ? l_v14 : l_v23) * (v24 - v5))); // 8 FanOut
		l_d0 = v30; // 9
		f32 v37 = ((20.0f * std::log10(std::max(v30, 1e-06f))) > in1[0]); // 11 FanOut
		f32 v50 = l_d1; // 12 FanOut
		v56 = (v37 + (((v37 > v50) ? bv43 : bv49) * (v50 - v37))); // 17 Broadcast
		l_d1 = v56; // 18

	}
	p->d0 = l_d0;
	p->d1 = l_d1;
	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v56 = p->bt56;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v56 = r_v56[bi];

		// LOOP  6 [0 1] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (r_in0[i][bi] * v56); // 19 Sink outlet
		}

	}
	}
	u_fxNoiseGate_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxNoiseGate_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxNoiseGate_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxNoiseGate_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxNoiseGate_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxNoiseGate_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxNoiseGate_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxNoiseGate_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxNoiseGate";
	def.funs = u_fxNoiseGate_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"threshold", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {-80.0, -10.0, -50.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"attack", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 0.05, 0.005, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"release", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.02, 1.0, 0.1, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxNoiseGate = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
