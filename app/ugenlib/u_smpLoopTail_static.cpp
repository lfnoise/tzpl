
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

// ---- variant 0: u_smpLoopTail(8)
namespace tzplv_u_smpLoopTail_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_smpLoopTail_v0_funs;

typedef struct u_smpLoopTail_v0 {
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

	// block buffers (maxBlock rows)
	f32* bt49;

	f32 voice_v0[8];
	f64 voice_v17[8];
	f64 voice_v34[8];
	f32 voice_v1[8];
	f32 voice_v45[8];
	f32 voice_v46[8];
	i32 voice_v3[8];
	i32 voice_v22[8];
	f64 voice_v8[8];
	f64 voice_v13[8];
	f64 voice_v24[8];
	f64 voice_v32[8];
	f64 voice_v40[8];
	f32 voice_v2[8];
	i32 voice_v23[8];
	f64 voice_v16[8];
	// per-voice delays (SoA)
	f64 voice_d0[8];

	u64 voice_d0_mask[8];
	i32 voice_lu3_p[8];
	i32 voice_lu3_v[8];
	tzpl_Buffer* voice_lu3_buf[8];
	f32 voice_lu3_rootKey[8];
	f64 voice_lu3_sr[8];
	f64 voice_lu3_len[8];
	f64 voice_lu3_loopStart[8];
	f64 voice_lu3_loopEnd[8];
	i32 voice_lu3_hasLoop[8];

	// idle voices: skipped until their next note
	u8 vidle[8];
	i64 vsilent[8];
	f32 vdone[8];

	tzpl_SampleBank* bank0;
	// parameter groups: cached source versions
	u32 pgv0[24];
	u8 pg_first;
	u8 pg_vforce[8];

} u_smpLoopTail_v0;

u_smpLoopTail_v0* u_smpLoopTail_v0_alloc(int32_t maxBlock) {
	u_smpLoopTail_v0* p = (u_smpLoopTail_v0*)calloc(1, sizeof(u_smpLoopTail_v0));
	p->funs = u_smpLoopTail_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin0 = (f32*)calloc((size_t)maxBlock * 24, sizeof(f32));
	p->bt49 = (f32*)calloc((size_t)maxBlock * 16, sizeof(f32));
	return p;
}

tzpl_SErr u_smpLoopTail_v0_free(u_smpLoopTail_v0* p) {
	tzpl_SErr u_smpLoopTail_v0_uninit(u_smpLoopTail_v0* p);
	u_smpLoopTail_v0_uninit(p);
	free(p->bin0);
	free(p->bt49);
	free(p);
	return tzpl_errNone;
}

static void u_smpLoopTail_v0_lu3_resolve(u_smpLoopTail_v0* p, int v) {
	tzpl_SampleBank* bk = p->bank0;
	int idx = bk ? bk->map[p->voice_lu3_p[v] * 128 + p->voice_lu3_v[v]] : TZPL_SAMPLEBANK_UNMAPPED;
	if (idx == TZPL_SAMPLEBANK_UNMAPPED) {
		p->voice_lu3_buf[v] = nullptr;
		p->voice_lu3_rootKey[v] = 0.0f;
		p->voice_lu3_sr[v] = 0.0;
		p->voice_lu3_len[v] = 0.0;
		p->voice_lu3_loopStart[v] = 0.0;
		p->voice_lu3_loopEnd[v] = 0.0;
		p->voice_lu3_hasLoop[v] = 0;
	} else {
		tzpl_SampleBankEntry* e = &bk->samples[idx];
		p->voice_lu3_buf[v] = e->buf;
		p->voice_lu3_rootKey[v] = e->rootKey;
		p->voice_lu3_sr[v] = e->sampleRate;
		p->voice_lu3_len[v] = e->buf ? (f64)e->buf->length : 0.0;
		p->voice_lu3_loopStart[v] = e->loopStart;
		p->voice_lu3_loopEnd[v] = e->loopEnd;
		p->voice_lu3_hasLoop[v] = e->hasLoop;
	}
}

static inline void u_smpLoopTail_v0_gather(u_smpLoopTail_v0* p, i32 from, i32 count) {
	for (int c = 0; c < 24; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin0[i * 24 + c] = src[i];
	}
}

static inline void u_smpLoopTail_v0_scatter(u_smpLoopTail_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_smpLoopTail_v0_init(u_smpLoopTail_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;

	// LOOP  5 [] Init 1
	// SIMD 4x (flat voice)
	for (usize i = 0; i < 8; i += 4) {
		*(f64x4*)(&p->voice_v16[i]) = convert<f64>((f32x4)((f32)(p->sd))); // 10 Rate
	}

	p->bank0 = nullptr;

	// LOOP  2 [0 1] Reset 1
	for (int i = 0; i < 8; ++i) {
		p->voice_lu3_p[i] = std::min(std::max((i32)(in0[(i) * 3 + 1] + 0.5f), 0), 127); // 3 BankLookup
		p->voice_lu3_v[i] = std::min(std::max((i32)(in0[(i) * 3 + 2] + 0.5f), 0), 127);
		u_smpLoopTail_v0_lu3_resolve(p, i);
		p->voice_v22[i] = p->voice_lu3_hasLoop[i]; // 5 Rate
		p->voice_v8[i] = -f64(p->voice_lu3_rootKey[i]); // 8 Rate
		p->voice_v13[i] = p->voice_lu3_sr[i]; // 9 Rate
		p->voice_v24[i] = p->voice_lu3_loopEnd[i]; // 13 Rate
		p->voice_v32[i] = (p->voice_lu3_loopStart[i] - p->voice_v24[i]); // 14 Rate
		p->voice_v40[i] = p->voice_lu3_len[i]; // 17 Rate
	}

	memset(p->pgv0, 0xff, sizeof(p->pgv0));
	p->pg_first = 1;
	memset(p->pg_vforce, 1, sizeof(p->pg_vforce));
	return tzpl_errNone;
}

tzpl_SErr u_smpLoopTail_v0_uninit(u_smpLoopTail_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_smpLoopTail_v0_reset(u_smpLoopTail_v0* p) {
	tzpl_SampleBank* save_bank0 = p->bank0;
	u_smpLoopTail_v0_uninit(p);
	u_smpLoopTail_v0_init(p);
	p->bank0 = save_bank0;
	return tzpl_errNone;
}

void u_smpLoopTail_v0_process(u_smpLoopTail_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// idle voices (copied: resetVoice runs between calls)
	u8 vidle[8];
	std::memcpy(vidle, p->vidle, sizeof vidle);
	f32 vlive[16];
	for (int k = 0; k < 16; ++k) vlive[k] = vidle[k / 2] ? 0.0f : 1.0f;
	u8 vgoff[8];
	for (int v = 0; v < 8; ++v) vgoff[v] = p->ins[0].isConst[v * 3] && ((const f32*)p->ins[0].chans[v * 3])[off + n - 1] <= 0.0f;
	bool vtrack = false;
	for (int v = 0; v < 8; ++v) vtrack |= vgoff[v] && !vidle[v];
	f32 vpeak[16] = {};
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd0[24];
	u8 pgd0_any = 0;
	for (int c = 0; c < 24; ++c) {
		bool k = p->ins[0].isConst[c];
		u32 v = p->ins[0].version[c];
		u8 d = !k ? 2 : (v != p->pgv0[c] ? 1 : 0);
		pgd0[c] = d;
		if (d > pgd0_any) pgd0_any = d;
		p->pgv0[c] = k ? v : 0xffffffffu;
	}
	u8 pg0[8];
	u8 pg0_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, p->pg_vforce[v]});
		m = std::max(m, pgd0[v * 3 + 1]);
		pg0[v] = m;
		if (m > pg0_any) pg0_any = m;
	}
	u8 pg1[8];
	u8 pg1_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, p->pg_vforce[v]});
		m = std::max(m, pgd0[v * 3 + 2]);
		pg1[v] = m;
		if (m > pg1_any) pg1_any = m;
	}
	u8 pg2[8];
	u8 pg2_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, p->pg_vforce[v]});
		m = std::max(m, pgd0[v * 3 + 0]);
		pg2[v] = m;
		if (m > pg2_any) pg2_any = m;
	}
	if (p->pg_first || pgd0_any) for (int c = 0; c < 24; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin0[i * 24 + c] = src[i];
	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_v49 = p->bt49;
	for (usize G = 0; G < 8; G += 4) {
		if (all_idle<4>(&vidle[G])) {
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* v49 = r_v49 + (bi) * 16;
			for (usize k = G * 2; k < G * 2 + 8; ++k) v49[k] = 0;
		}
		continue;
		}
		const i64 o_v0 = i64(G) * i64(sizeof(p->voice_v0) / sizeof(p->voice_v0[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v0[0])> l_voice_v0[4 * (sizeof(p->voice_v0) / sizeof(p->voice_v0[0]) / 8)];
		std::memcpy(l_voice_v0, &p->voice_v0[o_v0], sizeof l_voice_v0);
		const i64 o_v17 = i64(G) * i64(sizeof(p->voice_v17) / sizeof(p->voice_v17[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v17[0])> l_voice_v17[4 * (sizeof(p->voice_v17) / sizeof(p->voice_v17[0]) / 8)];
		std::memcpy(l_voice_v17, &p->voice_v17[o_v17], sizeof l_voice_v17);
		const i64 o_v8 = i64(G) * i64(sizeof(p->voice_v8) / sizeof(p->voice_v8[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v8[0])> l_voice_v8[4 * (sizeof(p->voice_v8) / sizeof(p->voice_v8[0]) / 8)];
		std::memcpy(l_voice_v8, &p->voice_v8[o_v8], sizeof l_voice_v8);
		const i64 o_v13 = i64(G) * i64(sizeof(p->voice_v13) / sizeof(p->voice_v13[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v13[0])> l_voice_v13[4 * (sizeof(p->voice_v13) / sizeof(p->voice_v13[0]) / 8)];
		std::memcpy(l_voice_v13, &p->voice_v13[o_v13], sizeof l_voice_v13);
		const i64 o_v16 = i64(G) * i64(sizeof(p->voice_v16) / sizeof(p->voice_v16[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v16[0])> l_voice_v16[4 * (sizeof(p->voice_v16) / sizeof(p->voice_v16[0]) / 8)];
		std::memcpy(l_voice_v16, &p->voice_v16[o_v16], sizeof l_voice_v16);
		const i64 o_v34 = i64(G) * i64(sizeof(p->voice_v34) / sizeof(p->voice_v34[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v34[0])> l_voice_v34[4 * (sizeof(p->voice_v34) / sizeof(p->voice_v34[0]) / 8)];
		std::memcpy(l_voice_v34, &p->voice_v34[o_v34], sizeof l_voice_v34);
		const i64 o_v32 = i64(G) * i64(sizeof(p->voice_v32) / sizeof(p->voice_v32[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v32[0])> l_voice_v32[4 * (sizeof(p->voice_v32) / sizeof(p->voice_v32[0]) / 8)];
		std::memcpy(l_voice_v32, &p->voice_v32[o_v32], sizeof l_voice_v32);
		const i64 o_v1 = i64(G) * i64(sizeof(p->voice_v1) / sizeof(p->voice_v1[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v1[0])> l_voice_v1[4 * (sizeof(p->voice_v1) / sizeof(p->voice_v1[0]) / 8)];
		std::memcpy(l_voice_v1, &p->voice_v1[o_v1], sizeof l_voice_v1);
		const i64 o_v45 = i64(G) * i64(sizeof(p->voice_v45) / sizeof(p->voice_v45[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v45[0])> l_voice_v45[4 * (sizeof(p->voice_v45) / sizeof(p->voice_v45[0]) / 8)];
		std::memcpy(l_voice_v45, &p->voice_v45[o_v45], sizeof l_voice_v45);
		const i64 o_v46 = i64(G) * i64(sizeof(p->voice_v46) / sizeof(p->voice_v46[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v46[0])> l_voice_v46[4 * (sizeof(p->voice_v46) / sizeof(p->voice_v46[0]) / 8)];
		std::memcpy(l_voice_v46, &p->voice_v46[o_v46], sizeof l_voice_v46);
		const i64 o_v2 = i64(G) * i64(sizeof(p->voice_v2) / sizeof(p->voice_v2[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v2[0])> l_voice_v2[4 * (sizeof(p->voice_v2) / sizeof(p->voice_v2[0]) / 8)];
		std::memcpy(l_voice_v2, &p->voice_v2[o_v2], sizeof l_voice_v2);
		const i64 o_v23 = i64(G) * i64(sizeof(p->voice_v23) / sizeof(p->voice_v23[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v23[0])> l_voice_v23[4 * (sizeof(p->voice_v23) / sizeof(p->voice_v23[0]) / 8)];
		std::memcpy(l_voice_v23, &p->voice_v23[o_v23], sizeof l_voice_v23);
		const i64 o_v22 = i64(G) * i64(sizeof(p->voice_v22) / sizeof(p->voice_v22[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v22[0])> l_voice_v22[4 * (sizeof(p->voice_v22) / sizeof(p->voice_v22[0]) / 8)];
		std::memcpy(l_voice_v22, &p->voice_v22[o_v22], sizeof l_voice_v22);
		const i64 o_d0 = i64(G) * i64(sizeof(p->voice_d0) / sizeof(p->voice_d0[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_d0[0])> l_voice_d0[4 * (sizeof(p->voice_d0) / sizeof(p->voice_d0[0]) / 8)];
		std::memcpy(l_voice_d0, &p->voice_d0[o_d0], sizeof l_voice_d0);
		const i64 o_v24 = i64(G) * i64(sizeof(p->voice_v24) / sizeof(p->voice_v24[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v24[0])> l_voice_v24[4 * (sizeof(p->voice_v24) / sizeof(p->voice_v24[0]) / 8)];
		std::memcpy(l_voice_v24, &p->voice_v24[o_v24], sizeof l_voice_v24);
		const i64 o_v40 = i64(G) * i64(sizeof(p->voice_v40) / sizeof(p->voice_v40[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v40[0])> l_voice_v40[4 * (sizeof(p->voice_v40) / sizeof(p->voice_v40[0]) / 8)];
		std::memcpy(l_voice_v40, &p->voice_v40[o_v40], sizeof l_voice_v40);
		const i64 o_lu3_buf = i64(G) * i64(sizeof(p->voice_lu3_buf) / sizeof(p->voice_lu3_buf[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_lu3_buf[0])> l_voice_lu3_buf[4 * (sizeof(p->voice_lu3_buf) / sizeof(p->voice_lu3_buf[0]) / 8)];
		std::memcpy(l_voice_lu3_buf, &p->voice_lu3_buf[o_lu3_buf], sizeof l_voice_lu3_buf);
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 24;
		f32* v49 = r_v49 + (bi) * 16;

			// LOOP  7 [6] Audio 16
			if (pg0_any == 2 || (pg0_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg0[vi] == 2 || (pg0[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  0 [2 5] Block 1
				{ int i = vi;
					l_voice_v0[(i) - o_v0] = in0[(i) * 3 + 1]; // 1 Input
					l_voice_v17[(i) - o_v17] = ((std::exp2(((l_voice_v8[(i) - o_v8] + f64(l_voice_v0[(i) - o_v0])) * 0.08333333333333333)) * l_voice_v13[(i) - o_v13]) * l_voice_v16[(i) - o_v16]); // 11 Rate
					l_voice_v34[(i) - o_v34] = (l_voice_v17[(i) - o_v17] + l_voice_v32[(i) - o_v32]); // 15 Rate
				}

			}
			if (pg1_any == 2 || (pg1_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg1[vi] == 2 || (pg1[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  1 [] Block 1
				{ int i = vi;
					l_voice_v1[(i) - o_v1] = in0[(i) * 3 + 2]; // 2 Input
					l_voice_v45[(i) - o_v45] = (l_voice_v1[(i) - o_v1] * 0.007874016f); // 19 Rate
					l_voice_v46[(i) - o_v46] = (l_voice_v45[(i) - o_v45] * l_voice_v45[(i) - o_v45]); // 20 Rate
				}

			}
			if (pg2_any == 2 || (pg2_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg2[vi] == 2 || (pg2[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  3 [2] Block 1
				{ int i = vi;
					l_voice_v2[(i) - o_v2] = in0[(i) * 3 + 0]; // 4 Input
					l_voice_v23[(i) - o_v23] = ((l_voice_v2[(i) - o_v2] > 0.0f) * l_voice_v22[(i) - o_v22]); // 6 Rate
				}

			}
			
			// LOOP  4 [0 2 3] Audio 1
	f64 v18[8];
	f32 v42[8];

			for (usize i = G * 1; i < G * 1 + 4; ++i) {
				if (vidle[i]) { continue; }
				v18[i] = l_voice_d0[(i) - o_d0]; // 7 Broadcast
				f64 v19 = (v18[i] + l_voice_v17[(i) - o_v17]); // 12 FanOut
				l_voice_d0[(i) - o_d0] = ((l_voice_v23[(i) - o_v23] * (v19 >= l_voice_v24[(i) - o_v24])) ? (l_voice_v34[(i) - o_v34] + v18[i]) : v19); // 16
				v42[i] = f32((v18[i] < l_voice_v40[(i) - o_v40])); // 18 Broadcast
			}


			// LOOP  6 [1 2 4] Audio 2
			for (usize i = G * 2; i < G * 2 + 8; ++i) {
				if (vidle[i >> 1]) { v49[i] = 0; continue; }
				f32 v47 = ((f32((l_voice_lu3_buf[((i >> 1)) - o_lu3_buf] ? tzpl_buf_cubic(l_voice_lu3_buf[((i >> 1)) - o_lu3_buf]->data[tzpl_buf_chan(i % 2, l_voice_lu3_buf[((i >> 1)) - o_lu3_buf]->chans)], l_voice_lu3_buf[((i >> 1)) - o_lu3_buf]->length, f64(v18[i >> 1])) : 0.0)) * v42[i >> 1]) * l_voice_v46[(i >> 1) - o_v46]); // 21 Temp
				v49[i] = live_peak1(vtrack, vlive[(i)], vpeak[(i)], v47);
			}


		}
		std::memcpy(&p->voice_v0[o_v0], l_voice_v0, sizeof l_voice_v0);
		std::memcpy(&p->voice_v17[o_v17], l_voice_v17, sizeof l_voice_v17);
		std::memcpy(&p->voice_v8[o_v8], l_voice_v8, sizeof l_voice_v8);
		std::memcpy(&p->voice_v13[o_v13], l_voice_v13, sizeof l_voice_v13);
		std::memcpy(&p->voice_v16[o_v16], l_voice_v16, sizeof l_voice_v16);
		std::memcpy(&p->voice_v34[o_v34], l_voice_v34, sizeof l_voice_v34);
		std::memcpy(&p->voice_v32[o_v32], l_voice_v32, sizeof l_voice_v32);
		std::memcpy(&p->voice_v1[o_v1], l_voice_v1, sizeof l_voice_v1);
		std::memcpy(&p->voice_v45[o_v45], l_voice_v45, sizeof l_voice_v45);
		std::memcpy(&p->voice_v46[o_v46], l_voice_v46, sizeof l_voice_v46);
		std::memcpy(&p->voice_v2[o_v2], l_voice_v2, sizeof l_voice_v2);
		std::memcpy(&p->voice_v23[o_v23], l_voice_v23, sizeof l_voice_v23);
		std::memcpy(&p->voice_v22[o_v22], l_voice_v22, sizeof l_voice_v22);
		std::memcpy(&p->voice_d0[o_d0], l_voice_d0, sizeof l_voice_d0);
		std::memcpy(&p->voice_v24[o_v24], l_voice_v24, sizeof l_voice_v24);
		std::memcpy(&p->voice_v40[o_v40], l_voice_v40, sizeof l_voice_v40);
		std::memcpy(&p->voice_lu3_buf[o_lu3_buf], l_voice_lu3_buf, sizeof l_voice_lu3_buf);
	}
	}
	{
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v49 = p->bt49;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v49 = r_v49 + (bi) * 16;

		// LOOP  8 [7] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v51 = reduce_rows<8, 2>((i % 2), v49, [](f32 z, f32 x){ return (z + x); }); // 24 SeparateLoop
			r_out0[i][bi] = v51; // 25 Sink outlet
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
	u_smpLoopTail_v0_scatter(p, off, n);
	p->pg_first = 0;
	memset(p->pg_vforce, 0, sizeof(p->pg_vforce));
}

tzpl_SErr u_smpLoopTail_v0_resetVoice(u_smpLoopTail_v0* p, i32 vi, i32 off) {
	if (vi < 0 || vi >= 8) return tzpl_errNoteNotFound;
	u_smpLoopTail_v0_gather(p, off, 1);
	f32* in0 = p->bin0 + off * 24;
	p->pg_vforce[vi] = 1;
	p->vidle[vi] = 0; p->vsilent[vi] = 0; p->vdone[vi] = 0.0f;
	p->voice_v0[vi] = 0;
	p->voice_v17[vi] = 0;
	p->voice_v34[vi] = 0;
	p->voice_v1[vi] = 0;
	p->voice_v45[vi] = 0;
	p->voice_v46[vi] = 0;
	p->voice_v3[vi] = 0;
	p->voice_v22[vi] = 0;
	p->voice_v8[vi] = 0;
	p->voice_v13[vi] = 0;
	p->voice_v24[vi] = 0;
	p->voice_v32[vi] = 0;
	p->voice_v40[vi] = 0;
	p->voice_v2[vi] = 0;
	p->voice_v23[vi] = 0;
	p->voice_d0[vi] = 0;

	// LOOP  2 [0 1] Reset 1
	{ int i = vi;
		p->voice_lu3_p[i] = std::min(std::max((i32)(in0[(i) * 3 + 1] + 0.5f), 0), 127); // 3 BankLookup
		p->voice_lu3_v[i] = std::min(std::max((i32)(in0[(i) * 3 + 2] + 0.5f), 0), 127);
		u_smpLoopTail_v0_lu3_resolve(p, i);
		p->voice_v22[i] = p->voice_lu3_hasLoop[i]; // 5 Rate
		p->voice_v8[i] = -f64(p->voice_lu3_rootKey[i]); // 8 Rate
		p->voice_v13[i] = p->voice_lu3_sr[i]; // 9 Rate
		p->voice_v24[i] = p->voice_lu3_loopEnd[i]; // 13 Rate
		p->voice_v32[i] = (p->voice_lu3_loopStart[i] - p->voice_v24[i]); // 14 Rate
		p->voice_v40[i] = p->voice_lu3_len[i]; // 17 Rate
	}

	return tzpl_errNone;
}

tzpl_SampleBank* u_smpLoopTail_v0_swapSampleBank(u_smpLoopTail_v0* p, i64 bankID, tzpl_SampleBank* newBank) {
	tzpl_SampleBank* old = nullptr;
	switch (bankID) {
		case 0:
			old = p->bank0; p->bank0 = newBank;
			for (int v = 0; v < 8; ++v) u_smpLoopTail_v0_lu3_resolve(p, v);
			break;
	}
	return old;
}

tzpl_SampleBank* swapSampleBank(tzpl_SynthData* p, int64_t bankID, tzpl_SampleBank* newBank) {
	return u_smpLoopTail_v0_swapSampleBank((u_smpLoopTail_v0*)p, bankID, newBank);
}

tzpl_SynthFuns u_smpLoopTail_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_smpLoopTail_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_smpLoopTail_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_smpLoopTail_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_smpLoopTail_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_smpLoopTail_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_smpLoopTail_v0_process,
	.resetVoice = (tzpl_SErr (*)(tzpl_SynthData*, int32_t, int32_t))u_smpLoopTail_v0_resetVoice,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_smpLoopTail_v0";
	def.funs = u_smpLoopTail_v0_funs;
	def.num_ins = 1;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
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




} // namespace tzplv_u_smpLoopTail_0

// ---- the general body: any other arguments
namespace tzplv_u_smpLoopTail_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_smpLoopTail_g_funs;

typedef struct u_smpLoopTail_g {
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
	f32* bin0;

	// block buffers (maxBlock rows)
	f32* bt49;

	f32 (*voice_v0);
	f64 (*voice_v17);
	f64 (*voice_v34);
	f32 (*voice_v1);
	f32 (*voice_v45);
	f32 (*voice_v46);
	i32 (*voice_v3);
	i32 (*voice_v22);
	f64 (*voice_v8);
	f64 (*voice_v13);
	f64 (*voice_v24);
	f64 (*voice_v32);
	f64 (*voice_v40);
	f32 (*voice_v2);
	i32 (*voice_v23);
	f64 (*voice_v16);
	// per-voice delays (SoA)
	f64 (*voice_d0);

	u64 (*voice_d0_mask);
	i32 (*voice_lu3_p);
	i32 (*voice_lu3_v);
	tzpl_Buffer* (*voice_lu3_buf);
	f32 (*voice_lu3_rootKey);
	f64 (*voice_lu3_sr);
	f64 (*voice_lu3_len);
	f64 (*voice_lu3_loopStart);
	f64 (*voice_lu3_loopEnd);
	i32 (*voice_lu3_hasLoop);

	// idle voices: skipped until their next note
	u8 (*vidle);
	i64 (*vsilent);
	f32 (*vdone);

	tzpl_SampleBank* bank0;
	// parameter groups: cached source versions
	u32 (*pgv0);
	u8 pg_first;
	u8 (*pg_vforce);

	// scratch: per-voice arrays local to a function
	u8* s_vidle;
	f32* s_vlive;
	u8* s_vgoff;
	f32* s_vpeak;
	u8* s_pgd0;
	u8* s_pg0;
	u8* s_pg1;
	u8* s_pg2;
	f64* s_v18;
	f32* s_v42;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // 3*voices
	i32 nd1, nd1p; // voices

} u_smpLoopTail_g;

static void u_smpLoopTail_g_release(u_smpLoopTail_g* p) {
	free(p->bin0);
	free(p->bt49);
	free(p->voice_v0);
	free(p->voice_v17);
	free(p->voice_v34);
	free(p->voice_v1);
	free(p->voice_v45);
	free(p->voice_v46);
	free(p->voice_v3);
	free(p->voice_v22);
	free(p->voice_v8);
	free(p->voice_v13);
	free(p->voice_v24);
	free(p->voice_v32);
	free(p->voice_v40);
	free(p->voice_v2);
	free(p->voice_v23);
	free(p->voice_v16);
	free(p->voice_d0);
	free(p->voice_d0_mask);
	free(p->voice_lu3_p);
	free(p->voice_lu3_v);
	free(p->voice_lu3_buf);
	free(p->voice_lu3_rootKey);
	free(p->voice_lu3_sr);
	free(p->voice_lu3_len);
	free(p->voice_lu3_loopStart);
	free(p->voice_lu3_loopEnd);
	free(p->voice_lu3_hasLoop);
	free(p->vidle);
	free(p->vsilent);
	free(p->vdone);
	free(p->pgv0);
	free(p->pg_vforce);
	free(p->s_vidle);
	free(p->s_vlive);
	free(p->s_vgoff);
	free(p->s_vpeak);
	free(p->s_pgd0);
	free(p->s_pg0);
	free(p->s_pg1);
	free(p->s_pg2);
	free(p->s_v18);
	free(p->s_v42);
	free(p);
}

u_smpLoopTail_g* u_smpLoopTail_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_smpLoopTail_g* p = (u_smpLoopTail_g*)calloc(1, sizeof(u_smpLoopTail_g));
	if (!p) return nullptr;
	p->funs = u_smpLoopTail_g_funs;
	p->nd0 = (i32)(3 * a[0]); p->nd0p = (p->nd0 + 3) & ~3; // 3*voices
	p->nd1 = (i32)(a[0]); p->nd1p = (p->nd1 + 3) & ~3; // voices
	p->nv = (i32)(a[0]); p->nvp = (p->nv + 3) & ~3; // voices: voices
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * (p->nvp * 3), sizeof(f32))) != nullptr;
	ok &= (p->bt49 = (f32*)calloc((size_t)maxBlock * (p->nvp * 2), sizeof(f32))) != nullptr;
	ok &= (p->voice_v0 = (decltype(p->voice_v0))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v0))) != nullptr;
	ok &= (p->voice_v17 = (decltype(p->voice_v17))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v17))) != nullptr;
	ok &= (p->voice_v34 = (decltype(p->voice_v34))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v34))) != nullptr;
	ok &= (p->voice_v1 = (decltype(p->voice_v1))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v1))) != nullptr;
	ok &= (p->voice_v45 = (decltype(p->voice_v45))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v45))) != nullptr;
	ok &= (p->voice_v46 = (decltype(p->voice_v46))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v46))) != nullptr;
	ok &= (p->voice_v3 = (decltype(p->voice_v3))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v3))) != nullptr;
	ok &= (p->voice_v22 = (decltype(p->voice_v22))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v22))) != nullptr;
	ok &= (p->voice_v8 = (decltype(p->voice_v8))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v8))) != nullptr;
	ok &= (p->voice_v13 = (decltype(p->voice_v13))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v13))) != nullptr;
	ok &= (p->voice_v24 = (decltype(p->voice_v24))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v24))) != nullptr;
	ok &= (p->voice_v32 = (decltype(p->voice_v32))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v32))) != nullptr;
	ok &= (p->voice_v40 = (decltype(p->voice_v40))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v40))) != nullptr;
	ok &= (p->voice_v2 = (decltype(p->voice_v2))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v2))) != nullptr;
	ok &= (p->voice_v23 = (decltype(p->voice_v23))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v23))) != nullptr;
	ok &= (p->voice_v16 = (decltype(p->voice_v16))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v16))) != nullptr;
	ok &= (p->voice_d0 = (decltype(p->voice_d0))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d0))) != nullptr;
	ok &= (p->voice_d0_mask = (decltype(p->voice_d0_mask))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d0_mask))) != nullptr;
	ok &= (p->voice_lu3_p = (decltype(p->voice_lu3_p))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_lu3_p))) != nullptr;
	ok &= (p->voice_lu3_v = (decltype(p->voice_lu3_v))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_lu3_v))) != nullptr;
	ok &= (p->voice_lu3_buf = (decltype(p->voice_lu3_buf))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_lu3_buf))) != nullptr;
	ok &= (p->voice_lu3_rootKey = (decltype(p->voice_lu3_rootKey))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_lu3_rootKey))) != nullptr;
	ok &= (p->voice_lu3_sr = (decltype(p->voice_lu3_sr))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_lu3_sr))) != nullptr;
	ok &= (p->voice_lu3_len = (decltype(p->voice_lu3_len))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_lu3_len))) != nullptr;
	ok &= (p->voice_lu3_loopStart = (decltype(p->voice_lu3_loopStart))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_lu3_loopStart))) != nullptr;
	ok &= (p->voice_lu3_loopEnd = (decltype(p->voice_lu3_loopEnd))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_lu3_loopEnd))) != nullptr;
	ok &= (p->voice_lu3_hasLoop = (decltype(p->voice_lu3_hasLoop))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_lu3_hasLoop))) != nullptr;
	ok &= (p->vidle = (decltype(p->vidle))voice_calloc((size_t)p->nvp * 1, sizeof(*p->vidle))) != nullptr;
	ok &= (p->vsilent = (decltype(p->vsilent))voice_calloc((size_t)p->nvp * 1, sizeof(*p->vsilent))) != nullptr;
	ok &= (p->vdone = (decltype(p->vdone))voice_calloc((size_t)p->nvp * 1, sizeof(*p->vdone))) != nullptr;
	ok &= (p->pgv0 = (decltype(p->pgv0))voice_calloc((size_t)p->nvp * 3, sizeof(*p->pgv0))) != nullptr;
	ok &= (p->pg_vforce = (decltype(p->pg_vforce))voice_calloc((size_t)p->nvp * 1, sizeof(*p->pg_vforce))) != nullptr;
	ok &= (p->s_vidle = (decltype(p->s_vidle))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_vidle))) != nullptr;
	ok &= (p->s_vlive = (decltype(p->s_vlive))voice_calloc((size_t)p->nvp * 2, sizeof(*p->s_vlive))) != nullptr;
	ok &= (p->s_vgoff = (decltype(p->s_vgoff))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_vgoff))) != nullptr;
	ok &= (p->s_vpeak = (decltype(p->s_vpeak))voice_calloc((size_t)p->nvp * 2, sizeof(*p->s_vpeak))) != nullptr;
	ok &= (p->s_pgd0 = (decltype(p->s_pgd0))voice_calloc((size_t)p->nvp * 3, sizeof(*p->s_pgd0))) != nullptr;
	ok &= (p->s_pg0 = (decltype(p->s_pg0))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg0))) != nullptr;
	ok &= (p->s_pg1 = (decltype(p->s_pg1))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg1))) != nullptr;
	ok &= (p->s_pg2 = (decltype(p->s_pg2))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg2))) != nullptr;
	ok &= (p->s_v18 = (decltype(p->s_v18))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_v18))) != nullptr;
	ok &= (p->s_v42 = (decltype(p->s_v42))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_v42))) != nullptr;
	if (!ok) { u_smpLoopTail_g_release(p); return nullptr; }
	// the padding voices are idle for good
	for (int v = p->nv; v < p->nvp; ++v) p->vidle[v] = 1;
	return p;
}

u_smpLoopTail_g* u_smpLoopTail_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {8};
	return u_smpLoopTail_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_smpLoopTail_g_free(u_smpLoopTail_g* p) {
	tzpl_SErr u_smpLoopTail_g_uninit(u_smpLoopTail_g* p);
	u_smpLoopTail_g_uninit(p);
	u_smpLoopTail_g_release(p);
	return tzpl_errNone;
}

static void u_smpLoopTail_g_lu3_resolve(u_smpLoopTail_g* p, int v) {
	tzpl_SampleBank* bk = p->bank0;
	int idx = bk ? bk->map[p->voice_lu3_p[v] * 128 + p->voice_lu3_v[v]] : TZPL_SAMPLEBANK_UNMAPPED;
	if (idx == TZPL_SAMPLEBANK_UNMAPPED) {
		p->voice_lu3_buf[v] = nullptr;
		p->voice_lu3_rootKey[v] = 0.0f;
		p->voice_lu3_sr[v] = 0.0;
		p->voice_lu3_len[v] = 0.0;
		p->voice_lu3_loopStart[v] = 0.0;
		p->voice_lu3_loopEnd[v] = 0.0;
		p->voice_lu3_hasLoop[v] = 0;
	} else {
		tzpl_SampleBankEntry* e = &bk->samples[idx];
		p->voice_lu3_buf[v] = e->buf;
		p->voice_lu3_rootKey[v] = e->rootKey;
		p->voice_lu3_sr[v] = e->sampleRate;
		p->voice_lu3_len[v] = e->buf ? (f64)e->buf->length : 0.0;
		p->voice_lu3_loopStart[v] = e->loopStart;
		p->voice_lu3_loopEnd[v] = e->loopEnd;
		p->voice_lu3_hasLoop[v] = e->hasLoop;
	}
}

static inline void u_smpLoopTail_g_gather(u_smpLoopTail_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, (p->nvp * 3), from, count, p->bin0);
}

static inline void u_smpLoopTail_g_scatter(u_smpLoopTail_g* p, i32 from, i32 count) {
}

tzpl_SErr u_smpLoopTail_g_init(u_smpLoopTail_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;

	// LOOP  5 [] Init 1
	// SIMD 4x (flat voice)
	for (usize i = 0; i < p->nvp; i += 4) {
		*(f64x4*)(&p->voice_v16[i]) = convert<f64>((f32x4)((f32)(p->sd))); // 10 Rate
	}

	p->bank0 = nullptr;

	// LOOP  2 [0 1] Reset 1
	for (int i = 0; i < p->nvp; ++i) {
		p->voice_lu3_p[i] = std::min(std::max((i32)(in0[(i) * 3 + 1] + 0.5f), 0), 127); // 3 BankLookup
		p->voice_lu3_v[i] = std::min(std::max((i32)(in0[(i) * 3 + 2] + 0.5f), 0), 127);
		u_smpLoopTail_g_lu3_resolve(p, i);
		p->voice_v22[i] = p->voice_lu3_hasLoop[i]; // 5 Rate
		p->voice_v8[i] = -f64(p->voice_lu3_rootKey[i]); // 8 Rate
		p->voice_v13[i] = p->voice_lu3_sr[i]; // 9 Rate
		p->voice_v24[i] = p->voice_lu3_loopEnd[i]; // 13 Rate
		p->voice_v32[i] = (p->voice_lu3_loopStart[i] - p->voice_v24[i]); // 14 Rate
		p->voice_v40[i] = p->voice_lu3_len[i]; // 17 Rate
	}

	memset(p->pgv0, 0xff, sizeof(u32) * (size_t)p->nvp * 3);
	p->pg_first = 1;
	memset(p->pg_vforce, 1, (size_t)p->nvp);
	return tzpl_errNone;
}

tzpl_SErr u_smpLoopTail_g_uninit(u_smpLoopTail_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_smpLoopTail_g_reset(u_smpLoopTail_g* p) {
	tzpl_SampleBank* save_bank0 = p->bank0;
	u_smpLoopTail_g_uninit(p);
	u_smpLoopTail_g_init(p);
	p->bank0 = save_bank0;
	return tzpl_errNone;
}

static inline void u_smpLoopTail_g_processVoices(u_smpLoopTail_g* p, i32 off, i32 n, const i32 h_nv, const i32 h_nvp,
		decltype(u_smpLoopTail_g::voice_lu3_buf) const h_voice_lu3_buf,
		decltype(u_smpLoopTail_g::voice_v17) const h_voice_v17,
		decltype(u_smpLoopTail_g::voice_v34) const h_voice_v34,
		decltype(u_smpLoopTail_g::voice_v45) const h_voice_v45,
		decltype(u_smpLoopTail_g::voice_v46) const h_voice_v46,
		decltype(u_smpLoopTail_g::voice_v22) const h_voice_v22,
		decltype(u_smpLoopTail_g::voice_v13) const h_voice_v13,
		decltype(u_smpLoopTail_g::voice_v24) const h_voice_v24,
		decltype(u_smpLoopTail_g::voice_v32) const h_voice_v32,
		decltype(u_smpLoopTail_g::voice_v40) const h_voice_v40,
		decltype(u_smpLoopTail_g::voice_v23) const h_voice_v23,
		decltype(u_smpLoopTail_g::voice_v16) const h_voice_v16,
		decltype(u_smpLoopTail_g::pg_vforce) const h_pg_vforce,
		decltype(u_smpLoopTail_g::voice_v0) const h_voice_v0,
		decltype(u_smpLoopTail_g::voice_v1) const h_voice_v1,
		decltype(u_smpLoopTail_g::voice_v8) const h_voice_v8,
		decltype(u_smpLoopTail_g::voice_v2) const h_voice_v2,
		decltype(u_smpLoopTail_g::voice_d0) const h_voice_d0,
		decltype(u_smpLoopTail_g::vsilent) const h_vsilent,
		decltype(u_smpLoopTail_g::s_vidle) const h_s_vidle,
		decltype(u_smpLoopTail_g::s_vlive) const h_s_vlive,
		decltype(u_smpLoopTail_g::s_vgoff) const h_s_vgoff,
		decltype(u_smpLoopTail_g::s_vpeak) const h_s_vpeak,
		decltype(u_smpLoopTail_g::s_pgd0) const h_s_pgd0,
		decltype(u_smpLoopTail_g::vidle) const h_vidle,
		decltype(u_smpLoopTail_g::s_pg0) const h_s_pg0,
		decltype(u_smpLoopTail_g::s_pg1) const h_s_pg1,
		decltype(u_smpLoopTail_g::s_pg2) const h_s_pg2,
		decltype(u_smpLoopTail_g::s_v18) const h_s_v18,
		decltype(u_smpLoopTail_g::s_v42) const h_s_v42,
		decltype(u_smpLoopTail_g::pgv0) const h_pgv0) {
	(void)h_nv; (void)h_nvp;
	const i32 mb = p->maxBlock; (void)mb;
	// idle voices (copied: resetVoice runs between calls)
	u8* vidle = h_s_vidle;
	std::memcpy(vidle, h_vidle, (size_t)h_nvp);
	f32* vlive = h_s_vlive;
	for (int k = 0; k < h_nvp * 2; ++k) vlive[k] = vidle[k / 2] ? 0.0f : 1.0f;
	u8* vgoff = h_s_vgoff;
	for (int v = 0; v < h_nv; ++v) vgoff[v] = p->ins[0].isConst[v * 3] && ((const f32*)p->ins[0].chans[v * 3])[off + n - 1] <= 0.0f;
	bool vtrack = false;
	for (int v = 0; v < h_nv; ++v) vtrack |= vgoff[v] && !vidle[v];
	f32* vpeak = h_s_vpeak; std::memset(vpeak, 0, sizeof(f32) * (size_t)h_nvp * 2);
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8* pgd0 = h_s_pgd0;
	u8 pgd0_any = 0;
	for (int c = 0; c < h_nv * 3; ++c) {
		bool k = p->ins[0].isConst[c];
		u32 v = p->ins[0].version[c];
		u8 d = !k ? 2 : (v != h_pgv0[c] ? 1 : 0);
		pgd0[c] = d;
		if (d > pgd0_any) pgd0_any = d;
		h_pgv0[c] = k ? v : 0xffffffffu;
	}
	u8* pg0 = h_s_pg0;
	u8 pg0_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, h_pg_vforce[v]});
		m = std::max(m, pgd0[v * 3 + 1]);
		pg0[v] = m;
		if (m > pg0_any) pg0_any = m;
	}
	u8* pg1 = h_s_pg1;
	u8 pg1_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, h_pg_vforce[v]});
		m = std::max(m, pgd0[v * 3 + 2]);
		pg1[v] = m;
		if (m > pg1_any) pg1_any = m;
	}
	u8* pg2 = h_s_pg2;
	u8 pg2_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, h_pg_vforce[v]});
		m = std::max(m, pgd0[v * 3 + 0]);
		pg2[v] = m;
		if (m > pg2_any) pg2_any = m;
	}
	if (p->pg_first || pgd0_any) tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, (h_nvp * 3), off, n, p->bin0);
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_v49 = p->bt49;
	for (usize G = 0; G < h_nvp; G += 4) {
		if (all_idle<4>(&vidle[G])) {
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* v49 = r_v49 + (bi) * (h_nvp * 2);
			for (usize k = G * 2; k < G * 2 + 8; ++k) v49[k] = 0;
		}
		continue;
		}
		const i64 o_v0 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v0[0])> l_voice_v0[4 * (1)];
		std::memcpy(l_voice_v0, &h_voice_v0[o_v0], sizeof l_voice_v0);
		const i64 o_v17 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v17[0])> l_voice_v17[4 * (1)];
		std::memcpy(l_voice_v17, &h_voice_v17[o_v17], sizeof l_voice_v17);
		const i64 o_v8 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v8[0])> l_voice_v8[4 * (1)];
		std::memcpy(l_voice_v8, &h_voice_v8[o_v8], sizeof l_voice_v8);
		const i64 o_v13 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v13[0])> l_voice_v13[4 * (1)];
		std::memcpy(l_voice_v13, &h_voice_v13[o_v13], sizeof l_voice_v13);
		const i64 o_v16 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v16[0])> l_voice_v16[4 * (1)];
		std::memcpy(l_voice_v16, &h_voice_v16[o_v16], sizeof l_voice_v16);
		const i64 o_v34 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v34[0])> l_voice_v34[4 * (1)];
		std::memcpy(l_voice_v34, &h_voice_v34[o_v34], sizeof l_voice_v34);
		const i64 o_v32 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v32[0])> l_voice_v32[4 * (1)];
		std::memcpy(l_voice_v32, &h_voice_v32[o_v32], sizeof l_voice_v32);
		const i64 o_v1 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v1[0])> l_voice_v1[4 * (1)];
		std::memcpy(l_voice_v1, &h_voice_v1[o_v1], sizeof l_voice_v1);
		const i64 o_v45 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v45[0])> l_voice_v45[4 * (1)];
		std::memcpy(l_voice_v45, &h_voice_v45[o_v45], sizeof l_voice_v45);
		const i64 o_v46 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v46[0])> l_voice_v46[4 * (1)];
		std::memcpy(l_voice_v46, &h_voice_v46[o_v46], sizeof l_voice_v46);
		const i64 o_v2 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v2[0])> l_voice_v2[4 * (1)];
		std::memcpy(l_voice_v2, &h_voice_v2[o_v2], sizeof l_voice_v2);
		const i64 o_v23 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v23[0])> l_voice_v23[4 * (1)];
		std::memcpy(l_voice_v23, &h_voice_v23[o_v23], sizeof l_voice_v23);
		const i64 o_v22 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v22[0])> l_voice_v22[4 * (1)];
		std::memcpy(l_voice_v22, &h_voice_v22[o_v22], sizeof l_voice_v22);
		const i64 o_d0 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_d0[0])> l_voice_d0[4 * (1)];
		std::memcpy(l_voice_d0, &h_voice_d0[o_d0], sizeof l_voice_d0);
		const i64 o_v24 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v24[0])> l_voice_v24[4 * (1)];
		std::memcpy(l_voice_v24, &h_voice_v24[o_v24], sizeof l_voice_v24);
		const i64 o_v40 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v40[0])> l_voice_v40[4 * (1)];
		std::memcpy(l_voice_v40, &h_voice_v40[o_v40], sizeof l_voice_v40);
		const i64 o_lu3_buf = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_lu3_buf[0])> l_voice_lu3_buf[4 * (1)];
		std::memcpy(l_voice_lu3_buf, &h_voice_lu3_buf[o_lu3_buf], sizeof l_voice_lu3_buf);
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * (h_nvp * 3);
		f32* v49 = r_v49 + (bi) * (h_nvp * 2);

			// LOOP  7 [6] Audio voices x 2
			if (pg0_any == 2 || (pg0_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg0[vi] == 2 || (pg0[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  0 [2 5] Block 1
				{ int i = vi;
					l_voice_v0[(i) - o_v0] = in0[(i) * 3 + 1]; // 1 Input
					l_voice_v17[(i) - o_v17] = ((std::exp2(((l_voice_v8[(i) - o_v8] + f64(l_voice_v0[(i) - o_v0])) * 0.08333333333333333)) * l_voice_v13[(i) - o_v13]) * l_voice_v16[(i) - o_v16]); // 11 Rate
					l_voice_v34[(i) - o_v34] = (l_voice_v17[(i) - o_v17] + l_voice_v32[(i) - o_v32]); // 15 Rate
				}

			}
			if (pg1_any == 2 || (pg1_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg1[vi] == 2 || (pg1[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  1 [] Block 1
				{ int i = vi;
					l_voice_v1[(i) - o_v1] = in0[(i) * 3 + 2]; // 2 Input
					l_voice_v45[(i) - o_v45] = (l_voice_v1[(i) - o_v1] * 0.007874016f); // 19 Rate
					l_voice_v46[(i) - o_v46] = (l_voice_v45[(i) - o_v45] * l_voice_v45[(i) - o_v45]); // 20 Rate
				}

			}
			if (pg2_any == 2 || (pg2_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg2[vi] == 2 || (pg2[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  3 [2] Block 1
				{ int i = vi;
					l_voice_v2[(i) - o_v2] = in0[(i) * 3 + 0]; // 4 Input
					l_voice_v23[(i) - o_v23] = ((l_voice_v2[(i) - o_v2] > 0.0f) * l_voice_v22[(i) - o_v22]); // 6 Rate
				}

			}
			
			// LOOP  4 [0 2 3] Audio 1
	f64* v18 = h_s_v18;
	f32* v42 = h_s_v42;

			for (usize i = G * 1; i < G * 1 + 4; ++i) {
				if (vidle[i]) { continue; }
				v18[i] = l_voice_d0[(i) - o_d0]; // 7 Broadcast
				f64 v19 = (v18[i] + l_voice_v17[(i) - o_v17]); // 12 FanOut
				l_voice_d0[(i) - o_d0] = ((l_voice_v23[(i) - o_v23] * (v19 >= l_voice_v24[(i) - o_v24])) ? (l_voice_v34[(i) - o_v34] + v18[i]) : v19); // 16
				v42[i] = f32((v18[i] < l_voice_v40[(i) - o_v40])); // 18 Broadcast
			}


			// LOOP  6 [1 2 4] Audio 2
			for (usize i = G * 2; i < G * 2 + 8; ++i) {
				if (vidle[i >> 1]) { v49[i] = 0; continue; }
				f32 v47 = ((f32((l_voice_lu3_buf[((i >> 1)) - o_lu3_buf] ? tzpl_buf_cubic(l_voice_lu3_buf[((i >> 1)) - o_lu3_buf]->data[tzpl_buf_chan(i % 2, l_voice_lu3_buf[((i >> 1)) - o_lu3_buf]->chans)], l_voice_lu3_buf[((i >> 1)) - o_lu3_buf]->length, f64(v18[i >> 1])) : 0.0)) * v42[i >> 1]) * l_voice_v46[(i >> 1) - o_v46]); // 21 Temp
				v49[i] = live_peak1(vtrack, vlive[(i)], vpeak[(i)], v47);
			}


		}
		std::memcpy(&h_voice_v0[o_v0], l_voice_v0, sizeof l_voice_v0);
		std::memcpy(&h_voice_v17[o_v17], l_voice_v17, sizeof l_voice_v17);
		std::memcpy(&h_voice_v8[o_v8], l_voice_v8, sizeof l_voice_v8);
		std::memcpy(&h_voice_v13[o_v13], l_voice_v13, sizeof l_voice_v13);
		std::memcpy(&h_voice_v16[o_v16], l_voice_v16, sizeof l_voice_v16);
		std::memcpy(&h_voice_v34[o_v34], l_voice_v34, sizeof l_voice_v34);
		std::memcpy(&h_voice_v32[o_v32], l_voice_v32, sizeof l_voice_v32);
		std::memcpy(&h_voice_v1[o_v1], l_voice_v1, sizeof l_voice_v1);
		std::memcpy(&h_voice_v45[o_v45], l_voice_v45, sizeof l_voice_v45);
		std::memcpy(&h_voice_v46[o_v46], l_voice_v46, sizeof l_voice_v46);
		std::memcpy(&h_voice_v2[o_v2], l_voice_v2, sizeof l_voice_v2);
		std::memcpy(&h_voice_v23[o_v23], l_voice_v23, sizeof l_voice_v23);
		std::memcpy(&h_voice_v22[o_v22], l_voice_v22, sizeof l_voice_v22);
		std::memcpy(&h_voice_d0[o_d0], l_voice_d0, sizeof l_voice_d0);
		std::memcpy(&h_voice_v24[o_v24], l_voice_v24, sizeof l_voice_v24);
		std::memcpy(&h_voice_v40[o_v40], l_voice_v40, sizeof l_voice_v40);
		std::memcpy(&h_voice_lu3_buf[o_lu3_buf], l_voice_lu3_buf, sizeof l_voice_lu3_buf);
	}
	}
	{
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v49 = p->bt49;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v49 = r_v49 + (bi) * (h_nvp * 2);

		// LOOP  8 [7] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v51 = [&]{ f32 z = v49[i]; for (usize _k51 = 1; _k51 < (usize)p->nd1; ++_k51) { z = (z + v49[(i + _k51 * 2)]); } return z; }(); // 24 SeparateLoop
			r_out0[i][bi] = v51; // 25 Sink outlet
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
	u_smpLoopTail_g_scatter(p, off, n);
	p->pg_first = 0;
	memset(h_pg_vforce, 0, (size_t)h_nvp);
}

void u_smpLoopTail_g_process(u_smpLoopTail_g* p, i32 off, i32 n) {
	u_smpLoopTail_g_processVoices(p, off, n, p->nv, p->nvp, p->voice_lu3_buf, p->voice_v17, p->voice_v34, p->voice_v45, p->voice_v46, p->voice_v22, p->voice_v13, p->voice_v24, p->voice_v32, p->voice_v40, p->voice_v23, p->voice_v16, p->pg_vforce, p->voice_v0, p->voice_v1, p->voice_v8, p->voice_v2, p->voice_d0, p->vsilent, p->s_vidle, p->s_vlive, p->s_vgoff, p->s_vpeak, p->s_pgd0, p->vidle, p->s_pg0, p->s_pg1, p->s_pg2, p->s_v18, p->s_v42, p->pgv0);
}

tzpl_SErr u_smpLoopTail_g_resetVoice(u_smpLoopTail_g* p, i32 vi, i32 off) {
	if (vi < 0 || vi >= p->nv) return tzpl_errNoteNotFound;
	u_smpLoopTail_g_gather(p, off, 1);
	f32* in0 = p->bin0 + off * (p->nvp * 3);
	p->pg_vforce[vi] = 1;
	p->vidle[vi] = 0; p->vsilent[vi] = 0; p->vdone[vi] = 0.0f;
	p->voice_v0[vi] = 0;
	p->voice_v17[vi] = 0;
	p->voice_v34[vi] = 0;
	p->voice_v1[vi] = 0;
	p->voice_v45[vi] = 0;
	p->voice_v46[vi] = 0;
	p->voice_v3[vi] = 0;
	p->voice_v22[vi] = 0;
	p->voice_v8[vi] = 0;
	p->voice_v13[vi] = 0;
	p->voice_v24[vi] = 0;
	p->voice_v32[vi] = 0;
	p->voice_v40[vi] = 0;
	p->voice_v2[vi] = 0;
	p->voice_v23[vi] = 0;
	p->voice_d0[vi] = 0;

	// LOOP  2 [0 1] Reset 1
	{ int i = vi;
		p->voice_lu3_p[i] = std::min(std::max((i32)(in0[(i) * 3 + 1] + 0.5f), 0), 127); // 3 BankLookup
		p->voice_lu3_v[i] = std::min(std::max((i32)(in0[(i) * 3 + 2] + 0.5f), 0), 127);
		u_smpLoopTail_g_lu3_resolve(p, i);
		p->voice_v22[i] = p->voice_lu3_hasLoop[i]; // 5 Rate
		p->voice_v8[i] = -f64(p->voice_lu3_rootKey[i]); // 8 Rate
		p->voice_v13[i] = p->voice_lu3_sr[i]; // 9 Rate
		p->voice_v24[i] = p->voice_lu3_loopEnd[i]; // 13 Rate
		p->voice_v32[i] = (p->voice_lu3_loopStart[i] - p->voice_v24[i]); // 14 Rate
		p->voice_v40[i] = p->voice_lu3_len[i]; // 17 Rate
	}

	return tzpl_errNone;
}

tzpl_SampleBank* u_smpLoopTail_g_swapSampleBank(u_smpLoopTail_g* p, i64 bankID, tzpl_SampleBank* newBank) {
	tzpl_SampleBank* old = nullptr;
	switch (bankID) {
		case 0:
			old = p->bank0; p->bank0 = newBank;
			for (int v = 0; v < p->nvp; ++v) u_smpLoopTail_g_lu3_resolve(p, v);
			break;
	}
	return old;
}

tzpl_SampleBank* swapSampleBank(tzpl_SynthData* p, int64_t bankID, tzpl_SampleBank* newBank) {
	return u_smpLoopTail_g_swapSampleBank((u_smpLoopTail_g*)p, bankID, newBank);
}

tzpl_SynthFuns u_smpLoopTail_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_smpLoopTail_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_smpLoopTail_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_smpLoopTail_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_smpLoopTail_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_smpLoopTail_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_smpLoopTail_g_process,
	.resetVoice = (tzpl_SErr (*)(tzpl_SynthData*, int32_t, int32_t))u_smpLoopTail_g_resetVoice,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_smpLoopTail_g";
	def.funs = u_smpLoopTail_g_funs;
	def.num_ins = 1;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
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


static tzpl_SErr u_smpLoopTail_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	(void)ins; (void)outs;
	if (3 * a[0] > 65536) return tzpl_errResourceLimit;
	ins[0].dims[0] = (uint32_t)(1);
	ins[0].dims[1] = (uint32_t)(1);
	ins[0].dims[2] = (uint32_t)(a[0]);
	ins[0].dims[3] = (uint32_t)(3);
	ins[0].rank = 2;
	outs[0].dims[0] = (uint32_t)(1);
	outs[0].dims[1] = (uint32_t)(1);
	outs[0].dims[2] = (uint32_t)(1);
	outs[0].dims[3] = (uint32_t)(2);
	outs[0].rank = 1;
	return tzpl_errNone;
}

tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = { {"voices", 8} };
	tzpl_ArgDefList list = {1, args, u_smpLoopTail_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_smpLoopTail_g_allocArgs};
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




} // namespace tzplv_u_smpLoopTail_g

namespace {
struct u_smpLoopTail_Variants {
	tzpl_SynthDef defs[1];
	u_smpLoopTail_Variants() {
		defs[0] = tzplv_u_smpLoopTail_0::load();
	}
};
u_smpLoopTail_Variants const& u_smpLoopTail_variants() { static u_smpLoopTail_Variants v; return v; }
const int64_t u_smpLoopTail_variantArgs[1][1] = {
	{8},
};
int u_smpLoopTail_findVariant(const int64_t* a) {
	for (int k = 0; k < 1; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_smpLoopTail_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_smpLoopTail_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	int k = u_smpLoopTail_findVariant(a);
	if (k < 0) return tzplv_u_smpLoopTail_g::loadArgDefs().shapes(a, ins, outs);
	tzpl_SynthDef const& d = u_smpLoopTail_variants().defs[k];
	for (int i = 0; i < d.num_ins; ++i) ins[i] = d.ins[i].type.shape;
	for (int i = 0; i < d.num_outs; ++i) outs[i] = d.outs[i].type.shape;
	return tzpl_errNone;
}

static tzpl_SynthData* u_smpLoopTail_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_smpLoopTail_findVariant(a);
	if (k < 0) return tzplv_u_smpLoopTail_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_smpLoopTail_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_smpLoopTail_variants().defs[0];
	def.name = "u_smpLoopTail";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"voices", 8},
	};
	tzpl_ArgDefList list = {1, args, u_smpLoopTail_shapes, u_smpLoopTail_allocArgs};
	return list;
}

static tzpl_SampleBankDefList loadSampleBankDefs() { return tzplv_u_smpLoopTail_0::loadSampleBankDefs(); }

static tzpl_TagList loadTags() { return tzplv_u_smpLoopTail_0::loadTags(); }

static tzpl_NoteParamDefList loadNoteParamDefs() { return tzplv_u_smpLoopTail_0::loadNoteParamDefs(); }

static tzpl_SampleBank* swapSampleBank(tzpl_SynthData* p, int64_t bankID, tzpl_SampleBank* newBank) {
	if (p->funs.process == u_smpLoopTail_variants().defs[0].funs.process) return tzplv_u_smpLoopTail_0::swapSampleBank(p, bankID, newBank);
	if (p->funs.process == tzplv_u_smpLoopTail_g::load().funs.process) return tzplv_u_smpLoopTail_g::swapSampleBank(p, bankID, newBank);
	return newBank;
}

extern "C" const tzpl_StaticPlugin tzplp_u_smpLoopTail = {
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
