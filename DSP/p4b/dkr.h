// dkr.h — DSP 4b: bộ giải DK rút gọn cổng phi tuyến (Schur) từ chính danh sách phần tử netlist, double, RT-safe sau build().
// Ý tưởng: phần tuyến tính (R, C hình thang, nguồn Norton, BJT/diode đã tuyến tính hoá quanh DC) gộp thành ma trận hằng; chỉ các cổng phi tuyến
// (junction BE của BJT, kênh JFET) được lặp Newton. Phương trình thiết bị = mna.h (Gummel-Poon ngspice, JFET level 1), không hằng fit nào.
//   x = M (Bz z + Bu u + b0 - Ni i);  vp = Sp x ;  vp = vp0 + Ki i(vp)  (Newton trên cổng);  z' = 2g.v_cap - z (trapezoid).
// Điểm DC lấy từ chính mna::Circuit dựng lại từ cùng danh sách phần tử (không dùng số do tay đo).
#pragma once
#include <cmath>
#include <cstdio>
#include <vector>
#include <algorithm>
#include <cstring>
#include "mna.h"

#ifndef DKR_EG
#define DKR_EG 1.0
#endif
namespace dkr {
using mna::kVt; using mna::kGmin; using mna::sexp;
constexpr int GND = -1;
constexpr int MD = 6;

// exp nhanh (khoảng giảm n·ln2 + Taylor bậc 12, sai số tương đối < 1e-14 trên [-700, 80])
inline double fexp(double x) {
  x = x < -700.0 ? -700.0 : (x > 80.0 ? 80.0 : x);
  const double n = std::nearbyint(x * 1.4426950408889634);
  const double r = (x - n * 6.93147180369123816490e-01) - n * 1.90821492927058770002e-10;
  double p = 1.0 / 479001600.0;
  p = p * r + 1.0 / 39916800.0; p = p * r + 1.0 / 3628800.0; p = p * r + 1.0 / 362880.0; p = p * r + 1.0 / 40320.0; p = p * r + 1.0 / 5040.0;
  p = p * r + 1.0 / 720.0; p = p * r + 1.0 / 120.0; p = p * r + 1.0 / 24.0; p = p * r + 1.0 / 6.0; p = p * r + 0.5; p = p * r + 1.0; p = p * r + 1.0;
  const long long bits = ((long long)n + 1023LL) << 52; double sc; std::memcpy(&sc, &bits, sizeof(sc));
  return p * sc;
}
struct BjtOut { double cc, cb, gmve, gmvc, gpve, gpvc; };
// hằng số suy ra từ card (tính một lần khi build): tránh chia/pow trong vòng Newton; phương trình = ngspice bjtload (mna.h stampDevices)
struct BjtK {
  double IS, ive, ivc, ISive, ISivc, ISE, ISEivn, ivn, ISC, ISCivcn, ivcn, iBF, iBR, ivaf, ivar, oik, oikr, nk, a[8], b[8]; bool hasISE, hasISC;
  void set(const mna::BjtCard& m) {
    IS = m.IS; ive = 1.0 / (m.NF * kVt); ivc = 1.0 / (m.NR * kVt); ISive = IS * ive; ISivc = IS * ivc;
    hasISE = m.ISE > 0; ISE = m.ISE; ivn = 1.0 / (m.NE * kVt); ISEivn = ISE * ivn;
    hasISC = m.ISC > 0; ISC = m.ISC; ivcn = 1.0 / (m.NC * kVt); ISCivcn = ISC * ivcn;
    iBF = 1.0 / m.BF; iBR = 1.0 / m.BR;
    ivaf = m.VAF > 0 ? 1.0 / m.VAF : 0.0; ivar = m.VAR > 0 ? 1.0 / m.VAR : 0.0;
    oik = m.IKF > 0 ? 1.0 / m.IKF : 0.0; oikr = m.IKR > 0 ? 1.0 / m.IKR : 0.0; nk = m.NK > 0 ? m.NK : 0.5;
    double c = 1.0; for (int k = 0; k < 8; ++k) { a[k] = c; b[k] = k * c; c *= (nk - k) / (k + 1.0); }   // (1+x)^nk = sum a_k x^k
  }
};
inline BjtOut bjtEvalK(const BjtK& k, double vbe, double vbc) {
  const double eb = fexp(vbe * k.ive), xc = vbc * k.ivc, ec = xc < -40.0 ? 0.0 : fexp(xc);
  const double cbe = k.IS * (eb - 1.0) + kGmin * vbe, gbe = k.ISive * eb + kGmin;
  const double cbc = k.IS * (ec - 1.0) + kGmin * vbc, gbc = k.ISivc * ec + kGmin;
  double cben = 0, gben = 0, cbcn = 0, gbcn = 0;
  if (k.hasISE) { const double t = fexp(vbe * k.ivn); cben = k.ISE * (t - 1.0); gben = k.ISEivn * t; }
  if (k.hasISC) { const double xn = vbc * k.ivcn; if (xn > -40.0) { const double t = fexp(xn); cbcn = k.ISC * (t - 1.0); gbcn = k.ISCivcn * t; } else cbcn = -k.ISC; }
  const double q1 = 1.0 / std::max(1e-3, 1.0 - k.ivaf * vbc - k.ivar * vbe);
  double qb, dqbdve, dqbdvc;
  if (k.oik == 0 && k.oikr == 0) { qb = q1; dqbdve = q1 * qb * k.ivar; dqbdvc = q1 * qb * k.ivaf; }
  else {
    const double q2 = k.oik * cbe + k.oikr * cbc, arg = std::max(0.0, 1.0 + 4.0 * q2), x = 4.0 * q2;
    double sq, dsq;
    if (arg == 0.0) { sq = 1.0; dsq = 0.0; }
    else if (x < 0.1 && x > -0.1) {   // chuỗi (1+x)^nk, 8 số hạng: sai số < 1e-9
      sq = (((((((k.a[7] * x + k.a[6]) * x + k.a[5]) * x + k.a[4]) * x + k.a[3]) * x + k.a[2]) * x + k.a[1]) * x + k.a[0]);
      dsq = 4.0 * ((((((k.b[7] * x + k.b[6]) * x + k.b[5]) * x + k.b[4]) * x + k.b[3]) * x + k.b[2]) * x + k.b[1]);
    } else { sq = std::exp(k.nk * std::log(arg)); dsq = 4.0 * k.nk * sq / arg; }
    qb = 0.5 * q1 * (1.0 + sq);
    dqbdve = q1 * (qb * k.ivar + 0.5 * dsq * k.oik * gbe);
    dqbdvc = q1 * (qb * k.ivaf + 0.5 * dsq * k.oikr * gbc);
  }
  const double iqb = 1.0 / qb, d = cbe - cbc;
  BjtOut o;
  o.cc = d * iqb - cbc * k.iBR - cbcn;
  o.cb = cbe * k.iBF + cben + cbc * k.iBR + cbcn;
  o.gmve = gbe * iqb - d * iqb * iqb * dqbdve;
  o.gmvc = -gbc * iqb - d * iqb * iqb * dqbdvc - gbc * k.iBR - gbcn;
  o.gpve = gbe * k.iBF + gben; o.gpvc = gbc * k.iBR + gbcn;
  return o;
}
inline BjtOut bjtEval(const mna::BjtCard& m, double vbe, double vbc) { BjtK k; k.set(m); return bjtEvalK(k, vbe, vbc); }
struct JfOut { double id, gm, gds; };
inline JfOut jfEval(const mna::JfetCard& m, double vgs, double vds) {   // = mna.h JFET level 1 (đảo D/S khi vds < 0)
  auto f = [&m](double vg, double vd, double& gmg, double& gdd) {
    const double vt = vg - m.VTO;
    if (vt <= 0) { gmg = gdd = 0; return 0.0; }
    const double l = 1.0 + m.LAMBDA * vd;
    if (vd < vt) { gmg = 2.0 * m.BETA * vd * l; gdd = m.BETA * (2.0 * vt - 2.0 * vd) * l + m.BETA * vd * (2.0 * vt - vd) * m.LAMBDA; return m.BETA * vd * (2.0 * vt - vd) * l; }
    gmg = 2.0 * m.BETA * vt * l; gdd = m.BETA * vt * vt * m.LAMBDA; return m.BETA * vt * vt * l;
  };
  JfOut o; double a, b;
  if (vds >= 0) { o.id = f(vgs, vds, a, b); o.gm = a; o.gds = b; }
  else { const double vgd = vgs - vds; const double fr = f(vgd, -vds, a, b); o.id = -fr; o.gm = -a; o.gds = a + b; }
  return o;
}

// ------------------------------------------------------------------ mô tả mạch (build-time)
struct Net {
  int n = 0; std::vector<double> fv; bool dropJcaps = false;   // dropJcaps: bỏ tụ tiếp giáp pF (kiểm bằng null trước khi dùng)
  struct Rr { int a, b; double g; }; struct Cc { int a, b; double c; };
  struct Qd { int c, b, e, p; mna::BjtCard m; bool lin; };
  struct Jd { int d, g, s; mna::JfetCard m; };
  struct Dd { int a, k; mna::DiodeCard m; };
  struct In { int a; double g; };
  std::vector<Rr> R_; std::vector<Cc> C_; std::vector<Qd> Q_; std::vector<Jd> J_; std::vector<Dd> D_; std::vector<In> U_;
  int node() { return n++; }
  int fixedNode(double v) { fv.push_back(v); return -1 - (int)fv.size(); }
  void R(int a, int b, double r) { R_.push_back({a, b, 1.0 / r}); }
  void C(int a, int b, double c) { C_.push_back({a, b, c}); }
  void Q(int c, int b, int e, const mna::BjtCard& m, int p, bool lin = false) { Q_.push_back({c, b, e, p, m, lin}); }
  void J(int d, int g, int s, const mna::JfetCard& m) {
    int di = d, si = s;
    if (m.RD > 0) { di = node(); R(d, di, m.RD); }
    if (m.RS > 0) { si = node(); R(s, si, m.RS); }
    J_.push_back({di, g, si, m});
  }
  void D(int a, int k, const mna::DiodeCard& m) { int ai = a; if (m.RS > 0) { ai = node(); R(a, ai, m.RS); } D_.push_back({ai, k, m}); }
  int input(int a, double rsrc) { U_.push_back({a, 1.0 / rsrc}); return (int)U_.size() - 1; }
  double vfix(int id) const { return id >= 0 ? 0.0 : (id == GND ? 0.0 : fv[(size_t)(-2 - id)]); }
  // DC: dựng lại cùng danh sách phần tử trong mna::Circuit (oracle-grade), nguồn vào = uDc
  bool dc(std::vector<double>& vdc, const std::vector<double>& uDc) const {
    mna::Circuit c; for (int i = 0; i < n; ++i) c.node(); for (double v : fv) c.fixedNode(v);
    for (auto& r : R_) c.R(r.a, r.b, 1.0 / r.g);
    for (auto& k : C_) c.C(k.a, k.b, k.c);
    for (auto& q : Q_) c.Q(q.c, q.b, q.e, q.m, q.p);
    for (auto& j : J_) { mna::JfetCard m = j.m; m.RD = m.RS = 0.0; c.J(j.d, j.g, j.s, m); }
    for (auto& d : D_) { mna::DiodeCard m = d.m; m.RS = 0.0; c.D(d.a, d.k, m); }
    std::vector<int> si; for (auto& u : U_) si.push_back(c.Vin(u.a, 1.0 / u.g));
    c.leak(1e12); c.finalize(1e-5);
    for (size_t k = 0; k < si.size(); ++k) c.setInput(si[k], k < uDc.size() ? uDc[k] : 0.0);
    const bool ok = c.dcop(); vdc.assign((size_t)n, 0.0); for (int i = 0; i < n; ++i) vdc[(size_t)i] = c.v(i);
    return ok;
  }
};

// ------------------------------------------------------------------ bộ giải chạy (RT)
struct Dev { int type = 0, pk = 0, ik = 0, p = 1; BjtK k{}; double nvt = 0; mna::JfetCard jf{}; double vcBE = 0; double dIS = 0; };   // type 0 BJT, 1 JFET, 2 diode
// Kích thước (NC tụ, NP cổng, NI dòng, NU vào, NO ra, ND thiết bị) là hằng biên dịch -> vòng lặp trải phẳng; build() báo false nếu mạch không khớp.
// ma trận thưa dạng CSR dựng lúc prep() (mẫu thưa biết sau khi build; chỉ giữ phần tử khác 0)
template <int R, int C> struct Sp {
  int rp[R + 1] = {0}; int ci[R * C + 1] = {0}; double va[R * C + 1] = {0}; int nr = 0;
  void add(const double* row) { int e = rp[nr]; for (int c = 0; c < C; ++c) if (std::fabs(row[c]) > 1e-15) { ci[e] = c; va[e] = row[c]; ++e; } rp[++nr] = e; }
  inline double dot(int r, const double* x) const { double s = 0; for (int e = rp[r]; e < rp[r + 1]; ++e) s += va[e] * x[ci[e]]; return s; }
};
template <int NC, int NP, int NI, int NU, int NO, int ND, int NN = NP>
struct RedT {
  static constexpr int nc = NC, np = NP, ni = NI, nu = NU, no = NO, nd = ND, nn = NN, nl = NP - NN;
  int portN[NN], portL[NP - NN + 1]; bool lagBC = true;
  int maxIt = 12; double tol = 1e-7; bool traceOn = false;
  alignas(16) double Pz[NP][NC], Pu[NP][NU], p0[NP], Ki[NP][NI];
  alignas(16) double Zz[NC][NC], Zu[NC][NU], Zi[NC][NI], z0[NC];
  alignas(16) double Oz[NO][NC], Ou[NO][NU], Oi[NO][NI], o0[NO];
  Dev dev[ND];
  double zdc[NC], vdc[NP], z[NC], v[NP], vm1[NP], i[NI]; long iters = 0, fails = 0;

  bool build(const Net& net, double h, const std::vector<double>& vd, const std::vector<int>& outs) {
    const int n = net.n; std::vector<double> A((size_t)n * n, 0.0), b0((size_t)n, 0.0);
    auto vf = [&](int id) { return net.vfix(id); };
    auto term = [&](int row, int col, double g) { if (row < 0) return; if (col >= 0) A[(size_t)row * n + col] += g; else b0[(size_t)row] -= g * vf(col); };
    auto vccs = [&](int a, int bb, int cp, int cn, double g) { term(a, cp, g); term(a, cn, -g); term(bb, cp, -g); term(bb, cn, g); };
    auto cond = [&](int a, int bb, double g) { vccs(a, bb, a, bb, g); };
    auto isrc = [&](int a, int bb, double I) { if (a >= 0) b0[(size_t)a] -= I; if (bb >= 0) b0[(size_t)bb] += I; };
    auto V = [&](int id) { return id >= 0 ? vd[(size_t)id] : vf(id); };
    for (int k = 0; k < n; ++k) A[(size_t)k * n + k] += 1e-12;
    for (auto& r : net.R_) cond(r.a, r.b, r.g);
    for (auto& u : net.U_) cond(u.a, GND, u.g);
    struct Cp { int a, b; double c; }; std::vector<Cp> caps; for (auto& k : net.C_) caps.push_back({k.a, k.b, k.c});
    int ndv = 0, npp = 0, nii = 0;
    struct Pt { int a, b, p; }; std::vector<Pt> ports; struct Cu { int a, b; }; std::vector<Cu> curs;
    for (auto& q : net.Q_) {
      const double vbe = q.p * (V(q.b) - V(q.e)), vbc = q.p * (V(q.b) - V(q.c));
      double c1, qq; mna::depl(vbe, q.m.CJE, q.m.VJE, q.m.MJE, qq, c1); if (c1 > 0 && !(net.dropJcaps && !q.lin)) caps.push_back({q.b, q.e, c1});
      mna::depl(vbc, q.m.CJC, q.m.VJC, q.m.MJC, qq, c1); if (c1 > 0 && !(net.dropJcaps && !q.lin)) caps.push_back({q.b, q.c, c1});
      const BjtOut o = bjtEval(q.m, vbe, vbc);
      if (q.lin) {   // tuyến tính hoá quanh DC (như stamp của mna.h)
        vccs(q.c, q.e, q.b, q.e, o.gmve); vccs(q.c, q.e, q.b, q.c, o.gmvc); isrc(q.c, q.e, q.p * (o.cc - o.gmve * vbe - o.gmvc * vbc));
        vccs(q.b, q.e, q.b, q.e, o.gpve); vccs(q.b, q.e, q.b, q.c, o.gpvc); isrc(q.b, q.e, q.p * (o.cb - o.gpve * vbe - o.gpvc * vbc));
      } else {
        if (ndv >= ND) return false;
        Dev& d = dev[ndv++]; d.type = 0; d.pk = npp; d.ik = nii; d.p = q.p; d.k.set(q.m); d.nvt = q.m.NF * kVt; d.vcBE = mna::vcritOf(q.m.NF * kVt, q.m.IS);
        ports.push_back({q.b, q.e, q.p}); ports.push_back({q.b, q.c, q.p}); curs.push_back({q.c, q.e}); curs.push_back({q.b, q.e}); npp += 2; nii += 2;
      }
    }
    for (auto& j : net.J_) {
      const double vgs = V(j.g) - V(j.s), vgd = V(j.g) - V(j.d); double c1, qq;
      mna::depl(vgs, j.m.CGS, j.m.PB, 0.5, qq, c1); if (c1 > 0) caps.push_back({j.g, j.s, c1});
      mna::depl(vgd, j.m.CGD, j.m.PB, 0.5, qq, c1); if (c1 > 0) caps.push_back({j.g, j.d, c1});
      if (ndv >= ND) return false;
      Dev& d = dev[ndv++]; d.type = 1; d.pk = npp; d.ik = nii; d.jf = j.m;
      ports.push_back({j.g, j.s, 1}); ports.push_back({j.d, j.s, 1}); curs.push_back({j.d, j.s}); npp += 2; nii += 1;
    }
    for (auto& dd : net.D_) {
      const double vd0 = V(dd.a) - V(dd.k); double c1, qq; mna::depl(vd0, dd.m.CJO, dd.m.VJ, dd.m.M, qq, c1); if (c1 > 0 && !net.dropJcaps) caps.push_back({dd.a, dd.k, c1});
      if (ndv >= ND) return false;
      Dev& d = dev[ndv++]; d.type = 2; d.pk = npp; d.ik = nii; d.nvt = dd.m.N * kVt; d.dIS = dd.m.IS; d.vcBE = mna::vcritOf(d.nvt, dd.m.IS);
      ports.push_back({dd.a, dd.k, 1}); curs.push_back({dd.a, dd.k}); npp += 1; nii += 1;
    }
    if ((int)caps.size() != NC || npp != NP || nii != NI || (int)net.U_.size() != NU || (int)outs.size() != NO || ndv != ND) return false;
    for (int k = 0; k < NC; ++k) cond(caps[(size_t)k].a, caps[(size_t)k].b, 2.0 * caps[(size_t)k].c / h);
    std::vector<double> M((size_t)n * n, 0.0), W = A; for (int k = 0; k < n; ++k) M[(size_t)k * n + k] = 1.0;
    for (int k = 0; k < n; ++k) {
      int pr = k; for (int r = k + 1; r < n; ++r) if (std::fabs(W[(size_t)r * n + k]) > std::fabs(W[(size_t)pr * n + k])) pr = r;
      if (std::fabs(W[(size_t)pr * n + k]) < 1e-300) return false;
      if (pr != k) for (int c = 0; c < n; ++c) { std::swap(W[(size_t)k * n + c], W[(size_t)pr * n + c]); std::swap(M[(size_t)k * n + c], M[(size_t)pr * n + c]); }
      const double inv = 1.0 / W[(size_t)k * n + k]; for (int c = 0; c < n; ++c) { W[(size_t)k * n + c] *= inv; M[(size_t)k * n + c] *= inv; }
      for (int r = 0; r < n; ++r) if (r != k) { const double f = W[(size_t)r * n + k]; if (f != 0.0) for (int c = 0; c < n; ++c) { W[(size_t)r * n + c] -= f * W[(size_t)k * n + c]; M[(size_t)r * n + c] -= f * M[(size_t)k * n + c]; } }
    }
    std::vector<double> Mz((size_t)n * NC, 0.0), Mu((size_t)n * NU, 0.0), m0((size_t)n, 0.0), Mi((size_t)n * NI, 0.0);
    for (int r = 0; r < n; ++r) {
      for (int k = 0; k < NC; ++k) { double s = 0; const auto& c = caps[(size_t)k]; if (c.a >= 0) s += M[(size_t)r * n + c.a]; if (c.b >= 0) s -= M[(size_t)r * n + c.b]; Mz[(size_t)r * NC + k] = s; }
      for (int k = 0; k < NU; ++k) Mu[(size_t)r * NU + k] = M[(size_t)r * n + net.U_[(size_t)k].a] * net.U_[(size_t)k].g;
      { double s = 0; for (int c = 0; c < n; ++c) s += M[(size_t)r * n + c] * b0[(size_t)c]; m0[(size_t)r] = s; }
      for (int k = 0; k < NI; ++k) { double s = 0; const auto& c = curs[(size_t)k]; if (c.a >= 0) s -= M[(size_t)r * n + c.a]; if (c.b >= 0) s += M[(size_t)r * n + c.b]; Mi[(size_t)r * NI + k] = s; }
    }
    auto rowOf = [&](int a, int bb, double sgn, const std::vector<double>& Mx, int cols, double* out) {
      for (int c = 0; c < cols; ++c) { double s = 0; if (a >= 0) s += Mx[(size_t)a * cols + c]; if (bb >= 0) s -= Mx[(size_t)bb * cols + c]; out[c] = sgn * s; } };
    auto offs = [&](int a, int bb, double sgn) { double s = 0; if (a >= 0) s += m0[(size_t)a]; else s += vf(a); if (bb >= 0) s -= m0[(size_t)bb]; else s -= vf(bb); return sgn * s; };
    double tmp[64];
    for (int k = 0; k < NP; ++k) {
      const auto& pt = ports[(size_t)k];
      rowOf(pt.a, pt.b, pt.p, Mz, NC, tmp); for (int c = 0; c < NC; ++c) Pz[k][c] = tmp[c];
      rowOf(pt.a, pt.b, pt.p, Mu, NU, tmp); for (int c = 0; c < NU; ++c) Pu[k][c] = tmp[c];
      rowOf(pt.a, pt.b, pt.p, Mi, NI, tmp); for (int c = 0; c < NI; ++c) Ki[k][c] = tmp[c];
      p0[k] = offs(pt.a, pt.b, pt.p);
    }
    for (int k = 0; k < NC; ++k) {
      const auto& cp = caps[(size_t)k]; const double g2 = 4.0 * cp.c / h;   // z' = 2g v - z, g = 2C/h
      rowOf(cp.a, cp.b, 1.0, Mz, NC, tmp); for (int c = 0; c < NC; ++c) Zz[k][c] = g2 * tmp[c] - (c == k ? 1.0 : 0.0);
      rowOf(cp.a, cp.b, 1.0, Mu, NU, tmp); for (int c = 0; c < NU; ++c) Zu[k][c] = g2 * tmp[c];
      rowOf(cp.a, cp.b, 1.0, Mi, NI, tmp); for (int c = 0; c < NI; ++c) Zi[k][c] = g2 * tmp[c];
      z0[k] = g2 * offs(cp.a, cp.b, 1.0);
      zdc[k] = 2.0 * cp.c / h * (V(cp.a) - V(cp.b));
    }
    for (int k = 0; k < NO; ++k) {
      const int o = outs[(size_t)k];
      rowOf(o, GND, 1.0, Mz, NC, tmp); for (int c = 0; c < NC; ++c) Oz[k][c] = tmp[c];
      rowOf(o, GND, 1.0, Mu, NU, tmp); for (int c = 0; c < NU; ++c) Ou[k][c] = tmp[c];
      rowOf(o, GND, 1.0, Mi, NI, tmp); for (int c = 0; c < NI; ++c) Oi[k][c] = tmp[c];
      o0[k] = m0[(size_t)o];
    }
    for (int k = 0; k < NP; ++k) { const auto& pt = ports[(size_t)k]; vdc[k] = pt.p * (V(pt.a) - V(pt.b)); }
    { int a = 0, l = 0; std::vector<char> isL((size_t)NP, 0);
      if (NN < NP) for (int d = 0; d < ND; ++d) if (dev[d].type == 0) isL[(size_t)dev[d].pk + 1] = 1;   // cổng BC: cố định theo mẫu trước
      for (int k = 0; k < NP; ++k) { if (isL[(size_t)k]) { if (l < NP - NN) portL[l++] = k; else return false; } else { if (a < NN) portN[a++] = k; else return false; } }
      if (a != NN || l != NP - NN) return false; }
    reset();
    return true;
  }
  void reset() { prepped_ = false; std::memcpy(z, zdc, sizeof(z)); std::memcpy(v, vdc, sizeof(v)); std::memcpy(vm1, vdc, sizeof(vm1)); for (int k = 0; k < NI; ++k) i[k] = 0; evalAll(v, i, nullptr); }

  inline void evalAll(const double* vv, double* ii, double (*jac)[4]) const {
    for (int d = 0; d < ND; ++d) {
      const Dev& dv = dev[d];
      if (dv.type == 0) {
        const BjtOut o = bjtEvalK(dv.k, vv[dv.pk], vv[dv.pk + 1]);
        ii[dv.ik] = dv.p * o.cc; ii[dv.ik + 1] = dv.p * o.cb;
        if (jac) { jac[d][0] = dv.p * o.gmve; jac[d][1] = dv.p * o.gmvc; jac[d][2] = dv.p * o.gpve; jac[d][3] = dv.p * o.gpvc; }
      } else if (dv.type == 2) {
        const double vd = vv[dv.pk]; const double e = vd > -37.0 * dv.nvt ? fexp(vd / dv.nvt) : 0.0;
        ii[dv.ik] = dv.dIS * (e - 1.0) + kGmin * vd; if (jac) jac[d][0] = dv.dIS / dv.nvt * e + kGmin;
      } else {
        const JfOut o = jfEval(dv.jf, vv[dv.pk], vv[dv.pk + 1]);
        ii[dv.ik] = o.id; if (jac) { jac[d][0] = o.gm; jac[d][1] = o.gds; }
      }
    }
  }

  // gom sẵn các hàng/cột Newton để vòng lặp không có chỉ số gián tiếp (build() gọi prep())
  double KiN[NN][NI], KiL[(NP - NN) > 0 ? (NP - NN) : 1][NI]; int colDev[NN], colWh[NN];
  static constexpr int NL1 = (NP - NN) > 0 ? (NP - NN) : 1;
  Sp<NN, NC + NU> spPN; Sp<NL1, NC + NU> spPL; Sp<NC, NC + NU + NI> spZ; Sp<NO, NC + NU + NI> spO; Sp<NN, NI> spKN; Sp<NL1, NI> spKL;
  void prepSp() {
    double row[NC + NU + NI];
    spPN = {}; spPL = {}; spZ = {}; spO = {}; spKN = {}; spKL = {};
    for (int a = 0; a < NN; ++a) { const int k = portN[a]; for (int c = 0; c < NC; ++c) row[c] = Pz[k][c]; for (int c = 0; c < NU; ++c) row[NC + c] = Pu[k][c]; spPN.add(row); spKN.add(Ki[k]); }
    for (int l = 0; l < NP - NN; ++l) { const int k = portL[l]; for (int c = 0; c < NC; ++c) row[c] = Pz[k][c]; for (int c = 0; c < NU; ++c) row[NC + c] = Pu[k][c]; spPL.add(row); spKL.add(Ki[k]); }
    for (int k = 0; k < NC; ++k) { for (int c = 0; c < NC; ++c) row[c] = Zz[k][c]; for (int c = 0; c < NU; ++c) row[NC + c] = Zu[k][c]; for (int c = 0; c < NI; ++c) row[NC + NU + c] = Zi[k][c]; spZ.add(row); }
    for (int k = 0; k < NO; ++k) { for (int c = 0; c < NC; ++c) row[c] = Oz[k][c]; for (int c = 0; c < NU; ++c) row[NC + c] = Ou[k][c]; for (int c = 0; c < NI; ++c) row[NC + NU + c] = Oi[k][c]; spO.add(row); }
  }
  void prep() {
    prepSp();
    for (int a = 0; a < NN; ++a) { for (int c = 0; c < NI; ++c) KiN[a][c] = Ki[portN[a]][c];
      colDev[a] = -1; colWh[a] = 0;
      for (int d = 0; d < ND; ++d) { if (dev[d].pk == portN[a]) { colDev[a] = d; colWh[a] = 0; } else if (dev[d].type != 2 && dev[d].pk + 1 == portN[a]) { colDev[a] = d; colWh[a] = 1; } } }
    for (int l = 0; l < NP - NN; ++l) for (int c = 0; c < NI; ++c) KiL[l][c] = Ki[portL[l]][c];
  }
  inline void step(const double* u, double* y) {
    if (!prepped_) { prep(); prepped_ = true; }
    double pN[NN]; double pL[(NP - NN) > 0 ? (NP - NN) : 1];
    double xz[NC + NU + NI]; for (int c = 0; c < NC; ++c) xz[c] = z[c]; for (int c = 0; c < NU; ++c) xz[NC + c] = u[c];
    for (int a = 0; a < NN; ++a) pN[a] = p0[portN[a]] + spPN.dot(a, xz);
    for (int l = 0; l < NP - NN; ++l) pL[l] = p0[portL[l]] + spPL.dot(l, xz);
    double tmp[NP]; for (int k = 0; k < NP; ++k) tmp[k] = v[k]; double vsv[NP], vm1sv[NP]; for (int k = 0; k < NP; ++k) { vsv[k] = v[k]; vm1sv[k] = vm1[k]; } for (int a = 0; a < NN; ++a) { const int k = portN[a]; v[k] = v[k] + DKR_EG * (v[k] - vm1[k]); } for (int k = 0; k < NP; ++k) vm1[k] = tmp[k];   // dự báo tuyến tính (hệ số DKR_EG: 1 = ngoại suy đầy đủ)   // dự báo tuyến tính
    double jac[ND][4];
    int it = 0; bool ok = false; double dI[NI]; double alpha = 1.0; int mi = maxIt; bool retry = false;
  again:
    for (; it < mi; ++it) {
      evalAll(v, i, jac);
      double Jr[NN][NN], r[NN];
      for (int a = 0; a < NN; ++a) r[a] = pN[a] + spKN.dot(a, i) - v[portN[a]];
      for (int col = 0; col < NN; ++col) {
        const Dev& dv = dev[colDev[col]]; const double* J = jac[colDev[col]];
        if (dv.type == 0) { const double g0 = colWh[col] == 0 ? J[0] : J[1], g1 = colWh[col] == 0 ? J[2] : J[3]; for (int a = 0; a < NN; ++a) Jr[a][col] = (a == col ? 1.0 : 0.0) - (KiN[a][dv.ik] * g0 + KiN[a][dv.ik + 1] * g1); }
        else { const double g0 = colWh[col] == 0 ? J[0] : J[1]; for (int a = 0; a < NN; ++a) Jr[a][col] = (a == col ? 1.0 : 0.0) - KiN[a][dv.ik] * g0; }
      }
      for (int k = 0; k < NN; ++k) {
        const double inv = 1.0 / Jr[k][k];
        for (int q = k + 1; q < NN; ++q) { const double f = Jr[q][k] * inv; for (int c = k + 1; c < NN; ++c) Jr[q][c] -= f * Jr[k][c]; r[q] -= f * r[k]; }
      }
      for (int k = NN - 1; k >= 0; --k) { double s = r[k]; for (int c = k + 1; c < NN; ++c) s -= Jr[k][c] * r[c]; r[k] = s / Jr[k][k]; }
      double mx = 0;
      for (int a = 0; a < NN; ++a) {
        const int pa = portN[a]; double vn = v[pa] + alpha * r[a];
        const Dev& dv = dev[colDev[a]]; if (dv.type != 1) { bool lim = false; vn = mna::pnjlim(vn, v[pa], dv.nvt, dv.vcBE, lim); }
        const double dvv = vn - v[pa]; { const double ad = std::fabs(dvv); if (!(ad <= mx)) mx = ad; } v[pa] = vn;   // NaN làm mx = NaN -> không hội tụ
        const double* J = jac[colDev[a]];   // i += J.dv (để khỏi eval lại điểm cuối)
        if (dv.type == 0) { i[dv.ik] += J[0] * dvv; i[dv.ik + 1] += J[2] * dvv; }
        else if (colWh[a] == 0) i[dv.ik] += J[0] * dvv; else i[dv.ik] += J[1] * dvv;
      }
#ifdef DKR_TRACE
      if (traceOn) std::printf("  it %d mx %.3g\n", it, mx);
#endif
      if (mx < tol) { ok = true; ++it; break; }
    }
    iters += it;
    if (!ok && !retry) {   // không hội tụ: chạy lại từ điểm trước với bước giảm chấn (hiếm; không ảnh hưởng đường nhanh)
      retry = true; alpha = 0.5; mi = 200; it = 0; for (int k = 0; k < NP; ++k) { v[k] = vsv[k]; }
      goto again;
    }
    if (!ok) ++fails;
    // dòng tại điểm cuối: tuyến tính hoá từ lần eval cuối (sai số bậc hai < tol^2), không eval lại
    if (!ok) evalAll(v, i, nullptr);
    for (int l = 0; l < NP - NN; ++l) v[portL[l]] = pL[l] + spKL.dot(l, i);
    for (int c = 0; c < NI; ++c) xz[NC + NU + c] = i[c];
    for (int k = 0; k < NO; ++k) y[k] = o0[k] + spO.dot(k, xz);
    double zn[NC];
    for (int k = 0; k < NC; ++k) zn[k] = z0[k] + spZ.dot(k, xz);
    std::memcpy(z, zn, sizeof(zn));
  }
  bool prepped_ = false; double vlast_[NP];
  // trạng thái dùng chung giữa hai biến thể (NN khác nhau) của cùng mạch
  template <class O> void copyStateFrom(const O& o) { std::memcpy(z, o.z, sizeof(z)); std::memcpy(v, o.v, sizeof(v)); std::memcpy(vm1, o.vm1, sizeof(vm1)); }
  // đường nhanh (cổng BC trễ 1 mẫu) chỉ hợp lệ khi BC phân cực ngược và đổi chậm giữa hai mẫu (hiệu ứng Early ~ dvbc/VAF)
  bool lagOk(const double* vOld, double lim, double dLim) const { for (int l = 0; l < NP - NN; ++l) { const int k = portL[l]; if (!(v[k] < lim) || !(std::fabs(v[k] - vOld[k]) < dLim)) return false; } return true; }
  double maxLagPort() const { double m = -1e30; for (int l = 0; l < NP - NN; ++l) m = std::max(m, v[portL[l]]); return m; }
};
}  // namespace dkr
