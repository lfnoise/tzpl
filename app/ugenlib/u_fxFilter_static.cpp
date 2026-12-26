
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

extern tzpl_SynthFuns u_fxFilter_funs;

typedef struct u_fxFilter {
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
	f32 v11;
	f32 v20;
	f32 v22;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	f32* bk14;
	f32* bk24;
	i32* bk45;
	f32* bt15;
	f32* bt30;

	// delays
	f32 d0;
	f32 d1[2];
	f32 d2[2];

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	// parameter groups: cached source versions
	u32 pgv2[1];
	u32 pgv3[1];
	u32 pgv1[1];
	u8 pg_first;

} u_fxFilter;

u_fxFilter* u_fxFilter_alloc(int32_t maxBlock) {
	u_fxFilter* p = (u_fxFilter*)calloc(1, sizeof(u_fxFilter));
	p->funs = u_fxFilter_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk14 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk24 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk45 = (i32*)calloc((size_t)maxBlock * 1, sizeof(i32));
	p->bt15 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt30 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_fxFilter_free(u_fxFilter* p) {
	tzpl_SErr u_fxFilter_uninit(u_fxFilter* p);
	u_fxFilter_uninit(p);
	free(p->bk14);
	free(p->bk24);
	free(p->bk45);
	free(p->bt15);
	free(p->bt30);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxFilter_gather(u_fxFilter* p, i32 from, i32 count) {
}

static inline void u_fxFilter_scatter(u_fxFilter* p, i32 from, i32 count) {
}

tzpl_SErr u_fxFilter_init(u_fxFilter* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;

	// LOOP  1 [] Init 1
	p->v11 = std::pow(0.01f, (20.0f / (f32)(p->fs))); // 2 Rate
	p->v20 = (f32)(p->sd); // 6 Rate
	p->v22 = (p->v20 * p->v11); // 7 Rate

	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxFilter_uninit(u_fxFilter* p) {
	return tzpl_errNone;
}

tzpl_SErr u_fxFilter_reset(u_fxFilter* p) {
	u_fxFilter_uninit(p);
	u_fxFilter_init(p);
	return tzpl_errNone;
}

void u_fxFilter_process(u_fxFilter* p, i32 off, i32 n) {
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	u8 pg1 = std::max<u8>({p->pg_first, pgd3});
	u8 pg2 = std::max<u8>({p->pg_first, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv24 = p->bk24;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv14 = r_bv14[(bi) * pgS0];
		f32& bv24 = r_bv24[(bi) * pgS0];

		// LOOP  0 [1] Block 1
		bv14 = -in2[0]; // 3 Rate
		bv24 = (p->v20 * in2[0]); // 8 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv24 = p->bk24;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv14 = r_bv14[(bi) * pgS0];
		f32& bv24 = r_bv24[(bi) * pgS0];

		// LOOP  0 [1] Block 1
		bv14 = -in2[0]; // 3 Rate
		bv24 = (p->v20 * in2[0]); // 8 Rate

	}
	if (pg2 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	i32* __restrict r_bv45 = p->bk45;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		i32& bv45 = r_bv45[(bi) * pgS2];

		// LOOP  6 [] Block 1
		bv45 = i32(in1[0]); // 19 Rate

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	i32* __restrict r_bv45 = p->bk45;
		f32* in1 = r_in1 + (bi) * 1;
		i32& bv45 = r_bv45[(bi) * pgS2];

		// LOOP  6 [] Block 1
		bv45 = i32(in1[0]); // 19 Rate

	}
	{ // recurrence 0: block form (affine)
	f32* __restrict r_x = p->rc0_x;
	f32* __restrict r_a = p->rc0_a;
	f32* __restrict r_b = p->rc0_b;
	f32* __restrict r_w = p->rc0_w + 1;
	{
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv14 = p->bk14;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv14 = r_bv14[(bi) * pgS0];
		r_a[bi] = (p->v11);
		r_b[bi] = ((in2[0]) + ((bv14) * (p->v11)));
	}
	}
	f32 s = p->d0;
	r_w[off - 1] = s;
	tzpl::dsp::scanAffineBlock(r_a + off, 1, r_b + off, 1, r_w + off, n, s);
	{
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_v15 = p->bt15;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv14 = r_bv14[(bi) * pgS0];
		f32& v15 = r_v15[bi];
		f32 rv = r_w[bi - 1];

		// LOOP  2 [0 1] Audio 1
		v15 = (bv14 + rv); // 4 FanOut

	}
	}
	p->d0 = s;
	}
	{
	auto const l_v22 = p->v22;
	f32* __restrict r_bv24 = p->bk24;
	f32* __restrict r_v15 = p->bt15;
	f32* __restrict r_v30 = p->bt30;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f32& bv24 = r_bv24[(bi) * pgS0];
		f32* v15 = r_v15 + (bi);
		f32* v30 = r_v30 + (bi);

		// LOOP  3 [0 1 2] Audio 1
		*(f32x4u*)(v30) = ((f32x4)(2.0f) * sinpi(min((((f32x4)(l_v22) * *(f32x4u*)(v15)) + (pgS0 ? *(f32x4u*)(&bv24) : (f32x4)(bv24))), (f32x4)(0.24f)))); // 9 Broadcast

	}
	for (; bi < off + n; ++bi) {
		f32& bv24 = r_bv24[(bi) * pgS0];
		f32& v15 = r_v15[bi];
		f32& v30 = r_v30[bi];

		// LOOP  3 [0 1 2] Audio 1
		v30 = (2.0f * tzpl_sinpi(std::min(((l_v22 * v15) + bv24), 0.24f))); // 9 Broadcast

	}
	}
	{
	alignas(32) f32 l_d1[2]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	alignas(32) f32 l_d2[2]; std::memcpy(l_d2, p->d2, sizeof l_d2);
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	i32* __restrict r_bv45 = p->bk45;
	f32* __restrict r_v30 = p->bt30;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 1;
		i32& bv45 = r_bv45[(bi) * pgS2];
		f32& v30 = r_v30[bi];

		// LOOP  4 [3 5 6] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v32 = l_d2[i]; // 10 FanOut
			f32 v34 = (l_d1[i] + (v30 * v32)); // 11 FanOut
			l_d1[i] = v34; // 12
			f32 v38 = ((r_in0[i][bi] - v34) - (in3[0] * v32)); // 15 FanOut
			f32 v41 = (v32 + (v30 * v38)); // 16 FanOut
			l_d2[i] = v41; // 17
			r_out0[i][bi] = sel(bv45, std::array<f32,4>{
				(f32)(v34),
				(f32)(v38),
				(f32)(v41),
				(f32)((v38 + v34))})
			; // 20 Sink outlet
		}

	}
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	std::memcpy(p->d2, l_d2, sizeof l_d2);
	}
	u_fxFilter_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxFilter_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxFilter_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxFilter_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxFilter_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxFilter_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxFilter_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxFilter_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxFilter";
	def.funs = u_fxFilter_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"type", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 3.0, 0.0, 1.0, (tzpl_ControlWarp)3, (tzpl_ControlKind)3}},
		{"freq", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {40.0, 12000.0, 1200.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"rq", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.05, 2.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxFilter = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
