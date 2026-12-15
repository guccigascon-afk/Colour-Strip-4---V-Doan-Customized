// strip.h — V-Strip Colour oracle (4a): Palette mkII 3 slot (FA38 -> Toneloc -> Mojo) = chuỗi baseline Engine70 run(), module thay bằng oracle MNA.
// Đường: cin = gin·x; mỗi slot k: y = module_k(clamp(G_k·n, rail)) với tải Zmod_k; nếu eng_k thì n = w_k·y; out = gout·clamp(T·(master ? n : cin), rail).
// Module luôn chạy (như phần cứng); eng chỉ đổi đường. Toneloc ra op-amp (NE5532) -> bỏ qua tải Palette. FA38/Mojo: RL = Zmod_k (công tắc dẫn nạp).
// OS: cả chuỗi trong một vùng OsChain (halfband IIR baseline os2.py) sao cho tốc độ trong >= 352,8 kHz (mốc SPICE/oracle module chạy 384 kHz).
// 4a: cấu hình tĩnh mỗi render; làm mượt núm / ramp mute / RT = 4b.
#pragma once
#include <cmath>
#include <cstddef>
#include "palette.h"
#include "fa38.h"
#include "toneloc.h"
#include "mojo.h"

namespace strip {
// ---- OS halfband IIR đa pha (= baseline rc2 colour_core OsChain; hệ số os2.py, hằng thuật toán, không phải linh kiện)
inline constexpr double kOsC1[8] = {0.037365116712056175, 0.1393618247993496, 0.2813460114038552, 0.4362618268483417,
                                    0.5844611708405284, 0.7170654296993825, 0.8345820435003801, 0.9443040688885815};
inline constexpr double kOsC2[4] = {0.040029398175343824, 0.1627607247269219, 0.3812495627182116, 0.7376963807594893};
inline constexpr double kOsC3[2] = {0.11120975985690686, 0.5384564498142806};
inline constexpr double kInnerMin = 176400.0;   // 4b: OS 4x @44.1/48k (176.4/192 kHz, THD <=0.3 dB, FR <=0.41 dB @20k)
inline constexpr double kFullScaleDbu = 18.0;   // mốc mức strip: 0 dBFS = +18 dBu (coordinator)

template <int N> struct Halfband {
  static constexpr std::size_t NP = (std::size_t)(N + 1) / 2;
  double c0[NP] = {}, c1[NP] = {}; int n0 = 0, n1 = 0;
  double ux0[NP] = {}, uy0[NP] = {}, ux1[NP] = {}, uy1[NP] = {}, dx0[NP] = {}, dy0[NP] = {}, dx1[NP] = {}, dy1[NP] = {}, dprev = 0;
  void set(const double* c, int n) { n0 = n1 = 0; for (int i = 0; i < n; ++i) { if (i % 2 == 0) c0[n0++] = c[i]; else c1[n1++] = c[i]; } reset(); }
  void reset() { for (std::size_t i = 0; i < NP; ++i) ux0[i] = uy0[i] = ux1[i] = uy1[i] = dx0[i] = dy0[i] = dx1[i] = dy1[i] = 0.0; dprev = 0.0; }
  static inline double chain(double x, const double* c, int n, double* xs, double* ys) {
    for (int i = 0; i < n; ++i) { const double y = c[i] * (x - ys[i]) + xs[i]; xs[i] = x; ys[i] = y; x = y; } return x; }
  inline void up(double x, double& e, double& o) { e = chain(x, c0, n0, ux0, uy0); o = chain(x, c1, n1, ux1, uy1); }
  inline double down(double e, double o) { const double ye = chain(e, c0, n0, dx0, dy0), yo = chain(o, c1, n1, dx1, dy1); const double y = 0.5 * (ye + dprev); dprev = yo; return y; }
};
struct OsChain {
  int k = 1; Halfband<8> h1; Halfband<4> h2; Halfband<2> h3;
  void init(int k_) { k = k_; h1.set(kOsC1, 8); h2.set(kOsC2, 4); h3.set(kOsC3, 2); }
  void reset() { h1.reset(); h2.reset(); h3.reset(); }
  template <class Fn> inline double r3(double x, Fn& f) { double e, o; h3.up(x, e, o); const double ye = f(e); const double yo = f(o); return h3.down(ye, yo); }
  template <class Fn> inline double r2(double x, Fn& f) { double e, o; h2.up(x, e, o); double ye, yo; if (k == 4) { ye = f(e); yo = f(o); } else { ye = r3(e, f); yo = r3(o, f); } return h2.down(ye, yo); }
  template <class Fn> inline double run(double x, Fn f) { if (k == 1) return f(x); double e, o; h1.up(x, e, o); double ye, yo; if (k == 2) { ye = f(e); yo = f(o); } else { ye = r2(e, f); yo = r2(o, f); } return h1.down(ye, yo); }
};
static inline int osFor(double fs) { int k = 1; while (k < 8 && fs * k < kInnerMin - 1.0) k *= 2; return k; }

// 4b: tuỳ chọn sản phẩm đã qua null-test (DECISIONS 4b): predictor + tol x100, chia bước khi Newton fail, tụ tiếp giáp BJT/diode tiếp tuyến mẫu trước
inline mna::Opt productOpt() { mna::Opt o; o.pred = true; o.tol = 500.0; o.sub = true; o.lagC = 7; return o; }

struct Cfg {
  pal::Cfg pal;
  bool tlSlo = false;      // Toneloc SLO (release chậm)
  bool tlFit = true;       // lớp target-fit 2N5458 (UNVERIFIED); false = card typ
  bool mojoSym = false;    // Mojo SYM/ASYM
  bool mojoMojo = false;   // Mojo GLUE/MOJO
  mna::Opt opt;            // 4b: tuỳ chọn rút gọn mạch
  int osForce = 0;
  bool skipIdle = true;    // 4b: không chạy module ngoài đường ra
};

class Strip {   // một kênh
 public:
  void prepare(double fs, const Cfg& c) {
    cfg = c; s = pal::solve(c.pal); os = c.osForce > 0 ? c.osForce : osFor(fs); const double fi = fs * os;
    smA_ = 1.0 - std::exp(-1.0 / (0.005 * fi));
    fa.opt = c.opt; tl.opt = c.opt; mj.opt = c.opt; fa.build(fi, s.Zmod[0]); tl.build(fi, c.tlFit, true); mj.build(fi, s.Zmod[2]);
    tl.setSlo(c.tlSlo); mj.setMode(c.mojoSym, c.mojoMojo);
    osx.init(os); skipIdle_ = c.skipIdle; reset();
  }
  bool ok() const { return fa.dcOk && tl.dcOk && mj.dcOk; }
  void reset() {
    fa.reset(); tl.reset(); mj.reset(); osx.reset();
    for (int k = 0; k < 3; ++k) { gS_[k] = s.G[k]; wS_[k] = s.w[k]; enS_[k] = cfg.pal.eng[k] ? 1.0 : 0.0; }
    tS_ = s.T; mS_ = cfg.pal.master ? 1.0 : 0.0; settled_ = true;
  }
  // 4b: đổi núm/công tắc lúc chạy (RT, không cấp phát) có làm mượt 5 ms chống zipper/click.
  void setConfig(const Cfg& c) {
    const bool idleBefore[3] = {skipIdle_ && (mS_ <= 1e-6 || enS_[0] <= 1e-6),
                                skipIdle_ && (mS_ <= 1e-6 || enS_[1] <= 1e-6),
                                skipIdle_ && (mS_ <= 1e-6 || enS_[2] <= 1e-6)};
    cfg.pal = c.pal; cfg.tlSlo = c.tlSlo; cfg.tlFit = c.tlFit; cfg.mojoSym = c.mojoSym; cfg.mojoMojo = c.mojoMojo;
    s = pal::solve(c.pal);
    fa.setLoad(s.Zmod[0]); mj.setLoad(s.Zmod[2]);
    tl.setSlo(c.tlSlo); tl.setFit(c.tlFit); mj.setMode(c.mojoSym, c.mojoMojo);
    if (idleBefore[0] && c.pal.master && c.pal.eng[0]) fa.reset();
    if (idleBefore[1] && c.pal.master && c.pal.eng[1]) tl.reset();
    if (idleBefore[2] && c.pal.master && c.pal.eng[2]) mj.reset();
    settled_ = false;
  }
  bool active(int k) const { return !skipIdle_ || (cfg.pal.master && cfg.pal.eng[k]); }
  inline double run(double x) {   // x: V đỉnh vi sai tại XLR vào -> V tại XLR ra
    if (!std::isfinite(x)) x = 0.0;
    return osx.run(x, [this](double v) { return inner(v); });
  }
  int oversample() const { return os; }
  const pal::Sol& sol() const { return s; }
  double gainIn() const { return pal::kGin; }
  static double vfs() { return 1.4142135623730951 * 0.7746 * std::pow(10.0, kFullScaleDbu / 20.0); }
  long fails() { return fa.c.failCount() + tl.c.failCount() + mj.c.failCount(); }
  double itersPerInner(long n) { return (double)(fa.c.iters() + tl.c.iters() + mj.c.iters()) / (double)(n * os) / 3.0; }
  long fallbacks() { return fa.c.fallbacks() + tl.c.fallbacks() + mj.c.fallbacks(); }
  const fa38::Fa38& mFa() const { return fa; } const toneloc::Toneloc& mTl() const { return tl; } const mojo::Mojo& mMj() const { return mj; }

 private:
  static inline double cl(double x) { return x > pal::kRail ? pal::kRail : (x < -pal::kRail ? -pal::kRail : x); }
  inline void stepSmooth() {
    double md = 0.0;
    auto upd = [this, &md](double& v, double tgt) {
      const double d = tgt - v; v += smA_ * d; const double ad = std::fabs(tgt - v); if (ad > md) md = ad;
    };
    for (int k = 0; k < 3; ++k) { upd(gS_[k], s.G[k]); upd(wS_[k], s.w[k]); upd(enS_[k], cfg.pal.eng[k] ? 1.0 : 0.0); }
    upd(tS_, s.T); upd(mS_, cfg.pal.master ? 1.0 : 0.0);
    if (md < 1e-6) {
      for (int k = 0; k < 3; ++k) { gS_[k] = s.G[k]; wS_[k] = s.w[k]; enS_[k] = cfg.pal.eng[k] ? 1.0 : 0.0; }
      tS_ = s.T; mS_ = cfg.pal.master ? 1.0 : 0.0; settled_ = true;
    }
  }
  inline double inner(double x) {
    if (!settled_) stepSmooth();
    const double cin = pal::kGin * x; double n = cin;
    if (skipIdle_) {   // 4b: module ngoài đường ra (sau khi ramp tắt xong) thì bỏ qua
      if (mS_ <= 1e-6) return pal::kGout * cl(tS_ * cin);
      if (enS_[0] > 1e-6) { const double y = wS_[0] * fa.proc(cl(gS_[0] * n)); n = enS_[0] >= 1.0 - 1e-6 ? y : n + enS_[0] * (y - n); }
      if (enS_[1] > 1e-6) { const double y = wS_[1] * tl.proc(cl(gS_[1] * n)); n = enS_[1] >= 1.0 - 1e-6 ? y : n + enS_[1] * (y - n); }
      if (enS_[2] > 1e-6) { const double y = wS_[2] * mj.proc(cl(gS_[2] * n)); n = enS_[2] >= 1.0 - 1e-6 ? y : n + enS_[2] * (y - n); }
      const double out = mS_ >= 1.0 - 1e-6 ? n : cin + mS_ * (n - cin);
      return pal::kGout * cl(tS_ * out);
    }
    const double y1 = wS_[0] * fa.proc(cl(gS_[0] * n)); if (enS_[0] > 1e-6) n = enS_[0] >= 1.0 - 1e-6 ? y1 : n + enS_[0] * (y1 - n);
    const double y2 = wS_[1] * tl.proc(cl(gS_[1] * n)); if (enS_[1] > 1e-6) n = enS_[1] >= 1.0 - 1e-6 ? y2 : n + enS_[1] * (y2 - n);
    const double y3 = wS_[2] * mj.proc(cl(gS_[2] * n)); if (enS_[2] > 1e-6) n = enS_[2] >= 1.0 - 1e-6 ? y3 : n + enS_[2] * (y3 - n);
    const double out = mS_ >= 1.0 - 1e-6 ? n : (mS_ <= 1e-6 ? cin : cin + mS_ * (n - cin));
    return pal::kGout * cl(tS_ * out);
  }
  Cfg cfg; pal::Sol s{}; int os = 1; OsChain osx; bool skipIdle_ = true;
  double smA_ = 1.0, gS_[3] = {1, 1, 1}, wS_[3] = {1, 1, 1}, enS_[3] = {1, 1, 1}, tS_ = 1.0, mS_ = 1.0; bool settled_ = true;
  fa38::Fa38 fa; toneloc::Toneloc tl; mojo::Mojo mj;
};
}  // namespace strip
