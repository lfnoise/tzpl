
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

// ---- variant 0: u_ksPluck(8)
namespace tzplv_u_ksPluck_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_ksPluck_v0_funs;

typedef struct u_ksPluck_v0 {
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
	f32* bin3;

	// block buffers (maxBlock rows)
	f32* bt65;

	RandState1 voice_rgen1[8];
	f32 voice_v5[8];
	f32 voice_v8[8];
	f32 voice_v14[8];
	f32 voice_v32[8];
	f32 voice_v19[8];
	f32 voice_v3[8];
	f32 voice_v40[8];
	f32 voice_v46[8];
	f32 voice_v52[8];
	f32 voice_v4[8];
	// per-voice delays (SoA)
	f32 voice_d0[8];
	f32 voice_d1[8];
	f32 voice_d2[8];
	f32* voice_d3[8];
	f32 voice_d4[8];

	u64 voice_d0_mask[8];
	u64 voice_d1_mask[8];
	u64 voice_d2_mask[8];
	u64 voice_d3_wrpos[8];
	u64 voice_d3_mask[8];
	u64 voice_d4_mask[8];

	// idle voices: skipped until their next note
	u8 vidle[8];
	i64 vsilent[8];
	f32 vdone[8];

	// parameter groups: cached source versions
	u32 pgv0[1];
	u32 pgv2[1];
	u32 pgv1[1];
	u32 pgv3[24];
	u8 pg_first;
	u8 pg_vforce[8];

} u_ksPluck_v0;

u_ksPluck_v0* u_ksPluck_v0_alloc(int32_t maxBlock) {
	u_ksPluck_v0* p = (u_ksPluck_v0*)calloc(1, sizeof(u_ksPluck_v0));
	p->funs = u_ksPluck_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin3 = (f32*)calloc((size_t)maxBlock * 24, sizeof(f32));
	p->bt65 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	return p;
}

tzpl_SErr u_ksPluck_v0_free(u_ksPluck_v0* p) {
	tzpl_SErr u_ksPluck_v0_uninit(u_ksPluck_v0* p);
	u_ksPluck_v0_uninit(p);
	free(p->bin3);
	free(p->bt65);
	free(p);
	return tzpl_errNone;
}

static inline void u_ksPluck_v0_gather(u_ksPluck_v0* p, i32 from, i32 count) {
	for (int c = 0; c < 24; ++c) {
		const f32* src = (const f32*)p->ins[3].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin3[i * 24 + c] = src[i];
	}
}

static inline void u_ksPluck_v0_scatter(u_ksPluck_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_ksPluck_v0_init(u_ksPluck_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	f32* in3 = p->bin3; (void)in3;
	for (int v = 0; v < 8; ++v) {
		arc4seedrand(p->voice_rgen1[v]);
	}

	// LOOP  3 [] Init 1
	// SIMD 4x (flat voice)
	for (usize i = 0; i < 8; i += 4) {
		*(f32x4*)(&p->voice_v14[i]) = (f32x4)((f32)(p->fs)); // 6 Rate
		*(f32x4*)(&p->voice_v32[i]) = pow((f32x4)(0.01f), ((f32x4)(2000.0f) / *(f32x4*)(&p->voice_v14[i]))); // 10 Rate
	}

	for (int v = 0; v < 8; ++v) p->voice_d3_wrpos[v] = 0;
	{
		u64 d3_size = nextPowerOfTwo(4+u64(ceil((0.05f * (f32)(p->fs)))));
		for (int v = 0; v < 8; ++v) {
			p->voice_d3_mask[v] = d3_size - 1;
			p->voice_d3[v] = (f32*)calloc(d3_size, sizeof(f32));
		}
	}
	memset(p->pgv0, 0xff, sizeof(p->pgv0));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	p->pg_first = 1;
	memset(p->pg_vforce, 1, sizeof(p->pg_vforce));
	return tzpl_errNone;
}

tzpl_SErr u_ksPluck_v0_uninit(u_ksPluck_v0* p) {
	for (int v = 0; v < 8; ++v) {
		free(p->voice_d3[v]); p->voice_d3[v] = nullptr;
	}
	return tzpl_errNone;
}

tzpl_SErr u_ksPluck_v0_reset(u_ksPluck_v0* p) {
	u_ksPluck_v0_uninit(p);
	u_ksPluck_v0_init(p);
	return tzpl_errNone;
}

void u_ksPluck_v0_process(u_ksPluck_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// idle voices (copied: resetVoice runs between calls)
	u8 vidle[8];
	std::memcpy(vidle, p->vidle, sizeof vidle);
	f32 vlive[8];
	for (int k = 0; k < 8; ++k) vlive[k] = vidle[k / 1] ? 0.0f : 1.0f;
	u8 vgoff[8];
	for (int v = 0; v < 8; ++v) vgoff[v] = p->ins[3].isConst[v * 3] && ((const f32*)p->ins[3].chans[v * 3])[off + n - 1] <= 0.0f;
	bool vtrack = false;
	for (int v = 0; v < 8; ++v) vtrack |= vgoff[v] && !vidle[v];
	f32 vpeak[8] = {};
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd0 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[0].isConst[c];
		u32 v = p->ins[0].version[c];
		u8 d = !k ? 2 : (v != p->pgv0[c] ? 1 : 0);
		if (d > pgd0) pgd0 = d;
		p->pgv0[c] = k ? v : 0xffffffffu;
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
	u8 pgd3[24];
	u8 pgd3_any = 0;
	for (int c = 0; c < 24; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		pgd3[c] = d;
		if (d > pgd3_any) pgd3_any = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pg0[8];
	u8 pg0_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, p->pg_vforce[v]});
		m = std::max(m, pgd3[v * 3 + 0]);
		pg0[v] = m;
		if (m > pg0_any) pg0_any = m;
	}
	u8 pg1 = std::max<u8>({p->pg_first, pgd0});
	u8 pg2[8];
	u8 pg2_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd0, p->pg_vforce[v]});
		pg2[v] = m;
		if (m > pg2_any) pg2_any = m;
	}
	u8 pg3[8];
	u8 pg3_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, p->pg_vforce[v]});
		m = std::max(m, pgd3[v * 3 + 1]);
		pg3[v] = m;
		if (m > pg3_any) pg3_any = m;
	}
	u8 pg4 = std::max<u8>({p->pg_first, pgd2});
	u8 pg5 = std::max<u8>({p->pg_first, pgd1});
	u8 pg6[8];
	u8 pg6_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd1, p->pg_vforce[v]});
		m = std::max(m, pgd3[v * 3 + 1]);
		pg6[v] = m;
		if (m > pg6_any) pg6_any = m;
	}
	u8 pg7[8];
	u8 pg7_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, p->pg_vforce[v]});
		m = std::max(m, pgd3[v * 3 + 2]);
		pg7[v] = m;
		if (m > pg7_any) pg7_any = m;
	}
	i32 pgS1 = pg1 == 2;
	i32 pgS4 = pg4 == 2;
	i32 pgS5 = pg5 == 2;
	if (p->pg_first || pgd3_any) for (int c = 0; c < 24; ++c) {
		const f32* src = (const f32*)p->ins[3].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin3[i * 24 + c] = src[i];
	}
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_v65 = p->bt65;
	for (usize G = 0; G < 8; G += 4) {
		if (all_idle<4>(&vidle[G])) {
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* v65 = r_v65 + (bi) * 8;
			for (usize k = G * 1; k < G * 1 + 4; ++k) v65[k] = 0;
		}
		continue;
		}
		const i64 o_v5 = i64(G) * i64(sizeof(p->voice_v5) / sizeof(p->voice_v5[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v5[0])> l_voice_v5[4 * (sizeof(p->voice_v5) / sizeof(p->voice_v5[0]) / 8)];
		std::memcpy(l_voice_v5, &p->voice_v5[o_v5], sizeof l_voice_v5);
		const i64 o_v8 = i64(G) * i64(sizeof(p->voice_v8) / sizeof(p->voice_v8[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v8[0])> l_voice_v8[4 * (sizeof(p->voice_v8) / sizeof(p->voice_v8[0]) / 8)];
		std::memcpy(l_voice_v8, &p->voice_v8[o_v8], sizeof l_voice_v8);
		const i64 o_v19 = i64(G) * i64(sizeof(p->voice_v19) / sizeof(p->voice_v19[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v19[0])> l_voice_v19[4 * (sizeof(p->voice_v19) / sizeof(p->voice_v19[0]) / 8)];
		std::memcpy(l_voice_v19, &p->voice_v19[o_v19], sizeof l_voice_v19);
		const i64 o_v14 = i64(G) * i64(sizeof(p->voice_v14) / sizeof(p->voice_v14[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v14[0])> l_voice_v14[4 * (sizeof(p->voice_v14) / sizeof(p->voice_v14[0]) / 8)];
		std::memcpy(l_voice_v14, &p->voice_v14[o_v14], sizeof l_voice_v14);
		const i64 o_v3 = i64(G) * i64(sizeof(p->voice_v3) / sizeof(p->voice_v3[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v3[0])> l_voice_v3[4 * (sizeof(p->voice_v3) / sizeof(p->voice_v3[0]) / 8)];
		std::memcpy(l_voice_v3, &p->voice_v3[o_v3], sizeof l_voice_v3);
		const i64 o_v40 = i64(G) * i64(sizeof(p->voice_v40) / sizeof(p->voice_v40[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v40[0])> l_voice_v40[4 * (sizeof(p->voice_v40) / sizeof(p->voice_v40[0]) / 8)];
		std::memcpy(l_voice_v40, &p->voice_v40[o_v40], sizeof l_voice_v40);
		const i64 o_v46 = i64(G) * i64(sizeof(p->voice_v46) / sizeof(p->voice_v46[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v46[0])> l_voice_v46[4 * (sizeof(p->voice_v46) / sizeof(p->voice_v46[0]) / 8)];
		std::memcpy(l_voice_v46, &p->voice_v46[o_v46], sizeof l_voice_v46);
		const i64 o_v52 = i64(G) * i64(sizeof(p->voice_v52) / sizeof(p->voice_v52[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v52[0])> l_voice_v52[4 * (sizeof(p->voice_v52) / sizeof(p->voice_v52[0]) / 8)];
		std::memcpy(l_voice_v52, &p->voice_v52[o_v52], sizeof l_voice_v52);
		const i64 o_v4 = i64(G) * i64(sizeof(p->voice_v4) / sizeof(p->voice_v4[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v4[0])> l_voice_v4[4 * (sizeof(p->voice_v4) / sizeof(p->voice_v4[0]) / 8)];
		std::memcpy(l_voice_v4, &p->voice_v4[o_v4], sizeof l_voice_v4);
		const i64 o_d0 = i64(G) * i64(sizeof(p->voice_d0) / sizeof(p->voice_d0[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_d0[0])> l_voice_d0[4 * (sizeof(p->voice_d0) / sizeof(p->voice_d0[0]) / 8)];
		std::memcpy(l_voice_d0, &p->voice_d0[o_d0], sizeof l_voice_d0);
		const i64 o_d1 = i64(G) * i64(sizeof(p->voice_d1) / sizeof(p->voice_d1[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_d1[0])> l_voice_d1[4 * (sizeof(p->voice_d1) / sizeof(p->voice_d1[0]) / 8)];
		std::memcpy(l_voice_d1, &p->voice_d1[o_d1], sizeof l_voice_d1);
		const i64 o_v32 = i64(G) * i64(sizeof(p->voice_v32) / sizeof(p->voice_v32[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v32[0])> l_voice_v32[4 * (sizeof(p->voice_v32) / sizeof(p->voice_v32[0]) / 8)];
		std::memcpy(l_voice_v32, &p->voice_v32[o_v32], sizeof l_voice_v32);
		const i64 o_d2 = i64(G) * i64(sizeof(p->voice_d2) / sizeof(p->voice_d2[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_d2[0])> l_voice_d2[4 * (sizeof(p->voice_d2) / sizeof(p->voice_d2[0]) / 8)];
		std::memcpy(l_voice_d2, &p->voice_d2[o_d2], sizeof l_voice_d2);
		const i64 o_d3 = i64(G) * i64(sizeof(p->voice_d3) / sizeof(p->voice_d3[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_d3[0])> l_voice_d3[4 * (sizeof(p->voice_d3) / sizeof(p->voice_d3[0]) / 8)];
		std::memcpy(l_voice_d3, &p->voice_d3[o_d3], sizeof l_voice_d3);
		const i64 o_d3_wrpos = i64(G) * i64(sizeof(p->voice_d3_wrpos) / sizeof(p->voice_d3_wrpos[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_d3_wrpos[0])> l_voice_d3_wrpos[4 * (sizeof(p->voice_d3_wrpos) / sizeof(p->voice_d3_wrpos[0]) / 8)];
		std::memcpy(l_voice_d3_wrpos, &p->voice_d3_wrpos[o_d3_wrpos], sizeof l_voice_d3_wrpos);
		const i64 o_d3_mask = i64(G) * i64(sizeof(p->voice_d3_mask) / sizeof(p->voice_d3_mask[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_d3_mask[0])> l_voice_d3_mask[4 * (sizeof(p->voice_d3_mask) / sizeof(p->voice_d3_mask[0]) / 8)];
		std::memcpy(l_voice_d3_mask, &p->voice_d3_mask[o_d3_mask], sizeof l_voice_d3_mask);
		const i64 o_d4 = i64(G) * i64(sizeof(p->voice_d4) / sizeof(p->voice_d4[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_d4[0])> l_voice_d4[4 * (sizeof(p->voice_d4) / sizeof(p->voice_d4[0]) / 8)];
		std::memcpy(l_voice_d4, &p->voice_d4[o_d4], sizeof l_voice_d4);
		const i64 o_rgen1 = i64(G) * i64(sizeof(p->voice_rgen1) / sizeof(p->voice_rgen1[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_rgen1[0])> l_voice_rgen1[4 * (sizeof(p->voice_rgen1) / sizeof(p->voice_rgen1[0]) / 8)];
		std::memcpy(l_voice_rgen1, &p->voice_rgen1[o_rgen1], sizeof l_voice_rgen1);
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in1 = r_in1 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32* in3 = r_in3 + (bi) * 24;
		f32* v65 = r_v65 + (bi) * 8;

			// LOOP 10 [1] Audio 8
			if (pg0_any == 2 || (pg0_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg0[vi] == 2 || (pg0[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  0 [] Block 1
				{ int i = vi;
					l_voice_v5[(i) - o_v5] = in3[(i) * 3 + 0]; // 1 Input
					l_voice_v8[(i) - o_v8] = (l_voice_v5[(i) - o_v5] > 0.0f); // 3 Rate
				}

			}
			if (pg2_any == 2 || (pg2_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg2[vi] == 2 || (pg2[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  4 [2 3] Block 1
				{ int i = vi;
					l_voice_v19[(i) - o_v19] = std::pow(0.01f, (1.0f / (in0[0] * l_voice_v14[(i) - o_v14]))); // 7 Rate
				}

			}
			if (pg3_any == 2 || (pg3_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg3[vi] == 2 || (pg3[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  5 [3] Block 1
				{ int i = vi;
					l_voice_v3[(i) - o_v3] = in3[(i) * 3 + 1]; // 13 Input
					l_voice_v40[(i) - o_v40] = std::max(l_voice_v3[(i) - o_v3], 20.0f); // 14 Rate
					l_voice_v46[(i) - o_v46] = (l_voice_v14[(i) - o_v14] / l_voice_v40[(i) - o_v40]); // 15 Rate
				}

			}
			if (pg6_any == 2 || (pg6_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg6[vi] == 2 || (pg6[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  8 [5 7] Block 1
				{ int i = vi;
					l_voice_v52[(i) - o_v52] = std::pow(0.001f, (1.0f / (l_voice_v40[(i) - o_v40] * in1[0]))); // 22 Rate
				}

			}
			if (pg7_any == 2 || (pg7_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg7[vi] == 2 || (pg7[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  9 [] Block 1
				{ int i = vi;
					l_voice_v4[(i) - o_v4] = in3[(i) * 3 + 2]; // 24 Input
				}

			}
			
			// LOOP  1 [0 3 4 5 6 8 9] Audio 1
			// SIMD 4x (flat voice)
			{ const usize i = G;
				if (all_idle<4>(&vidle[i])) { *(f32x4*)(&v65[i]) = f32x4(0); continue; }
				f32x4 v13 = min(*(f32x4*)(&l_voice_v8[(i) - o_v8]), cmp01<f32>(*(f32x4*)(&l_voice_d0[(i) - o_d0]) <= (f32x4)(0.0f))); // 4 FanOut
				*(f32x4*)(&l_voice_d0[(i) - o_d0]) = *(f32x4*)(&l_voice_v5[(i) - o_v5]); // 2 DelayWrite
				f32x4 v22 = (v13 + (*(f32x4*)(&l_voice_v19[(i) - o_v19]) * *(f32x4*)(&l_voice_d1[(i) - o_d1]))); // 8 FanOut
				*(f32x4*)(&l_voice_d1[(i) - o_d1]) = v22; // 9 DelayWrite
				f32x4 v35 = (v13 + (*(f32x4*)(&l_voice_v32[(i) - o_v32]) * *(f32x4*)(&l_voice_d2[(i) - o_d2]))); // 11 FanOut
				*(f32x4*)(&l_voice_d2[(i) - o_d2]) = v35; // 12 DelayWrite
				f32x4 v47 = [&]() -> f32x4 { auto _off = *(f32x4*)(&l_voice_v46[(i) - o_v46]); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{l_voice_d3[(i) - o_d3][(l_voice_d3_wrpos[(i) - o_d3_wrpos] - _di0 + 1) & l_voice_d3_mask[(i) - o_d3_mask]], l_voice_d3[((i + 1)) - o_d3][(l_voice_d3_wrpos[((i + 1)) - o_d3_wrpos] - _di1 + 1) & l_voice_d3_mask[((i + 1)) - o_d3_mask]], l_voice_d3[((i + 2)) - o_d3][(l_voice_d3_wrpos[((i + 2)) - o_d3_wrpos] - _di2 + 1) & l_voice_d3_mask[((i + 2)) - o_d3_mask]], l_voice_d3[((i + 3)) - o_d3][(l_voice_d3_wrpos[((i + 3)) - o_d3_wrpos] - _di3 + 1) & l_voice_d3_mask[((i + 3)) - o_d3_mask]]}; f32x4 _s1 = f32x4{l_voice_d3[(i) - o_d3][(l_voice_d3_wrpos[(i) - o_d3_wrpos] - _di0) & l_voice_d3_mask[(i) - o_d3_mask]], l_voice_d3[((i + 1)) - o_d3][(l_voice_d3_wrpos[((i + 1)) - o_d3_wrpos] - _di1) & l_voice_d3_mask[((i + 1)) - o_d3_mask]], l_voice_d3[((i + 2)) - o_d3][(l_voice_d3_wrpos[((i + 2)) - o_d3_wrpos] - _di2) & l_voice_d3_mask[((i + 2)) - o_d3_mask]], l_voice_d3[((i + 3)) - o_d3][(l_voice_d3_wrpos[((i + 3)) - o_d3_wrpos] - _di3) & l_voice_d3_mask[((i + 3)) - o_d3_mask]]}; f32x4 _s2 = f32x4{l_voice_d3[(i) - o_d3][(l_voice_d3_wrpos[(i) - o_d3_wrpos] - _di0 - 1) & l_voice_d3_mask[(i) - o_d3_mask]], l_voice_d3[((i + 1)) - o_d3][(l_voice_d3_wrpos[((i + 1)) - o_d3_wrpos] - _di1 - 1) & l_voice_d3_mask[((i + 1)) - o_d3_mask]], l_voice_d3[((i + 2)) - o_d3][(l_voice_d3_wrpos[((i + 2)) - o_d3_wrpos] - _di2 - 1) & l_voice_d3_mask[((i + 2)) - o_d3_mask]], l_voice_d3[((i + 3)) - o_d3][(l_voice_d3_wrpos[((i + 3)) - o_d3_wrpos] - _di3 - 1) & l_voice_d3_mask[((i + 3)) - o_d3_mask]]}; f32x4 _s3 = f32x4{l_voice_d3[(i) - o_d3][(l_voice_d3_wrpos[(i) - o_d3_wrpos] - _di0 - 2) & l_voice_d3_mask[(i) - o_d3_mask]], l_voice_d3[((i + 1)) - o_d3][(l_voice_d3_wrpos[((i + 1)) - o_d3_wrpos] - _di1 - 2) & l_voice_d3_mask[((i + 1)) - o_d3_mask]], l_voice_d3[((i + 2)) - o_d3][(l_voice_d3_wrpos[((i + 2)) - o_d3_wrpos] - _di2 - 2) & l_voice_d3_mask[((i + 2)) - o_d3_mask]], l_voice_d3[((i + 3)) - o_d3][(l_voice_d3_wrpos[((i + 3)) - o_d3_wrpos] - _di3 - 2) & l_voice_d3_mask[((i + 3)) - o_d3_mask]]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (l_voice_d3_wrpos[(i) - o_d3_wrpos] < _di0 + 2) _r[0] = 0; if (l_voice_d3_wrpos[((i + 1)) - o_d3_wrpos] < _di1 + 2) _r[1] = 0; if (l_voice_d3_wrpos[((i + 2)) - o_d3_wrpos] < _di2 + 2) _r[2] = 0; if (l_voice_d3_wrpos[((i + 3)) - o_d3_wrpos] < _di3 + 2) _r[3] = 0; return _r; }(); // 16 FanOut
				f32x4 v56 = (v47 + ((f32x4)(in2[0]) * (*(f32x4*)(&l_voice_d4[(i) - o_d4]) - v47))); // 19 FanOut
				*(f32x4*)(&l_voice_d4[(i) - o_d4]) = v56; // 20 DelayWrite
				f32x4 _dw3 = ((f32x4{birandf(l_voice_rgen1[(i) - o_rgen1]), birandf(l_voice_rgen1[((i + 1)) - o_rgen1]), birandf(l_voice_rgen1[((i + 2)) - o_rgen1]), birandf(l_voice_rgen1[((i + 3)) - o_rgen1])} * (v22 - v35)) + (v56 * *(f32x4*)(&l_voice_v52[(i) - o_v52]))); // 23 DelayWrite
				l_voice_d3[(i) - o_d3][l_voice_d3_wrpos[(i) - o_d3_wrpos] & l_voice_d3_mask[(i) - o_d3_mask]] = _dw3[0];
				l_voice_d3[((i + 1)) - o_d3][l_voice_d3_wrpos[((i + 1)) - o_d3_wrpos] & l_voice_d3_mask[((i + 1)) - o_d3_mask]] = _dw3[1];
				l_voice_d3[((i + 2)) - o_d3][l_voice_d3_wrpos[((i + 2)) - o_d3_wrpos] & l_voice_d3_mask[((i + 2)) - o_d3_mask]] = _dw3[2];
				l_voice_d3[((i + 3)) - o_d3][l_voice_d3_wrpos[((i + 3)) - o_d3_wrpos] & l_voice_d3_mask[((i + 3)) - o_d3_mask]] = _dw3[3];
				f32x4 v63 = ((v47 * *(f32x4*)(&l_voice_v4[(i) - o_v4])) * (f32x4)(1.6f)); // 25 Temp
				*(f32x4*)(&v65[i]) = live_peak(vtrack, &vlive[i], &vpeak[i], v63);
			}

			for (usize v = G; v < G + 4; ++v) ++l_voice_d3_wrpos[(v) - o_d3_wrpos];


		}
		std::memcpy(&p->voice_v5[o_v5], l_voice_v5, sizeof l_voice_v5);
		std::memcpy(&p->voice_v8[o_v8], l_voice_v8, sizeof l_voice_v8);
		std::memcpy(&p->voice_v19[o_v19], l_voice_v19, sizeof l_voice_v19);
		std::memcpy(&p->voice_v14[o_v14], l_voice_v14, sizeof l_voice_v14);
		std::memcpy(&p->voice_v3[o_v3], l_voice_v3, sizeof l_voice_v3);
		std::memcpy(&p->voice_v40[o_v40], l_voice_v40, sizeof l_voice_v40);
		std::memcpy(&p->voice_v46[o_v46], l_voice_v46, sizeof l_voice_v46);
		std::memcpy(&p->voice_v52[o_v52], l_voice_v52, sizeof l_voice_v52);
		std::memcpy(&p->voice_v4[o_v4], l_voice_v4, sizeof l_voice_v4);
		std::memcpy(&p->voice_d0[o_d0], l_voice_d0, sizeof l_voice_d0);
		std::memcpy(&p->voice_d1[o_d1], l_voice_d1, sizeof l_voice_d1);
		std::memcpy(&p->voice_v32[o_v32], l_voice_v32, sizeof l_voice_v32);
		std::memcpy(&p->voice_d2[o_d2], l_voice_d2, sizeof l_voice_d2);
		std::memcpy(&p->voice_d3[o_d3], l_voice_d3, sizeof l_voice_d3);
		std::memcpy(&p->voice_d3_wrpos[o_d3_wrpos], l_voice_d3_wrpos, sizeof l_voice_d3_wrpos);
		std::memcpy(&p->voice_d3_mask[o_d3_mask], l_voice_d3_mask, sizeof l_voice_d3_mask);
		std::memcpy(&p->voice_d4[o_d4], l_voice_d4, sizeof l_voice_d4);
		std::memcpy(&p->voice_rgen1[o_rgen1], l_voice_rgen1, sizeof l_voice_rgen1);
	}
	}
	{
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_v65 = p->bt65;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;
		f32* v65 = r_v65 + (bi) * 8;

		// LOOP 11 [10] Audio 1
		f32 v67 = reduce_rows<8, 1>(0, v65, [](f32 z, f32 x){ return (z + x); }); // 28 SeparateLoop
		out0[0] = v67; // 29 Sink outlet

	}
	}
	// idle voices: the gate is off, and the voice is done or has been silent long enough
	for (int v = 0; v < 8; ++v) {
		if (!vgoff[v]) {
			if (p->vidle[v]) p->pg_vforce[v] = 1;
			p->vidle[v] = 0; p->vsilent[v] = 0;
			continue;
		}
		if (p->vidle[v]) continue;
		f32 pk = 0.0f;
		for (int c = 0; c < 1; ++c) pk = std::max(pk, vpeak[v * 1 + c]);
		if (pk < 1e-6f) {
			p->vsilent[v] += n;
			if (p->vsilent[v] >= (i64)(0.2 * p->fs)) p->vidle[v] = 1;
		} else {
			p->vsilent[v] = 0;
		}
	}
	u_ksPluck_v0_scatter(p, off, n);
	p->pg_first = 0;
	memset(p->pg_vforce, 0, sizeof(p->pg_vforce));
}

tzpl_SErr u_ksPluck_v0_resetVoice(u_ksPluck_v0* p, i32 vi, i32 off) {
	if (vi < 0 || vi >= 8) return tzpl_errNoteNotFound;
	u_ksPluck_v0_gather(p, off, 1);
	f32* in0 = (f32*)p->ins[0].chans[0] + off;
	f32* in1 = (f32*)p->ins[1].chans[0] + off;
	f32* in2 = (f32*)p->ins[2].chans[0] + off;
	f32* in3 = p->bin3 + off * 24;
	p->pg_vforce[vi] = 1;
	p->vidle[vi] = 0; p->vsilent[vi] = 0; p->vdone[vi] = 0.0f;
	p->voice_v5[vi] = 0;
	p->voice_v8[vi] = 0;
	p->voice_v19[vi] = 0;
	p->voice_v3[vi] = 0;
	p->voice_v40[vi] = 0;
	p->voice_v46[vi] = 0;
	p->voice_v52[vi] = 0;
	p->voice_v4[vi] = 0;
	p->voice_d0[vi] = 0;
	p->voice_d1[vi] = 0;
	p->voice_d2[vi] = 0;
	p->voice_d3_wrpos[vi] = 0;
	p->voice_d4[vi] = 0;
	arc4seedrand(p->voice_rgen1[vi]);
	return tzpl_errNone;
}

tzpl_SynthFuns u_ksPluck_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_ksPluck_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_ksPluck_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_ksPluck_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_ksPluck_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_ksPluck_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_ksPluck_v0_process,
	.resetVoice = (tzpl_SErr (*)(tzpl_SynthData*, int32_t, int32_t))u_ksPluck_v0_resetVoice,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_ksPluck_v0";
	def.funs = u_ksPluck_v0_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"pluck", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 0.1, 0.008, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"decay", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.1, 12.0, 3.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"damp", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 0.95, 0.35, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"notes", {{{1, 1, 8, 3}, 2}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	def.voiced = 1;
	def.maxVoices = 8;
	static const float noteDefaults[] = {0.0f, 440.0f, 0.5f};
	def.noteDefaults = noteDefaults;
	return def;
}


tzpl_TagList loadTags() {
	static const char* tags[] = {"note"};
	tzpl_TagList list;
	list.num_tags = 1;
	list.tags = tags;
	return list;
}


tzpl_NoteParamDefList loadNoteParamDefs() {
	static const tzpl_NoteParamDef params[] = {
		{"gate", 0, 1, {0.0, 1.0, 0.0, 0.0, tzpl_cwLinear, tzpl_ckContinuous}, 0},
		{"freq", 1, 1, {20.0, 12000.0, 440.0, 0.0, (tzpl_ControlWarp)2, tzpl_ckContinuous}, 0},
		{"amp", 2, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, tzpl_ckContinuous}, 0},
	};
	tzpl_NoteParamDefList list = {3, params};
	return list;
}




} // namespace tzplv_u_ksPluck_0

// ---- the general body: any other arguments
namespace tzplv_u_ksPluck_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_ksPluck_g_funs;

typedef struct u_ksPluck_g {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	i32 nv, nvp; // voices: the host's, and rounded up to 4

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin3;

	// block buffers (maxBlock rows)
	f32* bt65;

	RandState1 (*voice_rgen1);
	f32 (*voice_v5);
	f32 (*voice_v8);
	f32 (*voice_v14);
	f32 (*voice_v32);
	f32 (*voice_v19);
	f32 (*voice_v3);
	f32 (*voice_v40);
	f32 (*voice_v46);
	f32 (*voice_v52);
	f32 (*voice_v4);
	// per-voice delays (SoA)
	f32 (*voice_d0);
	f32 (*voice_d1);
	f32 (*voice_d2);
	f32* (*voice_d3);
	f32 (*voice_d4);

	u64 (*voice_d0_mask);
	u64 (*voice_d1_mask);
	u64 (*voice_d2_mask);
	u64 (*voice_d3_wrpos);
	u64 (*voice_d3_mask);
	u64 (*voice_d4_mask);

	// idle voices: skipped until their next note
	u8 (*vidle);
	i64 (*vsilent);
	f32 (*vdone);

	// parameter groups: cached source versions
	u32 pgv0[1];
	u32 pgv2[1];
	u32 pgv1[1];
	u32 (*pgv3);
	u8 pg_first;
	u8 (*pg_vforce);

	// scratch: per-voice arrays local to a function
	u8* s_vidle;
	f32* s_vlive;
	u8* s_vgoff;
	f32* s_vpeak;
	u8* s_pgd3;
	u8* s_pg0;
	u8* s_pg2;
	u8* s_pg3;
	u8* s_pg6;
	u8* s_pg7;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // 3*voices
	i32 nd1, nd1p; // voices

} u_ksPluck_g;

static void u_ksPluck_g_release(u_ksPluck_g* p) {
	free(p->bin3);
	free(p->bt65);
	free(p->voice_rgen1);
	free(p->voice_v5);
	free(p->voice_v8);
	free(p->voice_v14);
	free(p->voice_v32);
	free(p->voice_v19);
	free(p->voice_v3);
	free(p->voice_v40);
	free(p->voice_v46);
	free(p->voice_v52);
	free(p->voice_v4);
	free(p->voice_d0);
	free(p->voice_d0_mask);
	free(p->voice_d1);
	free(p->voice_d1_mask);
	free(p->voice_d2);
	free(p->voice_d2_mask);
	free(p->voice_d3);
	free(p->voice_d3_wrpos);
	free(p->voice_d3_mask);
	free(p->voice_d4);
	free(p->voice_d4_mask);
	free(p->vidle);
	free(p->vsilent);
	free(p->vdone);
	free(p->pgv3);
	free(p->pg_vforce);
	free(p->s_vidle);
	free(p->s_vlive);
	free(p->s_vgoff);
	free(p->s_vpeak);
	free(p->s_pgd3);
	free(p->s_pg0);
	free(p->s_pg2);
	free(p->s_pg3);
	free(p->s_pg6);
	free(p->s_pg7);
	free(p);
}

u_ksPluck_g* u_ksPluck_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_ksPluck_g* p = (u_ksPluck_g*)calloc(1, sizeof(u_ksPluck_g));
	if (!p) return nullptr;
	p->funs = u_ksPluck_g_funs;
	p->nd0 = (i32)(3 * a[0]); p->nd0p = (p->nd0 + 3) & ~3; // 3*voices
	p->nd1 = (i32)(a[0]); p->nd1p = (p->nd1 + 3) & ~3; // voices
	p->nv = (i32)(a[0]); p->nvp = (p->nv + 3) & ~3; // voices: voices
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin3 = (f32*)calloc((size_t)maxBlock * (p->nvp * 3), sizeof(f32))) != nullptr;
	ok &= (p->bt65 = (f32*)calloc((size_t)maxBlock * (p->nvp * 1), sizeof(f32))) != nullptr;
	ok &= (p->voice_rgen1 = (decltype(p->voice_rgen1))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_rgen1))) != nullptr;
	ok &= (p->voice_v5 = (decltype(p->voice_v5))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v5))) != nullptr;
	ok &= (p->voice_v8 = (decltype(p->voice_v8))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v8))) != nullptr;
	ok &= (p->voice_v14 = (decltype(p->voice_v14))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v14))) != nullptr;
	ok &= (p->voice_v32 = (decltype(p->voice_v32))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v32))) != nullptr;
	ok &= (p->voice_v19 = (decltype(p->voice_v19))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v19))) != nullptr;
	ok &= (p->voice_v3 = (decltype(p->voice_v3))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v3))) != nullptr;
	ok &= (p->voice_v40 = (decltype(p->voice_v40))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v40))) != nullptr;
	ok &= (p->voice_v46 = (decltype(p->voice_v46))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v46))) != nullptr;
	ok &= (p->voice_v52 = (decltype(p->voice_v52))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v52))) != nullptr;
	ok &= (p->voice_v4 = (decltype(p->voice_v4))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v4))) != nullptr;
	ok &= (p->voice_d0 = (decltype(p->voice_d0))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d0))) != nullptr;
	ok &= (p->voice_d0_mask = (decltype(p->voice_d0_mask))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d0_mask))) != nullptr;
	ok &= (p->voice_d1 = (decltype(p->voice_d1))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d1))) != nullptr;
	ok &= (p->voice_d1_mask = (decltype(p->voice_d1_mask))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d1_mask))) != nullptr;
	ok &= (p->voice_d2 = (decltype(p->voice_d2))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d2))) != nullptr;
	ok &= (p->voice_d2_mask = (decltype(p->voice_d2_mask))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d2_mask))) != nullptr;
	ok &= (p->voice_d3 = (decltype(p->voice_d3))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d3))) != nullptr;
	ok &= (p->voice_d3_wrpos = (decltype(p->voice_d3_wrpos))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d3_wrpos))) != nullptr;
	ok &= (p->voice_d3_mask = (decltype(p->voice_d3_mask))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d3_mask))) != nullptr;
	ok &= (p->voice_d4 = (decltype(p->voice_d4))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d4))) != nullptr;
	ok &= (p->voice_d4_mask = (decltype(p->voice_d4_mask))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d4_mask))) != nullptr;
	ok &= (p->vidle = (decltype(p->vidle))voice_calloc((size_t)p->nvp * 1, sizeof(*p->vidle))) != nullptr;
	ok &= (p->vsilent = (decltype(p->vsilent))voice_calloc((size_t)p->nvp * 1, sizeof(*p->vsilent))) != nullptr;
	ok &= (p->vdone = (decltype(p->vdone))voice_calloc((size_t)p->nvp * 1, sizeof(*p->vdone))) != nullptr;
	ok &= (p->pgv3 = (decltype(p->pgv3))voice_calloc((size_t)p->nvp * 3, sizeof(*p->pgv3))) != nullptr;
	ok &= (p->pg_vforce = (decltype(p->pg_vforce))voice_calloc((size_t)p->nvp * 1, sizeof(*p->pg_vforce))) != nullptr;
	ok &= (p->s_vidle = (decltype(p->s_vidle))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_vidle))) != nullptr;
	ok &= (p->s_vlive = (decltype(p->s_vlive))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_vlive))) != nullptr;
	ok &= (p->s_vgoff = (decltype(p->s_vgoff))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_vgoff))) != nullptr;
	ok &= (p->s_vpeak = (decltype(p->s_vpeak))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_vpeak))) != nullptr;
	ok &= (p->s_pgd3 = (decltype(p->s_pgd3))voice_calloc((size_t)p->nvp * 3, sizeof(*p->s_pgd3))) != nullptr;
	ok &= (p->s_pg0 = (decltype(p->s_pg0))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg0))) != nullptr;
	ok &= (p->s_pg2 = (decltype(p->s_pg2))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg2))) != nullptr;
	ok &= (p->s_pg3 = (decltype(p->s_pg3))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg3))) != nullptr;
	ok &= (p->s_pg6 = (decltype(p->s_pg6))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg6))) != nullptr;
	ok &= (p->s_pg7 = (decltype(p->s_pg7))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg7))) != nullptr;
	if (!ok) { u_ksPluck_g_release(p); return nullptr; }
	// the padding voices are idle for good
	for (int v = p->nv; v < p->nvp; ++v) p->vidle[v] = 1;
	return p;
}

u_ksPluck_g* u_ksPluck_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {8};
	return u_ksPluck_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_ksPluck_g_free(u_ksPluck_g* p) {
	tzpl_SErr u_ksPluck_g_uninit(u_ksPluck_g* p);
	u_ksPluck_g_uninit(p);
	u_ksPluck_g_release(p);
	return tzpl_errNone;
}

static inline void u_ksPluck_g_gather(u_ksPluck_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, (p->nvp * 3), from, count, p->bin3);
}

static inline void u_ksPluck_g_scatter(u_ksPluck_g* p, i32 from, i32 count) {
}

tzpl_SErr u_ksPluck_g_init(u_ksPluck_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	f32* in3 = p->bin3; (void)in3;
	for (int v = 0; v < p->nvp; ++v) {
		arc4seedrand(p->voice_rgen1[v]);
	}

	// LOOP  3 [] Init 1
	// SIMD 4x (flat voice)
	for (usize i = 0; i < p->nvp; i += 4) {
		*(f32x4*)(&p->voice_v14[i]) = (f32x4)((f32)(p->fs)); // 6 Rate
		*(f32x4*)(&p->voice_v32[i]) = pow((f32x4)(0.01f), ((f32x4)(2000.0f) / *(f32x4*)(&p->voice_v14[i]))); // 10 Rate
	}

	for (int v = 0; v < p->nvp; ++v) p->voice_d3_wrpos[v] = 0;
	{
		u64 d3_size = nextPowerOfTwo(4+u64(ceil((0.05f * (f32)(p->fs)))));
		for (int v = 0; v < p->nvp; ++v) {
			p->voice_d3_mask[v] = d3_size - 1;
			p->voice_d3[v] = (f32*)calloc(d3_size, sizeof(f32));
		}
	}
	memset(p->pgv0, 0xff, sizeof(p->pgv0));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(u32) * (size_t)p->nvp * 3);
	p->pg_first = 1;
	memset(p->pg_vforce, 1, (size_t)p->nvp);
	return tzpl_errNone;
}

tzpl_SErr u_ksPluck_g_uninit(u_ksPluck_g* p) {
	for (int v = 0; v < p->nvp; ++v) {
		free(p->voice_d3[v]); p->voice_d3[v] = nullptr;
	}
	return tzpl_errNone;
}

tzpl_SErr u_ksPluck_g_reset(u_ksPluck_g* p) {
	u_ksPluck_g_uninit(p);
	u_ksPluck_g_init(p);
	return tzpl_errNone;
}

static inline void u_ksPluck_g_processVoices(u_ksPluck_g* p, i32 off, i32 n, const i32 h_nv, const i32 h_nvp,
		decltype(u_ksPluck_g::voice_d3_wrpos) const h_voice_d3_wrpos,
		decltype(u_ksPluck_g::voice_d3_mask) const h_voice_d3_mask,
		decltype(u_ksPluck_g::voice_rgen1) const h_voice_rgen1,
		decltype(u_ksPluck_g::voice_v14) const h_voice_v14,
		decltype(u_ksPluck_g::voice_v32) const h_voice_v32,
		decltype(u_ksPluck_g::voice_v19) const h_voice_v19,
		decltype(u_ksPluck_g::voice_v40) const h_voice_v40,
		decltype(u_ksPluck_g::voice_v46) const h_voice_v46,
		decltype(u_ksPluck_g::voice_v52) const h_voice_v52,
		decltype(u_ksPluck_g::pg_vforce) const h_pg_vforce,
		decltype(u_ksPluck_g::voice_v5) const h_voice_v5,
		decltype(u_ksPluck_g::voice_v8) const h_voice_v8,
		decltype(u_ksPluck_g::voice_v3) const h_voice_v3,
		decltype(u_ksPluck_g::voice_v4) const h_voice_v4,
		decltype(u_ksPluck_g::voice_d0) const h_voice_d0,
		decltype(u_ksPluck_g::voice_d1) const h_voice_d1,
		decltype(u_ksPluck_g::voice_d2) const h_voice_d2,
		decltype(u_ksPluck_g::voice_d3) const h_voice_d3,
		decltype(u_ksPluck_g::voice_d4) const h_voice_d4,
		decltype(u_ksPluck_g::vsilent) const h_vsilent,
		decltype(u_ksPluck_g::s_vidle) const h_s_vidle,
		decltype(u_ksPluck_g::s_vlive) const h_s_vlive,
		decltype(u_ksPluck_g::s_vgoff) const h_s_vgoff,
		decltype(u_ksPluck_g::s_vpeak) const h_s_vpeak,
		decltype(u_ksPluck_g::s_pgd3) const h_s_pgd3,
		decltype(u_ksPluck_g::vidle) const h_vidle,
		decltype(u_ksPluck_g::s_pg0) const h_s_pg0,
		decltype(u_ksPluck_g::s_pg2) const h_s_pg2,
		decltype(u_ksPluck_g::s_pg3) const h_s_pg3,
		decltype(u_ksPluck_g::s_pg6) const h_s_pg6,
		decltype(u_ksPluck_g::s_pg7) const h_s_pg7,
		decltype(u_ksPluck_g::pgv3) const h_pgv3) {
	(void)h_nv; (void)h_nvp;
	const i32 mb = p->maxBlock; (void)mb;
	// idle voices (copied: resetVoice runs between calls)
	u8* vidle = h_s_vidle;
	std::memcpy(vidle, h_vidle, (size_t)h_nvp);
	f32* vlive = h_s_vlive;
	for (int k = 0; k < h_nvp * 1; ++k) vlive[k] = vidle[k / 1] ? 0.0f : 1.0f;
	u8* vgoff = h_s_vgoff;
	for (int v = 0; v < h_nv; ++v) vgoff[v] = p->ins[3].isConst[v * 3] && ((const f32*)p->ins[3].chans[v * 3])[off + n - 1] <= 0.0f;
	bool vtrack = false;
	for (int v = 0; v < h_nv; ++v) vtrack |= vgoff[v] && !vidle[v];
	f32* vpeak = h_s_vpeak; std::memset(vpeak, 0, sizeof(f32) * (size_t)h_nvp * 1);
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd0 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[0].isConst[c];
		u32 v = p->ins[0].version[c];
		u8 d = !k ? 2 : (v != p->pgv0[c] ? 1 : 0);
		if (d > pgd0) pgd0 = d;
		p->pgv0[c] = k ? v : 0xffffffffu;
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
	u8* pgd3 = h_s_pgd3;
	u8 pgd3_any = 0;
	for (int c = 0; c < h_nv * 3; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != h_pgv3[c] ? 1 : 0);
		pgd3[c] = d;
		if (d > pgd3_any) pgd3_any = d;
		h_pgv3[c] = k ? v : 0xffffffffu;
	}
	u8* pg0 = h_s_pg0;
	u8 pg0_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, h_pg_vforce[v]});
		m = std::max(m, pgd3[v * 3 + 0]);
		pg0[v] = m;
		if (m > pg0_any) pg0_any = m;
	}
	u8 pg1 = std::max<u8>({p->pg_first, pgd0});
	u8* pg2 = h_s_pg2;
	u8 pg2_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd0, h_pg_vforce[v]});
		pg2[v] = m;
		if (m > pg2_any) pg2_any = m;
	}
	u8* pg3 = h_s_pg3;
	u8 pg3_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, h_pg_vforce[v]});
		m = std::max(m, pgd3[v * 3 + 1]);
		pg3[v] = m;
		if (m > pg3_any) pg3_any = m;
	}
	u8 pg4 = std::max<u8>({p->pg_first, pgd2});
	u8 pg5 = std::max<u8>({p->pg_first, pgd1});
	u8* pg6 = h_s_pg6;
	u8 pg6_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd1, h_pg_vforce[v]});
		m = std::max(m, pgd3[v * 3 + 1]);
		pg6[v] = m;
		if (m > pg6_any) pg6_any = m;
	}
	u8* pg7 = h_s_pg7;
	u8 pg7_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, h_pg_vforce[v]});
		m = std::max(m, pgd3[v * 3 + 2]);
		pg7[v] = m;
		if (m > pg7_any) pg7_any = m;
	}
	i32 pgS1 = pg1 == 2;
	i32 pgS4 = pg4 == 2;
	i32 pgS5 = pg5 == 2;
	if (p->pg_first || pgd3_any) tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, (h_nvp * 3), off, n, p->bin3);
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_v65 = p->bt65;
	for (usize G = 0; G < h_nvp; G += 4) {
		if (all_idle<4>(&vidle[G])) {
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* v65 = r_v65 + (bi) * (h_nvp * 1);
			for (usize k = G * 1; k < G * 1 + 4; ++k) v65[k] = 0;
		}
		continue;
		}
		const i64 o_v5 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v5[0])> l_voice_v5[4 * (1)];
		std::memcpy(l_voice_v5, &h_voice_v5[o_v5], sizeof l_voice_v5);
		const i64 o_v8 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v8[0])> l_voice_v8[4 * (1)];
		std::memcpy(l_voice_v8, &h_voice_v8[o_v8], sizeof l_voice_v8);
		const i64 o_v19 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v19[0])> l_voice_v19[4 * (1)];
		std::memcpy(l_voice_v19, &h_voice_v19[o_v19], sizeof l_voice_v19);
		const i64 o_v14 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v14[0])> l_voice_v14[4 * (1)];
		std::memcpy(l_voice_v14, &h_voice_v14[o_v14], sizeof l_voice_v14);
		const i64 o_v3 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v3[0])> l_voice_v3[4 * (1)];
		std::memcpy(l_voice_v3, &h_voice_v3[o_v3], sizeof l_voice_v3);
		const i64 o_v40 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v40[0])> l_voice_v40[4 * (1)];
		std::memcpy(l_voice_v40, &h_voice_v40[o_v40], sizeof l_voice_v40);
		const i64 o_v46 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v46[0])> l_voice_v46[4 * (1)];
		std::memcpy(l_voice_v46, &h_voice_v46[o_v46], sizeof l_voice_v46);
		const i64 o_v52 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v52[0])> l_voice_v52[4 * (1)];
		std::memcpy(l_voice_v52, &h_voice_v52[o_v52], sizeof l_voice_v52);
		const i64 o_v4 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v4[0])> l_voice_v4[4 * (1)];
		std::memcpy(l_voice_v4, &h_voice_v4[o_v4], sizeof l_voice_v4);
		const i64 o_d0 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_d0[0])> l_voice_d0[4 * (1)];
		std::memcpy(l_voice_d0, &h_voice_d0[o_d0], sizeof l_voice_d0);
		const i64 o_d1 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_d1[0])> l_voice_d1[4 * (1)];
		std::memcpy(l_voice_d1, &h_voice_d1[o_d1], sizeof l_voice_d1);
		const i64 o_v32 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v32[0])> l_voice_v32[4 * (1)];
		std::memcpy(l_voice_v32, &h_voice_v32[o_v32], sizeof l_voice_v32);
		const i64 o_d2 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_d2[0])> l_voice_d2[4 * (1)];
		std::memcpy(l_voice_d2, &h_voice_d2[o_d2], sizeof l_voice_d2);
		const i64 o_d3 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_d3[0])> l_voice_d3[4 * (1)];
		std::memcpy(l_voice_d3, &h_voice_d3[o_d3], sizeof l_voice_d3);
		const i64 o_d3_wrpos = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_d3_wrpos[0])> l_voice_d3_wrpos[4 * (1)];
		std::memcpy(l_voice_d3_wrpos, &h_voice_d3_wrpos[o_d3_wrpos], sizeof l_voice_d3_wrpos);
		const i64 o_d3_mask = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_d3_mask[0])> l_voice_d3_mask[4 * (1)];
		std::memcpy(l_voice_d3_mask, &h_voice_d3_mask[o_d3_mask], sizeof l_voice_d3_mask);
		const i64 o_d4 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_d4[0])> l_voice_d4[4 * (1)];
		std::memcpy(l_voice_d4, &h_voice_d4[o_d4], sizeof l_voice_d4);
		const i64 o_rgen1 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_rgen1[0])> l_voice_rgen1[4 * (1)];
		std::memcpy(l_voice_rgen1, &h_voice_rgen1[o_rgen1], sizeof l_voice_rgen1);
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in1 = r_in1 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32* in3 = r_in3 + (bi) * (h_nvp * 3);
		f32* v65 = r_v65 + (bi) * (h_nvp * 1);

			// LOOP 10 [1] Audio voices x 1
			if (pg0_any == 2 || (pg0_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg0[vi] == 2 || (pg0[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  0 [] Block 1
				{ int i = vi;
					l_voice_v5[(i) - o_v5] = in3[(i) * 3 + 0]; // 1 Input
					l_voice_v8[(i) - o_v8] = (l_voice_v5[(i) - o_v5] > 0.0f); // 3 Rate
				}

			}
			if (pg2_any == 2 || (pg2_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg2[vi] == 2 || (pg2[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  4 [2 3] Block 1
				{ int i = vi;
					l_voice_v19[(i) - o_v19] = std::pow(0.01f, (1.0f / (in0[0] * l_voice_v14[(i) - o_v14]))); // 7 Rate
				}

			}
			if (pg3_any == 2 || (pg3_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg3[vi] == 2 || (pg3[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  5 [3] Block 1
				{ int i = vi;
					l_voice_v3[(i) - o_v3] = in3[(i) * 3 + 1]; // 13 Input
					l_voice_v40[(i) - o_v40] = std::max(l_voice_v3[(i) - o_v3], 20.0f); // 14 Rate
					l_voice_v46[(i) - o_v46] = (l_voice_v14[(i) - o_v14] / l_voice_v40[(i) - o_v40]); // 15 Rate
				}

			}
			if (pg6_any == 2 || (pg6_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg6[vi] == 2 || (pg6[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  8 [5 7] Block 1
				{ int i = vi;
					l_voice_v52[(i) - o_v52] = std::pow(0.001f, (1.0f / (l_voice_v40[(i) - o_v40] * in1[0]))); // 22 Rate
				}

			}
			if (pg7_any == 2 || (pg7_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg7[vi] == 2 || (pg7[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  9 [] Block 1
				{ int i = vi;
					l_voice_v4[(i) - o_v4] = in3[(i) * 3 + 2]; // 24 Input
				}

			}
			
			// LOOP  1 [0 3 4 5 6 8 9] Audio 1
			// SIMD 4x (flat voice)
			{ const usize i = G;
				if (all_idle<4>(&vidle[i])) { *(f32x4*)(&v65[i]) = f32x4(0); continue; }
				f32x4 v13 = min(*(f32x4*)(&l_voice_v8[(i) - o_v8]), cmp01<f32>(*(f32x4*)(&l_voice_d0[(i) - o_d0]) <= (f32x4)(0.0f))); // 4 FanOut
				*(f32x4*)(&l_voice_d0[(i) - o_d0]) = *(f32x4*)(&l_voice_v5[(i) - o_v5]); // 2 DelayWrite
				f32x4 v22 = (v13 + (*(f32x4*)(&l_voice_v19[(i) - o_v19]) * *(f32x4*)(&l_voice_d1[(i) - o_d1]))); // 8 FanOut
				*(f32x4*)(&l_voice_d1[(i) - o_d1]) = v22; // 9 DelayWrite
				f32x4 v35 = (v13 + (*(f32x4*)(&l_voice_v32[(i) - o_v32]) * *(f32x4*)(&l_voice_d2[(i) - o_d2]))); // 11 FanOut
				*(f32x4*)(&l_voice_d2[(i) - o_d2]) = v35; // 12 DelayWrite
				f32x4 v47 = [&]() -> f32x4 { auto _off = *(f32x4*)(&l_voice_v46[(i) - o_v46]); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{l_voice_d3[(i) - o_d3][(l_voice_d3_wrpos[(i) - o_d3_wrpos] - _di0 + 1) & l_voice_d3_mask[(i) - o_d3_mask]], l_voice_d3[((i + 1)) - o_d3][(l_voice_d3_wrpos[((i + 1)) - o_d3_wrpos] - _di1 + 1) & l_voice_d3_mask[((i + 1)) - o_d3_mask]], l_voice_d3[((i + 2)) - o_d3][(l_voice_d3_wrpos[((i + 2)) - o_d3_wrpos] - _di2 + 1) & l_voice_d3_mask[((i + 2)) - o_d3_mask]], l_voice_d3[((i + 3)) - o_d3][(l_voice_d3_wrpos[((i + 3)) - o_d3_wrpos] - _di3 + 1) & l_voice_d3_mask[((i + 3)) - o_d3_mask]]}; f32x4 _s1 = f32x4{l_voice_d3[(i) - o_d3][(l_voice_d3_wrpos[(i) - o_d3_wrpos] - _di0) & l_voice_d3_mask[(i) - o_d3_mask]], l_voice_d3[((i + 1)) - o_d3][(l_voice_d3_wrpos[((i + 1)) - o_d3_wrpos] - _di1) & l_voice_d3_mask[((i + 1)) - o_d3_mask]], l_voice_d3[((i + 2)) - o_d3][(l_voice_d3_wrpos[((i + 2)) - o_d3_wrpos] - _di2) & l_voice_d3_mask[((i + 2)) - o_d3_mask]], l_voice_d3[((i + 3)) - o_d3][(l_voice_d3_wrpos[((i + 3)) - o_d3_wrpos] - _di3) & l_voice_d3_mask[((i + 3)) - o_d3_mask]]}; f32x4 _s2 = f32x4{l_voice_d3[(i) - o_d3][(l_voice_d3_wrpos[(i) - o_d3_wrpos] - _di0 - 1) & l_voice_d3_mask[(i) - o_d3_mask]], l_voice_d3[((i + 1)) - o_d3][(l_voice_d3_wrpos[((i + 1)) - o_d3_wrpos] - _di1 - 1) & l_voice_d3_mask[((i + 1)) - o_d3_mask]], l_voice_d3[((i + 2)) - o_d3][(l_voice_d3_wrpos[((i + 2)) - o_d3_wrpos] - _di2 - 1) & l_voice_d3_mask[((i + 2)) - o_d3_mask]], l_voice_d3[((i + 3)) - o_d3][(l_voice_d3_wrpos[((i + 3)) - o_d3_wrpos] - _di3 - 1) & l_voice_d3_mask[((i + 3)) - o_d3_mask]]}; f32x4 _s3 = f32x4{l_voice_d3[(i) - o_d3][(l_voice_d3_wrpos[(i) - o_d3_wrpos] - _di0 - 2) & l_voice_d3_mask[(i) - o_d3_mask]], l_voice_d3[((i + 1)) - o_d3][(l_voice_d3_wrpos[((i + 1)) - o_d3_wrpos] - _di1 - 2) & l_voice_d3_mask[((i + 1)) - o_d3_mask]], l_voice_d3[((i + 2)) - o_d3][(l_voice_d3_wrpos[((i + 2)) - o_d3_wrpos] - _di2 - 2) & l_voice_d3_mask[((i + 2)) - o_d3_mask]], l_voice_d3[((i + 3)) - o_d3][(l_voice_d3_wrpos[((i + 3)) - o_d3_wrpos] - _di3 - 2) & l_voice_d3_mask[((i + 3)) - o_d3_mask]]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (l_voice_d3_wrpos[(i) - o_d3_wrpos] < _di0 + 2) _r[0] = 0; if (l_voice_d3_wrpos[((i + 1)) - o_d3_wrpos] < _di1 + 2) _r[1] = 0; if (l_voice_d3_wrpos[((i + 2)) - o_d3_wrpos] < _di2 + 2) _r[2] = 0; if (l_voice_d3_wrpos[((i + 3)) - o_d3_wrpos] < _di3 + 2) _r[3] = 0; return _r; }(); // 16 FanOut
				f32x4 v56 = (v47 + ((f32x4)(in2[0]) * (*(f32x4*)(&l_voice_d4[(i) - o_d4]) - v47))); // 19 FanOut
				*(f32x4*)(&l_voice_d4[(i) - o_d4]) = v56; // 20 DelayWrite
				f32x4 _dw3 = ((f32x4{birandf(l_voice_rgen1[(i) - o_rgen1]), birandf(l_voice_rgen1[((i + 1)) - o_rgen1]), birandf(l_voice_rgen1[((i + 2)) - o_rgen1]), birandf(l_voice_rgen1[((i + 3)) - o_rgen1])} * (v22 - v35)) + (v56 * *(f32x4*)(&l_voice_v52[(i) - o_v52]))); // 23 DelayWrite
				l_voice_d3[(i) - o_d3][l_voice_d3_wrpos[(i) - o_d3_wrpos] & l_voice_d3_mask[(i) - o_d3_mask]] = _dw3[0];
				l_voice_d3[((i + 1)) - o_d3][l_voice_d3_wrpos[((i + 1)) - o_d3_wrpos] & l_voice_d3_mask[((i + 1)) - o_d3_mask]] = _dw3[1];
				l_voice_d3[((i + 2)) - o_d3][l_voice_d3_wrpos[((i + 2)) - o_d3_wrpos] & l_voice_d3_mask[((i + 2)) - o_d3_mask]] = _dw3[2];
				l_voice_d3[((i + 3)) - o_d3][l_voice_d3_wrpos[((i + 3)) - o_d3_wrpos] & l_voice_d3_mask[((i + 3)) - o_d3_mask]] = _dw3[3];
				f32x4 v63 = ((v47 * *(f32x4*)(&l_voice_v4[(i) - o_v4])) * (f32x4)(1.6f)); // 25 Temp
				*(f32x4*)(&v65[i]) = live_peak(vtrack, &vlive[i], &vpeak[i], v63);
			}

			for (usize v = G; v < G + 4; ++v) ++l_voice_d3_wrpos[(v) - o_d3_wrpos];


		}
		std::memcpy(&h_voice_v5[o_v5], l_voice_v5, sizeof l_voice_v5);
		std::memcpy(&h_voice_v8[o_v8], l_voice_v8, sizeof l_voice_v8);
		std::memcpy(&h_voice_v19[o_v19], l_voice_v19, sizeof l_voice_v19);
		std::memcpy(&h_voice_v14[o_v14], l_voice_v14, sizeof l_voice_v14);
		std::memcpy(&h_voice_v3[o_v3], l_voice_v3, sizeof l_voice_v3);
		std::memcpy(&h_voice_v40[o_v40], l_voice_v40, sizeof l_voice_v40);
		std::memcpy(&h_voice_v46[o_v46], l_voice_v46, sizeof l_voice_v46);
		std::memcpy(&h_voice_v52[o_v52], l_voice_v52, sizeof l_voice_v52);
		std::memcpy(&h_voice_v4[o_v4], l_voice_v4, sizeof l_voice_v4);
		std::memcpy(&h_voice_d0[o_d0], l_voice_d0, sizeof l_voice_d0);
		std::memcpy(&h_voice_d1[o_d1], l_voice_d1, sizeof l_voice_d1);
		std::memcpy(&h_voice_v32[o_v32], l_voice_v32, sizeof l_voice_v32);
		std::memcpy(&h_voice_d2[o_d2], l_voice_d2, sizeof l_voice_d2);
		std::memcpy(&h_voice_d3[o_d3], l_voice_d3, sizeof l_voice_d3);
		std::memcpy(&h_voice_d3_wrpos[o_d3_wrpos], l_voice_d3_wrpos, sizeof l_voice_d3_wrpos);
		std::memcpy(&h_voice_d3_mask[o_d3_mask], l_voice_d3_mask, sizeof l_voice_d3_mask);
		std::memcpy(&h_voice_d4[o_d4], l_voice_d4, sizeof l_voice_d4);
		std::memcpy(&h_voice_rgen1[o_rgen1], l_voice_rgen1, sizeof l_voice_rgen1);
	}
	}
	{
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_v65 = p->bt65;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;
		f32* v65 = r_v65 + (bi) * (h_nvp * 1);

		// LOOP 11 [10] Audio 1
		f32 v67 = [&]{ f32 z = v65[0]; for (usize _k67 = 1; _k67 < (usize)p->nd1; ++_k67) { z = (z + v65[(0 + _k67)]); } return z; }(); // 28 SeparateLoop
		out0[0] = v67; // 29 Sink outlet

	}
	}
	// idle voices: the gate is off, and the voice is done or has been silent long enough
	for (int v = 0; v < h_nv; ++v) {
		if (!vgoff[v]) {
			if (h_vidle[v]) h_pg_vforce[v] = 1;
			h_vidle[v] = 0; h_vsilent[v] = 0;
			continue;
		}
		if (h_vidle[v]) continue;
		f32 pk = 0.0f;
		for (int c = 0; c < 1; ++c) pk = std::max(pk, vpeak[v * 1 + c]);
		if (pk < 1e-6f) {
			h_vsilent[v] += n;
			if (h_vsilent[v] >= (i64)(0.2 * p->fs)) h_vidle[v] = 1;
		} else {
			h_vsilent[v] = 0;
		}
	}
	u_ksPluck_g_scatter(p, off, n);
	p->pg_first = 0;
	memset(h_pg_vforce, 0, (size_t)h_nvp);
}

void u_ksPluck_g_process(u_ksPluck_g* p, i32 off, i32 n) {
	u_ksPluck_g_processVoices(p, off, n, p->nv, p->nvp, p->voice_d3_wrpos, p->voice_d3_mask, p->voice_rgen1, p->voice_v14, p->voice_v32, p->voice_v19, p->voice_v40, p->voice_v46, p->voice_v52, p->pg_vforce, p->voice_v5, p->voice_v8, p->voice_v3, p->voice_v4, p->voice_d0, p->voice_d1, p->voice_d2, p->voice_d3, p->voice_d4, p->vsilent, p->s_vidle, p->s_vlive, p->s_vgoff, p->s_vpeak, p->s_pgd3, p->vidle, p->s_pg0, p->s_pg2, p->s_pg3, p->s_pg6, p->s_pg7, p->pgv3);
}

tzpl_SErr u_ksPluck_g_resetVoice(u_ksPluck_g* p, i32 vi, i32 off) {
	if (vi < 0 || vi >= p->nv) return tzpl_errNoteNotFound;
	u_ksPluck_g_gather(p, off, 1);
	f32* in0 = (f32*)p->ins[0].chans[0] + off;
	f32* in1 = (f32*)p->ins[1].chans[0] + off;
	f32* in2 = (f32*)p->ins[2].chans[0] + off;
	f32* in3 = p->bin3 + off * (p->nvp * 3);
	p->pg_vforce[vi] = 1;
	p->vidle[vi] = 0; p->vsilent[vi] = 0; p->vdone[vi] = 0.0f;
	p->voice_v5[vi] = 0;
	p->voice_v8[vi] = 0;
	p->voice_v19[vi] = 0;
	p->voice_v3[vi] = 0;
	p->voice_v40[vi] = 0;
	p->voice_v46[vi] = 0;
	p->voice_v52[vi] = 0;
	p->voice_v4[vi] = 0;
	p->voice_d0[vi] = 0;
	p->voice_d1[vi] = 0;
	p->voice_d2[vi] = 0;
	p->voice_d3_wrpos[vi] = 0;
	p->voice_d4[vi] = 0;
	arc4seedrand(p->voice_rgen1[vi]);
	return tzpl_errNone;
}

tzpl_SynthFuns u_ksPluck_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_ksPluck_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_ksPluck_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_ksPluck_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_ksPluck_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_ksPluck_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_ksPluck_g_process,
	.resetVoice = (tzpl_SErr (*)(tzpl_SynthData*, int32_t, int32_t))u_ksPluck_g_resetVoice,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_ksPluck_g";
	def.funs = u_ksPluck_g_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"pluck", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 0.1, 0.008, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"decay", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.1, 12.0, 3.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"damp", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 0.95, 0.35, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"notes", {{{1, 1, 8, 3}, 2}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	def.voiced = 1;
	def.maxVoices = 8;
	static const float noteDefaults[] = {0.0f, 440.0f, 0.5f};
	def.noteDefaults = noteDefaults;
	return def;
}


static tzpl_SErr u_ksPluck_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	(void)ins; (void)outs;
	ins[0].dims[0] = (uint32_t)(1);
	ins[0].dims[1] = (uint32_t)(1);
	ins[0].dims[2] = (uint32_t)(1);
	ins[0].dims[3] = (uint32_t)(1);
	ins[0].rank = 0;
	ins[1].dims[0] = (uint32_t)(1);
	ins[1].dims[1] = (uint32_t)(1);
	ins[1].dims[2] = (uint32_t)(1);
	ins[1].dims[3] = (uint32_t)(1);
	ins[1].rank = 0;
	ins[2].dims[0] = (uint32_t)(1);
	ins[2].dims[1] = (uint32_t)(1);
	ins[2].dims[2] = (uint32_t)(1);
	ins[2].dims[3] = (uint32_t)(1);
	ins[2].rank = 0;
	if (3 * a[0] > 65536) return tzpl_errResourceLimit;
	ins[3].dims[0] = (uint32_t)(1);
	ins[3].dims[1] = (uint32_t)(1);
	ins[3].dims[2] = (uint32_t)(a[0]);
	ins[3].dims[3] = (uint32_t)(3);
	ins[3].rank = 2;
	outs[0].dims[0] = (uint32_t)(1);
	outs[0].dims[1] = (uint32_t)(1);
	outs[0].dims[2] = (uint32_t)(1);
	outs[0].dims[3] = (uint32_t)(1);
	outs[0].rank = 0;
	return tzpl_errNone;
}

tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = { {"voices", 8} };
	tzpl_ArgDefList list = {1, args, u_ksPluck_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_ksPluck_g_allocArgs};
	return list;
}

tzpl_TagList loadTags() {
	static const char* tags[] = {"note"};
	tzpl_TagList list;
	list.num_tags = 1;
	list.tags = tags;
	return list;
}


tzpl_NoteParamDefList loadNoteParamDefs() {
	static const tzpl_NoteParamDef params[] = {
		{"gate", 0, 1, {0.0, 1.0, 0.0, 0.0, tzpl_cwLinear, tzpl_ckContinuous}, 0},
		{"freq", 1, 1, {20.0, 12000.0, 440.0, 0.0, (tzpl_ControlWarp)2, tzpl_ckContinuous}, 0},
		{"amp", 2, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, tzpl_ckContinuous}, 0},
	};
	tzpl_NoteParamDefList list = {3, params};
	return list;
}




} // namespace tzplv_u_ksPluck_g

namespace {
struct u_ksPluck_Variants {
	tzpl_SynthDef defs[1];
	u_ksPluck_Variants() {
		defs[0] = tzplv_u_ksPluck_0::load();
	}
};
u_ksPluck_Variants const& u_ksPluck_variants() { static u_ksPluck_Variants v; return v; }
const int64_t u_ksPluck_variantArgs[1][1] = {
	{8},
};
int u_ksPluck_findVariant(const int64_t* a) {
	for (int k = 0; k < 1; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_ksPluck_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_ksPluck_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	int k = u_ksPluck_findVariant(a);
	if (k < 0) return tzplv_u_ksPluck_g::loadArgDefs().shapes(a, ins, outs);
	tzpl_SynthDef const& d = u_ksPluck_variants().defs[k];
	for (int i = 0; i < d.num_ins; ++i) ins[i] = d.ins[i].type.shape;
	for (int i = 0; i < d.num_outs; ++i) outs[i] = d.outs[i].type.shape;
	return tzpl_errNone;
}

static tzpl_SynthData* u_ksPluck_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_ksPluck_findVariant(a);
	if (k < 0) return tzplv_u_ksPluck_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_ksPluck_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_ksPluck_variants().defs[0];
	def.name = "u_ksPluck";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"voices", 8},
	};
	tzpl_ArgDefList list = {1, args, u_ksPluck_shapes, u_ksPluck_allocArgs};
	return list;
}

static tzpl_TagList loadTags() { return tzplv_u_ksPluck_0::loadTags(); }

static tzpl_NoteParamDefList loadNoteParamDefs() { return tzplv_u_ksPluck_0::loadNoteParamDefs(); }

extern "C" const tzpl_StaticPlugin tzplp_u_ksPluck = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
	loadArgDefs,
	loadNoteParamDefs,
};
