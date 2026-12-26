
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

// ---- variant 0: u_pan(1)
namespace tzplv_u_pan_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_pan_v0_funs;

typedef struct u_pan_v0 {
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
	f32* bk5;
	f32* bk23;
	f32* bk7;
	f32* bk33;

	// parameter groups: cached source versions
	u32 pgv1[1];
	u8 pg_first;

	// constant outputs: the last constant value reported, and whether one was
	f32 oc_last0[1];
	u8 oc_on0[1];
	f32 oc_last1[1];
	u8 oc_on1[1];

} u_pan_v0;

u_pan_v0* u_pan_v0_alloc(int32_t maxBlock) {
	u_pan_v0* p = (u_pan_v0*)calloc(1, sizeof(u_pan_v0));
	p->funs = u_pan_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk5 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk23 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk7 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk33 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	return p;
}

tzpl_SErr u_pan_v0_free(u_pan_v0* p) {
	tzpl_SErr u_pan_v0_uninit(u_pan_v0* p);
	u_pan_v0_uninit(p);
	free(p->bk5);
	free(p->bk23);
	free(p->bk7);
	free(p->bk33);
	free(p);
	return tzpl_errNone;
}

static inline void u_pan_v0_gather(u_pan_v0* p, i32 from, i32 count) {
}

static inline void u_pan_v0_scatter(u_pan_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_pan_v0_init(u_pan_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	memset(p->oc_on0, 0, sizeof(p->oc_on0));
	memset(p->oc_on1, 0, sizeof(p->oc_on1));
	return tzpl_errNone;
}

tzpl_SErr u_pan_v0_uninit(u_pan_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_pan_v0_reset(u_pan_v0* p) {
	u_pan_v0_uninit(p);
	u_pan_v0_init(p);
	return tzpl_errNone;
}

void u_pan_v0_process(u_pan_v0* p, i32 off, i32 n) {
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
	f32* __restrict r_bv5 = p->bk5;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv33 = p->bk33;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv5 = r_bv5[(bi) * pgS0];
		f32& bv23 = r_bv23[(bi) * pgS0];
		f32& bv7 = r_bv7[(bi) * pgS0];
		f32& bv33 = r_bv33[(bi) * pgS0];

		// LOOP  1 [] Block 1
		bv5 = (0.5f + (0.5f * in1[0])); // 3 Rate
		bv23 = (1.0f + (bv5 * (-0.003064942f + (bv5 * (-1.1656365f + (0.1687015f * in1[0])))))); // 4 Rate
		bv7 = (1.0f - bv5); // 6 Rate
		bv33 = (1.0f + (bv7 * (-0.003064942f + (bv7 * (-1.3343381f + (bv7 * 0.337403f)))))); // 7 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv5 = p->bk5;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv33 = p->bk33;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv5 = r_bv5[(bi) * pgS0];
		f32& bv23 = r_bv23[(bi) * pgS0];
		f32& bv7 = r_bv7[(bi) * pgS0];
		f32& bv33 = r_bv33[(bi) * pgS0];

		// LOOP  1 [] Block 1
		bv5 = (0.5f + (0.5f * in1[0])); // 3 Rate
		bv23 = (1.0f + (bv5 * (-0.003064942f + (bv5 * (-1.1656365f + (0.1687015f * in1[0])))))); // 4 Rate
		bv7 = (1.0f - bv5); // 6 Rate
		bv33 = (1.0f + (bv7 * (-0.003064942f + (bv7 * (-1.3343381f + (bv7 * 0.337403f)))))); // 7 Rate

	}
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_out1 = (f32*)p->outs[1].chans[0];
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv33 = p->bk33;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32* out1 = r_out1 + (bi) * 1;
		f32& bv23 = r_bv23[(bi) * pgS0];
		f32& bv33 = r_bv33[(bi) * pgS0];

		// LOOP  0 [1] Audio 1
		out0[0] = (in0[0] * bv23); // 5 Sink outlet
		out1[0] = (in0[0] * bv33); // 8 Sink outlet

	}
	}
	u_pan_v0_scatter(p, off, n);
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
	{
		bool k = true;
		for (int c = 0; c < 1; ++c) k = k && p->ins[0].isConst[c];
		for (int c = 0; c < 1; ++c) k = k && p->ins[1].isConst[c];
		tzpl_OutPort& o = p->outs[1];
		for (int c = 0; c < 1; ++c) {
			if (!k) { o.isConst[c] = 0; p->oc_on1[c] = 0; continue; }
			f32 v = ((const f32*)o.chans[c])[off];
			bool moved = !p->oc_on1[c] || !(v == p->oc_last1[c]);
			if (moved) { ++o.version[c]; p->oc_last1[c] = v; p->oc_on1[c] = 1; }
			o.isConst[c] = off == 0 ? 1 : (o.isConst[c] && !moved);
		}
	}
	p->pg_first = 0;
}

tzpl_SynthFuns u_pan_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_pan_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_pan_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_pan_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_pan_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_pan_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_pan_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_pan_v0";
	def.funs = u_pan_v0_funs;
	def.num_ins = 2;
	def.num_outs = 2;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"pos", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {-1.0, 1.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"left", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"right", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_pan_0

// ---- variant 1: u_pan(2)
namespace tzplv_u_pan_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_pan_v1_funs;

typedef struct u_pan_v1 {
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
	f32* bk5;
	f32* bk23;
	f32* bk7;
	f32* bk33;

	// parameter groups: cached source versions
	u32 pgv1[2];
	u8 pg_first;

	// constant outputs: the last constant value reported, and whether one was
	f32 oc_last0[2];
	u8 oc_on0[2];
	f32 oc_last1[2];
	u8 oc_on1[2];

} u_pan_v1;

u_pan_v1* u_pan_v1_alloc(int32_t maxBlock) {
	u_pan_v1* p = (u_pan_v1*)calloc(1, sizeof(u_pan_v1));
	p->funs = u_pan_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk5 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk23 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk7 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk33 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	return p;
}

tzpl_SErr u_pan_v1_free(u_pan_v1* p) {
	tzpl_SErr u_pan_v1_uninit(u_pan_v1* p);
	u_pan_v1_uninit(p);
	free(p->bin1);
	free(p->bk5);
	free(p->bk23);
	free(p->bk7);
	free(p->bk33);
	free(p);
	return tzpl_errNone;
}

static inline void u_pan_v1_gather(u_pan_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
}

static inline void u_pan_v1_scatter(u_pan_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_pan_v1_init(u_pan_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	memset(p->oc_on0, 0, sizeof(p->oc_on0));
	memset(p->oc_on1, 0, sizeof(p->oc_on1));
	return tzpl_errNone;
}

tzpl_SErr u_pan_v1_uninit(u_pan_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_pan_v1_reset(u_pan_v1* p) {
	u_pan_v1_uninit(p);
	u_pan_v1_init(p);
	return tzpl_errNone;
}

void u_pan_v1_process(u_pan_v1* p, i32 off, i32 n) {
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
	if (p->pg_first || pgd1) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv5 = p->bk5;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv33 = p->bk33;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv5 = r_bv5 + (bi) * pgS0 * 4;
		f32* bv23 = r_bv23 + (bi) * pgS0 * 4;
		f32* bv7 = r_bv7 + (bi) * pgS0 * 4;
		f32* bv33 = r_bv33 + (bi) * pgS0 * 4;

		// LOOP  1 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv5[i] = (0.5f + (0.5f * in1[i])); // 3 Rate
			bv23[i] = (1.0f + (bv5[i] * (-0.003064942f + (bv5[i] * (-1.1656365f + (0.1687015f * in1[i])))))); // 4 Rate
			bv7[i] = (1.0f - bv5[i]); // 6 Rate
			bv33[i] = (1.0f + (bv7[i] * (-0.003064942f + (bv7[i] * (-1.3343381f + (bv7[i] * 0.337403f)))))); // 7 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv5 = p->bk5;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv33 = p->bk33;
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv5 = r_bv5 + (bi) * pgS0 * 4;
		f32* bv23 = r_bv23 + (bi) * pgS0 * 4;
		f32* bv7 = r_bv7 + (bi) * pgS0 * 4;
		f32* bv33 = r_bv33 + (bi) * pgS0 * 4;

		// LOOP  1 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv5[i] = (0.5f + (0.5f * in1[i])); // 3 Rate
			bv23[i] = (1.0f + (bv5[i] * (-0.003064942f + (bv5[i] * (-1.1656365f + (0.1687015f * in1[i])))))); // 4 Rate
			bv7[i] = (1.0f - bv5[i]); // 6 Rate
			bv33[i] = (1.0f + (bv7[i] * (-0.003064942f + (bv7[i] * (-1.3343381f + (bv7[i] * 0.337403f)))))); // 7 Rate
		}

	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* const* __restrict r_out1 = (f32* const*)p->outs[1].chans;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv33 = p->bk33;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv23 = r_bv23 + (bi) * pgS0 * 4;
		f32* bv33 = r_bv33 + (bi) * pgS0 * 4;

		// LOOP  0 [1] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (r_in0[i][bi] * bv23[i]); // 5 Sink outlet
			r_out1[i][bi] = (r_in0[i][bi] * bv33[i]); // 8 Sink outlet
		}

	}
	}
	u_pan_v1_scatter(p, off, n);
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
	{
		bool k = true;
		for (int c = 0; c < 2; ++c) k = k && p->ins[0].isConst[c];
		for (int c = 0; c < 2; ++c) k = k && p->ins[1].isConst[c];
		tzpl_OutPort& o = p->outs[1];
		for (int c = 0; c < 2; ++c) {
			if (!k) { o.isConst[c] = 0; p->oc_on1[c] = 0; continue; }
			f32 v = ((const f32*)o.chans[c])[off];
			bool moved = !p->oc_on1[c] || !(v == p->oc_last1[c]);
			if (moved) { ++o.version[c]; p->oc_last1[c] = v; p->oc_on1[c] = 1; }
			o.isConst[c] = off == 0 ? 1 : (o.isConst[c] && !moved);
		}
	}
	p->pg_first = 0;
}

tzpl_SynthFuns u_pan_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_pan_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_pan_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_pan_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_pan_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_pan_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_pan_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_pan_v1";
	def.funs = u_pan_v1_funs;
	def.num_ins = 2;
	def.num_outs = 2;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"pos", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {-1.0, 1.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"left", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"right", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_pan_1

// ---- the general body: any other arguments
namespace tzplv_u_pan_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_pan_g_funs;

typedef struct u_pan_g {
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
	f32* bout1;

	// block buffers (maxBlock rows)
	f32* bk5;
	f32* bk23;
	f32* bk7;
	f32* bk33;

	// parameter groups: cached source versions
	u32* pgv1;
	u8 pg_first;

	// constant outputs: the last constant value reported, and whether one was
	f32* oc_last0;
	u8* oc_on0;
	f32* oc_last1;
	u8* oc_on1;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_pan_g;

static void u_pan_g_release(u_pan_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bout0);
	free(p->bout1);
	free(p->bk5);
	free(p->bk23);
	free(p->bk7);
	free(p->bk33);
	free(p->pgv1);
	free(p->oc_last0);
	free(p->oc_on0);
	free(p->oc_last1);
	free(p->oc_on1);
	free(p);
}

u_pan_g* u_pan_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_pan_g* p = (u_pan_g*)calloc(1, sizeof(u_pan_g));
	if (!p) return nullptr;
	p->funs = u_pan_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk5 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk23 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk7 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk33 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->oc_last0 = (decltype(p->oc_last0))voice_calloc((size_t)(p->nd0), sizeof(*p->oc_last0))) != nullptr;
	ok &= (p->oc_on0 = (decltype(p->oc_on0))voice_calloc((size_t)(p->nd0), sizeof(*p->oc_on0))) != nullptr;
	ok &= (p->oc_last1 = (decltype(p->oc_last1))voice_calloc((size_t)(p->nd0), sizeof(*p->oc_last1))) != nullptr;
	ok &= (p->oc_on1 = (decltype(p->oc_on1))voice_calloc((size_t)(p->nd0), sizeof(*p->oc_on1))) != nullptr;
	if (!ok) { u_pan_g_release(p); return nullptr; }
	return p;
}

u_pan_g* u_pan_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_pan_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_pan_g_free(u_pan_g* p) {
	tzpl_SErr u_pan_g_uninit(u_pan_g* p);
	u_pan_g_uninit(p);
	u_pan_g_release(p);
	return tzpl_errNone;
}

static inline void u_pan_g_gather(u_pan_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
}

static inline void u_pan_g_scatter(u_pan_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
	tzpl::dsp::blockToPort(p->bout1, p->nd0, p->nd0p, (f32* const*)p->outs[1].chans, from, count);
}

tzpl_SErr u_pan_g_init(u_pan_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	memset(p->oc_on0, 0, (size_t)(p->nd0));
	memset(p->oc_on1, 0, (size_t)(p->nd0));
	return tzpl_errNone;
}

tzpl_SErr u_pan_g_uninit(u_pan_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_pan_g_reset(u_pan_g* p) {
	u_pan_g_uninit(p);
	u_pan_g_init(p);
	return tzpl_errNone;
}

void u_pan_g_process(u_pan_g* p, i32 off, i32 n) {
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
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv5 = p->bk5;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv33 = p->bk33;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv5 = r_bv5 + (bi) * pgS0 * p->nd0p;
		f32* bv23 = r_bv23 + (bi) * pgS0 * p->nd0p;
		f32* bv7 = r_bv7 + (bi) * pgS0 * p->nd0p;
		f32* bv33 = r_bv33 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv5[i]) = ((f32x4)(0.5f) + ((f32x4)(0.5f) * *(f32x4*)(&in1[i]))); // 3 Rate
			*(f32x4*)(&bv23[i]) = ((f32x4)(1.0f) + (*(f32x4*)(&bv5[i]) * ((f32x4)(-0.003064942f) + (*(f32x4*)(&bv5[i]) * ((f32x4)(-1.1656365f) + ((f32x4)(0.1687015f) * *(f32x4*)(&in1[i]))))))); // 4 Rate
			*(f32x4*)(&bv7[i]) = ((f32x4)(1.0f) - *(f32x4*)(&bv5[i])); // 6 Rate
			*(f32x4*)(&bv33[i]) = ((f32x4)(1.0f) + (*(f32x4*)(&bv7[i]) * ((f32x4)(-0.003064942f) + (*(f32x4*)(&bv7[i]) * ((f32x4)(-1.3343381f) + (*(f32x4*)(&bv7[i]) * (f32x4)(0.337403f))))))); // 7 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv5 = p->bk5;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv33 = p->bk33;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv5 = r_bv5 + (bi) * pgS0 * p->nd0p;
		f32* bv23 = r_bv23 + (bi) * pgS0 * p->nd0p;
		f32* bv7 = r_bv7 + (bi) * pgS0 * p->nd0p;
		f32* bv33 = r_bv33 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv5[i]) = ((f32x4)(0.5f) + ((f32x4)(0.5f) * *(f32x4*)(&in1[i]))); // 3 Rate
			*(f32x4*)(&bv23[i]) = ((f32x4)(1.0f) + (*(f32x4*)(&bv5[i]) * ((f32x4)(-0.003064942f) + (*(f32x4*)(&bv5[i]) * ((f32x4)(-1.1656365f) + ((f32x4)(0.1687015f) * *(f32x4*)(&in1[i]))))))); // 4 Rate
			*(f32x4*)(&bv7[i]) = ((f32x4)(1.0f) - *(f32x4*)(&bv5[i])); // 6 Rate
			*(f32x4*)(&bv33[i]) = ((f32x4)(1.0f) + (*(f32x4*)(&bv7[i]) * ((f32x4)(-0.003064942f) + (*(f32x4*)(&bv7[i]) * ((f32x4)(-1.3343381f) + (*(f32x4*)(&bv7[i]) * (f32x4)(0.337403f))))))); // 7 Rate
		}

	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_out1 = p->bout1;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv33 = p->bk33;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f32* out1 = r_out1 + (bi) * p->nd0p;
		f32* bv23 = r_bv23 + (bi) * pgS0 * p->nd0p;
		f32* bv33 = r_bv33 + (bi) * pgS0 * p->nd0p;

		// LOOP  0 [1] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)&out0[i] = (*(f32x4*)(&in0[i]) * *(f32x4*)(&bv23[i])); // 5 Sink outlet
			*(f32x4*)&out1[i] = (*(f32x4*)(&in0[i]) * *(f32x4*)(&bv33[i])); // 8 Sink outlet
		}

	}
	}
	u_pan_g_scatter(p, off, n);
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
	{
		bool k = true;
		for (int c = 0; c < p->nd0; ++c) k = k && p->ins[0].isConst[c];
		for (int c = 0; c < p->nd0; ++c) k = k && p->ins[1].isConst[c];
		tzpl_OutPort& o = p->outs[1];
		for (int c = 0; c < p->nd0; ++c) {
			if (!k) { o.isConst[c] = 0; p->oc_on1[c] = 0; continue; }
			f32 v = ((const f32*)o.chans[c])[off];
			bool moved = !p->oc_on1[c] || !(v == p->oc_last1[c]);
			if (moved) { ++o.version[c]; p->oc_last1[c] = v; p->oc_on1[c] = 1; }
			o.isConst[c] = off == 0 ? 1 : (o.isConst[c] && !moved);
		}
	}
	p->pg_first = 0;
}

tzpl_SynthFuns u_pan_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_pan_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_pan_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_pan_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_pan_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_pan_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_pan_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_pan_g";
	def.funs = u_pan_g_funs;
	def.num_ins = 2;
	def.num_outs = 2;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"pos", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {-1.0, 1.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"left", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"right", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_pan_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	if (a[0] > 65536) return tzpl_errResourceLimit;
	outs[1].dims[0] = (uint32_t)(1);
	outs[1].dims[1] = (uint32_t)(1);
	outs[1].dims[2] = (uint32_t)(1);
	outs[1].dims[3] = (uint32_t)(a[0]);
	outs[1].rank = 1;
	return tzpl_errNone;
}

tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = { {"chans", 1} };
	tzpl_ArgDefList list = {1, args, u_pan_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_pan_g_allocArgs};
	return list;
}



} // namespace tzplv_u_pan_g

namespace {
struct u_pan_Variants {
	tzpl_SynthDef defs[2];
	u_pan_Variants() {
		defs[0] = tzplv_u_pan_0::load();
		defs[1] = tzplv_u_pan_1::load();
	}
};
u_pan_Variants const& u_pan_variants() { static u_pan_Variants v; return v; }
const int64_t u_pan_variantArgs[2][1] = {
	{1},
	{2},
};
int u_pan_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_pan_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_pan_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_pan_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_pan_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_pan_findVariant(a);
	if (k < 0) return tzplv_u_pan_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_pan_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_pan_variants().defs[0];
	def.name = "u_pan";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_pan_shapes, u_pan_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_pan = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
