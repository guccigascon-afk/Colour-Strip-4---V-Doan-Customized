// module_cli.cpp — chạy từng module oracle với fixture SPICE (nguồn + Rsrc, RL) trên dạng sóng thô, để so mốc SPICE.
// usage: module_cli op <fa38|tl|mojo>
//        module_cli run <fa38|tl|mojo> <fs> <in.f64> <out.f64> [--load R] [--asym] [--mojo] [--slo] [--nofit] [--noio] [--probe]
//   in/out: float64 thô (V tại cổng IN của module / V tại OUT; tl: OUT = OUT_E sau TL_IO_GAIN, --probe thêm cột DS (V) và CTL (V)).
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <chrono>
#include "../src/fa38.h"
#include "../src/toneloc.h"
#include "../src/mojo.h"

static std::vector<double> readf(const char* p) {
  std::vector<double> v; FILE* f = std::fopen(p, "rb"); if (!f) { std::perror(p); std::exit(1); }
  double b[4096]; size_t n; while ((n = std::fread(b, sizeof(double), 4096, f)) > 0) v.insert(v.end(), b, b + n); std::fclose(f); return v;
}
static bool has(int argc, char** argv, const char* k) { for (int i = 0; i < argc; ++i) if (!std::strcmp(argv[i], k)) return true; return false; }
static double optd(int argc, char** argv, const char* k, double d) { for (int i = 0; i + 1 < argc; ++i) if (!std::strcmp(argv[i], k)) return std::atof(argv[i + 1]); return d; }

int main(int argc, char** argv) {
  if (argc < 3) { std::fprintf(stderr, "usage: see source\n"); return 1; }
  const std::string cmd = argv[1], mod = argv[2];
  if (cmd == "op") {
    const double fs = 384000;
    if (mod == "fa38") {
      fa38::Fa38 m; m.build(fs);
      std::printf("dcop %s  N=%d\n", m.dcOk ? "OK" : "FAIL", m.c.size());
      for (int i = 0; i < m.c.size(); ++i) std::printf("x[%d] = %.5f\n", i, m.c.v(i));
    } else if (mod == "tl") {
      toneloc::Toneloc m; m.build(fs);
      std::printf("dcop %s  N=%d  CTL %.5f DS %.5f\n", m.dcOk ? "OK" : "FAIL", m.c.size(), m.c.v(m.CTL), m.c.v(m.DS));
      for (int i = 0; i < m.c.size(); ++i) std::printf("x[%d] = %.5f\n", i, m.c.v(i));
    } else {
      mojo::Mojo m; m.build(fs);
      std::printf("dcop %s  N=%d\n", m.dcOk ? "OK" : "FAIL", m.c.size());
      for (int i = 0; i < m.c.size(); ++i) std::printf("x[%d] = %.6f\n", i, m.c.v(i));
    }
    return 0;
  }
  if (cmd == "run" && argc >= 6) {
    const double fs = std::atof(argv[3]); auto in = readf(argv[4]);
    const double load = optd(argc, argv, "--load", 23e3); const bool probe = has(argc, argv, "--probe");
    std::vector<double> out; out.reserve(in.size() * (probe ? 3 : 1));
    auto t0 = std::chrono::steady_clock::now(); long fails = 0, iters = 0;
    if (mod == "fa38") {
      fa38::Fa38 m; m.build(fs, load); if (!m.dcOk) std::fprintf(stderr, "dcop FAIL\n");
      for (double x : in) { out.push_back(m.proc(x)); iters += m.c.lastIters(); if (probe) { out.push_back(m.c.v(m.AMP)); out.push_back(m.c.v(m.FBC)); } }
      fails = m.c.failCount();
    } else if (mod == "tl") {
      toneloc::Toneloc m; m.build(fs, !has(argc, argv, "--nofit"), !has(argc, argv, "--noio")); if (!m.dcOk) std::fprintf(stderr, "dcop FAIL\n");
      m.setSlo(has(argc, argv, "--slo")); m.reset();
      for (double x : in) { out.push_back(m.proc(x)); iters += m.c.lastIters(); if (probe) { out.push_back(m.c.v(m.DS)); out.push_back(m.c.v(m.CTL)); } }
      fails = m.c.failCount();
    } else {
      mojo::Mojo m; m.build(fs, load); if (!m.dcOk) std::fprintf(stderr, "dcop FAIL\n");
      m.setMode(!has(argc, argv, "--asym"), has(argc, argv, "--mojo")); m.reset();
      for (double x : in) { out.push_back(m.proc(x)); iters += m.c.lastIters(); if (probe) { out.push_back(m.c.v(m.AMP)); out.push_back(m.c.v(m.CLIP)); } }
      fails = m.c.failCount();
    }
    const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    FILE* f = std::fopen(argv[5], "wb"); std::fwrite(out.data(), sizeof(double), out.size(), f); std::fclose(f);
    std::fprintf(stderr, "%s: %zu samples, %.2f s wall (%.1f us/sample), newton avg %.2f it, fails %ld\n", mod.c_str(), in.size(), sec,
                 1e6 * sec / (double)in.size(), (double)iters / (double)in.size(), fails);
    return 0;
  }
  std::fprintf(stderr, "bad command\n"); return 1;
}
