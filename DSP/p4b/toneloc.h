// netlist TL_R4.net TL_R4 sha256 1892b2b6 | DSP 4b Toneloc Colour: DK rút gọn cổng phi tuyến (dkr.h) từ chính phần tử netlist: tầng audio (JFET Q9 + Q1/Q2 tuyến tính hoá) -> sidechain (IC1.A bilinear -> Q4/Q5/Q6/Q7 Newton) -> CTL.
#pragma once
#include <cmath>
#include "dkr.h"
#include "mna.h"
#include "../gen/tl_net.h"

namespace toneloc {
namespace net = tlnet;

// ---- fixture (TONELOC/sync_map.tsv)
inline constexpr double kRsrc = 0.1;
inline constexpr double kVa = 16.0;
inline constexpr double kVee = 16.0;
inline constexpr double kRshunt = 1e12;
inline constexpr double kLearnAmp = 14.0, kLearnSec = 0.01;
inline constexpr double kRswOn = 1e-3;
inline constexpr double kAol = 1e5;
inline constexpr double kVsat = 14.0;
inline constexpr double kTlIoGainDb = 15.2;
// ---- card 2N5088 (Central rev A) — Q1 Q2 Q4 Q5
inline constexpr double kQ5088_IS = 38.116e-15, kQ5088_BF = 599.06, kQ5088_NF = 1, kQ5088_VAF = 100, kQ5088_IKF = 0.76234, kQ5088_ISE = 38.128e-15,
    kQ5088_NE = 1.9979, kQ5088_BR = 10.364, kQ5088_NR = 1, kQ5088_VAR = 100, kQ5088_IKR = 1.581, kQ5088_ISC = 803.76e-15, kQ5088_NC = 1.5928,
    kQ5088_NK = 1.2265, kQ5088_CJE = 11.658e-12, kQ5088_VJE = 1.2545, kQ5088_MJE = 0.46406, kQ5088_CJC = 5.3208e-12, kQ5088_VJC = 0.42236,
    kQ5088_MJC = 0.29245;
// ---- card TIS93 -> PN2907A (Central rev A; Toneloc BOM dùng PN2907A) — Q6 Q7
inline constexpr double kQ2907_IS = 15.294e-15, kQ2907_BF = 297.85, kQ2907_NF = 1, kQ2907_VAF = 100, kQ2907_IKF = 1.6607, kQ2907_ISE = 29.577e-15,
    kQ2907_NE = 1.5507, kQ2907_BR = 476, kQ2907_NR = 1, kQ2907_VAR = 100, kQ2907_IKR = 2.227, kQ2907_ISC = 7.6418e-9, kQ2907_NC = 2.1591,
    kQ2907_NK = 0.97918, kQ2907_CJE = 33.186e-12, kQ2907_VJE = 0.8716, kQ2907_MJE = 0.40799, kQ2907_CJC = 15.649e-12, kQ2907_VJC = 0.56868,
    kQ2907_MJC = 0.3619;
// ---- 2N5458 PROXY + FIT Block 1 (spice/models_m62v_fit.lib): G1 UNVERIFIED
inline constexpr double kJ5458_VTO = -4.1, kJ5458_BETA = 3.569e-4, kJ5458_LAMBDA = 883.30e-6, kJ5458_IS = 783.14e-18, kJ5458_RD = 1.0,
    kJ5458_RS = 1.0, kJ5458_CGS = 4.5e-12, kJ5458_CGD = 3.0e-12, kJ5458_PB = 0.5;
inline constexpr double kJ5458typ_VTO = -4.282, kJ5458typ_BETA = 3.272e-4;

inline mna::BjtCard card2N5088() { return {kQ5088_IS, kQ5088_BF, kQ5088_NF, kQ5088_VAF, kQ5088_IKF, kQ5088_ISE, kQ5088_NE, kQ5088_BR, kQ5088_NR, kQ5088_VAR, kQ5088_IKR, kQ5088_ISC, kQ5088_NC, kQ5088_NK, kQ5088_CJE, kQ5088_VJE, kQ5088_MJE, kQ5088_CJC, kQ5088_VJC, kQ5088_MJC}; }
inline mna::BjtCard cardTIS93() { return {kQ2907_IS, kQ2907_BF, kQ2907_NF, kQ2907_VAF, kQ2907_IKF, kQ2907_ISE, kQ2907_NE, kQ2907_BR, kQ2907_NR, kQ2907_VAR, kQ2907_IKR, kQ2907_ISC, kQ2907_NC, kQ2907_NK, kQ2907_CJE, kQ2907_VJE, kQ2907_MJE, kQ2907_CJC, kQ2907_VJC, kQ2907_MJC}; }
inline mna::JfetCard card2N5458(bool fit) {
  return {fit ? kJ5458_VTO : kJ5458typ_VTO, fit ? kJ5458_BETA : kJ5458typ_BETA, kJ5458_LAMBDA, kJ5458_IS, kJ5458_RD, kJ5458_RS, kJ5458_CGS, kJ5458_CGD, kJ5458_PB};
}


struct Toneloc {
  struct Stats {
    long iters_ = 0, fails_ = 0;
    int failCount() const { return (int)fails_; }
    long iters() const { return iters_; }
    long fallbacks() const { return 0; }
    long luFlops() const { return 0; }
    int weakPivots() const { return 0; }
    long subSteps() const { return 0; }
    void clearCounters() { iters_ = 0; fails_ = 0; }
  };
  Stats c; mna::Opt opt;
  bool dcOk = false, sloOn = false, fit = true;
  double gio = 1.0, padScale = 1.0;

  // tầng audio: Norton vào tại NA (u0 = vin·padScale), CTL tại G9 qua R_G (u1); ra DS
  using RedA = dkr::RedT<12, 2, 1, 2, 1, 1>;
  // sidechain: tụ tiếp giáp pF của Q4..Q7 bỏ (cực điểm > 2 MHz ≫ 96 kHz; null vs Oracle không đổi: −45,6 vs −44,6 dB); giữ C_D, C_45, C_56, C_57, C_REL, C_SLO
  static constexpr bool dropJB = true; using RedB = dkr::RedT<6, 8, 8, 1, 1, 4, 8>; using RedB4 = dkr::RedT<6, 8, 8, 1, 1, 4, 4>;   // B8: Newton đủ 8 cổng (an toàn); B4: BC trễ 1 mẫu (nhanh, chỉ đúng khi BC phân cực ngược)
  static bool buildA(RedA& r, double h, bool fitOn, double ctlDc, double rThIn, double* dsDc) {
    using namespace dkr;
    Net n; const int AP = n.fixedNode(kVa), G0 = GND;
    const int BP = n.node(), NA = n.node(), IN2 = n.node(), G9 = n.node(), S = n.node(), NC1 = n.node(), B1 = n.node(), B2 = n.node(), OUT1 = n.node(), DS = n.node();
    n.R(AP, BP, net::R_AB); n.C(BP, G0, net::C_B);
    n.C(NA, IN2, net::C_IN);
    n.J(IN2, G9, S, card2N5458(fitOn));
    n.R(IN2, S, net::R_DS);
    n.R(BP, S, net::R_SB); n.R(S, G0, net::R_SG); n.C(S, G0, net::C_S);
    n.C(IN2, B1, net::C_C1); n.R(BP, NC1, net::R_CC); n.R(NC1, B1, net::R_B1);
    n.Q(NC1, B1, B2, card2N5088(), +1, true); n.Q(NC1, B2, OUT1, card2N5088(), +1, true);
    n.R(B2, OUT1, net::R_BE2); n.R(OUT1, B1, net::R_FB); n.C(OUT1, B1, net::C_FB); n.R(OUT1, G0, net::R_E2); n.C(OUT1, DS, net::C_O);
    n.R(DS, G0, net::R_SCS + net::R_SCG);
    n.input(NA, rThIn); n.input(G9, net::R_G);
    std::vector<double> vd; if (!n.dc(vd, {0.0, ctlDc})) return false;
    if (dsDc) *dsDc = vd[(size_t)DS];
    return r.build(n, h, vd, {DS});
  }
  // sidechain: Norton tại N3 qua R_D (u0 = ra IC1.A); ra CTL; slo = C_SLO nối đất
  template <class R> static bool buildB(R& r, double h, bool slo, double* ctlDc, int* sloIdx) {
    using namespace dkr;
    Net n; n.dropJcaps = dropJB; const int AP = n.fixedNode(kVa), G0 = GND;
    const int N3 = n.node(), B4 = n.node(), C4 = n.node(), E4 = n.node(), B5 = n.node(), C5 = n.node(), E5 = n.node(), B6 = n.node(), E6 = n.node(), B7 = n.node(), E7 = n.node(), CTL = n.node();
    n.C(B4, N3, net::C_D); n.R(AP, C4, net::R_C4); n.R(C4, B4, net::R_CB4); n.R(B4, E4, net::R_BE4); n.R(E4, G0, net::R_E4); n.Q(C4, B4, E4, card2N5088(), +1);
    n.C(C4, B5, net::C_45); n.R(AP, B5, net::R_B5A); n.R(B5, G0, net::R_B5B); n.R(AP, C5, net::R_C5); n.R(E5, G0, net::R_E5); n.Q(C5, B5, E5, card2N5088(), +1);
    n.C(B6, C5, net::C_56); n.R(AP, B6, net::R_B6); n.R(AP, E6, net::R_E6); n.Q(CTL, B6, E6, cardTIS93(), -1);
    n.C(B7, E5, net::C_57); n.R(AP, B7, net::R_B7); n.R(AP, E7, net::R_E7); n.Q(CTL, B7, E7, cardTIS93(), -1);
    n.R(CTL, G0, net::R_REL); n.C(CTL, G0, net::C_REL);
    n.C(CTL, G0, slo ? net::C_SLO : 1e-18); if (sloIdx) *sloIdx = (int)n.C_.size() - 1;
    n.input(N3, net::R_D);
    std::vector<double> vd; if (!n.dc(vd, {0.0})) return false;
    if (ctlDc) *ctlDc = vd[(size_t)CTL];
    return r.build(n, h, vd, {CTL});
  }

  static bool buildBf(RedB4& r, double h, bool slo) { return buildB(r, h, slo, nullptr, nullptr); }
  void build(double fs, bool fitOn = true, bool ioGain = true) {
    gio = ioGain ? std::pow(10.0, kTlIoGainDb / 20.0) : 1.0; fit = fitOn;
    const double h = 1.0 / fs; hStep_ = h; const double hB = h * kB;
    scPad_ = net::R_SCG / (net::R_SCS + net::R_SCG); scG_ = net::R_NF / net::R_NG;
    const double a = 2.0 * net::R_NF * net::C_NF * fs; scA0_ = 1.0 / (a + 1.0); scB1_ = (a - 1.0) / (a + 1.0);
    const double rSrcPad = kRsrc + net::R_PADS;
    padScale = net::R_PADG / (rSrcPad + net::R_PADG);
    const double rThIn = net::R_IN + (rSrcPad * net::R_PADG) / (rSrcPad + net::R_PADG);
    double ctlDc = 0, dsDc = 0; bool ok = buildB(B_[0], hB, false, &ctlDc, &sloIdx_);
    ok = ok && buildB(B_[1], hB, true, nullptr, nullptr);
    ok = ok && buildBf(Bf_[0], hB, false) && buildBf(Bf_[1], hB, true);
    ok = ok && buildA(A_[1], h, true, ctlDc, rThIn, &dsDc) && buildA(A_[0], h, false, ctlDc, rThIn, nullptr);
    for (auto& r : A_) r.tol = 1e-6; for (auto& r : B_) r.tol = 1e-4; for (auto& r : Bf_) r.tol = 1e-4;
    dcOk = ok; sloOn = false; ctlDc_ = ctlDc; reset();
    if (!ok) return;
  }
  void setSlo(bool on) {
    if (on == sloOn) return; sloOn = on;
    RedB& o = B_[on ? 0 : 1]; RedB& n = B_[on ? 1 : 0];
    n.copyStateFrom(o);
    if (sloIdx_ >= 0) { const double g = 2.0 * net::C_SLO * fsInv_inv() / kB; n.z[sloIdx_] = on ? g * ctl_ : 0.0; }
    Bf_[on ? 1 : 0].copyStateFrom(n);
  }
  void setFit(bool f) { if (f == fit) return; RedA& o = A_[fit ? 1 : 0]; RedA& n = A_[f ? 1 : 0]; std::memcpy(n.z, o.z, sizeof(n.z)); fit = f; }
  void reset() { A_[0].reset(); A_[1].reset(); B_[0].reset(); B_[1].reset(); Bf_[0].reset(); Bf_[1].reset(); scX1_ = scY1_ = 0.0; ctl_ = ctlDc_; accB_ = 0.0; cntB_ = 0; }

  inline double proc(double vin) {
    RedA& A = A_[fit ? 1 : 0]; RedB& B = B_[sloOn ? 1 : 0]; RedB4& Bq = Bf_[sloOn ? 1 : 0];
    double u[2] = {vin * padScale, ctl_}, ds;
    A.step(u, &ds);
    const double ylp = scA0_ * (ds + scX1_) + scB1_ * scY1_; scX1_ = ds; scY1_ = ylp;
    const double vsc = scPad_ * (ds + scG_ * ylp);
    accB_ += vsc > kVsat ? kVsat : (vsc < -kVsat ? -kVsat : vsc);
    if (++cntB_ >= kB) { double ub = accB_ / kB, ctl; accB_ = 0.0; cntB_ = 0; ++nB_;
      // đường nhanh: BC trễ 1 mẫu; nếu cổng BC tiến gần phân cực thuận thì làm lại mẫu này bằng Newton đủ 8 cổng
      double zs[6], vs[8], vms[8]; std::memcpy(zs, Bq.z, sizeof zs); std::memcpy(vs, Bq.v, sizeof vs); std::memcpy(vms, Bq.vm1, sizeof vms);
      Bq.step(&ub, &ctl);
      bool bad = !Bq.lagOk(vs, kBcLim, kBcD) || !std::isfinite(ctl);
      if (bad) { ++nSlow_; std::memcpy(Bq.z, zs, sizeof zs); std::memcpy(Bq.v, vs, sizeof vs); std::memcpy(Bq.vm1, vms, sizeof vms); B.copyStateFrom(Bq); B.step(&ub, &ctl); Bq.copyStateFrom(B); }
      ctl_ = ctl; }
    c.iters_ = A_[0].iters + A_[1].iters + B_[0].iters + B_[1].iters + Bf_[0].iters + Bf_[1].iters; c.fails_ = A_[0].fails + A_[1].fails + B_[0].fails + B_[1].fails + Bf_[0].fails + Bf_[1].fails;
    const double y = gio * ds;
    return y > kVsat ? kVsat : (y < -kVsat ? -kVsat : y);
  }
  double ctlVoltage() const { return ctl_; }
  double fsInv_inv() const { return 1.0 / hStep_; }
  void setTol(double t) { for (auto& r : A_) r.tol = t; for (auto& r : B_) r.tol = t; }
  RedA A_[2]; RedB B_[2]; RedB4 Bf_[2]; public: static inline double kBcLim = -1.0, kBcD = 1.0; long nSlow_ = 0, nB_ = 0; private:
 private:
 public:
  static inline int kB = 1;
 private:
  double accB_ = 0.0; int cntB_ = 0;
  double scPad_ = 0, scG_ = 0, scA0_ = 0, scB1_ = 0, scX1_ = 0, scY1_ = 0, ctl_ = 0, ctlDc_ = 0, hStep_ = 1.0 / 192000.0; int sloIdx_ = -1;
};
}  // namespace toneloc
