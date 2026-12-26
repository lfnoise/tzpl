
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

extern tzpl_SynthFuns u_fxFormant_funs;

typedef struct u_fxFormant {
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
	f32 c32[4];
	f32 c33[4];
	f32 c34[4];
	f32 c35[4];
	f32 c36[4];
	f32 c52[4];
	f32 c53[4];
	f32 c54[4];
	f32 c55[4];
	f32 c56[4];
	f32 c42[4];
	f32 c43[4];
	f32 c44[4];
	f32 c45[4];
	f32 c46[4];

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin0;

	// instance variables
	f32 v10;
	f32 v66;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	f32* bk13;
	f32* bt16;
	f32* bt31;
	f32* bt30;
	f32* bt67;
	f32* bt75;
	f32* bt84;
	f32* bt47;
	f32* bt21;
	f32* bt107;

	// delays
	f32 d0;
	f32 d1[4];
	f32 d2[4];

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv2[1];
	u8 pg_first;

} u_fxFormant;

u_fxFormant* u_fxFormant_alloc(int32_t maxBlock) {
	u_fxFormant* p = (u_fxFormant*)calloc(1, sizeof(u_fxFormant));
	p->funs = u_fxFormant_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin0 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk13 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt16 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt31 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt30 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt67 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt75 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt84 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt47 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt21 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt107 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_fxFormant_free(u_fxFormant* p) {
	tzpl_SErr u_fxFormant_uninit(u_fxFormant* p);
	u_fxFormant_uninit(p);
	free(p->bin0);
	free(p->bk13);
	free(p->bt16);
	free(p->bt31);
	free(p->bt30);
	free(p->bt67);
	free(p->bt75);
	free(p->bt84);
	free(p->bt47);
	free(p->bt21);
	free(p->bt107);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxFormant_gather(u_fxFormant* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin0[i * 4 + c] = src[i];
	}
}

static inline void u_fxFormant_scatter(u_fxFormant* p, i32 from, i32 count) {
}

tzpl_SErr u_fxFormant_init(u_fxFormant* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 k32[4] = {650.0f, 1080.0f, 2650.0f, 2900.0f};
	memcpy(p->c32, k32, 4 * sizeof(f32));
	static f32 k33[4] = {400.0f, 1700.0f, 2600.0f, 3200.0f};
	memcpy(p->c33, k33, 4 * sizeof(f32));
	static f32 k34[4] = {290.0f, 1870.0f, 2800.0f, 3250.0f};
	memcpy(p->c34, k34, 4 * sizeof(f32));
	static f32 k35[4] = {400.0f, 800.0f, 2600.0f, 2800.0f};
	memcpy(p->c35, k35, 4 * sizeof(f32));
	static f32 k36[4] = {350.0f, 600.0f, 2700.0f, 2900.0f};
	memcpy(p->c36, k36, 4 * sizeof(f32));
	static f32 k52[4] = {0.123f, 0.083f, 0.045f, 0.045f};
	memcpy(p->c52, k52, 4 * sizeof(f32));
	static f32 k53[4] = {0.175f, 0.047f, 0.038f, 0.038f};
	memcpy(p->c53, k53, 4 * sizeof(f32));
	static f32 k54[4] = {0.138f, 0.048f, 0.036f, 0.037f};
	memcpy(p->c54, k54, 4 * sizeof(f32));
	static f32 k55[4] = {0.1f, 0.1f, 0.038f, 0.043f};
	memcpy(p->c55, k55, 4 * sizeof(f32));
	static f32 k56[4] = {0.114f, 0.1f, 0.037f, 0.041f};
	memcpy(p->c56, k56, 4 * sizeof(f32));
	static f32 k42[4] = {1.0f, 0.501f, 0.447f, 0.398f};
	memcpy(p->c42, k42, 4 * sizeof(f32));
	static f32 k43[4] = {1.0f, 0.2f, 0.251f, 0.2f};
	memcpy(p->c43, k43, 4 * sizeof(f32));
	static f32 k44[4] = {1.0f, 0.178f, 0.126f, 0.1f};
	memcpy(p->c44, k44, 4 * sizeof(f32));
	static f32 k45[4] = {1.0f, 0.316f, 0.251f, 0.251f};
	memcpy(p->c45, k45, 4 * sizeof(f32));
	static f32 k46[4] = {1.0f, 0.1f, 0.141f, 0.2f};
	memcpy(p->c46, k46, 4 * sizeof(f32));

	// LOOP  1 [] Init 1
	p->v10 = std::pow(0.01f, (20.0f / (f32)(p->fs))); // 2 Rate
	p->v66 = (6.2831855f * (f32)(p->sd)); // 6 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxFormant_uninit(u_fxFormant* p) {
	return tzpl_errNone;
}

tzpl_SErr u_fxFormant_reset(u_fxFormant* p) {
	u_fxFormant_uninit(p);
	u_fxFormant_init(p);
	return tzpl_errNone;
}

void u_fxFormant_process(u_fxFormant* p, i32 off, i32 n) {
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
		bv13 = -in1[0]; // 3 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv13 = p->bk13;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv13 = r_bv13[(bi) * pgS0];

		// LOOP  0 [] Block 1
		bv13 = -in1[0]; // 3 Rate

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
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_v16 = p->bt16;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv13 = r_bv13[(bi) * pgS0];
		f32& v16 = r_v16[bi];
		f32 rv = r_w[bi - 1];

		// LOOP  2 [0 1] Audio 1
		v16 = (in1[0] + (p->v10 * (bv13 + rv))); // 4 FanOut

	}
	}
	p->d0 = s;
	}
	{
	auto const l_v66 = p->v66;
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_v16 = p->bt16;
	f32* __restrict r_v31 = p->bt31;
	f32* __restrict r_v30 = p->bt30;
	f32* __restrict r_v67 = p->bt67;
	f32* __restrict r_v75 = p->bt75;
	f32* __restrict r_v84 = p->bt84;
	f32* __restrict r_v47 = p->bt47;
	f32* __restrict r_v21 = p->bt21;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 4;
		f32& v16 = r_v16[bi];
		f32& v31 = r_v31[bi];
		f32& v30 = r_v30[bi];
		f32* v67 = r_v67 + (bi) * 4;
		f32* v75 = r_v75 + (bi) * 4;
		f32* v84 = r_v84 + (bi) * 4;
		f32* v47 = r_v47 + (bi) * 4;
		f32& v21 = r_v21[bi];

		// LOOP  3 [2] Audio 1
		f32 v25 = std::min(std::max(v16, 0.0f), 4.0f); // 7 FanOut
		f32 v26 = std::floor(v25); // 8 Broadcast
		v31 = (v25 - v26); // 10 Broadcast
		v30 = std::min((v26 + 1.0f), 4.0f); // 11 Broadcast


		// LOOP  4 [1 3] Audio 4
		// SIMD 4x
		f32x4 v37 = vseln((f32x4)(v26), std::array<f32x4, 5>{*(f32x4*)(&p->c32[0]), *(f32x4*)(&p->c33[0]), *(f32x4*)(&p->c34[0]), *(f32x4*)(&p->c35[0]), *(f32x4*)(&p->c36[0])}); // 9 FanOut
		*(f32x4*)(&v67[0]) = ((f32x4)(l_v66) * (v37 + ((f32x4)(v31) * (vseln((f32x4)(v30), std::array<f32x4, 5>{*(f32x4*)(&p->c32[0]), *(f32x4*)(&p->c33[0]), *(f32x4*)(&p->c34[0]), *(f32x4*)(&p->c35[0]), *(f32x4*)(&p->c36[0])}) - v37)))); // 12 FanOut
		f32x4 v68 = sin(*(f32x4*)(&v67[0])); // 13 FanOut
		f32x4 v57 = vseln((f32x4)(v26), std::array<f32x4, 5>{*(f32x4*)(&p->c52[0]), *(f32x4*)(&p->c53[0]), *(f32x4*)(&p->c54[0]), *(f32x4*)(&p->c55[0]), *(f32x4*)(&p->c56[0])}); // 14 FanOut
		*(f32x4*)(&v75[0]) = (v68 * sinh(((((f32x4)(0.3465736f) * (v57 + ((f32x4)(v31) * (vseln((f32x4)(v30), std::array<f32x4, 5>{*(f32x4*)(&p->c52[0]), *(f32x4*)(&p->c53[0]), *(f32x4*)(&p->c54[0]), *(f32x4*)(&p->c55[0]), *(f32x4*)(&p->c56[0])}) - v57)))) * *(f32x4*)(&v67[0])) / v68))); // 15 FanOut
		*(f32x4*)(&v84[0]) = ((f32x4)(1.0f) / ((f32x4)(1.0f) + *(f32x4*)(&v75[0]))); // 16 FanOut
		*(f32x4*)(&v47[0]) = vseln((f32x4)(v26), std::array<f32x4, 5>{*(f32x4*)(&p->c42[0]), *(f32x4*)(&p->c43[0]), *(f32x4*)(&p->c44[0]), *(f32x4*)(&p->c45[0]), *(f32x4*)(&p->c46[0])}); // 24 FanOut


		// LOOP  5 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
		}


		// LOOP  6 [5] Audio 1
		f32 v19 = reduce_rows<2, 1>(0, in0, [](f32 z, f32 x){ return (z + x); }); // 18 SeparateLoop
		v21 = (v19 * 0.7f); // 19 Broadcast

	}
	}
	{
	alignas(32) f32 l_d1[4]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	alignas(32) f32 l_d2[4]; std::memcpy(l_d2, p->d2, sizeof l_d2);
	f32* __restrict r_v31 = p->bt31;
	f32* __restrict r_v30 = p->bt30;
	f32* __restrict r_v67 = p->bt67;
	f32* __restrict r_v75 = p->bt75;
	f32* __restrict r_v84 = p->bt84;
	f32* __restrict r_v47 = p->bt47;
	f32* __restrict r_v21 = p->bt21;
	f32* __restrict r_v107 = p->bt107;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v31 = r_v31[bi];
		f32& v30 = r_v30[bi];
		f32* v67 = r_v67 + (bi) * 4;
		f32* v75 = r_v75 + (bi) * 4;
		f32* v84 = r_v84 + (bi) * 4;
		f32* v47 = r_v47 + (bi) * 4;
		f32& v21 = r_v21[bi];
		f32* v107 = r_v107 + (bi) * 4;

		// LOOP  7 [3 4 6] Audio 4
		// SIMD 4x
		f32x4 v94 = (((*(f32x4*)(&v75[0]) * *(f32x4*)(&v84[0])) * (f32x4)(v21)) + *(f32x4*)(&l_d1[0])); // 20 FanOut
		*(f32x4*)(&l_d1[0]) = (-((((f32x4)(-2.0f) * cos(*(f32x4*)(&v67[0]))) * *(f32x4*)(&v84[0])) * v94) + *(f32x4*)(&l_d2[0])); // 21 DelayWrite
		*(f32x4*)(&l_d2[0]) = (((-*(f32x4*)(&v75[0]) * *(f32x4*)(&v84[0])) * (f32x4)(v21)) - ((((f32x4)(1.0f) - *(f32x4*)(&v75[0])) * *(f32x4*)(&v84[0])) * v94)); // 22 DelayWrite
		*(f32x4*)(&v107[0]) = (v94 * (*(f32x4*)(&v47[0]) + ((f32x4)(v31) * (vseln((f32x4)(v30), std::array<f32x4, 5>{*(f32x4*)(&p->c42[0]), *(f32x4*)(&p->c43[0]), *(f32x4*)(&p->c44[0]), *(f32x4*)(&p->c45[0]), *(f32x4*)(&p->c46[0])}) - *(f32x4*)(&v47[0]))))); // 25 Temp

	}
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	std::memcpy(p->d2, l_d2, sizeof l_d2);
	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v21 = p->bt21;
	f32* __restrict r_v107 = p->bt107;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 4;
		f32* in2 = r_in2 + (bi) * 1;
		f32& v21 = r_v21[bi];
		f32* v107 = r_v107 + (bi) * 4;

		// LOOP  9 [6 7] Audio 1
		f32 v108 = reduce_rows<4, 1>(0, v107, [](f32 z, f32 x){ return (z + x); }); // 26 SeparateLoop
		f32 v114 = (v21 + ((v108 * 2.0f) - v21)); // 27 Temp


		// LOOP 10 [9] Audio 2
	f32 v115[2];

		v115[0] = v114;
		v115[1] = v114;

		// LOOP 11 [5 8 10] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (in0[i] + (in2[0] * (v115[i] - in0[i]))); // 29 Sink outlet
		}

	}
	}
	u_fxFormant_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxFormant_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxFormant_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxFormant_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxFormant_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxFormant_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxFormant_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxFormant_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxFormant";
	def.funs = u_fxFormant_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"vowel", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 4.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxFormant = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
