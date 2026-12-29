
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

// ---- variant 0: u_resonBank(8)
namespace tzplv_u_resonBank_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_resonBank_v0_funs;

typedef struct u_resonBank_v0 {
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
	f32 c48[8];
	f32 c35[8];
	f32 c80[8];

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin3;

	RandState1 voice_rgen1[8];
	f32 voice_v5[8];
	i32 voice_v20[8];
	f32 voice_v23[8];
	f32 voice_v26[8];
	f32 voice_v6[8];
	f32 voice_v39[8];
	f32 voice_v58[8];
	f32 voice_v24[8];
	f32 voice_v34[8];
	f32 voice_v45[8];
	f32 voice_v53[64];
	f32 voice_v67[64];
	f32 voice_v3[8];
	f32 voice_v36[64];
	f32 voice_v40[64];
	f32 voice_v63[64];
	f32 voice_v4[8];
	// per-voice delays (SoA)
	f32 voice_d0[8];
	f32 voice_d1[8][2];
	f32 voice_d2[64][2];

	u64 voice_d0_mask[8];
	u64 voice_d1_wrpos[8];
	u64 voice_d1_mask[8];
	u64 voice_d2_wrpos[8];
	u64 voice_d2_mask[8];

	// idle voices: skipped until their next note
	u8 vidle[8];
	i64 vsilent[8];
	f32 vdone[8];

	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv0[1];
	u32 pgv2[1];
	u32 pgv3[24];
	u8 pg_first;
	u8 pg_vforce[8];

} u_resonBank_v0;

u_resonBank_v0* u_resonBank_v0_alloc(int32_t maxBlock) {
	u_resonBank_v0* p = (u_resonBank_v0*)calloc(1, sizeof(u_resonBank_v0));
	p->funs = u_resonBank_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin3 = (f32*)calloc((size_t)maxBlock * 24, sizeof(f32));
	return p;
}

tzpl_SErr u_resonBank_v0_free(u_resonBank_v0* p) {
	tzpl_SErr u_resonBank_v0_uninit(u_resonBank_v0* p);
	u_resonBank_v0_uninit(p);
	free(p->bin3);
	free(p);
	return tzpl_errNone;
}

static inline void u_resonBank_v0_gather(u_resonBank_v0* p, i32 from, i32 count) {
	for (int c = 0; c < 24; ++c) {
		const f32* src = (const f32*)p->ins[3].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin3[i * 24 + c] = src[i];
	}
}

static inline void u_resonBank_v0_scatter(u_resonBank_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_resonBank_v0_init(u_resonBank_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	f32* in3 = p->bin3; (void)in3;
	static f32 k48[8] = {1.0f, 0.78f, 0.62f, 0.5f, 0.42f, 0.36f, 0.31f, 0.27f};
	memcpy(p->c48, k48, 8 * sizeof(f32));
	static f32 k35[8] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f};
	memcpy(p->c35, k35, 8 * sizeof(f32));
	static f32 k80[8] = {1.0f, 0.62f, 0.45f, 0.35f, 0.28f, 0.22f, 0.18f, 0.15f};
	memcpy(p->c80, k80, 8 * sizeof(f32));
	for (int v = 0; v < 8; ++v) {
		arc4seedrand(p->voice_rgen1[v]);
	}

	// LOOP  2 [] Init 1
	// SIMD 4x (flat voice)
	for (usize i = 0; i < 8; i += 4) {
		*(f32x4*)(&p->voice_v6[i]) = (f32x4)((f32)(p->fs)); // 5 Rate
		*(f32x4*)(&p->voice_v39[i]) = ((f32x4)(0.45f) * *(f32x4*)(&p->voice_v6[i])); // 20 Rate
		*(f32x4*)(&p->voice_v58[i]) = (f32x4)((f32)(p->sd)); // 21 Rate
	}

	for (int v = 0; v < 8; ++v) p->voice_d1_wrpos[v] = 0;
	for (int v = 0; v < 8; ++v) p->voice_d1_mask[v] = 1;
	for (int v = 0; v < 8; ++v) p->voice_d2_wrpos[v] = 0;
	for (int v = 0; v < 8; ++v) p->voice_d2_mask[v] = 1;
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv0, 0xff, sizeof(p->pgv0));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	p->pg_first = 1;
	memset(p->pg_vforce, 1, sizeof(p->pg_vforce));
	return tzpl_errNone;
}

tzpl_SErr u_resonBank_v0_uninit(u_resonBank_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_resonBank_v0_reset(u_resonBank_v0* p) {
	u_resonBank_v0_uninit(p);
	u_resonBank_v0_init(p);
	return tzpl_errNone;
}

void u_resonBank_v0_process(u_resonBank_v0* p, i32 off, i32 n) {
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
	u8 pgd1 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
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
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2[8];
	u8 pg2_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd1, p->pg_vforce[v]});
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
	u8 pg5[8];
	u8 pg5_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd1, pgd0, p->pg_vforce[v]});
		m = std::max(m, pgd3[v * 3 + 0]);
		pg5[v] = m;
		if (m > pg5_any) pg5_any = m;
	}
	u8 pg6 = std::max<u8>({p->pg_first, pgd2});
	u8 pg7[8];
	u8 pg7_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd2, p->pg_vforce[v]});
		pg7[v] = m;
		if (m > pg7_any) pg7_any = m;
	}
	u8 pg8[8];
	u8 pg8_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, p->pg_vforce[v]});
		m = std::max(m, pgd3[v * 3 + 1]);
		pg8[v] = m;
		if (m > pg8_any) pg8_any = m;
	}
	u8 pg9[8];
	u8 pg9_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd2, p->pg_vforce[v]});
		m = std::max(m, pgd3[v * 3 + 1]);
		pg9[v] = m;
		if (m > pg9_any) pg9_any = m;
	}
	u8 pg10[8];
	u8 pg10_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, p->pg_vforce[v]});
		m = std::max(m, pgd3[v * 3 + 2]);
		pg10[v] = m;
		if (m > pg10_any) pg10_any = m;
	}
	i32 pgS1 = pg1 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS6 = pg6 == 2;
	if (p->pg_first || pgd3_any) for (int c = 0; c < 24; ++c) {
		const f32* src = (const f32*)p->ins[3].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin3[i * 24 + c] = src[i];
	}
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in1 = r_in1 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32* in3 = r_in3 + (bi) * 24;
		f32* out0 = r_out0 + (bi) * 1;

		// LOOP 15 [13] Audio 8
	f32 v88[8];

		if (pg0_any == 2 || (pg0_any == 1 && bi == off))
		for (int vi = 0; vi < 8; ++vi) {
			if (!(pg0[vi] == 2 || (pg0[vi] == 1 && bi == off)) || vidle[vi]) continue;

			// LOOP  0 [] Block 1
			{ int i = vi;
				p->voice_v5[i] = in3[(i) * 3 + 0]; // 1 Input
				p->voice_v20[i] = (p->voice_v5[i] > 0.0f); // 2 Rate
				p->voice_v23[i] = (p->voice_v20[i] ? 1.0f : 0.0f); // 3 Rate
				p->voice_v26[i] = -p->voice_v23[i]; // 8 Rate
			}

		}
		if (pg5_any == 2 || (pg5_any == 1 && bi == off))
		for (int vi = 0; vi < 8; ++vi) {
			if (!(pg5[vi] == 2 || (pg5[vi] == 1 && bi == off)) || vidle[vi]) continue;

			// LOOP  4 [0 1 2 3] Block 1
			{ int i = vi;
				p->voice_v24[i] = (p->voice_v20[i] ? std::pow(0.01f, (1.0f / (in0[0] * p->voice_v6[i]))) : std::pow(0.01f, (1.0f / (in1[0] * p->voice_v6[i])))); // 7 Rate
			}

		}
		if (pg7_any == 2 || (pg7_any == 1 && bi == off))
		for (int vi = 0; vi < 8; ++vi) {
			if (!(pg7[vi] == 2 || (pg7[vi] == 1 && bi == off)) || vidle[vi]) continue;

			// LOOP  7 [2 6] Block 1
			{ int i = vi;
				p->voice_v34[i] = std::max(in2[0], 0.05f); // 12 Rate
				p->voice_v45[i] = (3.0f / std::sqrt((p->voice_v34[i] * p->voice_v6[i]))); // 13 Rate
			}

		}
		if (pg7_any == 2 || (pg7_any == 1 && bi == off))
		for (int vi = 0; vi < 8; ++vi) {
			if (!(pg7[vi] == 2 || (pg7[vi] == 1 && bi == off)) || vidle[vi]) continue;

			// LOOP  8 [2 7] Block 8
			for (int i = vi * 8; i < vi * 8 + 8; ++i) {
				p->voice_v53[i] = (1.0f / ((p->voice_v34[i >> 3] * p->c48[i & 7]) * p->voice_v6[i >> 3])); // 17 Rate
				p->voice_v67[i] = -std::pow(0.001f, (p->voice_v53[i] + p->voice_v53[i])); // 23 Rate
			}

		}
		if (pg8_any == 2 || (pg8_any == 1 && bi == off))
		for (int vi = 0; vi < 8; ++vi) {
			if (!(pg8[vi] == 2 || (pg8[vi] == 1 && bi == off)) || vidle[vi]) continue;

			// LOOP  9 [] Block 1
			{ int i = vi;
				p->voice_v3[i] = in3[(i) * 3 + 1]; // 18 Input
			}

		}
		if (pg8_any == 2 || (pg8_any == 1 && bi == off))
		for (int vi = 0; vi < 8; ++vi) {
			if (!(pg8[vi] == 2 || (pg8[vi] == 1 && bi == off)) || vidle[vi]) continue;

			// LOOP 10 [2 9] Block 8
			for (int i = vi * 8; i < vi * 8 + 8; ++i) {
				p->voice_v36[i] = (p->voice_v3[i >> 3] * p->c35[i & 7]); // 19 Rate
				p->voice_v40[i] = (p->voice_v36[i] < p->voice_v39[i >> 3]); // 26 Rate
			}

		}
		if (pg9_any == 2 || (pg9_any == 1 && bi == off))
		for (int vi = 0; vi < 8; ++vi) {
			if (!(pg9[vi] == 2 || (pg9[vi] == 1 && bi == off)) || vidle[vi]) continue;

			// LOOP 11 [2 8 10] Block 8
			for (int i = vi * 8; i < vi * 8 + 8; ++i) {
				p->voice_v63[i] = ((2.0f * std::pow(0.001f, p->voice_v53[i])) * std::cos(((std::min(p->voice_v36[i], p->voice_v39[i >> 3]) * 6.2831855f) * p->voice_v58[i >> 3]))); // 22 Rate
			}

		}
		if (pg10_any == 2 || (pg10_any == 1 && bi == off))
		for (int vi = 0; vi < 8; ++vi) {
			if (!(pg10[vi] == 2 || (pg10[vi] == 1 && bi == off)) || vidle[vi]) continue;

			// LOOP 14 [] Block 1
			{ int i = vi;
				p->voice_v4[i] = in3[(i) * 3 + 2]; // 29 Input
			}

		}
		
		// LOOP  5 [0 4 7] Audio 1
	f32 v72[8];

		for (int i = 0; i < 8; ++i) {
			if (vidle[i]) { continue; }
			f32 v29 = (p->voice_v23[i] + (p->voice_v24[i] * (p->voice_v26[i] + p->voice_d0[i]))); // 9 FanOut
			p->voice_d0[i] = v29; // 10
			f32 v46 = ((birandf(p->voice_rgen1[i]) * v29) * p->voice_v45[i]); // 14 FanOut
			v72[i] = (0.5f * (v46 - (p->voice_d1_wrpos[i] >= u64(2) ? p->voice_d1[i][(p->voice_d1_wrpos[i] - u64(2)) & 1] : 0.0f))); // 16 Broadcast
			p->voice_d1[i][p->voice_d1_wrpos[i] & 1] = v46; // 15
		}


		// LOOP 12 [5 8 10 11] Audio 8
	f32 v82[64];

		// SIMD 4x (flat voice)
		for (usize i = 0; i < 64; i += 4) {
			if (vidle[(i) >> 3]) { continue; }
			f32x4 v78 = (((f32x4)(v72[(i >> 3)]) + (*(f32x4*)(&p->voice_v63[i]) * f32x4{(p->voice_d2_wrpos[(i >> 3)] >= u64(1) ? p->voice_d2[i][(p->voice_d2_wrpos[(i >> 3)] - u64(1)) & 1] : 0.0f), (p->voice_d2_wrpos[((i + 1) >> 3)] >= u64(1) ? p->voice_d2[(i + 1)][(p->voice_d2_wrpos[((i + 1) >> 3)] - u64(1)) & 1] : 0.0f), (p->voice_d2_wrpos[((i + 2) >> 3)] >= u64(1) ? p->voice_d2[(i + 2)][(p->voice_d2_wrpos[((i + 2) >> 3)] - u64(1)) & 1] : 0.0f), (p->voice_d2_wrpos[((i + 3) >> 3)] >= u64(1) ? p->voice_d2[(i + 3)][(p->voice_d2_wrpos[((i + 3) >> 3)] - u64(1)) & 1] : 0.0f)})) + (*(f32x4*)(&p->voice_v67[i]) * f32x4{(p->voice_d2_wrpos[(i >> 3)] >= u64(2) ? p->voice_d2[i][(p->voice_d2_wrpos[(i >> 3)] - u64(2)) & 1] : 0.0f), (p->voice_d2_wrpos[((i + 1) >> 3)] >= u64(2) ? p->voice_d2[(i + 1)][(p->voice_d2_wrpos[((i + 1) >> 3)] - u64(2)) & 1] : 0.0f), (p->voice_d2_wrpos[((i + 2) >> 3)] >= u64(2) ? p->voice_d2[(i + 2)][(p->voice_d2_wrpos[((i + 2) >> 3)] - u64(2)) & 1] : 0.0f), (p->voice_d2_wrpos[((i + 3) >> 3)] >= u64(2) ? p->voice_d2[(i + 3)][(p->voice_d2_wrpos[((i + 3) >> 3)] - u64(2)) & 1] : 0.0f)})); // 24 FanOut
			f32x4 _dw2 = v78; // 25 DelayWrite
			p->voice_d2[i][p->voice_d2_wrpos[(i >> 3)] & 1] = _dw2[0];
			p->voice_d2[(i + 1)][p->voice_d2_wrpos[((i + 1) >> 3)] & 1] = _dw2[1];
			p->voice_d2[(i + 2)][p->voice_d2_wrpos[((i + 2) >> 3)] & 1] = _dw2[2];
			p->voice_d2[(i + 3)][p->voice_d2_wrpos[((i + 3) >> 3)] & 1] = _dw2[3];
			*(f32x4*)(&v82[i]) = ((v78 * *(f32x4*)(&p->c80[i & 7])) * *(f32x4*)(&p->voice_v40[i])); // 27 Temp
		}


		// LOOP 13 [12 14] Audio 1
		for (int i = 0; i < 8; ++i) {
			if (vidle[i]) { v88[i] = 0; continue; }
			f32 v83 = reduce_rows<8, 1>(0, v82 + i * 8, [](f32 z, f32 x){ return (z + x); }); // 28 SeparateLoop
			f32 v86 = ((v83 * p->voice_v4[i]) * 0.7f); // 30 Temp
			v88[i] = live_peak1(vtrack, vlive[(i)], vpeak[(i)], v86);
		}

		for (int v = 0; v < 8; ++v) ++p->voice_d1_wrpos[v];
		for (int v = 0; v < 8; ++v) ++p->voice_d2_wrpos[v];



		// LOOP 16 [15] Audio 1
		f32 v90 = reduce_rows<8, 1>(0, v88, [](f32 z, f32 x){ return (z + x); }); // 33 SeparateLoop
		out0[0] = v90; // 34 Sink outlet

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
	u_resonBank_v0_scatter(p, off, n);
	p->pg_first = 0;
	memset(p->pg_vforce, 0, sizeof(p->pg_vforce));
}

tzpl_SErr u_resonBank_v0_resetVoice(u_resonBank_v0* p, i32 vi, i32 off) {
	if (vi < 0 || vi >= 8) return tzpl_errNoteNotFound;
	u_resonBank_v0_gather(p, off, 1);
	f32* in0 = (f32*)p->ins[0].chans[0] + off;
	f32* in1 = (f32*)p->ins[1].chans[0] + off;
	f32* in2 = (f32*)p->ins[2].chans[0] + off;
	f32* in3 = p->bin3 + off * 24;
	p->pg_vforce[vi] = 1;
	p->vidle[vi] = 0; p->vsilent[vi] = 0; p->vdone[vi] = 0.0f;
	p->voice_v5[vi] = 0;
	p->voice_v20[vi] = 0;
	p->voice_v23[vi] = 0;
	p->voice_v26[vi] = 0;
	p->voice_v24[vi] = 0;
	p->voice_v34[vi] = 0;
	p->voice_v45[vi] = 0;
	for (int c = 0; c < 8; ++c) p->voice_v53[vi * 8 + c] = 0;
	for (int c = 0; c < 8; ++c) p->voice_v67[vi * 8 + c] = 0;
	p->voice_v3[vi] = 0;
	for (int c = 0; c < 8; ++c) p->voice_v36[vi * 8 + c] = 0;
	for (int c = 0; c < 8; ++c) p->voice_v40[vi * 8 + c] = 0;
	for (int c = 0; c < 8; ++c) p->voice_v63[vi * 8 + c] = 0;
	p->voice_v4[vi] = 0;
	p->voice_d0[vi] = 0;
	p->voice_d1_wrpos[vi] = 0;
	p->voice_d2_wrpos[vi] = 0;
	arc4seedrand(p->voice_rgen1[vi]);
	return tzpl_errNone;
}

tzpl_SynthFuns u_resonBank_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_resonBank_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_resonBank_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_resonBank_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_resonBank_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_resonBank_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_resonBank_v0_process,
	.resetVoice = (tzpl_SErr (*)(tzpl_SynthData*, int32_t, int32_t))u_resonBank_v0_resetVoice,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_resonBank_v0";
	def.funs = u_resonBank_v0_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"attack", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 1.0, 0.01, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"release", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.005, 2.0, 0.05, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"decay", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.1, 12.0, 2.5, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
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




} // namespace tzplv_u_resonBank_0

// ---- the general body: any other arguments
namespace tzplv_u_resonBank_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_resonBank_g_funs;

typedef struct u_resonBank_g {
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

	// constants
	f32 c48[8];
	f32 c35[8];
	f32 c80[8];

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin3;

	RandState1 (*voice_rgen1);
	f32 (*voice_v5);
	i32 (*voice_v20);
	f32 (*voice_v23);
	f32 (*voice_v26);
	f32 (*voice_v6);
	f32 (*voice_v39);
	f32 (*voice_v58);
	f32 (*voice_v24);
	f32 (*voice_v34);
	f32 (*voice_v45);
	f32 (*voice_v53);
	f32 (*voice_v67);
	f32 (*voice_v3);
	f32 (*voice_v36);
	f32 (*voice_v40);
	f32 (*voice_v63);
	f32 (*voice_v4);
	// per-voice delays (SoA)
	f32 (*voice_d0);
	f32 (*voice_d1)[2];
	f32 (*voice_d2)[2];

	u64 (*voice_d0_mask);
	u64 (*voice_d1_wrpos);
	u64 (*voice_d1_mask);
	u64 (*voice_d2_wrpos);
	u64 (*voice_d2_mask);

	// idle voices: skipped until their next note
	u8 (*vidle);
	i64 (*vsilent);
	f32 (*vdone);

	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv0[1];
	u32 pgv2[1];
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
	u8* s_pg4;
	u8* s_pg5;
	u8* s_pg7;
	u8* s_pg8;
	u8* s_pg9;
	u8* s_pg10;
	f32* s_v88;
	f32* s_v72;
	f32* s_v82;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // 3*voices
	i32 nd1, nd1p; // voices

} u_resonBank_g;

static void u_resonBank_g_release(u_resonBank_g* p) {
	free(p->bin3);
	free(p->voice_rgen1);
	free(p->voice_v5);
	free(p->voice_v20);
	free(p->voice_v23);
	free(p->voice_v26);
	free(p->voice_v6);
	free(p->voice_v39);
	free(p->voice_v58);
	free(p->voice_v24);
	free(p->voice_v34);
	free(p->voice_v45);
	free(p->voice_v53);
	free(p->voice_v67);
	free(p->voice_v3);
	free(p->voice_v36);
	free(p->voice_v40);
	free(p->voice_v63);
	free(p->voice_v4);
	free(p->voice_d0);
	free(p->voice_d0_mask);
	free(p->voice_d1);
	free(p->voice_d1_wrpos);
	free(p->voice_d1_mask);
	free(p->voice_d2);
	free(p->voice_d2_wrpos);
	free(p->voice_d2_mask);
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
	free(p->s_pg4);
	free(p->s_pg5);
	free(p->s_pg7);
	free(p->s_pg8);
	free(p->s_pg9);
	free(p->s_pg10);
	free(p->s_v88);
	free(p->s_v72);
	free(p->s_v82);
	free(p);
}

u_resonBank_g* u_resonBank_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_resonBank_g* p = (u_resonBank_g*)calloc(1, sizeof(u_resonBank_g));
	if (!p) return nullptr;
	p->funs = u_resonBank_g_funs;
	p->nd0 = (i32)(3 * a[0]); p->nd0p = (p->nd0 + 3) & ~3; // 3*voices
	p->nd1 = (i32)(a[0]); p->nd1p = (p->nd1 + 3) & ~3; // voices
	p->nv = (i32)(a[0]); p->nvp = (p->nv + 3) & ~3; // voices: voices
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin3 = (f32*)calloc((size_t)maxBlock * (p->nvp * 3), sizeof(f32))) != nullptr;
	ok &= (p->voice_rgen1 = (decltype(p->voice_rgen1))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_rgen1))) != nullptr;
	ok &= (p->voice_v5 = (decltype(p->voice_v5))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v5))) != nullptr;
	ok &= (p->voice_v20 = (decltype(p->voice_v20))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v20))) != nullptr;
	ok &= (p->voice_v23 = (decltype(p->voice_v23))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v23))) != nullptr;
	ok &= (p->voice_v26 = (decltype(p->voice_v26))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v26))) != nullptr;
	ok &= (p->voice_v6 = (decltype(p->voice_v6))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v6))) != nullptr;
	ok &= (p->voice_v39 = (decltype(p->voice_v39))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v39))) != nullptr;
	ok &= (p->voice_v58 = (decltype(p->voice_v58))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v58))) != nullptr;
	ok &= (p->voice_v24 = (decltype(p->voice_v24))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v24))) != nullptr;
	ok &= (p->voice_v34 = (decltype(p->voice_v34))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v34))) != nullptr;
	ok &= (p->voice_v45 = (decltype(p->voice_v45))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v45))) != nullptr;
	ok &= (p->voice_v53 = (decltype(p->voice_v53))voice_calloc((size_t)p->nvp * 8, sizeof(*p->voice_v53))) != nullptr;
	ok &= (p->voice_v67 = (decltype(p->voice_v67))voice_calloc((size_t)p->nvp * 8, sizeof(*p->voice_v67))) != nullptr;
	ok &= (p->voice_v3 = (decltype(p->voice_v3))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v3))) != nullptr;
	ok &= (p->voice_v36 = (decltype(p->voice_v36))voice_calloc((size_t)p->nvp * 8, sizeof(*p->voice_v36))) != nullptr;
	ok &= (p->voice_v40 = (decltype(p->voice_v40))voice_calloc((size_t)p->nvp * 8, sizeof(*p->voice_v40))) != nullptr;
	ok &= (p->voice_v63 = (decltype(p->voice_v63))voice_calloc((size_t)p->nvp * 8, sizeof(*p->voice_v63))) != nullptr;
	ok &= (p->voice_v4 = (decltype(p->voice_v4))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v4))) != nullptr;
	ok &= (p->voice_d0 = (decltype(p->voice_d0))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d0))) != nullptr;
	ok &= (p->voice_d0_mask = (decltype(p->voice_d0_mask))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d0_mask))) != nullptr;
	ok &= (p->voice_d1 = (decltype(p->voice_d1))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d1))) != nullptr;
	ok &= (p->voice_d1_wrpos = (decltype(p->voice_d1_wrpos))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d1_wrpos))) != nullptr;
	ok &= (p->voice_d1_mask = (decltype(p->voice_d1_mask))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d1_mask))) != nullptr;
	ok &= (p->voice_d2 = (decltype(p->voice_d2))voice_calloc((size_t)p->nvp * 8, sizeof(*p->voice_d2))) != nullptr;
	ok &= (p->voice_d2_wrpos = (decltype(p->voice_d2_wrpos))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d2_wrpos))) != nullptr;
	ok &= (p->voice_d2_mask = (decltype(p->voice_d2_mask))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d2_mask))) != nullptr;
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
	ok &= (p->s_pg4 = (decltype(p->s_pg4))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg4))) != nullptr;
	ok &= (p->s_pg5 = (decltype(p->s_pg5))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg5))) != nullptr;
	ok &= (p->s_pg7 = (decltype(p->s_pg7))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg7))) != nullptr;
	ok &= (p->s_pg8 = (decltype(p->s_pg8))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg8))) != nullptr;
	ok &= (p->s_pg9 = (decltype(p->s_pg9))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg9))) != nullptr;
	ok &= (p->s_pg10 = (decltype(p->s_pg10))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg10))) != nullptr;
	ok &= (p->s_v88 = (decltype(p->s_v88))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_v88))) != nullptr;
	ok &= (p->s_v72 = (decltype(p->s_v72))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_v72))) != nullptr;
	ok &= (p->s_v82 = (decltype(p->s_v82))voice_calloc((size_t)p->nvp * 8, sizeof(*p->s_v82))) != nullptr;
	if (!ok) { u_resonBank_g_release(p); return nullptr; }
	// the padding voices are idle for good
	for (int v = p->nv; v < p->nvp; ++v) p->vidle[v] = 1;
	return p;
}

u_resonBank_g* u_resonBank_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {8};
	return u_resonBank_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_resonBank_g_free(u_resonBank_g* p) {
	tzpl_SErr u_resonBank_g_uninit(u_resonBank_g* p);
	u_resonBank_g_uninit(p);
	u_resonBank_g_release(p);
	return tzpl_errNone;
}

static inline void u_resonBank_g_gather(u_resonBank_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, (p->nvp * 3), from, count, p->bin3);
}

static inline void u_resonBank_g_scatter(u_resonBank_g* p, i32 from, i32 count) {
}

tzpl_SErr u_resonBank_g_init(u_resonBank_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	f32* in3 = p->bin3; (void)in3;
	static f32 k48[8] = {1.0f, 0.78f, 0.62f, 0.5f, 0.42f, 0.36f, 0.31f, 0.27f};
	memcpy(p->c48, k48, 8 * sizeof(f32));
	static f32 k35[8] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f};
	memcpy(p->c35, k35, 8 * sizeof(f32));
	static f32 k80[8] = {1.0f, 0.62f, 0.45f, 0.35f, 0.28f, 0.22f, 0.18f, 0.15f};
	memcpy(p->c80, k80, 8 * sizeof(f32));
	for (int v = 0; v < p->nvp; ++v) {
		arc4seedrand(p->voice_rgen1[v]);
	}

	// LOOP  2 [] Init 1
	// SIMD 4x (flat voice)
	for (usize i = 0; i < p->nvp; i += 4) {
		*(f32x4*)(&p->voice_v6[i]) = (f32x4)((f32)(p->fs)); // 5 Rate
		*(f32x4*)(&p->voice_v39[i]) = ((f32x4)(0.45f) * *(f32x4*)(&p->voice_v6[i])); // 20 Rate
		*(f32x4*)(&p->voice_v58[i]) = (f32x4)((f32)(p->sd)); // 21 Rate
	}

	for (int v = 0; v < p->nvp; ++v) p->voice_d1_wrpos[v] = 0;
	for (int v = 0; v < p->nvp; ++v) p->voice_d1_mask[v] = 1;
	for (int v = 0; v < p->nvp; ++v) p->voice_d2_wrpos[v] = 0;
	for (int v = 0; v < p->nvp; ++v) p->voice_d2_mask[v] = 1;
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv0, 0xff, sizeof(p->pgv0));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv3, 0xff, sizeof(u32) * (size_t)p->nvp * 3);
	p->pg_first = 1;
	memset(p->pg_vforce, 1, (size_t)p->nvp);
	return tzpl_errNone;
}

tzpl_SErr u_resonBank_g_uninit(u_resonBank_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_resonBank_g_reset(u_resonBank_g* p) {
	u_resonBank_g_uninit(p);
	u_resonBank_g_init(p);
	return tzpl_errNone;
}

static inline void u_resonBank_g_processVoices(u_resonBank_g* p, i32 off, i32 n, const i32 h_nv, const i32 h_nvp,
		decltype(u_resonBank_g::voice_d1_wrpos) const h_voice_d1_wrpos,
		decltype(u_resonBank_g::voice_d2_wrpos) const h_voice_d2_wrpos,
		decltype(u_resonBank_g::voice_rgen1) const h_voice_rgen1,
		decltype(u_resonBank_g::voice_v20) const h_voice_v20,
		decltype(u_resonBank_g::voice_v23) const h_voice_v23,
		decltype(u_resonBank_g::voice_v26) const h_voice_v26,
		decltype(u_resonBank_g::voice_v39) const h_voice_v39,
		decltype(u_resonBank_g::voice_v58) const h_voice_v58,
		decltype(u_resonBank_g::voice_v24) const h_voice_v24,
		decltype(u_resonBank_g::voice_v34) const h_voice_v34,
		decltype(u_resonBank_g::voice_v45) const h_voice_v45,
		decltype(u_resonBank_g::voice_v53) const h_voice_v53,
		decltype(u_resonBank_g::voice_v67) const h_voice_v67,
		decltype(u_resonBank_g::voice_v36) const h_voice_v36,
		decltype(u_resonBank_g::voice_v40) const h_voice_v40,
		decltype(u_resonBank_g::voice_v63) const h_voice_v63,
		decltype(u_resonBank_g::pg_vforce) const h_pg_vforce,
		decltype(u_resonBank_g::voice_v5) const h_voice_v5,
		decltype(u_resonBank_g::voice_v6) const h_voice_v6,
		decltype(u_resonBank_g::voice_v3) const h_voice_v3,
		decltype(u_resonBank_g::voice_v4) const h_voice_v4,
		decltype(u_resonBank_g::voice_d0) const h_voice_d0,
		decltype(u_resonBank_g::voice_d1) const h_voice_d1,
		decltype(u_resonBank_g::voice_d2) const h_voice_d2,
		decltype(u_resonBank_g::vsilent) const h_vsilent,
		decltype(u_resonBank_g::s_vidle) const h_s_vidle,
		decltype(u_resonBank_g::s_vlive) const h_s_vlive,
		decltype(u_resonBank_g::s_vgoff) const h_s_vgoff,
		decltype(u_resonBank_g::s_vpeak) const h_s_vpeak,
		decltype(u_resonBank_g::s_pgd3) const h_s_pgd3,
		decltype(u_resonBank_g::s_pg10) const h_s_pg10,
		decltype(u_resonBank_g::vidle) const h_vidle,
		decltype(u_resonBank_g::s_pg0) const h_s_pg0,
		decltype(u_resonBank_g::s_pg2) const h_s_pg2,
		decltype(u_resonBank_g::s_pg4) const h_s_pg4,
		decltype(u_resonBank_g::s_pg5) const h_s_pg5,
		decltype(u_resonBank_g::s_pg7) const h_s_pg7,
		decltype(u_resonBank_g::s_pg8) const h_s_pg8,
		decltype(u_resonBank_g::s_pg9) const h_s_pg9,
		decltype(u_resonBank_g::s_v88) const h_s_v88,
		decltype(u_resonBank_g::s_v72) const h_s_v72,
		decltype(u_resonBank_g::s_v82) const h_s_v82,
		decltype(u_resonBank_g::pgv3) const h_pgv3) {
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
	u8 pgd1 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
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
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8* pg2 = h_s_pg2;
	u8 pg2_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd1, h_pg_vforce[v]});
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
	u8* pg5 = h_s_pg5;
	u8 pg5_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd1, pgd0, h_pg_vforce[v]});
		m = std::max(m, pgd3[v * 3 + 0]);
		pg5[v] = m;
		if (m > pg5_any) pg5_any = m;
	}
	u8 pg6 = std::max<u8>({p->pg_first, pgd2});
	u8* pg7 = h_s_pg7;
	u8 pg7_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd2, h_pg_vforce[v]});
		pg7[v] = m;
		if (m > pg7_any) pg7_any = m;
	}
	u8* pg8 = h_s_pg8;
	u8 pg8_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, h_pg_vforce[v]});
		m = std::max(m, pgd3[v * 3 + 1]);
		pg8[v] = m;
		if (m > pg8_any) pg8_any = m;
	}
	u8* pg9 = h_s_pg9;
	u8 pg9_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd2, h_pg_vforce[v]});
		m = std::max(m, pgd3[v * 3 + 1]);
		pg9[v] = m;
		if (m > pg9_any) pg9_any = m;
	}
	u8* pg10 = h_s_pg10;
	u8 pg10_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, h_pg_vforce[v]});
		m = std::max(m, pgd3[v * 3 + 2]);
		pg10[v] = m;
		if (m > pg10_any) pg10_any = m;
	}
	i32 pgS1 = pg1 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS6 = pg6 == 2;
	if (p->pg_first || pgd3_any) tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, (h_nvp * 3), off, n, p->bin3);
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in1 = r_in1 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32* in3 = r_in3 + (bi) * (h_nvp * 3);
		f32* out0 = r_out0 + (bi) * 1;

		// LOOP 15 [13] Audio voices x 1
	f32* v88 = h_s_v88;

		if (pg0_any == 2 || (pg0_any == 1 && bi == off))
		for (int vi = 0; vi < h_nvp; ++vi) {
			if (!(pg0[vi] == 2 || (pg0[vi] == 1 && bi == off)) || vidle[vi]) continue;

			// LOOP  0 [] Block 1
			{ int i = vi;
				h_voice_v5[i] = in3[(i) * 3 + 0]; // 1 Input
				h_voice_v20[i] = (h_voice_v5[i] > 0.0f); // 2 Rate
				h_voice_v23[i] = (h_voice_v20[i] ? 1.0f : 0.0f); // 3 Rate
				h_voice_v26[i] = -h_voice_v23[i]; // 8 Rate
			}

		}
		if (pg5_any == 2 || (pg5_any == 1 && bi == off))
		for (int vi = 0; vi < h_nvp; ++vi) {
			if (!(pg5[vi] == 2 || (pg5[vi] == 1 && bi == off)) || vidle[vi]) continue;

			// LOOP  4 [0 1 2 3] Block 1
			{ int i = vi;
				h_voice_v24[i] = (h_voice_v20[i] ? std::pow(0.01f, (1.0f / (in0[0] * h_voice_v6[i]))) : std::pow(0.01f, (1.0f / (in1[0] * h_voice_v6[i])))); // 7 Rate
			}

		}
		if (pg7_any == 2 || (pg7_any == 1 && bi == off))
		for (int vi = 0; vi < h_nvp; ++vi) {
			if (!(pg7[vi] == 2 || (pg7[vi] == 1 && bi == off)) || vidle[vi]) continue;

			// LOOP  7 [2 6] Block 1
			{ int i = vi;
				h_voice_v34[i] = std::max(in2[0], 0.05f); // 12 Rate
				h_voice_v45[i] = (3.0f / std::sqrt((h_voice_v34[i] * h_voice_v6[i]))); // 13 Rate
			}

		}
		if (pg7_any == 2 || (pg7_any == 1 && bi == off))
		for (int vi = 0; vi < h_nvp; ++vi) {
			if (!(pg7[vi] == 2 || (pg7[vi] == 1 && bi == off)) || vidle[vi]) continue;

			// LOOP  8 [2 7] Block 8
			for (int i = vi * 8; i < vi * 8 + 8; ++i) {
				h_voice_v53[i] = (1.0f / ((h_voice_v34[i >> 3] * p->c48[i & 7]) * h_voice_v6[i >> 3])); // 17 Rate
				h_voice_v67[i] = -std::pow(0.001f, (h_voice_v53[i] + h_voice_v53[i])); // 23 Rate
			}

		}
		if (pg8_any == 2 || (pg8_any == 1 && bi == off))
		for (int vi = 0; vi < h_nvp; ++vi) {
			if (!(pg8[vi] == 2 || (pg8[vi] == 1 && bi == off)) || vidle[vi]) continue;

			// LOOP  9 [] Block 1
			{ int i = vi;
				h_voice_v3[i] = in3[(i) * 3 + 1]; // 18 Input
			}

		}
		if (pg8_any == 2 || (pg8_any == 1 && bi == off))
		for (int vi = 0; vi < h_nvp; ++vi) {
			if (!(pg8[vi] == 2 || (pg8[vi] == 1 && bi == off)) || vidle[vi]) continue;

			// LOOP 10 [2 9] Block 8
			for (int i = vi * 8; i < vi * 8 + 8; ++i) {
				h_voice_v36[i] = (h_voice_v3[i >> 3] * p->c35[i & 7]); // 19 Rate
				h_voice_v40[i] = (h_voice_v36[i] < h_voice_v39[i >> 3]); // 26 Rate
			}

		}
		if (pg9_any == 2 || (pg9_any == 1 && bi == off))
		for (int vi = 0; vi < h_nvp; ++vi) {
			if (!(pg9[vi] == 2 || (pg9[vi] == 1 && bi == off)) || vidle[vi]) continue;

			// LOOP 11 [2 8 10] Block 8
			for (int i = vi * 8; i < vi * 8 + 8; ++i) {
				h_voice_v63[i] = ((2.0f * std::pow(0.001f, h_voice_v53[i])) * std::cos(((std::min(h_voice_v36[i], h_voice_v39[i >> 3]) * 6.2831855f) * h_voice_v58[i >> 3]))); // 22 Rate
			}

		}
		if (pg10_any == 2 || (pg10_any == 1 && bi == off))
		for (int vi = 0; vi < h_nvp; ++vi) {
			if (!(pg10[vi] == 2 || (pg10[vi] == 1 && bi == off)) || vidle[vi]) continue;

			// LOOP 14 [] Block 1
			{ int i = vi;
				h_voice_v4[i] = in3[(i) * 3 + 2]; // 29 Input
			}

		}
		
		// LOOP  5 [0 4 7] Audio 1
	f32* v72 = h_s_v72;

		for (int i = 0; i < h_nvp; ++i) {
			if (vidle[i]) { continue; }
			f32 v29 = (h_voice_v23[i] + (h_voice_v24[i] * (h_voice_v26[i] + h_voice_d0[i]))); // 9 FanOut
			h_voice_d0[i] = v29; // 10
			f32 v46 = ((birandf(h_voice_rgen1[i]) * v29) * h_voice_v45[i]); // 14 FanOut
			v72[i] = (0.5f * (v46 - (h_voice_d1_wrpos[i] >= u64(2) ? h_voice_d1[i][(h_voice_d1_wrpos[i] - u64(2)) & 1] : 0.0f))); // 16 Broadcast
			h_voice_d1[i][h_voice_d1_wrpos[i] & 1] = v46; // 15
		}


		// LOOP 12 [5 8 10 11] Audio 8
	f32* v82 = h_s_v82;

		// SIMD 4x (flat voice)
		for (usize i = 0; i < (h_nvp * 8); i += 4) {
			if (vidle[(i) >> 3]) { continue; }
			f32x4 v78 = (((f32x4)(v72[(i >> 3)]) + (*(f32x4*)(&h_voice_v63[i]) * f32x4{(h_voice_d2_wrpos[(i >> 3)] >= u64(1) ? h_voice_d2[i][(h_voice_d2_wrpos[(i >> 3)] - u64(1)) & 1] : 0.0f), (h_voice_d2_wrpos[((i + 1) >> 3)] >= u64(1) ? h_voice_d2[(i + 1)][(h_voice_d2_wrpos[((i + 1) >> 3)] - u64(1)) & 1] : 0.0f), (h_voice_d2_wrpos[((i + 2) >> 3)] >= u64(1) ? h_voice_d2[(i + 2)][(h_voice_d2_wrpos[((i + 2) >> 3)] - u64(1)) & 1] : 0.0f), (h_voice_d2_wrpos[((i + 3) >> 3)] >= u64(1) ? h_voice_d2[(i + 3)][(h_voice_d2_wrpos[((i + 3) >> 3)] - u64(1)) & 1] : 0.0f)})) + (*(f32x4*)(&h_voice_v67[i]) * f32x4{(h_voice_d2_wrpos[(i >> 3)] >= u64(2) ? h_voice_d2[i][(h_voice_d2_wrpos[(i >> 3)] - u64(2)) & 1] : 0.0f), (h_voice_d2_wrpos[((i + 1) >> 3)] >= u64(2) ? h_voice_d2[(i + 1)][(h_voice_d2_wrpos[((i + 1) >> 3)] - u64(2)) & 1] : 0.0f), (h_voice_d2_wrpos[((i + 2) >> 3)] >= u64(2) ? h_voice_d2[(i + 2)][(h_voice_d2_wrpos[((i + 2) >> 3)] - u64(2)) & 1] : 0.0f), (h_voice_d2_wrpos[((i + 3) >> 3)] >= u64(2) ? h_voice_d2[(i + 3)][(h_voice_d2_wrpos[((i + 3) >> 3)] - u64(2)) & 1] : 0.0f)})); // 24 FanOut
			f32x4 _dw2 = v78; // 25 DelayWrite
			h_voice_d2[i][h_voice_d2_wrpos[(i >> 3)] & 1] = _dw2[0];
			h_voice_d2[(i + 1)][h_voice_d2_wrpos[((i + 1) >> 3)] & 1] = _dw2[1];
			h_voice_d2[(i + 2)][h_voice_d2_wrpos[((i + 2) >> 3)] & 1] = _dw2[2];
			h_voice_d2[(i + 3)][h_voice_d2_wrpos[((i + 3) >> 3)] & 1] = _dw2[3];
			*(f32x4*)(&v82[i]) = ((v78 * *(f32x4*)(&p->c80[i & 7])) * *(f32x4*)(&h_voice_v40[i])); // 27 Temp
		}


		// LOOP 13 [12 14] Audio 1
		for (int i = 0; i < h_nvp; ++i) {
			if (vidle[i]) { v88[i] = 0; continue; }
			f32 v83 = reduce_rows<8, 1>(0, v82 + i * 8, [](f32 z, f32 x){ return (z + x); }); // 28 SeparateLoop
			f32 v86 = ((v83 * h_voice_v4[i]) * 0.7f); // 30 Temp
			v88[i] = live_peak1(vtrack, vlive[(i)], vpeak[(i)], v86);
		}

		for (int v = 0; v < h_nvp; ++v) ++h_voice_d1_wrpos[v];
		for (int v = 0; v < h_nvp; ++v) ++h_voice_d2_wrpos[v];



		// LOOP 16 [15] Audio 1
		f32 v90 = [&]{ f32 z = v88[0]; for (usize _k90 = 1; _k90 < (usize)p->nd1; ++_k90) { z = (z + v88[(0 + _k90)]); } return z; }(); // 33 SeparateLoop
		out0[0] = v90; // 34 Sink outlet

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
	u_resonBank_g_scatter(p, off, n);
	p->pg_first = 0;
	memset(h_pg_vforce, 0, (size_t)h_nvp);
}

void u_resonBank_g_process(u_resonBank_g* p, i32 off, i32 n) {
	u_resonBank_g_processVoices(p, off, n, p->nv, p->nvp, p->voice_d1_wrpos, p->voice_d2_wrpos, p->voice_rgen1, p->voice_v20, p->voice_v23, p->voice_v26, p->voice_v39, p->voice_v58, p->voice_v24, p->voice_v34, p->voice_v45, p->voice_v53, p->voice_v67, p->voice_v36, p->voice_v40, p->voice_v63, p->pg_vforce, p->voice_v5, p->voice_v6, p->voice_v3, p->voice_v4, p->voice_d0, p->voice_d1, p->voice_d2, p->vsilent, p->s_vidle, p->s_vlive, p->s_vgoff, p->s_vpeak, p->s_pgd3, p->s_pg10, p->vidle, p->s_pg0, p->s_pg2, p->s_pg4, p->s_pg5, p->s_pg7, p->s_pg8, p->s_pg9, p->s_v88, p->s_v72, p->s_v82, p->pgv3);
}

tzpl_SErr u_resonBank_g_resetVoice(u_resonBank_g* p, i32 vi, i32 off) {
	if (vi < 0 || vi >= p->nv) return tzpl_errNoteNotFound;
	u_resonBank_g_gather(p, off, 1);
	f32* in0 = (f32*)p->ins[0].chans[0] + off;
	f32* in1 = (f32*)p->ins[1].chans[0] + off;
	f32* in2 = (f32*)p->ins[2].chans[0] + off;
	f32* in3 = p->bin3 + off * (p->nvp * 3);
	p->pg_vforce[vi] = 1;
	p->vidle[vi] = 0; p->vsilent[vi] = 0; p->vdone[vi] = 0.0f;
	p->voice_v5[vi] = 0;
	p->voice_v20[vi] = 0;
	p->voice_v23[vi] = 0;
	p->voice_v26[vi] = 0;
	p->voice_v24[vi] = 0;
	p->voice_v34[vi] = 0;
	p->voice_v45[vi] = 0;
	for (int c = 0; c < 8; ++c) p->voice_v53[vi * 8 + c] = 0;
	for (int c = 0; c < 8; ++c) p->voice_v67[vi * 8 + c] = 0;
	p->voice_v3[vi] = 0;
	for (int c = 0; c < 8; ++c) p->voice_v36[vi * 8 + c] = 0;
	for (int c = 0; c < 8; ++c) p->voice_v40[vi * 8 + c] = 0;
	for (int c = 0; c < 8; ++c) p->voice_v63[vi * 8 + c] = 0;
	p->voice_v4[vi] = 0;
	p->voice_d0[vi] = 0;
	p->voice_d1_wrpos[vi] = 0;
	p->voice_d2_wrpos[vi] = 0;
	arc4seedrand(p->voice_rgen1[vi]);
	return tzpl_errNone;
}

tzpl_SynthFuns u_resonBank_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_resonBank_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_resonBank_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_resonBank_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_resonBank_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_resonBank_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_resonBank_g_process,
	.resetVoice = (tzpl_SErr (*)(tzpl_SynthData*, int32_t, int32_t))u_resonBank_g_resetVoice,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_resonBank_g";
	def.funs = u_resonBank_g_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"attack", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 1.0, 0.01, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"release", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.005, 2.0, 0.05, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"decay", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.1, 12.0, 2.5, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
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


static tzpl_SErr u_resonBank_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	tzpl_ArgDefList list = {1, args, u_resonBank_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_resonBank_g_allocArgs};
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




} // namespace tzplv_u_resonBank_g

namespace {
struct u_resonBank_Variants {
	tzpl_SynthDef defs[1];
	u_resonBank_Variants() {
		defs[0] = tzplv_u_resonBank_0::load();
	}
};
u_resonBank_Variants const& u_resonBank_variants() { static u_resonBank_Variants v; return v; }
const int64_t u_resonBank_variantArgs[1][1] = {
	{8},
};
int u_resonBank_findVariant(const int64_t* a) {
	for (int k = 0; k < 1; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_resonBank_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_resonBank_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	int k = u_resonBank_findVariant(a);
	if (k < 0) return tzplv_u_resonBank_g::loadArgDefs().shapes(a, ins, outs);
	tzpl_SynthDef const& d = u_resonBank_variants().defs[k];
	for (int i = 0; i < d.num_ins; ++i) ins[i] = d.ins[i].type.shape;
	for (int i = 0; i < d.num_outs; ++i) outs[i] = d.outs[i].type.shape;
	return tzpl_errNone;
}

static tzpl_SynthData* u_resonBank_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_resonBank_findVariant(a);
	if (k < 0) return tzplv_u_resonBank_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_resonBank_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_resonBank_variants().defs[0];
	def.name = "u_resonBank";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"voices", 8},
	};
	tzpl_ArgDefList list = {1, args, u_resonBank_shapes, u_resonBank_allocArgs};
	return list;
}

static tzpl_TagList loadTags() { return tzplv_u_resonBank_0::loadTags(); }

static tzpl_NoteParamDefList loadNoteParamDefs() { return tzplv_u_resonBank_0::loadNoteParamDefs(); }

extern "C" const tzpl_StaticPlugin tzplp_u_resonBank = {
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
