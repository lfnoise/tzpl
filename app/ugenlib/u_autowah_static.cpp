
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

// ---- variant 0: u_autowah(1)
namespace tzplv_u_autowah_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_autowah_v0_funs;

typedef struct u_autowah_v0 {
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

	// delays
	f32 d0;
	f32 d1;
	f32 d2;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	// parameter groups: cached source versions
	u32 pgv3[1];
	u32 pgv2[1];
	u32 pgv1[1];
	u8 pg_first;

} u_autowah_v0;

u_autowah_v0* u_autowah_v0_alloc(int32_t maxBlock) {
	u_autowah_v0* p = (u_autowah_v0*)calloc(1, sizeof(u_autowah_v0));
	p->funs = u_autowah_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk17 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk11 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	return p;
}

tzpl_SErr u_autowah_v0_free(u_autowah_v0* p) {
	tzpl_SErr u_autowah_v0_uninit(u_autowah_v0* p);
	u_autowah_v0_uninit(p);
	free(p->bk17);
	free(p->bk11);
	free(p);
	return tzpl_errNone;
}

static inline void u_autowah_v0_gather(u_autowah_v0* p, i32 from, i32 count) {
}

static inline void u_autowah_v0_scatter(u_autowah_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_autowah_v0_init(u_autowah_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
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

tzpl_SErr u_autowah_v0_uninit(u_autowah_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_autowah_v0_reset(u_autowah_v0* p) {
	u_autowah_v0_uninit(p);
	u_autowah_v0_init(p);
	return tzpl_errNone;
}

void u_autowah_v0_process(u_autowah_v0* p, i32 off, i32 n) {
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
	f32 l_d0 = p->d0;
	f32 l_d1 = p->d1;
	f32 l_d2 = p->d2;
	auto const l_v45 = p->v45;
	auto const l_v53 = p->v53;
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_bv17 = p->bk17;
	f32* __restrict r_bv11 = p->bk11;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in1 = r_in1 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32& bv17 = r_bv17[(bi) * pgS0];
		f32& bv11 = r_bv11[(bi) * pgS1];

		// LOOP  0 [] Audio 1
		f32 v4 = std::abs(in0[0]); // 2 Temp
		f32 v18 = l_d0; // 4 FanOut


		// LOOP  1 [0 2 3 4 5] Audio 1
		f32 v5 = v4; // 3 FanOut
		f32 v24 = (v5 + (((v5 > v18) ? bv11 : bv17) * (v18 - v5))); // 10 FanOut
		l_d0 = v24; // 11
		f32 v36 = std::pow(6.285714f, std::min(std::max(std::min(std::max((v24 * in1[0]), 0.0f), 1.0f), 0.0f), 1.0f)); // 15 FanOut
		f32 v46 = (l_v45 * v36); // 16 FanOut
		f32 v47 = std::sin(v46); // 17 FanOut
		f32 v57 = (v47 * std::sinh(((l_v53 * v36) / v47))); // 19 FanOut
		f32 v66 = (1.0f / (1.0f + v57)); // 20 FanOut
		f32 v76 = (((v57 * v66) * in0[0]) + l_d1); // 21 FanOut
		l_d1 = (-(((-2.0f * std::cos(v46)) * v66) * v76) + l_d2); // 22
		l_d2 = (((-v57 * v66) * in0[0]) - (((1.0f - v57) * v66) * v76)); // 23
		out0[0] = (v76 * 1.5f); // 24 Sink outlet

	}
	p->d0 = l_d0;
	p->d1 = l_d1;
	p->d2 = l_d2;
	}
	u_autowah_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_autowah_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_autowah_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_autowah_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_autowah_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_autowah_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_autowah_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_autowah_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_autowah_v0";
	def.funs = u_autowah_v0_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"sens", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 20.0, 4.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"atk", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.01, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"rel", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.15, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_autowah_0

// ---- variant 1: u_autowah(2)
namespace tzplv_u_autowah_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_autowah_v1_funs;

typedef struct u_autowah_v1 {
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
	f32* bin2;
	f32* bin3;

	// instance variables
	f32 v6;
	f32 v45;
	f32 v53;

	// block buffers (maxBlock rows)
	f32* bk17;
	f32* bk11;

	// delays
	f32 d0[2];
	f32 d1[2];
	f32 d2[2];

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	// parameter groups: cached source versions
	u32 pgv3[2];
	u32 pgv2[2];
	u32 pgv1[2];
	u8 pg_first;

} u_autowah_v1;

u_autowah_v1* u_autowah_v1_alloc(int32_t maxBlock) {
	u_autowah_v1* p = (u_autowah_v1*)calloc(1, sizeof(u_autowah_v1));
	p->funs = u_autowah_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin3 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk17 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk11 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	return p;
}

tzpl_SErr u_autowah_v1_free(u_autowah_v1* p) {
	tzpl_SErr u_autowah_v1_uninit(u_autowah_v1* p);
	u_autowah_v1_uninit(p);
	free(p->bin2);
	free(p->bin3);
	free(p->bk17);
	free(p->bk11);
	free(p);
	return tzpl_errNone;
}

static inline void u_autowah_v1_gather(u_autowah_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin2[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[3].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin3[i * 4 + c] = src[i];
	}
}

static inline void u_autowah_v1_scatter(u_autowah_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_autowah_v1_init(u_autowah_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;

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

tzpl_SErr u_autowah_v1_uninit(u_autowah_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_autowah_v1_reset(u_autowah_v1* p) {
	u_autowah_v1_uninit(p);
	u_autowah_v1_init(p);
	return tzpl_errNone;
}

void u_autowah_v1_process(u_autowah_v1* p, i32 off, i32 n) {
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
	u8 pg1 = std::max<u8>({p->pg_first, pgd2});
	u8 pg2 = std::max<u8>({p->pg_first, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	if (p->pg_first || pgd2) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin2[i * 4 + c] = src[i];
	}
	if (p->pg_first || pgd3) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[3].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin3[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv17 = p->bk17;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 4;
		f32* bv17 = r_bv17 + (bi) * pgS0 * 4;

		// LOOP  2 [3] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv17[i] = std::pow(0.01f, (1.0f / (in3[i] * p->v6))); // 7 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv17 = p->bk17;
		f32* in3 = r_in3 + (bi) * 4;
		f32* bv17 = r_bv17 + (bi) * pgS0 * 4;

		// LOOP  2 [3] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv17[i] = std::pow(0.01f, (1.0f / (in3[i] * p->v6))); // 7 Rate
		}

	}
	if (pg1 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv11 = p->bk11;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv11 = r_bv11 + (bi) * pgS1 * 4;

		// LOOP  4 [3] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv11[i] = std::pow(0.01f, (1.0f / (in2[i] * p->v6))); // 9 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv11 = p->bk11;
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv11 = r_bv11 + (bi) * pgS1 * 4;

		// LOOP  4 [3] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv11[i] = std::pow(0.01f, (1.0f / (in2[i] * p->v6))); // 9 Rate
		}

	}
	{
	alignas(32) f32 l_d0[2]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	alignas(32) f32 l_d1[2]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	alignas(32) f32 l_d2[2]; std::memcpy(l_d2, p->d2, sizeof l_d2);
	auto const l_v45 = p->v45;
	auto const l_v53 = p->v53;
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_in1 = (f32* const*)p->ins[1].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_bv17 = p->bk17;
	f32* __restrict r_bv11 = p->bk11;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv17 = r_bv17 + (bi) * pgS0 * 4;
		f32* bv11 = r_bv11 + (bi) * pgS1 * 4;

		// LOOP  0 [] Audio 2
	f32 v4[2];
	f32 v18[2];

		for (usize i = 0; i < 2; ++i) {
			v4[i] = std::abs(r_in0[i][bi]); // 2 Temp
			v18[i] = l_d0[i]; // 4 FanOut
		}


		// LOOP  1 [0] Audio 1
		f32 v5 = reduce_rows<2, 1>(0, v4, [](f32 z, f32 x){ return std::max(z, x); }); // 3 Broadcast


		// LOOP  5 [0 1 2 3 4 6] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v24 = (v5 + (((v5 > v18[i]) ? bv11[i] : bv17[i]) * (v18[i] - v5))); // 10 FanOut
			l_d0[i] = v24; // 11
			f32 v36 = std::pow(6.285714f, std::min(std::max(std::min(std::max((v24 * r_in1[i][bi]), 0.0f), 1.0f), 0.0f), 1.0f)); // 15 FanOut
			f32 v46 = (l_v45 * v36); // 16 FanOut
			f32 v47 = std::sin(v46); // 17 FanOut
			f32 v57 = (v47 * std::sinh(((l_v53 * v36) / v47))); // 19 FanOut
			f32 v66 = (1.0f / (1.0f + v57)); // 20 FanOut
			f32 v76 = (((v57 * v66) * r_in0[i][bi]) + l_d1[i]); // 21 FanOut
			l_d1[i] = (-(((-2.0f * std::cos(v46)) * v66) * v76) + l_d2[i]); // 22
			l_d2[i] = (((-v57 * v66) * r_in0[i][bi]) - (((1.0f - v57) * v66) * v76)); // 23
			r_out0[i][bi] = (v76 * 1.5f); // 24 Sink outlet
		}

	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	std::memcpy(p->d2, l_d2, sizeof l_d2);
	}
	u_autowah_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_autowah_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_autowah_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_autowah_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_autowah_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_autowah_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_autowah_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_autowah_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_autowah_v1";
	def.funs = u_autowah_v1_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"sens", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 20.0, 4.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"atk", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.01, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"rel", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.15, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_autowah_1

// ---- the general body: any other arguments
namespace tzplv_u_autowah_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_autowah_g_funs;

typedef struct u_autowah_g {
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
	f32* bout0;

	// instance variables
	f32 v6;
	f32 v45;
	f32 v53;

	// block buffers (maxBlock rows)
	f32* bk17;
	f32* bk11;

	// delays
	f32* d0;
	f32* d1;
	f32* d2;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	// parameter groups: cached source versions
	u32* pgv3;
	u32* pgv2;
	u32* pgv1;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans
	f32* s_v4;
	f32* s_v18;

} u_autowah_g;

static void u_autowah_g_release(u_autowah_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bout0);
	free(p->bk17);
	free(p->bk11);
	free(p->d0);
	free(p->d1);
	free(p->d2);
	free(p->pgv3);
	free(p->pgv2);
	free(p->pgv1);
	free(p->s_v4);
	free(p->s_v18);
	free(p);
}

u_autowah_g* u_autowah_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_autowah_g* p = (u_autowah_g*)calloc(1, sizeof(u_autowah_g));
	if (!p) return nullptr;
	p->funs = u_autowah_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin3 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk17 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk11 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->d2 = (decltype(p->d2))voice_calloc((size_t)(p->nd0p), sizeof(*p->d2))) != nullptr;
	ok &= (p->pgv3 = (decltype(p->pgv3))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv3))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv2))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->s_v4 = (decltype(p->s_v4))voice_calloc((size_t)(p->nd0p), sizeof(*p->s_v4))) != nullptr;
	ok &= (p->s_v18 = (decltype(p->s_v18))voice_calloc((size_t)(p->nd0p), sizeof(*p->s_v18))) != nullptr;
	if (!ok) { u_autowah_g_release(p); return nullptr; }
	return p;
}

u_autowah_g* u_autowah_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_autowah_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_autowah_g_free(u_autowah_g* p) {
	tzpl_SErr u_autowah_g_uninit(u_autowah_g* p);
	u_autowah_g_uninit(p);
	u_autowah_g_release(p);
	return tzpl_errNone;
}

static inline void u_autowah_g_gather(u_autowah_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, from, count, p->bin3);
}

static inline void u_autowah_g_scatter(u_autowah_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_autowah_g_init(u_autowah_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;

	// LOOP  3 [] Init 1
	p->v6 = (f32)(p->fs); // 6 Rate
	f32 v43 = (f32)(p->sd); // 12 FanOut
	p->v45 = (2199.1147f * v43); // 13 Rate
	p->v53 = (457.2931f * v43); // 18 Rate

	memset(p->pgv3, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_autowah_g_uninit(u_autowah_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_autowah_g_reset(u_autowah_g* p) {
	u_autowah_g_uninit(p);
	u_autowah_g_init(p);
	return tzpl_errNone;
}

void u_autowah_g_process(u_autowah_g* p, i32 off, i32 n) {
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
	u8 pg1 = std::max<u8>({p->pg_first, pgd2});
	u8 pg2 = std::max<u8>({p->pg_first, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	if (p->pg_first || pgd2) tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	if (p->pg_first || pgd3) tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, off, n, p->bin3);
	if (pg0 == 2) {
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv17 = p->bk17;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* bv17 = r_bv17 + (bi) * pgS0 * p->nd0p;

		// LOOP  2 [3] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv17[i]) = pow((f32x4)(0.01f), ((f32x4)(1.0f) / (*(f32x4*)(&in3[i]) * (f32x4)(p->v6)))); // 7 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv17 = p->bk17;
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* bv17 = r_bv17 + (bi) * pgS0 * p->nd0p;

		// LOOP  2 [3] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv17[i]) = pow((f32x4)(0.01f), ((f32x4)(1.0f) / (*(f32x4*)(&in3[i]) * (f32x4)(p->v6)))); // 7 Rate
		}

	}
	if (pg1 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv11 = p->bk11;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv11 = r_bv11 + (bi) * pgS1 * p->nd0p;

		// LOOP  4 [3] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv11[i]) = pow((f32x4)(0.01f), ((f32x4)(1.0f) / (*(f32x4*)(&in2[i]) * (f32x4)(p->v6)))); // 9 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv11 = p->bk11;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv11 = r_bv11 + (bi) * pgS1 * p->nd0p;

		// LOOP  4 [3] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv11[i]) = pow((f32x4)(0.01f), ((f32x4)(1.0f) / (*(f32x4*)(&in2[i]) * (f32x4)(p->v6)))); // 9 Rate
		}

	}
	{
	auto const l_v45 = p->v45;
	auto const l_v53 = p->v53;
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_bv17 = p->bk17;
	f32* __restrict r_bv11 = p->bk11;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f32* bv17 = r_bv17 + (bi) * pgS0 * p->nd0p;
		f32* bv11 = r_bv11 + (bi) * pgS1 * p->nd0p;

		// LOOP  0 [] Audio chans
	f32* v4 = p->s_v4;
	f32* v18 = p->s_v18;

		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&v4[i]) = abs(*(f32x4*)(&in0[i])); // 2 Temp
			*(f32x4*)(&v18[i]) = *(f32x4*)(&p->d0[i]); // 4 FanOut
		}


		// LOOP  1 [0] Audio 1
		f32 v5 = [&]{ f32 z = v4[0]; for (usize _k5 = 1; _k5 < (usize)p->nd0; ++_k5) { z = std::max(z, v4[(0 + _k5)]); } return z; }(); // 3 Broadcast


		// LOOP  5 [0 1 2 3 4 6] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f32x4 v24 = ((f32x4)(v5) + (vsel(cmp01<i32>((f32x4)(v5) > *(f32x4*)(&v18[i])), *(f32x4*)(&bv11[i]), *(f32x4*)(&bv17[i])) * (*(f32x4*)(&v18[i]) - (f32x4)(v5)))); // 10 FanOut
			*(f32x4*)(&p->d0[i]) = v24; // 11 DelayWrite
			f32x4 v36 = pow((f32x4)(6.285714f), min(max(min(max((v24 * *(f32x4*)(&in1[i])), (f32x4)(0.0f)), (f32x4)(1.0f)), (f32x4)(0.0f)), (f32x4)(1.0f))); // 15 FanOut
			f32x4 v46 = ((f32x4)(l_v45) * v36); // 16 FanOut
			f32x4 v47 = sin(v46); // 17 FanOut
			f32x4 v57 = (v47 * sinh((((f32x4)(l_v53) * v36) / v47))); // 19 FanOut
			f32x4 v66 = ((f32x4)(1.0f) / ((f32x4)(1.0f) + v57)); // 20 FanOut
			f32x4 v76 = (((v57 * v66) * *(f32x4*)(&in0[i])) + *(f32x4*)(&p->d1[i])); // 21 FanOut
			*(f32x4*)(&p->d1[i]) = (-((((f32x4)(-2.0f) * cos(v46)) * v66) * v76) + *(f32x4*)(&p->d2[i])); // 22 DelayWrite
			*(f32x4*)(&p->d2[i]) = (((-v57 * v66) * *(f32x4*)(&in0[i])) - ((((f32x4)(1.0f) - v57) * v66) * v76)); // 23 DelayWrite
			*(f32x4*)&out0[i] = (v76 * (f32x4)(1.5f)); // 24 Sink outlet
		}

	}
	}
	u_autowah_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_autowah_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_autowah_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_autowah_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_autowah_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_autowah_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_autowah_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_autowah_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_autowah_g";
	def.funs = u_autowah_g_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"sens", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 20.0, 4.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"atk", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.01, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"rel", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.15, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_autowah_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	outs[0].dims[0] = (uint32_t)(1);
	outs[0].dims[1] = (uint32_t)(1);
	outs[0].dims[2] = (uint32_t)(1);
	outs[0].dims[3] = (uint32_t)(a[0]);
	outs[0].rank = 1;
	return tzpl_errNone;
}

tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = { {"chans", 1} };
	tzpl_ArgDefList list = {1, args, u_autowah_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_autowah_g_allocArgs};
	return list;
}



} // namespace tzplv_u_autowah_g

namespace {
struct u_autowah_Variants {
	tzpl_SynthDef defs[2];
	u_autowah_Variants() {
		defs[0] = tzplv_u_autowah_0::load();
		defs[1] = tzplv_u_autowah_1::load();
	}
};
u_autowah_Variants const& u_autowah_variants() { static u_autowah_Variants v; return v; }
const int64_t u_autowah_variantArgs[2][1] = {
	{1},
	{2},
};
int u_autowah_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_autowah_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_autowah_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_autowah_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_autowah_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_autowah_findVariant(a);
	if (k < 0) return tzplv_u_autowah_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_autowah_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_autowah_variants().defs[0];
	def.name = "u_autowah";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_autowah_shapes, u_autowah_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_autowah = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
