# DeLang

DeLang is a compiled language that transpiles to C++. It is designed to be terse, explicit, and close to the metal — a thin layer over C++ that removes the boilerplate while keeping the performance. The compiler parses `.de` source files, generates a single `.cpp` translation unit, and immediately invokes `clang++` or `g++` to produce a native binary that runs on the spot.

DeLang is purpose-built for games. A full game library is baked directly into the compiler — windowing, software rendering, input, audio, noise, tweening, tilemaps, particles, UI, camera, timers, and more — available in every program without any imports or setup.

---

## Building the Compiler

```bash
clang++ -std=c++26 -O2 -Wall -Wno-unused-variable -Wno-unused-function main.cpp lexer.cpp parser.cpp stdlib.cpp glib.cpp gwlib.cpp -o delang
```

```bash
g++ -std=c++20 -O2 -Wall -Wno-unused-variable -Wno-unused-function main.cpp lexer.cpp parser.cpp stdlib.cpp glib.cpp gwlib.cpp -o delang
```

FreeType is required for TTF font loading on Linux. On Ubuntu/Debian: `sudo apt install libfreetype6-dev`.

For cross-compiling to Windows from Linux, MinGW is also required: `sudo apt install mingw-w64`.

### Compiler source files

| File | Purpose |
|------|---------|
| `lexer.cpp / .hpp` | Tokeniser |
| `parser.cpp / .hpp` | Parser and C++ code generator |
| `stdlib.cpp / .hpp` | Standard library preamble: math, vectors, physics, time, RNG, file I/O, save data |
| `glib.cpp / .hpp` | Game library — Linux (X11 window, ffplay audio) |
| `gwlib.cpp / .hpp` | Game library — Windows (Win32 window, waveOut audio) |
| `main.cpp` | Compiler driver |

---

## Usage

```bash
./delang game.de              # compile and run immediately (Linux)
./delang game.de --windows    # cross-compile for Windows — produces game.exe, does not run it
./delang game.de -o mygame    # compile to a named binary (Linux: runs it; Windows: saves mygame.exe)
./delang game.de --emit       # print generated C++ to stdout without compiling
```

### Platform differences

Linux and Windows builds use different compiler standards and toolchains:

| | Linux | Windows |
|--|-------|---------|
| Compiler | `clang++` or `g++` | `x86_64-w64-mingw32-g++` |
| C++ standard | C++26 | C++20 |
| After build | Binary runs immediately, then is deleted | `.exe` saved to disk, not executed |
| Runtime deps | None (native binary) | None — statically linked, no DLLs required |

The `.exe` produced by `--windows` is a fully self-contained binary. It does not require `libstdc++-6.dll`, `libgcc_s_seh-1.dll`, or any other MinGW runtime DLL. It runs on any Windows machine and through compatibility layers such as Wine or Bottles.

DeLang programs have no explicit `main()`. All top-level statements outside any function body are the program entry point — they compile directly into `int main()`. Functions and constants declared at the top level compile to free functions and `constexpr` globals above `main`.

```de
// hello.de
out "Hello, world!";
```

---

## Type System

Every type keyword is **reserved** — it cannot be used as a variable name, parameter name, or function name anywhere in the program.

| DeLang | C++ equivalent | Notes |
|--------|---------------|-------|
| `i` | `int32_t` | Default integer |
| `i8` | `int8_t` | |
| `i16` | `int16_t` | |
| `i32` | `int32_t` | Alias for `i` |
| `i64` | `int64_t` | |
| `u` | `uint32_t` | Default unsigned |
| `u8` | `uint8_t` | |
| `u16` | `uint16_t` | |
| `u32` | `uint32_t` | Alias for `u` |
| `u64` | `uint64_t` | |
| `f` | `float` | 32-bit float |
| `d` | `double` | 64-bit float |
| `ld` | `long double` | |
| `l` | `long` | |
| `ll` | `long long` | |
| `b` | `bool` | |
| `s` | `std::string` | |
| `v` | `void` | Return type only |

---

## Variables

```de
i score  = 0;
f speed  = 1.5;
b alive  = true;
s name   = "player";
u color  = 0xFF8800;
```

Type keyword first, then the name, then `=` and an initialiser. There is no `auto` — types are always explicit.

---

## Constants

```de
const i TILE_SIZE = 32;
const f PI_APPROX = 3.14159;
```

`const` emits `constexpr` and is file-scope only. Only numeric and boolean types are valid — `const s` is illegal because `constexpr std::string` is not supported. To define a constant string, use a function:

```de
fn s game_title() { ret "My Game"; }
```

---

## Operators

### Arithmetic and assignment

Standard: `+` `-` `*` `/` `%`

Compound assignment: `+=` `-=` `*=` `/=` `%=` `&=` `|=` `^=` `<<=` `>>=`

Increment / decrement: `++` `--` (both prefix and postfix)

### Comparison

DeLang uses keyword operators. The symbols `==`, `!=`, `<`, `<=`, `>`, `>=` are not valid in DeLang code (they are valid inside `raw{}` C++ blocks).

| DeLang | Meaning |
|--------|---------|
| `eq` | equal |
| `neq` | not equal |
| `lt` | less than |
| `lte` | less than or equal |
| `gt` | greater than |
| `gte` | greater than or equal |

### Logical

| DeLang | C++ |
|--------|-----|
| `and` | `&&` |
| `or` | `\|\|` |
| `not` | `!` |

### Bitwise

| DeLang | C++ |
|--------|-----|
| `bnd` | `&` |
| `bor` | `\|` |
| `bxor` | `^` |
| `bnot` | `~` |
| `shl` | `<<` |
| `shr` | `>>` |

### Hex literals

```de
u col  = 0xFF8800;
i mask = 0x0F;
u big  = 0xDEADBEEF;
```

### Type casting

`cast(type)` emits a C-style cast. It truncates — it does not round.

```de
i n     = cast(i) 3.9;                   // → 3
f ratio = cast(f) count / cast(f) total;
ld val  = cast(ld) some_int;
```

Use `round()` from the math library first if you need nearest-integer behaviour.

---

## Control Flow

### `chk` / `el`

```de
chk (hp lt 20) {
    heal();
} el {
    attack();
}
```

`el` can be followed directly by another `chk` for chained conditions:

```de
chk (state eq 0) {
    run_menu();
} el chk (state eq 1) {
    run_game();
} el {
    run_over();
}
```

### `match` / `case`

Integer match compiles to a `switch`. String match compiles to a chain of `if`/`else if`. Both include an implicit `break` after each case block.

```de
// Integer
match (dir) {
    case 0 { move_up(); }
    case 1 { move_down(); }
    case 2 { move_left(); }
    case 3 { move_right(); }
}

// String
match (cmd) {
    case "fire" { shoot(); }
    case "jump" { jump(); }
}
```

`brk` inside a case block is an explicit break. A `case` without braces falls through to the next case (integer match only).

### `lp` — while loop

```de
lp (win_is_open()) {
    update();
    render();
}

lp (true) {
    chk (done) { brk; }
    process();
}
```

### `flp` — for loop

```de
flp (i k = 0; k lt 10; k++) {
    process(k);
}

flp (i k = 100; k gte 0; k -= 5) {
    draw_tick(k);
}
```

The increment slot accepts any assignment expression: full assignment, compound assignment, or `++`/`--`.

### `brk` and `cnt`

`brk` breaks out of the current loop or case. `cnt` continues to the next iteration.

> **Warning:** `cnt` is a reserved keyword. Never name a variable `cnt`.

---

## Functions

```de
fn i add(i x, i y) {
    ret x + y;
}

fn v log_score(s prefix, i score) {
    out prefix;
    out score;
}
```

- `fn` declares a function. The return type follows immediately.
- `ret` returns a value. Void functions (`v`) use bare `ret;` or fall off the end.
- Functions are forward-declared automatically by the code generator, so call order does not matter within a file.

### Reference parameters

Append `&` to pass by reference:

```de
fn v swap(i& ax, i& ay) {
    i tmp = ax;
    ax = ay;
    ay = tmp;
}
```

---

## Structs

Declared with `str`. `str` is a reserved keyword.

```de
str Bullet {
    f x;
    f y;
    f vx;
    f vy;
    b alive;
};
```

Structs have no constructors. Initialise fields manually or through a factory function:

```de
fn Bullet bullet_make(f x, f y, f vx, f vy) {
    Bullet bul;
    bul.x  = x;   bul.y  = y;
    bul.vx = vx;  bul.vy = vy;
    bul.alive = true;
    ret bul;
}
```

Fields are accessed with `.`. Structs can be passed by value or by reference.

---

## Enums

```de
en State {
    ST_MENU = 0,
    ST_PLAY = 1,
    ST_OVER = 2
};

i cur = State.ST_MENU;

chk (cur eq State.ST_PLAY) {
    run_game();
}
```

Member access uses `EnumName.MEMBER` in source. The generated C++ emits `EnumName::MEMBER`. Enums are typed as `int32_t`.

---

## Arrays

### Fixed-size arrays

```de
i[10] scores;
f[3]  rgb;
scores[0] = 100;
```

Emits a C-style array. Size must be a compile-time constant.

### Dynamic arrays

Type followed by `[]` declares a `std::vector`:

```de
u[] pixels;
i[] path;
```

### Array builtins

| Builtin | Description |
|---------|-------------|
| `arr_push(a, v)` | Append a value |
| `arr_pop(a)` | Remove the last element |
| `arr_size(a)` | Number of elements → `i` |
| `arr_empty(a)` | True if empty → `b` |
| `arr_front(a)` | First element (reference) |
| `arr_back(a)` | Last element (reference) |
| `arr_clear(a)` | Remove all elements |
| `arr_resize(a, n)` | Resize to n elements |
| `arr_reserve(a, n)` | Reserve capacity |
| `arr_insert(a, idx, v)` | Insert at index |
| `arr_remove(a, idx)` | Remove element at index |
| `arr_fill(a, n, v)` | Assign n copies of v |
| `arr_sort(a)` | Sort ascending |
| `arr_rev(a)` | Reverse in place |
| `arr_contains(a, v)` | True if v is present → `b` |

---

## String Builtins

These are the only string operations available. There is no string library beyond these compiler-level builtins.

| Builtin | Returns | Description |
|---------|---------|-------------|
| `len(s)` | `i` | Length of string |
| `substr(s, start, len)` | `s` | Substring |
| `find(s, sub)` | `i` | Index of sub, or -1 if not found |
| `ord(s)` | `i` | ASCII value of the first character |
| `chr(n)` | `s` | Single-character string from ASCII code |
| `fmt(n)` | `s` | Integer to string |
| `num(s)` | `i` | Parse string to integer |
| `numf(s)` | `f` | Parse string to float |
| `numd(s)` | `d` | Parse string to double |

---

## I/O

`out` prints to stdout followed by a newline. Accepts any expression.

```de
out "hello";
out score;
out fmt(score);
```

`in` reads whitespace-delimited input from stdin into an existing variable:

```de
s name;
in name;
i n;
in n;
```

---

## `add` — File Inclusion

```de
add "mylib.de";
```

Processed at parse time. The file is compiled inline into the same translation unit. There are no include guards — each file must be added exactly once. The standard library and game library are injected automatically; never add them manually.

---

## `raw{}` — Inline C++ Blocks

`raw{}` embeds verbatim C++ into the generated output. Raw blocks are placed before `int main()`, making everything they define — functions, structs, statics, typedefs — globally visible to DeLang code.

```de
raw {
    #include <cstdio>

    static int32_t g_counter = 0;

    void    counter_inc()         { g_counter++; }
    int32_t counter_get()         { return g_counter; }
    void    counter_set(int32_t v){ g_counter = v; }
}

fn v tick()  { counter_inc(); }
fn i count() { ret counter_get(); }
```

### `@delang_link` pragma

If a raw block requires a library at link time:

```de
raw {
    // @delang_link X11
    #include <X11/Xlib.h>
}
```

The compiler scans generated C++ for this comment and appends `-lX11` to the compilation command. No manual linker flags needed.

### `@delang_cflag` pragma

For arbitrary compiler flags such as include search paths:

```de
raw {
    // @delang_cflag -I/usr/include/freetype2
    #include <ft2build.h>
}
```

### Mutable global state

Top-level DeLang variables land inside `int main()` and are invisible to all functions. All shared mutable state must live in `raw{}` as C++ `static` variables:

```de
raw {
    static int32_t g_hp    = 100;
    static int32_t g_maxhp = 100;

    void    hp_set(int32_t v) { g_hp = v; }
    int32_t hp_get()          { return g_hp; }
    float   hp_frac()         { return (float)g_hp / (float)g_maxhp; }
}

fn v damage(i amount) { hp_set(hp_get() - amount); }
fn b is_dead()        { ret hp_get() lte 0; }
```

This is the standard pattern for all shared game state in DeLang. Every non-trivial program uses it.

---

## Generated Code Structure

Understanding the code generator's output order helps avoid redefinition errors:

1. Standard library preamble (`stdlib.cpp`)
2. Raw blocks — in source order
3. Enum declarations
4. `const` declarations (`constexpr`)
5. Struct declarations
6. Function prototypes for all `fn` declarations
7. Function definitions
8. `int main() {` — all top-level non-declaration statements, in source order

---

## Standard Library

Built into the compiler. Available in every program without any `add` statement.

> **Name collision warning:** `sin`, `cos`, `tan`, `sqrt`, `floor`, `ceil`, `round`, `clamp`, `min`, `max`, `log`, `exp`, `pow`, `lerp` are defined as global inline functions. Do not define DeLang functions with these exact names.

---

### Math

All functions take and return `ld` (long double) unless noted.

**Constants** (zero-argument functions, not values):

`pi()` `tau()` `e()` `phi()` `sqrt2()` `deg2rad()` `rad2deg()`

**General arithmetic:**

| Function | Description |
|----------|-------------|
| `abso(x)` | Absolute value |
| `sign(x)` | Returns `i`: -1, 0, or 1 |
| `min(x, y)` | Minimum |
| `max(x, y)` | Maximum |
| `clamp(v, lo, hi)` | Clamp to range |
| `lerp(a, b, t)` | Linear interpolation |
| `smoothstep(lo, hi, x)` | Hermite interpolation |
| `smootherstep(lo, hi, x)` | Perlin's smoother version |
| `step(edge, x)` | 0 if x < edge, else 1 |
| `remap(v, il, ih, ol, oh)` | Remap from one range to another |
| `wrap(v, lo, hi)` | Wrap value into range |
| `fmod_manual(x, y)` | Floating-point modulo |
| `floor(x)` | Floor → `i` |
| `ceil(x)` | Ceiling → `i` |
| `round(x)` | Nearest integer → `i` |
| `fract(x)` | Fractional part |
| `sqrt(x)` | Square root |
| `cbrt(x)` | Cube root |
| `hypot(x, y)` | Hypotenuse |
| `fact(n)` | Factorial (takes `i`) |
| `exp(x)` | e^x |
| `log(x)` | Natural log |
| `log2(x)` | Log base 2 |
| `log10(x)` | Log base 10 |
| `logb(x, b)` | Log base b |
| `pow(base, ex)` | Power |

**Integer utilities:**

| Function | Returns | Description |
|----------|---------|-------------|
| `iabs(x)` | `i` | Absolute value |
| `imin(x, y)` | `i` | Minimum of two integers |
| `imax(x, y)` | `i` | Maximum of two integers |
| `iclamp(v, lo, hi)` | `i` | Clamp integer to range |
| `is_pow2(n)` | `b` | True if n is a power of two |
| `next_pow2(n)` | `i` | Next power of two ≥ n |

**Trigonometry:**

`sin(x)` `cos(x)` `tan(x)` `asin(x)` `acos(x)` `atan(x)` `atan2(y, x)` `to_rad(deg)` `to_deg(rad)` `angle_diff(from, to)` `angle_move(from, to, step)`

**Comparison with tolerance:**

`nearly_eq(a, b, eps)` → `b` · `nearly_zero(x, eps)` → `b`

---

### Vec2

2D vector with `ld` components. The `Vec2` struct has fields `x` and `y`.

**Construction:** `v2(x, y)` `v2_zero()` `v2_one()` `v2_up()` `v2_down()` `v2_left()` `v2_right()` `v2_from_angle(a)`

**Arithmetic:** `v2_add(a, b)` `v2_sub(a, b)` `v2_mul(a, scalar)` `v2_div(a, scalar)` `v2_neg(a)` `v2_scale(a, b)` (component-wise multiply)

**Geometry:**

| Function | Returns | Description |
|----------|---------|-------------|
| `v2_len(a)` | `ld` | Length |
| `v2_len_sq(a)` | `ld` | Length squared (cheaper than `v2_len`) |
| `v2_dist(a, b)` | `ld` | Distance between two points |
| `v2_dist_sq(a, b)` | `ld` | Distance squared |
| `v2_norm(a)` | `Vec2` | Normalised; returns zero vector if input is zero |
| `v2_norm_or(a, fallback)` | `Vec2` | Normalised, or fallback if zero |
| `v2_dot(a, b)` | `ld` | Dot product |
| `v2_cross(a, b)` | `ld` | 2D cross product (scalar) |
| `v2_perp(a)` | `Vec2` | Perpendicular vector (-y, x) |
| `v2_angle(a)` | `ld` | Angle in radians |
| `v2_angle_between(a, b)` | `ld` | Angle between two vectors |
| `v2_rotate(a, angle)` | `Vec2` | Rotate by angle in radians |
| `v2_project(a, b)` | `Vec2` | Project a onto b |
| `v2_reflect(a, n)` | `Vec2` | Reflect around normal n |
| `v2_move_toward(a, tgt, md)` | `Vec2` | Move toward target by at most md |
| `v2_eq(a, b)` | `b` | Exact equality |
| `v2_is_zero(a)` | `b` | True if both components are zero |

---

### Vec3

3D vector with `ld` components. The `Vec3` struct has fields `x`, `y`, `z`.

**Construction:** `v3(x, y, z)` `v3_zero()` `v3_one()` `v3_right()` `v3_up()` `v3_fwd()` `v3_left()` `v3_down()` `v3_back()`

**Arithmetic:** `v3_add` `v3_sub` `v3_mul(a, scalar)` `v3_div(a, scalar)` `v3_neg` `v3_scale(a, b)`

**Geometry:** `v3_len_sq` `v3_len` `v3_dist_sq` `v3_dist` `v3_norm` `v3_norm_or(a, fallback)` `v3_dot` `v3_cross` `v3_project` `v3_reflect` `v3_angle_between` `v3_lerp` `v3_slerp` `v3_move_toward` `v3_clamp(v, lo, hi)` `v3_eq` `v3_nearly_eq(a, b, eps)` `v3_is_zero`

---

### Calculus

Parametric curves, polynomial evaluation, finite difference formulas, and numerical integration.

#### Bézier Curves (2D)

```de
Vec2 p0 = v2(0.0, 0.0);
Vec2 p1 = v2(0.0, 10.0);
Vec2 p2 = v2(10.0, 0.0);
Vec2 p3 = v2(10.0, 10.0);

// Quadratic (3 control points)
Vec2 pt  = bezier_q(p0, p1, p2, 0.5);        // point at t
Vec2 tan = bezier_q_tan(p0, p1, p2, 0.5);    // tangent at t (unnormalised)

// Cubic (4 control points)
Vec2 pt2  = bezier_c(p0, p1, p2, p3, 0.5);
Vec2 tan2 = bezier_c_tan(p0, p1, p2, p3, 0.5);

// Catmull-Rom spline — passes through p1 and p2, p0/p3 guide the tangents
Vec2 cr = catmull_rom2(p0, p1, p2, p3, 0.5);
```

At `t=0` the curve sits on the first endpoint; at `t=1` on the last. The tangent functions return the analytic derivative, not a finite-difference approximation. Catmull-Rom is the standard choice when you have a series of known waypoints and need a smooth path through all of them.

#### Bézier Curves (3D)

```de
Vec3 a = v3(0.0, 0.0, 0.0);
Vec3 b2 = v3(0.0, 10.0, 0.0);
Vec3 c2 = v3(10.0, 10.0, 0.0);
Vec3 d2 = v3(10.0, 0.0, 0.0);

Vec3 pt3  = bezier3_q(a, b2, c2, 0.5);
Vec3 tan3 = bezier3_q_tan(a, b2, c2, 0.5);
Vec3 pt4  = bezier3_c(a, b2, c2, d2, 0.5);
Vec3 tan4 = bezier3_c_tan(a, b2, c2, d2, 0.5);
Vec3 cr3  = catmull_rom3(a, b2, c2, d2, 0.5);
```

#### Polynomial Evaluation

Coefficients are stored in a `ld[]` from lowest to highest degree: `c[0] + c[1]*x + c[2]*x² + ...`. Evaluation uses Horner's method.

```de
ld[] poly;
arr_push(poly, 1.0);   // constant  1
arr_push(poly, 2.0);   // 2x
arr_push(poly, 1.0);   // x^2
// p(x) = (x+1)^2

ld val  = poly_eval(poly, 3.0);         // p(3) = 16
ld deriv = poly_deriv_eval(poly, 3.0);  // p'(3) = 8  (analytic derivative)
```

#### Finite Differences

All take sampled values and a step size `h`. Useful when you have a function evaluated at discrete points rather than a closed form.

| Function | Description |
|----------|-------------|
| `deriv_fwd(y0, y1, h)` | Forward difference — O(h) accuracy |
| `deriv_back(ym1, y0, h)` | Backward difference — O(h) accuracy |
| `deriv_cent(ym1, yp1, h)` | Central difference — O(h²) accuracy |
| `deriv2_cent(ym1, y0, yp1, h)` | Second derivative — central difference |

```de
// f(x) = x^2 sampled at x=2,3,4 with h=1
ld d1 = deriv_cent(4.0, 16.0, 1.0);    // f'(3) = 6.0  (exact for quadratics)
ld d2 = deriv2_cent(4.0, 9.0, 16.0, 1.0); // f''(3) = 2.0
```

#### Numerical Integration

Both functions take a `ld[]` of evenly-spaced function samples and a step size `dx`.

| Function | Description |
|----------|-------------|
| `integrate_trap(y[], dx)` | Trapezoidal rule — O(h²) per step |
| `integrate_simp(y[], dx)` | Simpson's 1/3 rule — O(h⁴) per step, exact for cubics |

```de
ld[] y;
arr_push(y, 0.0);
arr_push(y, 1.0);
arr_push(y, 4.0);
arr_push(y, 9.0);
arr_push(y, 16.0);
// samples of x^2 at x=0,1,2,3,4 with dx=1

ld trap = integrate_trap(y, 1.0);   // 22.0    (slight overestimate)
ld simp = integrate_simp(y, 1.0);   // 21.333  (exact = 64/3)
```

Simpson's automatically uses the largest odd-count prefix if an even number of samples is given.

---

### Linear Algebra

Matrix types `Mat2`, `Mat3`, `Mat4`, and quaternion `Quat`. All matrices are row-major. Element access: `mat4_get(m, row, col)`.

#### Mat2

```de
Mat2 id    = mat2_id();
Mat2 rot   = mat2_rot(angle);           // angle in radians
Mat2 sc    = mat2_scale(sx, sy);
Mat2 prod  = mat2_mul(a, b);
Mat2 inv   = mat2_inv(m);
Mat2 trans = mat2_transpose(m);
ld   det   = mat2_det(m);
Vec2 out   = mat2_mul_v2(m, v);
ld   elem  = mat2_get(m, row, col);
```

#### Mat3

```de
Mat3 id    = mat3_id();
Mat3 rx    = mat3_rot_x(angle);
Mat3 ry    = mat3_rot_y(angle);
Mat3 rz    = mat3_rot_z(angle);
Mat3 sc    = mat3_scale(sx, sy, sz);
Mat3 prod  = mat3_mul(a, b);
Mat3 inv   = mat3_inv(m);
Mat3 trans = mat3_transpose(m);
ld   det   = mat3_det(m);
Vec3 out   = mat3_mul_v3(m, v);
ld   elem  = mat3_get(m, row, col);
```

#### Mat4

```de
Mat4 id    = mat4_id();
Mat4 tr    = mat4_translate(tx, ty, tz);
Mat4 sc    = mat4_scale(sx, sy, sz);
Mat4 rx    = mat4_rot_x(angle);
Mat4 ry    = mat4_rot_y(angle);
Mat4 rz    = mat4_rot_z(angle);
Mat4 ra    = mat4_rot_axis(axis_v3, angle);
Mat4 prod  = mat4_mul(a, b);
Mat4 inv   = mat4_inv(m);           // cofactor method; returns identity if singular
Mat4 trans = mat4_transpose(m);

Vec3 pt    = mat4_mul_pt(m, v);     // w=1: applies translation
Vec3 dir   = mat4_mul_dir(m, v);    // w=0: ignores translation
ld   elem  = mat4_get(m, row, col);

// Projection and view
Mat4 proj  = mat4_perspective(fov_y, aspect, near_z, far_z);  // right-hand, -Z forward
Mat4 orth  = mat4_ortho(left, right, bottom, top, near, far);
Mat4 view  = mat4_look_at(eye_v3, target_v3, up_v3);

// Compose a Transform × Rotation × Scale matrix from a Vec3, Quat, and Vec3
Mat4 trs   = mat4_trs(translation_v3, rotation_q, scale_v3);
```

#### Quat

Unit quaternions representing 3D rotations. Fields `x`, `y`, `z`, `w` where `w` is the scalar part.

```de
Quat qi   = quat_id();
Quat q    = quat_from_axis_angle(axis_v3, angle);
Quat q2   = quat_from_euler(pitch, yaw, roll);   // see axis map below
Quat prod = quat_mul(a, b);
Quat inv  = quat_inv(q);
Quat conj = quat_conjugate(q);
Quat norm = quat_norm(q);
ld   dot  = quat_dot(a, b);
Quat sl   = quat_slerp(a, b, t);

Vec3 rot  = quat_apply(q, v);       // rotate a Vec3 by a unit quaternion
Mat4 m    = quat_to_mat4(q);
Quat q3   = quat_from_mat4(m);

ld angle  = quat_angle(q);          // rotation angle in radians
Vec3 axis = quat_axis(q);           // rotation axis
```

**`quat_from_euler` axis map** (verified behaviour):

| Parameter | Rotates around |
|-----------|---------------|
| `pitch` (param 0) | Y axis |
| `yaw` (param 1) | Z axis |
| `roll` (param 2) | X axis |

```de
// pitch=pi/2: (1,0,0) → (0,0,-1)
// yaw=pi/2:   (1,0,0) → (0,1,0)
// roll=pi/2:  (0,1,0) → (0,0,1)
```

> **Precision note:** `quat_angle` and `quat_slerp` pass through the stdlib's Taylor-series `acos` approximation, which has a maximum error of roughly ±0.013 radians (0.75°) near 45°. For rotation comparisons, test the rotated vector directly rather than comparing angles.

---

### Physics2D

AABB and circle collision, a simple rigid body, and ray casting. Depends on Vec2.

**`AABB`** — stored as centre + half-extents:

```de
AABB box  = aabb(cx, cy, hw, hh);
AABB box2 = aabb_from_tl(x, y, w, h);   // construct from top-left + full size

b hit     = aabb_overlaps(a, b);
b has_pt  = aabb_contains_pt(box, pt);
b inner   = aabb_contains_aabb(outer, inner);
Vec2 depth = aabb_penetration(a, b);
Vec2 mtv   = aabb_mtv(a, b);             // minimum translation vector

AABB moved  = aabb_move(box, delta_v2);
AABB bigger = aabb_expand(box, amount);
AABB joined = aabb_union(a, b);

ld left   = aabb_left(box);   ld right  = aabb_right(box);
ld top    = aabb_top(box);    ld bottom = aabb_bottom(box);
Vec2 centre = aabb_centre(box);
Vec2 sz     = aabb_size(box);
```

**`Circle`:**

```de
Circle c    = circle(cx, cy, r);
Circle moved = circle_move(c, delta_v2);
Vec2 centre  = circle_centre(c);

b hit     = circle_overlaps(a, b);
b has_pt  = circle_contains_pt(c, pt);
Vec2 mtv  = circle_mtv(a, b);
b hit2    = circle_aabb_overlaps(c, box);
Vec2 mtv2 = circle_aabb_mtv(c, box);
```

**`Body2D`** — simple velocity-based rigid body:

```de
Body2D body = body2d(px, py, mass, drag);

body_impulse(body, ix, iy);               // instant velocity change
body_force(body, fx, fy, dt);             // force over one timestep
body_update(body, dt);                    // integrate position
body_limit_speed(body, max_speed);

Vec2 pos = body_pos(body);
Vec2 vel = body_vel(body);

AABB   box = body_aabb(body, hw, hh);
Circle cir = body_circle(body, r);

resolve_elastic(a, b, mtv, restitution);  // resolve a collision between two bodies
```

**`RayHit`:**

```de
RayHit h  = ray_vs_aabb(ox, oy, dx, dy, box);
RayHit h2 = ray_vs_circle(ox, oy, dx, dy, circ);
// h.hit → b, h.t → ld (distance), h.nx / h.ny → ld (surface normal)

RayHit miss = ray_hit_none();   // a RayHit with hit = false
```

---



### Physics3D

3D rigid body dynamics, sphere and AABB collision, planes, and ray casting. Complements the existing 2D physics module.

**`AABB3`** — Stored as centre + half-extents on each axis:

```de
AABB3 box  = aabb3(cx, cy, cz, hw, hh, hd);
AABB3 box2 = aabb3_from_tl(x, y, z, w2, h2, d2);  // from corner + full size
AABB3 mv   = aabb3_move(box, delta_v3);
AABB3 big  = aabb3_expand(box, amount);
Vec3 cen   = aabb3_centre(box);
Vec3 sz    = aabb3_size(box);

ld left    = aabb3_left(box);    ld right  = aabb3_right(box);
ld bottom  = aabb3_bottom(box);  ld top    = aabb3_top(box);
ld back    = aabb3_back(box);    ld front  = aabb3_front(box);

b hit      = aabb3_overlaps(a, b2);
b has_pt   = aabb3_contains_pt(box, pt_v3);
Vec3 mtv   = aabb3_mtv(a, b2);           // minimum translation vector, shortest axis
```

**`Sphere`:**

```de
Sphere sp  = sphere(cx, cy, cz, r);
Sphere mv  = sphere_move3(sp, delta_v3);
Vec3 cen   = sphere_centre3(sp);

b hit      = sphere_overlaps3(a, b2);
b has_pt   = sphere_contains_pt3(sp, pt_v3);
Vec3 mtv   = sphere_mtv3(a, b2);
b hit2     = sphere_aabb3_overlaps(sp, box);
```

**`Body3D`:**

```de
Body3D b2 = body3d(px, py, pz, mass, drag);

body3d_impulse(b2, ix, iy, iz);           // instant velocity change
body3d_force(b2, fx, fy, fz, dt);         // force over one timestep
body3d_gravity(b2, 9.81, dt);             // apply downward gravity (decrements vy)
body3d_update(b2, dt);                    // integrate position, apply drag
body3d_limit_speed(b2, max_speed);

Vec3 pos   = body3d_pos(b2);
Vec3 vel   = body3d_vel(b2);
ld   speed = body3d_speed(b2);

Sphere  hit_s = body3d_sphere(b2, r);
AABB3   hit_b = body3d_aabb3(b2, hw, hh, hd);

resolve3d_elastic(a, b2, mtv_v3, restitution);  // impulse-based elastic collision
```

Drag is exponential: velocity is multiplied by `(1 - drag)^dt` each frame, so a drag of `0.5` means roughly 50% speed loss per second regardless of frame rate.

**`Plane3`:**

```de
Plane3 pl  = plane3_from_pt_normal(pt_v3, normal_v3);
Plane3 pl2 = plane3_from_pts(a_v3, b_v3, c_v3);   // three points, CCW winding

ld dist    = plane3_dist(pl, pt_v3);     // signed distance; positive = front
b side     = plane3_side(pl, pt_v3);     // true if on the front (positive) side
Vec3 proj  = plane3_project_pt(pl, pt_v3);
Vec3 n     = plane3_normal(pl);
```

**`Ray3` and `RayHit3`:**

```de
Ray3 r     = ray3(ox, oy, oz, dx, dy, dz);        // origin + direction
Ray3 r2    = ray3_from_pts(origin_v3, target_v3);  // normalises direction
Vec3 pt    = ray3_at(r, t);                         // point along ray at distance t

RayHit3 h  = ray3_vs_sphere(r, sp);
RayHit3 h2 = ray3_vs_aabb3(r, box);
RayHit3 h3 = ray3_vs_plane3(r, pl);
RayHit3 ms = rayhit3_none();    // a RayHit3 with hit = false

// h.hit → b    h.t → ld (distance)    h.nx / h.ny / h.nz → ld (surface normal)
```

```de
RayHit3 hit = ray3_vs_sphere(ray3(0.0,0.0,0.0, 0.0,0.0,1.0), sphere(0.0,0.0,10.0, 2.0));
chk (hit.hit) {
    Vec3 contact = ray3_at(ray3(0.0,0.0,0.0, 0.0,0.0,1.0), hit.t);  // point of contact
}
```

---

### Time and RNG

```de
time_init();
time_set_fps(60);

lp (win_is_open()) {
    time_frame_begin();
    time_tick();
    f dt = time_delta();
    // update and render
    time_frame_end();
}
```

| Function | Returns | Description |
|----------|---------|-------------|
| `time_init()` | `v` | Initialise timing; call once at startup |
| `time_tick()` | `v` | Compute delta time for this frame |
| `time_delta()` | `f` | Seconds since last `time_tick()`, capped at 0.1 |
| `time_fps()` | `f` | Instantaneous frames per second |
| `time_ms()` | `f` | Milliseconds since `time_init()` |
| `time_sec()` | `f` | Seconds since `time_init()` |
| `time_set_fps(n)` | `v` | Set frame rate cap; 0 = uncapped |
| `time_frame_begin()` | `v` | Mark the start of a frame |
| `time_frame_end()` | `v` | Sleep as needed to maintain the target frame rate |

| Function | Returns | Description |
|----------|---------|-------------|
| `rng_seed(n)` | `v` | Seed with an `i` |
| `rng_next()` | `i` | Raw LCG output in [0, 99999] |
| `rng_int(n)` | `i` | Integer in [0, n) |
| `rng_f()` | `f` | Float in [0.0, 1.0) |
| `rng_range(lo, hi)` | `f` | Float in [lo, hi) |

---

### File I/O

```de
b ok = file_write("log.txt", "round 1\n");
b ok2 = file_append("log.txt", "round 2\n");

s content;
b ok3 = file_read("log.txt", content);

b exists  = file_exists("save.dat");
i bytes   = file_size("save.dat");
b copied  = file_copy("src.txt", "dst.txt");
b deleted = file_delete("tmp.txt");
```

`file_read_lines` and `file_write_lines` work with `s[]` (string vectors):

```de
s[] lines;
file_read_lines("data.txt", lines);
file_write_lines("out.txt", lines);
file_append_line("log.txt", "one line");
```

All functions return `b` to indicate success or failure. `file_read` and `file_read_lines` leave the output variable unchanged on failure.

---

### Save Data

A typed key-value store for game persistence. Writes are atomic — data goes to a `.tmp` file and is then renamed over the real file, so a crash during a save never produces a corrupt save file. Adding new keys to a save format does not break old saves; unknown keys are silently preserved on round-trip.

```de
save_set_i("score",  9001);
save_set_f("volume", 0.75);
save_set_s("name",   "Alice");
save_write("game.sav");

save_read("game.sav");
i sc  = save_get_i("score",  0);       // default returned if key is missing
f vol = save_get_f("volume", 1.0);
s nm  = save_get_s("name",   "Player");
```

| Function | Returns | Description |
|----------|---------|-------------|
| `save_set_i(key, val)` | `v` | Store an integer |
| `save_set_f(key, val)` | `v` | Store a float |
| `save_set_s(key, val)` | `v` | Store a string |
| `save_get_i(key, default)` | `i` | Read integer, or default if missing or wrong type |
| `save_get_f(key, default)` | `f` | Read float, or default if missing or wrong type |
| `save_get_s(key, default)` | `s` | Read string, or default if missing or wrong type |
| `save_has(key)` | `b` | True if the key exists |
| `save_remove(key)` | `v` | Delete a key |
| `save_clear()` | `v` | Delete all keys from memory |
| `save_write(path)` | `b` | Write to file atomically; returns false on I/O error |
| `save_read(path)` | `b` | Load from file; returns false if file not found |
| `save_count()` | `i` | Number of keys currently stored |

The file format is plain text: `T:key=value` per line, where T is `i`, `f`, or `s`. Lines starting with `#` are ignored. Newlines inside string values are escaped as `\n`.

---

## Game Library

Built into the compiler. Available in every program. No `add` statement required.

On Linux it uses X11 for windowing and ffplay for audio (`glib.cpp`). On Windows it uses Win32 for windowing and waveOut for audio (`gwlib.cpp`). The DeLang API is identical between platforms — compile with `--windows` to target Win32.

```bash
./delang game.de             # Linux — compiles and runs immediately
./delang game.de --windows   # Windows — produces game.exe, no DLLs required
```

On Linux, audio requires `ffplay` to be installed and on PATH (`sudo apt install ffmpeg`). On Windows, waveOut is built into the OS — no external audio dependency. Timing uses `QueryPerformanceCounter` on Windows and `clock_gettime(CLOCK_MONOTONIC)` on Linux; the `time_*` API is identical on both platforms.

---

### Window

The window owns a framebuffer — a flat pixel array blitted to the screen each frame. All drawing writes into this buffer. (0, 0) is the top-left corner.

```de
win_open(800, 600, "My Game");

lp (win_is_open()) {
    lp (win_poll()) {
        chk (win_ev_kind() eq EvKind.EV_QUIT)    { win_close(); }
        chk (win_ev_kind() eq EvKind.EV_KEYDOWN) {
            chk (win_ev_key() eq Key.KEY_ESC)    { win_close(); }
        }
    }
    win_clear(COL_BLACK);
    // draw calls
    win_present();
}
```

| Function | Returns | Description |
|----------|---------|-------------|
| `win_open(w, h, title)` | `v` | Open a window |
| `win_close()` | `v` | Close the window |
| `win_present()` | `v` | Blit framebuffer to screen |
| `win_clear(col)` | `v` | Fill framebuffer with a solid colour |
| `win_set_pixel(x, y, col)` | `v` | Write one pixel |
| `win_is_open()` | `b` | True while the window is open |
| `win_width()` | `i` | Window width in pixels |
| `win_height()` | `i` | Window height in pixels |
| `win_poll()` | `b` | Dequeue one event; true while events remain |
| `win_ev_kind()` | `i` | Type of the current event |
| `win_ev_key()` | `i` | Key or mouse button code for the current event |
| `win_ev_mx()` | `i` | Mouse X for the current event |
| `win_ev_my()` | `i` | Mouse Y for the current event |

**`EvKind` enum:**
`EV_NONE` `EV_QUIT` `EV_KEYDOWN` `EV_KEYUP` `EV_MOUSEMOVE` `EV_MOUSEDOWN` `EV_MOUSEUP`

**`Key` enum:**
`KEY_NONE` `KEY_UP` `KEY_DOWN` `KEY_LEFT` `KEY_RIGHT` `KEY_W` `KEY_A` `KEY_S` `KEY_D` `KEY_SPACE` `KEY_ENTER` `KEY_ESC` `KEY_0`–`KEY_9` `KEY_F` `KEY_R` `KEY_Q` `KEY_E` `KEY_Z` `KEY_X` `KEY_C` `KEY_TAB` `KEY_BACKSPACE`

**`MouseBtn` enum:**
`BTN_LEFT` `BTN_MIDDLE` `BTN_RIGHT`

---

### Colour

Colours are `u` (uint32_t) values packed as `0x00RRGGBB`. Alpha is not used.

```de
u red     = color_rgb(255, 0, 0);
u sunset  = color_hsv(15.0, 0.9, 1.0);
u mid     = color_lerp(COL_RED, COL_BLUE, 0.5);
u darker  = color_darken(red, 0.3);
u shifted = color_hue_shift(red, 120.0);
```

| Function | Returns | Description |
|----------|---------|-------------|
| `color_rgb(r, g, b)` | `u` | Pack from 0–255 components |
| `color_r(col)` | `i` | Extract red channel |
| `color_g(col)` | `i` | Extract green channel |
| `color_b(col)` | `i` | Extract blue channel |
| `color_lerp(a, b, t)` | `u` | Interpolate between two colours |
| `color_darken(col, t)` | `u` | Scale brightness down by t [0, 1] |
| `color_lighten(col, t)` | `u` | Blend toward white by t [0, 1] |
| `color_invert(col)` | `u` | Invert all channels |
| `color_gray(lum)` | `u` | Grayscale from a single luminance integer |
| `color_hsv(h, sv, vv)` | `u` | From hue [0, 360], saturation [0, 1], value [0, 1] |
| `color_hue_shift(col, deg)` | `u` | Rotate hue by degrees |
| `color_saturate(col, amt)` | `u` | Add to saturation (negative to desaturate) |
| `color_brighten(col, amt)` | `u` | Add to value (negative to darken) |

**Built-in colour constants:**
`COL_BLACK` `COL_WHITE` `COL_RED` `COL_GREEN` `COL_BLUE` `COL_YELLOW` `COL_CYAN` `COL_MAGENTA` `COL_ORANGE` `COL_PURPLE` `COL_PINK` `COL_GRAY` `COL_DKGRAY` `COL_LTGRAY` `COL_DKRED` `COL_DKGREEN` `COL_DKBLUE` `COL_SKY` `COL_TEAL` `COL_BROWN` `COL_CREAM`

---

### Draw

A software rasteriser. Every function writes to the window framebuffer. (0, 0) is top-left; X increases rightward, Y downward.

**Core:**
`draw_clear(col)` — fill framebuffer (equivalent to `win_clear`).
`draw_pixel(x, y, col)` — single pixel.

**Lines:**

| Function | Description |
|----------|-------------|
| `draw_hline(x0, x1, y, col)` | Fast horizontal span |
| `draw_vline(x, y0, y1, col)` | Fast vertical span |
| `draw_line(x0, y0, x1, y1, col)` | Bresenham line |
| `draw_line_thick(x0, y0, x1, y1, w, col)` | Thick line via parallel copies |

**Rectangles:**

| Function | Description |
|----------|-------------|
| `draw_rect(x, y, w, h, col)` | Outline |
| `draw_rect_fill(x, y, w, h, col)` | Solid fill |
| `draw_rect_thick(x, y, w, h, t, col)` | Outline with pixel thickness t |
| `draw_rect_round(x, y, w, h, r, col)` | Rounded corner outline |
| `draw_rect_round_fill(x, y, w, h, r, col)` | Rounded corner filled |
| `draw_rect_grad_h(x, y, w, h, col_a, col_b)` | Horizontal gradient fill |
| `draw_rect_grad_v(x, y, w, h, col_a, col_b)` | Vertical gradient fill |

**Circles, ellipses, arcs:**

| Function | Description |
|----------|-------------|
| `draw_circle(cx, cy, r, col)` | Circle outline |
| `draw_circle_fill(cx, cy, r, col)` | Filled circle |
| `draw_ellipse(cx, cy, rx, ry, col)` | Ellipse outline |
| `draw_ellipse_fill(cx, cy, rx, ry, col)` | Filled ellipse |
| `draw_arc(cx, cy, r, a0, a1, steps, col)` | Arc outline from angle a0 to a1 (radians) |
| `draw_arc_fill(cx, cy, r, a0, a1, steps, col)` | Filled wedge / pie slice |
| `draw_ring(cx, cy, r_outer, r_inner, col)` | Filled annulus |

**Triangles and polygons:**

| Function | Description |
|----------|-------------|
| `draw_tri(x0,y0, x1,y1, x2,y2, col)` | Triangle outline |
| `draw_tri_fill(x0,y0, x1,y1, x2,y2, col)` | Filled triangle (scanline) |
| `draw_poly(xs[], ys[], col)` | Convex polygon outline from arrays of coordinates |
| `draw_poly_fill(xs[], ys[], col)` | Filled convex polygon (fan triangulation) |

**Pixel array blitting:**

```de
// Blit a rectangular region of a pixel array to the screen
draw_blit(px[], pw, src_x, src_y, src_w, src_h, dst_x, dst_y)

// Same, but skip pixels matching the key colour (transparency)
draw_blit_key(px[], pw, src_x, src_y, src_w, src_h, dst_x, dst_y, key)
```

`px[]` is a `u[]`, `pw` is the total pixel width of the source array.

**Sprite blitting with scale and flip:**

```de
// Blit one frame from a spritesheet with integer scaling and optional mirroring
draw_sprite(px[], pw, frame_x, frame_y, frame_w, frame_h,
            dst_x, dst_y, scale, flip_h, flip_v)

// Same, with transparency key colour
draw_sprite_key(px[], pw, frame_x, frame_y, frame_w, frame_h,
                dst_x, dst_y, scale, flip_h, flip_v, key)
```

`scale` is an integer pixel multiplier (1 = 1:1, 2 = each pixel becomes a 2×2 block). `flip_h` and `flip_v` are `b`.

---

### Font

A built-in 5×7 pixel bitmap font covers full printable ASCII — uppercase, lowercase, digits, and most common punctuation. Loading a custom font replaces it; all draw functions automatically use whichever font is active.

**Drawing text:**

```de
// Draw a string. Returns the X position immediately after the last character.
i next_x = draw_text(x, y, "Score:", scale, col);

// Draw a single character by ASCII code. Returns X after.
i nx = draw_char(x, y, 65, scale, col);     // 65 = 'A'

// Draw an integer directly.
draw_int(x, y, score, scale, col);

// Draw a float with a given number of decimal places.
draw_float(x, y, 3.14159, 2, scale, col);   // draws "3.14"

// Draw a text label and an integer on the same line.
draw_label_int(x, y, "HP:", hp, scale, col);
```

**Loading a custom font:**

```de
// BMP spritesheet: 24-bit BMP, 16 glyphs per row, starting at ASCII 32 (space)
// Works on both Linux and Windows.
b ok = font_load_bmp("font.bmp", glyph_w, glyph_h);

// TTF via FreeType: size_px is the pixel height to render at.
// Linux only — returns false on Windows builds without error.
b ok2 = font_load_ttf("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 18);

// Revert to the built-in bitmap font
font_unload();

b loaded = font_is_loaded();
```

**Metrics** — always reflect the currently active font:

```de
i cw  = font_char_w(scale);     // advance width per character
i ch  = font_char_h(scale);     // line height
i asc = font_ascender(scale);   // distance from baseline to top (mainly for TTF)
```

> **TTF positioning:** when a TTF font is loaded, the `y` parameter in all draw functions is the text **baseline**, not the top of the glyphs. To position text by its top-left corner, add `font_ascender(scale)` to your target `y` value.

---

### Input

The input system translates raw window events into per-frame held/pressed/released state. Call `input_update()` once at the top of each frame before the poll loop.

```de
lp (win_is_open()) {
    input_update();                 // copy this frame's state to "previous"
    lp (win_poll()) {
        input_on_event();           // record key/mouse changes from this event
        chk (win_ev_kind() eq EvKind.EV_QUIT) { win_close(); }
    }

    chk (input_held(Key.KEY_LEFT))      { px -= 200.0 * dt; }
    chk (input_pressed(Key.KEY_SPACE))  { jump(); }     // fires once per press
    chk (input_released(Key.KEY_R))     { reload(); }   // fires once per release

    i mx = input_mouse_x();
    i my = input_mouse_y();
    chk (input_mouse_pressed(MouseBtn.BTN_LEFT)) { fire(mx, my); }

    i ax = input_axis_h();   // A/LEFT = -1, D/RIGHT = +1, neither = 0
    i ay = input_axis_v();   // W/UP   = -1, S/DOWN  = +1, neither = 0
}
```

| Function | Returns | Description |
|----------|---------|-------------|
| `input_init()` | `v` | Clear all state |
| `input_update()` | `v` | Advance frame — call before the poll loop |
| `input_on_event()` | `v` | Feed current event — call inside the poll loop |
| `input_held(key)` | `b` | True every frame the key is down |
| `input_pressed(key)` | `b` | True only the first frame the key goes down |
| `input_released(key)` | `b` | True only the frame the key comes back up |
| `input_any_held(lo, hi)` | `b` | True if any key in the integer range [lo, hi] is held |
| `input_mouse_x()` | `i` | Current mouse X |
| `input_mouse_y()` | `i` | Current mouse Y |
| `input_mouse_held(btn)` | `b` | Mouse button is held |
| `input_mouse_pressed(btn)` | `b` | Mouse button went down this frame |
| `input_mouse_released(btn)` | `b` | Mouse button came up this frame |
| `input_axis_h()` | `i` | Horizontal axis: -1, 0, or +1 |
| `input_axis_v()` | `i` | Vertical axis: -1, 0, or +1 |

---

### Audio

```de
audio_init();

audio_play(440.0, 200, 0.7, Wave.SINE);         // freq Hz, ms, vol [0,1], wave
audio_sweep(880.0, 110.0, 300, 0.5, Wave.SAW);  // linear frequency sweep
audio_adsr(220.0, 600, 0.8, Wave.SQUARE,
           0.05, 0.1, 0.6, 0.25);               // atk, dec, sus, rel as duration fractions

audio_stop_all();
b ok = audio_ok();   // false on Linux if ffplay is not found
```

**`Wave` enum:** `Wave.SINE` `Wave.SQUARE` `Wave.SAW` `Wave.TRI` `Wave.NOISE`

**Preset sound effects:**
`sfx_shoot()` `sfx_explode()` `sfx_hit()` `sfx_pickup()` `sfx_powerup()` `sfx_death()` `sfx_coin()` `sfx_jump()` `sfx_land()` `sfx_select()` `sfx_cancel()` `sfx_alert()`

Up to 8 sounds play simultaneously. On Linux each call forks an ffplay process. On Windows waveOut handles playback natively with no external dependencies.

---

### Noise

Seeded value noise and Perlin noise in 1D, 2D, and 3D, with fractal Brownian motion.

```de
noise_seed(42);

f n  = pnoise2(x * 0.01, y * 0.01);                       // Perlin [-1, 1]
f vn = vnoise2(x * 0.05, y * 0.05);                       // Value  [0, 1]
f fb = fnoise2(x * 0.008, y * 0.008, 6, 2.0, 0.5);        // fBm
```

| Function | Returns | Description |
|----------|---------|-------------|
| `noise_seed(sv)` | `v` | Seed the permutation table |
| `pnoise1(x)` | `f` | 1D Perlin noise, [-1, 1] |
| `vnoise1(x)` | `f` | 1D value noise, [0, 1] |
| `pnoise2(x, y)` | `f` | 2D Perlin noise, [-1, 1] |
| `vnoise2(x, y)` | `f` | 2D value noise, [0, 1] |
| `fnoise2(x, y, oct, lac, gain)` | `f` | 2D fractal Brownian motion over Perlin |
| `pnoise3(x, y, z)` | `f` | 3D Perlin noise, [-1, 1] |
| `vnoise3(x, y, z)` | `f` | 3D value noise, [0, 1] |
| `fnoise3(x, y, z, oct, lac, gain)` | `f` | 3D fractal Brownian motion over Perlin |

`oct` = octave count (2–8 typical). `lac` = lacunarity, frequency multiplier per octave (2.0 typical). `gain` = amplitude multiplier per octave (0.5 typical).

---

### Tween

A 16-slot tween animator plus standalone easing functions.

**Animator:**

```de
tween_init();

// Per frame:
tween_update(dt);

// Start — returns slot [0, 15], or -1 if all slots are busy
i slot = tween_start(0.0, 400.0, 1.2, TW_BACK_OUT);

f val  = tween_val(slot);    // current interpolated value
b done = tween_done(slot);   // true once the tween reaches its target
tween_stop(slot);            // cancel early
```

**Ease ID constants:**

```
TW_LINEAR
TW_QUAD_IN    TW_QUAD_OUT    TW_QUAD_IO
TW_CUBIC_IN   TW_CUBIC_OUT   TW_CUBIC_IO
TW_SINE_IN    TW_SINE_OUT    TW_SINE_IO
TW_EXPO_IN    TW_EXPO_OUT    TW_EXPO_IO
TW_BACK_IN    TW_BACK_OUT    TW_BACK_IO
TW_BOUNCE_IN  TW_BOUNCE_OUT  TW_BOUNCE_IO
TW_ELASTIC_IN TW_ELASTIC_OUT TW_ELASTIC_IO
```

**Standalone easing functions** — take `f t` in [0, 1], return eased `f` in [0, 1]:

`ease_linear` `ease_quad_in` `ease_quad_out` `ease_quad_inout` `ease_cubic_in` `ease_cubic_out` `ease_cubic_inout` `ease_sine_in` `ease_sine_out` `ease_sine_inout` `ease_expo_in` `ease_expo_out` `ease_expo_inout` `ease_back_in` `ease_back_out` `ease_back_inout` `ease_bounce_in` `ease_bounce_out` `ease_bounce_inout` `ease_elastic_in` `ease_elastic_out` `ease_elastic_inout`

---

### Tilemap

A fixed tile grid with an independent floating-point camera.

```de
tilemap_init(40, 30, 20, 20);      // cols, rows, tile px width, tile px height

tilemap_set_color(0, COL_BLACK);   // tile type 0 with colour 0 is transparent
tilemap_set_color(1, color_rgb(60, 120, 40));

tilemap_set(col, row, tile_id);
i id  = tilemap_get(col, row);
u col2 = tilemap_get_color(id);

tilemap_cam(cam_x, cam_y);                         // top-left world position
tilemap_cam_centre(world_x, world_y, scr_w, scr_h); // centre on a world point

tilemap_draw();
tilemap_draw_bordered(2, COL_BLACK);

i tc = tilemap_world_to_col(world_x);
i tr = tilemap_world_to_row(world_y);
f wx = tilemap_tile_to_wx(tc);
f wy = tilemap_tile_to_wy(tr);

i cols = tilemap_cols();    i rows = tilemap_rows();
i tw   = tilemap_tile_w();  i th   = tilemap_tile_h();
f cx   = tilemap_cam_x();   f cy   = tilemap_cam_y();
```

Maximum grid: 256×256 tiles. Maximum tile types: 64 (IDs 0–63). A tile with colour `0` is skipped during rendering, making ID 0 an inexpensive transparent tile.

---

### Camera

A general-purpose 2D world camera. Position is the world-space centre point; zoom scales everything around that centre. Separate from the tilemap camera.

```de
cam_init(800, 600);               // set viewport dimensions

cam_set(wx, wy);                  // place the camera centre at a world point
cam_move(dx, dy);                 // offset by world-space delta
cam_zoom_set(2.0);                // set absolute zoom (1.0 = 1:1)
cam_zoom_by(1.1);                 // multiply current zoom
cam_follow(tx, ty, 200.0, dt);   // move toward target at 200 world px/s

// Coordinate conversion
i sx = cam_to_screen_x(wx);
i sy = cam_to_screen_y(wy);
f wx2 = cam_to_world_x(sx);      // useful for mouse → world mapping
f wy2 = cam_to_world_y(sy);

b vis = cam_visible(wx, wy, 32.0);  // true if within screen + 32px margin

f cx = cam_x();   f cy = cam_y();   f zv = cam_zoom();
```

`cam_follow` moves at a constant world-space speed and snaps when within one frame's distance of the target.

---

### Particles

A 512-slot CPU particle pool.

```de
particles_init();

// Per frame — update before drawing, draw after all other rendering
particles_update(dt);
// ... other draw calls first ...
particles_draw();               // composites on top of everything drawn before it

particles_emit(x, y, vx, vy, lifetime, size, col);

// Random scatter in all directions; speed varies by ±50%
particles_burst(x, y, count, speed, lifetime, size, col);

// Evenly spaced ring
particles_burst_ring(x, y, count, speed, lifetime, size, col);

particles_clear();
i n = particles_count();
```

Colour fades linearly over lifetime by multiplying each channel by the remaining life fraction. Size 1 is a single pixel; larger sizes draw a filled square. Velocity decays by 5% per frame. When all 512 slots are full the oldest slot is recycled silently.

---

### Timers

A 16-slot countdown pool. `timer_tick` returns `true` on exactly the frame the timer expires — safe to use as a one-shot trigger.

```de
timer_set(0, 3.0);       // slot 0, count down from 3 seconds

// In game loop:
chk (timer_tick(0, dt)) {
    spawn_wave();
    timer_reset(0);       // restart the countdown from its original duration
}

b active = timer_active(0);   // true while counting down
b done   = timer_done(0);     // true once expired (stays true until reset/set)
f rem    = timer_remaining(0); // seconds remaining
f el     = timer_elapsed(0);   // seconds elapsed since last set or reset
f frac   = timer_fraction(0);  // 0.0 (just started) → 1.0 (expired)

timer_stop(0);    // deactivate without triggering done
timer_reset(0);   // restart from the original duration
```

16 slots available (indices 0–15). Assign different slots for different concurrent timers.

---

### UI Widgets

Immediate-mode UI. Feed mouse state once per frame, then call widget functions freely. All text sizing uses the currently active font automatically.

```de
// Call once per frame, before any widget calls
ui_begin(input_mouse_x(), input_mouse_y(),
         input_mouse_pressed(MouseBtn.BTN_LEFT),
         input_mouse_held(MouseBtn.BTN_LEFT));

// Button — draws itself and returns true on the click frame
chk (ui_button(x, y, w, h, "PLAY", scale, col_bg, col_border, col_text)) {
    start_game();
}

ui_label(x, y, "SCORE", scale, COL_LTGRAY);
ui_panel(x, y, w, h, col_bg, col_border);

// Progress bar — t is fill fraction [0.0, 1.0]
ui_bar(x, y, w, h, t, col_bg, COL_GREEN);

// Progress bar with a centred label
ui_bar_label(x, y, w, h, t, "75%", scale, col_bg, COL_RED, COL_WHITE);

b hov = ui_hovered(x, y, w, h);   // hover test without drawing anything
```

`ui_button` brightens on hover and darkens while held.

---

### Float Formatting

```de
s str  = fmt_f(3.14159, 3);   // → "3.142"
s str2 = fmt_f(-0.5,    1);   // → "-0.5"

draw_float(x, y, 3.14159, 2, scale, col);   // draws "3.14"
```

`fmt_f` uses `snprintf("%.*f", ...)` and rounds to nearest.

---

## Reserved Keywords

These identifiers are reserved and cannot be used as variable, parameter, or function names:

**Type keywords:** `b` `d` `f` `i` `i8` `i16` `i32` `i64` `l` `ld` `ll` `s` `str` `u` `u8` `u16` `u32` `u64` `v`

**Statement and declaration keywords:** `add` `brk` `case` `cast` `chk` `cnt` `const` `el` `en` `flp` `fn` `in` `lp` `match` `out` `raw` `ret`

**Operator keywords:** `and` `bnd` `bnot` `bor` `bxor` `eq` `gt` `gte` `lt` `lte` `neq` `not` `or` `shl` `shr`

**Literals:** `false` `nil` `true`

---

## Common Pitfalls

**Type keyword used as an identifier.**
`b`, `f`, `s`, `v`, `d`, `i`, `u`, `l` are all reserved. Commonly collided names and safe replacements: `b` → `ok` / `alive` / `flag`, `f` → `freq` / `frac` / `fv`, `i` → `idx` / `k` / `num`, `s` → `msg` / `sv` / `str_val`, `v` → `vel` / `nv`, `u` → `col` / `px`, `d` → `dist` / `depth` / `dv`, `l` → `len` / `lv`.

**`gt` used as a variable name.**
`gt` is the greater-than keyword. Use `gtype`, `goal`, or `gk`.

**`cnt` used as a loop counter.**
`cnt` is the `continue` keyword. Use `count`, `num`, or `nk`.

**`const s` causes a compile error.**
`constexpr std::string` is not supported. Define constant strings as functions instead: `fn s title() { ret "My Game"; }`

**Function can't see a top-level variable.**
Top-level DeLang variables are emitted inside `int main()` and are invisible to all functions. Put shared mutable state in a `raw{}` block as C++ `static` variables and expose it through getter and setter functions. This is the standard pattern in DeLang — every non-trivial program does it.

**`cast(i)` truncates, not rounds.**
`cast(i) 3.9` → `3`. Use `round(x)` from the math library first if you need nearest-integer rounding: `cast(i) round(x)`.

**`draw_text` is positioned incorrectly with a TTF font.**
When a TTF font is loaded, the `y` parameter in all text draw functions is the **baseline**, not the top of the glyphs. Add `font_ascender(scale)` to your target `y` to position text by its top edge.

**`font_load_ttf` returns false on Windows.**
TTF font loading depends on FreeType, which is not included in Windows builds. `font_load_ttf` compiles and links but always returns `false` when targeting Windows. Use `font_load_bmp` or the built-in bitmap font for cross-platform programs.

**`save_get_f` returns the default even though the key exists.**
The key was stored with `save_set_i`. The type prefix is part of the contract — an integer key will not be returned by `save_get_f`. Check which `save_set_*` call was used.

**`raw{}` constant clashes with a DeLang `const`.**
`const i W = 800` emits `constexpr int32_t W`. If a `raw{}` block in the same file defines `static const int W = 800`, the C++ compiler errors on redefinition. Give one of them a distinct name.

**Math function name collision.**
`sin`, `cos`, `sqrt`, `floor`, `ceil`, `round`, `clamp`, `min`, `max`, `log`, `exp`, `pow`, `lerp` are already defined as global inline functions. Defining a DeLang function with the same name causes a C++ redefinition error. Use a prefixed name such as `game_lerp` or `my_clamp`.

**File included twice causes redefinition errors.**
DeLang has no include guards. Each `add` inlines the file unconditionally. Structure your project so each `.de` file is added exactly once.
