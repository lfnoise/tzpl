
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

extern tzpl_SynthFuns u_fxCompressor_funs;

typedef struct u_fxCompressor {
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
	f32 v8;

	// block buffers (maxBlock rows)
	f32* bk19;
	f32* bk13;
	f32* bk34;
	f32* bk43;
	f32* bt6;
	f32* bt49;

	// delays
	f32 d0;

	u64 d0_mask;
	// parameter groups: cached source versions
	u32 pgv4[1];
	u32 pgv3[1];
	u32 pgv1[1];
	u32 pgv2[1];
	u32 pgv5[1];
	u8 pg_first;

} u_fxCompressor;

u_fxCompressor* u_fxCompressor_alloc(int32_t maxBlock) {
	u_fxCompressor* p = (u_fxCompressor*)calloc(1, sizeof(u_fxCompressor));
	p->funs = u_fxCompressor_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk19 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk13 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk34 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk43 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt6 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt49 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	return p;
}

tzpl_SErr u_fxCompressor_free(u_fxCompressor* p) {
	tzpl_SErr u_fxCompressor_uninit(u_fxCompressor* p);
	u_fxCompressor_uninit(p);
	free(p->bk19);
	free(p->bk13);
	free(p->bk34);
	free(p->bk43);
	free(p->bt6);
	free(p->bt49);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxCompressor_gather(u_fxCompressor* p, i32 from, i32 count) {
}

static inline void u_fxCompressor_scatter(u_fxCompressor* p, i32 from, i32 count) {
}

tzpl_SErr u_fxCompressor_init(u_fxCompressor* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;
	static f32 z4[1] = {}; f32* in4 = z4; (void)in4;
	static f32 z5[1] = {}; f32* in5 = z5; (void)in5;

	// LOOP  3 [] Init 1
	p->v8 = (f32)(p->fs); // 6 Rate

	memset(p->pgv4, 0xff, sizeof(p->pgv4));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv5, 0xff, sizeof(p->pgv5));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxCompressor_uninit(u_fxCompressor* p) {
	return tzpl_errNone;
}

tzpl_SErr u_fxCompressor_reset(u_fxCompressor* p) {
	u_fxCompressor_uninit(p);
	u_fxCompressor_init(p);
	return tzpl_errNone;
}

void u_fxCompressor_process(u_fxCompressor* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd4 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[4].isConst[c];
		u32 v = p->ins[4].version[c];
		u8 d = !k ? 2 : (v != p->pgv4[c] ? 1 : 0);
		if (d > pgd4) pgd4 = d;
		p->pgv4[c] = k ? v : 0xffffffffu;
	}
	u8 pgd3 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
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
	u8 pgd5 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[5].isConst[c];
		u32 v = p->ins[5].version[c];
		u8 d = !k ? 2 : (v != p->pgv5[c] ? 1 : 0);
		if (d > pgd5) pgd5 = d;
		p->pgv5[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd4});
	u8 pg1 = std::max<u8>({p->pg_first, pgd3});
	u8 pg2 = std::max<u8>({p->pg_first, pgd1});
	u8 pg3 = std::max<u8>({p->pg_first, pgd2});
	u8 pg4 = std::max<u8>({p->pg_first, pgd5});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in4 = (f32*)p->ins[4].chans[0];
	f32* __restrict r_bv19 = p->bk19;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in4 = r_in4 + (bi) * 1;
		f32& bv19 = r_bv19[(bi) * pgS0];

		// LOOP  2 [3] Block 1
		bv19 = std::pow(0.01f, (1.0f / (in4[0] * p->v8))); // 7 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in4 = (f32*)p->ins[4].chans[0];
	f32* __restrict r_bv19 = p->bk19;
		f32* in4 = r_in4 + (bi) * 1;
		f32& bv19 = r_bv19[(bi) * pgS0];

		// LOOP  2 [3] Block 1
		bv19 = std::pow(0.01f, (1.0f / (in4[0] * p->v8))); // 7 Rate

	}
	if (pg1 == 2) {
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv13 = p->bk13;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv13 = r_bv13[(bi) * pgS1];

		// LOOP  4 [3] Block 1
		bv13 = std::pow(0.01f, (1.0f / (in3[0] * p->v8))); // 9 Rate

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv13 = p->bk13;
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv13 = r_bv13[(bi) * pgS1];

		// LOOP  4 [3] Block 1
		bv13 = std::pow(0.01f, (1.0f / (in3[0] * p->v8))); // 9 Rate

	}
	if (pg2 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv34 = p->bk34;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv34 = r_bv34[(bi) * pgS2];

		// LOOP  5 [] Block 1
		bv34 = -in1[0]; // 13 Rate

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv34 = p->bk34;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv34 = r_bv34[(bi) * pgS2];

		// LOOP  5 [] Block 1
		bv34 = -in1[0]; // 13 Rate

	}
	if (pg3 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv43 = p->bk43;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv43 = r_bv43[(bi) * pgS3];

		// LOOP  6 [] Block 1
		bv43 = (-1.0f + (1.0f / in2[0])); // 15 Rate

		}
	} else if (pg3 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv43 = p->bk43;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv43 = r_bv43[(bi) * pgS3];

		// LOOP  6 [] Block 1
		bv43 = (-1.0f + (1.0f / in2[0])); // 15 Rate

	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_v6 = p->bt6;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v6 = r_v6 + (bi) * 4;

		// LOOP  0 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v6[i] = std::abs(r_in0[i][bi]); // 2 Temp
		}

	}
	}
	{
	f32 l_d0 = p->d0;
	f32* __restrict r_in5 = (f32*)p->ins[5].chans[0];
	f32* __restrict r_bv19 = p->bk19;
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv43 = p->bk43;
	f32* __restrict r_v6 = p->bt6;
	f32* __restrict r_v49 = p->bt49;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in5 = r_in5 + (bi) * 1;
		f32& bv19 = r_bv19[(bi) * pgS0];
		f32& bv13 = r_bv13[(bi) * pgS1];
		f32& bv34 = r_bv34[(bi) * pgS2];
		f32& bv43 = r_bv43[(bi) * pgS3];
		f32* v6 = r_v6 + (bi) * 4;
		f32& v49 = r_v49[bi];

		// LOOP  1 [0 2 4 5 6 7] Audio 1
		f32 v7 = reduce_rows<2, 1>(0, v6, [](f32 z, f32 x){ return std::max(z, x); }); // 3 FanOut
		f32 v20 = l_d0; // 4 FanOut
		f32 v26 = (v7 + (((v7 > v20) ? bv13 : bv19) * (v20 - v7))); // 10 FanOut
		l_d0 = v26; // 11
		v49 = std::pow(10.0f, (0.05f * ((std::max((bv34 + (20.0f * std::log10(std::max(v26, 1e-06f)))), 0.0f) * bv43) + in5[0]))); // 17 Broadcast

	}
	p->d0 = l_d0;
	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v49 = p->bt49;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v49 = r_v49[bi];

		// LOOP  8 [0 1] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (r_in0[i][bi] * v49); // 18 Sink outlet
		}

	}
	}
	u_fxCompressor_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxCompressor_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxCompressor_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxCompressor_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxCompressor_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxCompressor_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxCompressor_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxCompressor_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxCompressor";
	def.funs = u_fxCompressor_funs;
	def.num_ins = 6;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"threshold", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {-60.0, 0.0, -24.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"ratio", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {1.0, 20.0, 4.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"attack", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 0.1, 0.01, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"release", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.02, 1.0, 0.12, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"makeup", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 24.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxCompressor = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
