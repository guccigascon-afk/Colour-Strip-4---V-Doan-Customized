// netlist MOJO_R1.net MOJO_R1 sha256 97aa8f69 | DSP 4b Mojo Maestro Colour 2.2: bộ giải 1D Newton chính xác tương đương mạch MNA (bỏ ma trận 11x11).
// Giữ nguyên mọi trị số net:: (gen/mojo_net.h), card BAT42 fit Vishay, 4 mode SYM/ASYM × GLUE/MOJO, tụ C1 (MOJO LPF) và C2 + RL(drive) (ASYM DC thump).
#pragma once
#include <cmath>
#include "mna.h"
#include "../gen/mojo_net.h"

namespace mojo {
namespace net = mojonet;

// ---- fixture (MOJO/sync_map.tsv)
inline constexpr double kRsrc = 0.1;
inline constexpr double kRload = 23e3;
inline constexpr double kVcc = 16.0;
inline constexpr double kVsat = 14.0;
inline constexpr double kAol = 1e5;
inline constexpr double kRshunt = 1e12;
inline constexpr double kLearnAmp = 14.0, kLearnSec = 0.01;
inline constexpr double kRswOn = 1e-3;
// ---- BAT42: IS N RS fit Vishay 85660 Fig.2 (sync_map)
inline constexpr double kIsBAT42 = 6.6710e-08, kNBAT42 = 1.0495, kRsBAT42 = 3.219, kCjoBAT42 = 13.698e-12, kMBAT42 = 0.50005, kVjBAT42 = 0.38464;

inline mna::DiodeCard cardBAT42() { return {kIsBAT42, kNBAT42, kRsBAT42, kCjoBAT42, kMBAT42, kVjBAT42}; }

struct Mojo {
  struct Stats {
    int fails_ = 0; long iters_ = 0;
    int failCount() const { return fails_; }
    long iters() const { return iters_; }
    long fallbacks() const { return 0; }
    long luFlops() const { return 0; }
    int weakPivots() const { return 0; }
    long subSteps() const { return 0; }
    void clearCounters() { fails_ = 0; iters_ = 0; }
  };
  Stats c; mna::Opt opt;
  bool dcOk = true, sym = true, mojoMode = false;

  void build(double fs, double rload = kRload) {
    fs_ = fs;
    gIn_ = net::R1 / (net::R1 + kRsrc);
    invR2_ = 1.0 / net::R2;
    gC1_ = 2.0 * net::C1 * fs_;
    gC2_ = 2.0 * net::C2 * fs_;
    gAmp_ = 1.0 + net::R6 / net::R5;
    invGAmp_ = 1.0 / gAmp_;
    invR7_ = 1.0 / net::R7;
    gLoad_ = 1.0 / rload;
    nVt_ = kNBAT42 * mna::kVt;
    invNVt_ = 1.0 / nVt_;
    isOverNVt_ = kIsBAT42 * invNVt_;
    vcrit_ = mna::vcritOf(nVt_, kIsBAT42);
    tolA_ = 1e-9 * opt.tol;
    tolR_ = 1e-6 * opt.tol;
    sym = true; mojoMode = false; dcOk = true;
    reset(); c.clearCounters();
  }
  void setMode(bool s, bool mj) { sym = s; mojoMode = mj; }
  void setLoad(double r) { gLoad_ = 1.0 / r; }
  void reset() { vc1_ = 0.0; ic1_ = 0.0; vc2_ = 0.0; ic2_ = 0.0; vd_ = 0.0; }

  inline double proc(double vin) {
    // 1. Buffer IC1.1 (follower + soft rail ±14 V)
    const double vIn = vin * gIn_;
    const double vBuf = solveOa(vIn, 1.0, 1.0);

    // 2. Clipper Thevenin at CLIP
    const double rDeg = mojoMode ? net::R4 : net::R3;
    const double gTh = mojoMode ? (invR2_ + gC1_) : invR2_;
    const double rTh = 1.0 / gTh;
    const double vTh = (vBuf * invR2_ + (mojoMode ? (gC1_ * vc1_ + ic1_) : 0.0)) * rTh;
    const double rTot = rTh + rDeg + kRsBAT42;

    double vClip = vTh;
    if (!sym) {
      // ASYM: D1 (A=DJ, K=CLIP), loop: v + rTot * (Is*(exp(v/nVt)-1) + Gmin*v) + vTh = 0
      double v = vd_;
      int it = 0;
      for (; it < 30; ++it) {
        const double e = v > -37.0 * nVt_ ? mna::sexp(v * invNVt_) : 0.0;
        const double id = kIsBAT42 * (e - 1.0) + mna::kGmin * v;
        const double gd = isOverNVt_ * e + mna::kGmin;
        const double f = v + rTot * id + vTh;
        const double df = 1.0 + rTot * gd;
        bool lim = false;
        const double vn = mna::pnjlim(v - f / df, v, nVt_, vcrit_, lim);
        const double d = std::fabs(vn - v);
        v = vn;
        if (!lim && d <= tolA_ + tolR_ * std::fabs(v)) { ++it; break; }
      }
      c.iters_ += it;
      vd_ = v;
      const double e = v > -37.0 * nVt_ ? mna::sexp(v * invNVt_) : 0.0;
      const double id = kIsBAT42 * (e - 1.0) + mna::kGmin * v;
      vClip = vTh + rTh * id;
    } else {
      // SYM: D1 || D2 anti-parallel, loop (v >= 0): v + rTot * (2*Is*sinh(v/nVt) + 2*Gmin*v) - |vTh| = 0
      const double sgn = vTh >= 0.0 ? 1.0 : -1.0;
      const double vAbs = std::fabs(vTh);
      double v = std::fabs(vd_);
      if (v > vAbs) v = vAbs;
      int it = 0;
      for (; it < 30; ++it) {
        const double ep = mna::sexp(v * invNVt_);
        const double em = v < 37.0 * nVt_ ? (1.0 / ep) : 0.0;
        const double id = kIsBAT42 * (ep - em) + 2.0 * mna::kGmin * v;
        const double gd = isOverNVt_ * (ep + em) + 2.0 * mna::kGmin;
        const double f = v + rTot * id - vAbs;
        const double df = 1.0 + rTot * gd;
        bool lim = false;
        double vn = mna::pnjlim(v - f / df, v, nVt_, vcrit_, lim);
        if (vn < 0.0) vn = 0.0;
        const double d = std::fabs(vn - v);
        v = vn;
        if (!lim && d <= tolA_ + tolR_ * std::fabs(v)) { ++it; break; }
      }
      c.iters_ += it;
      vd_ = sgn * v;
      const double ep = mna::sexp(v * invNVt_);
      const double em = v < 37.0 * nVt_ ? (1.0 / ep) : 0.0;
      const double iDown = sgn * (kIsBAT42 * (ep - em) + 2.0 * mna::kGmin * v);
      vClip = vTh - rTh * iDown;
    }

    // Update C1 (MOJO LPF)
    if (mojoMode) {
      const double ic1n = gC1_ * (vClip - vc1_) - ic1_;
      vc1_ = vClip; ic1_ = ic1n;
    } else {
      vc1_ = vClip; ic1_ = 0.0;
    }

    // 3. Output amp IC1.2 (non-inverting + soft rail ±14 V)
    const double vAmp = solveOa(vClip, gAmp_, invGAmp_);

    // 4. Output HPF C2 into R7 || RL
    const double gOut = invR7_ + gLoad_;
    const double vOut = (gC2_ * (vAmp - vc2_) - ic2_) / (gC2_ + gOut);
    const double vc2n = vAmp - vOut;
    ic2_ = gC2_ * (vc2n - vc2_) - ic2_;
    vc2_ = vc2n;
    return vOut;
  }

 private:
  static inline double solveOa(double vp, double gain, double invGain) {
    const double vLin = gain * vp;
    if (std::fabs(vLin) < 13.7) return vLin / (1.0 + gain / kAol);
    double v = vLin > kVsat ? kVsat : (vLin < -kVsat ? -kVsat : vLin);
    for (int i = 0; i < 6; ++i) {
      const double vd = vp - v * invGain;
      const double t = std::tanh(kAol * vd / kVsat);
      const double f = v - kVsat * t;
      const double df = 1.0 + kAol * invGain * (1.0 - t * t);
      const double dv = f / df;
      v -= dv;
      if (std::fabs(dv) < 1e-7) break;
    }
    return v;
  }

  double fs_ = 192000.0, gIn_ = 1.0, invR2_ = 1.0, gC1_ = 0.0, gC2_ = 0.0, gAmp_ = 1.0, invGAmp_ = 1.0, invR7_ = 0.0, gLoad_ = 0.0;
  double nVt_ = 0.027, invNVt_ = 37.0, isOverNVt_ = 0.0, vcrit_ = 0.5, tolA_ = 1e-6, tolR_ = 1e-4;
  double vc1_ = 0.0, ic1_ = 0.0, vc2_ = 0.0, ic2_ = 0.0, vd_ = 0.0;
};
}  // namespace mojo
