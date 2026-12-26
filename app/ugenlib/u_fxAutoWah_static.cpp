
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

extern tzpl_SynthFuns u_fxAutoWah_funs;

typedef struct u_fxAutoWah {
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
	f32 v6;
	f32 v45;
	f32 v53;

	// block buffers (maxBlock rows)
	f32* bk17;
	f32* bk11;
	f32* bt4;
	f32* bt72;
	f32* bt67;
	f32* bt71;
	f32* bt73;

	// delays
	f32 d0;
	f32 d1[2];
	f32 d2[2];

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	// parameter groups: cached source versions
	u32 pgv3[1];
	u32 pgv2[1];
	u32 pgv1[1];
	u8 pg_first;

} u_fxAutoWah;

u_fxAutoWah* u_fxAutoWah_alloc(int32_t maxBlock) {
	u_fxAutoWah* p = (u_fxAutoWah*)calloc(1, sizeof(u_fxAutoWah));
	p->funs = u_fxAutoWah_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk17 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk11 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt4 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt72 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt67 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt71 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt73 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	return p;
}

tzpl_SErr u_fxAutoWah_free(u_fxAutoWah* p) {
	tzpl_SErr u_fxAutoWah_uninit(u_fxAutoWah* p);
	u_fxAutoWah_uninit(p);
	free(p->bk17);
	free(p->bk11);
	free(p->bt4);
	free(p->bt72);
	free(p->bt67);
	free(p->bt71);
	free(p->bt73);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxAutoWah_gather(u_fxAutoWah* p, i32 from, i32 count) {
}

static inline void u_fxAutoWah_scatter(u_fxAutoWah* p, i32 from, i32 count) {
}

tzpl_SErr u_fxAutoWah_init(u_fxAutoWah* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;

	// LOOP  3 [] Init 1
	p->v6 = (f32)(p->fs); // 6 Rate
	f32 v43 = (f32)(p->sd); // 12 FanOut
	p->v45 = (2199.1147f * v43); // 13 Rate
	p->v53 = (457.2931f * v43); // 18 Rate

	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxAutoWah_uninit(u_fxAutoWah* p) {
	return tzpl_errNone;
}

tzpl_SErr u_fxAutoWah_reset(u_fxAutoWah* p) {
	u_fxAutoWah_uninit(p);
	u_fxAutoWah_init(p);
	return tzpl_errNone;
}

void u_fxAutoWah_process(u_fxAutoWah* p, i32 off, i32 n) {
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
	u8 pg1 = std::max<u8>({p->pg_first, pgd2});
	u8 pg2 = std::max<u8>({p->pg_first, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv17 = p->bk17;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv17 = r_bv17[(bi) * pgS0];

		// LOOP  2 [3] Block 1
		bv17 = std::pow(0.01f, (1.0f / (in3[0] * p->v6))); // 7 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv17 = p->bk17;
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv17 = r_bv17[(bi) * pgS0];

		// LOOP  2 [3] Block 1
		bv17 = std::pow(0.01f, (1.0f / (in3[0] * p->v6))); // 7 Rate

	}
	if (pg1 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv11 = p->bk11;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv11 = r_bv11[(bi) * pgS1];

		// LOOP  4 [3] Block 1
		bv11 = std::pow(0.01f, (1.0f / (in2[0] * p->v6))); // 9 Rate

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv11 = p->bk11;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv11 = r_bv11[(bi) * pgS1];

		// LOOP  4 [3] Block 1
		bv11 = std::pow(0.01f, (1.0f / (in2[0] * p->v6))); // 9 Rate

	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_v4 = p->bt4;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v4 = r_v4 + (bi) * 4;

		// LOOP  0 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v4[i] = std::abs(r_in0[i][bi]); // 2 Temp
		}

	}
	}
	{
	f32 l_d0 = p->d0;
	auto const l_v45 = p->v45;
	auto const l_v53 = p->v53;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv17 = p->bk17;
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_v4 = p->bt4;
	f32* __restrict r_v72 = p->bt72;
	f32* __restrict r_v67 = p->bt67;
	f32* __restrict r_v71 = p->bt71;
	f32* __restrict r_v73 = p->bt73;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv17 = r_bv17[(bi) * pgS0];
		f32& bv11 = r_bv11[(bi) * pgS1];
		f32* v4 = r_v4 + (bi) * 4;
		f32& v72 = r_v72[bi];
		f32& v67 = r_v67[bi];
		f32& v71 = r_v71[bi];
		f32& v73 = r_v73[bi];

		// LOOP  1 [0 2 3 4 5] Audio 1
		f32 v5 = reduce_rows<2, 1>(0, v4, [](f32 z, f32 x){ return std::max(z, x); }); // 3 FanOut
		f32 v18 = l_d0; // 4 FanOut
		f32 v24 = (v5 + (((v5 > v18) ? bv11 : bv17) * (v18 - v5))); // 10 FanOut
		l_d0 = v24; // 11
		f32 v36 = std::pow(6.285714f, std::min(std::max(std::min(std::max((v24 * in1[0]), 0.0f), 1.0f), 0.0f), 1.0f)); // 15 FanOut
		f32 v46 = (l_v45 * v36); // 16 FanOut
		f32 v47 = std::sin(v46); // 17 FanOut
		f32 v57 = (v47 * std::sinh(((l_v53 * v36) / v47))); // 19 FanOut
		f32 v66 = (1.0f / (1.0f + v57)); // 20 FanOut
		v72 = ((-2.0f * std::cos(v46)) * v66); // 21 Broadcast
		v67 = (v57 * v66); // 22 Broadcast
		v71 = (-v57 * v66); // 25 Broadcast
		v73 = ((1.0f - v57) * v66); // 26 Broadcast

	}
	p->d0 = l_d0;
	}
	{
	alignas(32) f32 l_d1[2]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	alignas(32) f32 l_d2[2]; std::memcpy(l_d2, p->d2, sizeof l_d2);
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v72 = p->bt72;
	f32* __restrict r_v67 = p->bt67;
	f32* __restrict r_v71 = p->bt71;
	f32* __restrict r_v73 = p->bt73;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& v72 = r_v72[bi];
		f32& v67 = r_v67[bi];
		f32& v71 = r_v71[bi];
		f32& v73 = r_v73[bi];

		// LOOP  6 [0 1] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v76 = ((v67 * r_in0[i][bi]) + l_d1[i]); // 23 FanOut
			l_d1[i] = (-(v72 * v76) + l_d2[i]); // 24
			l_d2[i] = ((v71 * r_in0[i][bi]) - (v73 * v76)); // 27
			r_out0[i][bi] = (v76 * 1.5f); // 28 Sink outlet
		}

	}
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	std::memcpy(p->d2, l_d2, sizeof l_d2);
	}
	u_fxAutoWah_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxAutoWah_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxAutoWah_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxAutoWah_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxAutoWah_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxAutoWah_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxAutoWah_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxAutoWah_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxAutoWah";
	def.funs = u_fxAutoWah_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"sens", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.5, 16.0, 4.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"attack", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 0.1, 0.01, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"release", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.02, 1.0, 0.15, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxAutoWah = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
