// fr2_run <in.f32> <out.f32> <sampleRate> <gainL dB> <gainR dB> [limiter 0/1] [hpfL 0/1] [hpfR 0/1] [clip 0/1] [de-crackle amount, -1 = off]
// Runs the engine over raw interleaved stereo float32 and writes the same. The output is late by the engine's
// latency (printed). Used to set the engine against recordings of the real unit.
#define _USE_MATH_DEFINES
#include "../Source/fr2/Fr2Limiter.h"
#include <cstdio>
#include <cstdlib>
int main(int argc, char** argv) {
    if (argc < 6) { std::fprintf(stderr, "usage: fr2_run in.f32 out.f32 rate gainL gainR [limiter] [hpfL] [hpfR] [clip]\n"); return 2; }
    FILE* in = std::fopen(argv[1], "rb"); FILE* out = std::fopen(argv[2], "wb"); if (!in || !out) { std::perror("open"); return 1; }
    fr2::Limiter e; e.prepare(std::atof(argv[3])); e.inputGainDb[0] = (float) std::atof(argv[4]); e.inputGainDb[1] = (float) std::atof(argv[5]);
    e.limiterOn = argc > 6 ? std::atoi(argv[6]) != 0 : true; e.highPass[0] = argc > 7 && std::atoi(argv[7]); e.highPass[1] = argc > 8 && std::atoi(argv[8]); e.converterClip = argc > 9 ? std::atoi(argv[9]) != 0 : true;
    e.cornerRound = argc > 10 ? (float) std::atof(argv[10]) : -1.0f;
    e.starve = argc > 11 ? (float) std::atof(argv[11]) : 0.0f;
    if (argc > 12) e.clipLean = (float) std::atof(argv[12]);
    if (argc > 13) e.inputCouplingHz[0] = e.inputCouplingHz[1] = (float) std::atof(argv[13]);
    if (argc > 14) e.inputCouplingHz[1] = (float) std::atof(argv[14]);
    if (argc > 15) e.releaseScale = (float) std::atof(argv[15]);
    if (argc > 16) e.outputPoles = std::atoi(argv[16]);
    if (argc > 17) e.inputCouplingOrder = std::atoi(argv[17]);
    if (argc > 18) { e.outputHz = (float) std::atof(argv[18]); e.prepare(std::atof(argv[3])); }
    if (const char* dv = std::getenv("FR2_DETDECAY")) e.detDecayMs = (float) std::atof(dv);
    if (const char* hv = std::getenv("FR2_RELHOLD")) e.relHoldMs = (float) std::atof(hv);
    if (const char* kv = std::getenv("FR2_RELKNEE")) e.releaseKnee = (float) std::atof(kv);
    if (const char* dv = std::getenv("FR2_DETTAP")) { float hz = 0; int n = 2; if (std::sscanf(dv, "%d,%f", &n, &hz) == 2) { e.detectorOrder = n; e.detectorHz = hz; } }   // order,Hz
    if (const char* fv = std::getenv("FR2_FIT")) {   // mode,threshold,slope,max,bend,attack1,attack2,fastShare,release: for the fitting tool
        float v[9]; if (std::sscanf(fv, "%f,%f,%f,%f,%f,%f,%f,%f,%f", v, v+1, v+2, v+3, v+4, v+5, v+6, v+7, v+8) == 9) e.fit = { (int) v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8] };
    }
    const int N = 4096; std::vector<float> buf(2 * N), l(N), r(N), fl(N), fr(N); size_t got; e.clipOut[0] = fl.data(); e.clipOut[1] = fr.data();
    while ((got = std::fread(buf.data(), sizeof(float) * 2, N, in)) > 0) {
        for (size_t i = 0; i < got; ++i) { l[i] = buf[2 * i]; r[i] = buf[2 * i + 1]; }
        e.process(l.data(), r.data(), (int) got);
        for (size_t i = 0; i < got; ++i) { buf[2 * i] = l[i]; buf[2 * i + 1] = r[i]; }
        std::fwrite(buf.data(), sizeof(float) * 2, got, out);
    }
    std::fclose(in); std::fclose(out); std::printf("latency %d\n", fr2::Limiter::latencySamples()); return 0;
}
