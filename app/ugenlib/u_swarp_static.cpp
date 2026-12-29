
#include "tzpl_plugin_abi.h"
#include "tzpl_matrix_transform.hpp"
#include "tzpl_random.hpp"
#include "tzpl_delay_interp.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <array>
#include "tzpl_dsp/vec_types.hpp"

// ---- variant 0: u_swarp(1)
namespace tzplv_u_swarp_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_swarp_v0_funs;

typedef struct u_swarp_v0 {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	// block buffers (maxBlock rows)
	f32* bk11;
	f32* bk14;
	f32* bk21;
	f32* bk23;

	// parameter groups: cached source versions
	u32 pgv1[1];
	u8 pg_first;

	// constant outputs: the last constant value reported, and whether one was
	f32 oc_last0[1];
	u8 oc_on0[1];

} u_swarp_v0;

u_swarp_v0* u_swarp_v0_alloc(int32_t maxBlock) {
	u_swarp_v0* p = (u_swarp_v0*)calloc(1, sizeof(u_swarp_v0));
	p->funs = u_swarp_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk11 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk14 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk21 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk23 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	return p;
}

tzpl_SErr u_swarp_v0_free(u_swarp_v0* p) {
	tzpl_SErr u_swarp_v0_uninit(u_swarp_v0* p);
	u_swarp_v0_uninit(p);
	free(p->bk11);
	free(p->bk14);
	free(p->bk21);
	free(p->bk23);
	free(p);
	return tzpl_errNone;
}

static inline void u_swarp_v0_gather(u_swarp_v0* p, i32 from, i32 count) {
}

static inline void u_swarp_v0_scatter(u_swarp_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_swarp_v0_init(u_swarp_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	memset(p->oc_on0, 0, sizeof(p->oc_on0));
	return tzpl_errNone;
}

tzpl_SErr u_swarp_v0_uninit(u_swarp_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_swarp_v0_reset(u_swarp_v0* p) {
	u_swarp_v0_uninit(p);
	u_swarp_v0_init(p);
	return tzpl_errNone;
}

void u_swarp_v0_process(u_swarp_v0* p, i32 off, i32 n) {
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
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv23 = p->bk23;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv11 = r_bv11[(bi) * pgS0];
		f32& bv14 = r_bv14[(bi) * pgS0];
		f32& bv21 = r_bv21[(bi) * pgS0];
		f32& bv23 = r_bv23[(bi) * pgS0];

		// LOOP  1 [] Block 1
		bv11 = (in1[0] * 2.0f); // 5 Rate
		bv14 = -in1[0]; // 6 Rate
		bv21 = (2.0f * bv11); // 7 Rate
		bv23 = (2.0f * bv14); // 8 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv23 = p->bk23;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv11 = r_bv11[(bi) * pgS0];
		f32& bv14 = r_bv14[(bi) * pgS0];
		f32& bv21 = r_bv21[(bi) * pgS0];
		f32& bv23 = r_bv23[(bi) * pgS0];

		// LOOP  1 [] Block 1
		bv11 = (in1[0] * 2.0f); // 5 Rate
		bv14 = -in1[0]; // 6 Rate
		bv21 = (2.0f * bv11); // 7 Rate
		bv23 = (2.0f * bv14); // 8 Rate

	}
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv23 = p->bk23;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in1 = r_in1 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32& bv11 = r_bv11[(bi) * pgS0];
		f32& bv14 = r_bv14[(bi) * pgS0];
		f32& bv21 = r_bv21[(bi) * pgS0];
		f32& bv23 = r_bv23[(bi) * pgS0];

		// LOOP  0 [1] Audio 1
		f32 v7 = (-1.0f + (2.0f * in0[0])); // 2 FanOut
		f32 v16 = sgn(v7); // 3 FanOut
		out0[0] = (0.5f + (0.5f * ((v7 == 0.0f) ? 0.0f : ((v16 * (((bv11 * in0[0]) + bv14) - v7)) / ((((bv21 * in0[0]) + bv23) - (v16 * in1[0])) - v7))))); // 9 Sink outlet

	}
	}
	u_swarp_v0_scatter(p, off, n);
	// constant outputs: constant since the start of the block
	{
		bool k = true;
		for (int c = 0; c < 1; ++c) k = k && p->ins[0].isConst[c];
		for (int c = 0; c < 1; ++c) k = k && p->ins[1].isConst[c];
		tzpl_OutPort& o = p->outs[0];
		for (int c = 0; c < 1; ++c) {
			if (!k) { o.isConst[c] = 0; p->oc_on0[c] = 0; continue; }
			f32 v = ((const f32*)o.chans[c])[off];
			bool moved = !p->oc_on0[c] || !(v == p->oc_last0[c]);
			if (moved) { ++o.version[c]; p->oc_last0[c] = v; p->oc_on0[c] = 1; }
			o.isConst[c] = off == 0 ? 1 : (o.isConst[c] && !moved);
		}
	}
	p->pg_first = 0;
}

tzpl_SynthFuns u_swarp_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_swarp_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_swarp_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_swarp_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_swarp_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_swarp_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_swarp_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_swarp_v0";
	def.funs = u_swarp_v0_funs;
	def.num_ins = 2;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"w", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_swarp_0

// ---- variant 1: u_swarp(2)
namespace tzplv_u_swarp_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_swarp_v1_funs;

typedef struct u_swarp_v1 {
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
	f32* bin1;

	// block buffers (maxBlock rows)
	f32* bk11;
	f32* bk14;
	f32* bk21;
	f32* bk23;

	// parameter groups: cached source versions
	u32 pgv1[2];
	u8 pg_first;

	// constant outputs: the last constant value reported, and whether one was
	f32 oc_last0[2];
	u8 oc_on0[2];

} u_swarp_v1;

u_swarp_v1* u_swarp_v1_alloc(int32_t maxBlock) {
	u_swarp_v1* p = (u_swarp_v1*)calloc(1, sizeof(u_swarp_v1));
	p->funs = u_swarp_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk11 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk14 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk21 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk23 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	return p;
}

tzpl_SErr u_swarp_v1_free(u_swarp_v1* p) {
	tzpl_SErr u_swarp_v1_uninit(u_swarp_v1* p);
	u_swarp_v1_uninit(p);
	free(p->bin1);
	free(p->bk11);
	free(p->bk14);
	free(p->bk21);
	free(p->bk23);
	free(p);
	return tzpl_errNone;
}

static inline void u_swarp_v1_gather(u_swarp_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
}

static inline void u_swarp_v1_scatter(u_swarp_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_swarp_v1_init(u_swarp_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	memset(p->oc_on0, 0, sizeof(p->oc_on0));
	return tzpl_errNone;
}

tzpl_SErr u_swarp_v1_uninit(u_swarp_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_swarp_v1_reset(u_swarp_v1* p) {
	u_swarp_v1_uninit(p);
	u_swarp_v1_init(p);
	return tzpl_errNone;
}

void u_swarp_v1_process(u_swarp_v1* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd1 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	i32 pgS0 = pg0 == 2;
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv23 = p->bk23;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv11 = r_bv11 + (bi) * pgS0 * 4;
		f32* bv14 = r_bv14 + (bi) * pgS0 * 4;
		f32* bv21 = r_bv21 + (bi) * pgS0 * 4;
		f32* bv23 = r_bv23 + (bi) * pgS0 * 4;

		// LOOP  1 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv11[i] = (in1[i] * 2.0f); // 5 Rate
			bv14[i] = -in1[i]; // 6 Rate
			bv21[i] = (2.0f * bv11[i]); // 7 Rate
			bv23[i] = (2.0f * bv14[i]); // 8 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv23 = p->bk23;
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv11 = r_bv11 + (bi) * pgS0 * 4;
		f32* bv14 = r_bv14 + (bi) * pgS0 * 4;
		f32* bv21 = r_bv21 + (bi) * pgS0 * 4;
		f32* bv23 = r_bv23 + (bi) * pgS0 * 4;

		// LOOP  1 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv11[i] = (in1[i] * 2.0f); // 5 Rate
			bv14[i] = -in1[i]; // 6 Rate
			bv21[i] = (2.0f * bv11[i]); // 7 Rate
			bv23[i] = (2.0f * bv14[i]); // 8 Rate
		}

	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_in1 = p->bin1;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv23 = p->bk23;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv11 = r_bv11 + (bi) * pgS0 * 4;
		f32* bv14 = r_bv14 + (bi) * pgS0 * 4;
		f32* bv21 = r_bv21 + (bi) * pgS0 * 4;
		f32* bv23 = r_bv23 + (bi) * pgS0 * 4;

		// LOOP  0 [1] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v7 = (-1.0f + (2.0f * r_in0[i][bi])); // 2 FanOut
			f32 v16 = sgn(v7); // 3 FanOut
			r_out0[i][bi] = (0.5f + (0.5f * ((v7 == 0.0f) ? 0.0f : ((v16 * (((bv11[i] * r_in0[i][bi]) + bv14[i]) - v7)) / ((((bv21[i] * r_in0[i][bi]) + bv23[i]) - (v16 * in1[i])) - v7))))); // 9 Sink outlet
		}

	}
	}
	u_swarp_v1_scatter(p, off, n);
	// constant outputs: constant since the start of the block
	{
		bool k = true;
		for (int c = 0; c < 2; ++c) k = k && p->ins[0].isConst[c];
		for (int c = 0; c < 2; ++c) k = k && p->ins[1].isConst[c];
		tzpl_OutPort& o = p->outs[0];
		for (int c = 0; c < 2; ++c) {
			if (!k) { o.isConst[c] = 0; p->oc_on0[c] = 0; continue; }
			f32 v = ((const f32*)o.chans[c])[off];
			bool moved = !p->oc_on0[c] || !(v == p->oc_last0[c]);
			if (moved) { ++o.version[c]; p->oc_last0[c] = v; p->oc_on0[c] = 1; }
			o.isConst[c] = off == 0 ? 1 : (o.isConst[c] && !moved);
		}
	}
	p->pg_first = 0;
}

tzpl_SynthFuns u_swarp_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_swarp_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_swarp_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_swarp_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_swarp_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_swarp_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_swarp_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_swarp_v1";
	def.funs = u_swarp_v1_funs;
	def.num_ins = 2;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"w", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_swarp_1

// ---- the general body: any other arguments
namespace tzplv_u_swarp_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_swarp_g_funs;

typedef struct u_swarp_g {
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
	f32* bout0;

	// block buffers (maxBlock rows)
	f32* bk11;
	f32* bk14;
	f32* bk21;
	f32* bk23;

	// parameter groups: cached source versions
	u32* pgv1;
	u8 pg_first;

	// constant outputs: the last constant value reported, and whether one was
	f32* oc_last0;
	u8* oc_on0;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_swarp_g;

static void u_swarp_g_release(u_swarp_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bout0);
	free(p->bk11);
	free(p->bk14);
	free(p->bk21);
	free(p->bk23);
	free(p->pgv1);
	free(p->oc_last0);
	free(p->oc_on0);
	free(p);
}

u_swarp_g* u_swarp_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_swarp_g* p = (u_swarp_g*)calloc(1, sizeof(u_swarp_g));
	if (!p) return nullptr;
	p->funs = u_swarp_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk11 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk14 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk21 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk23 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->oc_last0 = (decltype(p->oc_last0))voice_calloc((size_t)(p->nd0), sizeof(*p->oc_last0))) != nullptr;
	ok &= (p->oc_on0 = (decltype(p->oc_on0))voice_calloc((size_t)(p->nd0), sizeof(*p->oc_on0))) != nullptr;
	if (!ok) { u_swarp_g_release(p); return nullptr; }
	return p;
}

u_swarp_g* u_swarp_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_swarp_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_swarp_g_free(u_swarp_g* p) {
	tzpl_SErr u_swarp_g_uninit(u_swarp_g* p);
	u_swarp_g_uninit(p);
	u_swarp_g_release(p);
	return tzpl_errNone;
}

static inline void u_swarp_g_gather(u_swarp_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
}

static inline void u_swarp_g_scatter(u_swarp_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_swarp_g_init(u_swarp_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	memset(p->oc_on0, 0, (size_t)(p->nd0));
	return tzpl_errNone;
}

tzpl_SErr u_swarp_g_uninit(u_swarp_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_swarp_g_reset(u_swarp_g* p) {
	u_swarp_g_uninit(p);
	u_swarp_g_init(p);
	return tzpl_errNone;
}

void u_swarp_g_process(u_swarp_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd1 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	i32 pgS0 = pg0 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv23 = p->bk23;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv11 = r_bv11 + (bi) * pgS0 * p->nd0p;
		f32* bv14 = r_bv14 + (bi) * pgS0 * p->nd0p;
		f32* bv21 = r_bv21 + (bi) * pgS0 * p->nd0p;
		f32* bv23 = r_bv23 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv11[i]) = (*(f32x4*)(&in1[i]) * (f32x4)(2.0f)); // 5 Rate
			*(f32x4*)(&bv14[i]) = -*(f32x4*)(&in1[i]); // 6 Rate
			*(f32x4*)(&bv21[i]) = ((f32x4)(2.0f) * *(f32x4*)(&bv11[i])); // 7 Rate
			*(f32x4*)(&bv23[i]) = ((f32x4)(2.0f) * *(f32x4*)(&bv14[i])); // 8 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv23 = p->bk23;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv11 = r_bv11 + (bi) * pgS0 * p->nd0p;
		f32* bv14 = r_bv14 + (bi) * pgS0 * p->nd0p;
		f32* bv21 = r_bv21 + (bi) * pgS0 * p->nd0p;
		f32* bv23 = r_bv23 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv11[i]) = (*(f32x4*)(&in1[i]) * (f32x4)(2.0f)); // 5 Rate
			*(f32x4*)(&bv14[i]) = -*(f32x4*)(&in1[i]); // 6 Rate
			*(f32x4*)(&bv21[i]) = ((f32x4)(2.0f) * *(f32x4*)(&bv11[i])); // 7 Rate
			*(f32x4*)(&bv23[i]) = ((f32x4)(2.0f) * *(f32x4*)(&bv14[i])); // 8 Rate
		}

	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv23 = p->bk23;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f32* bv11 = r_bv11 + (bi) * pgS0 * p->nd0p;
		f32* bv14 = r_bv14 + (bi) * pgS0 * p->nd0p;
		f32* bv21 = r_bv21 + (bi) * pgS0 * p->nd0p;
		f32* bv23 = r_bv23 + (bi) * pgS0 * p->nd0p;

		// LOOP  0 [1] Audio chans
		for (usize i = 0; i < (usize)p->nd0; ++i) {
			f32 v7 = (-1.0f + (2.0f * in0[i])); // 2 FanOut
			f32 v16 = sgn(v7); // 3 FanOut
			out0[i] = (0.5f + (0.5f * ((v7 == 0.0f) ? 0.0f : ((v16 * (((bv11[i] * in0[i]) + bv14[i]) - v7)) / ((((bv21[i] * in0[i]) + bv23[i]) - (v16 * in1[i])) - v7))))); // 9 Sink outlet
		}

	}
	}
	u_swarp_g_scatter(p, off, n);
	// constant outputs: constant since the start of the block
	{
		bool k = true;
		for (int c = 0; c < p->nd0; ++c) k = k && p->ins[0].isConst[c];
		for (int c = 0; c < p->nd0; ++c) k = k && p->ins[1].isConst[c];
		tzpl_OutPort& o = p->outs[0];
		for (int c = 0; c < p->nd0; ++c) {
			if (!k) { o.isConst[c] = 0; p->oc_on0[c] = 0; continue; }
			f32 v = ((const f32*)o.chans[c])[off];
			bool moved = !p->oc_on0[c] || !(v == p->oc_last0[c]);
			if (moved) { ++o.version[c]; p->oc_last0[c] = v; p->oc_on0[c] = 1; }
			o.isConst[c] = off == 0 ? 1 : (o.isConst[c] && !moved);
		}
	}
	p->pg_first = 0;
}

tzpl_SynthFuns u_swarp_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_swarp_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_swarp_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_swarp_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_swarp_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_swarp_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_swarp_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_swarp_g";
	def.funs = u_swarp_g_funs;
	def.num_ins = 2;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"w", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_swarp_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	outs[0].dims[0] = (uint32_t)(1);
	outs[0].dims[1] = (uint32_t)(1);
	outs[0].dims[2] = (uint32_t)(1);
	outs[0].dims[3] = (uint32_t)(a[0]);
	outs[0].rank = 1;
	return tzpl_errNone;
}

tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = { {"chans", 1} };
	tzpl_ArgDefList list = {1, args, u_swarp_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_swarp_g_allocArgs};
	return list;
}



} // namespace tzplv_u_swarp_g

namespace {
struct u_swarp_Variants {
	tzpl_SynthDef defs[2];
	u_swarp_Variants() {
		defs[0] = tzplv_u_swarp_0::load();
		defs[1] = tzplv_u_swarp_1::load();
	}
};
u_swarp_Variants const& u_swarp_variants() { static u_swarp_Variants v; return v; }
const int64_t u_swarp_variantArgs[2][1] = {
	{1},
	{2},
};
int u_swarp_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_swarp_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_swarp_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_swarp_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_swarp_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_swarp_findVariant(a);
	if (k < 0) return tzplv_u_swarp_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_swarp_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_swarp_variants().defs[0];
	def.name = "u_swarp";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_swarp_shapes, u_swarp_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_swarp = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
