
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

extern tzpl_SynthFuns u_fxWah_funs;

typedef struct u_fxWah {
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
	f32 v32;
	f32 v40;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	f32* bk13;
	f32* bt16;
	f32* bt59;
	f32* bt54;
	f32* bt58;
	f32* bt60;

	// delays
	f32 d0;
	f32 d1[2];
	f32 d2[2];

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u8 pg_first;

} u_fxWah;

u_fxWah* u_fxWah_alloc(int32_t maxBlock) {
	u_fxWah* p = (u_fxWah*)calloc(1, sizeof(u_fxWah));
	p->funs = u_fxWah_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk13 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt16 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt59 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt54 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt58 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt60 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_fxWah_free(u_fxWah* p) {
	tzpl_SErr u_fxWah_uninit(u_fxWah* p);
	u_fxWah_uninit(p);
	free(p->bk13);
	free(p->bt16);
	free(p->bt59);
	free(p->bt54);
	free(p->bt58);
	free(p->bt60);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxWah_gather(u_fxWah* p, i32 from, i32 count) {
}

static inline void u_fxWah_scatter(u_fxWah* p, i32 from, i32 count) {
}

tzpl_SErr u_fxWah_init(u_fxWah* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;

	// LOOP  1 [] Init 1
	p->v10 = std::pow(0.01f, (50.0f / (f32)(p->fs))); // 2 Rate
	f32 v30 = (f32)(p->sd); // 6 FanOut
	p->v32 = (2199.1147f * v30); // 7 Rate
	p->v40 = (457.2931f * v30); // 11 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxWah_uninit(u_fxWah* p) {
	return tzpl_errNone;
}

tzpl_SErr u_fxWah_reset(u_fxWah* p) {
	u_fxWah_uninit(p);
	u_fxWah_init(p);
	return tzpl_errNone;
}

void u_fxWah_process(u_fxWah* p, i32 off, i32 n) {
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
	auto const l_v32 = p->v32;
	auto const l_v40 = p->v40;
	f32* __restrict r_v16 = p->bt16;
	f32* __restrict r_v59 = p->bt59;
	f32* __restrict r_v54 = p->bt54;
	f32* __restrict r_v58 = p->bt58;
	f32* __restrict r_v60 = p->bt60;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f32* v16 = r_v16 + (bi);
		f32* v59 = r_v59 + (bi);
		f32* v54 = r_v54 + (bi);
		f32* v58 = r_v58 + (bi);
		f32* v60 = r_v60 + (bi);

		// LOOP  3 [1 2] Audio 1
		f32x4 v23 = pow((f32x4)(6.285714f), min(max(*(f32x4u*)(v16), (f32x4)(0.0f)), (f32x4)(1.0f))); // 8 FanOut
		f32x4 v33 = ((f32x4)(l_v32) * v23); // 9 FanOut
		f32x4 v34 = sin(v33); // 10 FanOut
		f32x4 v44 = (v34 * sinh((((f32x4)(l_v40) * v23) / v34))); // 12 FanOut
		f32x4 v53 = ((f32x4)(1.0f) / ((f32x4)(1.0f) + v44)); // 13 FanOut
		*(f32x4u*)(v59) = (((f32x4)(-2.0f) * cos(v33)) * v53); // 14 Broadcast
		*(f32x4u*)(v54) = (v44 * v53); // 15 Broadcast
		*(f32x4u*)(v58) = (-v44 * v53); // 19 Broadcast
		*(f32x4u*)(v60) = (((f32x4)(1.0f) - v44) * v53); // 20 Broadcast

	}
	for (; bi < off + n; ++bi) {
		f32& v16 = r_v16[bi];
		f32& v59 = r_v59[bi];
		f32& v54 = r_v54[bi];
		f32& v58 = r_v58[bi];
		f32& v60 = r_v60[bi];

		// LOOP  3 [1 2] Audio 1
		f32 v23 = std::pow(6.285714f, std::min(std::max(v16, 0.0f), 1.0f)); // 8 FanOut
		f32 v33 = (l_v32 * v23); // 9 FanOut
		f32 v34 = std::sin(v33); // 10 FanOut
		f32 v44 = (v34 * std::sinh(((l_v40 * v23) / v34))); // 12 FanOut
		f32 v53 = (1.0f / (1.0f + v44)); // 13 FanOut
		v59 = ((-2.0f * std::cos(v33)) * v53); // 14 Broadcast
		v54 = (v44 * v53); // 15 Broadcast
		v58 = (-v44 * v53); // 19 Broadcast
		v60 = ((1.0f - v44) * v53); // 20 Broadcast

	}
	}
	{
	alignas(32) f32 l_d1[2]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	alignas(32) f32 l_d2[2]; std::memcpy(l_d2, p->d2, sizeof l_d2);
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v59 = p->bt59;
	f32* __restrict r_v54 = p->bt54;
	f32* __restrict r_v58 = p->bt58;
	f32* __restrict r_v60 = p->bt60;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v59 = r_v59[bi];
		f32& v54 = r_v54[bi];
		f32& v58 = r_v58[bi];
		f32& v60 = r_v60[bi];

		// LOOP  4 [3] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v63 = ((v54 * r_in0[i][bi]) + l_d1[i]); // 17 FanOut
			l_d1[i] = (-(v59 * v63) + l_d2[i]); // 18
			l_d2[i] = ((v58 * r_in0[i][bi]) - (v60 * v63)); // 21
			r_out0[i][bi] = (v63 * 1.5f); // 22 Sink outlet
		}

	}
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	std::memcpy(p->d2, l_d2, sizeof l_d2);
	}
	u_fxWah_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxWah_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxWah_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxWah_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxWah_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxWah_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxWah_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxWah_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxWah";
	def.funs = u_fxWah_funs;
	def.num_ins = 2;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"pedal", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxWah = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
