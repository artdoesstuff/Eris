# Eris

Eris is a compiled language that transpiles to C++. It is terse, explicit, and close to the metal — a thin layer over C++ that removes boilerplate while keeping full native performance. The compiler parses `.ers` source files, generates a single `.cpp` translation unit, and immediately invokes `clang++` or `g++` to produce a native binary.

Eris is purpose-built for games. A complete game library is baked into the compiler — windowing, software rendering, input, audio, noise, tweening, tilemaps, procedural generation, particles, camera, UI, timers, and more — available in every program with no imports or setup.

---

## Table of Contents

1. [Building the Compiler](#building-the-compiler)
2. [Usage](#usage)
3. [Language Basics](#language-basics)
4. [Generated Code Structure](#generated-code-structure)
5. [Standard Library](#standard-library)
6. [Game Library](#game-library)
7. [Eris Libraries (.ersl)](#eris-libraries-ersl)
8. [Reserved Keywords](#reserved-keywords)
9. [Common Pitfalls](#common-pitfalls)

---

## Building the Compiler

```bash
# Preferred
clang++ -std=c++26 -O2 -Wall -Wno-unused-variable -Wno-unused-function
    main.cpp lexer.cpp parser.cpp stdlib.cpp glib.cpp gwlib.cpp -o eris

# Fallback
g++ -std=c++20 -O2 -Wall -Wno-unused-variable -Wno-unused-function
    main.cpp lexer.cpp parser.cpp stdlib.cpp glib.cpp gwlib.cpp -o eris
```

**Dependencies:**

| Dependency | Platform | Purpose | Install |
|------------|----------|---------|---------|
| FreeType | Linux | TTF font loading | `sudo apt install libfreetype6-dev` |
| ffplay | Linux | Audio at runtime | `sudo apt install ffmpeg` |
| MinGW | Linux | Cross-compile to Windows | `sudo apt install mingw-w64` |

### Source Files

| File | Purpose |
|------|---------|
| `lexer.cpp / .hpp` | Tokeniser |
| `parser.cpp / .hpp` | Parser and C++ code generator |
| `stdlib.cpp / .hpp` | Standard library: math, vectors, physics, time, RNG, file I/O, save data |
| `glib.cpp / .hpp` | Game library — Linux (X11, ffplay) |
| `gwlib.cpp / .hpp` | Game library — Windows (Win32, waveOut) |
| `main.cpp` | Compiler driver |

---

## Usage

```bash
./eris game.ers                    # compile and run (Linux)
./eris game.ers --windows          # cross-compile to Windows — produces game.exe
./eris game.ers -o mygame          # compile to a named binary
./eris game.ers --emit             # print generated C++ to stdout, no compile
./eris game.ers --windows -o shoot # named Windows binary — produces shoot.exe
```

### Platform Differences

| | Linux | Windows |
|--|-------|---------|
| Compiler | `clang++` or `g++` | `x86_64-w64-mingw32-g++` |
| C++ standard | C++26 | C++20 |
| After build | Binary runs immediately, then is deleted | `.exe` saved to disk |
| Audio | Requires `ffplay` on PATH | Built-in via waveOut |
| TTF fonts | Supported via FreeType | `font_load_ttf` always returns `false` |
| Runtime deps | None | None — statically linked, no DLLs |

Windows `.exe` files are fully self-contained and run on any Windows machine or through Wine.

---

## Language Basics

### Entry Point

Eris has no explicit `main()`. All top-level statements outside function bodies compile directly into `int main()`. Functions and constants at the top level compile to free functions and `constexpr` globals placed before `main`.

```eris
out "Hello, world!";
```

```eris
win_open(800, 600, "My Game");
time_init();
time_set_fps(60);

lp (win_is_open()) {
    time_frame_begin();
    time_tick();
    f dt = time_delta();
    draw_clear(COL_BLACK);
    win_present();
    time_frame_end();
}
```

---

### Type System

Every type keyword is **reserved** and cannot be used as a variable, parameter, or function name.

| Eris | C++ | Notes |
|------|-----|-------|
| `i` | `int32_t` | Default integer |
| `i8` | `int8_t` | |
| `i16` | `int16_t` | |
| `i32` | `int32_t` | Alias for `i` |
| `i64` | `int64_t` | |
| `u` | `uint32_t` | Default unsigned; used for packed colours |
| `u8` | `uint8_t` | |
| `u16` | `uint16_t` | |
| `u32` | `uint32_t` | Alias for `u` |
| `u64` | `uint64_t` | |
| `f` | `float` | 32-bit float |
| `d` | `double` | 64-bit float |
| `ld` | `long double` | Used throughout the math and vector stdlib |
| `l` | `long` | |
| `ll` | `long long` | |
| `b` | `bool` | |
| `s` | `std::string` | |
| `v` | `void` | Return type only |

---

### Variables

```eris
i score  = 0;
f speed  = 1.5;
b alive  = true;
s name   = "player";
u col    = 0xFF8800;
i64 big  = 1000000000;
```

Type keyword first, then name, then `=` and an initialiser. There is no `auto` — types are always explicit.

---

### Constants

```eris
const i TILE_SIZE = 32;
const f GRAVITY   = 9.81;
const u SKY       = 0x87CEEB;
```

`const` emits `constexpr` and is file-scope only. Numeric and boolean types only — `const s` is not valid C++. For constant strings, use a zero-argument function:

```eris
fn s game_title() { ret "My Game"; }
```

---

### Operators

#### Arithmetic and Assignment

Standard: `+` `-` `*` `/` `%`

Compound assignment: `+=` `-=` `*=` `/=` `%=` `&=` `|=` `^=` `<<=` `>>=`

Increment / decrement: `++` `--` (both prefix and postfix)

#### Comparison

The symbols `==` `!=` `<` `<=` `>` `>=` are not valid in Eris code — they are valid only inside `raw{}` C++ blocks.

| Eris | Meaning |
|------|---------|
| `eq` | equal |
| `neq` | not equal |
| `lt` | less than |
| `lte` | less than or equal |
| `gt` | greater than |
| `gte` | greater than or equal |

#### Logical

| Eris | C++ |
|------|-----|
| `and` | `&&` |
| `or` | `\|\|` |
| `not` | `!` |

#### Bitwise

| Eris | C++ | Note |
|------|-----|------|
| `bnd` | `&` | Bitwise AND |
| `bor` | `\|` | Bitwise OR. A bare `\|` is a syntax error in Eris |
| `bxor` | `^` | Bitwise XOR |
| `bnot` | `~` | Bitwise NOT |
| `shl` | `<<` | Left shift |
| `shr` | `>>` | Right shift |

#### Hex Literals

```eris
u col  = 0xFF8800;
i mask = 0x0F;
```

#### Type Casting

`cast(type)` emits a C-style cast. It truncates — it does not round.

```eris
i n     = cast(i) 3.9;                   // → 3
f ratio = cast(f) count / cast(f) total;
u px    = cast(u) packed;
```

Use `round(x)` before casting if nearest-integer behaviour is needed.

---

### Control Flow

#### `chk` / `el`

```eris
chk (hp lt 20) {
    heal();
} el {
    attack();
}

chk (state eq 0) {
    run_menu();
} el chk (state eq 1) {
    run_game();
} el {
    run_credits();
}
```

#### `match` / `case`

Integer match compiles to a C++ `switch` with an implicit `break` after each block. String match compiles to an `if`/`else if` chain. An `el` block is the default.

```eris
match (dir) {
    case 0 { move_up(); }
    case 1 { move_down(); }
    el     { stop(); }
}

match (cmd) {
    case "fire" { shoot(); }
    case "jump" { jump(); }
    el          { out "unknown"; }
}
```

`brk` inside a `case` is an explicit break. An integer `case` with no braces falls through to the next.

#### `lp` — while loop

```eris
lp (win_is_open()) { update(); render(); }

lp (true) {
    chk (done) { brk; }
    process();
}
```

#### `flp` — for loop

```eris
flp (i k = 0; k lt 10; k++) { process(k); }

flp (i x = 0; x lt grid_w; x += tile_size) {
    draw_vline(x, 0, grid_h, COL_GRAY);
}
```

The increment slot accepts any assignment expression: `++`, `--`, `+=`, `-=`, `*=`, `/=`, `%=`, or plain assignment.

#### `brk` and `cnt`

`brk` breaks out of the current loop or `match` case. `cnt` continues to the next loop iteration. `cnt` is a reserved keyword — never use it as a variable name.

---

### Functions

```eris
fn i add(i xv, i yv)  { ret xv + yv; }
fn b is_dead(i hp)    { ret hp lte 0; }
fn v log_val(i n)     { out n; }
```

- `fn` declares a function. The return type follows immediately.
- `ret` returns a value. Void functions use bare `ret;` or fall off the end.
- All functions are forward-declared automatically — call order within a file does not matter.
- Functions compile above `int main()` and cannot see top-level variables.

#### Reference Parameters

```eris
fn v swap(i& av, i& bv) {
    i tmp = av;
    av = bv;
    bv = tmp;
}
```

#### Array Parameters

```eris
fn v scale_all(i[]& data, i factor) {
    i k = 0;
    lp (k lt arr_size(data)) { data[k] *= factor; k++; }
}
```

#### Returning Custom Types

```eris
fn Vec2 midpoint(Vec2 av, Vec2 bv) {
    ret v2((av.x + bv.x) * 0.5, (av.y + bv.y) * 0.5);
}

fn Bullet bullet_make(f xv, f yv, f vx, f vy) {
    Bullet bul;
    bul.xv = xv; bul.yv = yv;
    bul.vx = vx; bul.vy = vy;
    bul.alive = true;
    ret bul;
}
```

---

### Structs

Declared with `str`. `str` is a reserved keyword.

```eris
str Bullet {
    f xv;
    f yv;
    f vx;
    f vy;
    b alive;
};
```

Structs have no constructors. Fields are accessed with `.`. Structs can be passed by value or reference, and stored in dynamic arrays:

```eris
Bullet[] bullets;
arr_push(bullets, bul);
lp (i k = 0; k lt arr_size(bullets); k++) {
    bullets[k].xv += bullets[k].vx;
}
```

---

### Enums

```eris
en State {
    ST_MENU = 0,
    ST_PLAY = 1,
    ST_OVER = 2
};
```

Member access uses `EnumName.MEMBER` in source; emits `EnumName::MEMBER` in C++. All enum values are `int32_t`.

```eris
i cur = State.ST_MENU;

match (cur) {
    case State.ST_MENU { draw_menu(); }
    case State.ST_PLAY { draw_game(); }
    case State.ST_OVER { draw_over(); }
}
```

---

### Arrays

#### Fixed-Size

```eris
i[10] scores;
f[3]  rgb;
scores[0] = 100;
```

Emits a C-style array. Size must be a compile-time constant.

#### Dynamic

Type followed by `[]` declares a `std::vector`:

```eris
u[] pixels;
i[] path;
Bullet[] bullets;
Vec2[] waypoints;
```

#### Array Builtins

| Function | Returns | Description |
|----------|---------|-------------|
| `arr_push(a, v)` | `v` | Append |
| `arr_pop(a)` | `v` | Remove last |
| `arr_size(a)` | `i` | Element count |
| `arr_empty(a)` | `b` | True if empty |
| `arr_front(a)` | ref | First element |
| `arr_back(a)` | ref | Last element |
| `arr_clear(a)` | `v` | Remove all |
| `arr_resize(a, n)` | `v` | Resize to n |
| `arr_reserve(a, n)` | `v` | Reserve capacity |
| `arr_insert(a, idx, v)` | `v` | Insert at index |
| `arr_remove(a, idx)` | `v` | Remove at index |
| `arr_fill(a, n, v)` | `v` | Assign n copies of v |
| `arr_sort(a)` | `v` | Sort ascending |
| `arr_rev(a)` | `v` | Reverse in place |
| `arr_contains(a, v)` | `b` | True if v is present |

---

### Strings

All string operations are free functions — there is no method syntax.

| Function | Returns | Description |
|----------|---------|-------------|
| `len(sv)` | `i` | String length |
| `substr(sv, start, n)` | `s` | Extract substring |
| `find(sv, sub)` | `i` | First occurrence index, or -1 |
| `ord(sv)` | `i` | ASCII value of first character |
| `chr(n)` | `s` | Single-character string from ASCII code |
| `fmt(n)` | `s` | Integer to decimal string |
| `num(sv)` | `i` | Parse string to integer |
| `numf(sv)` | `f` | Parse string to float |
| `numd(sv)` | `d` | Parse string to double |

Concatenation uses `+=`:

```eris
s msg = "Score: ";
msg += fmt(score);
```

---

### I/O

`out` prints to stdout followed by a newline. Multiple comma-separated values print on the same line:

```eris
out "hello";
out score;
out "x=", xv, " y=", yv;
```

`in` reads whitespace-delimited input from stdin into an existing variable:

```eris
s name;  in name;
i nv;    in nv;
```

---

### File Inclusion (`add`)

```eris
add "mylib.ers";
add "entities/bullet.ers";
```

Processed at parse time. The file is inlined into the same translation unit. No include guards exist — each `.ers` file must be added exactly once. The stdlib and game library are injected automatically; never add them manually.

---

### Inline C++ (`raw{}`)

`raw{}` embeds verbatim C++ into the generated output, placed before `int main()`. Everything defined inside is globally visible to Eris code.

```eris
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

This is the standard pattern for all shared mutable state — top-level Eris variables land in `int main()` and are invisible to functions, so any state that multiple functions share must live in a `raw{}` block as `static` variables.

#### `@eris_link` Pragma

```eris
raw {
    // @eris_link X11
    #include <X11/Xlib.h>
}
```

The compiler scans the generated C++ for `// @eris_link <lib>` and appends `-l<lib>` to the link command. Multiple pragmas across multiple blocks all apply.

#### `@eris_cflag` Pragma

```eris
raw {
    // @eris_cflag -I/usr/include/freetype2
    #include <ft2build.h>
}
```

---

## Generated Code Structure

The compiler emits a single `.cpp` file in this exact order:

1. Standard library preamble (`stdlib.cpp`) — math, vectors, physics, time, RNG, file I/O, save data
2. Game library source (`glib.cpp` or `gwlib.cpp`) — window, draw, input, audio, noise, tilemap, etc.
3. User `raw{}` blocks — in source order
4. Enum declarations
5. `const` declarations (as `constexpr`)
6. Struct declarations
7. Function prototypes for all `fn` declarations
8. Function definitions
9. `int main() {` — all top-level non-declaration statements in source order, then `return 0;`

---

## Standard Library

Built into every `.ers` program with no `add` statement required.

> **Name collision warning:** these names are global `inline` functions and cannot be used as Eris function names: `sin` `cos` `tan` `asin` `acos` `atan` `atan2` `sqrt` `cbrt` `hypot` `exp` `log` `log2` `log10` `floor` `ceil` `round` `pow` `clamp` `min` `max` `lerp` `smoothstep` `step` `wrap` `remap` `fract` `abso` `sign`.

---

### Math

All functions take and return `ld` (long double) unless otherwise noted.

#### Mathematical Constants

Zero-argument functions, not compile-time values:

`pi()` `tau()` `e()` `phi()` `sqrt2()` `deg2rad()` `rad2deg()`

#### General Arithmetic

| Function | Returns | Description |
|----------|---------|-------------|
| `abso(x)` | `ld` | Absolute value |
| `sign(x)` | `i` | -1, 0, or 1 |
| `min(x, y)` | `ld` | Minimum |
| `max(x, y)` | `ld` | Maximum |
| `clamp(v, lo, hi)` | `ld` | Clamp to [lo, hi] |
| `lerp(a, b, t)` | `ld` | Linear interpolation |
| `smoothstep(lo, hi, x)` | `ld` | Hermite interpolation |
| `smootherstep(lo, hi, x)` | `ld` | Perlin's smoother-step |
| `step(edge, x)` | `ld` | 0 if x < edge, else 1 |
| `remap(v, il, ih, ol, oh)` | `ld` | Map from one range to another |
| `wrap(v, lo, hi)` | `ld` | Wrap into [lo, hi) |
| `fmod_manual(x, y)` | `ld` | Floating-point modulo |
| `floor(x)` | `i` | Floor |
| `ceil(x)` | `i` | Ceiling |
| `round(x)` | `i` | Nearest integer |
| `fract(x)` | `ld` | Fractional part |
| `sqrt(x)` | `ld` | Square root; -1.0 for negative input |
| `cbrt(x)` | `ld` | Cube root |
| `hypot(x, y)` | `ld` | √(x²+y²) |
| `fact(n)` | `ld` | Factorial; takes `i` |
| `exp(x)` | `ld` | eˣ |
| `log(x)` | `ld` | Natural logarithm |
| `log2(x)` | `ld` | Log base 2 |
| `log10(x)` | `ld` | Log base 10 |
| `logb(x, b)` | `ld` | Log base b |
| `pow(base, ex)` | `ld` | Power |
| `is_pow2(n)` | `b` | True if n is a power of two; takes `i` |
| `next_pow2(n)` | `i` | Smallest power of two ≥ n |

#### Integer Utilities

| Function | Returns | Description |
|----------|---------|-------------|
| `iabs(x)` | `i` | Absolute value of an integer |
| `imin(x, y)` | `i` | Minimum of two integers |
| `imax(x, y)` | `i` | Maximum of two integers |
| `iclamp(v, lo, hi)` | `i` | Clamp integer to [lo, hi] |

#### Trigonometry

All angles in radians.

| Function | Returns | Description |
|----------|---------|-------------|
| `sin(x)` | `ld` | Sine |
| `cos(x)` | `ld` | Cosine |
| `tan(x)` | `ld` | Tangent |
| `asin(x)` | `ld` | Arcsine |
| `acos(x)` | `ld` | Arccosine |
| `atan(x)` | `ld` | Arctangent |
| `atan2(y, x)` | `ld` | Two-argument arctangent |
| `to_rad(deg)` | `ld` | Degrees to radians |
| `to_deg(rad)` | `ld` | Radians to degrees |
| `angle_diff(from, to)` | `ld` | Signed shortest difference in (−π, π] |
| `angle_move(from, to, step)` | `ld` | Move `from` toward `to` by at most `step` |

#### Approximate Equality

`nearly_eq(a, b, eps)` → `b`   `nearly_zero(x, eps)` → `b`

---

### Vec2

2D vector. `Vec2` has `ld` fields `x` and `y`.

#### Constructors

| Function | Returns | Description |
|----------|---------|-------------|
| `v2(x, y)` | `Vec2` | Construct from components |
| `v2_zero()` | `Vec2` | (0, 0) |
| `v2_one()` | `Vec2` | (1, 1) |
| `v2_up()` | `Vec2` | (0, −1) |
| `v2_down()` | `Vec2` | (0, 1) |
| `v2_left()` | `Vec2` | (−1, 0) |
| `v2_right()` | `Vec2` | (1, 0) |
| `v2_from_angle(a)` | `Vec2` | Unit vector at angle a (radians) |

#### Arithmetic

| Function | Returns | Description |
|----------|---------|-------------|
| `v2_add(a, b)` | `Vec2` | a + b |
| `v2_sub(a, b)` | `Vec2` | a − b |
| `v2_mul(a, scalar)` | `Vec2` | Scale by scalar |
| `v2_div(a, scalar)` | `Vec2` | Divide by scalar |
| `v2_neg(a)` | `Vec2` | Negate: (−x, −y) |
| `v2_scale(a, b)` | `Vec2` | Component-wise multiply |

#### Geometry

| Function | Returns | Description |
|----------|---------|-------------|
| `v2_len(a)` | `ld` | Length |
| `v2_len_sq(a)` | `ld` | Length squared |
| `v2_dist(a, b)` | `ld` | Distance |
| `v2_dist_sq(a, b)` | `ld` | Distance squared |
| `v2_norm(a)` | `Vec2` | Unit vector; zero if input is zero |
| `v2_norm_or(a, fallback)` | `Vec2` | Unit vector, or fallback |
| `v2_dot(a, b)` | `ld` | Dot product |
| `v2_cross(a, b)` | `ld` | 2D cross product (scalar) |
| `v2_perp(a)` | `Vec2` | Perpendicular: (−y, x) |
| `v2_angle(a)` | `ld` | Angle of the vector |
| `v2_angle_between(a, b)` | `ld` | Signed angle from a to b |
| `v2_rotate(a, angle)` | `Vec2` | Rotate by angle |
| `v2_project(a, b)` | `Vec2` | Project a onto b |
| `v2_reflect(a, n)` | `Vec2` | Reflect around unit normal n |
| `v2_lerp(a, b, t)` | `Vec2` | Linear interpolation |
| `v2_move_toward(a, tgt, md)` | `Vec2` | Move at most md toward tgt |
| `v2_abs(a)` | `Vec2` | Component-wise absolute value |
| `v2_min(a, b)` | `Vec2` | Component-wise minimum |
| `v2_max(a, b)` | `Vec2` | Component-wise maximum |
| `v2_clamp(v, lo, hi)` | `Vec2` | Component-wise clamp |
| `v2_floor(a)` | `Vec2` | Component-wise floor |
| `v2_ceil(a)` | `Vec2` | Component-wise ceiling |
| `v2_eq(a, b)` | `b` | Exact equality |
| `v2_nearly_eq(a, b, eps)` | `b` | Approximate equality |
| `v2_is_zero(a)` | `b` | True if length squared < 1e-7 |

---

### Vec3

3D vector. `Vec3` has `ld` fields `x`, `y`, `z`.

#### Constructors

| Function | Returns | Description |
|----------|---------|-------------|
| `v3(x, y, z)` | `Vec3` | Construct from components |
| `v3_zero()` | `Vec3` | (0, 0, 0) |
| `v3_one()` | `Vec3` | (1, 1, 1) |
| `v3_right()` | `Vec3` | (1, 0, 0) |
| `v3_up()` | `Vec3` | (0, 1, 0) |
| `v3_fwd()` | `Vec3` | (0, 0, 1) |
| `v3_left()` | `Vec3` | (−1, 0, 0) |
| `v3_down()` | `Vec3` | (0, −1, 0) |
| `v3_back()` | `Vec3` | (0, 0, −1) |

#### Arithmetic

| Function | Returns | Description |
|----------|---------|-------------|
| `v3_add(a, b)` | `Vec3` | a + b |
| `v3_sub(a, b)` | `Vec3` | a − b |
| `v3_mul(a, scalar)` | `Vec3` | Scale by scalar |
| `v3_div(a, scalar)` | `Vec3` | Divide by scalar |
| `v3_neg(a)` | `Vec3` | Negate |
| `v3_scale(a, b)` | `Vec3` | Component-wise multiply |

#### Geometry

| Function | Returns | Description |
|----------|---------|-------------|
| `v3_len(a)` | `ld` | Length |
| `v3_len_sq(a)` | `ld` | Length squared |
| `v3_dist(a, b)` | `ld` | Distance |
| `v3_dist_sq(a, b)` | `ld` | Distance squared |
| `v3_norm(a)` | `Vec3` | Unit vector; zero if input is zero |
| `v3_norm_or(a, fallback)` | `Vec3` | Unit vector, or fallback |
| `v3_dot(a, b)` | `ld` | Dot product |
| `v3_cross(a, b)` | `Vec3` | Cross product |
| `v3_project(a, b)` | `Vec3` | Project a onto b |
| `v3_reflect(a, n)` | `Vec3` | Reflect around unit normal n |
| `v3_angle_between(a, b)` | `ld` | Angle between two vectors |
| `v3_lerp(a, b, t)` | `Vec3` | Linear interpolation |
| `v3_slerp(a, b, t)` | `Vec3` | Spherical interpolation |
| `v3_move_toward(a, tgt, md)` | `Vec3` | Move at most md toward tgt |
| `v3_abs(a)` | `Vec3` | Component-wise absolute value |
| `v3_min(a, b)` | `Vec3` | Component-wise minimum |
| `v3_max(a, b)` | `Vec3` | Component-wise maximum |
| `v3_clamp(v, lo, hi)` | `Vec3` | Component-wise clamp |
| `v3_floor(a)` | `Vec3` | Component-wise floor |
| `v3_ceil(a)` | `Vec3` | Component-wise ceiling |
| `v3_eq(a, b)` | `b` | Exact equality |
| `v3_nearly_eq(a, b, eps)` | `b` | Approximate equality |
| `v3_is_zero(a)` | `b` | True if length squared < 1e-7 |

---

### Calculus

#### Bézier Curves (2D)

```eris
Vec2 pt   = bezier_q(p0, p1, p2, t);          // quadratic, point at t
Vec2 tan  = bezier_q_tan(p0, p1, p2, t);      // analytic tangent
Vec2 pt2  = bezier_c(p0, p1, p2, p3, t);      // cubic
Vec2 tan2 = bezier_c_tan(p0, p1, p2, p3, t);
Vec2 cr   = catmull_rom2(p0, p1, p2, p3, t);  // passes through p1 and p2
```

#### Bézier Curves (3D)

`bezier3_q` `bezier3_q_tan` `bezier3_c` `bezier3_c_tan` `catmull_rom3` — identical signatures, `Vec3` instead of `Vec2`.

#### Polynomials

Coefficients in a `ld[]` from lowest to highest degree. Horner's method evaluation.

```eris
ld[] poly;
arr_push(poly, 1.0);  // 1
arr_push(poly, 2.0);  // 2x
arr_push(poly, 1.0);  // x²  →  p(x) = (x+1)²

ld val   = poly_eval(poly, 3.0);        // 16
ld deriv = poly_deriv_eval(poly, 3.0);  //  8
```

#### Finite Differences

| Function | Description |
|----------|-------------|
| `deriv_fwd(y0, y1, h)` | Forward difference — O(h) |
| `deriv_back(ym1, y0, h)` | Backward difference — O(h) |
| `deriv_cent(ym1, yp1, h)` | Central difference — O(h²) |
| `deriv2_cent(ym1, y0, yp1, h)` | Second derivative |

#### Numerical Integration

Both take a `ld[]` of evenly-spaced samples and a step size `dx`.

| Function | Description |
|----------|-------------|
| `integrate_trap(y[], dx)` | Trapezoidal rule — O(h²) |
| `integrate_simp(y[], dx)` | Simpson's 1/3 rule — O(h⁴), exact for cubics |

---

### Linear Algebra

Row-major matrix types `Mat2`, `Mat3`, `Mat4`, and quaternion `Quat`.

#### Mat2

```eris
Mat2 id   = mat2_id();
Mat2 rv   = mat2_rot(angle);
Mat2 sv   = mat2_scale(sx, sy);
Mat2 prod = mat2_mul(a, b);
Mat2 inv  = mat2_inv(m);
Mat2 tp   = mat2_transpose(m);
ld   det  = mat2_det(m);
ld   el   = mat2_get(m, row, col);
Vec2 tv   = mat2_mul_v2(m, v);
```

`mat2_zero()` is also available for the zero matrix.

#### Mat3

```eris
Mat3 id   = mat3_id();
Mat3 rx   = mat3_rot_x(angle);
Mat3 ry   = mat3_rot_y(angle);
Mat3 rz   = mat3_rot_z(angle);
Mat3 sv   = mat3_scale(sx, sy, sz);
Mat3 prod = mat3_mul(a, b);
Mat3 inv  = mat3_inv(m);
Mat3 tp   = mat3_transpose(m);
ld   det  = mat3_det(m);
ld   el   = mat3_get(m, row, col);
Vec3 tv   = mat3_mul_v3(m, v);
```

`mat3_zero()` is also available for the zero matrix.

#### Mat4

```eris
Mat4 id   = mat4_id();
Mat4 tr   = mat4_translate(tx, ty, tz);
Mat4 sc   = mat4_scale(sx, sy, sz);
Mat4 rx   = mat4_rot_x(angle);
Mat4 ry   = mat4_rot_y(angle);
Mat4 rz   = mat4_rot_z(angle);
Mat4 ra   = mat4_rot_axis(axis_v3, angle);
Mat4 prod = mat4_mul(a, b);
Mat4 inv  = mat4_inv(m);          // returns identity if singular
Mat4 tp   = mat4_transpose(m);
ld   el   = mat4_get(m, row, col);

Vec3 pt  = mat4_mul_pt(m, v);    // w=1: translation applies
Vec3 dir = mat4_mul_dir(m, v);   // w=0: translation ignored

Mat4 proj = mat4_perspective(fov_y, aspect, near_z, far_z);
Mat4 orth = mat4_ortho(left, right, bottom, top, near, far);
Mat4 view = mat4_look_at(eye_v3, target_v3, up_v3);
Mat4 trs  = mat4_trs(translation_v3, rotation_q, scale_v3);
```

#### Quat

Unit quaternions for 3D rotation. Fields `x`, `y`, `z`, `w` (w is the scalar part).

```eris
Quat qi   = quat_id();
Quat qv   = quat_from_axis_angle(axis_v3, angle);
Quat qv2  = quat_from_euler(pitch, yaw, roll);
Quat prod = quat_mul(a, b);
Quat inv  = quat_inv(q);
Quat conj = quat_conjugate(q);
Quat norm = quat_norm(q);
ld   dot  = quat_dot(a, b);
Quat sl   = quat_slerp(a, b, t);

Vec3 rv   = quat_apply(q, v);
Mat4 mv   = quat_to_mat4(q);
Quat qv3  = quat_from_mat4(m);
ld   ang  = quat_angle(q);
Vec3 axis = quat_axis(q);
```

**`quat_from_euler` axis mapping:**

| Parameter | Axis |
|-----------|------|
| `pitch` | Y |
| `yaw` | Z |
| `roll` | X |

---

### Physics2D

#### AABB

Stored as centre + half-extents.

```eris
AABB box  = aabb(cx, cy, hw, hh);
AABB box2 = aabb_from_tl(x, y, w, h);

b hit    = aabb_overlaps(a, b);
b pt     = aabb_contains_pt(box, v2_pt);
b inn    = aabb_contains_aabb(outer, inner);
Vec2 pen = aabb_penetration(a, b);
Vec2 mtv = aabb_mtv(a, b);

AABB mv  = aabb_move(box, delta_v2);
AABB big = aabb_expand(box, amount);
AABB uni = aabb_union(a, b);

Vec2 cen = aabb_centre(box);   Vec2 sz  = aabb_size(box);
Vec2 mn  = aabb_min(box);      Vec2 mx  = aabb_max(box);
ld left  = aabb_left(box);     ld right = aabb_right(box);
ld top   = aabb_top(box);      ld bot   = aabb_bottom(box);
```

#### Circle

```eris
Circle cv  = circle(cx, cy, r);
Circle mv  = circle_move(cv, delta_v2);
Vec2 cen   = circle_centre(cv);

b hit    = circle_overlaps(a, b);
b pt     = circle_contains_pt(cv, v2_pt);
Vec2 mtv = circle_mtv(a, b);
b hit2   = circle_aabb_overlaps(cv, box);
Vec2 mv2 = circle_aabb_mtv(cv, box);
```

#### Body2D

```eris
Body2D body = body2d(px, py, mass, drag);

body_impulse(body, ix, iy);
body_force(body, fx, fy, dt);
body_update(body, dt);
body_limit_speed(body, max_speed);

Vec2 pos = body_pos(body);   Vec2 vel = body_vel(body);
ld   spd = body_speed(body);

AABB   box = body_aabb(body, hw, hh);
Circle cir = body_circle(body, r);

resolve_elastic(a, b, mtv, restitution);
```

#### Ray Casting (2D)

```eris
RayHit hv  = ray_vs_aabb(ox, oy, dx, dy, box);
RayHit hv2 = ray_vs_circle(ox, oy, dx, dy, circ);
// hv.hit → b   hv.t → ld   hv.nx / hv.ny → ld

RayHit miss = ray_hit_none();
```

---

### Physics3D

#### AABB3

Axis-aligned bounding box in 3D, stored as centre + half-extents.

```eris
AABB3 box  = aabb3(cx, cy, cz, hw, hh, hd);
AABB3 box2 = aabb3_from_tl(x, y, z, w, h, d);

b hit    = aabb3_overlaps(a, b);
b pt     = aabb3_contains_pt(box, v3_pt);
Vec3 mtv = aabb3_mtv(a, b);

AABB3 mv  = aabb3_move(box, delta_v3);
AABB3 big = aabb3_expand(box, amount);

Vec3 cen = aabb3_centre(box);
ld left  = aabb3_left(box);    ld right = aabb3_right(box);
ld top   = aabb3_top(box);     ld bot   = aabb3_bottom(box);
ld bk    = aabb3_back(box);    ld fr    = aabb3_front(box);
```

#### Sphere

```eris
Sphere sv  = sphere(cx, cy, cz, r);
Sphere mv  = sphere_move3(sv, delta_v3);
Vec3 cen   = sphere_centre3(sv);

b hit    = sphere_overlaps3(a, b);
b pt     = sphere_contains_pt3(sv, v3_pt);
Vec3 mtv = sphere_mtv3(a, b);
b hit2   = sphere_aabb3_overlaps(sv, box);
```

#### Plane3

```eris
Plane3 pv  = plane3_from_pt_normal(pt_v3, n_v3);
Plane3 pv2 = plane3_from_pts(a_v3, b_v3, c_v3);

ld   dist = plane3_dist(pv, pt_v3);        // signed distance; negative = behind
i    side = plane3_side(pv, pt_v3);        // -1, 0, or 1
Vec3 proj = plane3_project_pt(pv, pt_v3);  // closest point on the plane
Vec3 nv   = plane3_normal(pv);
```

#### Body3D

```eris
Body3D bv = body3d(px, py, pz, mass, drag);

body3d_impulse(bv, ix, iy, iz);
body3d_force(bv, fx, fy, fz, dt);
body3d_gravity(bv, 9.81, dt);
body3d_update(bv, dt);
body3d_limit_speed(bv, max_speed);

Vec3 pos = body3d_pos(bv);   Vec3 vel = body3d_vel(bv);
ld   spd = body3d_speed(bv);

Sphere hs = body3d_sphere(bv, r);
AABB3  hb = body3d_aabb3(bv, hw, hh, hd);

resolve3d_elastic(a, b, mtv_v3, restitution);
```

Drag is exponential: `(1 - drag)^dt` per frame — frame-rate independent.

#### Ray3 / RayHit3

```eris
Ray3    rv   = ray3(ox, oy, oz, dx, dy, dz);
Ray3    rv2  = ray3_from_pts(origin_v3, target_v3);
Vec3    pt   = ray3_at(rv, t);

RayHit3 hv  = ray3_vs_sphere(rv, sp);
RayHit3 hv2 = ray3_vs_aabb3(rv, box);
RayHit3 hv3 = ray3_vs_plane3(rv, pl);
// hv.hit → b   hv.t → ld   hv.nx / hv.ny / hv.nz → ld

RayHit3 miss = rayhit3_none();
```

---

### Time

```eris
time_init();
time_set_fps(60);

lp (win_is_open()) {
    time_frame_begin();
    time_tick();
    f dt = time_delta();
    // ...
    time_frame_end();
}
```

| Function | Returns | Description |
|----------|---------|-------------|
| `time_init()` | `v` | Initialise; call once at startup |
| `time_tick()` | `v` | Compute delta time for this frame |
| `time_delta()` | `f` | Seconds since last `time_tick()`, capped at 0.1 |
| `time_fps()` | `f` | Instantaneous FPS |
| `time_ms()` | `f` | Milliseconds since `time_init()` |
| `time_sec()` | `f` | Seconds since `time_init()` |
| `time_set_fps(n)` | `v` | Cap frame rate; 0 = uncapped |
| `time_frame_begin()` | `v` | Mark frame start |
| `time_frame_end()` | `v` | Sleep to meet target frame rate |

---

### RNG

| Function | Returns | Description |
|----------|---------|-------------|
| `rng_seed(n)` | `v` | Seed with an `i` |
| `rng_next()` | `i` | Raw output in [0, 99999] |
| `rng_int(n)` | `i` | Integer in [0, n) |
| `rng_f()` | `f` | Float in [0.0, 1.0) |
| `rng_range(lo, hi)` | `f` | Float in [lo, hi) |

---

### File I/O

All functions return `b`. Read functions leave the output variable unchanged on failure.

```eris
b ok  = file_write("log.txt", "data\n");
b ok2 = file_append("log.txt", "more\n");

s content;
b ok3 = file_read("log.txt", content);

s[] lines;
b ok4 = file_read_lines("data.txt", lines);
file_write_lines("out.txt", lines);
file_append_line("log.txt", "one line");

b exists  = file_exists("save.dat");
i bytes   = file_size("save.dat");     // -1 on failure
b copied  = file_copy("src.txt", "dst.txt");
b deleted = file_delete("tmp.txt");
```

---

### Save Data

Typed key-value persistence with atomic writes. Crash-safe. Adding new keys does not break old saves.

```eris
save_set_i("score",  9001);
save_set_f("volume", 0.75);
save_set_s("name",   "Alice");
save_write("game.sav");

save_read("game.sav");
i sc  = save_get_i("score",  0);
f vol = save_get_f("volume", 1.0);
s nm  = save_get_s("name",   "Player");
```

| Function | Returns | Description |
|----------|---------|-------------|
| `save_set_i(key, val)` | `v` | Store integer |
| `save_set_f(key, val)` | `v` | Store float |
| `save_set_s(key, val)` | `v` | Store string |
| `save_get_i(key, default)` | `i` | Read integer, or default |
| `save_get_f(key, default)` | `f` | Read float, or default |
| `save_get_s(key, default)` | `s` | Read string, or default |
| `save_has(key)` | `b` | True if key exists |
| `save_remove(key)` | `v` | Delete a key |
| `save_clear()` | `v` | Delete all keys from memory |
| `save_write(path)` | `b` | Write atomically |
| `save_read(path)` | `b` | Load from file |
| `save_count()` | `i` | Number of keys in memory |

File format: `T:key=value` per line (T = `i`, `f`, or `s`). Lines starting with `#` are comments.

> **Type contract:** a key stored with `save_set_i` will not be returned by `save_get_f`. Use the matching getter.

---

## Game Library

Built into every `.ers` program. No `add` statement required. The Eris API is identical on Linux and Windows.

---

### Window

The window owns a flat pixel framebuffer. All drawing writes to it; `win_present()` blits it to the screen. Origin (0, 0) is top-left; X right, Y down.

```eris
win_open(800, 600, "My Game");

lp (win_is_open()) {
    input_update();
    lp (win_poll()) {
        input_on_event();
        chk (win_ev_kind() eq EvKind.EV_QUIT)   { win_close(); }
        chk (win_ev_kind() eq EvKind.EV_KEYDOWN) {
            chk (win_ev_key() eq Key.KEY_ESC)    { win_close(); }
        }
    }
    draw_clear(COL_BLACK);
    win_present();
}
```

| Function | Returns | Description |
|----------|---------|-------------|
| `win_open(w, h, title)` | `v` | Open the window |
| `win_close()` | `v` | Close the window |
| `win_present()` | `v` | Blit framebuffer to screen |
| `win_clear(col)` | `v` | Fill framebuffer |
| `win_set_pixel(x, y, col)` | `v` | Write one pixel |
| `win_is_open()` | `b` | True while window is open |
| `win_width()` | `i` | Window width in pixels |
| `win_height()` | `i` | Window height in pixels |
| `win_poll()` | `b` | Dequeue one event; true while events remain |
| `win_ev_kind()` | `i` | Event type |
| `win_ev_key()` | `i` | Key or button code |
| `win_ev_mx()` | `i` | Mouse X for this event |
| `win_ev_my()` | `i` | Mouse Y for this event |

**`EvKind` enum:**
`EV_NONE` `EV_QUIT` `EV_KEYDOWN` `EV_KEYUP` `EV_MOUSEMOVE` `EV_MOUSEDOWN` `EV_MOUSEUP`

**`Key` enum:**
`KEY_NONE` `KEY_UP` `KEY_DOWN` `KEY_LEFT` `KEY_RIGHT` `KEY_W` `KEY_A` `KEY_S` `KEY_D` `KEY_SPACE` `KEY_ENTER` `KEY_ESC` `KEY_F` `KEY_R` `KEY_Q` `KEY_E` `KEY_Z` `KEY_X` `KEY_C` `KEY_TAB` `KEY_BACKSPACE` `KEY_0`–`KEY_9`

**`MouseBtn` enum:**
`BTN_LEFT` `BTN_MIDDLE` `BTN_RIGHT`

---

### Colour

Colours are `u` (`uint32_t`) values packed as `0x00RRGGBB`. Alpha is unused.

| Function | Returns | Description |
|----------|---------|-------------|
| `color_rgb(r, g, b)` | `u` | Pack from 0–255 components |
| `color_r(col)` | `i` | Extract red |
| `color_g(col)` | `i` | Extract green |
| `color_b(col)` | `i` | Extract blue |
| `color_lerp(a, b, t)` | `u` | Interpolate two colours |
| `color_darken(col, t)` | `u` | Scale brightness down by t [0, 1] |
| `color_lighten(col, t)` | `u` | Blend toward white by t [0, 1] |
| `color_invert(col)` | `u` | Invert all channels |
| `color_gray(lum)` | `u` | Greyscale from luminance integer |
| `color_hsv(h, s, v)` | `u` | From hue [0, 360], saturation [0, 1], value [0, 1] |
| `color_hue_shift(col, deg)` | `u` | Rotate hue by degrees |
| `color_saturate(col, amt)` | `u` | Add to saturation (negative desaturates) |
| `color_brighten(col, amt)` | `u` | Add to value (negative darkens) |

**Built-in colour constants:**
`COL_BLACK` `COL_WHITE` `COL_RED` `COL_GREEN` `COL_BLUE` `COL_YELLOW` `COL_CYAN` `COL_MAGENTA` `COL_ORANGE` `COL_PURPLE` `COL_PINK` `COL_GRAY` `COL_DKGRAY` `COL_LTGRAY` `COL_DKRED` `COL_DKGREEN` `COL_DKBLUE` `COL_SKY` `COL_TEAL` `COL_BROWN` `COL_CREAM`

---

### Draw

A software rasteriser writing to the window framebuffer. (0, 0) is top-left; X right, Y down.

**Core:**
`draw_clear(col)` — fill framebuffer.
`draw_pixel(x, y, col)` — single pixel.

**Lines:**

| Function | Description |
|----------|-------------|
| `draw_hline(x0, x1, y, col)` | Fast horizontal span |
| `draw_vline(x, y0, y1, col)` | Fast vertical span |
| `draw_line(x0, y0, x1, y1, col)` | Bresenham line |
| `draw_line_thick(x0, y0, x1, y1, w, col)` | Thick line |

**Rectangles:**

| Function | Description |
|----------|-------------|
| `draw_rect(x, y, w, h, col)` | Outline |
| `draw_rect_fill(x, y, w, h, col)` | Solid fill |
| `draw_rect_thick(x, y, w, h, t, col)` | Outline with thickness t |
| `draw_rect_round(x, y, w, h, r, col)` | Rounded outline |
| `draw_rect_round_fill(x, y, w, h, r, col)` | Rounded filled |
| `draw_rect_grad_h(x, y, w, h, a, b)` | Horizontal gradient |
| `draw_rect_grad_v(x, y, w, h, a, b)` | Vertical gradient |

**Circles, Ellipses, Arcs:**

| Function | Description |
|----------|-------------|
| `draw_circle(cx, cy, r, col)` | Circle outline |
| `draw_circle_fill(cx, cy, r, col)` | Filled circle |
| `draw_ellipse(cx, cy, rx, ry, col)` | Ellipse outline |
| `draw_ellipse_fill(cx, cy, rx, ry, col)` | Filled ellipse |
| `draw_arc(cx, cy, r, a0, a1, steps, col)` | Arc outline (radians) |
| `draw_arc_fill(cx, cy, r, a0, a1, steps, col)` | Filled wedge |
| `draw_ring(cx, cy, r_outer, r_inner, col)` | Filled annulus |

**Triangles and Polygons:**

| Function | Description |
|----------|-------------|
| `draw_tri(x0,y0, x1,y1, x2,y2, col)` | Triangle outline |
| `draw_tri_fill(x0,y0, x1,y1, x2,y2, col)` | Filled triangle |
| `draw_poly(xs[], ys[], col)` | Convex polygon outline |
| `draw_poly_fill(xs[], ys[], col)` | Filled convex polygon |

**Pixel Blitting:**

```eris
draw_blit(px[], pw, src_x, src_y, src_w, src_h, dst_x, dst_y)
draw_blit_key(px[], pw, src_x, src_y, src_w, src_h, dst_x, dst_y, key)
```

`px[]` is a `u[]`. `pw` is the pixel width of the source. `key` is the transparent colour.

**Sprite Blitting:**

```eris
draw_sprite(px[], pw, frame_x, frame_y, frame_w, frame_h,
            dst_x, dst_y, scale, flip_h, flip_v)
draw_sprite_key(px[], pw, frame_x, frame_y, frame_w, frame_h,
                dst_x, dst_y, scale, flip_h, flip_v, key)
```

`scale` is an integer pixel multiplier (1 = 1:1, 2 = double). `flip_h` and `flip_v` are `b`.

---

### Font

A built-in 5×7 bitmap font covers full printable ASCII. Loading a custom font replaces it globally.

**Drawing text:**

```eris
i nx = draw_text(x, y, "Score:", scale, col);  // returns X after last character
i nx = draw_char(x, y, 65, scale, col);        // by ASCII code
draw_int(x, y, score, scale, col);
draw_float(x, y, 3.14159, 2, scale, col);      // "3.14"
draw_label_int(x, y, "HP:", hp, scale, col);
```

**Loading a custom font:**

```eris
b ok  = font_load_bmp("font.bmp", glyph_w, glyph_h);  // 24-bit BMP spritesheet; cross-platform
b ok2 = font_load_ttf("font.ttf", 18);                 // FreeType; Linux only
font_unload();
b loaded = font_is_loaded();
```

**Metrics:**

```eris
i cw  = font_char_w(scale);
i ch  = font_char_h(scale);
i asc = font_ascender(scale);   // baseline to top of glyphs (important for TTF)
```

> **TTF positioning:** when a TTF font is active, the `y` parameter in all text functions is the **baseline**. Add `font_ascender(scale)` to your target `y` to align by top edge.

---

### Input

Translates window events into per-frame held/pressed/released state. Call `input_update()` once before the event poll loop each frame.

```eris
input_init();

lp (win_is_open()) {
    input_update();
    lp (win_poll()) {
        input_on_event();
        chk (win_ev_kind() eq EvKind.EV_QUIT) { win_close(); }
    }

    chk (input_held(Key.KEY_LEFT))     { px -= 200.0 * dt; }
    chk (input_pressed(Key.KEY_SPACE)) { jump(); }
    chk (input_released(Key.KEY_R))    { reload(); }

    i mx = input_mouse_x();
    i my = input_mouse_y();
    chk (input_mouse_pressed(MouseBtn.BTN_LEFT)) { fire(mx, my); }

    i ax = input_axis_h();  // A/LEFT = -1, D/RIGHT = +1
    i ay = input_axis_v();  // W/UP   = -1, S/DOWN  = +1
}
```

| Function | Returns | Description |
|----------|---------|-------------|
| `input_init()` | `v` | Clear all state |
| `input_update()` | `v` | Advance frame — call before poll loop |
| `input_on_event()` | `v` | Feed current event — call inside poll loop |
| `input_held(key)` | `b` | True every frame the key is down |
| `input_pressed(key)` | `b` | True only the first frame the key goes down |
| `input_released(key)` | `b` | True only the frame the key comes back up |
| `input_any_held(lo, hi)` | `b` | True if any key in [lo, hi] is held |
| `input_mouse_x()` | `i` | Current mouse X |
| `input_mouse_y()` | `i` | Current mouse Y |
| `input_mouse_held(btn)` | `b` | Button held |
| `input_mouse_pressed(btn)` | `b` | Button went down this frame |
| `input_mouse_released(btn)` | `b` | Button came up this frame |
| `input_axis_h()` | `i` | Horizontal axis: -1, 0, or +1 |
| `input_axis_v()` | `i` | Vertical axis: -1, 0, or +1 |

---

### Audio

Procedural synthesis. Up to 8 sounds play simultaneously.

```eris
audio_init();

audio_play(440.0, 200, 0.7, Wave.SINE);           // freq Hz, ms, vol [0,1], wave
audio_sweep(880.0, 110.0, 300, 0.5, Wave.SAW);    // linear frequency sweep
audio_adsr(220.0, 600, 0.8, Wave.SQUARE,
           0.05, 0.1, 0.6, 0.25);                 // atk, dec, sus, rel as fractions of dur

audio_stop_all();
b ok = audio_ok();   // false on Linux if ffplay is not on PATH
```

**`Wave` enum:** `Wave.SINE` `Wave.SQUARE` `Wave.SAW` `Wave.TRI` `Wave.NOISE`

**Preset sound effects:**
`sfx_shoot()` `sfx_explode()` `sfx_hit()` `sfx_pickup()` `sfx_powerup()` `sfx_death()` `sfx_coin()` `sfx_jump()` `sfx_land()` `sfx_select()` `sfx_cancel()` `sfx_alert()`

---

### Noise

Seeded value and Perlin noise in 1D, 2D, and 3D, plus fractal Brownian motion.

```eris
noise_seed(42);

f pn = pnoise2(x * 0.01, y * 0.01);                   // Perlin [-1, 1]
f vn = vnoise2(x * 0.05, y * 0.05);                   // Value  [0, 1]
f fb = fnoise2(x * 0.008, y * 0.008, 6, 2.0, 0.5);    // fBm
```

| Function | Returns | Description |
|----------|---------|-------------|
| `noise_seed(sv)` | `v` | Seed the permutation table |
| `pnoise1(x)` | `f` | 1D Perlin, [−1, 1] |
| `vnoise1(x)` | `f` | 1D value, [0, 1] |
| `pnoise2(x, y)` | `f` | 2D Perlin, [−1, 1] |
| `vnoise2(x, y)` | `f` | 2D value, [0, 1] |
| `fnoise2(x, y, oct, lac, gain)` | `f` | 2D fractal Brownian motion |
| `pnoise3(x, y, z)` | `f` | 3D Perlin, [−1, 1] |
| `vnoise3(x, y, z)` | `f` | 3D value, [0, 1] |
| `fnoise3(x, y, z, oct, lac, gain)` | `f` | 3D fractal Brownian motion |

`oct` — octave count (2–8 typical). `lac` — lacunarity, frequency multiplier per octave (2.0 typical). `gain` — amplitude multiplier per octave (0.5 typical).

---

### Tween

A 16-slot tween animator plus standalone easing functions.

```eris
tween_init();

// Per frame:
tween_update(dt);

// Start a tween — returns slot [0, 15], or -1 if all busy
i slot = tween_start(0.0, 400.0, 1.2, TW_BACK_OUT);

f val  = tween_val(slot);
b done = tween_done(slot);
tween_stop(slot);
```

| Function | Returns | Description |
|----------|---------|-------------|
| `tween_init()` | `v` | Initialise the pool; call once |
| `tween_update(dt)` | `v` | Advance all active tweens; call once per frame |
| `tween_start(from, to, dur, ease_id)` | `i` | Start a tween; returns slot [0–15], or -1 if all slots are busy |
| `tween_val(slot)` | `f` | Current interpolated value for the slot |
| `tween_done(slot)` | `b` | True when the tween has finished |
| `tween_stop(slot)` | `v` | Cancel a tween early |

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

**Standalone easing functions** — `f t` in [0, 1] → eased `f` in [0, 1]:

`ease_linear` `ease_quad_in` `ease_quad_out` `ease_quad_inout` `ease_cubic_in` `ease_cubic_out` `ease_cubic_inout` `ease_sine_in` `ease_sine_out` `ease_sine_inout` `ease_expo_in` `ease_expo_out` `ease_expo_inout` `ease_back_in` `ease_back_out` `ease_back_inout` `ease_bounce_in` `ease_bounce_out` `ease_bounce_inout` `ease_elastic_in` `ease_elastic_out` `ease_elastic_inout`

---

### Tilemap

Fixed tile grid with an independent floating-point camera. Max 256×256 tiles, 64 tile types (IDs 0–63). Tile ID 0 with colour 0 is transparent and skipped during rendering.

```eris
tilemap_init(40, 30, 20, 20);    // cols, rows, tile px width, tile px height

tilemap_set_color(0, 0);
tilemap_set_color(1, color_rgb(60, 120, 40));

tilemap_set(col, row, tile_id);
i id    = tilemap_get(col, row);
u color = tilemap_get_color(id);

tilemap_cam(cam_x, cam_y);
tilemap_cam_centre(world_x, world_y, screen_w, screen_h);
tilemap_draw();
tilemap_draw_bordered(2, COL_BLACK);

i tc = tilemap_world_to_col(world_x);   i tr = tilemap_world_to_row(world_y);
f wx = tilemap_tile_to_wx(tc);          f wy = tilemap_tile_to_wy(tr);

i cols = tilemap_cols();    i rows = tilemap_rows();
i tw   = tilemap_tile_w();  i th   = tilemap_tile_h();
f cx   = tilemap_cam_x();   f cy   = tilemap_cam_y();

tilemap_set_dims(new_cols, new_rows);   // resize, preserving existing data
```

---

### Custom Tilemap

A programmable tilemap where each cell stores type, variant, flags, and data. You render each cell yourself inside a draw iterator.

```eris
ctilemap_init(32, 24, 16, 16);   // cols, rows, tile_w, tile_h
```

```eris
ctilemap_set(col, row, type, variant, flags, data);
i tp  = ctilemap_get_type(col, row);
i var = ctilemap_get_variant(col, row);
i flg = ctilemap_get_flags(col, row);
i dat = ctilemap_get_data(col, row);

ctilemap_set_type(col, row, val);
ctilemap_set_variant(col, row, val);
ctilemap_set_flags(col, row, val);
ctilemap_set_data(col, row, val);

ctilemap_fill_rect(c1, r1, c2, r2, type, variant, flags, data);
ctilemap_fill_circle(cx, cy, radius, type, variant, flags, data);

b has = ctilemap_has_flag(col, row, bit);
ctilemap_set_flag(col, row, bit);
ctilemap_clear_flag(col, row, bit);
ctilemap_toggle_flag(col, row, bit);

ctilemap_cam(cam_x, cam_y);
ctilemap_cam_centre(world_x, world_y, screen_w, screen_h);
f cx = ctilemap_cam_x();   f cy = ctilemap_cam_y();

i cv  = ctilemap_world_to_col(wx);    i rv  = ctilemap_world_to_row(wy);
f wx2 = ctilemap_tile_to_wx(col);     f wy2 = ctilemap_tile_to_wy(row);
i sx  = ctilemap_screen_x(col);       i sy  = ctilemap_screen_y(row);
b vis = ctilemap_visible(col, row, screen_w, screen_h);

i cols = ctilemap_cols();   i rows = ctilemap_rows();
i tw   = ctilemap_tile_w(); i th   = ctilemap_tile_h();
```

**Draw iterator** — culls off-screen tiles automatically:

```eris
ctilemap_iter_begin(win_width(), win_height());
lp (ctilemap_iter_next()) {
    i sx  = ctilemap_cur_sx();      i sy  = ctilemap_cur_sy();
    i tw2 = ctilemap_tile_w();      i th2 = ctilemap_tile_h();
    i tp  = ctilemap_cur_type();    i var = ctilemap_cur_variant();
    i flg = ctilemap_cur_flags();   i dat = ctilemap_cur_data();
    i cv  = ctilemap_cur_col();     i rv  = ctilemap_cur_row();

    chk (tp eq 1) { draw_rect_fill(sx, sy, tw2, th2, COL_GREEN); }
    chk (tp eq 2) { draw_sprite(sheet, pw, var * tw2, 0, tw2, th2, sx, sy, 1, false, false); }
}
```

---

### Procedural Generation

Two high-level generation systems that operate on the current `tilemap`.

#### Terrain Generator

```eris
// Generate a noise heightmap — populates the current tilemap
// scale=frequency, oct=octaves, lac=lacunarity, gain=amplitude, ox/oy=world offset
tilegen_heightmap(cols, rows, scale, oct, lac, gain, ox, oy);

// Read raw height at a cell [0, 1]
f h = tilegen_height_at(col, row);

// Map height thresholds to tile IDs
f[] thresh;  i[] ids;
arr_push(thresh, 0.35);  arr_push(ids, 0);   // deep water below 0.35
arr_push(thresh, 0.45);  arr_push(ids, 1);   // shallow up to 0.45
arr_push(thresh, 1.00);  arr_push(ids, 2);   // land for the rest
tilegen_apply(thresh, ids);

// Cellular automaton smoothing
tilegen_smooth_majority(passes);
tilegen_smooth_cellular(passes, birth, death_lim, solid_id, empty_id);

// Neighbour queries (for autotiling)
i flags = tilegen_neighbor_flags(col, row, match_id);  // bitmask: N=1 E=2 S=4 W=8
i count = tilegen_neighbor_count(col, row, match_id);
```

#### Dungeon Generator

```eris
dungeon_init(cols, rows, floor_id, wall_id);   // fill with walls
dungeon_gen(max_rooms, min_sz, max_sz);        // place BSP rooms
dungeon_connect();                             // carve corridors between rooms

i n  = dungeon_room_count();
i rx = dungeon_room_x(k);   i ry = dungeon_room_y(k);
i rw = dungeon_room_w(k);   i rh = dungeon_room_h(k);

// Convenience spawn/exit positions (centre of first and last room)
i sc = dungeon_start_col();   i sr = dungeon_start_row();
i ec = dungeon_end_col();     i er = dungeon_end_row();
```

---

### Camera

A 2D world camera separate from the tilemap camera. Position is the world-space centre; zoom scales around it.

```eris
cam_init(800, 600);
cam_set(wx, wy);
cam_move(dx, dy);
cam_zoom_set(2.0);
cam_zoom_by(1.1);
cam_follow(tx, ty, 200.0, dt);   // constant world-speed; snaps when very close

i sx  = cam_to_screen_x(wx);   i sy  = cam_to_screen_y(wy);
f wx2 = cam_to_world_x(sx);    f wy2 = cam_to_world_y(sy);

b vis = cam_visible(wx, wy, 32.0);

f cx = cam_x();   f cy = cam_y();   f zv = cam_zoom();
```

---

### Particles

A 512-slot CPU particle pool. Colour fades linearly over lifetime. Size 1 is one pixel; larger sizes are filled squares. Velocity decays 5% per frame. When full, the oldest particle is recycled.

```eris
particles_init();

// Per frame — update before drawing, draw after everything else
particles_update(dt);
// ... draw background, world, sprites ...
particles_draw();

particles_emit(x, y, vx, vy, lifetime, size, col);
particles_burst(x, y, count, speed, lifetime, size, col);
particles_burst_ring(x, y, count, speed, lifetime, size, col);

particles_clear();
i nv = particles_count();
```

---

### Timers

16-slot countdown pool (indices 0–15). `timer_tick` returns `true` on exactly the frame a timer expires.

```eris
timer_set(0, 3.0);

lp (win_is_open()) {
    f dt = time_delta();
    chk (timer_tick(0, dt)) { spawn_wave(); timer_reset(0); }
}

b active = timer_active(0);
b done   = timer_done(0);
f rem    = timer_remaining(0);
f el     = timer_elapsed(0);
f frac   = timer_fraction(0);   // 0.0 → 1.0

timer_stop(0);
timer_reset(0);
```

---

### UI Widgets

Immediate-mode UI. Call `ui_begin` once per frame, then call widget functions freely.

```eris
ui_begin(input_mouse_x(), input_mouse_y(),
         input_mouse_pressed(MouseBtn.BTN_LEFT),
         input_mouse_held(MouseBtn.BTN_LEFT));

chk (ui_button(x, y, w, h, "PLAY", 1, col_bg, col_border, col_text)) {
    start_game();
}

ui_label(x, y, "SCORE", 1, COL_LTGRAY);
ui_panel(x, y, w, h, col_bg, col_border);

f vol = ui_slider(x, y, w, h, current_vol, 0.0, 1.0, col_bg, col_fill);

ui_bar(x, y, w, h, t, col_bg, COL_GREEN);                           // t in [0, 1]
ui_bar_label(x, y, w, h, t, "75%", 1, col_bg, COL_RED, COL_WHITE);

b hov = ui_hovered(x, y, w, h);
```

`ui_button` brightens on hover and darkens while held. `ui_slider` returns the current value every frame.

---

### Float Formatting

```eris
s sv  = fmt_f(3.14159, 3);              // → "3.142"
s sv2 = fmt_f(-0.5, 1);                // → "-0.5"
draw_float(x, y, 3.14159, 2, sc, col); // renders "3.14" to screen
```

`fmt_f` rounds to nearest using `snprintf("%.*f", ...)`. `draw_float` is a convenience wrapper around `fmt_f` and `draw_text`.

---

## Eris Libraries (.ersl)

`.ersl` files are reusable Eris library packages. They differ from plain `.ers` files in one key way: every `.ersl` file must be wrapped in a **namespace block** (`ns`), which isolates its declarations in a C++ namespace and registers the namespace name with the parser so dot-access notation works in calling code.

---

### Namespaces (`ns`)

`ns` is not a statement keyword — it is a structural marker that must appear as the first and only top-level construct in a `.ersl` file. The parser strips the wrapper, compiles the inner content as normal Eris, and emits the result inside a C++ `namespace` block.

**Syntax:**

```eris
ns MyLib {
    // raw{}, en, const, str, and fn declarations go here
}
```

**Calling code** accesses symbols with dot notation, which the parser translates to `::`:

```eris
add "mylib.ersl";

MyLib.some_fn(arg);          // → MyLib::some_fn(arg)
MyLib.SOME_CONST             // → MyLib::SOME_CONST
```

Struct types and enums defined inside the namespace are referenced by their bare name in calling code — no prefix needed:

```eris
MyWidget wv = MyLib.widget_make(x, y);
```

> **`ns` is not a reserved keyword.** It will not appear in the reserved keywords list and can be used as a variable or function name in regular `.ers` files. Its special behaviour only applies when it is the first token of a `.ersl` file.

---

### Quick Start: Writing a `.ersl` Library

**1. Create the file with an `ns` wrapper.**

The filename and namespace name do not have to match, but keeping them consistent is good practice.

```eris
// counter.ersl
ns Counter {

raw {
    static int32_t g_count = 0;
}

fn v counter_inc()       { g_count++; }
fn v counter_dec()       { g_count--; }
fn v counter_reset()     { g_count = 0; }
fn i counter_get()       { ret g_count; }
fn b counter_reached(i n) { ret g_count gte n; }

}
```

**2. Add it in your program.**

```eris
add "counter.ersl";

Counter.counter_reset();
Counter.counter_inc();
Counter.counter_inc();
out Counter.counter_get();   // 2
```

**3. Contents allowed inside `ns { }`**

Everything that is valid at the top level of an `.ers` file is also valid inside an `ns` block:

| Construct | Example |
|-----------|---------|
| `raw{}` | C++ structs, statics, helper functions |
| `en` | Enum declarations |
| `const` | Compile-time numeric/boolean constants |
| `str` | Struct declarations |
| `fn` | Eris function declarations |

**4. Shared mutable state still requires `raw{}`.**

`fn` bodies inside a namespace cannot see top-level variables inside the namespace for the same reason they cannot see top-level variables in a regular `.ers` file — they land inside `int main()` when the library is parsed. Wrap all shared state in a `raw{}` block as `static` variables:

```eris
ns Physics {

raw {
    static float g_gravity = 9.81f;
}

fn v physics_set_gravity(f gv) { g_gravity = gv; }
fn f physics_gravity()         { ret g_gravity; }

}
```

**5. Custom types defined in `raw{}` are available in calling code.**

```eris
// bignum.ersl
ns Bignum {

raw {
    struct BigNum { double m = 0.0; int64_t e = 0; };
    BigNum bn_from_d(double v) { /* ... */ }
}

fn BigNum bn_from(d vv) { ret bn_from_d(vv); }
fn s      bn_str(BigNum a) { ret bn_fmt(a); }

}
```

```eris
add "bignum.ersl";

BigNum score = Bignum.bn_from(1000.0);
out Bignum.bn_str(score);
```

**6. Using `@eris_link` inside a library.**

Libraries can request linker flags the same way as regular Eris code:

```eris
ns MyNet {

raw {
    // @eris_link ssl
    #include <openssl/ssl.h>
}

fn b net_init() { /* ... */ ret true; }

}
```

**7. A `.ersl` file with no `ns` block is silently skipped.**

The compiler emits a warning and discards the file:

```
Warning: mylib.ersl has no namespace block — skipped.
```

Always verify the `ns` wrapper is present and is the outermost construct in the file.

---

## Reserved Keywords

These identifiers cannot be used as variable, parameter, or function names.

**Type keywords:** `b` `d` `f` `i` `i8` `i16` `i32` `i64` `l` `ld` `ll` `s` `str` `u` `u8` `u16` `u32` `u64` `v`

**Statement and declaration keywords:** `add` `brk` `case` `cast` `chk` `cnt` `const` `el` `en` `flp` `fn` `in` `lp` `match` `out` `raw` `ret`

**Operator keywords:** `and` `bnd` `bnot` `bor` `bxor` `eq` `gt` `gte` `lt` `lte` `neq` `not` `or` `shl` `shr`

**Literals:** `false` `nil` `true`

---

## Common Pitfalls

**Type keyword used as an identifier.**

| Avoid | Use instead |
|-------|-------------|
| `b` | `ok` `alive` `flag` `hit` |
| `f` | `freq` `frac` `fv` `factor` |
| `i` | `idx` `k` `num` `nv` |
| `s` | `msg` `sv` `str_val` `text` |
| `v` | `vel` `nv` `vec` |
| `u` | `col` `px` `uv` |
| `d` | `dist` `depth` `dv` `delta` |
| `l` | `len` `lv` `level` |

**Operator keyword used as an identifier.** `eq` `neq` `lt` `gt` `or` `and` `not` `in` and all others are reserved. Common problems: `gt` for "game type" → `gtype`; `or` for "origin" → `orig`; `in` for "input" → `inp`.

**`cnt` used as a loop counter.** `cnt` is `continue`. Use `count`, `num`, `nk`, or `total`.

**`const s` causes a compile error.** `constexpr std::string` is not valid C++. Use `fn s title() { ret "My Game"; }` instead.

**Functions cannot see top-level variables.** Top-level variables land inside `int main()` and are invisible to all `fn` functions. All shared mutable state must be declared in `raw{}` as C++ `static` variables with getter/setter functions. This is the standard pattern for any non-trivial Eris program.

**`cast(i)` truncates, not rounds.** `cast(i) 3.9` → `3`. Use `cast(i) round(x)` for nearest-integer.

**TTF font `y` is the baseline.** When a TTF font is active, the `y` parameter in all text functions is the text baseline, not the top of the glyphs. Add `font_ascender(scale)` to align by top edge.

**`font_load_ttf` always returns `false` on Windows.** FreeType is not in Windows builds. Use `font_load_bmp` or the built-in bitmap font for cross-platform code.

**Save key type mismatch.** A key stored with `save_set_i` will not be returned by `save_get_f`. The type prefix is part of the key. Use the matching getter.

**`raw{}` constant clashes with Eris `const`.** `const i W = 800` emits `constexpr int32_t W`. A `raw{}` block defining `static const int W = 800` in the same file causes a C++ redefinition error. Rename one of them.

**Math function name collision.** `sin` `cos` `sqrt` `floor` `ceil` `round` `clamp` `min` `max` `log` `exp` `pow` `lerp` and others are global `inline` functions. Declaring an Eris `fn` with the same name causes a C++ redefinition error at compile time. Prefix your function.

**File added twice causes redefinition errors.** There are no include guards. Each `add` inlines the file unconditionally. Every `.ers` file must be added exactly once. The stdlib and game library are automatic — never `add` them manually.

**Top-level non-declaration statements always land in `main`.** Regardless of where they appear in the file relative to function definitions, all top-level variable assignments and calls end up in `int main()` in source order.

**`.ersl` file missing the `ns` wrapper is silently skipped.** If `add "lib.ersl"` appears to have no effect, check that `ns Name { }` is the outermost construct in the file and that there is no syntax before it.