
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

extern tzpl_SynthFuns u_fxBooster_funs;

typedef struct u_fxBooster {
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
	f32 v11;
	f32 v19;

	// block buffers (maxBlock rows)
	f32* bk7;
	f32* bk25;
	f32* bk39;
	f32* bt8;
	f32* bt9;
	f32* bt42;

	// delays
	f32 d0;

	u64 d0_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv3[1];
	u32 pgv2[1];
	u8 pg_first;

} u_fxBooster;

u_fxBooster* u_fxBooster_alloc(int32_t maxBlock) {
	u_fxBooster* p = (u_fxBooster*)calloc(1, sizeof(u_fxBooster));
	p->funs = u_fxBooster_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk7 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk25 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk39 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt8 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt9 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt42 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	return p;
}

tzpl_SErr u_fxBooster_free(u_fxBooster* p) {
	tzpl_SErr u_fxBooster_uninit(u_fxBooster* p);
	u_fxBooster_uninit(p);
	free(p->bk7);
	free(p->bk25);
	free(p->bk39);
	free(p->bt8);
	free(p->bt9);
	free(p->bt42);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxBooster_gather(u_fxBooster* p, i32 from, i32 count) {
}

static inline void u_fxBooster_scatter(u_fxBooster* p, i32 from, i32 count) {
}

tzpl_SErr u_fxBooster_init(u_fxBooster* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;

	// LOOP  4 [] Init 1
	p->v11 = (f32)(p->fs); // 9 Rate
	p->v19 = std::pow(0.01f, (1000.0f / p->v11)); // 11 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxBooster_uninit(u_fxBooster* p) {
	return tzpl_errNone;
}

tzpl_SErr u_fxBooster_reset(u_fxBooster* p) {
	u_fxBooster_uninit(p);
	u_fxBooster_init(p);
	return tzpl_errNone;
}

void u_fxBooster_process(u_fxBooster* p, i32 off, i32 n) {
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
	if (pg0 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv7 = p->bk7;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv7 = r_bv7[(bi) * pgS0];

		// LOOP  1 [] Block 1
		bv7 = std::pow(10.0f, (0.05f * in1[0])); // 3 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv7 = p->bk7;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv7 = r_bv7[(bi) * pgS0];

		// LOOP  1 [] Block 1
		bv7 = std::pow(10.0f, (0.05f * in1[0])); // 3 Rate

	}
	if (pg1 == 2) {
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv25 = p->bk25;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv25 = r_bv25[(bi) * pgS1];

		// LOOP  3 [4] Block 1
		bv25 = std::pow(0.01f, (1.0f / (in3[0] * p->v11))); // 10 Rate

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv25 = p->bk25;
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv25 = r_bv25[(bi) * pgS1];

		// LOOP  3 [4] Block 1
		bv25 = std::pow(0.01f, (1.0f / (in3[0] * p->v11))); // 10 Rate

	}
	if (pg2 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv39 = p->bk39;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv39 = r_bv39[(bi) * pgS2];

		// LOOP  5 [] Block 1
		bv39 = std::pow(10.0f, (0.05f * in2[0])); // 15 Rate

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv39 = p->bk39;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv39 = r_bv39[(bi) * pgS2];

		// LOOP  5 [] Block 1
		bv39 = std::pow(10.0f, (0.05f * in2[0])); // 15 Rate

	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_v8 = p->bt8;
	f32* __restrict r_v9 = p->bt9;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv7 = r_bv7[(bi) * pgS0];
		f32* v8 = r_v8 + (bi);
		f32* v9 = r_v9 + (bi) * 4;

		// LOOP  0 [1] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v8[(i) * mb] = (r_in0[i][bi] * bv7); // 4 FanOut
			v9[i] = std::abs(v8[(i) * mb]); // 5 Temp
		}

	}
	}
	{
	f32 l_d0 = p->d0;
	auto const l_v19 = p->v19;
	f32* __restrict r_bv25 = p->bk25;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_v9 = p->bt9;
	f32* __restrict r_v42 = p->bt42;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv25 = r_bv25[(bi) * pgS1];
		f32& bv39 = r_bv39[(bi) * pgS2];
		f32* v9 = r_v9 + (bi) * 4;
		f32& v42 = r_v42[bi];

		// LOOP  2 [0 3 4 5] Audio 1
		f32 v10 = reduce_rows<2, 1>(0, v9, [](f32 z, f32 x){ return std::max(z, x); }); // 6 FanOut
		f32 v26 = l_d0; // 7 FanOut
		f32 v32 = (v10 + (((v10 > v26) ? l_v19 : bv25) * (v26 - v10))); // 12 FanOut
		l_d0 = v32; // 13
		v42 = std::min(1.0f, (bv39 / std::max(v32, 1e-09f))); // 16 Broadcast

	}
	p->d0 = l_d0;
	}
	{
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v8 = p->bt8;
	f32* __restrict r_v42 = p->bt42;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v8 = r_v8 + (bi);
		f32& v42 = r_v42[bi];

		// LOOP  6 [0 2] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (v8[(i) * mb] * v42); // 17 Sink outlet
		}

	}
	}
	u_fxBooster_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxBooster_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxBooster_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxBooster_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxBooster_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxBooster_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxBooster_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxBooster_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxBooster";
	def.funs = u_fxBooster_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"gain", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 24.0, 6.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"ceiling", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {-12.0, 0.0, -0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"release", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 0.5, 0.08, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxBooster = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
