
#include "tzpl_plugin_abi.h"
#include "tzpl_matrix_transform.hpp"
#include "tzpl_random.hpp"
#include "tzpl_delay_interp.hpp"
#include "tzpl_dsp/scan.hpp"
#include "tzpl_dsp/state_space.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <array>
#include "tzpl_dsp/vec_types.hpp"

// ---- variant 0: u_blip(1)
namespace tzplv_u_blip_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_blip_v0_funs;

typedef struct u_blip_v0 {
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
	f32 v18;

	// block buffers (maxBlock rows)
	f64* rc0_x;
	f64* rc0_a;
	f64* rc0_b;
	f64* rc0_w;
	f64* bk7;
	f32* bk26;
	f32* bk27;
	f32* bk42;
	f32* bk63;
	f32* bk65;
	f32* bk34;
	f32* bk40;
	f32* bk44;
	f32* bk85;
	f64* bt3;

	// delays
	f64 d0;

	u64 d0_mask;
	// parameter groups: cached source versions
	u32 pgv0[1];
	u32 pgv1[1];
	u32 pgv2[1];
	u8 pg_first;

} u_blip_v0;

u_blip_v0* u_blip_v0_alloc(int32_t maxBlock) {
	u_blip_v0* p = (u_blip_v0*)calloc(1, sizeof(u_blip_v0));
	p->funs = u_blip_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk7 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk26 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk27 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk42 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk63 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk65 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk34 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk40 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk44 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk85 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt3 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	return p;
}

tzpl_SErr u_blip_v0_free(u_blip_v0* p) {
	tzpl_SErr u_blip_v0_uninit(u_blip_v0* p);
	u_blip_v0_uninit(p);
	free(p->bk7);
	free(p->bk26);
	free(p->bk27);
	free(p->bk42);
	free(p->bk63);
	free(p->bk65);
	free(p->bk34);
	free(p->bk40);
	free(p->bk44);
	free(p->bk85);
	free(p->bt3);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_blip_v0_gather(u_blip_v0* p, i32 from, i32 count) {
}

static inline void u_blip_v0_scatter(u_blip_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_blip_v0_init(u_blip_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;

	// LOOP  2 [] Init 1
	p->v6 = f64((f32)(p->sd)); // 3 Rate
	p->v18 = ((f32)(p->fs) * 0.5f); // 12 Rate

	memset(p->pgv0, 0xff, sizeof(p->pgv0));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_blip_v0_uninit(u_blip_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_blip_v0_reset(u_blip_v0* p) {
	u_blip_v0_uninit(p);
	u_blip_v0_init(p);
	return tzpl_errNone;
}

void u_blip_v0_process(u_blip_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd0 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[0].isConst[c];
		u32 v = p->ins[0].version[c];
		u8 d = !k ? 2 : (v != p->pgv0[c] ? 1 : 0);
		if (d > pgd0) pgd0 = d;
		p->pgv0[c] = k ? v : 0xffffffffu;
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd0});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd2});
	u8 pg3 = std::max<u8>({p->pg_first, pgd2, pgd0});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f64* __restrict r_bv7 = p->bk7;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f64& bv7 = r_bv7[(bi) * pgS0];

		// LOOP  1 [2] Block 1
		bv7 = (f64(in0[0]) * p->v6); // 4 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f64* __restrict r_bv7 = p->bk7;
		f32* in0 = r_in0 + (bi) * 1;
		f64& bv7 = r_bv7[(bi) * pgS0];

		// LOOP  1 [2] Block 1
		bv7 = (f64(in0[0]) * p->v6); // 4 Rate

	}
	if (pg3 == 2) {
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv26 = p->bk26;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv63 = p->bk63;
	f32* __restrict r_bv65 = p->bk65;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv40 = p->bk40;
	f32* __restrict r_bv44 = p->bk44;
	f32* __restrict r_bv85 = p->bk85;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv26 = r_bv26[(bi) * pgS3];
		f32& bv27 = r_bv27[(bi) * pgS3];
		f32& bv42 = r_bv42[(bi) * pgS3];
		f32& bv63 = r_bv63[(bi) * pgS3];
		f32& bv65 = r_bv65[(bi) * pgS3];
		f32& bv34 = r_bv34[(bi) * pgS3];
		f32& bv40 = r_bv40[(bi) * pgS3];
		f32& bv44 = r_bv44[(bi) * pgS3];
		f32& bv85 = r_bv85[(bi) * pgS3];

		// LOOP  6 [1 2 5] Block 1
		bv26 = std::min(std::max(in2[0], 1.0f), std::floor((p->v18 / std::max(std::abs(in0[0]), 16.0f)))); // 13 Rate
		bv27 = std::floor(bv26); // 14 Rate
		bv42 = (0.5f / bv27); // 15 Rate
		bv63 = (4.0f * bv27); // 16 Rate
		bv65 = (bv63 + 2.0f); // 17 Rate
		bv34 = std::min(std::max((bv26 - bv27), 0.0f), 1.0f); // 19 Rate
		bv40 = ((bv34 * bv34) * (3.0f - (2.0f * bv34))); // 20 Rate
		bv44 = (0.5f / (bv27 + 1.0f)); // 21 Rate
		bv85 = (bv63 + 6.0f); // 22 Rate

		}
	} else if (pg3 == 1) {
		i32 bi = off;
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv26 = p->bk26;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv63 = p->bk63;
	f32* __restrict r_bv65 = p->bk65;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv40 = p->bk40;
	f32* __restrict r_bv44 = p->bk44;
	f32* __restrict r_bv85 = p->bk85;
		f32* in0 = r_in0 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv26 = r_bv26[(bi) * pgS3];
		f32& bv27 = r_bv27[(bi) * pgS3];
		f32& bv42 = r_bv42[(bi) * pgS3];
		f32& bv63 = r_bv63[(bi) * pgS3];
		f32& bv65 = r_bv65[(bi) * pgS3];
		f32& bv34 = r_bv34[(bi) * pgS3];
		f32& bv40 = r_bv40[(bi) * pgS3];
		f32& bv44 = r_bv44[(bi) * pgS3];
		f32& bv85 = r_bv85[(bi) * pgS3];

		// LOOP  6 [1 2 5] Block 1
		bv26 = std::min(std::max(in2[0], 1.0f), std::floor((p->v18 / std::max(std::abs(in0[0]), 16.0f)))); // 13 Rate
		bv27 = std::floor(bv26); // 14 Rate
		bv42 = (0.5f / bv27); // 15 Rate
		bv63 = (4.0f * bv27); // 16 Rate
		bv65 = (bv63 + 2.0f); // 17 Rate
		bv34 = std::min(std::max((bv26 - bv27), 0.0f), 1.0f); // 19 Rate
		bv40 = ((bv34 * bv34) * (3.0f - (2.0f * bv34))); // 20 Rate
		bv44 = (0.5f / (bv27 + 1.0f)); // 21 Rate
		bv85 = (bv63 + 6.0f); // 22 Rate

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
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv65 = p->bk65;
	f32* __restrict r_bv40 = p->bk40;
	f32* __restrict r_bv44 = p->bk44;
	f32* __restrict r_bv85 = p->bk85;
	f64* __restrict r_v3 = p->bt3;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f32* in1 = r_in1 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32& bv42 = r_bv42[(bi) * pgS3];
		f32& bv65 = r_bv65[(bi) * pgS3];
		f32& bv40 = r_bv40[(bi) * pgS3];
		f32& bv44 = r_bv44[(bi) * pgS3];
		f32& bv85 = r_bv85[(bi) * pgS3];
		f64* v3 = r_v3 + (bi);

		// LOOP  4 [0 3 6] Audio 1
		f32x4 v13 = (convert<f32>(*(f64x4u*)(v3)) + *(f32x4u*)(in1)); // 8 FanOut
		f32x4 v15 = (v13 - floor(v13)); // 9 FanOut
		f32x4 v55 = sinpi(((f32x4)(2.0f) * v15)); // 10 FanOut
		f32x4 v75 = vsel(cmp01<i32>(v55 == (f32x4)(0.0f)), (f32x4)(1.0f), ((pgS3 ? *(f32x4u*)(&bv42) : (f32x4)(bv42)) * ((f32x4)(-1.0f) + (sinpi(((pgS3 ? *(f32x4u*)(&bv65) : (f32x4)(bv65)) * v15)) / v55)))); // 18 FanOut
		*(f32x4u*)out0 = (v75 + ((pgS3 ? *(f32x4u*)(&bv40) : (f32x4)(bv40)) * (vsel(cmp01<i32>(v55 == (f32x4)(0.0f)), (f32x4)(1.0f), ((pgS3 ? *(f32x4u*)(&bv44) : (f32x4)(bv44)) * ((f32x4)(-1.0f) + (sinpi(((pgS3 ? *(f32x4u*)(&bv85) : (f32x4)(bv85)) * v15)) / v55)))) - v75))); // 23 Sink outlet

	}
	for (; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32& bv42 = r_bv42[(bi) * pgS3];
		f32& bv65 = r_bv65[(bi) * pgS3];
		f32& bv40 = r_bv40[(bi) * pgS3];
		f32& bv44 = r_bv44[(bi) * pgS3];
		f32& bv85 = r_bv85[(bi) * pgS3];
		f64& v3 = r_v3[bi];

		// LOOP  4 [0 3 6] Audio 1
		f32 v13 = (f32(v3) + in1[0]); // 8 FanOut
		f32 v15 = (v13 - std::floor(v13)); // 9 FanOut
		f32 v55 = tzpl_sinpi((2.0f * v15)); // 10 FanOut
		f32 v75 = ((v55 == 0.0f) ? 1.0f : (bv42 * (-1.0f + (tzpl_sinpi((bv65 * v15)) / v55)))); // 18 FanOut
		out0[0] = (v75 + (bv40 * (((v55 == 0.0f) ? 1.0f : (bv44 * (-1.0f + (tzpl_sinpi((bv85 * v15)) / v55)))) - v75))); // 23 Sink outlet

	}
	}
	u_blip_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_blip_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_blip_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_blip_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_blip_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_blip_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_blip_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_blip_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_blip_v0";
	def.funs = u_blip_v0_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"fm", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 440.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"pm", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"numHarmonics", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {1.0, 200.0, 10.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_blip_0

// ---- variant 1: u_blip(2)
namespace tzplv_u_blip_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_blip_v1_funs;

typedef struct u_blip_v1 {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin0;
	f32* bin2;

	// instance variables
	f64 v6;
	f32 v18;

	// block buffers (maxBlock rows)
	f64* bk7;
	f32* bk26;
	f32* bk27;
	f32* bk42;
	f32* bk63;
	f32* bk65;
	f32* bk34;
	f32* bk40;
	f32* bk44;
	f32* bk85;

	// delays
	f64 d0[2];

	u64 d0_mask;
	// parameter groups: cached source versions
	u32 pgv0[2];
	u32 pgv1[2];
	u32 pgv2[2];
	u8 pg_first;

} u_blip_v1;

u_blip_v1* u_blip_v1_alloc(int32_t maxBlock) {
	u_blip_v1* p = (u_blip_v1*)calloc(1, sizeof(u_blip_v1));
	p->funs = u_blip_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin0 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk7 = (f64*)calloc((size_t)maxBlock * 4, sizeof(f64));
	p->bk26 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk27 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk42 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk63 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk65 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk34 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk40 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk44 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk85 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	return p;
}

tzpl_SErr u_blip_v1_free(u_blip_v1* p) {
	tzpl_SErr u_blip_v1_uninit(u_blip_v1* p);
	u_blip_v1_uninit(p);
	free(p->bin0);
	free(p->bin2);
	free(p->bk7);
	free(p->bk26);
	free(p->bk27);
	free(p->bk42);
	free(p->bk63);
	free(p->bk65);
	free(p->bk34);
	free(p->bk40);
	free(p->bk44);
	free(p->bk85);
	free(p);
	return tzpl_errNone;
}

static inline void u_blip_v1_gather(u_blip_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin0[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin2[i * 4 + c] = src[i];
	}
}

static inline void u_blip_v1_scatter(u_blip_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_blip_v1_init(u_blip_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in2 = p->bin2; (void)in2;

	// LOOP  2 [] Init 1
	p->v6 = f64((f32)(p->sd)); // 3 Rate
	p->v18 = ((f32)(p->fs) * 0.5f); // 12 Rate

	memset(p->pgv0, 0xff, sizeof(p->pgv0));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_blip_v1_uninit(u_blip_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_blip_v1_reset(u_blip_v1* p) {
	u_blip_v1_uninit(p);
	u_blip_v1_init(p);
	return tzpl_errNone;
}

void u_blip_v1_process(u_blip_v1* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd0 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[0].isConst[c];
		u32 v = p->ins[0].version[c];
		u8 d = !k ? 2 : (v != p->pgv0[c] ? 1 : 0);
		if (d > pgd0) pgd0 = d;
		p->pgv0[c] = k ? v : 0xffffffffu;
	}
	u8 pgd1 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pgd2 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd0});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd2});
	u8 pg3 = std::max<u8>({p->pg_first, pgd2, pgd0});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	if (p->pg_first || pgd0) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin0[i * 4 + c] = src[i];
	}
	if (p->pg_first || pgd2) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin2[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in0 = p->bin0;
	f64* __restrict r_bv7 = p->bk7;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 4;
		f64* bv7 = r_bv7 + (bi) * pgS0 * 4;

		// LOOP  1 [2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv7[i] = (f64(in0[i]) * p->v6); // 4 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in0 = p->bin0;
	f64* __restrict r_bv7 = p->bk7;
		f32* in0 = r_in0 + (bi) * 4;
		f64* bv7 = r_bv7 + (bi) * pgS0 * 4;

		// LOOP  1 [2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv7[i] = (f64(in0[i]) * p->v6); // 4 Rate
		}

	}
	if (pg3 == 2) {
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv26 = p->bk26;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv63 = p->bk63;
	f32* __restrict r_bv65 = p->bk65;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv40 = p->bk40;
	f32* __restrict r_bv44 = p->bk44;
	f32* __restrict r_bv85 = p->bk85;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 4;
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv26 = r_bv26 + (bi) * pgS3 * 4;
		f32* bv27 = r_bv27 + (bi) * pgS3 * 4;
		f32* bv42 = r_bv42 + (bi) * pgS3 * 4;
		f32* bv63 = r_bv63 + (bi) * pgS3 * 4;
		f32* bv65 = r_bv65 + (bi) * pgS3 * 4;
		f32* bv34 = r_bv34 + (bi) * pgS3 * 4;
		f32* bv40 = r_bv40 + (bi) * pgS3 * 4;
		f32* bv44 = r_bv44 + (bi) * pgS3 * 4;
		f32* bv85 = r_bv85 + (bi) * pgS3 * 4;

		// LOOP  5 [1 2 4] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv26[i] = std::min(std::max(in2[i], 1.0f), std::floor((p->v18 / std::max(std::abs(in0[i]), 16.0f)))); // 13 Rate
			bv27[i] = std::floor(bv26[i]); // 14 Rate
			bv42[i] = (0.5f / bv27[i]); // 15 Rate
			bv63[i] = (4.0f * bv27[i]); // 16 Rate
			bv65[i] = (bv63[i] + 2.0f); // 17 Rate
			bv34[i] = std::min(std::max((bv26[i] - bv27[i]), 0.0f), 1.0f); // 19 Rate
			bv40[i] = ((bv34[i] * bv34[i]) * (3.0f - (2.0f * bv34[i]))); // 20 Rate
			bv44[i] = (0.5f / (bv27[i] + 1.0f)); // 21 Rate
			bv85[i] = (bv63[i] + 6.0f); // 22 Rate
		}

		}
	} else if (pg3 == 1) {
		i32 bi = off;
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv26 = p->bk26;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv63 = p->bk63;
	f32* __restrict r_bv65 = p->bk65;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv40 = p->bk40;
	f32* __restrict r_bv44 = p->bk44;
	f32* __restrict r_bv85 = p->bk85;
		f32* in0 = r_in0 + (bi) * 4;
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv26 = r_bv26 + (bi) * pgS3 * 4;
		f32* bv27 = r_bv27 + (bi) * pgS3 * 4;
		f32* bv42 = r_bv42 + (bi) * pgS3 * 4;
		f32* bv63 = r_bv63 + (bi) * pgS3 * 4;
		f32* bv65 = r_bv65 + (bi) * pgS3 * 4;
		f32* bv34 = r_bv34 + (bi) * pgS3 * 4;
		f32* bv40 = r_bv40 + (bi) * pgS3 * 4;
		f32* bv44 = r_bv44 + (bi) * pgS3 * 4;
		f32* bv85 = r_bv85 + (bi) * pgS3 * 4;

		// LOOP  5 [1 2 4] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv26[i] = std::min(std::max(in2[i], 1.0f), std::floor((p->v18 / std::max(std::abs(in0[i]), 16.0f)))); // 13 Rate
			bv27[i] = std::floor(bv26[i]); // 14 Rate
			bv42[i] = (0.5f / bv27[i]); // 15 Rate
			bv63[i] = (4.0f * bv27[i]); // 16 Rate
			bv65[i] = (bv63[i] + 2.0f); // 17 Rate
			bv34[i] = std::min(std::max((bv26[i] - bv27[i]), 0.0f), 1.0f); // 19 Rate
			bv40[i] = ((bv34[i] * bv34[i]) * (3.0f - (2.0f * bv34[i]))); // 20 Rate
			bv44[i] = (0.5f / (bv27[i] + 1.0f)); // 21 Rate
			bv85[i] = (bv63[i] + 6.0f); // 22 Rate
		}

	}
	{
	alignas(32) f64 l_d0[2]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	f32* const* __restrict r_in1 = (f32* const*)p->ins[1].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f64* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv65 = p->bk65;
	f32* __restrict r_bv40 = p->bk40;
	f32* __restrict r_bv44 = p->bk44;
	f32* __restrict r_bv85 = p->bk85;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64* bv7 = r_bv7 + (bi) * pgS0 * 4;
		f32* bv42 = r_bv42 + (bi) * pgS3 * 4;
		f32* bv65 = r_bv65 + (bi) * pgS3 * 4;
		f32* bv40 = r_bv40 + (bi) * pgS3 * 4;
		f32* bv44 = r_bv44 + (bi) * pgS3 * 4;
		f32* bv85 = r_bv85 + (bi) * pgS3 * 4;

		// LOOP  0 [1 3 5] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f64 v3 = l_d0[i]; // 1 FanOut
			f64 v8 = (v3 + bv7[i]); // 5 FanOut
			l_d0[i] = (v8 - std::floor(v8)); // 6
			f32 v13 = (f32(v3) + r_in1[i][bi]); // 8 FanOut
			f32 v15 = (v13 - std::floor(v13)); // 9 FanOut
			f32 v55 = tzpl_sinpi((2.0f * v15)); // 10 FanOut
			f32 v75 = ((v55 == 0.0f) ? 1.0f : (bv42[i] * (-1.0f + (tzpl_sinpi((bv65[i] * v15)) / v55)))); // 18 FanOut
			r_out0[i][bi] = (v75 + (bv40[i] * (((v55 == 0.0f) ? 1.0f : (bv44[i] * (-1.0f + (tzpl_sinpi((bv85[i] * v15)) / v55)))) - v75))); // 23 Sink outlet
		}

	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	}
	u_blip_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_blip_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_blip_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_blip_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_blip_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_blip_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_blip_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_blip_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_blip_v1";
	def.funs = u_blip_v1_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"fm", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 440.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"pm", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"numHarmonics", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {1.0, 200.0, 10.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_blip_1

// ---- the general body: any other arguments
namespace tzplv_u_blip_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_blip_g_funs;

typedef struct u_blip_g {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin0;
	f32* bin1;
	f32* bin2;
	f32* bout0;

	// instance variables
	f64 v6;
	f32 v18;

	// block buffers (maxBlock rows)
	f64* bk7;
	f32* bk26;
	f32* bk27;
	f32* bk42;
	f32* bk63;
	f32* bk65;
	f32* bk34;
	f32* bk40;
	f32* bk44;
	f32* bk85;

	// delays
	f64* d0;

	u64 d0_mask;
	// parameter groups: cached source versions
	u32* pgv0;
	u32* pgv1;
	u32* pgv2;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_blip_g;

static void u_blip_g_release(u_blip_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bout0);
	free(p->bk7);
	free(p->bk26);
	free(p->bk27);
	free(p->bk42);
	free(p->bk63);
	free(p->bk65);
	free(p->bk34);
	free(p->bk40);
	free(p->bk44);
	free(p->bk85);
	free(p->d0);
	free(p->pgv0);
	free(p->pgv1);
	free(p->pgv2);
	free(p);
}

u_blip_g* u_blip_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_blip_g* p = (u_blip_g*)calloc(1, sizeof(u_blip_g));
	if (!p) return nullptr;
	p->funs = u_blip_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk7 = (f64*)calloc((size_t)maxBlock * p->nd0p, sizeof(f64))) != nullptr;
	ok &= (p->bk26 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk27 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk42 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk63 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk65 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk34 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk40 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk44 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk85 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->pgv0 = (decltype(p->pgv0))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv0))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv2))) != nullptr;
	if (!ok) { u_blip_g_release(p); return nullptr; }
	return p;
}

u_blip_g* u_blip_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_blip_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_blip_g_free(u_blip_g* p) {
	tzpl_SErr u_blip_g_uninit(u_blip_g* p);
	u_blip_g_uninit(p);
	u_blip_g_release(p);
	return tzpl_errNone;
}

static inline void u_blip_g_gather(u_blip_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
}

static inline void u_blip_g_scatter(u_blip_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_blip_g_init(u_blip_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;

	// LOOP  2 [] Init 1
	p->v6 = f64((f32)(p->sd)); // 3 Rate
	p->v18 = ((f32)(p->fs) * 0.5f); // 12 Rate

	memset(p->pgv0, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_blip_g_uninit(u_blip_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_blip_g_reset(u_blip_g* p) {
	u_blip_g_uninit(p);
	u_blip_g_init(p);
	return tzpl_errNone;
}

void u_blip_g_process(u_blip_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd0 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[0].isConst[c];
		u32 v = p->ins[0].version[c];
		u8 d = !k ? 2 : (v != p->pgv0[c] ? 1 : 0);
		if (d > pgd0) pgd0 = d;
		p->pgv0[c] = k ? v : 0xffffffffu;
	}
	u8 pgd1 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pgd2 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd0});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd2});
	u8 pg3 = std::max<u8>({p->pg_first, pgd2, pgd0});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	if (p->pg_first || pgd0) tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	if (p->pg_first || pgd2) tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	if (pg0 == 2) {
	f32* __restrict r_in0 = p->bin0;
	f64* __restrict r_bv7 = p->bk7;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f64* bv7 = r_bv7 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f64x4*)(&bv7[i]) = (convert<f64>(*(f32x4*)(&in0[i])) * (f64x4)(p->v6)); // 4 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in0 = p->bin0;
	f64* __restrict r_bv7 = p->bk7;
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f64* bv7 = r_bv7 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f64x4*)(&bv7[i]) = (convert<f64>(*(f32x4*)(&in0[i])) * (f64x4)(p->v6)); // 4 Rate
		}

	}
	if (pg3 == 2) {
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv26 = p->bk26;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv63 = p->bk63;
	f32* __restrict r_bv65 = p->bk65;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv40 = p->bk40;
	f32* __restrict r_bv44 = p->bk44;
	f32* __restrict r_bv85 = p->bk85;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv26 = r_bv26 + (bi) * pgS3 * p->nd0p;
		f32* bv27 = r_bv27 + (bi) * pgS3 * p->nd0p;
		f32* bv42 = r_bv42 + (bi) * pgS3 * p->nd0p;
		f32* bv63 = r_bv63 + (bi) * pgS3 * p->nd0p;
		f32* bv65 = r_bv65 + (bi) * pgS3 * p->nd0p;
		f32* bv34 = r_bv34 + (bi) * pgS3 * p->nd0p;
		f32* bv40 = r_bv40 + (bi) * pgS3 * p->nd0p;
		f32* bv44 = r_bv44 + (bi) * pgS3 * p->nd0p;
		f32* bv85 = r_bv85 + (bi) * pgS3 * p->nd0p;

		// LOOP  5 [1 2 4] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv26[i]) = min(max(*(f32x4*)(&in2[i]), (f32x4)(1.0f)), floor(((f32x4)(p->v18) / max(abs(*(f32x4*)(&in0[i])), (f32x4)(16.0f))))); // 13 Rate
			*(f32x4*)(&bv27[i]) = floor(*(f32x4*)(&bv26[i])); // 14 Rate
			*(f32x4*)(&bv42[i]) = ((f32x4)(0.5f) / *(f32x4*)(&bv27[i])); // 15 Rate
			*(f32x4*)(&bv63[i]) = ((f32x4)(4.0f) * *(f32x4*)(&bv27[i])); // 16 Rate
			*(f32x4*)(&bv65[i]) = (*(f32x4*)(&bv63[i]) + (f32x4)(2.0f)); // 17 Rate
			*(f32x4*)(&bv34[i]) = min(max((*(f32x4*)(&bv26[i]) - *(f32x4*)(&bv27[i])), (f32x4)(0.0f)), (f32x4)(1.0f)); // 19 Rate
			*(f32x4*)(&bv40[i]) = ((*(f32x4*)(&bv34[i]) * *(f32x4*)(&bv34[i])) * ((f32x4)(3.0f) - ((f32x4)(2.0f) * *(f32x4*)(&bv34[i])))); // 20 Rate
			*(f32x4*)(&bv44[i]) = ((f32x4)(0.5f) / (*(f32x4*)(&bv27[i]) + (f32x4)(1.0f))); // 21 Rate
			*(f32x4*)(&bv85[i]) = (*(f32x4*)(&bv63[i]) + (f32x4)(6.0f)); // 22 Rate
		}

		}
	} else if (pg3 == 1) {
		i32 bi = off;
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv26 = p->bk26;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv63 = p->bk63;
	f32* __restrict r_bv65 = p->bk65;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv40 = p->bk40;
	f32* __restrict r_bv44 = p->bk44;
	f32* __restrict r_bv85 = p->bk85;
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv26 = r_bv26 + (bi) * pgS3 * p->nd0p;
		f32* bv27 = r_bv27 + (bi) * pgS3 * p->nd0p;
		f32* bv42 = r_bv42 + (bi) * pgS3 * p->nd0p;
		f32* bv63 = r_bv63 + (bi) * pgS3 * p->nd0p;
		f32* bv65 = r_bv65 + (bi) * pgS3 * p->nd0p;
		f32* bv34 = r_bv34 + (bi) * pgS3 * p->nd0p;
		f32* bv40 = r_bv40 + (bi) * pgS3 * p->nd0p;
		f32* bv44 = r_bv44 + (bi) * pgS3 * p->nd0p;
		f32* bv85 = r_bv85 + (bi) * pgS3 * p->nd0p;

		// LOOP  5 [1 2 4] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv26[i]) = min(max(*(f32x4*)(&in2[i]), (f32x4)(1.0f)), floor(((f32x4)(p->v18) / max(abs(*(f32x4*)(&in0[i])), (f32x4)(16.0f))))); // 13 Rate
			*(f32x4*)(&bv27[i]) = floor(*(f32x4*)(&bv26[i])); // 14 Rate
			*(f32x4*)(&bv42[i]) = ((f32x4)(0.5f) / *(f32x4*)(&bv27[i])); // 15 Rate
			*(f32x4*)(&bv63[i]) = ((f32x4)(4.0f) * *(f32x4*)(&bv27[i])); // 16 Rate
			*(f32x4*)(&bv65[i]) = (*(f32x4*)(&bv63[i]) + (f32x4)(2.0f)); // 17 Rate
			*(f32x4*)(&bv34[i]) = min(max((*(f32x4*)(&bv26[i]) - *(f32x4*)(&bv27[i])), (f32x4)(0.0f)), (f32x4)(1.0f)); // 19 Rate
			*(f32x4*)(&bv40[i]) = ((*(f32x4*)(&bv34[i]) * *(f32x4*)(&bv34[i])) * ((f32x4)(3.0f) - ((f32x4)(2.0f) * *(f32x4*)(&bv34[i])))); // 20 Rate
			*(f32x4*)(&bv44[i]) = ((f32x4)(0.5f) / (*(f32x4*)(&bv27[i]) + (f32x4)(1.0f))); // 21 Rate
			*(f32x4*)(&bv85[i]) = (*(f32x4*)(&bv63[i]) + (f32x4)(6.0f)); // 22 Rate
		}

	}
	{
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_out0 = p->bout0;
	f64* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv65 = p->bk65;
	f32* __restrict r_bv40 = p->bk40;
	f32* __restrict r_bv44 = p->bk44;
	f32* __restrict r_bv85 = p->bk85;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f64* bv7 = r_bv7 + (bi) * pgS0 * p->nd0p;
		f32* bv42 = r_bv42 + (bi) * pgS3 * p->nd0p;
		f32* bv65 = r_bv65 + (bi) * pgS3 * p->nd0p;
		f32* bv40 = r_bv40 + (bi) * pgS3 * p->nd0p;
		f32* bv44 = r_bv44 + (bi) * pgS3 * p->nd0p;
		f32* bv85 = r_bv85 + (bi) * pgS3 * p->nd0p;

		// LOOP  0 [1 3 5] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f64x4 v3 = *(f64x4*)(&p->d0[i]); // 1 FanOut
			f64x4 v8 = (v3 + *(f64x4*)(&bv7[i])); // 5 FanOut
			*(f64x4*)(&p->d0[i]) = (v8 - floor(v8)); // 6 DelayWrite
			f32x4 v13 = (convert<f32>(v3) + *(f32x4*)(&in1[i])); // 8 FanOut
			f32x4 v15 = (v13 - floor(v13)); // 9 FanOut
			f32x4 v55 = sinpi(((f32x4)(2.0f) * v15)); // 10 FanOut
			f32x4 v75 = vsel(cmp01<i32>(v55 == (f32x4)(0.0f)), (f32x4)(1.0f), (*(f32x4*)(&bv42[i]) * ((f32x4)(-1.0f) + (sinpi((*(f32x4*)(&bv65[i]) * v15)) / v55)))); // 18 FanOut
			*(f32x4*)&out0[i] = (v75 + (*(f32x4*)(&bv40[i]) * (vsel(cmp01<i32>(v55 == (f32x4)(0.0f)), (f32x4)(1.0f), (*(f32x4*)(&bv44[i]) * ((f32x4)(-1.0f) + (sinpi((*(f32x4*)(&bv85[i]) * v15)) / v55)))) - v75))); // 23 Sink outlet
		}

	}
	}
	u_blip_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_blip_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_blip_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_blip_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_blip_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_blip_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_blip_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_blip_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_blip_g";
	def.funs = u_blip_g_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"fm", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 440.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"pm", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"numHarmonics", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {1.0, 200.0, 10.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_blip_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	(void)ins; (void)outs;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	ins[0].dims[0] = (uint32_t)(1);
	ins[0].dims[1] = (uint32_t)(1);
	ins[0].dims[2] = (uint32_t)(1);
	ins[0].dims[3] = (uint32_t)(a[0]);
	ins[0].rank = 1;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	ins[1].dims[0] = (uint32_t)(1);
	ins[1].dims[1] = (uint32_t)(1);
	ins[1].dims[2] = (uint32_t)(1);
	ins[1].dims[3] = (uint32_t)(a[0]);
	ins[1].rank = 1;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	ins[2].dims[0] = (uint32_t)(1);
	ins[2].dims[1] = (uint32_t)(1);
	ins[2].dims[2] = (uint32_t)(1);
	ins[2].dims[3] = (uint32_t)(a[0]);
	ins[2].rank = 1;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	outs[0].dims[0] = (uint32_t)(1);
	outs[0].dims[1] = (uint32_t)(1);
	outs[0].dims[2] = (uint32_t)(1);
	outs[0].dims[3] = (uint32_t)(a[0]);
	outs[0].rank = 1;
	return tzpl_errNone;
}

tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = { {"chans", 1} };
	tzpl_ArgDefList list = {1, args, u_blip_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_blip_g_allocArgs};
	return list;
}



} // namespace tzplv_u_blip_g

namespace {
struct u_blip_Variants {
	tzpl_SynthDef defs[2];
	u_blip_Variants() {
		defs[0] = tzplv_u_blip_0::load();
		defs[1] = tzplv_u_blip_1::load();
	}
};
u_blip_Variants const& u_blip_variants() { static u_blip_Variants v; return v; }
const int64_t u_blip_variantArgs[2][1] = {
	{1},
	{2},
};
int u_blip_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_blip_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_blip_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_blip_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_blip_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_blip_findVariant(a);
	if (k < 0) return tzplv_u_blip_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_blip_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_blip_variants().defs[0];
	def.name = "u_blip";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_blip_shapes, u_blip_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_blip = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
