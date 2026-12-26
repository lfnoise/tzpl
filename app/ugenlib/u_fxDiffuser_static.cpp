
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

extern tzpl_SynthFuns u_fxDiffuser_funs;

typedef struct u_fxDiffuser {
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
	f32 v10;
	f32 v28;
	f32 v46;
	f32 v64;

	// delays
	f32 *d0[2];
	f32 *d1[2];
	f32 *d2[2];
	f32 *d3[2];

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_wrpos;
	u64 d1_mask;
	u64 d2_wrpos;
	u64 d2_mask;
	u64 d3_wrpos;
	u64 d3_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u8 pg_first;

} u_fxDiffuser;

u_fxDiffuser* u_fxDiffuser_alloc(int32_t maxBlock) {
	u_fxDiffuser* p = (u_fxDiffuser*)calloc(1, sizeof(u_fxDiffuser));
	p->funs = u_fxDiffuser_funs;
	if (maxBlock < 1) maxBlock = 1;
	return p;
}

tzpl_SErr u_fxDiffuser_free(u_fxDiffuser* p) {
	tzpl_SErr u_fxDiffuser_uninit(u_fxDiffuser* p);
	u_fxDiffuser_uninit(p);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxDiffuser_gather(u_fxDiffuser* p, i32 from, i32 count) {
}

static inline void u_fxDiffuser_scatter(u_fxDiffuser* p, i32 from, i32 count) {
}

tzpl_SErr u_fxDiffuser_init(u_fxDiffuser* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;

	// LOOP  0 [] Init 1
	f32 v9 = (f32)(p->fs); // 1 FanOut
	p->v10 = (0.0047f * v9); // 2 Rate
	p->v28 = (0.0071f * v9); // 8 Rate
	p->v46 = (0.0103f * v9); // 13 Rate
	p->v64 = (0.0137f * v9); // 18 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil((0.0047f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0[0] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[1] = (f32*)calloc(d0_size, sizeof(f32));
	p->d1_wrpos = 0;
	u64 d1_size = nextPowerOfTwo(4+u64(ceil((0.0071f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d1_mask = d1_size - 1;
	p->d1[0] = (f32*)calloc(d1_size, sizeof(f32));
	p->d1[1] = (f32*)calloc(d1_size, sizeof(f32));
	p->d2_wrpos = 0;
	u64 d2_size = nextPowerOfTwo(4+u64(ceil((0.0103f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d2_mask = d2_size - 1;
	p->d2[0] = (f32*)calloc(d2_size, sizeof(f32));
	p->d2[1] = (f32*)calloc(d2_size, sizeof(f32));
	p->d3_wrpos = 0;
	u64 d3_size = nextPowerOfTwo(4+u64(ceil((0.0137f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d3_mask = d3_size - 1;
	p->d3[0] = (f32*)calloc(d3_size, sizeof(f32));
	p->d3[1] = (f32*)calloc(d3_size, sizeof(f32));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxDiffuser_uninit(u_fxDiffuser* p) {
	free(p->d0[0]); p->d0[0] = nullptr;
	free(p->d0[1]); p->d0[1] = nullptr;
	free(p->d1[0]); p->d1[0] = nullptr;
	free(p->d1[1]); p->d1[1] = nullptr;
	free(p->d2[0]); p->d2[0] = nullptr;
	free(p->d2[1]); p->d2[1] = nullptr;
	free(p->d3[0]); p->d3[0] = nullptr;
	free(p->d3[1]); p->d3[1] = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_fxDiffuser_reset(u_fxDiffuser* p) {
	u_fxDiffuser_uninit(p);
	u_fxDiffuser_init(p);
	return tzpl_errNone;
}

void u_fxDiffuser_process(u_fxDiffuser* p, i32 off, i32 n) {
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
	{
	auto const l_v10 = p->v10;
	auto const l_v28 = p->v28;
	auto const l_v46 = p->v46;
	auto const l_v64 = p->v64;
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;

		// LOOP  1 [0 2] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v14 = tzpl_delay_none_z(p->d0[i], p->d0_wrpos, p->d0_mask, l_v10); // 3 FanOut
			f32 v16 = ((v14 * 0.625f) + r_in0[i][bi]); // 6 FanOut
			p->d0[i][p->d0_wrpos & p->d0_mask] = v16; // 7
			f32 v32 = tzpl_delay_none_z(p->d1[i], p->d1_wrpos, p->d1_mask, l_v28); // 9 FanOut
			f32 v34 = ((v32 * 0.625f) + (v14 - (0.625f * v16))); // 11 FanOut
			p->d1[i][p->d1_wrpos & p->d1_mask] = v34; // 12
			f32 v50 = tzpl_delay_none_z(p->d2[i], p->d2_wrpos, p->d2_mask, l_v46); // 14 FanOut
			f32 v52 = ((v50 * 0.625f) + (v32 - (0.625f * v34))); // 16 FanOut
			p->d2[i][p->d2_wrpos & p->d2_mask] = v52; // 17
			f32 v68 = tzpl_delay_none_z(p->d3[i], p->d3_wrpos, p->d3_mask, l_v64); // 19 FanOut
			f32 v70 = ((v68 * 0.625f) + (v50 - (0.625f * v52))); // 21 FanOut
			p->d3[i][p->d3_wrpos & p->d3_mask] = v70; // 22
			r_out0[i][bi] = (r_in0[i][bi] + (in1[0] * ((v68 - (0.625f * v70)) - r_in0[i][bi]))); // 24 Sink outlet
		}

		++p->d0_wrpos;
		++p->d1_wrpos;
		++p->d2_wrpos;
		++p->d3_wrpos;
	}
	}
	u_fxDiffuser_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxDiffuser_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxDiffuser_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxDiffuser_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxDiffuser_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxDiffuser_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxDiffuser_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxDiffuser_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxDiffuser";
	def.funs = u_fxDiffuser_funs;
	def.num_ins = 2;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"mix", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxDiffuser = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
