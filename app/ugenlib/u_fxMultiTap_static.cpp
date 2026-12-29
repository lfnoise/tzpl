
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

extern tzpl_SynthFuns u_fxMultiTap_funs;

typedef struct u_fxMultiTap {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	// constants
	f32 c22[4];
	f32 c28[4];

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin0;

	// instance variables
	f32 v10;
	f32 v46;
	f32 v38[4];
	f32 v41[4];

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	f32* bk13;
	f32* bk42;
	f32* bt14;
	f32* bt50;

	// delays
	f32 d0;
	f32 *d1;

	u64 d0_mask;
	u64 d1_wrpos;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv2[1];
	u8 pg_first;

} u_fxMultiTap;

u_fxMultiTap* u_fxMultiTap_alloc(int32_t maxBlock) {
	u_fxMultiTap* p = (u_fxMultiTap*)calloc(1, sizeof(u_fxMultiTap));
	p->funs = u_fxMultiTap_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin0 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk13 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk42 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt14 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt50 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_fxMultiTap_free(u_fxMultiTap* p) {
	tzpl_SErr u_fxMultiTap_uninit(u_fxMultiTap* p);
	u_fxMultiTap_uninit(p);
	free(p->bin0);
	free(p->bk13);
	free(p->bk42);
	free(p->bt14);
	free(p->bt50);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxMultiTap_gather(u_fxMultiTap* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin0[i * 4 + c] = src[i];
	}
}

static inline void u_fxMultiTap_scatter(u_fxMultiTap* p, i32 from, i32 count) {
}

tzpl_SErr u_fxMultiTap_init(u_fxMultiTap* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 k22[4] = {0.25f, 0.5f, 0.75f, 1.0f};
	memcpy(p->c22, k22, 4 * sizeof(f32));
	static f32 k28[4] = {0.9f, 0.7f, 0.55f, 0.4f};
	memcpy(p->c28, k28, 4 * sizeof(f32));

	// LOOP  1 [] Init 1
	f32 v2 = (f32)(p->fs); // 2 Broadcast
	p->v10 = std::pow(0.01f, (5.0f / v2)); // 3 Rate
	p->v46 = (2.0f * v2); // 10 Rate


	// LOOP  3 [1] Init 4
	// SIMD 4x
	*(f32x4*)(&p->v38[0]) = ((f32x4)(v2) * (*(f32x4*)(&p->c22[0]) * (f32x4)(p->v10))); // 7 Rate
	*(f32x4*)(&p->v41[0]) = (*(f32x4*)(&p->c22[0]) * (f32x4)(v2)); // 8 Rate

	p->d1_wrpos = 0;
	u64 d1_size = nextPowerOfTwo(4+u64(ceil(((2.0f * (f32)(p->fs)) + 4.0f)))+u64(p->maxBlock));
	p->d1_mask = d1_size - 1;
	p->d1 = (f32*)calloc(d1_size, sizeof(f32));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxMultiTap_uninit(u_fxMultiTap* p) {
	free(p->d1); p->d1 = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_fxMultiTap_reset(u_fxMultiTap* p) {
	u_fxMultiTap_uninit(p);
	u_fxMultiTap_init(p);
	return tzpl_errNone;
}

void u_fxMultiTap_process(u_fxMultiTap* p, i32 off, i32 n) {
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
	u8 pgd2 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd2});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin0[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv13 = p->bk13;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv13 = r_bv13[(bi) * pgS0];

		// LOOP  0 [] Block 1
		bv13 = -in1[0]; // 4 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv13 = p->bk13;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv13 = r_bv13[(bi) * pgS0];

		// LOOP  0 [] Block 1
		bv13 = -in1[0]; // 4 Rate

	}
	if (pg0 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv42 = p->bk42;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32* bv42 = r_bv42 + (bi) * pgS0 * 4;

		// LOOP  4 [0 3] Block 4
		// SIMD 4x
		*(f32x4*)(&bv42[0]) = (*(f32x4*)(&p->v41[0]) * (f32x4)(in1[0])); // 9 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv42 = p->bk42;
		f32* in1 = r_in1 + (bi) * 1;
		f32* bv42 = r_bv42 + (bi) * pgS0 * 4;

		// LOOP  4 [0 3] Block 4
		// SIMD 4x
		*(f32x4*)(&bv42[0]) = (*(f32x4*)(&p->v41[0]) * (f32x4)(in1[0])); // 9 Rate

	}
	{ // recurrence 0: block form (affine)
	f32* __restrict r_x = p->rc0_x;
	f32* __restrict r_a = p->rc0_a;
	f32* __restrict r_b = p->rc0_b;
	f32* __restrict r_w = p->rc0_w + 1;
	{
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv13 = p->bk13;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv13 = r_bv13[(bi) * pgS0];
		r_a[bi] = (p->v10);
		r_b[bi] = ((in1[0]) + ((bv13) * (p->v10)));
	}
	}
	f32 s = p->d0;
	r_w[off - 1] = s;
	tzpl::dsp::scanAffineBlock(r_a + off, 1, r_b + off, 1, r_w + off, n, s);
	{
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_v14 = p->bt14;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv13 = r_bv13[(bi) * pgS0];
		f32& v14 = r_v14[bi];
		f32 rv = r_w[bi - 1];

		// LOOP  2 [0 1] Audio 1
		v14 = (bv13 + rv); // 5 Broadcast

	}
	}
	p->d0 = s;
	}
	{
	auto const l_v46 = p->v46;
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_v14 = p->bt14;
	f32* __restrict r_v50 = p->bt50;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 4;
		f32* bv42 = r_bv42 + (bi) * pgS0 * 4;
		f32& v14 = r_v14[bi];
		f32& v50 = r_v50[bi];

		// LOOP  5 [1 2 3 4] Audio 1
		v50 = tzpl_delay_linear_z(p->d1, p->d1_wrpos, p->d1_mask, std::min(std::max(((p->v38[0] * v14) + bv42[0]), 2.0f), l_v46)); // 11 Broadcast


		// LOOP  6 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
		}


		// LOOP  7 [5 6] Audio 1
		f32 v19 = reduce_rows<2, 1>(0, in0, [](f32 z, f32 x){ return (z + x); }); // 14 SeparateLoop
		p->d1[p->d1_wrpos & p->d1_mask] = (v19 * 0.7f); // 15

		++p->d1_wrpos;
	}
	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v50 = p->bt50;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 4;
		f32* in2 = r_in2 + (bi) * 1;
		f32& v50 = r_v50[bi];

		// LOOP  9 [5] Audio 4
	f32 v51[4];

		// SIMD 4x
		*(f32x4*)(&v51[0]) = ((f32x4)(v50) * *(f32x4*)(&p->c28[0])); // 17 Temp


		// LOOP 10 [9] Audio 1
		f32 v53 = [&]{ f32 z = v51[0]; for (usize _k = 1; _k < 2; ++_k) { z = (z + v51[(2 * _k)]); } return z; }(); // 18 Temp
		f32 v57 = [&]{ f32 z = v51[mod(isize(1), 4)]; for (usize _k = 1; _k < 2; ++_k) { z = (z + v51[mod(((2 * _k) + isize(1)), 4)]); } return z; }(); // 19 Temp


		// LOOP 11 [10] Audio 2
	f32 v58[2];

		v58[0] = v53;
		v58[1] = v57;

		// LOOP 12 [6 8 11] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (in0[i] + (in2[0] * (v58[i] - in0[i]))); // 21 Sink outlet
		}

	}
	}
	u_fxMultiTap_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxMultiTap_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxMultiTap_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxMultiTap_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxMultiTap_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxMultiTap_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxMultiTap_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxMultiTap_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxMultiTap";
	def.funs = u_fxMultiTap_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"time", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.05, 2.0, 0.8, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"mix", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.35, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxMultiTap = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
