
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

extern tzpl_SynthFuns u_fxSympathetic_funs;

typedef struct u_fxSympathetic {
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
	f32 c8[8];

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin0;

	// instance variables
	f32 v14;
	f32 v20;

	// block buffers (maxBlock rows)
	f32* bk10;
	f32* bk11;
	f32* bk23;
	f32* bk37;
	f32* bt52;

	// delays
	f32 *d0[8];
	f32 d1[8];

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv3[1];
	u32 pgv2[1];
	u32 pgv4[1];
	u8 pg_first;

} u_fxSympathetic;

u_fxSympathetic* u_fxSympathetic_alloc(int32_t maxBlock) {
	u_fxSympathetic* p = (u_fxSympathetic*)calloc(1, sizeof(u_fxSympathetic));
	p->funs = u_fxSympathetic_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin0 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk10 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk11 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bk23 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bk37 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bt52 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	return p;
}

tzpl_SErr u_fxSympathetic_free(u_fxSympathetic* p) {
	tzpl_SErr u_fxSympathetic_uninit(u_fxSympathetic* p);
	u_fxSympathetic_uninit(p);
	free(p->bin0);
	free(p->bk10);
	free(p->bk11);
	free(p->bk23);
	free(p->bk37);
	free(p->bt52);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxSympathetic_gather(u_fxSympathetic* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin0[i * 4 + c] = src[i];
	}
}

static inline void u_fxSympathetic_scatter(u_fxSympathetic* p, i32 from, i32 count) {
}

tzpl_SErr u_fxSympathetic_init(u_fxSympathetic* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;
	static f32 z4[1] = {}; f32* in4 = z4; (void)in4;
	static f32 k8[8] = {1.0f, 1.125f, 1.25f, 1.3333333f, 1.5f, 1.6666667f, 1.875f, 2.0f};
	memcpy(p->c8, k8, 8 * sizeof(f32));

	// LOOP  0 [] Init 1
	p->v14 = (f32)(p->fs); // 1 Rate
	p->v20 = (0.06f * p->v14); // 5 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil(((0.06f * (f32)(p->fs)) + 4.0f)))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0[0] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[1] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[2] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[3] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[4] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[5] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[6] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[7] = (f32*)calloc(d0_size, sizeof(f32));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv4, 0xff, sizeof(p->pgv4));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxSympathetic_uninit(u_fxSympathetic* p) {
	free(p->d0[0]); p->d0[0] = nullptr;
	free(p->d0[1]); p->d0[1] = nullptr;
	free(p->d0[2]); p->d0[2] = nullptr;
	free(p->d0[3]); p->d0[3] = nullptr;
	free(p->d0[4]); p->d0[4] = nullptr;
	free(p->d0[5]); p->d0[5] = nullptr;
	free(p->d0[6]); p->d0[6] = nullptr;
	free(p->d0[7]); p->d0[7] = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_fxSympathetic_reset(u_fxSympathetic* p) {
	u_fxSympathetic_uninit(p);
	u_fxSympathetic_init(p);
	return tzpl_errNone;
}

void u_fxSympathetic_process(u_fxSympathetic* p, i32 off, i32 n) {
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
	u8 pgd4 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[4].isConst[c];
		u32 v = p->ins[4].version[c];
		u8 d = !k ? 2 : (v != p->pgv4[c] ? 1 : 0);
		if (d > pgd4) pgd4 = d;
		p->pgv4[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd3});
	u8 pg2 = std::max<u8>({p->pg_first, pgd2});
	u8 pg3 = std::max<u8>({p->pg_first, pgd2, pgd1});
	u8 pg4 = std::max<u8>({p->pg_first, pgd4});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin0[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv10 = p->bk10;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv10 = r_bv10[(bi) * pgS0];

		// LOOP  1 [] Block 1
		bv10 = std::max(in1[0], 20.0f); // 3 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv10 = p->bk10;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv10 = r_bv10[(bi) * pgS0];

		// LOOP  1 [] Block 1
		bv10 = std::max(in1[0], 20.0f); // 3 Rate

	}
	if (pg0 == 2) {
	f32* __restrict r_bv10 = p->bk10;
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv23 = p->bk23;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv10 = r_bv10[(bi) * pgS0];
		f32* bv11 = r_bv11 + (bi) * pgS0 * 8;
		f32* bv23 = r_bv23 + (bi) * pgS0 * 8;

		// LOOP  2 [0 1] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv11[i]) = ((f32x4)(bv10) * *(f32x4*)(&p->c8[i])); // 4 Rate
			*(f32x4*)(&bv23[i]) = min(max(((f32x4)(p->v14) / *(f32x4*)(&bv11[i])), (f32x4)(2.0f)), (f32x4)(p->v20)); // 6 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_bv10 = p->bk10;
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv23 = p->bk23;
		f32& bv10 = r_bv10[(bi) * pgS0];
		f32* bv11 = r_bv11 + (bi) * pgS0 * 8;
		f32* bv23 = r_bv23 + (bi) * pgS0 * 8;

		// LOOP  2 [0 1] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv11[i]) = ((f32x4)(bv10) * *(f32x4*)(&p->c8[i])); // 4 Rate
			*(f32x4*)(&bv23[i]) = min(max(((f32x4)(p->v14) / *(f32x4*)(&bv11[i])), (f32x4)(2.0f)), (f32x4)(p->v20)); // 6 Rate
		}

	}
	if (pg3 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv37 = p->bk37;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32* bv11 = r_bv11 + (bi) * pgS0 * 8;
		f32* bv37 = r_bv37 + (bi) * pgS3 * 8;

		// LOOP  8 [2 7] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv37[i]) = pow((f32x4)(0.001f), ((f32x4)(1.0f) / ((f32x4)(in2[0]) * *(f32x4*)(&bv11[i])))); // 16 Rate
		}

		}
	} else if (pg3 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv37 = p->bk37;
		f32* in2 = r_in2 + (bi) * 1;
		f32* bv11 = r_bv11 + (bi) * pgS0 * 8;
		f32* bv37 = r_bv37 + (bi) * pgS3 * 8;

		// LOOP  8 [2 7] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv37[i]) = pow((f32x4)(0.001f), ((f32x4)(1.0f) / ((f32x4)(in2[0]) * *(f32x4*)(&bv11[i])))); // 16 Rate
		}

	}
	{
	alignas(32) f32 l_d1[8]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_v52 = p->bt52;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 4;
		f32* in3 = r_in3 + (bi) * 1;
		f32* bv23 = r_bv23 + (bi) * pgS0 * 8;
		f32* bv37 = r_bv37 + (bi) * pgS3 * 8;
		f32& v52 = r_v52[bi];

		// LOOP  3 [2 4] Audio 8
	f32 v30[8];
	f32 v41[8];

		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&v30[i]) = [&]() -> f32x4 { auto _off = *(f32x4*)(&bv23[i]); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[(i + 1)][(p->d0_wrpos - _di1) & p->d0_mask], p->d0[(i + 2)][(p->d0_wrpos - _di2) & p->d0_mask], p->d0[(i + 3)][(p->d0_wrpos - _di3) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[(i + 1)][(p->d0_wrpos - _di1 - 1) & p->d0_mask], p->d0[(i + 2)][(p->d0_wrpos - _di2 - 1) & p->d0_mask], p->d0[(i + 3)][(p->d0_wrpos - _di3 - 1) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_linear(_s0, _s1, _frac); if (p->d0_wrpos < _di0 + 1) _r[0] = 0; if (p->d0_wrpos < _di1 + 1) _r[1] = 0; if (p->d0_wrpos < _di2 + 1) _r[2] = 0; if (p->d0_wrpos < _di3 + 1) _r[3] = 0; return _r; }(); // 7 Temp
			*(f32x4*)(&v41[i]) = (*(f32x4*)(&v30[i]) + ((f32x4)(in3[0]) * (*(f32x4*)(&l_d1[i]) - *(f32x4*)(&v30[i])))); // 10 FanOut
			*(f32x4*)(&l_d1[i]) = *(f32x4*)(&v41[i]); // 11 DelayWrite
		}


		// LOOP  5 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
		}


		// LOOP  6 [3 5] Audio 1
		f32 v5 = reduce_rows<2, 1>(0, in0, [](f32 z, f32 x){ return (z + x); }); // 13 SeparateLoop
		f32 v7 = (v5 * 0.7f); // 14 Broadcast
		f32 v46 = reduce_rows<8, 1>(0, v30, [](f32 z, f32 x){ return (z + x); }); // 19 SeparateLoop
		v52 = (v7 + ((v46 * 0.35f) - v7)); // 20 Temp


		// LOOP  9 [3 6 8] Audio 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			f32x4 _dw0 = ((f32x4)(v7) + (*(f32x4*)(&bv37[i]) * *(f32x4*)(&v41[i]))); // 17 DelayWrite
			p->d0[i][p->d0_wrpos & p->d0_mask] = _dw0[0];
			p->d0[(i + 1)][p->d0_wrpos & p->d0_mask] = _dw0[1];
			p->d0[(i + 2)][p->d0_wrpos & p->d0_mask] = _dw0[2];
			p->d0[(i + 3)][p->d0_wrpos & p->d0_mask] = _dw0[3];
		}

		++p->d0_wrpos;
	}
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in4 = (f32*)p->ins[4].chans[0];
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v52 = p->bt52;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 4;
		f32* in4 = r_in4 + (bi) * 1;
		f32& v52 = r_v52[bi];

		// LOOP 11 [6] Audio 2
	f32 v53[2];

		v53[0] = v52;
		v53[1] = v52;

		// LOOP 12 [5 10 11] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (in0[i] + (in4[0] * (v53[i] - in0[i]))); // 22 Sink outlet
		}

	}
	}
	u_fxSympathetic_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxSympathetic_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxSympathetic_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxSympathetic_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxSympathetic_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxSympathetic_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxSympathetic_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxSympathetic_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxSympathetic";
	def.funs = u_fxSympathetic_funs;
	def.num_ins = 5;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"root", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {30.0, 400.0, 110.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"decay", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.5, 12.0, 4.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"damp", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 0.9, 0.6, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"mix", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.25, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxSympathetic = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
