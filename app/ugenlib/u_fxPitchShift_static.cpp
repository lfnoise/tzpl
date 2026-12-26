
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

extern tzpl_SynthFuns u_fxPitchShift_funs;

typedef struct u_fxPitchShift {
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
	f32 v40;
	f64 v26;

	// block buffers (maxBlock rows)
	f64* rc0_x;
	f64* rc0_a;
	f64* rc0_b;
	f64* rc0_w;
	f64* bk27;
	f64* bt23;
	f32* bt43;
	f32* bt49;
	f32* bt45;
	f32* bt51;

	// delays
	f32 *d0[2];
	f64 d1;

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv2[1];
	u8 pg_first;

} u_fxPitchShift;

u_fxPitchShift* u_fxPitchShift_alloc(int32_t maxBlock) {
	u_fxPitchShift* p = (u_fxPitchShift*)calloc(1, sizeof(u_fxPitchShift));
	p->funs = u_fxPitchShift_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk27 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt23 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt43 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt49 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt45 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt51 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	return p;
}

tzpl_SErr u_fxPitchShift_free(u_fxPitchShift* p) {
	tzpl_SErr u_fxPitchShift_uninit(u_fxPitchShift* p);
	u_fxPitchShift_uninit(p);
	free(p->bk27);
	free(p->bt23);
	free(p->bt43);
	free(p->bt49);
	free(p->bt45);
	free(p->bt51);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxPitchShift_gather(u_fxPitchShift* p, i32 from, i32 count) {
}

static inline void u_fxPitchShift_scatter(u_fxPitchShift* p, i32 from, i32 count) {
}

tzpl_SErr u_fxPitchShift_init(u_fxPitchShift* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;

	// LOOP  0 [] Init 1
	f32 v3 = (f32)(p->fs); // 1 FanOut
	p->v40 = (0.1f * v3); // 4 Rate
	p->v26 = f64((f32)(p->sd)); // 13 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil(((0.1f * (f32)(p->fs)) + 8.0f)))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0[0] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[1] = (f32*)calloc(d0_size, sizeof(f32));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxPitchShift_uninit(u_fxPitchShift* p) {
	free(p->d0[0]); p->d0[0] = nullptr;
	free(p->d0[1]); p->d0[1] = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_fxPitchShift_reset(u_fxPitchShift* p) {
	u_fxPitchShift_uninit(p);
	u_fxPitchShift_init(p);
	return tzpl_errNone;
}

void u_fxPitchShift_process(u_fxPitchShift* p, i32 off, i32 n) {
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
	if (pg0 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f64* __restrict r_bv27 = p->bk27;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv27 = r_bv27[(bi) * pgS0];

		// LOOP  5 [0] Block 1
		bv27 = (f64((10.0f * (1.0f - std::exp2((0.083333336f * in1[0]))))) * p->v26); // 14 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f64* __restrict r_bv27 = p->bk27;
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv27 = r_bv27[(bi) * pgS0];

		// LOOP  5 [0] Block 1
		bv27 = (f64((10.0f * (1.0f - std::exp2((0.083333336f * in1[0]))))) * p->v26); // 14 Rate

	}
	{ // recurrence 0: block form (scan+wrap)
	f64* __restrict r_x = p->rc0_x;
	f64* __restrict r_a = p->rc0_a;
	f64* __restrict r_b = p->rc0_b;
	f64* __restrict r_w = p->rc0_w + 1;
	{
	f64* __restrict r_bv27 = p->bk27;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv27 = r_bv27[(bi) * pgS0];
		r_x[bi] = bv27;
	}
	}
	f64 s = p->d1;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv27 = p->bk27;
	f64* __restrict r_v23 = p->bt23;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv27 = r_bv27[(bi) * pgS0];
		f64& v23 = r_v23[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  1 [5] Audio 1
		v23 = rv; // 2 FanOut
		f64 v28 = (v23 + bv27); // 15 FanOut

	}
	}
	p->d1 = s;
	}
	{
	auto const l_v40 = p->v40;
	f64* __restrict r_v23 = p->bt23;
	f32* __restrict r_v43 = p->bt43;
	f32* __restrict r_v49 = p->bt49;
	f32* __restrict r_v45 = p->bt45;
	f32* __restrict r_v51 = p->bt51;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f64* v23 = r_v23 + (bi);
		f32* v43 = r_v43 + (bi);
		f32* v49 = r_v49 + (bi);
		f32* v45 = r_v45 + (bi);
		f32* v51 = r_v51 + (bi);

		// LOOP  2 [0 1] Audio 1
		f32x4 v33 = convert<f32>(*(f64x4u*)(v23)); // 3 FanOut
		*(f32x4u*)(v43) = ((f32x4)(2.0f) + (v33 * (f32x4)(l_v40))); // 5 Broadcast
		f32x4 v35 = (v33 + (f32x4)(0.5f)); // 6 FanOut
		f32x4 v37 = (v35 - floor(v35)); // 7 FanOut
		*(f32x4u*)(v49) = ((f32x4)(2.0f) + (v37 * (f32x4)(l_v40))); // 8 Broadcast
		*(f32x4u*)(v45) = sinpi(v33); // 18 Broadcast
		*(f32x4u*)(v51) = sinpi(v37); // 19 Broadcast

	}
	for (; bi < off + n; ++bi) {
		f64& v23 = r_v23[bi];
		f32& v43 = r_v43[bi];
		f32& v49 = r_v49[bi];
		f32& v45 = r_v45[bi];
		f32& v51 = r_v51[bi];

		// LOOP  2 [0 1] Audio 1
		f32 v33 = f32(v23); // 3 FanOut
		v43 = (2.0f + (v33 * l_v40)); // 5 Broadcast
		f32 v35 = (v33 + 0.5f); // 6 FanOut
		f32 v37 = (v35 - std::floor(v35)); // 7 FanOut
		v49 = (2.0f + (v37 * l_v40)); // 8 Broadcast
		v45 = tzpl_sinpi(v33); // 18 Broadcast
		v51 = tzpl_sinpi(v37); // 19 Broadcast

	}
	}
	{
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v43 = p->bt43;
	f32* __restrict r_v49 = p->bt49;
	f32* __restrict r_v45 = p->bt45;
	f32* __restrict r_v51 = p->bt51;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& v43 = r_v43[bi];
		f32& v49 = r_v49[bi];
		f32& v45 = r_v45[bi];
		f32& v51 = r_v51[bi];

		// LOOP  3 [2 4] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (r_in0[i][bi] + (in2[0] * (((tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, v43) * v45) + (tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, v49) * v51)) - r_in0[i][bi]))); // 20 Sink outlet
			p->d0[i][p->d0_wrpos & p->d0_mask] = r_in0[i][bi]; // 11
		}

		++p->d0_wrpos;
	}
	}
	}
	u_fxPitchShift_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxPitchShift_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxPitchShift_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxPitchShift_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxPitchShift_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxPitchShift_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxPitchShift_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxPitchShift_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxPitchShift";
	def.funs = u_fxPitchShift_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"semitones", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {-24.0, 24.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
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


extern "C" const tzpl_StaticPlugin tzplp_u_fxPitchShift = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
