// strip4b_cli.cpp (4b product, p4b/) — render oracle V-Strip Colour (strip.h) trên float64 thô chuẩn hoá dBFS (0 dBFS = +18 dBu), mono.
// usage: strip_cli <fs> <in.f64> <out.f64> [--knob a,b,c] [--eng 111] [--master 0|1] [--trim d] [--slo] [--nofit] [--sym] [--mojo]
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "../p4b/strip.h"

static bool has(int argc, char** argv, const char* k) { for (int i = 0; i < argc; ++i) if (!std::strcmp(argv[i], k)) return true; return false; }
static const char* opt(int argc, char** argv, const char* k) { for (int i = 0; i + 1 < argc; ++i) if (!std::strcmp(argv[i], k)) return argv[i + 1]; return nullptr; }

int main(int argc, char** argv) {
  if (argc < 4) { std::fprintf(stderr, "usage: see source\n"); return 1; }
  const double fs = std::atof(argv[1]);
  std::vector<double> in; { FILE* f = std::fopen(argv[2], "rb"); if (!f) { std::perror(argv[2]); return 1; } double b[4096]; size_t n; while ((n = std::fread(b, 8, 4096, f)) > 0) in.insert(in.end(), b, b + n); std::fclose(f); }
  strip::Cfg c;
  if (const char* s = opt(argc, argv, "--knob")) std::sscanf(s, "%d,%d,%d", &c.pal.knob[0], &c.pal.knob[1], &c.pal.knob[2]);
  if (const char* s = opt(argc, argv, "--eng")) for (int k = 0; k < 3 && s[k]; ++k) c.pal.eng[k] = s[k] == '1';
  if (const char* s = opt(argc, argv, "--master")) c.pal.master = std::atoi(s) != 0;
  if (const char* s = opt(argc, argv, "--trim")) c.pal.trim = std::atoi(s);
  c.tlSlo = has(argc, argv, "--slo"); c.tlFit = !has(argc, argv, "--nofit"); c.mojoSym = has(argc, argv, "--sym"); c.mojoMojo = has(argc, argv, "--mojo");
  if (const char* s = opt(argc, argv, "--os")) c.osForce = std::atoi(s);
  if (const char* s = opt(argc, argv, "--linj")) c.opt.linJ = std::atoi(s);
  c.opt.pred = has(argc, argv, "--pred"); c.opt.sub = has(argc, argv, "--sub"); if (const char* s = opt(argc, argv, "--lagc")) c.opt.lagC = std::atoi(s); if (const char* s = opt(argc, argv, "--tol")) c.opt.tol = std::atof(s);
  if (has(argc, argv, "--product")) { const int os = c.osForce; c.opt = strip::productOpt(); c.osForce = os; }
  strip::Strip st; st.prepare(fs, c);
  const double v = strip::Strip::vfs(); std::vector<double> out(in.size());
  auto t0 = std::chrono::steady_clock::now();
  for (size_t i = 0; i < in.size(); ++i) out[i] = st.run(in[i] * v) / v;
  const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
  FILE* f = std::fopen(argv[3], "wb"); std::fwrite(out.data(), 8, out.size(), f); std::fclose(f);
  const auto& s = st.sol();
  std::fprintf(stderr, "os %dx | G %.4f %.4f %.4f | w %.4f %.4f %.4f | Zmod %.0f %.0f %.0f | T %.4f | %.1f us/sample host | fails %ld | fallback %ld | LU flops fa %ld tl %ld mj %ld | weak %d %d %d | Newton %.2f it/module/inner | fails fa %ld tl %ld mj %ld | substeps %ld\n", st.oversample(),
               s.G[0], s.G[1], s.G[2], s.w[0], s.w[1], s.w[2], s.Zmod[0], s.Zmod[1], s.Zmod[2], s.T, 1e6 * sec / (double)in.size(), st.fails(), st.fallbacks(), st.mFa().c.luFlops(), st.mTl().c.luFlops(), st.mMj().c.luFlops(), st.mFa().c.weakPivots(), st.mTl().c.weakPivots(), st.mMj().c.weakPivots(), st.itersPerInner((long)in.size()), st.mFa().c.failCount(), st.mTl().c.failCount(), st.mMj().c.failCount(), st.mFa().c.subSteps() + st.mTl().c.subSteps() + st.mMj().c.subSteps());
#ifdef MNA_PROF
  { double tot = 0; for (auto v : mna::gProf) tot += (double)v; const char* nm[5] = {"stamp", "solve", "conv", "-", "accept"};
    for (int i = 0; i < 5; ++i) std::fprintf(stderr, "%s %.1f%% ", nm[i], 100.0 * mna::gProf[i] / tot); std::fprintf(stderr, "\n"); }
#endif
  return 0;
}
