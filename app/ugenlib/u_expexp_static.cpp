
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

// ---- variant 0: u_expexp(1)
namespace tzplv_u_expexp_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_expexp_v0_funs;

typedef struct u_expexp_v0 {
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
	f32* bk16;
	f32* bk7;
	f32* bk14;

	// parameter groups: cached source versions
	u32 pgv3[1];
	u32 pgv4[1];
	u32 pgv2[1];
	u32 pgv1[1];
	u8 pg_first;

	// constant outputs: the last constant value reported, and whether one was
	f32 oc_last0[1];
	u8 oc_on0[1];

} u_expexp_v0;

u_expexp_v0* u_expexp_v0_alloc(int32_t maxBlock) {
	u_expexp_v0* p = (u_expexp_v0*)calloc(1, sizeof(u_expexp_v0));
	p->funs = u_expexp_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk16 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk7 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk14 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	return p;
}

tzpl_SErr u_expexp_v0_free(u_expexp_v0* p) {
	tzpl_SErr u_expexp_v0_uninit(u_expexp_v0* p);
	u_expexp_v0_uninit(p);
	free(p->bk16);
	free(p->bk7);
	free(p->bk14);
	free(p);
	return tzpl_errNone;
}

static inline void u_expexp_v0_gather(u_expexp_v0* p, i32 from, i32 count) {
}

static inline void u_expexp_v0_scatter(u_expexp_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_expexp_v0_init(u_expexp_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;
	static f32 z4[1] = {}; f32* in4 = z4; (void)in4;
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv4, 0xff, sizeof(p->pgv4));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	memset(p->oc_on0, 0, sizeof(p->oc_on0));
	return tzpl_errNone;
}

tzpl_SErr u_expexp_v0_uninit(u_expexp_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_expexp_v0_reset(u_expexp_v0* p) {
	u_expexp_v0_uninit(p);
	u_expexp_v0_init(p);
	return tzpl_errNone;
}

void u_expexp_v0_process(u_expexp_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd3});
	u8 pg1 = std::max<u8>({p->pg_first, pgd4});
	u8 pg2 = std::max<u8>({p->pg_first, pgd4, pgd3});
	u8 pg3 = std::max<u8>({p->pg_first, pgd2});
	u8 pg4 = std::max<u8>({p->pg_first, pgd1});
	u8 pg5 = std::max<u8>({p->pg_first, pgd2, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	i32 pgS5 = pg5 == 2;
	if (pg2 == 2) {
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_in4 = (f32*)p->ins[4].chans[0];
	f32* __restrict r_bv16 = p->bk16;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 1;
		f32* in4 = r_in4 + (bi) * 1;
		f32& bv16 = r_bv16[(bi) * pgS2];

		// LOOP  2 [0 1] Block 1
		bv16 = (in4[0] / in3[0]); // 3 Rate

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_in4 = (f32*)p->ins[4].chans[0];
	f32* __restrict r_bv16 = p->bk16;
		f32* in3 = r_in3 + (bi) * 1;
		f32* in4 = r_in4 + (bi) * 1;
		f32& bv16 = r_bv16[(bi) * pgS2];

		// LOOP  2 [0 1] Block 1
		bv16 = (in4[0] / in3[0]); // 3 Rate

	}
	if (pg4 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv7 = p->bk7;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv7 = r_bv7[(bi) * pgS4];

		// LOOP  4 [] Block 1
		bv7 = (1.0f / in1[0]); // 7 Rate

		}
	} else if (pg4 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv7 = p->bk7;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv7 = r_bv7[(bi) * pgS4];

		// LOOP  4 [] Block 1
		bv7 = (1.0f / in1[0]); // 7 Rate

	}
	if (pg5 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv14 = p->bk14;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv14 = r_bv14[(bi) * pgS5];

		// LOOP  5 [3 4] Block 1
		bv14 = (1.0f / std::log((in2[0] / in1[0]))); // 6 Rate

		}
	} else if (pg5 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv14 = p->bk14;
		f32* in1 = r_in1 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv14 = r_bv14[(bi) * pgS5];

		// LOOP  5 [3 4] Block 1
		bv14 = (1.0f / std::log((in2[0] / in1[0]))); // 6 Rate

	}
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_bv16 = p->bk16;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv14 = p->bk14;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in3 = r_in3 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32& bv16 = r_bv16[(bi) * pgS2];
		f32& bv7 = r_bv7[(bi) * pgS4];
		f32& bv14 = r_bv14[(bi) * pgS5];

		// LOOP  6 [0 2 4 5] Audio 1
		*(f32x4u*)out0 = (*(f32x4u*)(in3) * pow((pgS2 ? *(f32x4u*)(&bv16) : (f32x4)(bv16)), ((pgS5 ? *(f32x4u*)(&bv14) : (f32x4)(bv14)) * log(((pgS4 ? *(f32x4u*)(&bv7) : (f32x4)(bv7)) * *(f32x4u*)(in0)))))); // 9 Sink outlet

	}
	for (; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in3 = r_in3 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32& bv16 = r_bv16[(bi) * pgS2];
		f32& bv7 = r_bv7[(bi) * pgS4];
		f32& bv14 = r_bv14[(bi) * pgS5];

		// LOOP  6 [0 2 4 5] Audio 1
		out0[0] = (in3[0] * std::pow(bv16, (bv14 * std::log((bv7 * in0[0]))))); // 9 Sink outlet

	}
	}
	u_expexp_v0_scatter(p, off, n);
	// constant outputs: constant since the start of the block
	{
		bool k = true;
		for (int c = 0; c < 1; ++c) k = k && p->ins[3].isConst[c];
		for (int c = 0; c < 1; ++c) k = k && p->ins[4].isConst[c];
		for (int c = 0; c < 1; ++c) k = k && p->ins[2].isConst[c];
		for (int c = 0; c < 1; ++c) k = k && p->ins[1].isConst[c];
		for (int c = 0; c < 1; ++c) k = k && p->ins[0].isConst[c];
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

tzpl_SynthFuns u_expexp_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_expexp_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_expexp_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_expexp_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_expexp_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_expexp_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_expexp_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_expexp_v0";
	def.funs = u_expexp_v0_funs;
	def.num_ins = 5;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"a", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 20.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"b", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 20000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"c", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 20.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"d", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 20000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_expexp_0

// ---- variant 1: u_expexp(2)
namespace tzplv_u_expexp_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_expexp_v1_funs;

typedef struct u_expexp_v1 {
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
	f32* bin2;
	f32* bin3;
	f32* bin4;

	// block buffers (maxBlock rows)
	f32* bk16;
	f32* bk7;
	f32* bk14;

	// parameter groups: cached source versions
	u32 pgv3[2];
	u32 pgv4[2];
	u32 pgv2[2];
	u32 pgv1[2];
	u8 pg_first;

	// constant outputs: the last constant value reported, and whether one was
	f32 oc_last0[2];
	u8 oc_on0[2];

} u_expexp_v1;

u_expexp_v1* u_expexp_v1_alloc(int32_t maxBlock) {
	u_expexp_v1* p = (u_expexp_v1*)calloc(1, sizeof(u_expexp_v1));
	p->funs = u_expexp_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin3 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin4 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk16 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk7 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk14 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	return p;
}

tzpl_SErr u_expexp_v1_free(u_expexp_v1* p) {
	tzpl_SErr u_expexp_v1_uninit(u_expexp_v1* p);
	u_expexp_v1_uninit(p);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bin4);
	free(p->bk16);
	free(p->bk7);
	free(p->bk14);
	free(p);
	return tzpl_errNone;
}

static inline void u_expexp_v1_gather(u_expexp_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin2[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[3].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin3[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[4].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin4[i * 4 + c] = src[i];
	}
}

static inline void u_expexp_v1_scatter(u_expexp_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_expexp_v1_init(u_expexp_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;
	f32* in4 = p->bin4; (void)in4;
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv4, 0xff, sizeof(p->pgv4));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	memset(p->oc_on0, 0, sizeof(p->oc_on0));
	return tzpl_errNone;
}

tzpl_SErr u_expexp_v1_uninit(u_expexp_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_expexp_v1_reset(u_expexp_v1* p) {
	u_expexp_v1_uninit(p);
	u_expexp_v1_init(p);
	return tzpl_errNone;
}

void u_expexp_v1_process(u_expexp_v1* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd3 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pgd4 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[4].isConst[c];
		u32 v = p->ins[4].version[c];
		u8 d = !k ? 2 : (v != p->pgv4[c] ? 1 : 0);
		if (d > pgd4) pgd4 = d;
		p->pgv4[c] = k ? v : 0xffffffffu;
	}
	u8 pgd2 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pgd1 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd3});
	u8 pg1 = std::max<u8>({p->pg_first, pgd4});
	u8 pg2 = std::max<u8>({p->pg_first, pgd4, pgd3});
	u8 pg3 = std::max<u8>({p->pg_first, pgd2});
	u8 pg4 = std::max<u8>({p->pg_first, pgd1});
	u8 pg5 = std::max<u8>({p->pg_first, pgd2, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	i32 pgS5 = pg5 == 2;
	if (p->pg_first || pgd1) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 4 + c] = src[i];
	}
	if (p->pg_first || pgd2) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin2[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[3].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin3[i * 4 + c] = src[i];
	}
	if (p->pg_first || pgd4) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[4].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin4[i * 4 + c] = src[i];
	}
	if (pg2 == 2) {
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_in4 = p->bin4;
	f32* __restrict r_bv16 = p->bk16;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 4;
		f32* in4 = r_in4 + (bi) * 4;
		f32* bv16 = r_bv16 + (bi) * pgS2 * 4;

		// LOOP  2 [0 1] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv16[i] = (in4[i] / in3[i]); // 3 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_in4 = p->bin4;
	f32* __restrict r_bv16 = p->bk16;
		f32* in3 = r_in3 + (bi) * 4;
		f32* in4 = r_in4 + (bi) * 4;
		f32* bv16 = r_bv16 + (bi) * pgS2 * 4;

		// LOOP  2 [0 1] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv16[i] = (in4[i] / in3[i]); // 3 Rate
		}

	}
	if (pg4 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv7 = p->bk7;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv7 = r_bv7 + (bi) * pgS4 * 4;

		// LOOP  4 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv7[i] = (1.0f / in1[i]); // 7 Rate
		}

		}
	} else if (pg4 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv7 = p->bk7;
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv7 = r_bv7 + (bi) * pgS4 * 4;

		// LOOP  4 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv7[i] = (1.0f / in1[i]); // 7 Rate
		}

	}
	if (pg5 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv14 = p->bk14;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv14 = r_bv14 + (bi) * pgS5 * 4;

		// LOOP  5 [3 4] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv14[i] = (1.0f / std::log((in2[i] / in1[i]))); // 6 Rate
		}

		}
	} else if (pg5 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv14 = p->bk14;
		f32* in1 = r_in1 + (bi) * 4;
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv14 = r_bv14 + (bi) * pgS5 * 4;

		// LOOP  5 [3 4] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv14[i] = (1.0f / std::log((in2[i] / in1[i]))); // 6 Rate
		}

	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_in3 = p->bin3;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_bv16 = p->bk16;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv14 = p->bk14;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f32* in3 = r_in3 + (bi) * 4;
		f32* bv16 = r_bv16 + (bi) * pgS2 * 4;
		f32* bv7 = r_bv7 + (bi) * pgS4 * 4;
		f32* bv14 = r_bv14 + (bi) * pgS5 * 4;

		// LOOP  6 [0 2 4 5] Audio 2
		for (usize i = 0; i < 2; ++i) {
			*(f32x4u*)(r_out0[i] + bi) = (f32x4{in3[i], in3[(i) + 4], in3[(i) + 8], in3[(i) + 12]} * pow((pgS2 ? f32x4{bv16[i], bv16[(i) + 4], bv16[(i) + 8], bv16[(i) + 12]} : (f32x4)(bv16[i])), ((pgS5 ? f32x4{bv14[i], bv14[(i) + 4], bv14[(i) + 8], bv14[(i) + 12]} : (f32x4)(bv14[i])) * log(((pgS4 ? f32x4{bv7[i], bv7[(i) + 4], bv7[(i) + 8], bv7[(i) + 12]} : (f32x4)(bv7[i])) * *(f32x4u*)(r_in0[i] + bi)))))); // 9 Sink outlet
		}

	}
	for (; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 4;
		f32* bv16 = r_bv16 + (bi) * pgS2 * 4;
		f32* bv7 = r_bv7 + (bi) * pgS4 * 4;
		f32* bv14 = r_bv14 + (bi) * pgS5 * 4;

		// LOOP  6 [0 2 4 5] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (in3[i] * std::pow(bv16[i], (bv14[i] * std::log((bv7[i] * r_in0[i][bi]))))); // 9 Sink outlet
		}

	}
	}
	u_expexp_v1_scatter(p, off, n);
	// constant outputs: constant since the start of the block
	{
		bool k = true;
		for (int c = 0; c < 2; ++c) k = k && p->ins[3].isConst[c];
		for (int c = 0; c < 2; ++c) k = k && p->ins[4].isConst[c];
		for (int c = 0; c < 2; ++c) k = k && p->ins[2].isConst[c];
		for (int c = 0; c < 2; ++c) k = k && p->ins[1].isConst[c];
		for (int c = 0; c < 2; ++c) k = k && p->ins[0].isConst[c];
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

tzpl_SynthFuns u_expexp_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_expexp_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_expexp_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_expexp_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_expexp_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_expexp_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_expexp_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_expexp_v1";
	def.funs = u_expexp_v1_funs;
	def.num_ins = 5;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"a", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 20.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"b", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 20000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"c", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 20.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"d", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 20000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_expexp_1

// ---- the general body: any other arguments
namespace tzplv_u_expexp_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_expexp_g_funs;

typedef struct u_expexp_g {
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
	f32* bin3;
	f32* bin4;
	f32* bout0;

	// block buffers (maxBlock rows)
	f32* bk16;
	f32* bk7;
	f32* bk14;

	// parameter groups: cached source versions
	u32* pgv3;
	u32* pgv4;
	u32* pgv2;
	u32* pgv1;
	u8 pg_first;

	// constant outputs: the last constant value reported, and whether one was
	f32* oc_last0;
	u8* oc_on0;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_expexp_g;

static void u_expexp_g_release(u_expexp_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bin4);
	free(p->bout0);
	free(p->bk16);
	free(p->bk7);
	free(p->bk14);
	free(p->pgv3);
	free(p->pgv4);
	free(p->pgv2);
	free(p->pgv1);
	free(p->oc_last0);
	free(p->oc_on0);
	free(p);
}

u_expexp_g* u_expexp_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_expexp_g* p = (u_expexp_g*)calloc(1, sizeof(u_expexp_g));
	if (!p) return nullptr;
	p->funs = u_expexp_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin3 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin4 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk16 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk7 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk14 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->pgv3 = (decltype(p->pgv3))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv3))) != nullptr;
	ok &= (p->pgv4 = (decltype(p->pgv4))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv4))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv2))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->oc_last0 = (decltype(p->oc_last0))voice_calloc((size_t)(p->nd0), sizeof(*p->oc_last0))) != nullptr;
	ok &= (p->oc_on0 = (decltype(p->oc_on0))voice_calloc((size_t)(p->nd0), sizeof(*p->oc_on0))) != nullptr;
	if (!ok) { u_expexp_g_release(p); return nullptr; }
	return p;
}

u_expexp_g* u_expexp_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_expexp_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_expexp_g_free(u_expexp_g* p) {
	tzpl_SErr u_expexp_g_uninit(u_expexp_g* p);
	u_expexp_g_uninit(p);
	u_expexp_g_release(p);
	return tzpl_errNone;
}

static inline void u_expexp_g_gather(u_expexp_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, from, count, p->bin3);
	tzpl::dsp::portToBlock((f32* const*)p->ins[4].chans, p->nd0, p->nd0p, from, count, p->bin4);
}

static inline void u_expexp_g_scatter(u_expexp_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_expexp_g_init(u_expexp_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;
	f32* in4 = p->bin4; (void)in4;
	memset(p->pgv3, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv4, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	memset(p->oc_on0, 0, (size_t)(p->nd0));
	return tzpl_errNone;
}

tzpl_SErr u_expexp_g_uninit(u_expexp_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_expexp_g_reset(u_expexp_g* p) {
	u_expexp_g_uninit(p);
	u_expexp_g_init(p);
	return tzpl_errNone;
}

void u_expexp_g_process(u_expexp_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd3 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pgd4 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[4].isConst[c];
		u32 v = p->ins[4].version[c];
		u8 d = !k ? 2 : (v != p->pgv4[c] ? 1 : 0);
		if (d > pgd4) pgd4 = d;
		p->pgv4[c] = k ? v : 0xffffffffu;
	}
	u8 pgd2 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pgd1 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd3});
	u8 pg1 = std::max<u8>({p->pg_first, pgd4});
	u8 pg2 = std::max<u8>({p->pg_first, pgd4, pgd3});
	u8 pg3 = std::max<u8>({p->pg_first, pgd2});
	u8 pg4 = std::max<u8>({p->pg_first, pgd1});
	u8 pg5 = std::max<u8>({p->pg_first, pgd2, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	i32 pgS5 = pg5 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	if (p->pg_first || pgd2) tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, off, n, p->bin3);
	if (p->pg_first || pgd4) tzpl::dsp::portToBlock((f32* const*)p->ins[4].chans, p->nd0, p->nd0p, off, n, p->bin4);
	if (pg2 == 2) {
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_in4 = p->bin4;
	f32* __restrict r_bv16 = p->bk16;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* in4 = r_in4 + (bi) * p->nd0p;
		f32* bv16 = r_bv16 + (bi) * pgS2 * p->nd0p;

		// LOOP  2 [0 1] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv16[i]) = (*(f32x4*)(&in4[i]) / *(f32x4*)(&in3[i])); // 3 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_in4 = p->bin4;
	f32* __restrict r_bv16 = p->bk16;
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* in4 = r_in4 + (bi) * p->nd0p;
		f32* bv16 = r_bv16 + (bi) * pgS2 * p->nd0p;

		// LOOP  2 [0 1] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv16[i]) = (*(f32x4*)(&in4[i]) / *(f32x4*)(&in3[i])); // 3 Rate
		}

	}
	if (pg4 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv7 = p->bk7;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv7 = r_bv7 + (bi) * pgS4 * p->nd0p;

		// LOOP  4 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv7[i]) = ((f32x4)(1.0f) / *(f32x4*)(&in1[i])); // 7 Rate
		}

		}
	} else if (pg4 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv7 = p->bk7;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv7 = r_bv7 + (bi) * pgS4 * p->nd0p;

		// LOOP  4 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv7[i]) = ((f32x4)(1.0f) / *(f32x4*)(&in1[i])); // 7 Rate
		}

	}
	if (pg5 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv14 = p->bk14;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv14 = r_bv14 + (bi) * pgS5 * p->nd0p;

		// LOOP  5 [3 4] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv14[i]) = ((f32x4)(1.0f) / log((*(f32x4*)(&in2[i]) / *(f32x4*)(&in1[i])))); // 6 Rate
		}

		}
	} else if (pg5 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv14 = p->bk14;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv14 = r_bv14 + (bi) * pgS5 * p->nd0p;

		// LOOP  5 [3 4] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv14[i]) = ((f32x4)(1.0f) / log((*(f32x4*)(&in2[i]) / *(f32x4*)(&in1[i])))); // 6 Rate
		}

	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_bv16 = p->bk16;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv14 = p->bk14;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f32* bv16 = r_bv16 + (bi) * pgS2 * p->nd0p;
		f32* bv7 = r_bv7 + (bi) * pgS4 * p->nd0p;
		f32* bv14 = r_bv14 + (bi) * pgS5 * p->nd0p;

		// LOOP  6 [0 2 4 5] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)&out0[i] = (*(f32x4*)(&in3[i]) * pow(*(f32x4*)(&bv16[i]), (*(f32x4*)(&bv14[i]) * log((*(f32x4*)(&bv7[i]) * *(f32x4*)(&in0[i])))))); // 9 Sink outlet
		}

	}
	}
	u_expexp_g_scatter(p, off, n);
	// constant outputs: constant since the start of the block
	{
		bool k = true;
		for (int c = 0; c < p->nd0; ++c) k = k && p->ins[3].isConst[c];
		for (int c = 0; c < p->nd0; ++c) k = k && p->ins[4].isConst[c];
		for (int c = 0; c < p->nd0; ++c) k = k && p->ins[2].isConst[c];
		for (int c = 0; c < p->nd0; ++c) k = k && p->ins[1].isConst[c];
		for (int c = 0; c < p->nd0; ++c) k = k && p->ins[0].isConst[c];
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

tzpl_SynthFuns u_expexp_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_expexp_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_expexp_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_expexp_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_expexp_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_expexp_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_expexp_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_expexp_g";
	def.funs = u_expexp_g_funs;
	def.num_ins = 5;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"a", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 20.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"b", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 20000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"c", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 20.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"d", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 20000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_expexp_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	ins[3].dims[0] = (uint32_t)(1);
	ins[3].dims[1] = (uint32_t)(1);
	ins[3].dims[2] = (uint32_t)(1);
	ins[3].dims[3] = (uint32_t)(a[0]);
	ins[3].rank = 1;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	ins[4].dims[0] = (uint32_t)(1);
	ins[4].dims[1] = (uint32_t)(1);
	ins[4].dims[2] = (uint32_t)(1);
	ins[4].dims[3] = (uint32_t)(a[0]);
	ins[4].rank = 1;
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
	tzpl_ArgDefList list = {1, args, u_expexp_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_expexp_g_allocArgs};
	return list;
}



} // namespace tzplv_u_expexp_g

namespace {
struct u_expexp_Variants {
	tzpl_SynthDef defs[2];
	u_expexp_Variants() {
		defs[0] = tzplv_u_expexp_0::load();
		defs[1] = tzplv_u_expexp_1::load();
	}
};
u_expexp_Variants const& u_expexp_variants() { static u_expexp_Variants v; return v; }
const int64_t u_expexp_variantArgs[2][1] = {
	{1},
	{2},
};
int u_expexp_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_expexp_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_expexp_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_expexp_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_expexp_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_expexp_findVariant(a);
	if (k < 0) return tzplv_u_expexp_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_expexp_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_expexp_variants().defs[0];
	def.name = "u_expexp";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_expexp_shapes, u_expexp_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_expexp = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
