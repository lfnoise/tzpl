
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

extern tzpl_SynthFuns u_fxFlanger_funs;

typedef struct u_fxFlanger {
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
	f32 v44;
	f32 v37;
	f64 v12;

	// block buffers (maxBlock rows)
	f64* rc0_x;
	f64* rc0_a;
	f64* rc0_b;
	f64* rc0_w;
	f32* bk38;
	f64* bk13;
	f64* bt9;
	f32* bt45;

	// delays
	f32 *d0[2];
	f64 d1;

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv2[1];
	u32 pgv1[1];
	u32 pgv3[1];
	u32 pgv4[1];
	u8 pg_first;

} u_fxFlanger;

u_fxFlanger* u_fxFlanger_alloc(int32_t maxBlock) {
	u_fxFlanger* p = (u_fxFlanger*)calloc(1, sizeof(u_fxFlanger));
	p->funs = u_fxFlanger_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk38 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk13 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt9 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt45 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	return p;
}

tzpl_SErr u_fxFlanger_free(u_fxFlanger* p) {
	tzpl_SErr u_fxFlanger_uninit(u_fxFlanger* p);
	u_fxFlanger_uninit(p);
	free(p->bk38);
	free(p->bk13);
	free(p->bt9);
	free(p->bt45);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxFlanger_gather(u_fxFlanger* p, i32 from, i32 count) {
}

static inline void u_fxFlanger_scatter(u_fxFlanger* p, i32 from, i32 count) {
}

tzpl_SErr u_fxFlanger_init(u_fxFlanger* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;
	static f32 z4[1] = {}; f32* in4 = z4; (void)in4;

	// LOOP  0 [] Init 1
	f32 v5 = (f32)(p->fs); // 1 FanOut
	p->v44 = ((v5 * 0.0005f) + 2.0f); // 2 Rate
	p->v37 = (0.005f * v5); // 3 Rate
	p->v12 = f64((f32)(p->sd)); // 11 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil((0.009f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0[0] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[1] = (f32*)calloc(d0_size, sizeof(f32));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv4, 0xff, sizeof(p->pgv4));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxFlanger_uninit(u_fxFlanger* p) {
	free(p->d0[0]); p->d0[0] = nullptr;
	free(p->d0[1]); p->d0[1] = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_fxFlanger_reset(u_fxFlanger* p) {
	u_fxFlanger_uninit(p);
	u_fxFlanger_init(p);
	return tzpl_errNone;
}

void u_fxFlanger_process(u_fxFlanger* p, i32 off, i32 n) {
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
	u8 pgd3 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pgd4 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[4].isConst[c];
		u32 v = p->ins[4].version[c];
		u8 d = !k ? 2 : (v != p->pgv4[c] ? 1 : 0);
		if (d > pgd4) pgd4 = d;
		p->pgv4[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3});
	u8 pg3 = std::max<u8>({p->pg_first, pgd4});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv38 = p->bk38;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv38 = r_bv38[(bi) * pgS0];

		// LOOP  1 [0] Block 1
		bv38 = (p->v37 * in2[0]); // 5 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv38 = p->bk38;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv38 = r_bv38[(bi) * pgS0];

		// LOOP  1 [0] Block 1
		bv38 = (p->v37 * in2[0]); // 5 Rate

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f64* __restrict r_bv13 = p->bk13;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv13 = r_bv13[(bi) * pgS1];

		// LOOP  5 [0] Block 1
		bv13 = (f64(in1[0]) * p->v12); // 12 Rate

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f64* __restrict r_bv13 = p->bk13;
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv13 = r_bv13[(bi) * pgS1];

		// LOOP  5 [0] Block 1
		bv13 = (f64(in1[0]) * p->v12); // 12 Rate

	}
	{ // recurrence 0: block form (scan+wrap)
	f64* __restrict r_x = p->rc0_x;
	f64* __restrict r_a = p->rc0_a;
	f64* __restrict r_b = p->rc0_b;
	f64* __restrict r_w = p->rc0_w + 1;
	{
	f64* __restrict r_bv13 = p->bk13;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv13 = r_bv13[(bi) * pgS1];
		r_x[bi] = bv13;
	}
	}
	f64 s = p->d1;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv13 = p->bk13;
	f64* __restrict r_v9 = p->bt9;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv13 = r_bv13[(bi) * pgS1];
		f64& v9 = r_v9[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  2 [5] Audio 1
		v9 = rv; // 6 FanOut
		f64 v14 = (v9 + bv13); // 13 FanOut

	}
	}
	p->d1 = s;
	}
	{
	auto const l_v44 = p->v44;
	f32* __restrict r_bv38 = p->bk38;
	f64* __restrict r_v9 = p->bt9;
	f32* __restrict r_v45 = p->bt45;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f32& bv38 = r_bv38[(bi) * pgS0];
		f64* v9 = r_v9 + (bi);
		f32* v45 = r_v45 + (bi);

		// LOOP  3 [0 1 2] Audio 1
		*(f32x4u*)(v45) = ((f32x4)(l_v44) + ((pgS0 ? *(f32x4u*)(&bv38) : (f32x4)(bv38)) * ((f32x4)(1.0f) - ((f32x4)(0.5f) + ((f32x4)(0.5f) * cospi(((f32x4)(2.0f) * convert<f32>(*(f64x4u*)(v9))))))))); // 7 Broadcast

	}
	for (; bi < off + n; ++bi) {
		f32& bv38 = r_bv38[(bi) * pgS0];
		f64& v9 = r_v9[bi];
		f32& v45 = r_v45[bi];

		// LOOP  3 [0 1 2] Audio 1
		v45 = (l_v44 + (bv38 * (1.0f - (0.5f + (0.5f * tzpl_cospi((2.0f * f32(v9)))))))); // 7 Broadcast

	}
	}
	{
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_in4 = (f32*)p->ins[4].chans[0];
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v45 = p->bt45;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 1;
		f32* in4 = r_in4 + (bi) * 1;
		f32& v45 = r_v45[bi];

		// LOOP  4 [3 6 7] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v46 = tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, v45); // 8 FanOut
			p->d0[i][p->d0_wrpos & p->d0_mask] = (r_in0[i][bi] + (in3[0] * v46)); // 17
			r_out0[i][bi] = (r_in0[i][bi] + (in4[0] * (v46 - r_in0[i][bi]))); // 19 Sink outlet
		}

		++p->d0_wrpos;
	}
	}
	}
	u_fxFlanger_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxFlanger_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxFlanger_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxFlanger_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxFlanger_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxFlanger_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxFlanger_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxFlanger_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxFlanger";
	def.funs = u_fxFlanger_funs;
	def.num_ins = 5;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"rate", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.05, 5.0, 0.25, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"depth", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"feedback", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 0.95, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"mix", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxFlanger = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
