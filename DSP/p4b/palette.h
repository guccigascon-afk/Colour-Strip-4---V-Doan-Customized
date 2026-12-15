// palette.h — Colour Palette mkII (3 slot), dạng đóng = baseline colourstrip3 Engine70.h solve() (rc2 colour_core solvePalette, kiểm MNA ở baseline).
// Trị số linh kiện: net:: = gen/pal_net.h (PALETTE/netlist/colour70s_G0.net b14ea21c, chép nguyên từ baseline). Không gõ tay.
// Hằng ngoài netlist (proxy baseline, UNVERIFIED trừ chỗ ghi): kTaperMid, kDetents, kGin, kGout, kRail — khai PALETTE/sync_map.tsv.
// Gán slot của strip này: slot 1 = FA38, slot 2 = Toneloc, slot 3 = Mojo.
#pragma once
#include <cmath>
#include "../gen/pal_net.h"

namespace pal {
namespace net = palnet;
inline constexpr double kTaperMid = 0.5;   // pal_proxy[0] baseline: taper 20kA mô hình tuyến tính (mid 0,5)
inline constexpr int kDetents = 21;        // pal_proxy[1] baseline: núm 21 nấc
inline constexpr double kGin = 0.5;        // pal_proxy[2] baseline: XLR vi sai -> đơn cực (bộ nhận vào)
inline constexpr double kGout = 2.0;       // pal_proxy[3] baseline: đơn cực -> XLR vi sai (bộ đẩy ra)
inline constexpr double kRail = 13.5;      // pal_proxy[4] baseline: rail op-amp Palette (kẹp cứng ở oracle)
inline constexpr int kTrimUnity = 10;      // pal_trim_unity_detent baseline
constexpr int NS = 3;

// bảng slot/trim dựng từ net:: (thứ tự = baseline b70::pal_slot/pal_trim)
inline constexpr double kSlot[NS][5] = {{net::VR1A, net::R7, net::VR1B, net::R6, net::R1},
                                        {net::VR2A, net::R9, net::VR2B, net::R8, net::R2},
                                        {net::VR3A, net::R11, net::VR3B, net::R10, net::R3}};
inline constexpr double kTrim[7] = {net::VR4A, net::VR4B, net::R12, net::R13, net::R14, net::R4, net::R5};

struct Cfg { int knob[NS] = {0, 0, 0}; bool eng[NS] = {true, true, true}; bool master = true; int trim = kTrimUnity; };
struct Sol { double G[NS], w[NS], Zmod[NS], T; };

static inline double taperFrac(double th) {
  if (std::fabs(kTaperMid - 0.5) < 1e-9) return th;
  const double b = ((1.0 - kTaperMid) / kTaperMid) * ((1.0 - kTaperMid) / kTaperMid);
  return (std::pow(b, th) - 1.0) / (b - 1.0);
}
static inline double par2(double a, double b) {
  if (a <= 0.0 || b <= 0.0) return 0.0;
  if (!std::isfinite(a)) return b;
  if (!std::isfinite(b)) return a;
  return 1.0 / (1.0 / a + 1.0 / b);
}
static inline double detentTheta(int d) { return (double)d / (double)(kDetents - 1); }

static inline Sol solve(const Cfg& c) {   // = Engine70.h b70e::solve
  Sol r; double Vth[NS], Rth[NS], Rlow[NS], Rup[NS]; const double inf = HUGE_VAL;
  for (int k = 0; k < NS; ++k) {
    const double* s = kSlot[k]; const double t = taperFrac(detentTheta(c.knob[k]));
    r.G[k] = 1.0 + s[0] * t / (s[0] * (1.0 - t) + s[1]);
    Rup[k] = s[2] * t; Rlow[k] = s[2] * (1.0 - t) + s[3];
    Vth[k] = Rlow[k] / (Rup[k] + Rlow[k]); Rth[k] = par2(Rup[k], Rlow[k]);
  }
  const double tt = taperFrac(detentTheta(c.trim));
  const double Rupt = par2(kTrim[0] * (1.0 - tt), kTrim[1] * (1.0 - tt)), Rdnt = par2(kTrim[0] * tt, kTrim[1] * tt);
  const double Zlow = par2(Rdnt + kTrim[4], kTrim[3]), ZA = Rupt + Zlow, Zt = kTrim[2] + ZA;
  r.T = ZA / (kTrim[2] + ZA) * Zlow / (Rupt + Zlow) * (1.0 + kTrim[5] / kTrim[6]);
  for (int k = 0; k < NS; ++k) {
    double Zl = inf;
    if (c.eng[k]) {
      bool stop = false;
      for (int j = k + 1; j < NS && !stop; ++j) { Zl = par2(Zl, kSlot[j][4]); if (c.eng[j]) stop = true; }
      if (!stop && c.master) Zl = par2(Zl, Zt);
      r.w[k] = Vth[k] * (std::isfinite(Zl) ? Zl / (Rth[k] + Zl) : 1.0);
    } else r.w[k] = 0.0;
    r.Zmod[k] = Rup[k] + par2(Rlow[k], Zl);
  }
  return r;
}
}  // namespace pal
