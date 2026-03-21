#include "stdlib.hpp"

std::string getBuiltinPreamble() {
    return R"DELANG_STDLIB(
        // ============================================================
        //  DeLang Built-in Standard Library
        //  Auto-injected — do not edit this section manually.
        //  Modules: math, vec2, vec3, physics2d, time, rng, fileio
        // ============================================================

        #include <iostream>
        #include <string>
        #include <cstdint>
        #include <vector>
        #include <cmath>
        #include <algorithm>
        #include <functional>
        #include <cstdlib>
        #include <ctime>
        #include <fstream>
        #include <sstream>
        #include <unistd.h>

        // ============================================================
        //  math
        // ============================================================

        static long double de_pi()      { return 3.14159265358979323846L; }
        static long double de_tau()     { return 6.28318530717958647692L; }
        static long double de_e_val()   { return 2.71828182845904523536L; }
        static long double de_phi()     { return 1.61803398874989484820L; }
        static long double de_sqrt2()   { return 1.41421356237309504880L; }
        static long double de_deg2rad() { return 0.01745329251994329576L; }
        static long double de_rad2deg() { return 57.2957795130823208767L; }

        static long double de_abso(long double x)              { return x < 0.0L ? x * -1.0L : x; }
        static int32_t     de_sign(long double x)              { return x > 0.0L ? 1 : (x < 0.0L ? -1 : 0); }
        static long double de_min(long double x, long double y){ return x < y ? x : y; }
        static long double de_max(long double x, long double y){ return x > y ? x : y; }

        static long double de_clamp(long double v, long double lo, long double hi) {
            if (v < lo) return lo;
            if (v > hi) return hi;
            return v;
        }

        static long double de_lerp(long double a, long double b, long double t) { return a + t * (b - a); }

        static long double de_smoothstep(long double lo, long double hi, long double x) {
            long double t = de_clamp((x - lo) / (hi - lo), 0.0L, 1.0L);
            return t * t * (3.0L - 2.0L * t);
        }

        static long double de_smootherstep(long double lo, long double hi, long double x) {
            long double t = de_clamp((x - lo) / (hi - lo), 0.0L, 1.0L);
            return t * t * t * (t * (t * 6.0L - 15.0L) + 10.0L);
        }

        static long double de_step(long double edge, long double x) { return x < edge ? 0.0L : 1.0L; }

        static long double de_remap(long double val, long double in_lo, long double in_hi,
                                     long double out_lo, long double out_hi) {
            return out_lo + (val - in_lo) * (out_hi - out_lo) / (in_hi - in_lo);
        }

        static long double de_fmod_manual(long double x, long double y) {
            if (y == 0.0L) return 0.0L;
            int32_t turns = (int32_t)(x / y);
            return x - (turns * y);
        }

        static long double de_wrap(long double val, long double lo, long double hi) {
            long double range = hi - lo;
            if (range <= 0.0L) return lo;
            long double vv = val - lo;
            long double ff = (long double)de_fmod_manual(vv, range);
            return ff < 0.0L ? ff + range + lo : ff + lo;
        }

        static int32_t de_floor(long double x) {
            int32_t res = (int32_t)x;
            if (x < 0.0L && x != (long double)res) return res - 1;
            return res;
        }

        static int32_t de_ceil(long double x) {
            int32_t res = (int32_t)x;
            if (x > 0.0L && x != (long double)res) return res + 1;
            return res;
        }

        static int32_t de_round(long double x)  { return de_floor(x + 0.5L); }
        static long double de_fract(long double x) { return x - (long double)de_floor(x); }

        static long double de_sqrt(long double x) {
            if (x < 0.0L)  return -1.0L;
            if (x == 0.0L) return 0.0L;
            long double res = x / 2.0L;
            for (int k = 0; k < 16; k++) res = (res + x / res) / 2.0L;
            return res;
        }

        static long double de_cbrt(long double x) {
            if (x == 0.0L) return 0.0L;
            bool neg = false;
            long double ax = x;
            if (ax < 0.0L) { ax = -ax; neg = true; }
            long double res = ax / 3.0L;
            for (int k = 0; k < 20; k++) {
                long double r3 = res * res * res;
                res = res - (r3 - ax) / (3.0L * res * res);
            }
            return neg ? -res : res;
        }

        static long double de_hypot(long double x, long double y) { return de_sqrt(x*x + y*y); }

        static long double de_fact_ld(int32_t n) {
            long double res = 1.0L;
            for (int k = 2; k <= n; k++) res *= k;
            return res;
        }

        static long double de_exp(long double x) {
            long double res = 1.0L, term = 1.0L;
            for (int k = 1; k <= 20; k++) { term *= x / k; res += term; }
            return res;
        }

        static long double de_log(long double x) {
            if (x <= 0.0L) return -1.0L;
            long double y = (x - 1.0L) / (x + 1.0L);
            long double y2 = y * y, res = 0.0L, term = y;
            for (int k = 0; k < 24; k++) {
                res += term / (2.0L * k + 1.0L);
                term *= y2;
            }
            return 2.0L * res;
        }

        static long double de_log2(long double x)              { return de_log(x) / 0.69314718055994530941L; }
        static long double de_log10(long double x)             { return de_log(x) / 2.30258509299404568401L; }
        static long double de_logb(long double x, long double b){ return de_log(x) / de_log(b); }

        static long double de_pow(long double base, long double ex) {
            if (base == 0.0L) return 0.0L;
            if (ex   == 0.0L) return 1.0L;
            int32_t iex = (int32_t)ex;
            if ((long double)iex == ex) {
                long double res = 1.0L;
                int32_t ae = iex < 0 ? -iex : iex;
                for (int k = 0; k < ae; k++) res *= base;
                return iex < 0 ? 1.0L / res : res;
            }
            return de_exp(ex * de_log(base));
        }

        static bool    de_is_pow2(int32_t n) { return n > 0 && (n & (n - 1)) == 0; }
        static int32_t de_next_pow2(int32_t n) {
            if (n <= 1) return 1;
            int32_t v = n - 1;
            v |= v >> 1; v |= v >> 2; v |= v >> 4; v |= v >> 8; v |= v >> 16;
            return v + 1;
        }

        static int32_t de_iabs(int32_t x)                      { return x < 0 ? -x : x; }
        static int32_t de_iclamp(int32_t v, int32_t lo, int32_t hi) {
            if (v < lo) return lo; if (v > hi) return hi; return v;
        }
        static int32_t de_imin(int32_t x, int32_t y) { return x < y ? x : y; }
        static int32_t de_imax(int32_t x, int32_t y) { return x > y ? x : y; }

        static long double de_cos(long double x) {
            long double rx = de_fmod_manual(x, de_tau());
            long double res = 1.0L, term = 1.0L, x2 = rx * rx;
            for (int k = 1; k <= 12; k++) {
                long double n = k * 2.0L;
                term *= -1.0L * x2 / (n * (n - 1.0L));
                res  += term;
            }
            return res;
        }

        static long double de_sin(long double x) {
            long double rx = de_fmod_manual(x, de_tau());
            long double res = rx, term = rx, x2 = rx * rx;
            for (int k = 1; k <= 12; k++) {
                long double n = k * 2.0L + 1.0L;
                term *= -1.0L * x2 / (n * (n - 1.0L));
                res  += term;
            }
            return res;
        }

        static long double de_tan(long double x) {
            long double c = de_cos(x);
            return de_abso(c) < 1e-7L ? 0.0L : de_sin(x) / c;
        }

        static long double de_atan(long double x) {
            bool neg = false, recip = false;
            long double ax = x;
            if (ax < 0.0L) { ax = -ax; neg = true; }
            if (ax > 1.0L) { ax = 1.0L / ax; recip = true; }
            long double res = ax, term = ax, x2 = ax * ax;
            for (int k = 1; k <= 18; k++) {
                term *= -1.0L * x2;
                res  += term / (2.0L * k + 1.0L);
            }
            if (recip) res = 1.5707963267948966L - res;
            return neg ? -res : res;
        }

        static long double de_atan2(long double y, long double x) {
            if (x > 0.0L)  return de_atan(y / x);
            if (x < 0.0L)  return y >= 0.0L ? de_atan(y/x) + de_pi() : de_atan(y/x) - de_pi();
            if (y > 0.0L)  return  1.5707963267948966L;
            if (y < 0.0L)  return -1.5707963267948966L;
            return 0.0L;
        }

        static long double de_asin(long double x) {
            long double cx = de_clamp(x, -1.0L, 1.0L);
            return de_atan(cx / de_sqrt(1.0L - cx*cx));
        }

        static long double de_acos(long double x) { return 1.5707963267948966L - de_asin(x); }

        static long double de_to_rad(long double deg) { return deg * de_deg2rad(); }
        static long double de_to_deg(long double rad) { return rad * de_rad2deg(); }

        static long double de_angle_diff(long double from, long double to) {
            long double dd = de_fmod_manual(to - from, de_tau());
            if (dd >  de_pi()) dd -= de_tau();
            if (dd < -de_pi()) dd += de_tau();
            return dd;
        }

        static long double de_angle_move(long double from, long double to, long double step) {
            long double dd = de_angle_diff(from, to);
            if (de_abso(dd) <= step) return to;
            return dd > 0.0L ? from + step : from - step;
        }

        static bool de_nearly_eq(long double a, long double b, long double eps) { return de_abso(a - b) <= eps; }
        static bool de_nearly_zero(long double x, long double eps) { return de_abso(x) <= eps; }

        // DeLang-callable wrappers (match .de function names exactly).
        // inline (not static) so these definitions win over any std:: names
        // pulled in by user raw{} blocks that re-include <cmath> etc.
        inline long double pi()       { return de_pi(); }
        inline long double tau()      { return de_tau(); }
        inline long double e()        { return de_e_val(); }
        inline long double phi()      { return de_phi(); }
        inline long double sqrt2()    { return de_sqrt2(); }
        inline long double deg2rad()  { return de_deg2rad(); }
        inline long double rad2deg()  { return de_rad2deg(); }

        inline long double abso(long double x)                        { return de_abso(x); }
        inline int32_t     sign(long double x)                        { return de_sign(x); }
        inline long double min(long double x, long double y)          { return de_min(x, y); }
        inline long double max(long double x, long double y)          { return de_max(x, y); }
        inline long double clamp(long double v, long double lo, long double hi) { return de_clamp(v, lo, hi); }
        inline long double lerp(long double a, long double b, long double t)    { return de_lerp(a, b, t); }
        inline long double smoothstep(long double lo, long double hi, long double x) { return de_smoothstep(lo, hi, x); }
        inline long double smootherstep(long double lo, long double hi, long double x) { return de_smootherstep(lo, hi, x); }
        inline long double step(long double edge, long double x)      { return de_step(edge, x); }
        inline long double remap(long double v, long double il, long double ih, long double ol, long double oh) { return de_remap(v,il,ih,ol,oh); }
        inline long double wrap(long double v, long double lo, long double hi) { return de_wrap(v, lo, hi); }
        inline long double fmod_manual(long double x, long double y)  { return de_fmod_manual(x, y); }
        inline int32_t     floor(long double x)                        { return de_floor(x); }
        inline int32_t     ceil(long double x)                         { return de_ceil(x); }
        inline int32_t     round(long double x)                        { return de_round(x); }
        inline long double fract(long double x)                        { return de_fract(x); }
        inline long double sqrt(long double x)                         { return de_sqrt(x); }
        inline long double cbrt(long double x)                         { return de_cbrt(x); }
        inline long double hypot(long double x, long double y)         { return de_hypot(x, y); }
        inline long double fact(int32_t n)                             { return de_fact_ld(n); }
        inline long double exp(long double x)                          { return de_exp(x); }
        inline long double log(long double x)                          { return de_log(x); }
        inline long double log2(long double x)                         { return de_log2(x); }
        inline long double log10(long double x)                        { return de_log10(x); }
        inline long double logb(long double x, long double b)          { return de_logb(x, b); }
        inline long double pow(long double base, long double ex)       { return de_pow(base, ex); }
        inline bool        is_pow2(int32_t n)                          { return de_is_pow2(n); }
        inline int32_t     next_pow2(int32_t n)                        { return de_next_pow2(n); }
        inline int32_t     iabs(int32_t x)                             { return de_iabs(x); }
        inline int32_t     iclamp(int32_t v, int32_t lo, int32_t hi)  { return de_iclamp(v, lo, hi); }
        inline int32_t     imin(int32_t x, int32_t y)                  { return de_imin(x, y); }
        inline int32_t     imax(int32_t x, int32_t y)                  { return de_imax(x, y); }
        inline long double cos(long double x)                          { return de_cos(x); }
        inline long double sin(long double x)                          { return de_sin(x); }
        inline long double tan(long double x)                          { return de_tan(x); }
        inline long double atan(long double x)                         { return de_atan(x); }
        inline long double atan2(long double y, long double x)         { return de_atan2(y, x); }
        inline long double asin(long double x)                         { return de_asin(x); }
        inline long double acos(long double x)                         { return de_acos(x); }
        inline long double to_rad(long double deg)                     { return de_to_rad(deg); }
        inline long double to_deg(long double rad)                     { return de_to_deg(rad); }
        inline long double angle_diff(long double from, long double to){ return de_angle_diff(from, to); }
        inline long double angle_move(long double from, long double to, long double s) { return de_angle_move(from, to, s); }
        inline bool        nearly_eq(long double a, long double b, long double eps)   { return de_nearly_eq(a, b, eps); }
        inline bool        nearly_zero(long double x, long double eps)                 { return de_nearly_zero(x, eps); }

        // ============================================================
        //  vec2
        // ============================================================

        struct Vec2 { long double x; long double y; };

        static Vec2 v2(long double x, long double y) { return {x, y}; }
        static Vec2 v2_zero()  { return v2(0.0L,  0.0L); }
        static Vec2 v2_one()   { return v2(1.0L,  1.0L); }
        static Vec2 v2_up()    { return v2(0.0L,  1.0L); }
        static Vec2 v2_down()  { return v2(0.0L, -1.0L); }
        static Vec2 v2_right() { return v2(1.0L,  0.0L); }
        static Vec2 v2_left()  { return v2(-1.0L, 0.0L); }
        static Vec2 v2_from_angle(long double a) { return v2(de_cos(a), de_sin(a)); }

        static Vec2 v2_add(Vec2 a, Vec2 b)  { return v2(a.x+b.x, a.y+b.y); }
        static Vec2 v2_sub(Vec2 a, Vec2 b)  { return v2(a.x-b.x, a.y-b.y); }
        static Vec2 v2_mul(Vec2 a, long double s) { return v2(a.x*s, a.y*s); }
        static Vec2 v2_div(Vec2 a, long double s) { return v2(a.x/s, a.y/s); }
        static Vec2 v2_neg(Vec2 a)          { return v2(-a.x, -a.y); }
        static Vec2 v2_scale(Vec2 a, Vec2 b){ return v2(a.x*b.x, a.y*b.y); }

        static long double v2_len_sq(Vec2 a)       { return a.x*a.x + a.y*a.y; }
        static long double v2_len(Vec2 a)          { return de_sqrt(v2_len_sq(a)); }
        static long double v2_dist_sq(Vec2 a, Vec2 b) { long double dx=a.x-b.x,dy=a.y-b.y; return dx*dx+dy*dy; }
        static long double v2_dist(Vec2 a, Vec2 b) { return de_sqrt(v2_dist_sq(a,b)); }

        static Vec2 v2_norm(Vec2 a) {
            long double l = v2_len(a);
            return l < 1e-7L ? v2_zero() : v2_div(a, l);
        }
        static Vec2 v2_norm_or(Vec2 a, Vec2 fb) {
            long double l = v2_len(a);
            return l < 1e-7L ? fb : v2_div(a, l);
        }

        static long double v2_dot(Vec2 a, Vec2 b)   { return a.x*b.x + a.y*b.y; }
        static long double v2_cross(Vec2 a, Vec2 b) { return a.x*b.y - a.y*b.x; }
        static Vec2        v2_perp(Vec2 a)          { return v2(-a.y, a.x); }
        static long double v2_angle(Vec2 a)         { return de_atan2(a.y, a.x); }
        static long double v2_angle_between(Vec2 a, Vec2 b) { return de_atan2(v2_cross(a,b), v2_dot(a,b)); }

        static Vec2 v2_rotate(Vec2 a, long double angle) {
            long double c = de_cos(angle), s = de_sin(angle);
            return v2(a.x*c - a.y*s, a.x*s + a.y*c);
        }

        static Vec2 v2_project(Vec2 a, Vec2 b) {
            long double l2 = v2_len_sq(b);
            return l2 < 1e-7L ? v2_zero() : v2_mul(b, v2_dot(a,b)/l2);
        }

        static Vec2 v2_reflect(Vec2 a, Vec2 n)   { return v2_sub(a, v2_mul(n, 2.0L*v2_dot(a,n))); }
        static Vec2 v2_lerp(Vec2 a, Vec2 b, long double t) { return v2(de_lerp(a.x,b.x,t), de_lerp(a.y,b.y,t)); }

        static Vec2 v2_move_toward(Vec2 a, Vec2 tgt, long double md) {
            long double d = v2_dist(a, tgt);
            return d <= md ? tgt : v2_lerp(a, tgt, md/d);
        }

        static Vec2 v2_abs(Vec2 a)              { return v2(de_abso(a.x), de_abso(a.y)); }
        static Vec2 v2_min(Vec2 a, Vec2 b)      { return v2(de_min(a.x,b.x), de_min(a.y,b.y)); }
        static Vec2 v2_max(Vec2 a, Vec2 b)      { return v2(de_max(a.x,b.x), de_max(a.y,b.y)); }
        static Vec2 v2_clamp(Vec2 v, Vec2 lo, Vec2 hi) { return v2(de_clamp(v.x,lo.x,hi.x), de_clamp(v.y,lo.y,hi.y)); }
        static Vec2 v2_floor(Vec2 a)            { return v2((long double)de_floor(a.x), (long double)de_floor(a.y)); }
        static Vec2 v2_ceil(Vec2 a)             { return v2((long double)de_ceil(a.x),  (long double)de_ceil(a.y)); }
        static bool v2_eq(Vec2 a, Vec2 b)       { return a.x==b.x && a.y==b.y; }
        static bool v2_nearly_eq(Vec2 a, Vec2 b, long double eps) { return de_nearly_eq(a.x,b.x,eps) && de_nearly_eq(a.y,b.y,eps); }
        static bool v2_is_zero(Vec2 a)          { return v2_len_sq(a) < 1e-7L; }

        // ============================================================
        //  vec3
        // ============================================================

        struct Vec3 { long double x; long double y; long double z; };

        static Vec3 v3(long double x, long double y, long double z) { return {x, y, z}; }
        static Vec3 v3_zero()  { return v3( 0.0L,  0.0L,  0.0L); }
        static Vec3 v3_one()   { return v3( 1.0L,  1.0L,  1.0L); }
        static Vec3 v3_right() { return v3( 1.0L,  0.0L,  0.0L); }
        static Vec3 v3_up()    { return v3( 0.0L,  1.0L,  0.0L); }
        static Vec3 v3_fwd()   { return v3( 0.0L,  0.0L, -1.0L); }
        static Vec3 v3_left()  { return v3(-1.0L,  0.0L,  0.0L); }
        static Vec3 v3_down()  { return v3( 0.0L, -1.0L,  0.0L); }
        static Vec3 v3_back()  { return v3( 0.0L,  0.0L,  1.0L); }

        static Vec3 v3_add(Vec3 a, Vec3 b)   { return v3(a.x+b.x, a.y+b.y, a.z+b.z); }
        static Vec3 v3_sub(Vec3 a, Vec3 b)   { return v3(a.x-b.x, a.y-b.y, a.z-b.z); }
        static Vec3 v3_mul(Vec3 a, long double s) { return v3(a.x*s, a.y*s, a.z*s); }
        static Vec3 v3_div(Vec3 a, long double s) { return v3(a.x/s, a.y/s, a.z/s); }
        static Vec3 v3_neg(Vec3 a)           { return v3(-a.x, -a.y, -a.z); }
        static Vec3 v3_scale(Vec3 a, Vec3 b) { return v3(a.x*b.x, a.y*b.y, a.z*b.z); }

        static long double v3_len_sq(Vec3 a)        { return a.x*a.x + a.y*a.y + a.z*a.z; }
        static long double v3_len(Vec3 a)           { return de_sqrt(v3_len_sq(a)); }
        static long double v3_dist_sq(Vec3 a, Vec3 b) {
            long double dx=a.x-b.x, dy=a.y-b.y, dz=a.z-b.z;
            return dx*dx + dy*dy + dz*dz;
        }
        static long double v3_dist(Vec3 a, Vec3 b)  { return de_sqrt(v3_dist_sq(a,b)); }

        static Vec3 v3_norm(Vec3 a) {
            long double l = v3_len(a);
            return l < 1e-7L ? v3_zero() : v3_div(a, l);
        }
        static Vec3 v3_norm_or(Vec3 a, Vec3 fb) {
            long double l = v3_len(a);
            return l < 1e-7L ? fb : v3_div(a, l);
        }

        static long double v3_dot(Vec3 a, Vec3 b)   { return a.x*b.x + a.y*b.y + a.z*b.z; }
        static Vec3 v3_cross(Vec3 a, Vec3 b) {
            return v3(a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x);
        }

        static Vec3 v3_project(Vec3 a, Vec3 b) {
            long double l2 = v3_len_sq(b);
            return l2 < 1e-7L ? v3_zero() : v3_mul(b, v3_dot(a,b)/l2);
        }
        static Vec3 v3_reflect(Vec3 a, Vec3 n) { return v3_sub(a, v3_mul(n, 2.0L*v3_dot(a,n))); }

        static long double v3_angle_between(Vec3 a, Vec3 b) {
            return de_acos(de_clamp(v3_dot(v3_norm(a), v3_norm(b)), -1.0L, 1.0L));
        }

        static Vec3 v3_lerp(Vec3 a, Vec3 b, long double t) {
            return v3(de_lerp(a.x,b.x,t), de_lerp(a.y,b.y,t), de_lerp(a.z,b.z,t));
        }

        static Vec3 v3_move_toward(Vec3 a, Vec3 tgt, long double md) {
            long double d = v3_dist(a, tgt);
            return d <= md ? tgt : v3_lerp(a, tgt, md/d);
        }

        static Vec3 v3_slerp(Vec3 a, Vec3 b, long double t) {
            long double dot_ab = de_clamp(v3_dot(a,b), -1.0L, 1.0L);
            long double theta  = de_acos(dot_ab) * t;
            Vec3 rel    = v3_norm(v3_sub(b, v3_mul(a, dot_ab)));
            Vec3 part1  = v3_mul(a, de_cos(theta));
            Vec3 part2  = v3_mul(rel, de_sin(theta));
            return v3_add(part1, part2);
        }

        static Vec3 v3_abs(Vec3 a)              { return v3(de_abso(a.x), de_abso(a.y), de_abso(a.z)); }
        static Vec3 v3_min(Vec3 a, Vec3 b)      { return v3(de_min(a.x,b.x), de_min(a.y,b.y), de_min(a.z,b.z)); }
        static Vec3 v3_max(Vec3 a, Vec3 b)      { return v3(de_max(a.x,b.x), de_max(a.y,b.y), de_max(a.z,b.z)); }
        static Vec3 v3_clamp(Vec3 v, Vec3 lo, Vec3 hi) {
            return v3(de_clamp(v.x,lo.x,hi.x), de_clamp(v.y,lo.y,hi.y), de_clamp(v.z,lo.z,hi.z));
        }
        static Vec3 v3_floor(Vec3 a) { return v3((long double)de_floor(a.x),(long double)de_floor(a.y),(long double)de_floor(a.z)); }
        static Vec3 v3_ceil(Vec3 a)  { return v3((long double)de_ceil(a.x), (long double)de_ceil(a.y), (long double)de_ceil(a.z)); }
        static bool v3_eq(Vec3 a, Vec3 b)       { return a.x==b.x && a.y==b.y && a.z==b.z; }
        static bool v3_nearly_eq(Vec3 a, Vec3 b, long double eps) {
            return de_nearly_eq(a.x,b.x,eps) && de_nearly_eq(a.y,b.y,eps) && de_nearly_eq(a.z,b.z,eps);
        }
        static bool v3_is_zero(Vec3 a) { return v3_len_sq(a) < 1e-7L; }

        // ============================================================
        //  physics2d
        // ============================================================

        struct AABB   { long double cx, cy, hw, hh; };
        struct Circle { long double cx, cy, r; };
        struct Body2D { long double px, py, vx, vy, mass, drag; };
        struct RayHit { bool hit; long double t, nx, ny; };

        static AABB aabb(long double cx, long double cy, long double hw, long double hh) { return {cx,cy,hw,hh}; }
        static AABB aabb_from_tl(long double x, long double y, long double w, long double h) {
            return aabb(x+w*0.5L, y+h*0.5L, w*0.5L, h*0.5L);
        }
        static long double aabb_left(AABB b)   { return b.cx - b.hw; }
        static long double aabb_right(AABB b)  { return b.cx + b.hw; }
        static long double aabb_top(AABB b)    { return b.cy + b.hh; }
        static long double aabb_bottom(AABB b) { return b.cy - b.hh; }
        static Vec2 aabb_min(AABB b)     { return v2(aabb_left(b),  aabb_bottom(b)); }
        static Vec2 aabb_max(AABB b)     { return v2(aabb_right(b), aabb_top(b)); }
        static Vec2 aabb_centre(AABB b)  { return v2(b.cx, b.cy); }
        static Vec2 aabb_size(AABB b)    { return v2(b.hw*2.0L, b.hh*2.0L); }
        static AABB aabb_move(AABB b, Vec2 d) { return aabb(b.cx+d.x, b.cy+d.y, b.hw, b.hh); }
        static AABB aabb_expand(AABB b, long double a) { return aabb(b.cx, b.cy, b.hw+a, b.hh+a); }
        static AABB aabb_union(AABB a, AABB o) {
            long double lx=de_min(aabb_left(a),aabb_left(o)), rx=de_max(aabb_right(a),aabb_right(o));
            long double by=de_min(aabb_bottom(a),aabb_bottom(o)), ty=de_max(aabb_top(a),aabb_top(o));
            return aabb_from_tl(lx,by,rx-lx,ty-by);
        }
        static bool aabb_overlaps(AABB a, AABB o) {
            return de_abso(a.cx-o.cx)<(a.hw+o.hw) && de_abso(a.cy-o.cy)<(a.hh+o.hh);
        }
        static bool aabb_contains_pt(AABB b, Vec2 p) {
            return p.x>=aabb_left(b)&&p.x<=aabb_right(b)&&p.y>=aabb_bottom(b)&&p.y<=aabb_top(b);
        }
        static bool aabb_contains_aabb(AABB outer, AABB inner) {
            return aabb_left(inner)>=aabb_left(outer)&&aabb_right(inner)<=aabb_right(outer)&&
                   aabb_bottom(inner)>=aabb_bottom(outer)&&aabb_top(inner)<=aabb_top(outer);
        }
        static Vec2 aabb_penetration(AABB a, AABB o) {
            long double dx=a.cx-o.cx, dy=a.cy-o.cy;
            long double ox=(a.hw+o.hw)-de_abso(dx), oy=(a.hh+o.hh)-de_abso(dy);
            if (ox<=0.0L||oy<=0.0L) return v2_zero();
            return v2(ox*(dx<0.0L?-1.0L:1.0L), oy*(dy<0.0L?-1.0L:1.0L));
        }
        static Vec2 aabb_mtv(AABB a, AABB o) {
            Vec2 pen = aabb_penetration(a,o);
            if (pen.x==0.0L&&pen.y==0.0L) return v2_zero();
            return de_abso(pen.x)<de_abso(pen.y) ? v2(pen.x,0.0L) : v2(0.0L,pen.y);
        }

        static Circle circle(long double cx, long double cy, long double r) { return {cx,cy,r}; }
        static Vec2   circle_centre(Circle c) { return v2(c.cx,c.cy); }
        static Circle circle_move(Circle c, Vec2 d) { return circle(c.cx+d.x, c.cy+d.y, c.r); }
        static bool   circle_overlaps(Circle a, Circle o) {
            long double dx=a.cx-o.cx, dy=a.cy-o.cy, rs=a.r+o.r;
            return dx*dx+dy*dy < rs*rs;
        }
        static bool   circle_contains_pt(Circle c, Vec2 p) {
            long double dx=c.cx-p.x, dy=c.cy-p.y;
            return dx*dx+dy*dy <= c.r*c.r;
        }
        static Vec2 circle_mtv(Circle a, Circle o) {
            long double dx=o.cx-a.cx, dy=o.cy-a.cy, dsq=dx*dx+dy*dy, rs=a.r+o.r;
            if (dsq>=rs*rs) return v2_zero();
            long double d=de_sqrt(dsq), pen=rs-d;
            if (d<1e-7L) return v2(pen,0.0L);
            return v2(dx/d*pen, dy/d*pen);
        }
        static bool circle_aabb_overlaps(Circle c, AABB b) {
            long double nx=de_clamp(c.cx,aabb_left(b),aabb_right(b));
            long double ny=de_clamp(c.cy,aabb_bottom(b),aabb_top(b));
            long double dx=c.cx-nx, dy=c.cy-ny;
            return dx*dx+dy*dy < c.r*c.r;
        }
        static Vec2 circle_aabb_mtv(Circle c, AABB b) {
            if (!circle_aabb_overlaps(c,b)) return v2_zero();
            long double nx=de_clamp(c.cx,aabb_left(b),aabb_right(b));
            long double ny=de_clamp(c.cy,aabb_bottom(b),aabb_top(b));
            long double dx=c.cx-nx, dy=c.cy-ny, dist=de_sqrt(dx*dx+dy*dy);
            if (dist<1e-7L) {
                long double dpx=de_min(c.cx-aabb_left(b),aabb_right(b)-c.cx);
                long double dpy=de_min(c.cy-aabb_bottom(b),aabb_top(b)-c.cy);
                if (dpx<dpy) return v2((dpx+c.r)*(c.cx<b.cx?-1.0L:1.0L), 0.0L);
                return v2(0.0L, (dpy+c.r)*(c.cy<b.cy?-1.0L:1.0L));
            }
            long double pen=c.r-dist;
            return v2(dx/dist*pen, dy/dist*pen);
        }

        static Body2D body2d(long double px, long double py, long double mass, long double drag) {
            return {px,py,0.0L,0.0L,mass,drag};
        }
        static void body_impulse(Body2D& body, long double ix, long double iy) {
            if (body.mass<=0.0L) return;
            body.vx+=ix/body.mass; body.vy+=iy/body.mass;
        }
        static void body_force(Body2D& body, long double fx, long double fy, long double dt) {
            if (body.mass<=0.0L) return;
            body.vx+=(fx/body.mass)*dt; body.vy+=(fy/body.mass)*dt;
        }
        static void body_update(Body2D& body, long double dt) {
            body.px+=body.vx*dt; body.py+=body.vy*dt;
            long double df=de_pow(1.0L-de_clamp(body.drag,0.0L,1.0L),dt);
            body.vx*=df; body.vy*=df;
        }
        static void body_limit_speed(Body2D& body, long double ms) {
            long double ssq=body.vx*body.vx+body.vy*body.vy;
            if (ssq>ms*ms) { long double sc=ms/de_sqrt(ssq); body.vx*=sc; body.vy*=sc; }
        }
        static Vec2 body_pos(Body2D body)    { return v2(body.px,body.py); }
        static Vec2 body_vel(Body2D body)    { return v2(body.vx,body.vy); }
        static long double body_speed(Body2D body) { return de_sqrt(body.vx*body.vx+body.vy*body.vy); }
        static AABB   body_aabb(Body2D body, long double hw, long double hh) { return aabb(body.px,body.py,hw,hh); }
        static Circle body_circle(Body2D body, long double r)                { return circle(body.px,body.py,r); }

        static void resolve_elastic(Body2D& a, Body2D& o, Vec2 mtv, long double rest) {
            long double tm=a.mass+o.mass;
            if (tm<=0.0L) return;
            long double ra=o.mass/tm, rb=a.mass/tm;
            a.px+=mtv.x*ra; a.py+=mtv.y*ra;
            o.px-=mtv.x*rb; o.py-=mtv.y*rb;
            Vec2 n=v2_norm(mtv);
            long double rvn=(a.vx-o.vx)*n.x+(a.vy-o.vy)*n.y;
            if (rvn>=0.0L) return;
            long double j=-(1.0L+rest)*rvn/tm;
            a.vx+=j*o.mass*n.x; a.vy+=j*o.mass*n.y;
            o.vx-=j*a.mass*n.x; o.vy-=j*a.mass*n.y;
        }

        static RayHit ray_hit_none() { return {false,1.0L,0.0L,0.0L}; }

        static RayHit ray_vs_aabb(long double ox,long double oy,long double dx,long double dy,AABB box) {
            long double tmin=0.0L,tmax=1.0L,rnx=0.0L,rny=0.0L;
            if (de_abso(dx)<1e-7L) { if (ox<aabb_left(box)||ox>aabb_right(box)) return ray_hit_none(); }
            else {
                long double tx1=(aabb_left(box)-ox)/dx, tx2=(aabb_right(box)-ox)/dx;
                if (tx1>tx2) { long double tmp=tx1; tx1=tx2; tx2=tmp; }
                if (tx1>tmin) { tmin=tx1; rnx=dx>0.0L?1.0L:-1.0L; rny=0.0L; }
                if (tx2<tmax)   tmax=tx2;
                if (tmin>tmax)  return ray_hit_none();
            }
            if (de_abso(dy)<1e-7L) { if (oy<aabb_bottom(box)||oy>aabb_top(box)) return ray_hit_none(); }
            else {
                long double ty1=(aabb_bottom(box)-oy)/dy, ty2=(aabb_top(box)-oy)/dy;
                if (ty1>ty2) { long double tmp=ty1; ty1=ty2; ty2=tmp; }
                if (ty1>tmin) { tmin=ty1; rnx=0.0L; rny=dy>0.0L?1.0L:-1.0L; }
                if (ty2<tmax)   tmax=ty2;
                if (tmin>tmax)  return ray_hit_none();
            }
            return {true, tmin, -rnx, -rny};
        }

        static RayHit ray_vs_circle(long double ox,long double oy,long double dx,long double dy,Circle c) {
            long double fx=ox-c.cx,fy=oy-c.cy;
            long double qa=dx*dx+dy*dy, qb=2.0L*(fx*dx+fy*dy), qc=fx*fx+fy*fy-c.r*c.r;
            long double disc=qb*qb-4.0L*qa*qc;
            if (disc<0.0L) return ray_hit_none();
            long double sq=de_sqrt(disc), t1=(-qb-sq)/(2.0L*qa), t2=(-qb+sq)/(2.0L*qa);
            long double tt=t1<0.0L?t2:t1;
            if (tt<0.0L||tt>1.0L) return ray_hit_none();
            long double hx=ox+dx*tt, hy=oy+dy*tt;
            long double nl=de_sqrt((hx-c.cx)*(hx-c.cx)+(hy-c.cy)*(hy-c.cy));
            return {true, tt, (hx-c.cx)/nl, (hy-c.cy)/nl};
        }

        // ============================================================
        //  time & rng
        // ============================================================

        static double de_time_origin = -1.0;

        static double de_now_sec() {
            struct timespec ts;
            clock_gettime(CLOCK_MONOTONIC, &ts);
            return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
        }

        static float de_time_ms() {
            if (de_time_origin < 0.0) de_time_origin = de_now_sec();
            return (float)((de_now_sec() - de_time_origin) * 1000.0);
        }

        static float   de_prev_ms   = 0.0f;
        static float   de_dt_val    = 0.0f;
        static int32_t de_target_fps  = 0;
        static double  de_frame_start = 0.0;

        static void de_time_init() { de_prev_ms = de_time_ms(); de_dt_val = 0.0f; }
        static void de_time_tick() {
            float now = de_time_ms();
            de_dt_val = (now - de_prev_ms) / 1000.0f;
            if (de_dt_val > 0.1f) de_dt_val = 0.1f;
            if (de_dt_val < 0.0f) de_dt_val = 0.0f;
            de_prev_ms = now;
        }
        static float   de_get_delta()     { return de_dt_val; }
        static float   de_get_fps()       { return de_dt_val > 0.0f ? 1.0f / de_dt_val : 0.0f; }
        static void    de_set_target_fps(int32_t fps) { de_target_fps = fps; }
        static int32_t de_get_target_fps()            { return de_target_fps; }
        static void    de_frame_begin()   { de_frame_start = de_now_sec(); }
        static void    de_frame_end() {
            if (de_target_fps <= 0) return;
            double target_sec = 1.0 / (double)de_target_fps;
            double elapsed    = de_now_sec() - de_frame_start;
            double remaining  = target_sec - elapsed;
            if (remaining > 0.0005) {
                struct timespec ts;
                ts.tv_sec  = (time_t)remaining;
                ts.tv_nsec = (long)((remaining - (double)ts.tv_sec) * 1e9);
                nanosleep(&ts, nullptr);
            }
        }

        static int32_t de_rng_state = 12345;
        static void    de_rng_seed(int32_t sv) { de_rng_state = sv; }
        static int32_t de_rng_next() {
            de_rng_state = (de_rng_state * 1103515245 + 12345) & 2147483647;
            int32_t rv = de_rng_state % 99999;
            return rv < 0 ? -rv : rv;
        }

        // DeLang wrappers
        static float   time_ms()          { return de_time_ms(); }
        static float   time_sec()         { return de_time_ms() / 1000.0f; }
        static void    time_init()        { de_time_init(); }
        static void    time_tick()        { de_time_tick(); }
        static float   time_delta()       { return de_get_delta(); }
        static float   time_fps()         { return de_get_fps(); }
        static void    time_set_fps(int32_t fps) { de_set_target_fps(fps); }
        static void    time_frame_begin() { de_frame_begin(); }
        static void    time_frame_end()   { de_frame_end(); }
        static void    rng_seed(int32_t sv) { de_rng_seed(sv); }
        static int32_t rng_next()          { return de_rng_next(); }
        static int32_t rng_int(int32_t n)  { return n <= 0 ? 0 : de_rng_next() % n; }
        static float   rng_f()             { return (float)de_rng_next() / 99999.0f; }
        static float   rng_range(float lo, float hi) { return lo + rng_f() * (hi - lo); }

        // ============================================================
        //  fileio
        // ============================================================

        // Read the entire contents of a file into a string.
        // Returns true on success; 'out' is untouched on failure.
        static bool file_read(const std::string& path, std::string& out) {
            std::ifstream f(path, std::ios::in | std::ios::binary);
            if (!f.is_open()) return false;
            std::ostringstream ss;
            ss << f.rdbuf();
            if (f.fail() && !f.eof()) return false;
            out = ss.str();
            return true;
        }

        // Write 'content' to a file, replacing any existing content.
        // Returns true on success.
        static bool file_write(const std::string& path, const std::string& content) {
            std::ofstream f(path, std::ios::out | std::ios::binary | std::ios::trunc);
            if (!f.is_open()) return false;
            f << content;
            return f.good();
        }

        // Append 'content' to a file, creating it if it does not exist.
        // Returns true on success.
        static bool file_append(const std::string& path, const std::string& content) {
            std::ofstream f(path, std::ios::out | std::ios::binary | std::ios::app);
            if (!f.is_open()) return false;
            f << content;
            return f.good();
        }

        // Check whether a file exists and can be opened for reading.
        static bool file_exists(const std::string& path) {
            std::ifstream f(path);
            return f.good();
        }

        // Delete a file.  Returns true if the file was deleted (or did not exist).
        static bool file_delete(const std::string& path) {
            return std::remove(path.c_str()) == 0;
        }

        // Read a file line by line into a vector of strings.
        // Returns true on success; 'lines' is untouched on failure.
        static bool file_read_lines(const std::string& path, std::vector<std::string>& lines) {
            std::ifstream f(path, std::ios::in);
            if (!f.is_open()) return false;
            std::vector<std::string> result;
            std::string line;
            while (std::getline(f, line)) result.push_back(line);
            if (f.bad()) return false;
            lines = std::move(result);
            return true;
        }

        // Write a vector of strings to a file, one per line.
        // Returns true on success.
        static bool file_write_lines(const std::string& path, const std::vector<std::string>& lines) {
            std::ofstream f(path, std::ios::out | std::ios::trunc);
            if (!f.is_open()) return false;
            for (const auto& line : lines) f << line << "\n";
            return f.good();
        }

        // Append a single line to a file (adds a trailing newline).
        // Returns true on success.
        static bool file_append_line(const std::string& path, const std::string& line) {
            std::ofstream f(path, std::ios::out | std::ios::app);
            if (!f.is_open()) return false;
            f << line << "\n";
            return f.good();
        }

        // Return the size of a file in bytes, or -1 on failure.
        static int32_t file_size(const std::string& path) {
            std::ifstream f(path, std::ios::ate | std::ios::binary);
            if (!f.is_open()) return -1;
            return (int32_t)f.tellg();
        }

        // Copy src to dst.  Returns true on success.
        static bool file_copy(const std::string& src, const std::string& dst) {
            std::string content;
            if (!file_read(src, content)) return false;
            return file_write(dst, content);
        }


        // ============================================================
        //  save  —  key/value game save data
        // ============================================================

        #include <unordered_map>

        static std::unordered_map<std::string, std::pair<char, std::string>> de_save;

        static std::string de_save_trim(const std::string& str) {
            size_t a = str.find_first_not_of(" \t\r\n");
            if (a == std::string::npos) return "";
            size_t b = str.find_last_not_of(" \t\r\n");
            return str.substr(a, b - a + 1);
        }

        static void de_save_set_i(const std::string& key, int32_t val) {
            de_save[key] = {'i', std::to_string(val)};
        }
        static void de_save_set_f(const std::string& key, float val) {
            char buf[64]; snprintf(buf, sizeof(buf), "%.10g", (double)val);
            de_save[key] = {'f', std::string(buf)};
        }
        static void de_save_set_s(const std::string& key, const std::string& val) {
            std::string esc;
            for (char c : val) {
                if      (c == '\n') esc += "\\n";
                else if (c == '\\') esc += "\\\\";
                else                esc += c;
            }
            de_save[key] = {'s', esc};
        }

        static int32_t de_save_get_i(const std::string& key, int32_t def) {
            auto it = de_save.find(key);
            if (it == de_save.end() || it->second.first != 'i') return def;
            try { return std::stoi(it->second.second); } catch (...) { return def; }
        }
        static float de_save_get_f(const std::string& key, float def) {
            auto it = de_save.find(key);
            if (it == de_save.end() || it->second.first != 'f') return def;
            try { return std::stof(it->second.second); } catch (...) { return def; }
        }
        static std::string de_save_get_s(const std::string& key, const std::string& def) {
            auto it = de_save.find(key);
            if (it == de_save.end() || it->second.first != 's') return def;
            std::string out;
            const std::string& esc = it->second.second;
            for (size_t i = 0; i < esc.size(); i++) {
                if (esc[i] == '\\' && i+1 < esc.size()) {
                    if      (esc[i+1] == 'n')  { out += '\n'; i++; }
                    else if (esc[i+1] == '\\') { out += '\\'; i++; }
                    else    out += esc[i];
                } else {
                    out += esc[i];
                }
            }
            return out;
        }

        static bool de_save_has(const std::string& key)    { return de_save.find(key) != de_save.end(); }
        static void de_save_remove(const std::string& key) { de_save.erase(key); }
        static void de_save_clear()                        { de_save.clear(); }
        static int32_t de_save_count()                     { return (int32_t)de_save.size(); }

        static bool de_save_write(const std::string& path) {
            std::string tmp = path + ".tmp";
            FILE* f = fopen(tmp.c_str(), "w");
            if (!f) return false;
            for (auto& kv : de_save) {
                int written = fprintf(f, "%c:%s=%s\n",
                                      kv.second.first,
                                      kv.first.c_str(),
                                      kv.second.second.c_str());
                if (written < 0) { fclose(f); remove(tmp.c_str()); return false; }
            }
            if (fclose(f) != 0) { remove(tmp.c_str()); return false; }
            return rename(tmp.c_str(), path.c_str()) == 0;
        }

        static bool de_save_read(const std::string& path) {
            std::ifstream f(path);
            if (!f.is_open()) return false;
            std::string line;
            while (std::getline(f, line)) {
                line = de_save_trim(line);
                if (line.empty() || line[0] == '#') continue;
                if (line.size() < 4 || line[1] != ':') continue;
                char type = line[0];
                size_t eq = line.find('=', 2);
                if (eq == std::string::npos) continue;
                std::string key = line.substr(2, eq - 2);
                std::string val = line.substr(eq + 1);
                if (key.empty()) continue;
                de_save[key] = {type, val};
            }
            return !f.bad();
        }

        // DeLang-callable wrappers
        static void        save_set_i(std::string key, int32_t val)            { de_save_set_i(key, val); }
        static void        save_set_f(std::string key, float val)              { de_save_set_f(key, val); }
        static void        save_set_s(std::string key, std::string val)        { de_save_set_s(key, val); }
        static int32_t     save_get_i(std::string key, int32_t def)            { return de_save_get_i(key, def); }
        static float       save_get_f(std::string key, float def)              { return de_save_get_f(key, def); }
        static std::string save_get_s(std::string key, std::string def)        { return de_save_get_s(key, def); }
        static bool        save_has(std::string key)                           { return de_save_has(key); }
        static void        save_remove(std::string key)                        { de_save_remove(key); }
        static void        save_clear()                                        { de_save_clear(); }
        static bool        save_write(std::string path)                        { return de_save_write(path); }
        static bool        save_read(std::string path)                         { return de_save_read(path); }
        static int32_t     save_count()                                        { return de_save_count(); }
    )DELANG_STDLIB";
}