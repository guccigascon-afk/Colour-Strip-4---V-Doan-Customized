// mna.h — V-Strip Colour DSP 4b: bộ giải MNA phi tuyến (Newton mỗi mẫu, tụ hình thang), double.
// Không chứa trị số linh kiện: mạch (fa38.h, toneloc.h, mojo.h) dựng phần tử bằng net:: và hằng model/fixture.
// Không cấp phát sau finalize(); step() RT-safe; 0 warnings (-Wall -Wextra -Wsign-conversion -Wfloat-equal).
#pragma once
#include <cmath>
#include <vector>
#include <cstring>
#include <algorithm>
#define _CRT_SECURE_NO_WARNINGS

#ifdef MNA_PROF
#include <intrin.h>
namespace mna { inline unsigned long long gProf[5] = {0, 0, 0, 0, 0}; inline unsigned long long gProfT = 0; }
#define MNA_T(k) do { const unsigned long long t_ = __rdtsc(); if ((k) > 0) mna::gProf[(k) - 1] += t_ - mna::gProfT; mna::gProfT = t_; } while (0)
#else
#define MNA_T(k) do {} while (0)
#endif
namespace mna {

constexpr double kVt = 1.380649e-23 * 300.15 / 1.602176634e-19;   // kT/q ở 27 °C (TNOM ngspice)
constexpr double kInvVt = 1.0 / kVt;
constexpr double kGmin = 1e-12;                                    // GMIN ngspice
constexpr int GND = -1;

struct BjtCard { double IS, BF, NF, VAF, IKF, ISE, NE, BR, NR, VAR, IKR, ISC, NC, NK, CJE, VJE, MJE, CJC, VJC, MJC; };
struct JfetCard { double VTO, BETA, LAMBDA, IS, RD, RS, CGS, CGD, PB; };
struct DiodeCard { double IS, N, RS, CJO, M, VJ; };
struct Opt { int linJ = 0; bool pred = false; double tol = 1.0; bool sub = false; int lagC = 0; };   // 4b: tuỳ chọn rút gọn

// SPICE pnjlim
static inline double pnjlim(double vnew, double vold, double vt, double vcrit, bool& lim) {
  if (vnew > vcrit && std::fabs(vnew - vold) > 2.0 * vt) {
    lim = true;
    if (vold > 0.0) { const double arg = 1.0 + (vnew - vold) / vt; vnew = arg > 0.0 ? vold + vt * std::log(arg) : vcrit; }
    else vnew = vt * std::log(vnew / vt);
  }
  return vnew;
}
static inline double vcritOf(double nvt, double is) { return nvt * std::log(nvt / (1.4142135623730951 * is)); }
static inline double sexp(double x) { return x > 80.0 ? 5.54062238439351e34 * (1.0 + x - 80.0) : std::exp(x); }

// Điện tích tiếp giáp suy giảm SPICE (FC = 0,5), trả q và C
static inline void depl(double v, double cj, double vj, double m, double& q, double& c) {
  if (cj <= 0.0) { q = c = 0.0; return; }
  const double fc = 0.5, fcv = fc * vj;
  const bool half = std::fabs(m - 0.5) < 1e-12;
  if (v < fcv) {
    const double a = 1.0 - v / vj;
    const double s = half ? (1.0 / std::sqrt(a)) : std::exp(-m * std::log(a));
    c = cj * s; q = cj * vj / (1.0 - m) * (1.0 - a * s);
  } else {
    const double om = 1.0 - m, op = 1.0 + m;
    const double p1 = half ? 0.7071067811865475 : std::exp(-om * 0.6931471805599453);
    const double f2 = half ? 0.35355339059327373 : std::exp(-op * 0.6931471805599453);
    const double f1 = vj / om * (1.0 - p1), f3 = 1.0 - fc * op;
    const double cj_f2 = cj / f2;
    c = cj_f2 * (f3 + m * v / vj);
    q = cj * f1 + cj_f2 * (f3 * (v - fcv) + m / (2.0 * vj) * (v * v - fcv * fcv));
  }
}

class Circuit {
 public:
  // ---------- dựng mạch (trước finalize) ----------
  int node() { return n_++; }
  int fixedNode(double v) { fv_.push_back(v); return -2 - (int)(fv_.size() - 1); }
  void setFixed(int id, double v) { fv_[(size_t)(-2 - id)] = v; rebuild_ = true; }
  void R(int a, int b, double r) { lin_.push_back({a, b, 1.0 / r}); }
  void C(int a, int b, double c) { caps_.push_back({a, b, c, 0.0, 0.0, 0.0}); }
  int G(int a, int b, double g) { sw_.push_back({a, b, g}); return (int)sw_.size() - 1; }
  int Vin(int a, double rsrc) { src_.push_back({a, 1.0 / rsrc, 0.0, 0.0, 0.0}); return (int)src_.size() - 1; }
  void D(int a, int k, const DiodeCard& d) {
    Dio x{}; x.c = d; x.k = k; x.a = a;
    if (d.RS > 0.0) { x.ai = node(); R(a, x.ai, d.RS); } else x.ai = a;
    x.nvt = d.N * kVt; x.inv_nvt = 1.0 / x.nvt; x.is_nvt = d.IS * x.inv_nvt; x.vcut = -37.0 * x.nvt;
    x.vcrit = vcritOf(x.nvt, d.IS);
    dio_.push_back(x);
  }
  void Q(int c, int b, int e, const BjtCard& m, int pol) {
    Bjt x{}; x.m = m; x.c = c; x.b = b; x.e = e; x.p = pol;
    x.ve = m.NF * kVt; x.vc = m.NR * kVt;
    x.inv_ve = 1.0 / x.ve; x.inv_vc = 1.0 / x.vc;
    x.is_ve = m.IS * x.inv_ve; x.is_vc = m.IS * x.inv_vc;
    x.vbe_cut = -37.0 * x.ve; x.vbc_cut = -37.0 * x.vc;
    x.inv_bf = 1.0 / m.BF; x.inv_br = 1.0 / m.BR;
    x.ven = m.NE * kVt; x.inv_ven = m.ISE > 0.0 ? 1.0 / x.ven : 0.0; x.ise_ven = m.ISE * x.inv_ven; x.ven_cut = -37.0 * x.ven;
    x.vcn = m.NC * kVt; x.inv_vcn = m.ISC > 0.0 ? 1.0 / x.vcn : 0.0; x.isc_vcn = m.ISC * x.inv_vcn; x.vcn_cut = -37.0 * x.vcn;
    x.ivaf = m.VAF > 0.0 ? 1.0 / m.VAF : 0.0; x.ivar = m.VAR > 0.0 ? 1.0 / m.VAR : 0.0;
    x.oik = m.IKF > 0.0 ? 1.0 / m.IKF : 0.0; x.oikr = m.IKR > 0.0 ? 1.0 / m.IKR : 0.0;
    x.noIk = (x.oik <= 0.0 && x.oikr <= 0.0);
    x.nk = m.NK > 0.0 ? m.NK : 0.5;
    x.nkHalf = std::fabs(x.nk - 0.5) < 1e-12;
    x.vcrit = vcritOf(x.ve, m.IS); x.vcritR = vcritOf(x.vc, m.IS);
    bjt_.push_back(x);
  }
  void J(int d, int g, int s, const JfetCard& m) {
    Jf x{}; x.m = m; x.g = g;
    x.di = m.RD > 0.0 ? node() : d; if (m.RD > 0.0) R(d, x.di, m.RD);
    x.si = m.RS > 0.0 ? node() : s; if (m.RS > 0.0) R(s, x.si, m.RS);
    x.is_vt = m.IS * kInvVt; x.vcut = -37.0 * kVt;
    x.vcrit = vcritOf(kVt, m.IS);
    jf_.push_back(x);
  }
  void OA(int out, int p, int n, double aol, double vsat) { Oa x{}; x.o = out; x.p = p; x.n = n; x.A = aol; x.vs = vsat; x.inv_vs = 1.0 / vsat; x.k = node(); oa_.push_back(x); }
  void leak(double r) { gleak_ = 1.0 / r; }

  void finalize(double h) {
    N_ = n_; const size_t nu = (size_t)N_;
    A_.assign(nu * nu, 0.0); A0_.assign(nu * nu, 0.0); b_.assign(nu, 0.0); b0_.assign(nu, 0.0);
    x_.assign(nu, 0.0); xn_.assign(nu, 0.0); xm1_.assign(nu, 0.0); piv_.assign(nu, 0);
    setStep(h);
  }
  void setStep(double h) { h_ = h; inv_h2_ = 2.0 / h_; rebuild_ = true; }
  void setSwitch(int i, double g) { if (std::fabs(sw_[(size_t)i].g - g) > 0.0) { sw_[(size_t)i].g = g; rebuild_ = true; } }
  void setInput(int i, double v) { src_[(size_t)i].v = v; }
  void setJfetCard(int i, const JfetCard& m) {
    auto& j = jf_[(size_t)i]; j.m = m; j.is_vt = m.IS * kInvVt; j.vcrit = vcritOf(kVt, m.IS);
  }
  double v(int id) const { return id >= 0 ? x_[(size_t)id] : (id == GND ? 0.0 : fv_[(size_t)(-2 - id)]); }
  int size() const { return N_; }
  int lastIters() const { return it_; }
  int failCount() const { return fails_; }

  // ---------- điểm làm việc DC: tụ hở, bước nguồn ----------
  bool dcop() {
    std::vector<double> full = fv_;
    bool ok = false;
    std::fill(x_.begin(), x_.end(), 0.0);
    for (auto& d : dio_) d.vl = 0.0;
    for (auto& q : bjt_) q.vbe = q.vbc = 0.0;
    for (auto& j : jf_) j.vgs = j.vgd = 0.0;
    dc_ = true; rebuild_ = true;
    const int S = 40;
    for (int s = 1; s <= S; ++s) {
      const double sc = (double)s / (double)S;
      for (size_t i = 0; i < fv_.size(); ++i) fv_[i] = full[i] * sc;
      for (auto& sr : src_) { sr.vsave = sr.v; sr.v = sr.v * sc; }
      rebuild_ = true; ok = newton(400);
      for (auto& sr : src_) sr.v = sr.vsave;
      if (!ok && s == S) break;
    }
    fv_ = full; rebuild_ = true; ok = newton(400);
    dc_ = false; rebuild_ = true;
    for (auto& c : caps_) { c.vp = v(c.a) - v(c.b); c.ip = 0.0; c.g = c.c * inv_h2_; }
    for (auto& d : dio_) { initQ(d.qj, d.c.CJO, d.c.VJ, d.c.M, v(d.ai) - v(d.k), linD_); }
    for (auto& q : bjt_) { initQ(q.qbe, q.m.CJE, q.m.VJE, q.m.MJE, q.p * (v(q.b) - v(q.e)), linB_); initQ(q.qbc, q.m.CJC, q.m.VJC, q.m.MJC, q.p * (v(q.b) - v(q.c)), linB_); }
    for (auto& j : jf_) { initQ(j.qgs, j.m.CGS, j.m.PB, 0.5, v(j.g) - v(j.si), linF_); initQ(j.qgd, j.m.CGD, j.m.PB, 0.5, v(j.g) - v(j.di), linF_); }
    return ok;
  }

  // ---------- một bước thời gian (RT) ----------
  bool step() {
    for (auto& s : src_) {
      if (!std::isfinite(s.v)) {
        ++fails_;
        for (auto& sr : src_) if (!std::isfinite(sr.v)) sr.v = sr.vprev;
        return false;
      }
    }
    if (!dc_) {
      if ((int)xs_.size() != N_) xs_.assign((size_t)N_, 0.0);
      std::memcpy(xs_.data(), x_.data(), sizeof(double) * (size_t)N_);
    }
    if (pred_) {
      double* x = x_.data(); double* xm = xm1_.data();
      for (int i = 0; i < N_; ++i) { const double t = x[i]; x[i] = 2.0 * t - xm[i]; xm[i] = t; }
    }
    bool ok = newton(kMaxIt);
    itTot_ += it_ > kMaxIt ? kMaxIt : it_;
    if (!ok && sub_ && !dc_) { ++subs_; ok = subStep(1); }
    else if (ok) { MNA_T(0); acceptStep(); MNA_T(5); }
    else if (!dc_) {
      std::memcpy(x_.data(), xs_.data(), sizeof(double) * (size_t)N_);
      if (pred_) std::memcpy(xm1_.data(), xs_.data(), sizeof(double) * (size_t)N_);
      syncLimits();
    }
    if (!ok) ++fails_;
    for (auto& s : src_) s.vprev = s.v;
    return ok;
  }
  long subSteps() const { return subs_; }
  void setSubstep(bool on) { sub_ = on; xs_.assign((size_t)N_, 0.0); vend_.assign(4 * src_.size() + 1, 0.0); }

 private:
  bool subStep(int depth) {
    std::memcpy(x_.data(), xs_.data(), sizeof(double) * (size_t)N_); syncLimits();
    const double h0 = h_; setStep(h0 * 0.5); bool ok = true;
    double* ve = vend_.data() + (size_t)depth * src_.size();
    for (size_t i = 0; i < src_.size(); ++i) { ve[i] = src_[i].v; src_[i].v = 0.5 * (src_[i].vprev + src_[i].v); }
    for (int half = 0; half < 2; ++half) {
      if (half == 1) for (size_t i = 0; i < src_.size(); ++i) { src_[i].vprev = src_[i].v; src_[i].v = ve[i]; }
      std::memcpy(xs_.data(), x_.data(), sizeof(double) * (size_t)N_);
      bool k = newton(kMaxIt);
      if (k) acceptStep();
      else if (depth < 3) k = subStep(depth + 1);
      else { std::memcpy(x_.data(), xs_.data(), sizeof(double) * (size_t)N_); syncLimits(); }
      ok = ok && k;
    }
    setStep(h0);
    return ok;
  }
  void syncLimits() {
    for (auto& d : dio_) d.vl = v(d.ai) - v(d.k);
    for (auto& q : bjt_) { q.vbe = q.p * (v(q.b) - v(q.e)); q.vbc = q.p * (v(q.b) - v(q.c)); }
    for (auto& j : jf_) { j.vgs = v(j.g) - v(j.si); j.vgd = v(j.g) - v(j.di); }
  }
  bool sub_ = false; long subs_ = 0; std::vector<double> xs_, vend_;

 public:
  void acceptStep() {
    for (auto& c : caps_) { const double vn = v(c.a) - v(c.b); c.ip = c.g * (vn - c.vp) - c.ip; c.vp = vn; }
    for (auto& d : dio_) acceptQ(d.qj, d.c.CJO, d.c.VJ, d.c.M, v(d.ai) - v(d.k), linD_);
    for (auto& q : bjt_) { acceptQ(q.qbe, q.m.CJE, q.m.VJE, q.m.MJE, q.p * (v(q.b) - v(q.e)), linB_); acceptQ(q.qbc, q.m.CJC, q.m.VJC, q.m.MJC, q.p * (v(q.b) - v(q.c)), linB_); }
    for (auto& j : jf_) { acceptQ(j.qgs, j.m.CGS, j.m.PB, 0.5, v(j.g) - v(j.si), linF_); acceptQ(j.qgd, j.m.CGD, j.m.PB, 0.5, v(j.g) - v(j.di), linF_); }
  }

  struct Snap { std::vector<double> x, cvp, cip, q; };
  void save(Snap& s) const {
    s.x = x_; s.cvp.clear(); s.cip.clear(); s.q.clear();
    for (auto& c : caps_) { s.cvp.push_back(c.vp); s.cip.push_back(c.ip); }
    auto pq = [&s](const Qs& q) { s.q.push_back(q.q); s.q.push_back(q.i); s.q.push_back(q.cl); s.q.push_back(q.vp); };
    for (auto& d : dio_) pq(d.qj);
    for (auto& q : bjt_) { pq(q.qbe); pq(q.qbc); }
    for (auto& j : jf_) { pq(j.qgs); pq(j.qgd); }
  }
  void load(const Snap& s) {
    std::copy(s.x.begin(), s.x.end(), x_.begin()); std::copy(s.x.begin(), s.x.end(), xm1_.begin()); size_t k = 0, m = 0;
    for (auto& c : caps_) { c.vp = s.cvp[k]; c.ip = s.cip[k]; ++k; }
    auto lq = [&s, &m](Qs& q) { q.q = s.q[m]; q.i = s.q[m + 1]; q.cl = s.q[m + 2]; q.vp = s.q[m + 3]; m += 4; };
    for (auto& d : dio_) lq(d.qj);
    for (auto& q : bjt_) { lq(q.qbe); lq(q.qbc); }
    for (auto& j : jf_) { lq(j.qgs); lq(j.qgd); }
    syncLimits();
  }

  static constexpr int kMaxIt = 60;

 private:
  struct Lin { int a, b; double g; };
  struct Cap { int a, b; double c, g, vp, ip; };
  struct Src { int a; double g, v, vsave, vprev; };
  struct Qs { double q = 0.0, i = 0.0, cl = 0.0, vp = 0.0; };
  struct Dio { DiodeCard c; int a, ai, k; double nvt, inv_nvt, is_nvt, vcut, vl, vcrit; Qs qj; };
  struct Bjt {
    BjtCard m; int c, b, e, p;
    double ve, vc, inv_ve, inv_vc, is_ve, is_vc, vbe_cut, vbc_cut, inv_bf, inv_br;
    double ven, inv_ven, ise_ven, ven_cut, vcn, inv_vcn, isc_vcn, vcn_cut;
    double ivaf, ivar, oik, oikr, nk;
    bool noIk, nkHalf;
    double vbe, vbc, vcrit, vcritR; Qs qbe, qbc;
  };
  struct Jf { JfetCard m; int g, di, si; double is_vt, vcut, vgs, vgd, vcrit; Qs qgs, qgd; };
  struct Oa { int o, p, n, k; double A, vs, inv_vs; };

  inline void term(int row, int col, double g) {
    if (row < 0) return;
    if (col >= 0) {
      const size_t idx = (size_t)row * (size_t)N_ + (size_t)col;
      A_[idx] += g;
      if (mark_) pat_[idx] = 1;
    } else {
      b_[(size_t)row] -= g * v(col);
    }
  }
  inline void vccs(int a, int b, int cp, int cn, double g) { term(a, cp, g); term(a, cn, -g); term(b, cp, -g); term(b, cn, g); }
  inline void cond(int a, int b, double g) { vccs(a, b, a, b, g); }
  inline void isrc(int a, int b, double I) { if (a >= 0) b_[(size_t)a] -= I; if (b >= 0) b_[(size_t)b] += I; }

  void initQ(Qs& q, double cj, double vj, double m, double vv, int lin) { double c; depl(vv, cj, vj, m, q.q, c); q.i = 0.0; q.cl = c; q.vp = vv; if (lin == 1) q.q = c * vv; }
  void acceptQ(Qs& q, double cj, double vj, double m, double vv, int lin) {
    if (cj <= 0.0) return;
    double qn, c;
    if (lin == 1) { c = q.cl; qn = c * vv; }
    else depl(vv, cj, vj, m, qn, c);
    q.cl = c; q.vp = vv;
    q.i = inv_h2_ * (qn - q.q) - q.i;
    q.q = qn;
  }
  inline void stampQ(const Qs& q, int a, int b, int p, double cj, double vj, double m, double vv, int lin) {
    if (dc_ || cj <= 0.0) return;
    if (lin == 2) {
      const double g = inv_h2_ * q.cl;
      cond(a, b, g);
      isrc(a, b, -p * (g * q.vp + q.i));
      return;
    }
    double qn, c;
    if (lin == 1) { c = q.cl; qn = c * vv; }
    else depl(vv, cj, vj, m, qn, c);
    const double g = inv_h2_ * c, i = inv_h2_ * (qn - q.q) - q.i;
    cond(a, b, g); isrc(a, b, p * (i - g * vv));
  }

  void buildBase() {
    std::fill(A_.begin(), A_.end(), 0.0); std::fill(b_.begin(), b_.end(), 0.0);
    const size_t nu = (size_t)N_;
    for (size_t i = 0; i < (size_t)n_; ++i) A_[i * nu + i] += gleak_;
    for (auto& r : lin_) cond(r.a, r.b, r.g);
    for (auto& s : sw_) cond(s.a, s.b, s.g);
    for (auto& s : src_) cond(s.a, GND, s.g);
    if (!dc_) for (auto& c : caps_) { c.g = c.c * inv_h2_; cond(c.a, c.b, c.g); }
    A0_ = A_; b0_ = b_; rebuild_ = false;
  }

  void stampDevices() {
    for (auto& s : src_) isrc(GND, s.a, s.g * s.v);
    if (!dc_) for (auto& c : caps_) isrc(c.a, c.b, -(c.g * c.vp + c.ip));
    // diode
    for (auto& d : dio_) {
      double vd = v(d.ai) - v(d.k);
      vd = pnjlim(vd, d.vl, d.nvt, d.vcrit, lim_); d.vl = vd;
      const double e = vd > d.vcut ? sexp(vd * d.inv_nvt) : 0.0;
      const double id = d.c.IS * (e - 1.0) + kGmin * vd, gd = d.is_nvt * e + kGmin;
      cond(d.ai, d.k, gd); isrc(d.ai, d.k, id - gd * vd);
      stampQ(d.qj, d.ai, d.k, 1, d.c.CJO, d.c.VJ, d.c.M, vd, linD_);
    }
    // BJT Gummel-Poon (ngspice bjtload)
    for (auto& q : bjt_) {
      const BjtCard& m = q.m; const int p = q.p;
      double vbe = p * (v(q.b) - v(q.e)), vbc = p * (v(q.b) - v(q.c));
      vbe = pnjlim(vbe, q.vbe, q.ve, q.vcrit, lim_); vbc = pnjlim(vbc, q.vbc, q.vc, q.vcritR, lim_);
      q.vbe = vbe; q.vbc = vbc;
      const double eb = vbe > q.vbe_cut ? sexp(vbe * q.inv_ve) : 0.0;
      const double ec = vbc > q.vbc_cut ? sexp(vbc * q.inv_vc) : 0.0;
      const double cbe = m.IS * (eb - 1.0) + kGmin * vbe, gbe = q.is_ve * eb + kGmin;
      const double cbc = m.IS * (ec - 1.0) + kGmin * vbc, gbc = q.is_vc * ec + kGmin;
      double cben = 0.0, gben = 0.0, cbcn = 0.0, gbcn = 0.0;
      if (m.ISE > 0.0) { const double t = vbe > q.ven_cut ? sexp(vbe * q.inv_ven) : 0.0; cben = m.ISE * (t - 1.0); gben = q.ise_ven * t; }
      if (m.ISC > 0.0) { const double t = vbc > q.vcn_cut ? sexp(vbc * q.inv_vcn) : 0.0; cbcn = m.ISC * (t - 1.0); gbcn = q.isc_vcn * t; }
      const double q1 = 1.0 / std::max(1e-3, 1.0 - q.ivaf * vbc - q.ivar * vbe);
      double qb, dqbdve, dqbdvc;
      if (q.noIk) { qb = q1; dqbdve = q1 * qb * q.ivar; dqbdvc = q1 * qb * q.ivaf; }
      else {
        const double q2 = q.oik * cbe + q.oikr * cbc, x4 = 4.0 * q2, arg = std::max(0.0, 1.0 + x4);
        double pm = 0.0;
        if (arg > 0.0) {
          if (q.nkHalf) pm = 1.0 / std::sqrt(arg);
          else if (std::fabs(x4) < 5e-3) { const double a = q.nk - 1.0; pm = 1.0 + a * x4 * (1.0 + 0.5 * (a - 1.0) * x4); }
          else pm = std::exp((q.nk - 1.0) * std::log(arg));
        }
        const double sq = arg > 0.0 ? pm * arg : 1.0;
        qb = q1 * (1.0 + sq) * 0.5;
        const double dsq = 4.0 * q.nk * pm;
        dqbdve = q1 * (qb * q.ivar + 0.5 * dsq * q.oik * gbe);
        dqbdvc = q1 * (qb * q.ivaf + 0.5 * dsq * q.oikr * gbc);
      }
      const double inv_qb = 1.0 / qb, d_cc = (cbe - cbc) * inv_qb * inv_qb;
      const double cc = (cbe - cbc) * inv_qb - cbc * q.inv_br - cbcn;
      const double cb = cbe * q.inv_bf + cben + cbc * q.inv_br + cbcn;
      const double gmve = gbe * inv_qb - d_cc * dqbdve;
      const double gmvc = -gbc * inv_qb - d_cc * dqbdvc - gbc * q.inv_br - gbcn;
      const double gpve = gbe * q.inv_bf + gben, gpvc = gbc * q.inv_br + gbcn;
      vccs(q.c, q.e, q.b, q.e, gmve); vccs(q.c, q.e, q.b, q.c, gmvc); isrc(q.c, q.e, p * (cc - gmve * vbe - gmvc * vbc));
      vccs(q.b, q.e, q.b, q.e, gpve); vccs(q.b, q.e, q.b, q.c, gpvc); isrc(q.b, q.e, p * (cb - gpve * vbe - gpvc * vbc));
      stampQ(q.qbe, q.b, q.e, p, m.CJE, m.VJE, m.MJE, vbe, linB_);
      stampQ(q.qbc, q.b, q.c, p, m.CJC, m.VJC, m.MJC, vbc, linB_);
    }
    // JFET N kênh, ngspice level 1
    for (auto& j : jf_) {
      const JfetCard& m = j.m;
      double vgs = v(j.g) - v(j.si), vgd = v(j.g) - v(j.di);
      vgs = pnjlim(vgs, j.vgs, kVt, j.vcrit, lim_); vgd = pnjlim(vgd, j.vgd, kVt, j.vcrit, lim_);
      j.vgs = vgs; j.vgd = vgd;
      const double vds = vgs - vgd;
      { const double e = vgs > j.vcut ? sexp(vgs * kInvVt) : 0.0, i = m.IS * (e - 1.0) + kGmin * vgs, g = j.is_vt * e + kGmin; cond(j.g, j.si, g); isrc(j.g, j.si, i - g * vgs); }
      { const double e = vgd > j.vcut ? sexp(vgd * kInvVt) : 0.0, i = m.IS * (e - 1.0) + kGmin * vgd, g = j.is_vt * e + kGmin; cond(j.g, j.di, g); isrc(j.g, j.di, i - g * vgd); }
      auto f = [&m](double vg, double vd, double& gmg, double& gdd) {
        const double vt = vg - m.VTO;
        if (vt <= 0.0) { gmg = gdd = 0.0; return 0.0; }
        const double l = 1.0 + m.LAMBDA * vd;
        if (vd < vt) { gmg = 2.0 * m.BETA * vd * l; gdd = m.BETA * (2.0 * vt - 2.0 * vd) * l + m.BETA * vd * (2.0 * vt - vd) * m.LAMBDA; return m.BETA * vd * (2.0 * vt - vd) * l; }
        gmg = 2.0 * m.BETA * vt * l; gdd = m.BETA * vt * vt * m.LAMBDA; return m.BETA * vt * vt * l;
      };
      double id, gm, gds;
      if (vds >= 0.0) { double a, b; id = f(vgs, vds, a, b); gm = a; gds = b; }
      else { double a, b; const double fr = f(vgd, -vds, a, b); id = -fr; gm = -a; gds = a + b; }
      vccs(j.di, j.si, j.g, j.si, gm); vccs(j.di, j.si, j.di, j.si, gds); isrc(j.di, j.si, id - gm * vgs - gds * vds);
      stampQ(j.qgs, j.g, j.si, 1, m.CGS, m.PB, 0.5, vgs, linF_);
      stampQ(j.qgd, j.g, j.di, 1, m.CGD, m.PB, 0.5, vgd, linF_);
    }
    // op-amp
    const size_t nu = (size_t)N_;
    for (auto& o : oa_) {
      const double vd = v(o.p) - v(o.n), t = std::tanh(o.A * vd * o.inv_vs), f0 = o.vs * t, gp = o.A * (1.0 - t * t);
      if (o.o >= 0) A_[(size_t)o.o * nu + (size_t)o.k] -= 1.0;
      const size_t r = (size_t)o.k * nu;
      if (o.o >= 0) A_[r + (size_t)o.o] += 1.0; else b_[(size_t)o.k] -= v(o.o);
      if (o.p >= 0) A_[r + (size_t)o.p] -= gp; else b_[(size_t)o.k] += gp * v(o.p);
      if (o.n >= 0) A_[r + (size_t)o.n] += gp; else b_[(size_t)o.k] -= gp * v(o.n);
      b_[(size_t)o.k] += f0 - gp * vd;
    }
  }

  void sampleIfLearning() {
    if (!learning_ || dc_) return;
    if ((learnCnt_++ % learnStride_) == 0) samples_.push_back(A_);
  }
  bool solveSparse() {
    double* a = A_.data(); double* b = b_.data(); double* xn = xn_.data(); double* invArr = spInv_.data();
    const size_t nu = (size_t)N_; bool ok = true;
    const int* sp_p = sp_p_.data(); const int* sp_q = sp_q_.data();
    const int* sp_lb = sp_lb_.data(); const int* sp_ub = sp_ub_.data();
    const int* sp_lrow = sp_lrow_.data(); const int* sp_ucol = sp_ucol_.data();
    for (size_t k = 0; k < nu && ok; ++k) {
      const size_t pr = (size_t)sp_p[k], pc = (size_t)sp_q[k];
      const double* rk = a + pr * nu;
      const double piv = rk[pc];
      if (!(std::fabs(piv) > 1e-300)) { ok = false; break; }
      const double inv = 1.0 / piv; invArr[k] = inv; const double bk = b[pr];
      const int* dj = sp_ucol + sp_ub[k]; const int nu_k = sp_ub[k + 1] - sp_ub[k];
      for (int r = sp_lb[k]; r < sp_lb[k + 1]; ++r) {
        const size_t ri = (size_t)sp_lrow[r]; double* rr = a + ri * nu;
        const double l = rr[pc] * inv; rr[pc] = l;
        if (!(std::fabs(l) < 1e8)) { ok = false; break; }
        for (int u = 0; u < nu_k; ++u) { const size_t j = (size_t)dj[u]; rr[j] -= l * rk[j]; }
        b[ri] -= l * bk;
      }
    }
    if (ok) {
      for (size_t k = nu; k-- > 0;) {
        const size_t pr = (size_t)sp_p[k], pc = (size_t)sp_q[k];
        const double* rk = a + pr * nu; double s = b[pr];
        for (int u = sp_ub[k]; u < sp_ub[k + 1]; ++u) { const size_t j = (size_t)sp_ucol[u]; s -= rk[j] * xn[j]; }
        const double xv = s * invArr[k]; xn[pc] = xv;
        if (!std::isfinite(xv)) { ok = false; break; }
      }
    }
    if (ok) return true;
    ++fallbacks_;
    std::memcpy(a, A0_.data(), sizeof(double) * A_.size()); std::memcpy(b, b0_.data(), sizeof(double) * b_.size());
    stampDevices();
    dirty_ = true;
    return solve();
  }

 public:
  void learnBegin(int stride = 4) { learning_ = true; learnCnt_ = 0; learnStride_ = stride; useSparse_ = false; }
  void learnEnd() {
    learning_ = false;
    const size_t nu = (size_t)N_;
    std::vector<unsigned char> P(nu * nu, 0);
    mark_ = true; pat_.assign(nu * nu, 0);
    { const bool dcs = dc_; dc_ = false; buildBase(); std::memcpy(A_.data(), A0_.data(), sizeof(double) * A_.size());
      std::memcpy(b_.data(), b0_.data(), sizeof(double) * b_.size()); stampDevices(); dc_ = dcs; rebuild_ = true; }
    mark_ = false;
    for (size_t i = 0; i < P.size(); ++i) P[i] = (pat_[i] || std::fabs(A0_[i]) > 0.0) ? 1 : 0;
    for (auto& o : oa_) {
      if (o.o >= 0) { P[(size_t)o.o * nu + (size_t)o.k] = 1; P[(size_t)o.k * nu + (size_t)o.o] = 1; }
      if (o.p >= 0) P[(size_t)o.k * nu + (size_t)o.p] = 1;
      if (o.n >= 0) P[(size_t)o.k * nu + (size_t)o.n] = 1;
    }
    for (auto& s : samples_) for (size_t i = 0; i < P.size(); ++i) if (std::fabs(s[i]) > 0.0) P[i] = 1;
    std::vector<char> ra(nu, 1), ca(nu, 1);
    sp_p_.assign(nu, 0); sp_q_.assign(nu, 0); sp_lb_.assign(1, 0); sp_ub_.assign(1, 0); sp_lrow_.clear(); sp_ucol_.clear();
    std::vector<double> colmax(nu), minRatio(nu * nu);
    const size_t S = samples_.size();
    for (size_t k = 0; k < nu; ++k) {
      std::fill(minRatio.begin(), minRatio.end(), 1.0);
      for (size_t s = 0; s < S; ++s) {
        const double* M = samples_[s].data();
        for (size_t j = 0; j < nu; ++j) {
          if (!ca[j]) continue;
          double mx = 0.0;
          for (size_t i = 0; i < nu; ++i) if (ra[i]) mx = std::max(mx, std::fabs(M[i * nu + j]));
          colmax[j] = mx;
        }
        for (size_t i = 0; i < nu; ++i) {
          if (!ra[i]) continue;
          for (size_t j = 0; j < nu; ++j) {
            if (!ca[j] || !P[i * nu + j]) continue;
            const double r = colmax[j] > 0.0 ? std::fabs(M[i * nu + j]) / colmax[j] : 0.0;
            double& mr = minRatio[i * nu + j]; if (r < mr) mr = r;
          }
        }
      }
      std::vector<int> rc(nu, 0), cc(nu, 0);
      for (size_t i = 0; i < nu; ++i) if (ra[i]) for (size_t j = 0; j < nu; ++j) if (ca[j] && P[i * nu + j]) { ++rc[i]; ++cc[j]; }
      int bi = -1, bj = -1; long bcost = 0; double br = -1.0; bool bgood = false;
      for (size_t i = 0; i < nu; ++i) {
        if (!ra[i]) continue;
        for (size_t j = 0; j < nu; ++j) {
          if (!ca[j] || !P[i * nu + j]) continue;
          const double r = S ? minRatio[i * nu + j] : 1.0; const bool good = r >= kPivU; const long cost = (long)(rc[i] - 1) * (cc[j] - 1);
          bool take = false;
          if (bi < 0) take = true;
          else if (good && !bgood) take = true;
          else if (good == bgood) take = good ? (cost < bcost || (cost == bcost && r > br)) : (r > br);
          if (take) { bi = (int)i; bj = (int)j; bcost = cost; br = r; bgood = good; }
        }
      }
      if (!bgood) ++weakPivots_;
      sp_p_[k] = bi; sp_q_[k] = bj;
      const size_t biu = (size_t)bi, bju = (size_t)bj;
      for (size_t j = 0; j < nu; ++j) if (ca[j] && j != bju && P[biu * nu + j]) sp_ucol_.push_back((int)j);
      for (size_t i = 0; i < nu; ++i) if (ra[i] && i != biu && P[i * nu + bju]) {
        sp_lrow_.push_back((int)i);
        for (size_t j = 0; j < nu; ++j) if (ca[j] && j != bju && P[biu * nu + j]) P[i * nu + j] = 1;
        for (size_t s = 0; s < S; ++s) {
          double* M = samples_[s].data(); const double pv = M[biu * nu + bju];
          const double l = std::fabs(pv) > 0.0 ? M[i * nu + bju] / pv : 0.0;
          for (size_t j = 0; j < nu; ++j) if (ca[j] && j != bju) M[i * nu + j] -= l * M[biu * nu + j];
        }
      }
      sp_lb_.push_back((int)sp_lrow_.size()); sp_ub_.push_back((int)sp_ucol_.size());
      ra[biu] = 0; ca[bju] = 0;
    }
    samples_.clear(); samples_.shrink_to_fit();
    spPos_.clear(); for (size_t i = 0; i < nu * nu; ++i) if (P[i]) spPos_.push_back((int)i);
    spInv_.assign(nu, 0.0); dirty_ = true;
    flops_ = 0; for (size_t k = 0; k < nu; ++k) flops_ += (long)(sp_lb_[k + 1] - sp_lb_[k]) * (sp_ub_[k + 1] - sp_ub_[k] + 1);
    useSparse_ = true; rebuild_ = true;
  }
  long fallbacks() const { return fallbacks_; }
  long iters() const { return itTot_; }
  void setNewton(bool predictor, double tolScale) { pred_ = predictor; tolA_ = 1e-9 * tolScale; tolR_ = 1e-6 * tolScale; }
  void setLagCaps(int mask) { if (mask & 1) linB_ = 2; if (mask & 2) linD_ = 2; if (mask & 4) linF_ = 2; }
  void setLinJunctionCaps(int mask) { linB_ = (mask & 1) ? 1 : linB_; linD_ = (mask & 2) ? 1 : linD_; linF_ = (mask & 4) ? 1 : linF_; }
  void clearCounters() { fails_ = 0; fallbacks_ = 0; itTot_ = 0; subs_ = 0; }
  template <class Fn> void learnDrive(Fn setIn, double fs, double amp, double sec) {
    const int n = (int)(sec * fs);
    for (int i = 0; i < n; ++i) {
      const double t = (double)i / fs, a = amp * std::min(1.0, 2.0 * (double)i / (double)n);
      setIn(a * (0.7 * std::sin(6.283185307179586 * 997.0 * t) + 0.3 * std::sin(6.283185307179586 * 61.0 * t)));
      step();
    }
  }
  int weakPivots() const { return weakPivots_; }
  long luFlops() const { return flops_; }
  long learnSamples() const { return (long)samples_.size(); }
  static constexpr double kPivU = 0.01;

 private:
  int linB_ = 0, linD_ = 0, linF_ = 0; bool pred_ = false; double tolA_ = 1e-9, tolR_ = 1e-6; std::vector<double> xm1_; long itTot_ = 0; bool learning_ = false, useSparse_ = false, mark_ = false; long learnCnt_ = 0, fallbacks_ = 0, flops_ = 0; int learnStride_ = 4, weakPivots_ = 0;
  std::vector<std::vector<double>> samples_; std::vector<unsigned char> pat_;
  std::vector<int> sp_p_, sp_q_, sp_lb_, sp_ub_, sp_lrow_, sp_ucol_, spPos_; std::vector<double> Abk_, bbk_, spInv_; bool dirty_ = true;

  bool solve() {
    const size_t nu = (size_t)N_; double* a = A_.data(); double* b = b_.data();
    for (size_t k = 0; k < nu; ++k) {
      size_t pr = k; double mx = std::fabs(a[k * nu + k]);
      for (size_t i = k + 1; i < nu; ++i) { const double t = std::fabs(a[i * nu + k]); if (t > mx) { mx = t; pr = i; } }
      if (mx < 1e-300) return false;
      if (pr != k) { for (size_t j = k; j < nu; ++j) std::swap(a[k * nu + j], a[pr * nu + j]); std::swap(b[k], b[pr]); }
      const double inv = 1.0 / a[k * nu + k];
      const double* rk = a + k * nu;
      for (size_t i = k + 1; i < nu; ++i) {
        double* ri = a + i * nu; const double f = ri[k] * inv; if (!(std::fabs(f) > 0.0)) continue;
        for (size_t j = k + 1; j < nu; ++j) ri[j] -= f * rk[j];
        b[i] -= f * b[k];
      }
    }
    for (size_t i = nu; i-- > 0;) {
      double s = b[i]; const double* ri = a + i * nu;
      for (size_t j = i + 1; j < nu; ++j) s -= ri[j] * xn_[j];
      xn_[i] = s / ri[i];
    }
    return true;
  }

  bool newton(int maxIt) {
    if (rebuild_) buildBase();
    for (it_ = 1; it_ <= maxIt; ++it_) {
      if (useSparse_ && !dc_ && !dirty_) {
        const int* pi = spPos_.data(); const size_t np = spPos_.size();
        double* a = A_.data(); const double* a0 = A0_.data();
        for (size_t i = 0; i < np; ++i) { const size_t idx = (size_t)pi[i]; a[idx] = a0[idx]; }
      } else {
        std::memcpy(A_.data(), A0_.data(), sizeof(double) * A_.size()); dirty_ = !useSparse_ || dc_;
      }
      std::memcpy(b_.data(), b0_.data(), sizeof(double) * b_.size());
      MNA_T(0); lim_ = false; stampDevices(); MNA_T(1);
      sampleIfLearning();
      if (!(useSparse_ && !dc_ ? solveSparse() : solve())) return false;
      MNA_T(2);
      bool conv = true;
      const double* xn = xn_.data(); const double* x = x_.data();
      for (size_t i = 0; i < (size_t)N_; ++i) {
        const double vni = xn[i];
        if (!std::isfinite(vni)) return false;
        const double d = std::fabs(vni - x[i]);
        if (!(d <= tolA_ + tolR_ * std::fabs(vni))) conv = false;
      }
      std::swap(x_, xn_); MNA_T(3);
      if (conv && !lim_) return true;
    }
    return false;
  }

  int n_ = 0, N_ = 0, it_ = 0, fails_ = 0; double h_ = 1e-6, inv_h2_ = 2e6, gleak_ = 0.0; bool dc_ = false, rebuild_ = true, lim_ = false;
  std::vector<double> fv_, A_, A0_, b_, b0_, x_, xn_; std::vector<int> piv_;
  std::vector<Lin> lin_; std::vector<Cap> caps_; std::vector<Lin> sw_; std::vector<Src> src_;
  std::vector<Dio> dio_; std::vector<Bjt> bjt_; std::vector<Jf> jf_; std::vector<Oa> oa_;
};

}  // namespace mna
