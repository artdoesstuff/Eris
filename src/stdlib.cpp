#include "stdlib.hpp"

std::string getBuiltinPreamble() {
    return R"ERIS_STDLIB(
        // ============================================================
        //  Eris Built-in Standard Library
        //  Auto-injected — do not edit this section manually.
        //  Modules: math, vec2, vec3, physics2d, time, rng, fileio, net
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

        // Eris-callable wrappers.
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

        #ifdef _WIN32
        #include <windows.h>
        static double de_now_sec() {
            LARGE_INTEGER freq, cnt;
            QueryPerformanceFrequency(&freq);
            QueryPerformanceCounter(&cnt);
            return (double)cnt.QuadPart / (double)freq.QuadPart;
        }
        static void de_sleep_sec(double sec) {
            if (sec > 0.0) Sleep((DWORD)(sec * 1000.0));
        }
        #else
        #include <time.h>
        static double de_now_sec() {
            struct timespec ts;
            clock_gettime(CLOCK_MONOTONIC, &ts);
            return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
        }
        static void de_sleep_sec(double sec) {
            if (sec > 0.0005) {
                struct timespec ts;
                ts.tv_sec  = (time_t)sec;
                ts.tv_nsec = (long)((sec - (double)ts.tv_sec) * 1e9);
                nanosleep(&ts, nullptr);
            }
        }
        #endif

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
            de_sleep_sec(remaining);
        }

        static int32_t de_rng_state = 12345;
        static void    de_rng_seed(int32_t sv) { de_rng_state = sv; }
        static int32_t de_rng_next() {
            de_rng_state = (de_rng_state * 1103515245 + 12345) & 2147483647;
            int32_t rv = de_rng_state % 99999;
            return rv < 0 ? -rv : rv;
        }

        // Eris wrappers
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

        // Eris-callable wrappers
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

        // ============================================================
        //  calculus  —  parametric curves, polynomials, finite diffs,
        //               numerical integration
        // ============================================================

        // ---- Quadratic Bézier (2D) ----
        // bezier_q: point on curve, t in [0,1]. p0=start, p1=control, p2=end.
        static Vec2 bezier_q(Vec2 p0, Vec2 p1, Vec2 p2, long double t) {
            long double u=1.0L-t;
            return v2(u*u*p0.x + 2.0L*u*t*p1.x + t*t*p2.x,
                      u*u*p0.y + 2.0L*u*t*p1.y + t*t*p2.y);
        }
        // bezier_q_tan: tangent direction at t (not normalised)
        static Vec2 bezier_q_tan(Vec2 p0, Vec2 p1, Vec2 p2, long double t) {
            long double u=1.0L-t;
            return v2(2.0L*(u*(p1.x-p0.x)+t*(p2.x-p1.x)),
                      2.0L*(u*(p1.y-p0.y)+t*(p2.y-p1.y)));
        }

        // ---- Cubic Bézier (2D) ----
        static Vec2 bezier_c(Vec2 p0, Vec2 p1, Vec2 p2, Vec2 p3, long double t) {
            long double u=1.0L-t, u2=u*u, t2=t*t;
            return v2(u2*u*p0.x + 3.0L*u2*t*p1.x + 3.0L*u*t2*p2.x + t2*t*p3.x,
                      u2*u*p0.y + 3.0L*u2*t*p1.y + 3.0L*u*t2*p2.y + t2*t*p3.y);
        }
        static Vec2 bezier_c_tan(Vec2 p0, Vec2 p1, Vec2 p2, Vec2 p3, long double t) {
            long double u=1.0L-t;
            return v2(3.0L*(u*u*(p1.x-p0.x) + 2.0L*u*t*(p2.x-p1.x) + t*t*(p3.x-p2.x)),
                      3.0L*(u*u*(p1.y-p0.y) + 2.0L*u*t*(p2.y-p1.y) + t*t*(p3.y-p2.y)));
        }

        // ---- Catmull-Rom spline (2D) ----
        // Passes through p1 and p2. p0 and p3 are guides for tangent direction.
        static Vec2 catmull_rom2(Vec2 p0, Vec2 p1, Vec2 p2, Vec2 p3, long double t) {
            long double t2=t*t, t3=t2*t;
            return v2(0.5L*( 2.0L*p1.x + (-p0.x+p2.x)*t + (2.0L*p0.x-5.0L*p1.x+4.0L*p2.x-p3.x)*t2 + (-p0.x+3.0L*p1.x-3.0L*p2.x+p3.x)*t3),
                      0.5L*( 2.0L*p1.y + (-p0.y+p2.y)*t + (2.0L*p0.y-5.0L*p1.y+4.0L*p2.y-p3.y)*t2 + (-p0.y+3.0L*p1.y-3.0L*p2.y+p3.y)*t3));
        }

        // ---- Quadratic Bézier (3D) ----
        static Vec3 bezier3_q(Vec3 p0, Vec3 p1, Vec3 p2, long double t) {
            long double u=1.0L-t;
            return v3(u*u*p0.x+2.0L*u*t*p1.x+t*t*p2.x,
                      u*u*p0.y+2.0L*u*t*p1.y+t*t*p2.y,
                      u*u*p0.z+2.0L*u*t*p1.z+t*t*p2.z);
        }
        static Vec3 bezier3_q_tan(Vec3 p0, Vec3 p1, Vec3 p2, long double t) {
            long double u=1.0L-t;
            return v3(2.0L*(u*(p1.x-p0.x)+t*(p2.x-p1.x)),
                      2.0L*(u*(p1.y-p0.y)+t*(p2.y-p1.y)),
                      2.0L*(u*(p1.z-p0.z)+t*(p2.z-p1.z)));
        }

        // ---- Cubic Bézier (3D) ----
        static Vec3 bezier3_c(Vec3 p0, Vec3 p1, Vec3 p2, Vec3 p3, long double t) {
            long double u=1.0L-t, u2=u*u, t2=t*t;
            return v3(u2*u*p0.x+3.0L*u2*t*p1.x+3.0L*u*t2*p2.x+t2*t*p3.x,
                      u2*u*p0.y+3.0L*u2*t*p1.y+3.0L*u*t2*p2.y+t2*t*p3.y,
                      u2*u*p0.z+3.0L*u2*t*p1.z+3.0L*u*t2*p2.z+t2*t*p3.z);
        }
        static Vec3 bezier3_c_tan(Vec3 p0, Vec3 p1, Vec3 p2, Vec3 p3, long double t) {
            long double u=1.0L-t;
            return v3(3.0L*(u*u*(p1.x-p0.x)+2.0L*u*t*(p2.x-p1.x)+t*t*(p3.x-p2.x)),
                      3.0L*(u*u*(p1.y-p0.y)+2.0L*u*t*(p2.y-p1.y)+t*t*(p3.y-p2.y)),
                      3.0L*(u*u*(p1.z-p0.z)+2.0L*u*t*(p2.z-p1.z)+t*t*(p3.z-p2.z)));
        }

        // ---- Catmull-Rom spline (3D) ----
        static Vec3 catmull_rom3(Vec3 p0, Vec3 p1, Vec3 p2, Vec3 p3, long double t) {
            long double t2=t*t, t3=t2*t;
            return v3(0.5L*(2.0L*p1.x+(-p0.x+p2.x)*t+(2.0L*p0.x-5.0L*p1.x+4.0L*p2.x-p3.x)*t2+(-p0.x+3.0L*p1.x-3.0L*p2.x+p3.x)*t3),
                      0.5L*(2.0L*p1.y+(-p0.y+p2.y)*t+(2.0L*p0.y-5.0L*p1.y+4.0L*p2.y-p3.y)*t2+(-p0.y+3.0L*p1.y-3.0L*p2.y+p3.y)*t3),
                      0.5L*(2.0L*p1.z+(-p0.z+p2.z)*t+(2.0L*p0.z-5.0L*p1.z+4.0L*p2.z-p3.z)*t2+(-p0.z+3.0L*p1.z-3.0L*p2.z+p3.z)*t3));
        }

        // ---- Polynomial (Horner's method) ----
        // c[0] + c[1]*x + c[2]*x^2 + ... (lowest to highest degree)
        static long double poly_eval(const std::vector<long double>& c, long double x) {
            if (c.empty()) return 0.0L;
            long double r = c.back();
            for (int i=(int)c.size()-2; i>=0; i--) r = r*x + c[i];
            return r;
        }
        // Analytic derivative of the polynomial, evaluated at x
        static long double poly_deriv_eval(const std::vector<long double>& c, long double x) {
            if (c.size() < 2) return 0.0L;
            long double r = (long double)(c.size()-1) * c.back();
            for (int i=(int)c.size()-2; i>=1; i--) r = r*x + (long double)i*c[i];
            return r;
        }

        // ---- Finite difference formulas ----
        // All take sampled values and a step size h.
        static long double deriv_fwd(long double y0, long double y1, long double h)               { return (y1-y0)/h; }
        static long double deriv_back(long double ym1, long double y0, long double h)             { return (y0-ym1)/h; }
        static long double deriv_cent(long double ym1, long double yp1, long double h)            { return (yp1-ym1)/(2.0L*h); }
        static long double deriv2_cent(long double ym1, long double y0, long double yp1, long double h) {
            return (ym1 - 2.0L*y0 + yp1) / (h*h);
        }

        // ---- Numerical integration over an array of evenly-spaced samples ----
        // Trapezoidal rule: O(h^2) per step
        static long double integrate_trap(const std::vector<long double>& y, long double dx) {
            if (y.size() < 2) return 0.0L;
            long double sum = (y.front() + y.back()) * 0.5L;
            for (size_t i=1; i<y.size()-1; i++) sum += y[i];
            return sum * dx;
        }
        // Simpson's 1/3 rule: O(h^4) per step. Uses the largest odd-count prefix.
        static long double integrate_simp(const std::vector<long double>& y, long double dx) {
            int n = (int)y.size();
            if (n < 3) return integrate_trap(y, dx);
            if (n % 2 == 0) n--;   // need odd number of points
            long double sum = y[0] + y[n-1];
            for (int i=1; i<n-1; i++) sum += (i%2==0 ? 2.0L : 4.0L) * y[i];
            return sum * dx / 3.0L;
        }

        // ============================================================
        //  linalg  —  Mat2, Mat3, Mat4, Quat
        //
        //  All matrices are row-major. Element at row r, col c:
        //    Mat2:  m[r*2+c]     Mat3:  m[r*3+c]     Mat4:  m[r*4+c]
        // ============================================================

        struct Mat2 { long double m[4];  };
        struct Mat3 { long double m[9];  };
        struct Mat4 { long double m[16]; };
        struct Quat { long double x, y, z, w; };   // w = scalar part

        // ---- Mat2 ----

        static Mat2 mat2(long double a,long double b,long double c,long double d) {
            Mat2 m; m.m[0]=a; m.m[1]=b; m.m[2]=c; m.m[3]=d; return m;
        }
        static Mat2 mat2_id()                         { return mat2(1,0,0,1); }
        static Mat2 mat2_zero()                        { return mat2(0,0,0,0); }
        static Mat2 mat2_rot(long double a)            { return mat2(de_cos(a),-de_sin(a),de_sin(a),de_cos(a)); }
        static Mat2 mat2_scale(long double sx,long double sy) { return mat2(sx,0,0,sy); }
        static Mat2 mat2_transpose(Mat2 a)             { return mat2(a.m[0],a.m[2],a.m[1],a.m[3]); }
        static long double mat2_det(Mat2 a)            { return a.m[0]*a.m[3] - a.m[1]*a.m[2]; }
        static Mat2 mat2_mul(Mat2 a, Mat2 b) {
            return mat2(a.m[0]*b.m[0]+a.m[1]*b.m[2], a.m[0]*b.m[1]+a.m[1]*b.m[3],
                        a.m[2]*b.m[0]+a.m[3]*b.m[2], a.m[2]*b.m[1]+a.m[3]*b.m[3]);
        }
        static Mat2 mat2_inv(Mat2 a) {
            long double d=mat2_det(a);
            if (de_abso(d)<1e-7L) return mat2_zero();
            long double inv=1.0L/d;
            return mat2(a.m[3]*inv, -a.m[1]*inv, -a.m[2]*inv, a.m[0]*inv);
        }
        static Vec2 mat2_mul_v2(Mat2 m, Vec2 v) {
            return v2(m.m[0]*v.x+m.m[1]*v.y, m.m[2]*v.x+m.m[3]*v.y);
        }
        static long double mat2_get(Mat2 m, int r, int c) { return m.m[r*2+c]; }

        // ---- Mat3 ----

        static Mat3 mat3(long double a,long double b,long double c,
                         long double d,long double e,long double f2,
                         long double g,long double h,long double ii) {
            Mat3 m;
            m.m[0]=a; m.m[1]=b; m.m[2]=c;
            m.m[3]=d; m.m[4]=e; m.m[5]=f2;
            m.m[6]=g; m.m[7]=h; m.m[8]=ii; return m;
        }
        static Mat3 mat3_id()   { return mat3(1,0,0, 0,1,0, 0,0,1); }
        static Mat3 mat3_zero() { return mat3(0,0,0, 0,0,0, 0,0,0); }
        static Mat3 mat3_scale(long double sx,long double sy,long double sz) { return mat3(sx,0,0, 0,sy,0, 0,0,sz); }
        static Mat3 mat3_rot_x(long double a) { long double c=de_cos(a),s=de_sin(a); return mat3(1,0,0, 0,c,-s, 0,s,c); }
        static Mat3 mat3_rot_y(long double a) { long double c=de_cos(a),s=de_sin(a); return mat3(c,0,s, 0,1,0, -s,0,c); }
        static Mat3 mat3_rot_z(long double a) { long double c=de_cos(a),s=de_sin(a); return mat3(c,-s,0, s,c,0, 0,0,1); }
        static Mat3 mat3_transpose(Mat3 a) {
            return mat3(a.m[0],a.m[3],a.m[6], a.m[1],a.m[4],a.m[7], a.m[2],a.m[5],a.m[8]);
        }
        static long double mat3_det(Mat3 a) {
            return a.m[0]*(a.m[4]*a.m[8]-a.m[5]*a.m[7])
                  -a.m[1]*(a.m[3]*a.m[8]-a.m[5]*a.m[6])
                  +a.m[2]*(a.m[3]*a.m[7]-a.m[4]*a.m[6]);
        }
        static Mat3 mat3_mul(Mat3 a, Mat3 b) {
            Mat3 r;
            for (int i=0;i<3;i++) for (int j=0;j<3;j++) {
                r.m[i*3+j]=0;
                for (int k=0;k<3;k++) r.m[i*3+j]+=a.m[i*3+k]*b.m[k*3+j];
            }
            return r;
        }
        static Mat3 mat3_inv(Mat3 a) {
            long double d=mat3_det(a);
            if (de_abso(d)<1e-7L) return mat3_zero();
            long double inv=1.0L/d;
            Mat3 r;
            r.m[0]= (a.m[4]*a.m[8]-a.m[5]*a.m[7])*inv;
            r.m[1]=-(a.m[1]*a.m[8]-a.m[2]*a.m[7])*inv;
            r.m[2]= (a.m[1]*a.m[5]-a.m[2]*a.m[4])*inv;
            r.m[3]=-(a.m[3]*a.m[8]-a.m[5]*a.m[6])*inv;
            r.m[4]= (a.m[0]*a.m[8]-a.m[2]*a.m[6])*inv;
            r.m[5]=-(a.m[0]*a.m[5]-a.m[2]*a.m[3])*inv;
            r.m[6]= (a.m[3]*a.m[7]-a.m[4]*a.m[6])*inv;
            r.m[7]=-(a.m[0]*a.m[7]-a.m[1]*a.m[6])*inv;
            r.m[8]= (a.m[0]*a.m[4]-a.m[1]*a.m[3])*inv;
            return r;
        }
        static Vec3 mat3_mul_v3(Mat3 m, Vec3 v) {
            return v3(m.m[0]*v.x+m.m[1]*v.y+m.m[2]*v.z,
                      m.m[3]*v.x+m.m[4]*v.y+m.m[5]*v.z,
                      m.m[6]*v.x+m.m[7]*v.y+m.m[8]*v.z);
        }
        static long double mat3_get(Mat3 m, int r, int c) { return m.m[r*3+c]; }

        // ---- Mat4 ----

        static Mat4 mat4_raw(long double a,long double b,long double c,long double d,
                             long double e,long double f2,long double g,long double h,
                             long double ii,long double j2,long double k2,long double l2,
                             long double mn,long double n2,long double o,long double p2) {
            Mat4 m;
            m.m[0]=a;  m.m[1]=b;  m.m[2]=c;  m.m[3]=d;
            m.m[4]=e;  m.m[5]=f2; m.m[6]=g;  m.m[7]=h;
            m.m[8]=ii; m.m[9]=j2; m.m[10]=k2;m.m[11]=l2;
            m.m[12]=mn;m.m[13]=n2;m.m[14]=o; m.m[15]=p2;
            return m;
        }
        static Mat4 mat4_id()   { return mat4_raw(1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1); }
        static Mat4 mat4_zero() { return mat4_raw(0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0); }

        static Mat4 mat4_translate(long double tx,long double ty,long double tz) {
            return mat4_raw(1,0,0,tx, 0,1,0,ty, 0,0,1,tz, 0,0,0,1);
        }
        static Mat4 mat4_scale(long double sx,long double sy,long double sz) {
            return mat4_raw(sx,0,0,0, 0,sy,0,0, 0,0,sz,0, 0,0,0,1);
        }
        static Mat4 mat4_rot_x(long double a) {
            long double c=de_cos(a),s=de_sin(a);
            return mat4_raw(1,0,0,0, 0,c,-s,0, 0,s,c,0, 0,0,0,1);
        }
        static Mat4 mat4_rot_y(long double a) {
            long double c=de_cos(a),s=de_sin(a);
            return mat4_raw(c,0,s,0, 0,1,0,0, -s,0,c,0, 0,0,0,1);
        }
        static Mat4 mat4_rot_z(long double a) {
            long double c=de_cos(a),s=de_sin(a);
            return mat4_raw(c,-s,0,0, s,c,0,0, 0,0,1,0, 0,0,0,1);
        }
        static Mat4 mat4_rot_axis(Vec3 axis, long double angle) {
            Vec3 n=v3_norm(axis);
            long double c=de_cos(angle),s=de_sin(angle),t=1.0L-c;
            return mat4_raw(
                t*n.x*n.x+c,       t*n.x*n.y-s*n.z,  t*n.x*n.z+s*n.y,  0,
                t*n.x*n.y+s*n.z,   t*n.y*n.y+c,      t*n.y*n.z-s*n.x,  0,
                t*n.x*n.z-s*n.y,   t*n.y*n.z+s*n.x,  t*n.z*n.z+c,      0,
                0,                  0,                 0,                 1);
        }
        static Mat4 mat4_transpose(Mat4 a) {
            return mat4_raw(a.m[0],a.m[4],a.m[8], a.m[12],
                            a.m[1],a.m[5],a.m[9], a.m[13],
                            a.m[2],a.m[6],a.m[10],a.m[14],
                            a.m[3],a.m[7],a.m[11],a.m[15]);
        }
        static Mat4 mat4_mul(Mat4 a, Mat4 b) {
            Mat4 r;
            for (int i=0;i<4;i++) for (int j=0;j<4;j++) {
                r.m[i*4+j]=0;
                for (int k=0;k<4;k++) r.m[i*4+j]+=a.m[i*4+k]*b.m[k*4+j];
            }
            return r;
        }
        // Transform a point (w=1): applies translation
        static Vec3 mat4_mul_pt(Mat4 m, Vec3 v) {
            long double x=m.m[0]*v.x+m.m[1]*v.y+m.m[2]*v.z+m.m[3];
            long double y=m.m[4]*v.x+m.m[5]*v.y+m.m[6]*v.z+m.m[7];
            long double z=m.m[8]*v.x+m.m[9]*v.y+m.m[10]*v.z+m.m[11];
            long double w=m.m[12]*v.x+m.m[13]*v.y+m.m[14]*v.z+m.m[15];
            if (de_abso(w)>1e-7L) { x/=w; y/=w; z/=w; }
            return v3(x,y,z);
        }
        // Transform a direction (w=0): ignores translation
        static Vec3 mat4_mul_dir(Mat4 m, Vec3 v) {
            return v3(m.m[0]*v.x+m.m[1]*v.y+m.m[2]*v.z,
                      m.m[4]*v.x+m.m[5]*v.y+m.m[6]*v.z,
                      m.m[8]*v.x+m.m[9]*v.y+m.m[10]*v.z);
        }
        static long double mat4_get(Mat4 m, int r, int c) { return m.m[r*4+c]; }

        // General 4×4 inverse (cofactor method)
        static Mat4 mat4_inv(Mat4 m) {
            long double* s=m.m;
            long double c0 = s[5]*s[10]*s[15]-s[5]*s[11]*s[14]-s[9]*s[6]*s[15]+s[9]*s[7]*s[14]+s[13]*s[6]*s[11]-s[13]*s[7]*s[10];
            long double c4 =-s[4]*s[10]*s[15]+s[4]*s[11]*s[14]+s[8]*s[6]*s[15]-s[8]*s[7]*s[14]-s[12]*s[6]*s[11]+s[12]*s[7]*s[10];
            long double c8 = s[4]*s[9] *s[15]-s[4]*s[11]*s[13]-s[8]*s[5]*s[15]+s[8]*s[7]*s[13]+s[12]*s[5]*s[11]-s[12]*s[7]*s[9];
            long double c12=-s[4]*s[9] *s[14]+s[4]*s[10]*s[13]+s[8]*s[5]*s[14]-s[8]*s[6]*s[13]-s[12]*s[5]*s[10]+s[12]*s[6]*s[9];
            long double det=s[0]*c0+s[1]*c4+s[2]*c8+s[3]*c12;
            if (de_abso(det)<1e-7L) return mat4_id();
            long double inv=1.0L/det;
            Mat4 r;
            r.m[0]=c0*inv; r.m[4]=c4*inv; r.m[8]=c8*inv; r.m[12]=c12*inv;
            r.m[1] =(-s[1]*s[10]*s[15]+s[1]*s[11]*s[14]+s[9]*s[2]*s[15]-s[9]*s[3]*s[14]-s[13]*s[2]*s[11]+s[13]*s[3]*s[10])*inv;
            r.m[5] =( s[0]*s[10]*s[15]-s[0]*s[11]*s[14]-s[8]*s[2]*s[15]+s[8]*s[3]*s[14]+s[12]*s[2]*s[11]-s[12]*s[3]*s[10])*inv;
            r.m[9] =(-s[0]*s[9] *s[15]+s[0]*s[11]*s[13]+s[8]*s[1]*s[15]-s[8]*s[3]*s[13]-s[12]*s[1]*s[11]+s[12]*s[3]*s[9] )*inv;
            r.m[13]=( s[0]*s[9] *s[14]-s[0]*s[10]*s[13]-s[8]*s[1]*s[14]+s[8]*s[2]*s[13]+s[12]*s[1]*s[10]-s[12]*s[2]*s[9] )*inv;
            r.m[2] =( s[1]*s[6] *s[15]-s[1]*s[7] *s[14]-s[5]*s[2]*s[15]+s[5]*s[3]*s[14]+s[13]*s[2]*s[7] -s[13]*s[3]*s[6] )*inv;
            r.m[6] =(-s[0]*s[6] *s[15]+s[0]*s[7] *s[14]+s[4]*s[2]*s[15]-s[4]*s[3]*s[14]-s[12]*s[2]*s[7] +s[12]*s[3]*s[6] )*inv;
            r.m[10]=( s[0]*s[5] *s[15]-s[0]*s[7] *s[13]-s[4]*s[1]*s[15]+s[4]*s[3]*s[13]+s[12]*s[1]*s[7] -s[12]*s[3]*s[5] )*inv;
            r.m[14]=(-s[0]*s[5] *s[14]+s[0]*s[6] *s[13]+s[4]*s[1]*s[14]-s[4]*s[2]*s[13]-s[12]*s[1]*s[6] +s[12]*s[2]*s[5] )*inv;
            r.m[3] =(-s[1]*s[6] *s[11]+s[1]*s[7] *s[10]+s[5]*s[2]*s[11]-s[5]*s[3]*s[10]-s[9]*s[2]*s[7]  +s[9]*s[3]*s[6]  )*inv;
            r.m[7] =( s[0]*s[6] *s[11]-s[0]*s[7] *s[10]-s[4]*s[2]*s[11]+s[4]*s[3]*s[10]+s[8]*s[2]*s[7]  -s[8]*s[3]*s[6]  )*inv;
            r.m[11]=(-s[0]*s[5] *s[11]+s[0]*s[7] *s[9] +s[4]*s[1]*s[11]-s[4]*s[3]*s[9] -s[8]*s[1]*s[7]  +s[8]*s[3]*s[5]  )*inv;
            r.m[15]=( s[0]*s[5] *s[10]-s[0]*s[6] *s[9] -s[4]*s[1]*s[10]+s[4]*s[2]*s[9] +s[8]*s[1]*s[6]  -s[8]*s[2]*s[5]  )*inv;
            return r;
        }

        // Perspective projection — right-hand, -Z forward (OpenGL convention)
        // fov_y: vertical FOV in radians, aspect = width/height
        static Mat4 mat4_perspective(long double fov_y,long double aspect,long double near_z,long double far_z) {
            long double f=1.0L/de_tan(fov_y*0.5L), nf=1.0L/(near_z-far_z);
            return mat4_raw(f/aspect, 0, 0,                          0,
                            0,         f, 0,                          0,
                            0,         0, (far_z+near_z)*nf,         2.0L*far_z*near_z*nf,
                            0,         0,-1.0L,                       0);
        }
        // Orthographic projection
        static Mat4 mat4_ortho(long double l,long double r2,long double b2,long double t2,long double n2,long double f2) {
            return mat4_raw(2.0L/(r2-l),  0,            0,            -(r2+l)/(r2-l),
                            0,            2.0L/(t2-b2), 0,            -(t2+b2)/(t2-b2),
                            0,            0,           -2.0L/(f2-n2), -(f2+n2)/(f2-n2),
                            0,            0,            0,             1.0L);
        }
        // View matrix: right-hand, eye looking toward target
        static Mat4 mat4_look_at(Vec3 eye, Vec3 target, Vec3 up) {
            Vec3 fz=v3_norm(v3_sub(eye,target));   // camera Z (points away from scene)
            Vec3 rx=v3_norm(v3_cross(up,fz));       // camera X (right)
            Vec3 uy=v3_cross(fz,rx);                // camera Y (up, re-orthogonalised)
            return mat4_raw( rx.x, rx.y, rx.z,-v3_dot(rx,eye),
                             uy.x, uy.y, uy.z,-v3_dot(uy,eye),
                             fz.x, fz.y, fz.z,-v3_dot(fz,eye),
                             0,    0,    0,    1.0L);
        }
        // Compose a TRS (Translation × Rotation × Scale) matrix
        static Mat4 mat4_trs(Vec3 t, struct Quat q, Vec3 s);   // forward-declared, defined after Quat

        // ---- Quat ----

        static Quat quat(long double x,long double y,long double z,long double w2) {
            Quat q; q.x=x; q.y=y; q.z=z; q.w=w2; return q;
        }
        static Quat quat_id() { return quat(0.0L,0.0L,0.0L,1.0L); }

        static long double quat_len_sq(Quat q) { return q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w; }
        static long double quat_len(Quat q)    { return de_sqrt(quat_len_sq(q)); }
        static long double quat_dot(Quat a, Quat b) { return a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w; }

        static Quat quat_norm(Quat q) {
            long double l=quat_len(q);
            return l<1e-7L ? quat_id() : quat(q.x/l,q.y/l,q.z/l,q.w/l);
        }
        static Quat quat_conjugate(Quat q) { return quat(-q.x,-q.y,-q.z, q.w); }
        static Quat quat_inv(Quat q) {
            long double lsq=quat_len_sq(q);
            return lsq<1e-7L ? quat_id() : quat(-q.x/lsq,-q.y/lsq,-q.z/lsq,q.w/lsq);
        }
        static Quat quat_mul(Quat a, Quat b) {
            return quat(a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,
                        a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,
                        a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,
                        a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z);
        }
        static Quat quat_from_axis_angle(Vec3 axis, long double angle) {
            Vec3 n=v3_norm(axis);
            long double s=de_sin(angle*0.5L);
            return quat_norm(quat(n.x*s,n.y*s,n.z*s,de_cos(angle*0.5L)));
        }
        // Euler angles → quaternion (YXZ order: yaw, pitch, roll)
        static Quat quat_from_euler(long double pitch,long double yaw,long double roll) {
            long double cy=de_cos(yaw*0.5L),sy=de_sin(yaw*0.5L);
            long double cp=de_cos(pitch*0.5L),sp=de_sin(pitch*0.5L);
            long double cr=de_cos(roll*0.5L),sr=de_sin(roll*0.5L);
            return quat_norm(quat(sr*cp*cy-cr*sp*sy, cr*sp*cy+sr*cp*sy,
                                  cr*cp*sy-sr*sp*cy, cr*cp*cy+sr*sp*sy));
        }
        // Rotate a Vec3 by a unit quaternion
        static Vec3 quat_apply(Quat q, Vec3 v) {
            long double tx=2.0L*(q.y*v.z-q.z*v.y);
            long double ty=2.0L*(q.z*v.x-q.x*v.z);
            long double tz=2.0L*(q.x*v.y-q.y*v.x);
            return v3(v.x+q.w*tx+q.y*tz-q.z*ty,
                      v.y+q.w*ty+q.z*tx-q.x*tz,
                      v.z+q.w*tz+q.x*ty-q.y*tx);
        }
        static Quat quat_slerp(Quat a, Quat b, long double t) {
            long double d=quat_dot(a,b);
            if (d<0.0L) { b=quat(-b.x,-b.y,-b.z,-b.w); d=-d; }
            if (d>0.9995L)
                return quat_norm(quat(a.x+t*(b.x-a.x),a.y+t*(b.y-a.y),a.z+t*(b.z-a.z),a.w+t*(b.w-a.w)));
            long double th0=de_acos(d), th=th0*t;
            long double s0=de_cos(th)-d*de_sin(th)/de_sin(th0);
            long double s1=de_sin(th)/de_sin(th0);
            return quat(s0*a.x+s1*b.x, s0*a.y+s1*b.y, s0*a.z+s1*b.z, s0*a.w+s1*b.w);
        }
        static Mat4 quat_to_mat4(Quat q) {
            long double x2=q.x*q.x,y2=q.y*q.y,z2=q.z*q.z;
            long double xy=q.x*q.y,xz=q.x*q.z,yz=q.y*q.z;
            long double wx=q.w*q.x,wy=q.w*q.y,wz=q.w*q.z;
            return mat4_raw(1-2*(y2+z2),  2*(xy-wz),   2*(xz+wy),  0,
                            2*(xy+wz),    1-2*(x2+z2), 2*(yz-wx),  0,
                            2*(xz-wy),    2*(yz+wx),   1-2*(x2+y2),0,
                            0,            0,           0,           1);
        }
        static Quat quat_from_mat4(Mat4 m) {
            long double tr=m.m[0]+m.m[5]+m.m[10]; Quat q;
            if (tr>0.0L) {
                long double s=de_sqrt(tr+1.0L)*2.0L;
                q.w=0.25L*s; q.x=(m.m[9]-m.m[6])/s; q.y=(m.m[2]-m.m[8])/s; q.z=(m.m[4]-m.m[1])/s;
            } else if (m.m[0]>m.m[5]&&m.m[0]>m.m[10]) {
                long double s=de_sqrt(1.0L+m.m[0]-m.m[5]-m.m[10])*2.0L;
                q.w=(m.m[9]-m.m[6])/s; q.x=0.25L*s; q.y=(m.m[1]+m.m[4])/s; q.z=(m.m[2]+m.m[8])/s;
            } else if (m.m[5]>m.m[10]) {
                long double s=de_sqrt(1.0L+m.m[5]-m.m[0]-m.m[10])*2.0L;
                q.w=(m.m[2]-m.m[8])/s; q.x=(m.m[1]+m.m[4])/s; q.y=0.25L*s; q.z=(m.m[6]+m.m[9])/s;
            } else {
                long double s=de_sqrt(1.0L+m.m[10]-m.m[0]-m.m[5])*2.0L;
                q.w=(m.m[4]-m.m[1])/s; q.x=(m.m[2]+m.m[8])/s; q.y=(m.m[6]+m.m[9])/s; q.z=0.25L*s;
            }
            return quat_norm(q);
        }
        static long double quat_angle(Quat q)  { return 2.0L*de_acos(de_clamp(q.w,-1.0L,1.0L)); }
        static Vec3        quat_axis(Quat q)   {
            long double s=de_sqrt(de_max(0.0L,1.0L-q.w*q.w));
            return s<1e-7L ? v3_up() : v3(q.x/s,q.y/s,q.z/s);
        }

        // TRS matrix (defined after Quat so quat_to_mat4 is available)
        static Mat4 mat4_trs(Vec3 t, Quat q, Vec3 s) {
            return mat4_mul(mat4_translate(t.x,t.y,t.z),
                   mat4_mul(quat_to_mat4(q),
                            mat4_scale(s.x,s.y,s.z)));
        }

        // ============================================================
        //  physics3d  —  Body3D, Sphere, AABB3, Plane, Ray3, RayHit3
        // ============================================================

        struct Body3D  { long double px,py,pz, vx,vy,vz, mass,drag; };
        struct Sphere  { long double cx,cy,cz, r; };
        struct AABB3   { long double cx,cy,cz, hw,hh,hd; };
        struct Plane3  { long double nx,ny,nz, d; };  // dot(n,p) = d; n is unit
        struct Ray3    { long double ox,oy,oz, dx,dy,dz; };
        struct RayHit3 { bool hit; long double t, nx,ny,nz; };

        // ---- Body3D ----

        static Body3D body3d(long double px,long double py,long double pz,long double mass,long double drag) {
            return {px,py,pz, 0,0,0, mass,drag};
        }
        static void body3d_impulse(Body3D& b,long double ix,long double iy,long double iz) {
            if (b.mass<=0.0L) return;
            b.vx+=ix/b.mass; b.vy+=iy/b.mass; b.vz+=iz/b.mass;
        }
        static void body3d_force(Body3D& b,long double fx,long double fy,long double fz,long double dt) {
            if (b.mass<=0.0L) return;
            b.vx+=(fx/b.mass)*dt; b.vy+=(fy/b.mass)*dt; b.vz+=(fz/b.mass)*dt;
        }
        // Apply downward gravity. g = 9.81 for Earth. Decrements vy.
        static void body3d_gravity(Body3D& b,long double g,long double dt) { b.vy-=g*dt; }
        static void body3d_update(Body3D& b,long double dt) {
            b.px+=b.vx*dt; b.py+=b.vy*dt; b.pz+=b.vz*dt;
            long double df=de_pow(1.0L-de_clamp(b.drag,0.0L,1.0L),dt);
            b.vx*=df; b.vy*=df; b.vz*=df;
        }
        static void body3d_limit_speed(Body3D& b,long double ms) {
            long double ssq=b.vx*b.vx+b.vy*b.vy+b.vz*b.vz;
            if (ssq>ms*ms) { long double sc=ms/de_sqrt(ssq); b.vx*=sc; b.vy*=sc; b.vz*=sc; }
        }
        static Vec3   body3d_pos(Body3D b)          { return v3(b.px,b.py,b.pz); }
        static Vec3   body3d_vel(Body3D b)          { return v3(b.vx,b.vy,b.vz); }
        static long double body3d_speed(Body3D b)   { return de_sqrt(b.vx*b.vx+b.vy*b.vy+b.vz*b.vz); }
        static Sphere body3d_sphere(Body3D b,long double r)                { return {b.px,b.py,b.pz,r}; }
        static AABB3  body3d_aabb3(Body3D b,long double hw,long double hh,long double hd) {
            return {b.px,b.py,b.pz,hw,hh,hd};
        }
        static void resolve3d_elastic(Body3D& a,Body3D& o,Vec3 mtv,long double rest) {
            long double tm=a.mass+o.mass; if (tm<=0.0L) return;
            long double ra=o.mass/tm, rb=a.mass/tm;
            a.px+=mtv.x*ra; a.py+=mtv.y*ra; a.pz+=mtv.z*ra;
            o.px-=mtv.x*rb; o.py-=mtv.y*rb; o.pz-=mtv.z*rb;
            Vec3 n=v3_norm(mtv);
            long double rvn=(a.vx-o.vx)*n.x+(a.vy-o.vy)*n.y+(a.vz-o.vz)*n.z;
            if (rvn>=0.0L) return;
            long double j=-(1.0L+rest)*rvn/tm;
            a.vx+=j*o.mass*n.x; a.vy+=j*o.mass*n.y; a.vz+=j*o.mass*n.z;
            o.vx-=j*a.mass*n.x; o.vy-=j*a.mass*n.y; o.vz-=j*a.mass*n.z;
        }

        // ---- Sphere ----

        static Sphere sphere(long double cx,long double cy,long double cz,long double r) { return {cx,cy,cz,r}; }
        static Vec3   sphere_centre3(Sphere s)        { return v3(s.cx,s.cy,s.cz); }
        static Sphere sphere_move3(Sphere s,Vec3 d)   { return sphere(s.cx+d.x,s.cy+d.y,s.cz+d.z,s.r); }
        static bool sphere_overlaps3(Sphere a,Sphere b) {
            long double dx=a.cx-b.cx,dy=a.cy-b.cy,dz=a.cz-b.cz,rs=a.r+b.r;
            return dx*dx+dy*dy+dz*dz < rs*rs;
        }
        static bool sphere_contains_pt3(Sphere s,Vec3 p) {
            long double dx=s.cx-p.x,dy=s.cy-p.y,dz=s.cz-p.z;
            return dx*dx+dy*dy+dz*dz <= s.r*s.r;
        }
        static Vec3 sphere_mtv3(Sphere a,Sphere b) {
            long double dx=b.cx-a.cx,dy=b.cy-a.cy,dz=b.cz-a.cz;
            long double dsq=dx*dx+dy*dy+dz*dz, rs=a.r+b.r;
            if (dsq>=rs*rs) return v3_zero();
            long double d=de_sqrt(dsq), pen=rs-d;
            return d<1e-7L ? v3(pen,0,0) : v3(dx/d*pen,dy/d*pen,dz/d*pen);
        }

        // ---- AABB3 ----

        static AABB3 aabb3(long double cx,long double cy,long double cz,long double hw,long double hh,long double hd) {
            return {cx,cy,cz,hw,hh,hd};
        }
        static AABB3 aabb3_from_tl(long double x,long double y,long double z,long double w2,long double h2,long double d2) {
            return aabb3(x+w2*0.5L,y+h2*0.5L,z+d2*0.5L,w2*0.5L,h2*0.5L,d2*0.5L);
        }
        static long double aabb3_left(AABB3 b)   { return b.cx-b.hw; }
        static long double aabb3_right(AABB3 b)  { return b.cx+b.hw; }
        static long double aabb3_bottom(AABB3 b) { return b.cy-b.hh; }
        static long double aabb3_top(AABB3 b)    { return b.cy+b.hh; }
        static long double aabb3_back(AABB3 b)   { return b.cz-b.hd; }
        static long double aabb3_front(AABB3 b)  { return b.cz+b.hd; }
        static Vec3  aabb3_centre(AABB3 b) { return v3(b.cx,b.cy,b.cz); }
        static Vec3  aabb3_size(AABB3 b)   { return v3(b.hw*2.0L,b.hh*2.0L,b.hd*2.0L); }
        static AABB3 aabb3_move(AABB3 b,Vec3 d)   { return aabb3(b.cx+d.x,b.cy+d.y,b.cz+d.z,b.hw,b.hh,b.hd); }
        static AABB3 aabb3_expand(AABB3 b,long double a) { return aabb3(b.cx,b.cy,b.cz,b.hw+a,b.hh+a,b.hd+a); }
        static bool aabb3_overlaps(AABB3 a,AABB3 b) {
            return de_abso(a.cx-b.cx)<(a.hw+b.hw) &&
                   de_abso(a.cy-b.cy)<(a.hh+b.hh) &&
                   de_abso(a.cz-b.cz)<(a.hd+b.hd);
        }
        static bool aabb3_contains_pt(AABB3 b,Vec3 p) {
            return p.x>=aabb3_left(b)&&p.x<=aabb3_right(b)&&
                   p.y>=aabb3_bottom(b)&&p.y<=aabb3_top(b)&&
                   p.z>=aabb3_back(b)&&p.z<=aabb3_front(b);
        }
        static Vec3 aabb3_mtv(AABB3 a,AABB3 b) {
            long double ox=(a.hw+b.hw)-de_abso(a.cx-b.cx);
            long double oy=(a.hh+b.hh)-de_abso(a.cy-b.cy);
            long double oz=(a.hd+b.hd)-de_abso(a.cz-b.cz);
            if (ox<=0.0L||oy<=0.0L||oz<=0.0L) return v3_zero();
            long double sx=a.cx<b.cx?-1.0L:1.0L,sy=a.cy<b.cy?-1.0L:1.0L,sz=a.cz<b.cz?-1.0L:1.0L;
            if (ox<=oy&&ox<=oz) return v3(ox*sx,0,0);
            if (oy<=ox&&oy<=oz) return v3(0,oy*sy,0);
            return v3(0,0,oz*sz);
        }
        static bool sphere_aabb3_overlaps(Sphere s,AABB3 b) {
            long double nx=de_clamp(s.cx,aabb3_left(b),aabb3_right(b));
            long double ny=de_clamp(s.cy,aabb3_bottom(b),aabb3_top(b));
            long double nz=de_clamp(s.cz,aabb3_back(b),aabb3_front(b));
            long double dx=s.cx-nx,dy=s.cy-ny,dz=s.cz-nz;
            return dx*dx+dy*dy+dz*dz < s.r*s.r;
        }

        // ---- Plane3 ----

        static Plane3 plane3(long double nx,long double ny,long double nz,long double d2) { return {nx,ny,nz,d2}; }
        static Plane3 plane3_from_pt_normal(Vec3 pt,Vec3 n) {
            Vec3 nv=v3_norm(n);
            return plane3(nv.x,nv.y,nv.z, nv.x*pt.x+nv.y*pt.y+nv.z*pt.z);
        }
        static Plane3 plane3_from_pts(Vec3 a,Vec3 b2,Vec3 c2) {
            return plane3_from_pt_normal(a, v3_norm(v3_cross(v3_sub(b2,a),v3_sub(c2,a))));
        }
        static long double plane3_dist(Plane3 pl,Vec3 p) { return pl.nx*p.x+pl.ny*p.y+pl.nz*p.z-pl.d; }
        static Vec3 plane3_project_pt(Plane3 pl,Vec3 p)  {
            long double d=plane3_dist(pl,p);
            return v3(p.x-pl.nx*d,p.y-pl.ny*d,p.z-pl.nz*d);
        }
        static Vec3 plane3_normal(Plane3 pl)   { return v3(pl.nx,pl.ny,pl.nz); }
        static bool plane3_side(Plane3 pl,Vec3 p) { return plane3_dist(pl,p)>=0.0L; }

        // ---- Ray3 ----

        static RayHit3 rayhit3_none() { return {false,1.0L,0,0,0}; }
        static Ray3 ray3(long double ox,long double oy,long double oz,long double dx,long double dy,long double dz) {
            return {ox,oy,oz,dx,dy,dz};
        }
        static Ray3 ray3_from_pts(Vec3 origin,Vec3 target) {
            Vec3 d=v3_norm(v3_sub(target,origin));
            return ray3(origin.x,origin.y,origin.z,d.x,d.y,d.z);
        }
        static Vec3 ray3_at(Ray3 r,long double t) { return v3(r.ox+r.dx*t,r.oy+r.dy*t,r.oz+r.dz*t); }

        static RayHit3 ray3_vs_sphere(Ray3 r,Sphere s) {
            long double fx=r.ox-s.cx,fy=r.oy-s.cy,fz=r.oz-s.cz;
            long double qa=r.dx*r.dx+r.dy*r.dy+r.dz*r.dz;
            long double qb=2.0L*(fx*r.dx+fy*r.dy+fz*r.dz);
            long double qc=fx*fx+fy*fy+fz*fz-s.r*s.r;
            long double disc=qb*qb-4.0L*qa*qc;
            if (disc<0.0L) return rayhit3_none();
            long double sq=de_sqrt(disc),t1=(-qb-sq)/(2.0L*qa),t2=(-qb+sq)/(2.0L*qa);
            long double tt=t1<0.0L?t2:t1;
            if (tt<0.0L) return rayhit3_none();
            long double hx=r.ox+r.dx*tt,hy=r.oy+r.dy*tt,hz=r.oz+r.dz*tt;
            long double nl=de_sqrt((hx-s.cx)*(hx-s.cx)+(hy-s.cy)*(hy-s.cy)+(hz-s.cz)*(hz-s.cz));
            return {true,tt,(hx-s.cx)/nl,(hy-s.cy)/nl,(hz-s.cz)/nl};
        }
        static RayHit3 ray3_vs_aabb3(Ray3 r,AABB3 b) {
            long double tmin=0.0L,tmax=1e30L,nx=0.0L,ny=0.0L,nz=0.0L;
            #define DE_SLAB(ro,rd,lo,hi,nnx,nny,nnz) \
                if (de_abso(rd)<1e-7L) { if (ro<lo||ro>hi) return rayhit3_none(); } \
                else { long double _t1=(lo-ro)/rd,_t2=(hi-ro)/rd; \
                       if (_t1>_t2){long double _t=_t1;_t1=_t2;_t2=_t;} \
                       if (_t1>tmin){tmin=_t1;nx=nnx;ny=nny;nz=nnz;} \
                       if (_t2<tmax) tmax=_t2; if(tmin>tmax) return rayhit3_none(); }
            DE_SLAB(r.ox,r.dx,aabb3_left(b), aabb3_right(b), r.dx>0?-1:1,0,0)
            DE_SLAB(r.oy,r.dy,aabb3_bottom(b),aabb3_top(b),  0,r.dy>0?-1:1,0)
            DE_SLAB(r.oz,r.dz,aabb3_back(b),  aabb3_front(b),0,0,r.dz>0?-1:1)
            #undef DE_SLAB
            if (tmin<0.0L) return rayhit3_none();
            return {true,tmin,nx,ny,nz};
        }
        static RayHit3 ray3_vs_plane3(Ray3 r,Plane3 pl) {
            long double denom=pl.nx*r.dx+pl.ny*r.dy+pl.nz*r.dz;
            if (de_abso(denom)<1e-7L) return rayhit3_none();
            long double t=(pl.d-(pl.nx*r.ox+pl.ny*r.oy+pl.nz*r.oz))/denom;
            if (t<0.0L) return rayhit3_none();
            long double sx=denom<0.0L?1.0L:-1.0L;
            return {true,t,pl.nx*sx,pl.ny*sx,pl.nz*sx};
        }

        // ============================================================
        //  net  — TCP client/server, UDP, non-blocking sockets, HTTP GET
        //  Platform: POSIX (Linux/macOS) + Winsock2 (Windows)
        //  Windows programs must link ws2_32: add  // @eris_link ws2_32
        //  to any raw{} block, or it is added automatically here.
        // ============================================================

        // @eris_link ws2_32

        #ifdef _WIN32
            #ifndef WIN32_LEAN_AND_MEAN
                #define WIN32_LEAN_AND_MEAN
            #endif
            #include <winsock2.h>
            #include <ws2tcpip.h>
            #include <cstring>
            typedef SOCKET        de_sock_t;
            typedef int           de_socklen_t;
            static const de_sock_t DE_INVALID_SOCK = INVALID_SOCKET;
            static int de_sock_error() { return WSAGetLastError(); }
            static bool de_would_block(int e) { return e == WSAEWOULDBLOCK; }
            static void de_net_close(de_sock_t s) { closesocket(s); }
            static void de_net_set_nonblock(de_sock_t s) {
                u_long mode = 1;
                ioctlsocket(s, FIONBIO, &mode);
            }
        #else
            #include <sys/types.h>
            #include <sys/socket.h>
            #include <netinet/in.h>
            #include <netdb.h>
            #include <arpa/inet.h>
            #include <cstring>
            #include <fcntl.h>
            #include <errno.h>
            typedef int           de_sock_t;
            typedef socklen_t     de_socklen_t;
            static const de_sock_t DE_INVALID_SOCK = -1;
            static int de_sock_error() { return errno; }
            static bool de_would_block(int e) { return e == EAGAIN || e == EWOULDBLOCK; }
            static void de_net_close(de_sock_t s) { ::close(s); }
            static void de_net_set_nonblock(de_sock_t s) {
                int flags = fcntl(s, F_GETFL, 0);
                if (flags >= 0) fcntl(s, F_SETFL, flags | O_NONBLOCK);
            }
        #endif

        //  One-time Winsock initialisation (no-op on POSIX) 
        static bool de_net_inited = false;
        static void de_net_init() {
            if (de_net_inited) return;
            de_net_inited = true;
            #ifdef _WIN32
                WSADATA wd;
                WSAStartup(MAKEWORD(2, 2), &wd);
            #endif
        }

        //  Socket handle pool 
        // Eris code works with integer socket IDs (0..DE_SOCK_MAX-1).
        // -1 is the "invalid / closed" sentinel visible to Eris.

        static const int DE_SOCK_MAX = 64;

        struct De_SockSlot {
            de_sock_t fd      = DE_INVALID_SOCK;
            bool      udp     = false;  // true = SOCK_DGRAM, false = SOCK_STREAM
            bool      server  = false;  // true = listening TCP socket
        };

        static De_SockSlot de_socks[DE_SOCK_MAX];
        static bool        de_socks_inited = false;

        static void de_socks_ensure_init() {
            if (de_socks_inited) return;
            de_socks_inited = true;
            for (int i = 0; i < DE_SOCK_MAX; i++)
                de_socks[i].fd = DE_INVALID_SOCK;
        }

        static int de_sock_alloc() {
            de_socks_ensure_init();
            for (int i = 0; i < DE_SOCK_MAX; i++)
                if (de_socks[i].fd == DE_INVALID_SOCK) return i;
            return -1;
        }

        static bool de_sock_valid(int id) {
            return id >= 0 && id < DE_SOCK_MAX &&
                   de_socks[id].fd != DE_INVALID_SOCK;
        }

        //  Address helpers 
        // Resolve host:port into a sockaddr_in.  Works for both IPv4 names and
        // numeric strings.  Returns true on success.
        static bool de_resolve(const std::string& host, uint16_t port,
                               sockaddr_in& out) {
            de_net_init();
            memset(&out, 0, sizeof(out));
            out.sin_family = AF_INET;
            out.sin_port   = htons(port);

            #ifdef _WIN32
                out.sin_addr.s_addr = inet_addr(host.c_str());
                if (out.sin_addr.s_addr == INADDR_NONE) {
                    struct hostent* he = gethostbyname(host.c_str());
                    if (!he) return false;
                    memcpy(&out.sin_addr, he->h_addr_list[0], he->h_length);
                }
            #else
                struct addrinfo hints{}, *res = nullptr;
                hints.ai_family   = AF_INET;
                hints.ai_socktype = SOCK_STREAM;
                if (getaddrinfo(host.c_str(), nullptr, &hints, &res) != 0)
                    return false;
                out.sin_addr = reinterpret_cast<sockaddr_in*>(res->ai_addr)->sin_addr;
                freeaddrinfo(res);
            #endif
            return true;
        }

        //  TCP 

        // Open a non-blocking TCP connection to host:port.
        // Returns a socket ID (>= 0) or -1 on failure.
        // The connection may still be in progress; use net_tcp_connected() to check.
        static int32_t de_net_tcp_connect(const std::string& host, int32_t port) {
            de_net_init();
            sockaddr_in addr;
            if (!de_resolve(host, (uint16_t)port, addr)) return -1;

            de_sock_t fd = socket(AF_INET, SOCK_STREAM, 0);
            if (fd == DE_INVALID_SOCK) return -1;

            de_net_set_nonblock(fd);

            int r = connect(fd, (sockaddr*)&addr, sizeof(addr));
            #ifdef _WIN32
                bool in_progress = (r == SOCKET_ERROR &&
                                    WSAGetLastError() == WSAEWOULDBLOCK);
            #else
                bool in_progress = (r == -1 && errno == EINPROGRESS);
            #endif
            if (r != 0 && !in_progress) {
                de_net_close(fd);
                return -1;
            }

            int id = de_sock_alloc();
            if (id < 0) { de_net_close(fd); return -1; }
            de_socks[id].fd     = fd;
            de_socks[id].udp    = false;
            de_socks[id].server = false;
            return (int32_t)id;
        }

        // Check whether a non-blocking connect has completed.
        // Returns true once connected; still returns true if already connected.
        static bool de_net_tcp_connected(int32_t id) {
            if (!de_sock_valid(id)) return false;
            de_sock_t fd = de_socks[id].fd;

            fd_set ws;
            FD_ZERO(&ws);
            FD_SET(fd, &ws);
            struct timeval tv = {0, 0};

            #ifdef _WIN32
                int n = select(0, nullptr, &ws, nullptr, &tv);
            #else
                int n = select((int)fd + 1, nullptr, &ws, nullptr, &tv);
            #endif
            if (n <= 0) return false;

            int err = 0;
            de_socklen_t len = sizeof(err);
            getsockopt(fd, SOL_SOCKET, SO_ERROR, (char*)&err, &len);
            return err == 0;
        }

        // Open a TCP server socket bound to port on all interfaces.
        // Returns a socket ID or -1.  Call net_tcp_accept() each frame.
        static int32_t de_net_tcp_listen(int32_t port, int32_t backlog) {
            de_net_init();
            de_sock_t fd = socket(AF_INET, SOCK_STREAM, 0);
            if (fd == DE_INVALID_SOCK) return -1;

            int yes = 1;
            setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));

            sockaddr_in addr{};
            addr.sin_family      = AF_INET;
            addr.sin_port        = htons((uint16_t)port);
            addr.sin_addr.s_addr = INADDR_ANY;

            if (bind(fd, (sockaddr*)&addr, sizeof(addr)) != 0 ||
                listen(fd, backlog > 0 ? backlog : 8) != 0) {
                de_net_close(fd);
                return -1;
            }

            de_net_set_nonblock(fd);

            int id = de_sock_alloc();
            if (id < 0) { de_net_close(fd); return -1; }
            de_socks[id].fd     = fd;
            de_socks[id].server = true;
            de_socks[id].udp    = false;
            return (int32_t)id;
        }

        // Accept one pending TCP connection from a listening socket.
        // Returns a new socket ID or -1 if no connection is waiting.
        static int32_t de_net_tcp_accept(int32_t server_id) {
            if (!de_sock_valid(server_id) || !de_socks[server_id].server)
                return -1;

            sockaddr_in client_addr{};
            de_socklen_t len = sizeof(client_addr);
            de_sock_t client_fd = accept(de_socks[server_id].fd,
                                         (sockaddr*)&client_addr, &len);
            if (client_fd == DE_INVALID_SOCK) return -1;

            de_net_set_nonblock(client_fd);

            int id = de_sock_alloc();
            if (id < 0) { de_net_close(client_fd); return -1; }
            de_socks[id].fd     = client_fd;
            de_socks[id].server = false;
            de_socks[id].udp    = false;
            return (int32_t)id;
        }

        //  Send / receive 

        // Send bytes from a string over a TCP socket.
        // Returns the number of bytes actually sent, or -1 on error.
        static int32_t de_net_send(int32_t id, const std::string& data) {
            if (!de_sock_valid(id) || de_socks[id].udp) return -1;
            if (data.empty()) return 0;
            int r = (int)send(de_socks[id].fd, data.c_str(),
                              (int)data.size(), 0);
            return (int32_t)(r >= 0 ? r : -1);
        }

        // Receive up to max_bytes bytes from a TCP socket into a string.
        // Returns "" if nothing available yet (non-blocking, EAGAIN/EWOULDBLOCK).
        // Returns a string starting with '\x01' followed by the error code
        // on hard failure — callers should check net_ok() after recv.
        static bool de_net_recv_ok = true;
        static std::string de_net_recv(int32_t id, int32_t max_bytes) {
            de_net_recv_ok = true;
            if (!de_sock_valid(id) || de_socks[id].udp) {
                de_net_recv_ok = false;
                return "";
            }
            if (max_bytes <= 0) max_bytes = 4096;
            std::string buf(max_bytes, '\0');
            int r = (int)recv(de_socks[id].fd, &buf[0], max_bytes, 0);
            if (r > 0) {
                buf.resize(r);
                return buf;
            }
            if (r == 0) {
                // Peer closed connection gracefully
                de_net_recv_ok = false;
                return "";
            }
            int err = de_sock_error();
            if (de_would_block(err)) return "";  // nothing ready yet — not an error
            de_net_recv_ok = false;
            return "";
        }

        static bool de_net_recv_was_ok() { return de_net_recv_ok; }

        // UDP

        // Open a UDP socket optionally bound to a local port (0 = any port).
        static int32_t de_net_udp_open(int32_t local_port) {
            de_net_init();
            de_sock_t fd = socket(AF_INET, SOCK_DGRAM, 0);
            if (fd == DE_INVALID_SOCK) return -1;

            de_net_set_nonblock(fd);

            if (local_port > 0) {
                sockaddr_in addr{};
                addr.sin_family      = AF_INET;
                addr.sin_port        = htons((uint16_t)local_port);
                addr.sin_addr.s_addr = INADDR_ANY;
                if (bind(fd, (sockaddr*)&addr, sizeof(addr)) != 0) {
                    de_net_close(fd);
                    return -1;
                }
            }

            int id = de_sock_alloc();
            if (id < 0) { de_net_close(fd); return -1; }
            de_socks[id].fd  = fd;
            de_socks[id].udp = true;
            return (int32_t)id;
        }

        // Send a UDP datagram to host:port.
        // Returns bytes sent or -1.
        static int32_t de_net_udp_send(int32_t id, const std::string& host,
                                        int32_t port, const std::string& data) {
            if (!de_sock_valid(id) || !de_socks[id].udp) return -1;
            sockaddr_in addr;
            if (!de_resolve(host, (uint16_t)port, addr)) return -1;
            int r = (int)sendto(de_socks[id].fd,
                                data.c_str(), (int)data.size(), 0,
                                (sockaddr*)&addr, sizeof(addr));
            return (int32_t)(r >= 0 ? r : -1);
        }

        // Receive one UDP datagram.  Returns the data, or "" if nothing waiting.
        // Fills sender_host and sender_port if provided (pass nullptr to ignore).
        static std::string de_net_udp_recv(int32_t id, int32_t max_bytes,
                                            std::string* sender_host,
                                            int32_t*     sender_port) {
            if (!de_sock_valid(id) || !de_socks[id].udp) return "";
            if (max_bytes <= 0) max_bytes = 65536;

            sockaddr_in src{};
            de_socklen_t src_len = sizeof(src);
            std::string buf(max_bytes, '\0');

            int r = (int)recvfrom(de_socks[id].fd, &buf[0], max_bytes, 0,
                                   (sockaddr*)&src, &src_len);
            if (r <= 0) return "";
            buf.resize(r);

            if (sender_host) {
                char tmp[INET_ADDRSTRLEN] = {};
                inet_ntop(AF_INET, &src.sin_addr, tmp, sizeof(tmp));
                *sender_host = tmp;
            }
            if (sender_port) *sender_port = ntohs(src.sin_port);
            return buf;
        }

        // Close
        static void de_net_socket_close(int32_t id) {
            if (!de_sock_valid(id)) return;
            de_net_close(de_socks[id].fd);
            de_socks[id].fd = DE_INVALID_SOCK;
        }

        // Peer address
        // Returns the remote IP address string for a connected TCP socket.
        static std::string de_net_peer_ip(int32_t id) {
            if (!de_sock_valid(id)) return "";
            sockaddr_in addr{};
            de_socklen_t len = sizeof(addr);
            if (getpeername(de_socks[id].fd, (sockaddr*)&addr, &len) != 0)
                return "";
            char buf[INET_ADDRSTRLEN] = {};
            inet_ntop(AF_INET, &addr.sin_addr, buf, sizeof(buf));
            return buf;
        }

        static int32_t de_net_peer_port(int32_t id) {
            if (!de_sock_valid(id)) return -1;
            sockaddr_in addr{};
            de_socklen_t len = sizeof(addr);
            if (getpeername(de_socks[id].fd, (sockaddr*)&addr, &len) != 0)
                return -1;
            return ntohs(addr.sin_port);
        }

        // HTTP GET (synchronous, blocking)
        // Performs a blocking HTTP/1.0 GET request.
        // Returns the response body on success, "" on any error.
        // Suitable for asset fetching at startup; do NOT call in a game loop.
        static std::string de_net_http_get(const std::string& host,
                                            int32_t port,
                                            const std::string& path) {
            de_net_init();
            sockaddr_in addr;
            if (!de_resolve(host, (uint16_t)port, addr)) return "";

            de_sock_t fd = socket(AF_INET, SOCK_STREAM, 0);
            if (fd == DE_INVALID_SOCK) return "";

            if (connect(fd, (sockaddr*)&addr, sizeof(addr)) != 0) {
                de_net_close(fd);
                return "";
            }

            // Blocking send of HTTP/1.0 request (no keep-alive, no chunking)
            std::string req = "GET " + path + " HTTP/1.0\r\n"
                              "Host: " + host + "\r\n"
                              "Connection: close\r\n"
                              "\r\n";
            send(fd, req.c_str(), (int)req.size(), 0);

            // Read full response
            std::string response;
            char chunk[4096];
            for (;;) {
                int r = (int)recv(fd, chunk, sizeof(chunk), 0);
                if (r <= 0) break;
                response.append(chunk, r);
            }
            de_net_close(fd);

            // Strip HTTP headers (everything before the blank line)
            size_t body_start = response.find("\r\n\r\n");
            if (body_start == std::string::npos) return response;
            return response.substr(body_start + 4);
        }

        // Eris-callable wrappers

        // Initialise the networking subsystem (safe to call multiple times).
        static void    net_init()  { de_net_init(); }

        // TCP client: connect to host:port (non-blocking).
        // Returns socket ID >= 0 on success, -1 on failure.
        static int32_t net_tcp_connect(std::string host, int32_t port) {
            return de_net_tcp_connect(host, port);
        }

        // Returns true once a non-blocking connect has completed successfully.
        static bool    net_tcp_connected(int32_t id) {
            return de_net_tcp_connected(id);
        }

        // TCP server: bind and listen on port.
        // Returns socket ID or -1.
        static int32_t net_tcp_listen(int32_t port) {
            return de_net_tcp_listen(port, 8);
        }

        // Accept one incoming TCP connection from a listening socket.
        // Returns new socket ID or -1 if no connection is waiting.
        static int32_t net_tcp_accept(int32_t server_id) {
            return de_net_tcp_accept(server_id);
        }

        // Send a string over a TCP socket.
        // Returns bytes sent or -1.
        static int32_t net_send(int32_t id, std::string data) {
            return de_net_send(id, data);
        }

        // Receive up to max_bytes from a TCP socket (non-blocking).
        // Returns "" if nothing available yet; check net_recv_ok() for errors.
        static std::string net_recv(int32_t id, int32_t max_bytes) {
            return de_net_recv(id, max_bytes);
        }

        // Returns false if the last net_recv() call encountered a hard error
        // (not just "nothing available yet").  True = clean.
        static bool net_recv_ok() { return de_net_recv_was_ok(); }

        // UDP: open a socket, optionally bound to local_port (0 = OS-assigned).
        static int32_t net_udp_open(int32_t local_port) {
            return de_net_udp_open(local_port);
        }

        // UDP: send data to host:port.  Returns bytes sent or -1.
        static int32_t net_udp_send(int32_t id, std::string host,
                                     int32_t port, std::string data) {
            return de_net_udp_send(id, host, port, data);
        }

        // UDP: receive one datagram.  Returns the payload or "" if none waiting.
        static std::string net_udp_recv(int32_t id, int32_t max_bytes) {
            return de_net_udp_recv(id, max_bytes, nullptr, nullptr);
        }

        // Close any socket (TCP or UDP).
        static void net_close(int32_t id) { de_net_socket_close(id); }

        // Get the remote IP string for a connected TCP socket.
        static std::string net_peer_ip(int32_t id) { return de_net_peer_ip(id); }

        // Get the remote port for a connected TCP socket.
        static int32_t net_peer_port(int32_t id) { return de_net_peer_port(id); }

        // Blocking HTTP GET.  Returns the response body or "" on failure.
        // Call at startup only, not inside a game loop.
        static std::string net_http_get(std::string host, int32_t port,
                                         std::string path) {
            return de_net_http_get(host, port, path);
        }
    )ERIS_STDLIB";
}