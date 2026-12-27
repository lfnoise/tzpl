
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

// ---- variant 0: u_smpLoopEnv(8)
namespace tzplv_u_smpLoopEnv_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_smpLoopEnv_v0_funs;

typedef struct u_smpLoopEnv_v0 {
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

	// block buffers (maxBlock rows)
	f32* bt65;

	f32 voice_v1[8];
	f64 voice_v18[8];
	f64 voice_v36[8];
	f32 voice_v2[8];
	f32 voice_v61[8];
	f32 voice_v62[8];
	i32 voice_v4[8];
	i32 voice_v24[8];
	f64 voice_v9[8];
	f64 voice_v14[8];
	f64 voice_v26[8];
	f64 voice_v34[8];
	f64 voice_v55[8];
	f64 voice_v17[8];
	f32 voice_v40[8];
	f32 voice_v3[8];
	i32 voice_v47[8];
	f32 voice_v45[8];
	// per-voice delays (SoA)
	f64 voice_d0[8];
	f32 voice_d1[8];

	u64 voice_d0_mask[8];
	u64 voice_d1_mask[8];
	i32 voice_lu4_p[8];
	i32 voice_lu4_v[8];
	tzpl_Buffer* voice_lu4_buf[8];
	f32 voice_lu4_rootKey[8];
	f64 voice_lu4_sr[8];
	f64 voice_lu4_len[8];
	f64 voice_lu4_loopStart[8];
	f64 voice_lu4_loopEnd[8];
	i32 voice_lu4_hasLoop[8];

	// idle voices: skipped until their next note
	u8 vidle[8];
	i64 vsilent[8];
	f32 vdone[8];

	tzpl_SampleBank* bank0;
	// parameter groups: cached source versions
	u32 pgv0[1];
	u32 pgv1[24];
	u8 pg_first;
	u8 pg_vforce[8];

} u_smpLoopEnv_v0;

u_smpLoopEnv_v0* u_smpLoopEnv_v0_alloc(int32_t maxBlock) {
	u_smpLoopEnv_v0* p = (u_smpLoopEnv_v0*)calloc(1, sizeof(u_smpLoopEnv_v0));
	p->funs = u_smpLoopEnv_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 24, sizeof(f32));
	p->bt65 = (f32*)calloc((size_t)maxBlock * 16, sizeof(f32));
	return p;
}

tzpl_SErr u_smpLoopEnv_v0_free(u_smpLoopEnv_v0* p) {
	tzpl_SErr u_smpLoopEnv_v0_uninit(u_smpLoopEnv_v0* p);
	u_smpLoopEnv_v0_uninit(p);
	free(p->bin1);
	free(p->bt65);
	free(p);
	return tzpl_errNone;
}

static void u_smpLoopEnv_v0_lu4_resolve(u_smpLoopEnv_v0* p, int v) {
	tzpl_SampleBank* bk = p->bank0;
	int idx = bk ? bk->map[p->voice_lu4_p[v] * 128 + p->voice_lu4_v[v]] : TZPL_SAMPLEBANK_UNMAPPED;
	if (idx == TZPL_SAMPLEBANK_UNMAPPED) {
		p->voice_lu4_buf[v] = nullptr;
		p->voice_lu4_rootKey[v] = 0.0f;
		p->voice_lu4_sr[v] = 0.0;
		p->voice_lu4_len[v] = 0.0;
		p->voice_lu4_loopStart[v] = 0.0;
		p->voice_lu4_loopEnd[v] = 0.0;
		p->voice_lu4_hasLoop[v] = 0;
	} else {
		tzpl_SampleBankEntry* e = &bk->samples[idx];
		p->voice_lu4_buf[v] = e->buf;
		p->voice_lu4_rootKey[v] = e->rootKey;
		p->voice_lu4_sr[v] = e->sampleRate;
		p->voice_lu4_len[v] = e->buf ? (f64)e->buf->length : 0.0;
		p->voice_lu4_loopStart[v] = e->loopStart;
		p->voice_lu4_loopEnd[v] = e->loopEnd;
		p->voice_lu4_hasLoop[v] = e->hasLoop;
	}
}

static inline void u_smpLoopEnv_v0_gather(u_smpLoopEnv_v0* p, i32 from, i32 count) {
	for (int c = 0; c < 24; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 24 + c] = src[i];
	}
}

static inline void u_smpLoopEnv_v0_scatter(u_smpLoopEnv_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_smpLoopEnv_v0_init(u_smpLoopEnv_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	f32* in1 = p->bin1; (void)in1;

	// LOOP  4 [] Init 1
	// SIMD 4x (flat voice)
	for (usize i = 0; i < 8; i += 4) {
		*(f64x4*)(&p->voice_v17[i]) = convert<f64>((f32x4)((f32)(p->sd))); // 8 Rate
		*(f32x4*)(&p->voice_v40[i]) = (f32x4)((f32)(p->fs)); // 18 Rate
	}

	p->bank0 = nullptr;

	// LOOP  2 [0 1] Reset 1
	for (int i = 0; i < 8; ++i) {
		p->voice_lu4_p[i] = std::min(std::max((i32)(in1[(i) * 3 + 1] + 0.5f), 0), 127); // 3 BankLookup
		p->voice_lu4_v[i] = std::min(std::max((i32)(in1[(i) * 3 + 2] + 0.5f), 0), 127);
		u_smpLoopEnv_v0_lu4_resolve(p, i);
		p->voice_v24[i] = p->voice_lu4_hasLoop[i]; // 4 Rate
		p->voice_v9[i] = -f64(p->voice_lu4_rootKey[i]); // 6 Rate
		p->voice_v14[i] = p->voice_lu4_sr[i]; // 7 Rate
		p->voice_v26[i] = p->voice_lu4_loopEnd[i]; // 11 Rate
		p->voice_v34[i] = (p->voice_lu4_loopStart[i] - p->voice_v26[i]); // 12 Rate
		p->voice_v55[i] = p->voice_lu4_len[i]; // 22 Rate
	}

	memset(p->pgv0, 0xff, sizeof(p->pgv0));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	memset(p->pg_vforce, 1, sizeof(p->pg_vforce));
	return tzpl_errNone;
}

tzpl_SErr u_smpLoopEnv_v0_uninit(u_smpLoopEnv_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_smpLoopEnv_v0_reset(u_smpLoopEnv_v0* p) {
	tzpl_SampleBank* save_bank0 = p->bank0;
	u_smpLoopEnv_v0_uninit(p);
	u_smpLoopEnv_v0_init(p);
	p->bank0 = save_bank0;
	return tzpl_errNone;
}

void u_smpLoopEnv_v0_process(u_smpLoopEnv_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// idle voices (copied: resetVoice runs between calls)
	u8 vidle[8];
	std::memcpy(vidle, p->vidle, sizeof vidle);
	f32 vlive[16];
	for (int k = 0; k < 16; ++k) vlive[k] = vidle[k / 2] ? 0.0f : 1.0f;
	u8 vgoff[8];
	for (int v = 0; v < 8; ++v) vgoff[v] = p->ins[1].isConst[v * 3] && ((const f32*)p->ins[1].chans[v * 3])[off + n - 1] <= 0.0f;
	bool vtrack = false;
	for (int v = 0; v < 8; ++v) vtrack |= vgoff[v] && !vidle[v];
	f32 vpeak[16] = {};
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd0 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[0].isConst[c];
		u32 v = p->ins[0].version[c];
		u8 d = !k ? 2 : (v != p->pgv0[c] ? 1 : 0);
		if (d > pgd0) pgd0 = d;
		p->pgv0[c] = k ? v : 0xffffffffu;
	}
	u8 pgd1[24];
	u8 pgd1_any = 0;
	for (int c = 0; c < 24; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		pgd1[c] = d;
		if (d > pgd1_any) pgd1_any = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pg0[8];
	u8 pg0_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, p->pg_vforce[v]});
		m = std::max(m, pgd1[v * 3 + 1]);
		pg0[v] = m;
		if (m > pg0_any) pg0_any = m;
	}
	u8 pg1[8];
	u8 pg1_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, p->pg_vforce[v]});
		m = std::max(m, pgd1[v * 3 + 2]);
		pg1[v] = m;
		if (m > pg1_any) pg1_any = m;
	}
	u8 pg2[8];
	u8 pg2_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, p->pg_vforce[v]});
		m = std::max(m, pgd1[v * 3 + 0]);
		pg2[v] = m;
		if (m > pg2_any) pg2_any = m;
	}
	u8 pg3 = std::max<u8>({p->pg_first, pgd0});
	u8 pg4[8];
	u8 pg4_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd0, p->pg_vforce[v]});
		pg4[v] = m;
		if (m > pg4_any) pg4_any = m;
	}
	i32 pgS3 = pg3 == 2;
	if (p->pg_first || pgd1_any) for (int c = 0; c < 24; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 24 + c] = src[i];
	}
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_v65 = p->bt65;
	for (usize G = 0; G < 8; G += 4) {
		if (all_idle<4>(&vidle[G])) {
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* v65 = r_v65 + (bi) * 16;
			for (usize k = G * 2; k < G * 2 + 8; ++k) v65[k] = 0;
		}
		continue;
		}
		const i64 o_v1 = i64(G) * i64(sizeof(p->voice_v1) / sizeof(p->voice_v1[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v1[0])> l_voice_v1[4 * (sizeof(p->voice_v1) / sizeof(p->voice_v1[0]) / 8)];
		std::memcpy(l_voice_v1, &p->voice_v1[o_v1], sizeof l_voice_v1);
		const i64 o_v18 = i64(G) * i64(sizeof(p->voice_v18) / sizeof(p->voice_v18[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v18[0])> l_voice_v18[4 * (sizeof(p->voice_v18) / sizeof(p->voice_v18[0]) / 8)];
		std::memcpy(l_voice_v18, &p->voice_v18[o_v18], sizeof l_voice_v18);
		const i64 o_v9 = i64(G) * i64(sizeof(p->voice_v9) / sizeof(p->voice_v9[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v9[0])> l_voice_v9[4 * (sizeof(p->voice_v9) / sizeof(p->voice_v9[0]) / 8)];
		std::memcpy(l_voice_v9, &p->voice_v9[o_v9], sizeof l_voice_v9);
		const i64 o_v14 = i64(G) * i64(sizeof(p->voice_v14) / sizeof(p->voice_v14[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v14[0])> l_voice_v14[4 * (sizeof(p->voice_v14) / sizeof(p->voice_v14[0]) / 8)];
		std::memcpy(l_voice_v14, &p->voice_v14[o_v14], sizeof l_voice_v14);
		const i64 o_v17 = i64(G) * i64(sizeof(p->voice_v17) / sizeof(p->voice_v17[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v17[0])> l_voice_v17[4 * (sizeof(p->voice_v17) / sizeof(p->voice_v17[0]) / 8)];
		std::memcpy(l_voice_v17, &p->voice_v17[o_v17], sizeof l_voice_v17);
		const i64 o_v36 = i64(G) * i64(sizeof(p->voice_v36) / sizeof(p->voice_v36[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v36[0])> l_voice_v36[4 * (sizeof(p->voice_v36) / sizeof(p->voice_v36[0]) / 8)];
		std::memcpy(l_voice_v36, &p->voice_v36[o_v36], sizeof l_voice_v36);
		const i64 o_v34 = i64(G) * i64(sizeof(p->voice_v34) / sizeof(p->voice_v34[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v34[0])> l_voice_v34[4 * (sizeof(p->voice_v34) / sizeof(p->voice_v34[0]) / 8)];
		std::memcpy(l_voice_v34, &p->voice_v34[o_v34], sizeof l_voice_v34);
		const i64 o_v2 = i64(G) * i64(sizeof(p->voice_v2) / sizeof(p->voice_v2[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v2[0])> l_voice_v2[4 * (sizeof(p->voice_v2) / sizeof(p->voice_v2[0]) / 8)];
		std::memcpy(l_voice_v2, &p->voice_v2[o_v2], sizeof l_voice_v2);
		const i64 o_v61 = i64(G) * i64(sizeof(p->voice_v61) / sizeof(p->voice_v61[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v61[0])> l_voice_v61[4 * (sizeof(p->voice_v61) / sizeof(p->voice_v61[0]) / 8)];
		std::memcpy(l_voice_v61, &p->voice_v61[o_v61], sizeof l_voice_v61);
		const i64 o_v62 = i64(G) * i64(sizeof(p->voice_v62) / sizeof(p->voice_v62[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v62[0])> l_voice_v62[4 * (sizeof(p->voice_v62) / sizeof(p->voice_v62[0]) / 8)];
		std::memcpy(l_voice_v62, &p->voice_v62[o_v62], sizeof l_voice_v62);
		const i64 o_v3 = i64(G) * i64(sizeof(p->voice_v3) / sizeof(p->voice_v3[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v3[0])> l_voice_v3[4 * (sizeof(p->voice_v3) / sizeof(p->voice_v3[0]) / 8)];
		std::memcpy(l_voice_v3, &p->voice_v3[o_v3], sizeof l_voice_v3);
		const i64 o_v47 = i64(G) * i64(sizeof(p->voice_v47) / sizeof(p->voice_v47[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v47[0])> l_voice_v47[4 * (sizeof(p->voice_v47) / sizeof(p->voice_v47[0]) / 8)];
		std::memcpy(l_voice_v47, &p->voice_v47[o_v47], sizeof l_voice_v47);
		const i64 o_v45 = i64(G) * i64(sizeof(p->voice_v45) / sizeof(p->voice_v45[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v45[0])> l_voice_v45[4 * (sizeof(p->voice_v45) / sizeof(p->voice_v45[0]) / 8)];
		std::memcpy(l_voice_v45, &p->voice_v45[o_v45], sizeof l_voice_v45);
		const i64 o_v40 = i64(G) * i64(sizeof(p->voice_v40) / sizeof(p->voice_v40[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v40[0])> l_voice_v40[4 * (sizeof(p->voice_v40) / sizeof(p->voice_v40[0]) / 8)];
		std::memcpy(l_voice_v40, &p->voice_v40[o_v40], sizeof l_voice_v40);
		const i64 o_d0 = i64(G) * i64(sizeof(p->voice_d0) / sizeof(p->voice_d0[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_d0[0])> l_voice_d0[4 * (sizeof(p->voice_d0) / sizeof(p->voice_d0[0]) / 8)];
		std::memcpy(l_voice_d0, &p->voice_d0[o_d0], sizeof l_voice_d0);
		const i64 o_v24 = i64(G) * i64(sizeof(p->voice_v24) / sizeof(p->voice_v24[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v24[0])> l_voice_v24[4 * (sizeof(p->voice_v24) / sizeof(p->voice_v24[0]) / 8)];
		std::memcpy(l_voice_v24, &p->voice_v24[o_v24], sizeof l_voice_v24);
		const i64 o_v26 = i64(G) * i64(sizeof(p->voice_v26) / sizeof(p->voice_v26[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v26[0])> l_voice_v26[4 * (sizeof(p->voice_v26) / sizeof(p->voice_v26[0]) / 8)];
		std::memcpy(l_voice_v26, &p->voice_v26[o_v26], sizeof l_voice_v26);
		const i64 o_d1 = i64(G) * i64(sizeof(p->voice_d1) / sizeof(p->voice_d1[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_d1[0])> l_voice_d1[4 * (sizeof(p->voice_d1) / sizeof(p->voice_d1[0]) / 8)];
		std::memcpy(l_voice_d1, &p->voice_d1[o_d1], sizeof l_voice_d1);
		const i64 o_v55 = i64(G) * i64(sizeof(p->voice_v55) / sizeof(p->voice_v55[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v55[0])> l_voice_v55[4 * (sizeof(p->voice_v55) / sizeof(p->voice_v55[0]) / 8)];
		std::memcpy(l_voice_v55, &p->voice_v55[o_v55], sizeof l_voice_v55);
		const i64 o_lu4_buf = i64(G) * i64(sizeof(p->voice_lu4_buf) / sizeof(p->voice_lu4_buf[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_lu4_buf[0])> l_voice_lu4_buf[4 * (sizeof(p->voice_lu4_buf) / sizeof(p->voice_lu4_buf[0]) / 8)];
		std::memcpy(l_voice_lu4_buf, &p->voice_lu4_buf[o_lu4_buf], sizeof l_voice_lu4_buf);
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in1 = r_in1 + (bi) * 24;
		f32* v65 = r_v65 + (bi) * 16;

			// LOOP  9 [8] Audio 16
			if (pg0_any == 2 || (pg0_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg0[vi] == 2 || (pg0[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  0 [2 4] Block 1
				{ int i = vi;
					l_voice_v1[(i) - o_v1] = in1[(i) * 3 + 1]; // 1 Input
					l_voice_v18[(i) - o_v18] = ((std::exp2(((l_voice_v9[(i) - o_v9] + f64(l_voice_v1[(i) - o_v1])) * 0.08333333333333333)) * l_voice_v14[(i) - o_v14]) * l_voice_v17[(i) - o_v17]); // 9 Rate
					l_voice_v36[(i) - o_v36] = (l_voice_v18[(i) - o_v18] + l_voice_v34[(i) - o_v34]); // 13 Rate
				}

			}
			if (pg1_any == 2 || (pg1_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg1[vi] == 2 || (pg1[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  1 [] Block 1
				{ int i = vi;
					l_voice_v2[(i) - o_v2] = in1[(i) * 3 + 2]; // 2 Input
					l_voice_v61[(i) - o_v61] = (l_voice_v2[(i) - o_v2] * 0.007874016f); // 24 Rate
					l_voice_v62[(i) - o_v62] = (l_voice_v61[(i) - o_v61] * l_voice_v61[(i) - o_v61]); // 25 Rate
				}

			}
			if (pg2_any == 2 || (pg2_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg2[vi] == 2 || (pg2[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  5 [] Block 1
				{ int i = vi;
					l_voice_v3[(i) - o_v3] = in1[(i) * 3 + 0]; // 15 Input
					l_voice_v47[(i) - o_v47] = (l_voice_v3[(i) - o_v3] > 0.0f); // 16 Rate
				}

			}
			if (pg4_any == 2 || (pg4_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg4[vi] == 2 || (pg4[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  7 [4 6] Block 1
				{ int i = vi;
					l_voice_v45[(i) - o_v45] = std::pow(0.01f, (1.0f / (in0[0] * l_voice_v40[(i) - o_v40]))); // 19 Rate
				}

			}
			
			// LOOP  3 [0 2 5 7] Audio 1
	f64 v19[8];
	f32 v51[8];
	f32 v57[8];

			for (usize i = G * 1; i < G * 1 + 4; ++i) {
				if (vidle[i]) { continue; }
				v19[i] = l_voice_d0[(i) - o_d0]; // 5 Broadcast
				f64 v20 = (v19[i] + l_voice_v18[(i) - o_v18]); // 10 FanOut
				l_voice_d0[(i) - o_d0] = ((l_voice_v24[(i) - o_v24] * (v20 >= l_voice_v26[(i) - o_v26])) ? (l_voice_v36[(i) - o_v36] + v19[i]) : v20); // 14
				v51[i] = (l_voice_v47[(i) - o_v47] ? 1.0f : (l_voice_v45[(i) - o_v45] * l_voice_d1[(i) - o_d1])); // 20 Broadcast
				l_voice_d1[(i) - o_d1] = v51[i]; // 21
				v57[i] = f32((v19[i] < l_voice_v55[(i) - o_v55])); // 23 Broadcast
			}


			// LOOP  8 [1 2 3] Audio 2
			for (usize i = G * 2; i < G * 2 + 8; ++i) {
				if (vidle[i >> 1]) { v65[i] = 0; continue; }
				f32 v63 = (((f32((l_voice_lu4_buf[((i >> 1)) - o_lu4_buf] ? tzpl_buf_cubic(l_voice_lu4_buf[((i >> 1)) - o_lu4_buf]->data[tzpl_buf_chan(i % 2, l_voice_lu4_buf[((i >> 1)) - o_lu4_buf]->chans)], l_voice_lu4_buf[((i >> 1)) - o_lu4_buf]->length, f64(v19[i >> 1])) : 0.0)) * v57[i >> 1]) * v51[i >> 1]) * l_voice_v62[(i >> 1) - o_v62]); // 26 Temp
				v65[i] = live_peak1(vtrack, vlive[(i)], vpeak[(i)], v63);
			}


		}
		std::memcpy(&p->voice_v1[o_v1], l_voice_v1, sizeof l_voice_v1);
		std::memcpy(&p->voice_v18[o_v18], l_voice_v18, sizeof l_voice_v18);
		std::memcpy(&p->voice_v9[o_v9], l_voice_v9, sizeof l_voice_v9);
		std::memcpy(&p->voice_v14[o_v14], l_voice_v14, sizeof l_voice_v14);
		std::memcpy(&p->voice_v17[o_v17], l_voice_v17, sizeof l_voice_v17);
		std::memcpy(&p->voice_v36[o_v36], l_voice_v36, sizeof l_voice_v36);
		std::memcpy(&p->voice_v34[o_v34], l_voice_v34, sizeof l_voice_v34);
		std::memcpy(&p->voice_v2[o_v2], l_voice_v2, sizeof l_voice_v2);
		std::memcpy(&p->voice_v61[o_v61], l_voice_v61, sizeof l_voice_v61);
		std::memcpy(&p->voice_v62[o_v62], l_voice_v62, sizeof l_voice_v62);
		std::memcpy(&p->voice_v3[o_v3], l_voice_v3, sizeof l_voice_v3);
		std::memcpy(&p->voice_v47[o_v47], l_voice_v47, sizeof l_voice_v47);
		std::memcpy(&p->voice_v45[o_v45], l_voice_v45, sizeof l_voice_v45);
		std::memcpy(&p->voice_v40[o_v40], l_voice_v40, sizeof l_voice_v40);
		std::memcpy(&p->voice_d0[o_d0], l_voice_d0, sizeof l_voice_d0);
		std::memcpy(&p->voice_v24[o_v24], l_voice_v24, sizeof l_voice_v24);
		std::memcpy(&p->voice_v26[o_v26], l_voice_v26, sizeof l_voice_v26);
		std::memcpy(&p->voice_d1[o_d1], l_voice_d1, sizeof l_voice_d1);
		std::memcpy(&p->voice_v55[o_v55], l_voice_v55, sizeof l_voice_v55);
		std::memcpy(&p->voice_lu4_buf[o_lu4_buf], l_voice_lu4_buf, sizeof l_voice_lu4_buf);
	}
	}
	{
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v65 = p->bt65;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v65 = r_v65 + (bi) * 16;

		// LOOP 10 [9] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v67 = reduce_rows<8, 2>((i % 2), v65, [](f32 z, f32 x){ return (z + x); }); // 29 SeparateLoop
			r_out0[i][bi] = v67; // 30 Sink outlet
		}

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
		for (int c = 0; c < 2; ++c) pk = std::max(pk, vpeak[v * 2 + c]);
		if (pk < 1e-6f) {
			p->vsilent[v] += n;
			if (p->vsilent[v] >= (i64)(0.2 * p->fs)) p->vidle[v] = 1;
		} else {
			p->vsilent[v] = 0;
		}
	}
	u_smpLoopEnv_v0_scatter(p, off, n);
	p->pg_first = 0;
	memset(p->pg_vforce, 0, sizeof(p->pg_vforce));
}

tzpl_SErr u_smpLoopEnv_v0_resetVoice(u_smpLoopEnv_v0* p, i32 vi, i32 off) {
	if (vi < 0 || vi >= 8) return tzpl_errNoteNotFound;
	u_smpLoopEnv_v0_gather(p, off, 1);
	f32* in0 = (f32*)p->ins[0].chans[0] + off;
	f32* in1 = p->bin1 + off * 24;
	p->pg_vforce[vi] = 1;
	p->vidle[vi] = 0; p->vsilent[vi] = 0; p->vdone[vi] = 0.0f;
	p->voice_v1[vi] = 0;
	p->voice_v18[vi] = 0;
	p->voice_v36[vi] = 0;
	p->voice_v2[vi] = 0;
	p->voice_v61[vi] = 0;
	p->voice_v62[vi] = 0;
	p->voice_v4[vi] = 0;
	p->voice_v24[vi] = 0;
	p->voice_v9[vi] = 0;
	p->voice_v14[vi] = 0;
	p->voice_v26[vi] = 0;
	p->voice_v34[vi] = 0;
	p->voice_v55[vi] = 0;
	p->voice_v3[vi] = 0;
	p->voice_v47[vi] = 0;
	p->voice_v45[vi] = 0;
	p->voice_d0[vi] = 0;
	p->voice_d1[vi] = 0;

	// LOOP  2 [0 1] Reset 1
	{ int i = vi;
		p->voice_lu4_p[i] = std::min(std::max((i32)(in1[(i) * 3 + 1] + 0.5f), 0), 127); // 3 BankLookup
		p->voice_lu4_v[i] = std::min(std::max((i32)(in1[(i) * 3 + 2] + 0.5f), 0), 127);
		u_smpLoopEnv_v0_lu4_resolve(p, i);
		p->voice_v24[i] = p->voice_lu4_hasLoop[i]; // 4 Rate
		p->voice_v9[i] = -f64(p->voice_lu4_rootKey[i]); // 6 Rate
		p->voice_v14[i] = p->voice_lu4_sr[i]; // 7 Rate
		p->voice_v26[i] = p->voice_lu4_loopEnd[i]; // 11 Rate
		p->voice_v34[i] = (p->voice_lu4_loopStart[i] - p->voice_v26[i]); // 12 Rate
		p->voice_v55[i] = p->voice_lu4_len[i]; // 22 Rate
	}

	return tzpl_errNone;
}

tzpl_SampleBank* u_smpLoopEnv_v0_swapSampleBank(u_smpLoopEnv_v0* p, i64 bankID, tzpl_SampleBank* newBank) {
	tzpl_SampleBank* old = nullptr;
	switch (bankID) {
		case 0:
			old = p->bank0; p->bank0 = newBank;
			for (int v = 0; v < 8; ++v) u_smpLoopEnv_v0_lu4_resolve(p, v);
			break;
	}
	return old;
}

tzpl_SampleBank* swapSampleBank(tzpl_SynthData* p, int64_t bankID, tzpl_SampleBank* newBank) {
	return u_smpLoopEnv_v0_swapSampleBank((u_smpLoopEnv_v0*)p, bankID, newBank);
}

tzpl_SynthFuns u_smpLoopEnv_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_smpLoopEnv_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_smpLoopEnv_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_smpLoopEnv_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_smpLoopEnv_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_smpLoopEnv_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_smpLoopEnv_v0_process,
	.resetVoice = (tzpl_SErr (*)(tzpl_SynthData*, int32_t, int32_t))u_smpLoopEnv_v0_resetVoice,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_smpLoopEnv_v0";
	def.funs = u_smpLoopEnv_v0_funs;
	def.num_ins = 2;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"release", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.02, 8.0, 0.4, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"notes", {{{1, 1, 8, 3}, 2}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	def.voiced = 1;
	def.maxVoices = 8;
	static const float noteDefaults[] = {0.0f, 60.0f, 100.0f};
	def.noteDefaults = noteDefaults;
	return def;
}


tzpl_SampleBankDefList loadSampleBankDefs() {
	tzpl_SampleBankDefList list;
	list.num_banks = 1;
	list.banks = (tzpl_SampleBankDef*)calloc(list.num_banks, sizeof(tzpl_SampleBankDef));
	list.banks[0] = {"bank0", 0};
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
		{"pitch", 1, 1, {0.0, 127.0, 60.0, 0.0, (tzpl_ControlWarp)1, tzpl_ckContinuous}, 0},
		{"vel", 2, 1, {0.0, 127.0, 100.0, 0.0, (tzpl_ControlWarp)1, tzpl_ckContinuous}, 0},
	};
	tzpl_NoteParamDefList list = {3, params};
	return list;
}




} // namespace tzplv_u_smpLoopEnv_0

// ---- the general body: any other arguments
namespace tzplv_u_smpLoopEnv_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_smpLoopEnv_g_funs;

typedef struct u_smpLoopEnv_g {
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
	f32* bin1;

	// block buffers (maxBlock rows)
	f32* bt65;

	f32 (*voice_v1);
	f64 (*voice_v18);
	f64 (*voice_v36);
	f32 (*voice_v2);
	f32 (*voice_v61);
	f32 (*voice_v62);
	i32 (*voice_v4);
	i32 (*voice_v24);
	f64 (*voice_v9);
	f64 (*voice_v14);
	f64 (*voice_v26);
	f64 (*voice_v34);
	f64 (*voice_v55);
	f64 (*voice_v17);
	f32 (*voice_v40);
	f32 (*voice_v3);
	i32 (*voice_v47);
	f32 (*voice_v45);
	// per-voice delays (SoA)
	f64 (*voice_d0);
	f32 (*voice_d1);

	u64 (*voice_d0_mask);
	u64 (*voice_d1_mask);
	i32 (*voice_lu4_p);
	i32 (*voice_lu4_v);
	tzpl_Buffer* (*voice_lu4_buf);
	f32 (*voice_lu4_rootKey);
	f64 (*voice_lu4_sr);
	f64 (*voice_lu4_len);
	f64 (*voice_lu4_loopStart);
	f64 (*voice_lu4_loopEnd);
	i32 (*voice_lu4_hasLoop);

	// idle voices: skipped until their next note
	u8 (*vidle);
	i64 (*vsilent);
	f32 (*vdone);

	tzpl_SampleBank* bank0;
	// parameter groups: cached source versions
	u32 pgv0[1];
	u32 (*pgv1);
	u8 pg_first;
	u8 (*pg_vforce);

	// scratch: per-voice arrays local to a function
	u8* s_vidle;
	f32* s_vlive;
	u8* s_vgoff;
	f32* s_vpeak;
	u8* s_pgd1;
	u8* s_pg0;
	u8* s_pg1;
	u8* s_pg2;
	u8* s_pg4;
	f64* s_v19;
	f32* s_v51;
	f32* s_v57;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // 3*voices
	i32 nd1, nd1p; // voices

} u_smpLoopEnv_g;

static void u_smpLoopEnv_g_release(u_smpLoopEnv_g* p) {
	free(p->bin1);
	free(p->bt65);
	free(p->voice_v1);
	free(p->voice_v18);
	free(p->voice_v36);
	free(p->voice_v2);
	free(p->voice_v61);
	free(p->voice_v62);
	free(p->voice_v4);
	free(p->voice_v24);
	free(p->voice_v9);
	free(p->voice_v14);
	free(p->voice_v26);
	free(p->voice_v34);
	free(p->voice_v55);
	free(p->voice_v17);
	free(p->voice_v40);
	free(p->voice_v3);
	free(p->voice_v47);
	free(p->voice_v45);
	free(p->voice_d0);
	free(p->voice_d0_mask);
	free(p->voice_d1);
	free(p->voice_d1_mask);
	free(p->voice_lu4_p);
	free(p->voice_lu4_v);
	free(p->voice_lu4_buf);
	free(p->voice_lu4_rootKey);
	free(p->voice_lu4_sr);
	free(p->voice_lu4_len);
	free(p->voice_lu4_loopStart);
	free(p->voice_lu4_loopEnd);
	free(p->voice_lu4_hasLoop);
	free(p->vidle);
	free(p->vsilent);
	free(p->vdone);
	free(p->pgv1);
	free(p->pg_vforce);
	free(p->s_vidle);
	free(p->s_vlive);
	free(p->s_vgoff);
	free(p->s_vpeak);
	free(p->s_pgd1);
	free(p->s_pg0);
	free(p->s_pg1);
	free(p->s_pg2);
	free(p->s_pg4);
	free(p->s_v19);
	free(p->s_v51);
	free(p->s_v57);
	free(p);
}

u_smpLoopEnv_g* u_smpLoopEnv_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_smpLoopEnv_g* p = (u_smpLoopEnv_g*)calloc(1, sizeof(u_smpLoopEnv_g));
	if (!p) return nullptr;
	p->funs = u_smpLoopEnv_g_funs;
	p->nd0 = (i32)(3 * a[0]); p->nd0p = (p->nd0 + 3) & ~3; // 3*voices
	p->nd1 = (i32)(a[0]); p->nd1p = (p->nd1 + 3) & ~3; // voices
	p->nv = (i32)(a[0]); p->nvp = (p->nv + 3) & ~3; // voices: voices
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * (p->nvp * 3), sizeof(f32))) != nullptr;
	ok &= (p->bt65 = (f32*)calloc((size_t)maxBlock * (p->nvp * 2), sizeof(f32))) != nullptr;
	ok &= (p->voice_v1 = (decltype(p->voice_v1))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v1))) != nullptr;
	ok &= (p->voice_v18 = (decltype(p->voice_v18))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v18))) != nullptr;
	ok &= (p->voice_v36 = (decltype(p->voice_v36))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v36))) != nullptr;
	ok &= (p->voice_v2 = (decltype(p->voice_v2))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v2))) != nullptr;
	ok &= (p->voice_v61 = (decltype(p->voice_v61))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v61))) != nullptr;
	ok &= (p->voice_v62 = (decltype(p->voice_v62))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v62))) != nullptr;
	ok &= (p->voice_v4 = (decltype(p->voice_v4))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v4))) != nullptr;
	ok &= (p->voice_v24 = (decltype(p->voice_v24))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v24))) != nullptr;
	ok &= (p->voice_v9 = (decltype(p->voice_v9))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v9))) != nullptr;
	ok &= (p->voice_v14 = (decltype(p->voice_v14))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v14))) != nullptr;
	ok &= (p->voice_v26 = (decltype(p->voice_v26))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v26))) != nullptr;
	ok &= (p->voice_v34 = (decltype(p->voice_v34))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v34))) != nullptr;
	ok &= (p->voice_v55 = (decltype(p->voice_v55))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v55))) != nullptr;
	ok &= (p->voice_v17 = (decltype(p->voice_v17))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v17))) != nullptr;
	ok &= (p->voice_v40 = (decltype(p->voice_v40))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v40))) != nullptr;
	ok &= (p->voice_v3 = (decltype(p->voice_v3))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v3))) != nullptr;
	ok &= (p->voice_v47 = (decltype(p->voice_v47))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v47))) != nullptr;
	ok &= (p->voice_v45 = (decltype(p->voice_v45))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v45))) != nullptr;
	ok &= (p->voice_d0 = (decltype(p->voice_d0))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d0))) != nullptr;
	ok &= (p->voice_d0_mask = (decltype(p->voice_d0_mask))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d0_mask))) != nullptr;
	ok &= (p->voice_d1 = (decltype(p->voice_d1))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d1))) != nullptr;
	ok &= (p->voice_d1_mask = (decltype(p->voice_d1_mask))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d1_mask))) != nullptr;
	ok &= (p->voice_lu4_p = (decltype(p->voice_lu4_p))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_lu4_p))) != nullptr;
	ok &= (p->voice_lu4_v = (decltype(p->voice_lu4_v))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_lu4_v))) != nullptr;
	ok &= (p->voice_lu4_buf = (decltype(p->voice_lu4_buf))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_lu4_buf))) != nullptr;
	ok &= (p->voice_lu4_rootKey = (decltype(p->voice_lu4_rootKey))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_lu4_rootKey))) != nullptr;
	ok &= (p->voice_lu4_sr = (decltype(p->voice_lu4_sr))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_lu4_sr))) != nullptr;
	ok &= (p->voice_lu4_len = (decltype(p->voice_lu4_len))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_lu4_len))) != nullptr;
	ok &= (p->voice_lu4_loopStart = (decltype(p->voice_lu4_loopStart))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_lu4_loopStart))) != nullptr;
	ok &= (p->voice_lu4_loopEnd = (decltype(p->voice_lu4_loopEnd))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_lu4_loopEnd))) != nullptr;
	ok &= (p->voice_lu4_hasLoop = (decltype(p->voice_lu4_hasLoop))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_lu4_hasLoop))) != nullptr;
	ok &= (p->vidle = (decltype(p->vidle))voice_calloc((size_t)p->nvp * 1, sizeof(*p->vidle))) != nullptr;
	ok &= (p->vsilent = (decltype(p->vsilent))voice_calloc((size_t)p->nvp * 1, sizeof(*p->vsilent))) != nullptr;
	ok &= (p->vdone = (decltype(p->vdone))voice_calloc((size_t)p->nvp * 1, sizeof(*p->vdone))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)p->nvp * 3, sizeof(*p->pgv1))) != nullptr;
	ok &= (p->pg_vforce = (decltype(p->pg_vforce))voice_calloc((size_t)p->nvp * 1, sizeof(*p->pg_vforce))) != nullptr;
	ok &= (p->s_vidle = (decltype(p->s_vidle))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_vidle))) != nullptr;
	ok &= (p->s_vlive = (decltype(p->s_vlive))voice_calloc((size_t)p->nvp * 2, sizeof(*p->s_vlive))) != nullptr;
	ok &= (p->s_vgoff = (decltype(p->s_vgoff))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_vgoff))) != nullptr;
	ok &= (p->s_vpeak = (decltype(p->s_vpeak))voice_calloc((size_t)p->nvp * 2, sizeof(*p->s_vpeak))) != nullptr;
	ok &= (p->s_pgd1 = (decltype(p->s_pgd1))voice_calloc((size_t)p->nvp * 3, sizeof(*p->s_pgd1))) != nullptr;
	ok &= (p->s_pg0 = (decltype(p->s_pg0))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg0))) != nullptr;
	ok &= (p->s_pg1 = (decltype(p->s_pg1))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg1))) != nullptr;
	ok &= (p->s_pg2 = (decltype(p->s_pg2))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg2))) != nullptr;
	ok &= (p->s_pg4 = (decltype(p->s_pg4))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg4))) != nullptr;
	ok &= (p->s_v19 = (decltype(p->s_v19))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_v19))) != nullptr;
	ok &= (p->s_v51 = (decltype(p->s_v51))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_v51))) != nullptr;
	ok &= (p->s_v57 = (decltype(p->s_v57))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_v57))) != nullptr;
	if (!ok) { u_smpLoopEnv_g_release(p); return nullptr; }
	// the padding voices are idle for good
	for (int v = p->nv; v < p->nvp; ++v) p->vidle[v] = 1;
	return p;
}

u_smpLoopEnv_g* u_smpLoopEnv_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {8};
	return u_smpLoopEnv_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_smpLoopEnv_g_free(u_smpLoopEnv_g* p) {
	tzpl_SErr u_smpLoopEnv_g_uninit(u_smpLoopEnv_g* p);
	u_smpLoopEnv_g_uninit(p);
	u_smpLoopEnv_g_release(p);
	return tzpl_errNone;
}

static void u_smpLoopEnv_g_lu4_resolve(u_smpLoopEnv_g* p, int v) {
	tzpl_SampleBank* bk = p->bank0;
	int idx = bk ? bk->map[p->voice_lu4_p[v] * 128 + p->voice_lu4_v[v]] : TZPL_SAMPLEBANK_UNMAPPED;
	if (idx == TZPL_SAMPLEBANK_UNMAPPED) {
		p->voice_lu4_buf[v] = nullptr;
		p->voice_lu4_rootKey[v] = 0.0f;
		p->voice_lu4_sr[v] = 0.0;
		p->voice_lu4_len[v] = 0.0;
		p->voice_lu4_loopStart[v] = 0.0;
		p->voice_lu4_loopEnd[v] = 0.0;
		p->voice_lu4_hasLoop[v] = 0;
	} else {
		tzpl_SampleBankEntry* e = &bk->samples[idx];
		p->voice_lu4_buf[v] = e->buf;
		p->voice_lu4_rootKey[v] = e->rootKey;
		p->voice_lu4_sr[v] = e->sampleRate;
		p->voice_lu4_len[v] = e->buf ? (f64)e->buf->length : 0.0;
		p->voice_lu4_loopStart[v] = e->loopStart;
		p->voice_lu4_loopEnd[v] = e->loopEnd;
		p->voice_lu4_hasLoop[v] = e->hasLoop;
	}
}

static inline void u_smpLoopEnv_g_gather(u_smpLoopEnv_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, (p->nvp * 3), from, count, p->bin1);
}

static inline void u_smpLoopEnv_g_scatter(u_smpLoopEnv_g* p, i32 from, i32 count) {
}

tzpl_SErr u_smpLoopEnv_g_init(u_smpLoopEnv_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	f32* in1 = p->bin1; (void)in1;

	// LOOP  4 [] Init 1
	// SIMD 4x (flat voice)
	for (usize i = 0; i < p->nvp; i += 4) {
		*(f64x4*)(&p->voice_v17[i]) = convert<f64>((f32x4)((f32)(p->sd))); // 8 Rate
		*(f32x4*)(&p->voice_v40[i]) = (f32x4)((f32)(p->fs)); // 18 Rate
	}

	p->bank0 = nullptr;

	// LOOP  2 [0 1] Reset 1
	for (int i = 0; i < p->nvp; ++i) {
		p->voice_lu4_p[i] = std::min(std::max((i32)(in1[(i) * 3 + 1] + 0.5f), 0), 127); // 3 BankLookup
		p->voice_lu4_v[i] = std::min(std::max((i32)(in1[(i) * 3 + 2] + 0.5f), 0), 127);
		u_smpLoopEnv_g_lu4_resolve(p, i);
		p->voice_v24[i] = p->voice_lu4_hasLoop[i]; // 4 Rate
		p->voice_v9[i] = -f64(p->voice_lu4_rootKey[i]); // 6 Rate
		p->voice_v14[i] = p->voice_lu4_sr[i]; // 7 Rate
		p->voice_v26[i] = p->voice_lu4_loopEnd[i]; // 11 Rate
		p->voice_v34[i] = (p->voice_lu4_loopStart[i] - p->voice_v26[i]); // 12 Rate
		p->voice_v55[i] = p->voice_lu4_len[i]; // 22 Rate
	}

	memset(p->pgv0, 0xff, sizeof(p->pgv0));
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nvp * 3);
	p->pg_first = 1;
	memset(p->pg_vforce, 1, (size_t)p->nvp);
	return tzpl_errNone;
}

tzpl_SErr u_smpLoopEnv_g_uninit(u_smpLoopEnv_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_smpLoopEnv_g_reset(u_smpLoopEnv_g* p) {
	tzpl_SampleBank* save_bank0 = p->bank0;
	u_smpLoopEnv_g_uninit(p);
	u_smpLoopEnv_g_init(p);
	p->bank0 = save_bank0;
	return tzpl_errNone;
}

static inline void u_smpLoopEnv_g_processVoices(u_smpLoopEnv_g* p, i32 off, i32 n, const i32 h_nv, const i32 h_nvp,
		decltype(u_smpLoopEnv_g::voice_lu4_buf) const h_voice_lu4_buf,
		decltype(u_smpLoopEnv_g::voice_v18) const h_voice_v18,
		decltype(u_smpLoopEnv_g::voice_v36) const h_voice_v36,
		decltype(u_smpLoopEnv_g::voice_v61) const h_voice_v61,
		decltype(u_smpLoopEnv_g::voice_v62) const h_voice_v62,
		decltype(u_smpLoopEnv_g::voice_v24) const h_voice_v24,
		decltype(u_smpLoopEnv_g::voice_v14) const h_voice_v14,
		decltype(u_smpLoopEnv_g::voice_v26) const h_voice_v26,
		decltype(u_smpLoopEnv_g::voice_v34) const h_voice_v34,
		decltype(u_smpLoopEnv_g::voice_v55) const h_voice_v55,
		decltype(u_smpLoopEnv_g::voice_v17) const h_voice_v17,
		decltype(u_smpLoopEnv_g::voice_v40) const h_voice_v40,
		decltype(u_smpLoopEnv_g::voice_v47) const h_voice_v47,
		decltype(u_smpLoopEnv_g::voice_v45) const h_voice_v45,
		decltype(u_smpLoopEnv_g::pg_vforce) const h_pg_vforce,
		decltype(u_smpLoopEnv_g::voice_v1) const h_voice_v1,
		decltype(u_smpLoopEnv_g::voice_v2) const h_voice_v2,
		decltype(u_smpLoopEnv_g::voice_v9) const h_voice_v9,
		decltype(u_smpLoopEnv_g::voice_v3) const h_voice_v3,
		decltype(u_smpLoopEnv_g::voice_d0) const h_voice_d0,
		decltype(u_smpLoopEnv_g::voice_d1) const h_voice_d1,
		decltype(u_smpLoopEnv_g::vsilent) const h_vsilent,
		decltype(u_smpLoopEnv_g::s_vidle) const h_s_vidle,
		decltype(u_smpLoopEnv_g::s_vlive) const h_s_vlive,
		decltype(u_smpLoopEnv_g::s_vgoff) const h_s_vgoff,
		decltype(u_smpLoopEnv_g::s_vpeak) const h_s_vpeak,
		decltype(u_smpLoopEnv_g::s_pgd1) const h_s_pgd1,
		decltype(u_smpLoopEnv_g::vidle) const h_vidle,
		decltype(u_smpLoopEnv_g::s_pg0) const h_s_pg0,
		decltype(u_smpLoopEnv_g::s_pg1) const h_s_pg1,
		decltype(u_smpLoopEnv_g::s_pg2) const h_s_pg2,
		decltype(u_smpLoopEnv_g::s_pg4) const h_s_pg4,
		decltype(u_smpLoopEnv_g::s_v19) const h_s_v19,
		decltype(u_smpLoopEnv_g::s_v51) const h_s_v51,
		decltype(u_smpLoopEnv_g::s_v57) const h_s_v57,
		decltype(u_smpLoopEnv_g::pgv1) const h_pgv1) {
	(void)h_nv; (void)h_nvp;
	const i32 mb = p->maxBlock; (void)mb;
	// idle voices (copied: resetVoice runs between calls)
	u8* vidle = h_s_vidle;
	std::memcpy(vidle, h_vidle, (size_t)h_nvp);
	f32* vlive = h_s_vlive;
	for (int k = 0; k < h_nvp * 2; ++k) vlive[k] = vidle[k / 2] ? 0.0f : 1.0f;
	u8* vgoff = h_s_vgoff;
	for (int v = 0; v < h_nv; ++v) vgoff[v] = p->ins[1].isConst[v * 3] && ((const f32*)p->ins[1].chans[v * 3])[off + n - 1] <= 0.0f;
	bool vtrack = false;
	for (int v = 0; v < h_nv; ++v) vtrack |= vgoff[v] && !vidle[v];
	f32* vpeak = h_s_vpeak; std::memset(vpeak, 0, sizeof(f32) * (size_t)h_nvp * 2);
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd0 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[0].isConst[c];
		u32 v = p->ins[0].version[c];
		u8 d = !k ? 2 : (v != p->pgv0[c] ? 1 : 0);
		if (d > pgd0) pgd0 = d;
		p->pgv0[c] = k ? v : 0xffffffffu;
	}
	u8* pgd1 = h_s_pgd1;
	u8 pgd1_any = 0;
	for (int c = 0; c < h_nv * 3; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != h_pgv1[c] ? 1 : 0);
		pgd1[c] = d;
		if (d > pgd1_any) pgd1_any = d;
		h_pgv1[c] = k ? v : 0xffffffffu;
	}
	u8* pg0 = h_s_pg0;
	u8 pg0_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, h_pg_vforce[v]});
		m = std::max(m, pgd1[v * 3 + 1]);
		pg0[v] = m;
		if (m > pg0_any) pg0_any = m;
	}
	u8* pg1 = h_s_pg1;
	u8 pg1_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, h_pg_vforce[v]});
		m = std::max(m, pgd1[v * 3 + 2]);
		pg1[v] = m;
		if (m > pg1_any) pg1_any = m;
	}
	u8* pg2 = h_s_pg2;
	u8 pg2_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, h_pg_vforce[v]});
		m = std::max(m, pgd1[v * 3 + 0]);
		pg2[v] = m;
		if (m > pg2_any) pg2_any = m;
	}
	u8 pg3 = std::max<u8>({p->pg_first, pgd0});
	u8* pg4 = h_s_pg4;
	u8 pg4_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd0, h_pg_vforce[v]});
		pg4[v] = m;
		if (m > pg4_any) pg4_any = m;
	}
	i32 pgS3 = pg3 == 2;
	if (p->pg_first || pgd1_any) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, (h_nvp * 3), off, n, p->bin1);
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_v65 = p->bt65;
	for (usize G = 0; G < h_nvp; G += 4) {
		if (all_idle<4>(&vidle[G])) {
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* v65 = r_v65 + (bi) * (h_nvp * 2);
			for (usize k = G * 2; k < G * 2 + 8; ++k) v65[k] = 0;
		}
		continue;
		}
		const i64 o_v1 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v1[0])> l_voice_v1[4 * (1)];
		std::memcpy(l_voice_v1, &h_voice_v1[o_v1], sizeof l_voice_v1);
		const i64 o_v18 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v18[0])> l_voice_v18[4 * (1)];
		std::memcpy(l_voice_v18, &h_voice_v18[o_v18], sizeof l_voice_v18);
		const i64 o_v9 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v9[0])> l_voice_v9[4 * (1)];
		std::memcpy(l_voice_v9, &h_voice_v9[o_v9], sizeof l_voice_v9);
		const i64 o_v14 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v14[0])> l_voice_v14[4 * (1)];
		std::memcpy(l_voice_v14, &h_voice_v14[o_v14], sizeof l_voice_v14);
		const i64 o_v17 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v17[0])> l_voice_v17[4 * (1)];
		std::memcpy(l_voice_v17, &h_voice_v17[o_v17], sizeof l_voice_v17);
		const i64 o_v36 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v36[0])> l_voice_v36[4 * (1)];
		std::memcpy(l_voice_v36, &h_voice_v36[o_v36], sizeof l_voice_v36);
		const i64 o_v34 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v34[0])> l_voice_v34[4 * (1)];
		std::memcpy(l_voice_v34, &h_voice_v34[o_v34], sizeof l_voice_v34);
		const i64 o_v2 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v2[0])> l_voice_v2[4 * (1)];
		std::memcpy(l_voice_v2, &h_voice_v2[o_v2], sizeof l_voice_v2);
		const i64 o_v61 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v61[0])> l_voice_v61[4 * (1)];
		std::memcpy(l_voice_v61, &h_voice_v61[o_v61], sizeof l_voice_v61);
		const i64 o_v62 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v62[0])> l_voice_v62[4 * (1)];
		std::memcpy(l_voice_v62, &h_voice_v62[o_v62], sizeof l_voice_v62);
		const i64 o_v3 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v3[0])> l_voice_v3[4 * (1)];
		std::memcpy(l_voice_v3, &h_voice_v3[o_v3], sizeof l_voice_v3);
		const i64 o_v47 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v47[0])> l_voice_v47[4 * (1)];
		std::memcpy(l_voice_v47, &h_voice_v47[o_v47], sizeof l_voice_v47);
		const i64 o_v45 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v45[0])> l_voice_v45[4 * (1)];
		std::memcpy(l_voice_v45, &h_voice_v45[o_v45], sizeof l_voice_v45);
		const i64 o_v40 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v40[0])> l_voice_v40[4 * (1)];
		std::memcpy(l_voice_v40, &h_voice_v40[o_v40], sizeof l_voice_v40);
		const i64 o_d0 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_d0[0])> l_voice_d0[4 * (1)];
		std::memcpy(l_voice_d0, &h_voice_d0[o_d0], sizeof l_voice_d0);
		const i64 o_v24 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v24[0])> l_voice_v24[4 * (1)];
		std::memcpy(l_voice_v24, &h_voice_v24[o_v24], sizeof l_voice_v24);
		const i64 o_v26 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v26[0])> l_voice_v26[4 * (1)];
		std::memcpy(l_voice_v26, &h_voice_v26[o_v26], sizeof l_voice_v26);
		const i64 o_d1 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_d1[0])> l_voice_d1[4 * (1)];
		std::memcpy(l_voice_d1, &h_voice_d1[o_d1], sizeof l_voice_d1);
		const i64 o_v55 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v55[0])> l_voice_v55[4 * (1)];
		std::memcpy(l_voice_v55, &h_voice_v55[o_v55], sizeof l_voice_v55);
		const i64 o_lu4_buf = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_lu4_buf[0])> l_voice_lu4_buf[4 * (1)];
		std::memcpy(l_voice_lu4_buf, &h_voice_lu4_buf[o_lu4_buf], sizeof l_voice_lu4_buf);
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in1 = r_in1 + (bi) * (h_nvp * 3);
		f32* v65 = r_v65 + (bi) * (h_nvp * 2);

			// LOOP  9 [8] Audio voices x 2
			if (pg0_any == 2 || (pg0_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg0[vi] == 2 || (pg0[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  0 [2 4] Block 1
				{ int i = vi;
					l_voice_v1[(i) - o_v1] = in1[(i) * 3 + 1]; // 1 Input
					l_voice_v18[(i) - o_v18] = ((std::exp2(((l_voice_v9[(i) - o_v9] + f64(l_voice_v1[(i) - o_v1])) * 0.08333333333333333)) * l_voice_v14[(i) - o_v14]) * l_voice_v17[(i) - o_v17]); // 9 Rate
					l_voice_v36[(i) - o_v36] = (l_voice_v18[(i) - o_v18] + l_voice_v34[(i) - o_v34]); // 13 Rate
				}

			}
			if (pg1_any == 2 || (pg1_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg1[vi] == 2 || (pg1[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  1 [] Block 1
				{ int i = vi;
					l_voice_v2[(i) - o_v2] = in1[(i) * 3 + 2]; // 2 Input
					l_voice_v61[(i) - o_v61] = (l_voice_v2[(i) - o_v2] * 0.007874016f); // 24 Rate
					l_voice_v62[(i) - o_v62] = (l_voice_v61[(i) - o_v61] * l_voice_v61[(i) - o_v61]); // 25 Rate
				}

			}
			if (pg2_any == 2 || (pg2_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg2[vi] == 2 || (pg2[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  5 [] Block 1
				{ int i = vi;
					l_voice_v3[(i) - o_v3] = in1[(i) * 3 + 0]; // 15 Input
					l_voice_v47[(i) - o_v47] = (l_voice_v3[(i) - o_v3] > 0.0f); // 16 Rate
				}

			}
			if (pg4_any == 2 || (pg4_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg4[vi] == 2 || (pg4[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  7 [4 6] Block 1
				{ int i = vi;
					l_voice_v45[(i) - o_v45] = std::pow(0.01f, (1.0f / (in0[0] * l_voice_v40[(i) - o_v40]))); // 19 Rate
				}

			}
			
			// LOOP  3 [0 2 5 7] Audio 1
	f64* v19 = h_s_v19;
	f32* v51 = h_s_v51;
	f32* v57 = h_s_v57;

			for (usize i = G * 1; i < G * 1 + 4; ++i) {
				if (vidle[i]) { continue; }
				v19[i] = l_voice_d0[(i) - o_d0]; // 5 Broadcast
				f64 v20 = (v19[i] + l_voice_v18[(i) - o_v18]); // 10 FanOut
				l_voice_d0[(i) - o_d0] = ((l_voice_v24[(i) - o_v24] * (v20 >= l_voice_v26[(i) - o_v26])) ? (l_voice_v36[(i) - o_v36] + v19[i]) : v20); // 14
				v51[i] = (l_voice_v47[(i) - o_v47] ? 1.0f : (l_voice_v45[(i) - o_v45] * l_voice_d1[(i) - o_d1])); // 20 Broadcast
				l_voice_d1[(i) - o_d1] = v51[i]; // 21
				v57[i] = f32((v19[i] < l_voice_v55[(i) - o_v55])); // 23 Broadcast
			}


			// LOOP  8 [1 2 3] Audio 2
			for (usize i = G * 2; i < G * 2 + 8; ++i) {
				if (vidle[i >> 1]) { v65[i] = 0; continue; }
				f32 v63 = (((f32((l_voice_lu4_buf[((i >> 1)) - o_lu4_buf] ? tzpl_buf_cubic(l_voice_lu4_buf[((i >> 1)) - o_lu4_buf]->data[tzpl_buf_chan(i % 2, l_voice_lu4_buf[((i >> 1)) - o_lu4_buf]->chans)], l_voice_lu4_buf[((i >> 1)) - o_lu4_buf]->length, f64(v19[i >> 1])) : 0.0)) * v57[i >> 1]) * v51[i >> 1]) * l_voice_v62[(i >> 1) - o_v62]); // 26 Temp
				v65[i] = live_peak1(vtrack, vlive[(i)], vpeak[(i)], v63);
			}


		}
		std::memcpy(&h_voice_v1[o_v1], l_voice_v1, sizeof l_voice_v1);
		std::memcpy(&h_voice_v18[o_v18], l_voice_v18, sizeof l_voice_v18);
		std::memcpy(&h_voice_v9[o_v9], l_voice_v9, sizeof l_voice_v9);
		std::memcpy(&h_voice_v14[o_v14], l_voice_v14, sizeof l_voice_v14);
		std::memcpy(&h_voice_v17[o_v17], l_voice_v17, sizeof l_voice_v17);
		std::memcpy(&h_voice_v36[o_v36], l_voice_v36, sizeof l_voice_v36);
		std::memcpy(&h_voice_v34[o_v34], l_voice_v34, sizeof l_voice_v34);
		std::memcpy(&h_voice_v2[o_v2], l_voice_v2, sizeof l_voice_v2);
		std::memcpy(&h_voice_v61[o_v61], l_voice_v61, sizeof l_voice_v61);
		std::memcpy(&h_voice_v62[o_v62], l_voice_v62, sizeof l_voice_v62);
		std::memcpy(&h_voice_v3[o_v3], l_voice_v3, sizeof l_voice_v3);
		std::memcpy(&h_voice_v47[o_v47], l_voice_v47, sizeof l_voice_v47);
		std::memcpy(&h_voice_v45[o_v45], l_voice_v45, sizeof l_voice_v45);
		std::memcpy(&h_voice_v40[o_v40], l_voice_v40, sizeof l_voice_v40);
		std::memcpy(&h_voice_d0[o_d0], l_voice_d0, sizeof l_voice_d0);
		std::memcpy(&h_voice_v24[o_v24], l_voice_v24, sizeof l_voice_v24);
		std::memcpy(&h_voice_v26[o_v26], l_voice_v26, sizeof l_voice_v26);
		std::memcpy(&h_voice_d1[o_d1], l_voice_d1, sizeof l_voice_d1);
		std::memcpy(&h_voice_v55[o_v55], l_voice_v55, sizeof l_voice_v55);
		std::memcpy(&h_voice_lu4_buf[o_lu4_buf], l_voice_lu4_buf, sizeof l_voice_lu4_buf);
	}
	}
	{
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v65 = p->bt65;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v65 = r_v65 + (bi) * (h_nvp * 2);

		// LOOP 10 [9] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v67 = [&]{ f32 z = v65[i]; for (usize _k67 = 1; _k67 < (usize)p->nd1; ++_k67) { z = (z + v65[(i + _k67 * 2)]); } return z; }(); // 29 SeparateLoop
			r_out0[i][bi] = v67; // 30 Sink outlet
		}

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
		for (int c = 0; c < 2; ++c) pk = std::max(pk, vpeak[v * 2 + c]);
		if (pk < 1e-6f) {
			h_vsilent[v] += n;
			if (h_vsilent[v] >= (i64)(0.2 * p->fs)) h_vidle[v] = 1;
		} else {
			h_vsilent[v] = 0;
		}
	}
	u_smpLoopEnv_g_scatter(p, off, n);
	p->pg_first = 0;
	memset(h_pg_vforce, 0, (size_t)h_nvp);
}

void u_smpLoopEnv_g_process(u_smpLoopEnv_g* p, i32 off, i32 n) {
	u_smpLoopEnv_g_processVoices(p, off, n, p->nv, p->nvp, p->voice_lu4_buf, p->voice_v18, p->voice_v36, p->voice_v61, p->voice_v62, p->voice_v24, p->voice_v14, p->voice_v26, p->voice_v34, p->voice_v55, p->voice_v17, p->voice_v40, p->voice_v47, p->voice_v45, p->pg_vforce, p->voice_v1, p->voice_v2, p->voice_v9, p->voice_v3, p->voice_d0, p->voice_d1, p->vsilent, p->s_vidle, p->s_vlive, p->s_vgoff, p->s_vpeak, p->s_pgd1, p->vidle, p->s_pg0, p->s_pg1, p->s_pg2, p->s_pg4, p->s_v19, p->s_v51, p->s_v57, p->pgv1);
}

tzpl_SErr u_smpLoopEnv_g_resetVoice(u_smpLoopEnv_g* p, i32 vi, i32 off) {
	if (vi < 0 || vi >= p->nv) return tzpl_errNoteNotFound;
	u_smpLoopEnv_g_gather(p, off, 1);
	f32* in0 = (f32*)p->ins[0].chans[0] + off;
	f32* in1 = p->bin1 + off * (p->nvp * 3);
	p->pg_vforce[vi] = 1;
	p->vidle[vi] = 0; p->vsilent[vi] = 0; p->vdone[vi] = 0.0f;
	p->voice_v1[vi] = 0;
	p->voice_v18[vi] = 0;
	p->voice_v36[vi] = 0;
	p->voice_v2[vi] = 0;
	p->voice_v61[vi] = 0;
	p->voice_v62[vi] = 0;
	p->voice_v4[vi] = 0;
	p->voice_v24[vi] = 0;
	p->voice_v9[vi] = 0;
	p->voice_v14[vi] = 0;
	p->voice_v26[vi] = 0;
	p->voice_v34[vi] = 0;
	p->voice_v55[vi] = 0;
	p->voice_v3[vi] = 0;
	p->voice_v47[vi] = 0;
	p->voice_v45[vi] = 0;
	p->voice_d0[vi] = 0;
	p->voice_d1[vi] = 0;

	// LOOP  2 [0 1] Reset 1
	{ int i = vi;
		p->voice_lu4_p[i] = std::min(std::max((i32)(in1[(i) * 3 + 1] + 0.5f), 0), 127); // 3 BankLookup
		p->voice_lu4_v[i] = std::min(std::max((i32)(in1[(i) * 3 + 2] + 0.5f), 0), 127);
		u_smpLoopEnv_g_lu4_resolve(p, i);
		p->voice_v24[i] = p->voice_lu4_hasLoop[i]; // 4 Rate
		p->voice_v9[i] = -f64(p->voice_lu4_rootKey[i]); // 6 Rate
		p->voice_v14[i] = p->voice_lu4_sr[i]; // 7 Rate
		p->voice_v26[i] = p->voice_lu4_loopEnd[i]; // 11 Rate
		p->voice_v34[i] = (p->voice_lu4_loopStart[i] - p->voice_v26[i]); // 12 Rate
		p->voice_v55[i] = p->voice_lu4_len[i]; // 22 Rate
	}

	return tzpl_errNone;
}

tzpl_SampleBank* u_smpLoopEnv_g_swapSampleBank(u_smpLoopEnv_g* p, i64 bankID, tzpl_SampleBank* newBank) {
	tzpl_SampleBank* old = nullptr;
	switch (bankID) {
		case 0:
			old = p->bank0; p->bank0 = newBank;
			for (int v = 0; v < p->nvp; ++v) u_smpLoopEnv_g_lu4_resolve(p, v);
			break;
	}
	return old;
}

tzpl_SampleBank* swapSampleBank(tzpl_SynthData* p, int64_t bankID, tzpl_SampleBank* newBank) {
	return u_smpLoopEnv_g_swapSampleBank((u_smpLoopEnv_g*)p, bankID, newBank);
}

tzpl_SynthFuns u_smpLoopEnv_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_smpLoopEnv_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_smpLoopEnv_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_smpLoopEnv_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_smpLoopEnv_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_smpLoopEnv_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_smpLoopEnv_g_process,
	.resetVoice = (tzpl_SErr (*)(tzpl_SynthData*, int32_t, int32_t))u_smpLoopEnv_g_resetVoice,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_smpLoopEnv_g";
	def.funs = u_smpLoopEnv_g_funs;
	def.num_ins = 2;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"release", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.02, 8.0, 0.4, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"notes", {{{1, 1, 8, 3}, 2}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	def.voiced = 1;
	def.maxVoices = 8;
	static const float noteDefaults[] = {0.0f, 60.0f, 100.0f};
	def.noteDefaults = noteDefaults;
	return def;
}


static tzpl_SErr u_smpLoopEnv_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	(void)ins; (void)outs;
	ins[0].dims[0] = (uint32_t)(1);
	ins[0].dims[1] = (uint32_t)(1);
	ins[0].dims[2] = (uint32_t)(1);
	ins[0].dims[3] = (uint32_t)(1);
	ins[0].rank = 0;
	if (3 * a[0] > 65536) return tzpl_errResourceLimit;
	ins[1].dims[0] = (uint32_t)(1);
	ins[1].dims[1] = (uint32_t)(1);
	ins[1].dims[2] = (uint32_t)(a[0]);
	ins[1].dims[3] = (uint32_t)(3);
	ins[1].rank = 2;
	outs[0].dims[0] = (uint32_t)(1);
	outs[0].dims[1] = (uint32_t)(1);
	outs[0].dims[2] = (uint32_t)(1);
	outs[0].dims[3] = (uint32_t)(2);
	outs[0].rank = 1;
	return tzpl_errNone;
}

tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = { {"voices", 8} };
	tzpl_ArgDefList list = {1, args, u_smpLoopEnv_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_smpLoopEnv_g_allocArgs};
	return list;
}

tzpl_SampleBankDefList loadSampleBankDefs() {
	tzpl_SampleBankDefList list;
	list.num_banks = 1;
	list.banks = (tzpl_SampleBankDef*)calloc(list.num_banks, sizeof(tzpl_SampleBankDef));
	list.banks[0] = {"bank0", 0};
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
		{"pitch", 1, 1, {0.0, 127.0, 60.0, 0.0, (tzpl_ControlWarp)1, tzpl_ckContinuous}, 0},
		{"vel", 2, 1, {0.0, 127.0, 100.0, 0.0, (tzpl_ControlWarp)1, tzpl_ckContinuous}, 0},
	};
	tzpl_NoteParamDefList list = {3, params};
	return list;
}




} // namespace tzplv_u_smpLoopEnv_g

namespace {
struct u_smpLoopEnv_Variants {
	tzpl_SynthDef defs[1];
	u_smpLoopEnv_Variants() {
		defs[0] = tzplv_u_smpLoopEnv_0::load();
	}
};
u_smpLoopEnv_Variants const& u_smpLoopEnv_variants() { static u_smpLoopEnv_Variants v; return v; }
const int64_t u_smpLoopEnv_variantArgs[1][1] = {
	{8},
};
int u_smpLoopEnv_findVariant(const int64_t* a) {
	for (int k = 0; k < 1; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_smpLoopEnv_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_smpLoopEnv_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	int k = u_smpLoopEnv_findVariant(a);
	if (k < 0) return tzplv_u_smpLoopEnv_g::loadArgDefs().shapes(a, ins, outs);
	tzpl_SynthDef const& d = u_smpLoopEnv_variants().defs[k];
	for (int i = 0; i < d.num_ins; ++i) ins[i] = d.ins[i].type.shape;
	for (int i = 0; i < d.num_outs; ++i) outs[i] = d.outs[i].type.shape;
	return tzpl_errNone;
}

static tzpl_SynthData* u_smpLoopEnv_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_smpLoopEnv_findVariant(a);
	if (k < 0) return tzplv_u_smpLoopEnv_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_smpLoopEnv_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_smpLoopEnv_variants().defs[0];
	def.name = "u_smpLoopEnv";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"voices", 8},
	};
	tzpl_ArgDefList list = {1, args, u_smpLoopEnv_shapes, u_smpLoopEnv_allocArgs};
	return list;
}

static tzpl_SampleBankDefList loadSampleBankDefs() { return tzplv_u_smpLoopEnv_0::loadSampleBankDefs(); }

static tzpl_TagList loadTags() { return tzplv_u_smpLoopEnv_0::loadTags(); }

static tzpl_NoteParamDefList loadNoteParamDefs() { return tzplv_u_smpLoopEnv_0::loadNoteParamDefs(); }

static tzpl_SampleBank* swapSampleBank(tzpl_SynthData* p, int64_t bankID, tzpl_SampleBank* newBank) {
	if (p->funs.process == u_smpLoopEnv_variants().defs[0].funs.process) return tzplv_u_smpLoopEnv_0::swapSampleBank(p, bankID, newBank);
	if (p->funs.process == tzplv_u_smpLoopEnv_g::load().funs.process) return tzplv_u_smpLoopEnv_g::swapSampleBank(p, bankID, newBank);
	return newBank;
}

extern "C" const tzpl_StaticPlugin tzplp_u_smpLoopEnv = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	loadSampleBankDefs,
	loadTags,
	swapSampleBank,
	nullptr,
	loadArgDefs,
	loadNoteParamDefs,
};
