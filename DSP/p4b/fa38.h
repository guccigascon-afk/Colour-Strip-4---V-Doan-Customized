// netlist FA38_R1.net FA38_R1 sha256 5d585125 | DSP 4b FA38 Colour: cùng danh sách phần tử với oracle, rút gọn DK (Schur, dkr.h): chỉ giải Newton trên cổng của 6 BJT + 2 diode. Trị số linh kiện = net:: (gen/fa38_net.h).
// Hằng ngoài netlist (fixture + card model SPICE mốc spice/models_vendor.lib) khai ở đây, mỗi tên có dòng trong FA38/sync_map.tsv (biểu thức "-").
#pragma once
#include <cmath>
#include <cstring>
#include "mna.h"
#include "dkr.h"
#include "../gen/fa38_net.h"

namespace fa38 {
namespace net = fa38net;

// ---- fixture (FA38/sync_map.tsv)
inline constexpr double kRsrc = 0.1;      // trở ra op-amp drive Palette [S] UNVERIFIED
inline constexpr double kRload = 23e3;    // tải SPICE mốc; trong strip thay bằng Zmod của Palette (15,4k..22,8k)
inline constexpr double kVcc = 16.0;      // rail +16 V [hãng]
inline constexpr double kRshunt = 1e12;   // rò mỗi nút (.options rshunt) [S]
// ---- card BC550C (Cordell 04/2011) — T1, T4
inline constexpr double kQ550_IS = 45e-15, kQ550_BF = 689, kQ550_NF = 0.9965, kQ550_VAF = 162, kQ550_IKF = 0.09, kQ550_ISE = 4600e-15, kQ550_NE = 2,
    kQ550_BR = 12.2, kQ550_NR = 1, kQ550_VAR = 120, kQ550_IKR = 0.34, kQ550_ISC = 0, kQ550_NC = 0.996, kQ550_NK = 0.5,
    kQ550_CJE = 18.7e-12, kQ550_VJE = 0.75, kQ550_MJE = 0.35, kQ550_CJC = 6.2e-12, kQ550_VJC = 0.4, kQ550_MJC = 0.25;
// ---- card BC560C (Cordell) dùng cho BC557C — T2, T3 (= SPICE mốc spice/out; card hãng BC857C lệch < 1 dB, DECISIONS)
inline constexpr double kQ560_IS = 60e-15, kQ560_BF = 900, kQ560_NF = 1, kQ560_VAF = 160, kQ560_IKF = 0.10, kQ560_ISE = 70e-15, kQ560_NE = 1.42,
    kQ560_BR = 3, kQ560_NR = 1, kQ560_VAR = 0, kQ560_IKR = 0, kQ560_ISC = 0, kQ560_NC = 2, kQ560_NK = 0.5,
    kQ560_CJE = 19e-12, kQ560_VJE = 0.75, kQ560_MJE = 0.3, kQ560_CJC = 3.9e-12, kQ560_VJC = 0.75, kQ560_MJC = 0.3;
// ---- card 2N3019 (Central rev A) — T5
inline constexpr double kQ3019_IS = 101e-15, kQ3019_BF = 154, kQ3019_NF = 1, kQ3019_VAF = 161, kQ3019_IKF = 0.5, kQ3019_ISE = 117e-12, kQ3019_NE = 2,
    kQ3019_BR = 4, kQ3019_NR = 1, kQ3019_VAR = 28, kQ3019_IKR = 1.27, kQ3019_ISC = 0, kQ3019_NC = 2, kQ3019_NK = 0.5,
    kQ3019_CJE = 62.2e-12, kQ3019_VJE = 1.1, kQ3019_MJE = 0.5, kQ3019_CJC = 26e-12, kQ3019_VJC = 0.3, kQ3019_MJC = 0.3;
// ---- card 2N2905A (Central rev A) — T6
inline constexpr double kQ2905_IS = 15.294e-15, kQ2905_BF = 297.85, kQ2905_NF = 1, kQ2905_VAF = 100, kQ2905_IKF = 1.6607, kQ2905_ISE = 29.577e-15,
    kQ2905_NE = 1.5507, kQ2905_BR = 476, kQ2905_NR = 1, kQ2905_VAR = 100, kQ2905_IKR = 2.227, kQ2905_ISC = 7.6418e-9, kQ2905_NC = 2.1591,
    kQ2905_NK = 0.97918, kQ2905_CJE = 33.186e-12, kQ2905_VJE = 0.8716, kQ2905_MJE = 0.40799, kQ2905_CJC = 15.649e-12, kQ2905_VJC = 0.56868,
    kQ2905_MJC = 0.3619;
// ---- card 1N4148C (Cordell) — D1, D2 (VJ mặc định SPICE 1 V)
inline constexpr double kD4148_IS = 5e-9, kD4148_N = 1.9, kD4148_RS = 1.0, kD4148_CJO = 4e-12, kD4148_M = 0.4, kD4148_VJ = 1.0;

inline mna::BjtCard cardBC550C() { return {kQ550_IS, kQ550_BF, kQ550_NF, kQ550_VAF, kQ550_IKF, kQ550_ISE, kQ550_NE, kQ550_BR, kQ550_NR, kQ550_VAR, kQ550_IKR, kQ550_ISC, kQ550_NC, kQ550_NK, kQ550_CJE, kQ550_VJE, kQ550_MJE, kQ550_CJC, kQ550_VJC, kQ550_MJC}; }
inline mna::BjtCard cardBC557C() { return {kQ560_IS, kQ560_BF, kQ560_NF, kQ560_VAF, kQ560_IKF, kQ560_ISE, kQ560_NE, kQ560_BR, kQ560_NR, kQ560_VAR, kQ560_IKR, kQ560_ISC, kQ560_NC, kQ560_NK, kQ560_CJE, kQ560_VJE, kQ560_MJE, kQ560_CJC, kQ560_VJC, kQ560_MJC}; }
inline mna::BjtCard card2N3019() { return {kQ3019_IS, kQ3019_BF, kQ3019_NF, kQ3019_VAF, kQ3019_IKF, kQ3019_ISE, kQ3019_NE, kQ3019_BR, kQ3019_NR, kQ3019_VAR, kQ3019_IKR, kQ3019_ISC, kQ3019_NC, kQ3019_NK, kQ3019_CJE, kQ3019_VJE, kQ3019_MJE, kQ3019_CJC, kQ3019_VJC, kQ3019_MJC}; }
inline mna::BjtCard card2N2905A() { return {kQ2905_IS, kQ2905_BF, kQ2905_NF, kQ2905_VAF, kQ2905_IKF, kQ2905_ISE, kQ2905_NE, kQ2905_BR, kQ2905_NR, kQ2905_VAR, kQ2905_IKR, kQ2905_ISC, kQ2905_NC, kQ2905_NK, kQ2905_CJE, kQ2905_VJE, kQ2905_MJE, kQ2905_CJC, kQ2905_VJC, kQ2905_MJC}; }
inline mna::DiodeCard card1N4148() { return {kD4148_IS, kD4148_N, kD4148_RS, kD4148_CJO, kD4148_M, kD4148_VJ}; }

struct Fa38 {
  struct Stats {
    long fails_ = 0, iters_ = 0;
    int failCount() const { return (int)fails_; }
    long iters() const { return iters_; }
    long fallbacks() const { return 0; }
    long luFlops() const { return 0; }
    int weakPivots() const { return 0; }
    long subSteps() const { return 0; }
    void clearCounters() { fails_ = 0; iters_ = 0; }
  };
  Stats c; mna::Opt opt; bool dcOk = false;
#ifndef FA_DROPJ
#define FA_DROPJ 1
#endif
#ifndef FA_TOL
#define FA_TOL 1e-5
#endif
#ifndef FA_VTH
#define FA_VTH 2.5
#endif
#ifndef FA_QUIET
#define FA_QUIET 4800
#endif
#ifndef FA_HOLD
#define FA_HOLD 16
#endif
#ifndef FA_MAXIT
#define FA_MAXIT 12
#endif
#ifndef FA_NC
#define FA_NC 9
#endif
  using Red = dkr::RedT<FA_NC, 14, 14, 1, 1, 8, 14>; using RedF = dkr::RedT<FA_NC, 14, 14, 1, 1, 8, 8>;   // Red: Newton đủ 14 cổng (an toàn); RedF: 6 cổng BC của BJT trễ 1 mẫu (nhanh)
  // mô hình tuyến tính hoá quanh điểm DC (chính các ma trận rút gọn, thiết bị thay bằng Jacobian tại DC): không Newton, dùng khi tín hiệu nhỏ
  struct Lin { double Az[FA_NC][FA_NC], Au[FA_NC], a0[FA_NC], Yz[FA_NC], Yu, y0; double Iz[14][FA_NC], Iu[14], I0[14]; bool ok = false; } L_;
  int holdSlow_ = 0; bool linMode = true; double linVth = FA_VTH; int quiet_ = 0; long nLin = 0;
  Red R_; RedF F_; static inline double kBcLim = -0.4, kBcD = 0.3; long nSlow = 0;
  double rl0_ = kRload, corr_ = 1.0;
  // pad ra R13 - C10 - (R14 || RL): RL chỉ đổi hệ số phẳng của pad (R14||RL biến thiên < 1,5 % với RL 15..23 kΩ)
  static double padGain(double rl) { const double z = net::R14 * rl / (net::R14 + rl); return z / (net::R13 + z); }

  template <class RR> bool buildNet(RR& R_, double fs, double rload) {
    using namespace dkr;
    Net n; n.dropJcaps = (FA_DROPJ != 0);
    const int VP = n.fixedNode(kVcc), G0 = GND;
    const int IN = n.node(), B1 = n.node(), N1 = n.node(), E1 = n.node(), C34 = n.node(), B3 = n.node(), N3 = n.node(), FB = n.node();
    const int AMP = n.node(), FBC = n.node(), VAS = n.node(), BS = n.node(), B5 = n.node(), DM = n.node(), D1K = n.node(), E5 = n.node(), E6 = n.node();
    const int C10P = n.node(), OUT = n.node();
    n.C(IN, B1, net::C1); n.R(VP, B1, net::R5); n.R(B1, G0, net::R1);
    n.Q(N1, B1, E1, cardBC550C(), +1);
    n.R(VP, N1, net::R6); n.C(VP, N1, net::C2);
    n.Q(E1, N1, VP, cardBC557C(), -1);
    n.R(E1, G0, net::R2);
    n.C(E1, C34, net::C3); n.C(C34, B3, net::C4);
    n.R(VP, B3, net::R7); n.R(B3, G0, net::R3);
    n.Q(N3, B3, FB, cardBC557C(), -1);
    n.R(N3, G0, net::R4); n.R(FB, AMP, net::R9); n.C(FB, AMP, net::C7); n.R(FB, FBC, net::R8); n.C(FBC, G0, net::C5);
    n.Q(VAS, N3, G0, cardBC550C(), +1);
    n.C(N3, VAS, net::C8);
    n.R(VP, BS, net::R11); n.C(BS, AMP, net::C6); n.R(BS, B5, net::R10);
    n.D(B5, DM, card1N4148()); n.D(DM, D1K, card1N4148());
    n.R(D1K, VAS, net::R12);
    n.Q(VP, B5, E5, card2N3019(), +1); n.R(E5, AMP, net::R16);
    n.Q(G0, VAS, E6, card2N2905A(), -1); n.R(E6, AMP, net::R15);
    n.R(AMP, C10P, net::R13); n.C(C10P, OUT, net::C10); n.R(OUT, G0, net::R14);
    n.R(OUT, G0, rload);
    n.input(IN, kRsrc);
    std::vector<double> vd; if (!n.dc(vd, {0.0})) return false;
    return R_.build(n, 1.0 / fs, vd, {OUT});
  }
  void buildLin() {   // i = A [z;u;1] từ (I - J Ki) i = i0 + J (P - vp0); sau đó gộp vào Z và O
    constexpr int NC = FA_NC, NP = 14, NI = 14;
    R_.reset(); double vp0[NP], i0[NI], jac[8][4]; for (int k = 0; k < NP; ++k) vp0[k] = R_.vdc[k];
    R_.evalAll(vp0, i0, jac);
    double J[NI][NP] = {};
    for (int d = 0; d < 8; ++d) { const auto& dv = R_.dev[d];
      if (dv.type == 0) { J[dv.ik][dv.pk] = jac[d][0]; J[dv.ik][dv.pk + 1] = jac[d][1]; J[dv.ik + 1][dv.pk] = jac[d][2]; J[dv.ik + 1][dv.pk + 1] = jac[d][3]; }
      else J[dv.ik][dv.pk] = jac[d][0]; }
    // M = I - J Ki ; rhs = i0 + J (P - vp0), P = p0 + Pz z + Pu u  =>  i = M^-1 (c0 + Cz z + Cu u)
    double M[NI][NI], inv[NI][NI];
    for (int a = 0; a < NI; ++a) for (int b = 0; b < NI; ++b) { double t = 0; for (int k = 0; k < NP; ++k) t += J[a][k] * R_.Ki[k][b]; M[a][b] = (a == b ? 1.0 : 0.0) - t; inv[a][b] = (a == b); }
    for (int k = 0; k < NI; ++k) { int pr = k; for (int r = k + 1; r < NI; ++r) if (std::fabs(M[r][k]) > std::fabs(M[pr][k])) pr = r;
      if (std::fabs(M[pr][k]) < 1e-300) { L_.ok = false; return; }
      for (int c = 0; c < NI; ++c) { std::swap(M[k][c], M[pr][c]); std::swap(inv[k][c], inv[pr][c]); }
      const double iv = 1.0 / M[k][k]; for (int c = 0; c < NI; ++c) { M[k][c] *= iv; inv[k][c] *= iv; }
      for (int r = 0; r < NI; ++r) if (r != k) { const double f = M[r][k]; if (f != 0.0) for (int c = 0; c < NI; ++c) { M[r][c] -= f * M[k][c]; inv[r][c] -= f * inv[k][c]; } } }
    double c0[NI], Cz[NI][NC], Cu[NI];
    for (int a = 0; a < NI; ++a) { double s0 = i0[a]; for (int k = 0; k < NP; ++k) s0 += J[a][k] * (R_.p0[k] - vp0[k]); c0[a] = s0;
      for (int c = 0; c < NC; ++c) { double t = 0; for (int k = 0; k < NP; ++k) t += J[a][k] * R_.Pz[k][c]; Cz[a][c] = t; }
      double t = 0; for (int k = 0; k < NP; ++k) t += J[a][k] * R_.Pu[k][0]; Cu[a] = t; }
    double Iz[NI][NC], Iu[NI], I0[NI];
    for (int a = 0; a < NI; ++a) { I0[a] = 0; Iu[a] = 0; for (int c = 0; c < NC; ++c) Iz[a][c] = 0;
      for (int b = 0; b < NI; ++b) { I0[a] += inv[a][b] * c0[b]; Iu[a] += inv[a][b] * Cu[b]; for (int c = 0; c < NC; ++c) Iz[a][c] += inv[a][b] * Cz[b][c]; } }
    for (int a = 0; a < NI; ++a) { L_.I0[a] = I0[a]; L_.Iu[a] = Iu[a]; for (int c = 0; c < NC; ++c) L_.Iz[a][c] = Iz[a][c]; }
    for (int k = 0; k < NC; ++k) { double t0 = R_.z0[k], tu = R_.Zu[k][0]; for (int a = 0; a < NI; ++a) { t0 += R_.Zi[k][a] * I0[a]; tu += R_.Zi[k][a] * Iu[a]; }
      L_.a0[k] = t0; L_.Au[k] = tu; for (int c = 0; c < NC; ++c) { double t = R_.Zz[k][c]; for (int a = 0; a < NI; ++a) t += R_.Zi[k][a] * Iz[a][c]; L_.Az[k][c] = t; } }
    { double t0 = R_.o0[0], tu = R_.Ou[0][0]; for (int a = 0; a < NI; ++a) { t0 += R_.Oi[0][a] * I0[a]; tu += R_.Oi[0][a] * Iu[a]; }
      L_.y0 = t0; L_.Yu = tu; for (int c = 0; c < NC; ++c) { double t = R_.Oz[0][c]; for (int a = 0; a < NI; ++a) t += R_.Oi[0][a] * Iz[a][c]; L_.Yz[c] = t; } }
    L_.ok = true;
  }
  // chuyển lin -> DK: dựng lại cổng/dòng nhất quán từ z, u (nghiệm tuyến tính) để Newton khởi động tại điểm đúng
  void toDk(double u) {
    constexpr int NC = FA_NC; double* z = R_.z;
    // i_lin = I0 + Iz z + Iu u (dòng của mô hình tuyến tính) -> v = p0 + Pz z + Pu u + Ki i_lin: điểm khởi động nhất quán cho Newton
    double il[14]; for (int a = 0; a < 14; ++a) { double s = L_.I0[a] + L_.Iu[a] * u; for (int c = 0; c < NC; ++c) s += L_.Iz[a][c] * z[c]; il[a] = s; }
    for (int k = 0; k < 14; ++k) { double s = R_.p0[k] + R_.Pu[k][0] * u; for (int c = 0; c < NC; ++c) s += R_.Pz[k][c] * z[c]; for (int a = 0; a < 14; ++a) s += R_.Ki[k][a] * il[a]; R_.v[k] = s; R_.vm1[k] = s; }
    F_.copyStateFrom(R_);
  }
  void build(double fs, double rload = kRload) {
    rl0_ = rload; corr_ = 1.0; dcOk = buildNet(R_, fs, rload) && buildNet(F_, fs, rload); R_.tol = FA_TOL; F_.tol = FA_TOL; R_.maxIt = FA_MAXIT; if (dcOk) { buildLin(); reset(); }
  }
  void setLoad(double r) { corr_ = padGain(r) / padGain(rl0_); }
  void reset() { R_.reset(); F_.reset(); linMode = true; quiet_ = 0; holdSlow_ = 0; }
  inline double proc(double vin) {
    double y;
    if (linMode) {
      if (std::fabs(vin) < linVth) {   // vùng tuyến tính: một phép nhân ma trận 9x9, không Newton
        double* z = R_.z; double zn[FA_NC]; y = L_.y0 + L_.Yu * vin;
        for (int c = 0; c < FA_NC; ++c) y += L_.Yz[c] * z[c];
        for (int k = 0; k < FA_NC; ++k) { double s = L_.a0[k] + L_.Au[k] * vin; for (int c = 0; c < FA_NC; ++c) s += L_.Az[k][c] * z[c]; zn[k] = s; }
        std::memcpy(z, zn, sizeof zn); ++nLin; return y * corr_;
      }
      linMode = false; toDk(vin);   // z liên tục: R_.z là trạng thái dùng chung
    } else if (std::fabs(vin) < 0.7 * linVth) { if (++quiet_ >= FA_QUIET) { linMode = true; quiet_ = 0; std::memcpy(R_.z, F_.z, sizeof(double) * FA_NC); return proc(vin); } } else quiet_ = 0;
    // đường nhanh; nếu cổng BC tiến gần phân cực thuận (hoặc không hợp lệ) thì làm lại mẫu bằng Newton đủ 14 cổng
    if (holdSlow_ > 0) {   // đang bão hoà (BC thuận): bỏ qua đường nhanh, giải thẳng 14 cổng
      --holdSlow_; R_.step(&vin, &y); F_.copyStateFrom(R_); ++nSlow;
    } else {
      double zs[FA_NC], vs[14], vms[14]; std::memcpy(zs, F_.z, sizeof zs); std::memcpy(vs, F_.v, sizeof vs); std::memcpy(vms, F_.vm1, sizeof vms);
      F_.maxIt = 6; F_.step(&vin, &y);
      if (!F_.lagOk(vs, kBcLim, kBcD) || !std::isfinite(y)) {
        ++nSlow; holdSlow_ = FA_HOLD; std::memcpy(F_.z, zs, sizeof zs); std::memcpy(F_.v, vs, sizeof vs); std::memcpy(F_.vm1, vms, sizeof vms);
        R_.copyStateFrom(F_); R_.step(&vin, &y); F_.copyStateFrom(R_);
      }
    }
    c.iters_ = R_.iters + F_.iters; c.fails_ = R_.fails + F_.fails;
    return y * corr_;
  }
};
}  // namespace fa38
