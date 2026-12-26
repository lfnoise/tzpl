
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

extern tzpl_SynthFuns u_fxSwell_funs;

typedef struct u_fxSwell {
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
	f32 v4;
	f32 v21;
	f32 v12;
	f32 v46;

	// block buffers (maxBlock rows)
	f32* bk37;
	f32* bt2;
	f32* bt61;

	// delays
	f32 d0;
	f32 d1;

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u8 pg_first;

} u_fxSwell;

u_fxSwell* u_fxSwell_alloc(int32_t maxBlock) {
	u_fxSwell* p = (u_fxSwell*)calloc(1, sizeof(u_fxSwell));
	p->funs = u_fxSwell_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk37 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt61 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	return p;
}

tzpl_SErr u_fxSwell_free(u_fxSwell* p) {
	tzpl_SErr u_fxSwell_uninit(u_fxSwell* p);
	u_fxSwell_uninit(p);
	free(p->bk37);
	free(p->bt2);
	free(p->bt61);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxSwell_gather(u_fxSwell* p, i32 from, i32 count) {
}

static inline void u_fxSwell_scatter(u_fxSwell* p, i32 from, i32 count) {
}

tzpl_SErr u_fxSwell_init(u_fxSwell* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;

	// LOOP  2 [] Init 1
	p->v4 = (f32)(p->fs); // 5 Rate
	f32 v19 = (20.0f / p->v4); // 6 FanOut
	p->v21 = std::pow(0.01f, v19); // 7 Rate
	p->v12 = std::pow(0.01f, (500.0f / p->v4)); // 8 Rate
	p->v46 = std::pow(0.01f, v19); // 12 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxSwell_uninit(u_fxSwell* p) {
	return tzpl_errNone;
}

tzpl_SErr u_fxSwell_reset(u_fxSwell* p) {
	u_fxSwell_uninit(p);
	u_fxSwell_init(p);
	return tzpl_errNone;
}

void u_fxSwell_process(u_fxSwell* p, i32 off, i32 n) {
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	i32 pgS0 = pg0 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv37 = p->bk37;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv37 = r_bv37[(bi) * pgS0];

		// LOOP  3 [2] Block 1
		bv37 = std::pow(0.01f, (1.0f / (in1[0] * p->v4))); // 14 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv37 = p->bk37;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv37 = r_bv37[(bi) * pgS0];

		// LOOP  3 [2] Block 1
		bv37 = std::pow(0.01f, (1.0f / (in1[0] * p->v4))); // 14 Rate

	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_v2 = p->bt2;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v2 = r_v2 + (bi) * 4;

		// LOOP  0 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v2[i] = std::abs(r_in0[i][bi]); // 2 Temp
		}

	}
	}
	{
	f32 l_d0 = p->d0;
	f32 l_d1 = p->d1;
	auto const l_v12 = p->v12;
	auto const l_v21 = p->v21;
	auto const l_v46 = p->v46;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_v2 = p->bt2;
	f32* __restrict r_v61 = p->bt61;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv37 = r_bv37[(bi) * pgS0];
		f32* v2 = r_v2 + (bi) * 4;
		f32& v61 = r_v61[bi];

		// LOOP  1 [0 2 3] Audio 1
		f32 v3 = reduce_rows<2, 1>(0, v2, [](f32 z, f32 x){ return std::max(z, x); }); // 3 FanOut
		f32 v22 = l_d0; // 4 FanOut
		f32 v28 = (v3 + (((v3 > v22) ? l_v12 : l_v21) * (v22 - v3))); // 9 FanOut
		l_d0 = v28; // 10
		f32 v47 = l_d1; // 11 FanOut
		f32 v53 = (v3 + (((v3 > v47) ? bv37 : l_v46) * (v47 - v3))); // 15 FanOut
		l_d1 = v53; // 16
		v61 = std::min(((v28 == 0.0f) ? 0.0f : (v53 / v28)), 1.0f); // 17 Broadcast

	}
	p->d0 = l_d0;
	p->d1 = l_d1;
	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v61 = p->bt61;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v61 = r_v61[bi];

		// LOOP  4 [0 1] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (r_in0[i][bi] * v61); // 18 Sink outlet
		}

	}
	}
	u_fxSwell_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxSwell_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxSwell_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxSwell_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxSwell_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxSwell_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxSwell_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxSwell_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxSwell";
	def.funs = u_fxSwell_funs;
	def.num_ins = 2;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"attack", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.05, 2.0, 0.35, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxSwell = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
