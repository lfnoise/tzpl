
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

extern tzpl_SynthFuns u_fxLimiter_funs;

typedef struct u_fxLimiter {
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
	f32 v5;
	f32 v13;

	// block buffers (maxBlock rows)
	f32* bk19;
	f32* bk33;
	f32* bt3;
	f32* bt36;

	// delays
	f32 d0;

	u64 d0_mask;
	// parameter groups: cached source versions
	u32 pgv2[1];
	u32 pgv1[1];
	u8 pg_first;

} u_fxLimiter;

u_fxLimiter* u_fxLimiter_alloc(int32_t maxBlock) {
	u_fxLimiter* p = (u_fxLimiter*)calloc(1, sizeof(u_fxLimiter));
	p->funs = u_fxLimiter_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk19 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk33 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt3 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt36 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	return p;
}

tzpl_SErr u_fxLimiter_free(u_fxLimiter* p) {
	tzpl_SErr u_fxLimiter_uninit(u_fxLimiter* p);
	u_fxLimiter_uninit(p);
	free(p->bk19);
	free(p->bk33);
	free(p->bt3);
	free(p->bt36);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxLimiter_gather(u_fxLimiter* p, i32 from, i32 count) {
}

static inline void u_fxLimiter_scatter(u_fxLimiter* p, i32 from, i32 count) {
}

tzpl_SErr u_fxLimiter_init(u_fxLimiter* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;

	// LOOP  3 [] Init 1
	p->v5 = (f32)(p->fs); // 6 Rate
	p->v13 = std::pow(0.01f, (1000.0f / p->v5)); // 8 Rate

	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxLimiter_uninit(u_fxLimiter* p) {
	return tzpl_errNone;
}

tzpl_SErr u_fxLimiter_reset(u_fxLimiter* p) {
	u_fxLimiter_uninit(p);
	u_fxLimiter_init(p);
	return tzpl_errNone;
}

void u_fxLimiter_process(u_fxLimiter* p, i32 off, i32 n) {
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
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv19 = p->bk19;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv19 = r_bv19[(bi) * pgS0];

		// LOOP  2 [3] Block 1
		bv19 = std::pow(0.01f, (1.0f / (in2[0] * p->v5))); // 7 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv19 = p->bk19;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv19 = r_bv19[(bi) * pgS0];

		// LOOP  2 [3] Block 1
		bv19 = std::pow(0.01f, (1.0f / (in2[0] * p->v5))); // 7 Rate

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv33 = p->bk33;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv33 = r_bv33[(bi) * pgS1];

		// LOOP  4 [] Block 1
		bv33 = std::pow(10.0f, (0.05f * in1[0])); // 12 Rate

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv33 = p->bk33;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv33 = r_bv33[(bi) * pgS1];

		// LOOP  4 [] Block 1
		bv33 = std::pow(10.0f, (0.05f * in1[0])); // 12 Rate

	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_v3 = p->bt3;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v3 = r_v3 + (bi) * 4;

		// LOOP  0 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v3[i] = std::abs(r_in0[i][bi]); // 2 Temp
		}

	}
	}
	{
	f32 l_d0 = p->d0;
	auto const l_v13 = p->v13;
	f32* __restrict r_bv19 = p->bk19;
	f32* __restrict r_bv33 = p->bk33;
	f32* __restrict r_v3 = p->bt3;
	f32* __restrict r_v36 = p->bt36;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv19 = r_bv19[(bi) * pgS0];
		f32& bv33 = r_bv33[(bi) * pgS1];
		f32* v3 = r_v3 + (bi) * 4;
		f32& v36 = r_v36[bi];

		// LOOP  1 [0 2 3 4] Audio 1
		f32 v4 = reduce_rows<2, 1>(0, v3, [](f32 z, f32 x){ return std::max(z, x); }); // 3 FanOut
		f32 v20 = l_d0; // 4 FanOut
		f32 v26 = (v4 + (((v4 > v20) ? l_v13 : bv19) * (v20 - v4))); // 9 FanOut
		l_d0 = v26; // 10
		v36 = std::min(1.0f, (bv33 / std::max(v26, 1e-09f))); // 13 Broadcast

	}
	p->d0 = l_d0;
	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v36 = p->bt36;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v36 = r_v36[bi];

		// LOOP  5 [0 1] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (r_in0[i][bi] * v36); // 14 Sink outlet
		}

	}
	}
	u_fxLimiter_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxLimiter_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxLimiter_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxLimiter_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxLimiter_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxLimiter_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxLimiter_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxLimiter_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxLimiter";
	def.funs = u_fxLimiter_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"ceiling", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {-24.0, 0.0, -1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"release", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 0.5, 0.05, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxLimiter = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
