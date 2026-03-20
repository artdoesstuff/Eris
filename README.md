# DeLang

DeLang is a compiled language that transpiles to C++26. It is designed to be terse and close to the metal, while avoiding C++'s more verbose boilerplate. The compiler (`delang`) parses `.de` source files, emits a single `.cpp` file, and invokes `g++` or `clang++` to produce a native binary.

---

## Quickstart

### 1 — Build the compiler

```bash
g++ -std=c++26 -O2 -Wall -Wno-unused-variable -Wno-unused-function main.cpp lexer.cpp parser.cpp stdlib.cpp -o delang
```

or

```bash
clang++ -std=c++26 -O2 -Wall -Wno-unused-variable -Wno-unused-function main.cpp lexer.cpp parser.cpp stdlib.cpp -o delang
```

### 2 — Write a program

```de
// hello.de
out "Hello, World!";
```

> DeLang programs do not have an explicit `main()`. Top-level statements outside any function body are the entry point — they compile directly into `int main()`.

### 3 — Compile and run

```bash
./delang hello.de          # compile + run immediately
./delang hello.de -o myapp # compile to binary named myapp, then run
./delang hello.de --emit   # print generated C++ to stdout, don't compile
```

---

## Type System

DeLang uses single-letter (and short) type keywords. Every identifier used as a type keyword is **reserved** — it cannot be used as a variable or parameter name.

| DeLang | C++ equivalent | Notes |
|--------|---------------|-------|
| `i`    | `int32_t`     | Default integer |
| `i8`   | `int8_t`      | |
| `i16`  | `int16_t`     | |
| `i32`  | `int32_t`     | Alias for `i` |
| `i64`  | `int64_t`     | |
| `u`    | `uint32_t`    | Default unsigned |
| `u8`   | `uint8_t`     | |
| `u32`  | `uint32_t`    | Alias for `u` |
| `u64`  | `uint64_t`    | |
| `f`    | `float`       | 32-bit float |
| `d`    | `double`      | 64-bit float |
| `ld`   | `long double` | |
| `b`    | `bool`        | |
| `s`    | `std::string` | |
| `l`    | `long`        | |
| `ll`   | `long long`   | |
| `v`    | `void`        | Return type only |

---

## Variables

```de
// DeLang
i score  = 0;
f speed  = 3.14;
b alive  = true;
s name   = "player";
```

```cpp
// C++ equivalent
int32_t score = 0;
float   speed = 3.14f;
bool    alive = true;
std::string name = "player";
```

Variables are declared with their type first, then the name, then `=` and an optional initialiser. There is no `auto` — the type is always explicit.

---

## Constants

```de
const i MAX_ENEMIES = 50;
const f GRAVITY     = 9.81;
```

```cpp
constexpr int32_t MAX_ENEMIES = 50;
constexpr float   GRAVITY     = 9.81f;
```

`const` is file-scope only. Constants defined inside `raw{}` blocks using C++ `static const` are visible to DeLang code that calls raw accessor functions.

> **Pitfall:** if you define `const i GW = 800` in DeLang and also have `static const int GW = 800` inside a `raw{}` block in the same file, the compiler will emit a redefinition error. Give the DeLang constant a different name, or expose the raw value through an accessor function.

---

## Functions

```de
// DeLang
fn i add(i x, i y) {
    ret x + y;
}

fn v greet(s msg) {
    // no return value
}
```

```cpp
// C++
int32_t add(int32_t x, int32_t y) {
    return x + y;
}

void greet(std::string msg) {
}
```

- `fn` introduces a function.
- Return type comes after `fn`.
- `ret` replaces `return`.
- A `void` function uses return type `v`.

### Reference parameters

Append `&` to the type to pass by reference:

```de
fn v swap(i& ax, i& ay) {
    i tmp = ax;
    ax = ay;
    ay = tmp;
}
```

```cpp
void swap(int32_t& ax, int32_t& ay) {
    int32_t tmp = ax;
    ax = ay;
    ay = tmp;
}
```

---

## Operators

### Arithmetic

`+  -  *  /  %` — identical to C++.

### Comparison (keyword operators)

DeLang does **not** use `==`, `!=`, `<`, `<=`, `>`, `>=`. Instead:

| DeLang | C++ |
|--------|-----|
| `eq`   | `==` |
| `neq`  | `!=` |
| `lt`   | `<`  |
| `lte`  | `<=` |
| `gt`   | `>`  |
| `gte`  | `>=` |

```de
chk (hp eq 0)   { ret; }
chk (score gt 100) { level = level + 1; }
```

### Logical

| DeLang | C++ |
|--------|-----|
| `and`  | `&&` |
| `or`   | `\|\|` |
| `not`  | `!` |

```de
chk (alive and hp gt 0) { fire(); }
chk (not paused) { update(dt); }
```

### Bitwise

| DeLang | C++ |
|--------|-----|
| `bnd`  | `&`  |
| `bor`  | `\|` |
| `bxor` | `^`  |
| `bnot` | `~`  |
| `shl`  | `<<` |
| `shr`  | `>>` |

```de
u flags = (1 shl 3) bor (1 shl 1);
i masked = val bnd 0xFF;
```

### Type casting

```de
// DeLang
i x    = cast(i) 3.7;     // → 3
f ratio = cast(f) count / cast(f) total;
```

```cpp
// C++
int32_t x    = (int32_t)3.7;
float ratio  = (float)count / (float)total;
```

> **Pitfall:** DeLang has **no hex literals**. Write `255` instead of `0xFF`, or use `bor`/`shl` to build the value. Color constants in `window.de` are provided in decimal for this reason.

---

## Control Flow

### Conditional: `chk` / `el`

```de
// DeLang
chk (hp lt 20) {
    heal();
} el {
    attack();
}
```

```cpp
// C++
if (hp < 20) {
    heal();
} else {
    attack();
}
```

There is no `else if`. Chain with a second `chk` inside the `el` block, or use `match`.

### `match` / `case`

```de
// DeLang
match (state) {
    case 0 { run_menu(); }
    case 1 { run_game(); }
    case 2 { run_over(); }
}
```

```cpp
// C++ equivalent (switch)
switch (state) {
    case 0: run_menu(); break;
    case 1: run_game(); break;
    case 2: run_over(); break;
}
```

Cases fall through only if you omit the braces. `brk` is explicit break.

### While loop: `lp`

```de
// DeLang
lp (win_is_open()) {
    update();
    render();
}
```

```cpp
// C++
while (win_is_open()) {
    update();
    render();
}
```

### For loop: `flp`

```de
// DeLang
flp (i k = 0; k lt 10; k = k + 1) {
    process(k);
}
```

```cpp
// C++
for (int32_t k = 0; k < 10; k++) {
    process(k);
}
```

> **Note:** the increment expression must be a full assignment — `k = k + 1`, not `k++` or `++k`.

### `brk` and `cnt`

```de
lp (true) {
    chk (done) { brk; }    // break
    chk (skip) { cnt; }    // continue
}
```

```cpp
while (true) {
    if (done) break;
    if (skip) continue;
}
```

> **Pitfall:** `cnt` is the `continue` keyword. Never name a variable `cnt`.

---

## Structs

```de
// DeLang
str Vec2 {
    ld x;
    ld y;
};

fn Vec2 make_vec(ld x, ld y) {
    Vec2 vv;
    vv.x = x;
    vv.y = y;
    ret vv;
}
```

```cpp
// C++
struct Vec2 {
    long double x;
    long double y;
};

Vec2 make_vec(long double x, long double y) {
    Vec2 vv;
    vv.x = x;
    vv.y = y;
    return vv;
}
```

- Struct names are user-defined identifiers (PascalCase by convention).
- Fields are accessed with `.` as in C++.
- There are no constructors in DeLang structs — use a factory function.

---

## Enums

```de
// DeLang
en Direction {
    DIR_UP    = 0,
    DIR_DOWN  = 1,
    DIR_LEFT  = 2,
    DIR_RIGHT = 3
};

i heading = Direction.DIR_UP;
```

```cpp
// C++ equivalent
enum Direction {
    DIR_UP    = 0,
    DIR_DOWN  = 1,
    DIR_LEFT  = 2,
    DIR_RIGHT = 3
};

int32_t heading = DIR_UP;
```

Enum members are accessed with `EnumName.MEMBER` syntax in DeLang source; the codegen emits them using `::`.

---

## Arrays

Arrays are declared with `[]` after the type:

```de
// DeLang — parameter and local array
fn v process(u[] pixels, i pw) {
    i k = 0;
    lp (k lt pw) {
        pixels[k] = 0;
        k = k + 1;
    }
}
```

```cpp
// C++
void process(uint32_t* pixels, int32_t pw) { ... }
```

Fixed-size arrays are defined in `raw{}` blocks as C++ statics. DeLang functions access them through raw accessor functions.

---

## `add` — File Inclusion

```de
add "b_lib/math.de";
add "b_lib/window.de";
```

```cpp
// C++ equivalent (technically)
#include "math.de.h"
#include "window.de.h"
```

`add` is processed at parse time. The included file is compiled inline — there is no separate header/source split. Guard against double-inclusion by putting `add` at the top of the file.

---

## `raw{}` — Inline C++ Blocks

`raw{}` lets you embed verbatim C++ inside a `.de` file. Raw blocks are emitted **before** `int main()` in the generated output, making all C++ functions, structs, and statics they define globally visible to DeLang code that calls them.

```de
raw {
    #include <cstdio>

    static int counter = 0;

    void increment() { counter++; }
    int  get_count() { return counter; }
}

fn v tick() {
    increment();
}

fn i read_count() {
    ret get_count();
}
```

### Linker pragma

If a raw block needs a library at link time, declare it with `// @delang_link`:

```de
raw {
    // @delang_link X11
    #include <X11/Xlib.h>
    // ...
}
```

The compiler reads this comment and appends `-lX11` to the `g++` invocation automatically.

### Mutable global state

DeLang variables declared at the top level land inside `int main()` in the generated C++, making them invisible to free functions. Any state that C++ functions inside `raw{}` need to share must be declared as `static` inside the raw block:

```de
raw {
    static int32_t hp = 100;
    void  set_hp(int32_t v) { hp = v; }
    int32_t get_hp()        { return hp; }
}

fn v damage(i amount) {
    set_hp(get_hp() - amount);
}
```

---

## Standard Library

### `math.de`

Constants: `pi()`, `tau()`, `e()`, `phi()`, `sqrt2()`, `deg2rad()`, `rad2deg()`

**Arithmetic:** `abso`, `sign`, `min`, `max`, `clamp`, `lerp`, `smoothstep`, `smootherstep`, `step`, `remap`, `wrap`, `fmod_manual`, `floor`, `ceil`, `round`, `fract`, `sqrt`, `cbrt`, `hypot`, `fact`, `exp`, `log`, `log2`, `log10`, `logb`, `pow`

**Integer:** `is_pow2`, `next_pow2`, `iabs`, `iclamp`, `imin`, `imax`

**Trig:** `cos`, `sin`, `tan`, `atan`, `atan2`, `asin`, `acos`, `to_rad`, `to_deg`, `angle_diff`, `angle_move`

**Comparison:** `nearly_eq(a, b, eps)`, `nearly_zero(x, eps)`

All functions take and return `ld` (long double) unless noted.

---

### `vec2.de`

Depends on `math.de`. Provides the `Vec2` struct with fields `x` and `y` (both `ld`).

**Constructors:** `v2(x,y)`, `v2_zero()`, `v2_one()`, `v2_up()`, `v2_down()`, `v2_left()`, `v2_right()`, `v2_from_angle(angle)`

**Arithmetic:** `v2_add`, `v2_sub`, `v2_mul(v, scalar)`, `v2_div(v, scalar)`, `v2_neg`, `v2_scale(a, b)` (component-wise multiply)

**Geometry:** `v2_len_sq`, `v2_len`, `v2_dist_sq`, `v2_dist`, `v2_norm`, `v2_norm_or(v, fallback)`, `v2_dot`, `v2_cross`, `v2_perp`, `v2_angle`, `v2_angle_between`

---

### `vec3.de`

Provides `Vec3` with fields `x`, `y`, `z`. Same pattern as `vec2.de`. Includes `v3_cross3` (3D cross product).

---

### `time.de`

Provides timing and a frame-rate limiter backed by `CLOCK_MONOTONIC`. Also contains a simple LCG random number generator.

**Timing:**

```de
time_init();            // call once before the game loop
time_set_fps(60);       // optional frame cap (0 = unlimited)

lp (win_is_open()) {
    time_frame_begin(); // mark frame start
    time_tick();        // compute delta time
    f dt = time_delta();
    // ... update(dt) ...
    time_frame_end();   // sleep to hit target FPS
}
```

| Function | Returns | Description |
|----------|---------|-------------|
| `time_ms()` | `f` | Milliseconds since `time_init()` |
| `time_sec()` | `f` | Seconds since `time_init()` |
| `time_delta()` | `f` | Seconds elapsed last frame (capped at 0.1) |
| `time_fps()` | `f` | Instantaneous frames-per-second |
| `time_set_fps(fps)` | `v` | Set frame cap; 0 = uncapped |
| `time_frame_begin()` | `v` | Call at top of loop |
| `time_frame_end()` | `v` | Call at bottom of loop after present |

**Random:**

| Function | Returns | Description |
|----------|---------|-------------|
| `rng_seed(sv)` | `v` | Seed the generator |
| `rng_next()` | `i` | Raw next value [0, 99999] |
| `rng_int(n)` | `i` | Integer in [0, n) |
| `rng_f()` | `f` | Float in [0.0, 1.0) |
| `rng_range(lo, hi)` | `f` | Float in [lo, hi) |

---

### `physics2d.de`

Depends on `vec2.de`. Provides axis-aligned bounding boxes (`AABB`), circles, and a simple rigid body type.

**`AABB`** — stored as centre + half-extents:

```de
AABB box = aabb(cx, cy, half_w, half_h);
aabb_overlaps(a, b)        // → b
aabb_contains_pt(box, pt)  // → b
aabb_penetration(a, b)     // → Vec2 (overlap depth)
aabb_mtv(a, b)             // → Vec2 (minimum translation vector)
```

**`Circle`:**
```de
Circle circ = circle(cx, cy, r);
circle_overlaps(a, b)       // → b
circle_contains_pt(c, pt)   // → b
```

---

## Complete Keyword Reference

All of the following are **reserved** and cannot be used as variable, parameter, or function names:

**Type keywords:** `b` `d` `f` `i` `i8` `i16` `i32` `i64` `l` `ld` `ll` `s` `u` `u8` `u32` `u64` `v`

**Statement keywords:** `fn` `ret` `chk` `el` `lp` `flp` `brk` `cnt` `add` `raw` `str` `en` `const` `match` `case` `cast` `in` `out`

**Operator keywords:** `and` `or` `not` `eq` `neq` `lt` `lte` `gt` `gte` `bnd` `bor` `bxor` `bnot` `shl` `shr`

**Literals:** `true` `false` `nil`

---

## FAQ / Common Pitfalls

**My variable named `f` causes a parse error.**
Type keywords are reserved identifiers. Rename it: use `freq`, `frac`, `fv`, etc. The most commonly collided names are `b` (use `ok`, `alive`, `flag`), `f` (use `frac`, `freq`), `i` (use `idx`, `k`, `num`), `s` (use `str_val`, `msg`), `v` (use `vel`, `nv`), `u` (use `col`, `px`), `d` (use `dist`, `depth`), `l` (use `len`, `lv`), and `cnt` (use `count`, `num`).

**My loop variable `cnt` doesn't increment.**
`cnt` is the `continue` keyword. The parser silently treats it as a control-flow statement instead of an identifier. Use `count`, `num`, `nk`, etc.

**I want to write `0xFF` but get a parse error.**
DeLang has no hex literals yet. Use the decimal value (`255`) or compose it with bit operations: `(0xAB = (10 shl 4) bor 11` etc.). The `window.de` color constants are all provided in decimal.

**My function can't see a global variable.**
Top-level DeLang variables are emitted inside `int main()`. Functions defined before `main` in the generated C++ can't see them. Put shared mutable state in a `raw{}` block as C++ `static` variables, and expose accessor functions.

**`raw{}` constants conflict with `const` declarations.**
`const i GW = 800` in DeLang emits `constexpr const int32_t GW`. If a `raw{}` block in the same file also defines `static const int GW = 800`, the C++ compiler will error on the redefinition. Solution: give the DeLang constant a distinct name (`const i SCREEN_W = 800`) or drop the DeLang const and call a raw accessor (`td_GW()`).

**`flp` increment must be a full assignment.**
Write `k = k + 1`, not `k++` or `k += 1`. Post-increment and compound assignment operators don't exist in DeLang.

**Struct fields aren't initialised automatically.**
DeLang structs have no constructors. Allocate the struct, then assign every field, or build a factory `fn` that does it. Alternatively, define the struct in a `raw{}` block where you can use C++ aggregate initialisation or default member values.

**I included a file twice and got redefinition errors.**
DeLang has no include guards. Structure your project so each `.de` file is `add`-ed exactly once, from the top-level entry file.

**`cast` doesn't round — it truncates.**
`cast(i) 3.9` produces `3`, not `4`. Use `round()` from `math.de` first if you want nearest-integer behaviour.
