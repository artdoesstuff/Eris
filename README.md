# Eris

Eris is a compiled language that transpiles to C++. It is designed to be terse, explicit, and close to the metal — a thin layer over C++ that removes boilerplate while keeping full native performance. The compiler parses `.ers` source files, generates a single `.cpp` translation unit, and immediately invokes `clang++` or `g++` to produce a native binary.

Eris is purpose-built for games. A complete game library is baked directly into the compiler — windowing, software rendering, input, audio, noise, tweening, tilemaps, particles, camera, UI, timers, and more — available in every program without any imports or setup.

---

## Table of Contents

1. [Building the Compiler](#building-the-compiler)
2. [Usage](#usage)
3. [Language Basics](#language-basics)
    - [Entry Point](#entry-point)
    - [Type System](#type-system)
    - [Variables](#variables)
    - [Constants](#constants)
    - [Operators](#operators)
    - [Control Flow](#control-flow)
    - [Functions](#functions)
    - [Structs](#structs)
    - [Enums](#enums)
    - [Arrays](#arrays)
    - [String Builtins](#string-builtins)
    - [I/O](#io)
    - [File Inclusion](#file-inclusion-add)
    - [Inline C++](#inline-c-raw)
4. [Generated Code Structure](#generated-code-structure)
5. [Standard Library](#standard-library)
    - [Math](#math)
    - [Vec2](#vec2)
    - [Vec3](#vec3)
    - [Calculus](#calculus)
    - [Linear Algebra](#linear-algebra)
    - [Physics2D](#physics2d)
    - [Physics3D](#physics3d)
    - [Time and RNG](#time-and-rng)
    - [File I/O](#file-io)
    - [Save Data](#save-data)
6. [Game Library](#game-library)
    - [Window](#window)
    - [Colour](#colour)
    - [Draw](#draw)
    - [Font](#font)
    - [Input](#input)
    - [Audio](#audio)
    - [Noise](#noise)
    - [Tween](#tween)
    - [Tilemap](#tilemap)
    - [Custom Tilemap](#custom-tilemap)
    - [Camera](#camera)
    - [Particles](#particles)
    - [Timers](#timers)
    - [UI Widgets](#ui-widgets)
    - [Float Formatting](#float-formatting)
7. [Reserved Keywords](#reserved-keywords)
8. [Common Pitfalls](#common-pitfalls)

---

## Building the Compiler

```bash
# Linux (preferred)
clang++ -std=c++26 -O2 -Wall -Wno-unused-variable -Wno-unused-function \
    main.cpp lexer.cpp parser.cpp stdlib.cpp glib.cpp gwlib.cpp -o eris

# Linux (g++ fallback)
g++ -std=c++20 -O2 -Wall -Wno-unused-variable -Wno-unused-function \
    main.cpp lexer.cpp parser.cpp stdlib.cpp glib.cpp gwlib.cpp -o eris
```

**Dependencies:**

- **FreeType** — required for TTF font loading on Linux. `sudo apt install libfreetype6-dev`
- **MinGW** — required to cross-compile for Windows from Linux. `sudo apt install mingw-w64`
- **ffplay** — required for audio on Linux at runtime (not at compile time). `sudo apt install ffmpeg`

### Compiler Source Files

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
./eris game.ers                  # compile and run immediately (Linux)
./eris game.ers --windows        # cross-compile for Windows — produces game.exe
./eris game.ers -o mygame        # compile to a named binary
./eris game.ers --emit           # print generated C++ to stdout without compiling
./eris game.ers --windows -o shooter   # named Windows binary — produces shooter.exe
```

### Platform Differences

| | Linux | Windows |
|--|-------|---------|
| Compiler | `clang++` or `g++` | `x86_64-w64-mingw32-g++` |
| C++ standard | C++26 | C++20 |
| After build | Binary runs immediately, then is deleted | `.exe` saved to disk, not executed |
| Audio | Requires `ffplay` on PATH | Built-in via waveOut, no dependencies |
| TTF fonts | Supported via FreeType | `font_load_ttf` compiles but always returns false |
| Runtime deps | None | None — statically linked, no DLLs required |

The `.exe` produced by `--windows` is a fully self-contained binary. It does not require `libstdc++-6.dll`, `libgcc_s_seh-1.dll`, or any other MinGW runtime DLL. It runs on any Windows machine and through compatibility layers such as Wine.

---

## Language Basics

### Entry Point

Eris programs have no explicit `main()`. All top-level statements outside any function body are the program entry point — they compile directly into `int main()`. Functions and constants declared at the top level compile to free functions and `constexpr` globals above `main`.

```eris
// hello.ers
out "Hello, world!";
```

```eris
// game.ers
win_open(800, 600, "My Game");
time_init();

lp (win_is_open()) {
    // game loop
    win_present();
}
```

---

### Type System

Every type keyword is **reserved** — it cannot be used as a variable name, parameter name, or function name anywhere in the program.

| Eris | C++ equivalent | Notes |
|------|---------------|-------|
| `i` | `int32_t` | Default integer |
| `i8` | `int8_t` | |
| `i16` | `int16_t` | |
| `i32` | `int32_t` | Alias for `i` |
| `i64` | `int64_t` | |
| `u` | `uint32_t` | Default unsigned. Also used for colours |
| `u8` | `uint8_t` | |
| `u16` | `uint16_t` | |
| `u32` | `uint32_t` | Alias for `u` |
| `u64` | `uint64_t` | |
| `f` | `float` | 32-bit float |
| `d` | `double` | 64-bit float |
| `ld` | `long double` | Used throughout the math/vector stdlib |
| `l` | `long` | |
| `ll` | `long long` | |
| `b` | `bool` | |
| `s` | `std::string` | |
| `v` | `void` | Return type only |

---

### Variables

```eris
i score   = 0;
f speed   = 1.5;
b alive   = true;
s name    = "player";
u color   = 0xFF8800;
i64 dist  = 1000000000;
```

Type keyword first, then name, then `=` and an initialiser. There is no `auto` — types are always explicit.

---

### Constants

```eris
const i TILE_SIZE = 32;
const f GRAVITY   = 9.81;
const u SKY_COLOR = 0x87CEEB;
```

`const` emits `constexpr` and is file-scope only. Only numeric and boolean types are valid — `const s` is not supported because `constexpr std::string` is not valid C++. For constant strings, use a zero-argument function:

```eris
fn s game_title() { ret "My Game"; }
```

---

### Operators

#### Arithmetic and Assignment

Standard: `+` `-` `*` `/` `%`

Compound assignment: `+=` `-=` `*=` `/=` `%=` `&=` `|=` `^=` `<<=` `>>=`

Increment / decrement: `++` `--` (both prefix and postfix, both as statements and as expressions)

#### Comparison

Eris uses keyword operators for comparisons. The symbols `==`, `!=`, `<`, `<=`, `>`, `>=` are not valid in Eris code — they are valid inside `raw{}` C++ blocks.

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

| Eris | C++ | Notes |
|------|-----|-------|
| `bnd` | `&` | Bitwise AND |
| `bor` | `\|` | Bitwise OR. Bare `\|` is a syntax error in Eris source |
| `bxor` | `^` | Bitwise XOR |
| `bnot` | `~` | Bitwise NOT |
| `shl` | `<<` | Left shift |
| `shr` | `>>` | Right shift |

#### Hex Literals

```eris
u col  = 0xFF8800;
i mask = 0x0F;
u big  = 0xDEADBEEF;
```

#### Type Casting

`cast(type)` emits a C-style cast. It truncates — it does not round.

```eris
i n      = cast(i) 3.9;                     // → 3, not 4
f ratio  = cast(f) count / cast(f) total;
ld val   = cast(ld) some_int;
u pixel  = cast(u) packed_color;
```

Use `round(x)` from the math library before casting if nearest-integer behaviour is needed.

---

### Control Flow

#### `chk` / `el`

```eris
chk (hp lt 20) {
    heal();
} el {
    attack();
}
```

`el` can be followed directly by another `chk` for chained conditions:

```eris
chk (state eq 0) {
    run_menu();
} el chk (state eq 1) {
    run_game();
} el {
    run_credits();
}
```

#### `match` / `case`

Integer match compiles to a C++ `switch` with an implicit `break` after each case. String match compiles to a chain of `if`/`else if`.

```eris
// Integer match → switch
match (dir) {
    case 0 { move_up(); }
    case 1 { move_down(); }
    case 2 { move_left(); }
    case 3 { move_right(); }
    el     { stop(); }       // default
}

// String match → if/else if chain
match (cmd) {
    case "fire" { shoot(); }
    case "jump" { jump(); }
    el          { out "unknown command"; }
}

// Enum match
match (State.cur) {
    case State.ST_MENU { draw_menu(); }
    case State.ST_PLAY { draw_game(); }
    case State.ST_OVER { draw_over(); }
}
```

#### `lp` — while loop

```eris
lp (win_is_open()) {
    update();
    render();
}

i k = 0;
lp (k lt 10) {
    process(k);
    k++;
}

lp (true) {
    chk (done) { brk; }
    process();
}
```

#### `flp` — for loop

```eris
flp (i k = 0; k lt 10; k++) {
    process(k);
}

flp (i k = 100; k gte 0; k -= 5) {
    draw_tick(k);
}

// Compound assignment in the increment slot
flp (i x = 0; x lt grid_w; x += tile_size) {
    draw_vline(x, 0, grid_h, COL_GRAY);
}
```

The increment slot accepts any assignment expression: full assignment, compound assignment (`+=`, `-=`, etc.), or `++`/`--`.

#### `brk` and `cnt`

`brk` breaks out of the current loop or `match` case. `cnt` continues to the next loop iteration.

> **Warning:** `cnt` is a reserved keyword. Never use it as a variable name.

---

### Functions

```eris
fn i add(i xv, i yv) {
    ret xv + yv;
}

fn v log_score(s prefix, i score) {
    out prefix;
    out score;
}

fn b is_dead(i hp) {
    ret hp lte 0;
}
```

- `fn` declares a function. The return type immediately follows `fn`.
- `ret` returns a value. Void functions (`v`) use bare `ret;` or fall off the end.
- Functions are forward-declared automatically, so call order within a file does not matter.
- All functions compile to free functions above `int main()` — they cannot see top-level variables.

#### Reference Parameters

Append `&` to pass by reference. Essential for mutation of structs and for out-parameters:

```eris
fn v swap(i& av, i& bv) {
    i tmp = av;
    av = bv;
    bv = tmp;
}

fn v counter_tick(Counter& cv) {
    cv.val += cv.step;
}
```

#### Array Parameters

Arrays (dynamic vectors) are passed by reference automatically when declared with `[]&`:

```eris
fn v arr_sum_inplace(i[]& data, i scale) {
    i k = 0;
    lp (k lt arr_size(data)) {
        data[k] *= scale;
        k++;
    }
}
```

#### Return Type Inference for Custom Types

Functions returning structs or enums use the type name directly:

```eris
fn Vec2 player_pos(Player pv) {
    ret v2(pv.x, pv.y);
}

fn Bullet bullet_make(f xv, f yv, f vx, f vy) {
    Bullet bul;
    bul.x  = xv;   bul.y  = yv;
    bul.vx = vx;   bul.vy = vy;
    bul.alive = true;
    ret bul;
}
```

---

### Structs

Declared with `str`. `str` is a reserved keyword and cannot be used as a variable name.

```eris
str Bullet {
    f xv;
    f yv;
    f vx;
    f vy;
    b alive;
};

str Rect {
    i xv;
    i yv;
    i wv;
    i hv;
};
```

Structs have no constructors. Initialise fields manually or through a factory function. Fields use `.` access:

```eris
Bullet bul;
bul.xv    = 100.0;
bul.yv    = 200.0;
bul.vx    = 5.0;
bul.vy    = 0.0;
bul.alive = true;

// Field access in expressions
chk (bul.yv gt 600.0) { bul.alive = false; }
```

Structs can be nested, passed by value, or passed by reference. Arrays of structs are declared with `[]`:

```eris
Bullet[] bullets;
arr_push(bullets, bul);
i idx = 0;
lp (idx lt arr_size(bullets)) {
    bullets[idx].xv += bullets[idx].vx;
    idx++;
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

en Dir {
    NORTH, SOUTH, EAST, WEST
};

en Color {
    RED = 1,
    GREEN = 2,
    BLUE  = 4
};
```

Member access uses `EnumName.MEMBER` in source. The code generator emits `EnumName::MEMBER` in C++. All enums are typed as `int32_t`.

```eris
State cur_state = State.ST_MENU;

match (cur_state) {
    case State.ST_MENU { draw_menu(); }
    case State.ST_PLAY { draw_game(); }
    case State.ST_OVER { draw_over(); }
}

chk (cur_state eq State.ST_PLAY) {
    update_game(dt);
}
```

---

### Arrays

#### Fixed-Size Arrays

```eris
i[10] scores;
f[3]  rgb;
i[4][4] matrix;   // 2D fixed array

scores[0] = 100;
f sum = rgb[0] + rgb[1] + rgb[2];
```

Emits a C-style array. Size must be a compile-time constant or expression.

#### Dynamic Arrays

Type followed by `[]` declares a `std::vector`:

```eris
u[] pixels;
i[] path;
s[] names;
Bullet[] bullets;
Vec2[] waypoints;
```

#### Array Builtins

| Builtin | Returns | Description |
|---------|---------|-------------|
| `arr_push(a, v)` | `v` | Append a value |
| `arr_pop(a)` | `v` | Remove the last element |
| `arr_size(a)` | `i` | Number of elements |
| `arr_empty(a)` | `b` | True if empty |
| `arr_front(a)` | ref | First element |
| `arr_back(a)` | ref | Last element |
| `arr_clear(a)` | `v` | Remove all elements |
| `arr_resize(a, n)` | `v` | Resize to n elements |
| `arr_reserve(a, n)` | `v` | Reserve capacity for n elements |
| `arr_insert(a, idx, v)` | `v` | Insert at index |
| `arr_remove(a, idx)` | `v` | Remove element at index |
| `arr_fill(a, n, v)` | `v` | Assign n copies of v |
| `arr_sort(a)` | `v` | Sort ascending |
| `arr_rev(a)` | `v` | Reverse in place |
| `arr_contains(a, v)` | `b` | True if v is present |

---

### String Builtins

These are the only string operations available. Eris has no string method syntax — all string operations are free functions.

| Builtin | Returns | Description |
|---------|---------|-------------|
| `len(sv)` | `i` | Length of string |
| `substr(sv, start, length)` | `s` | Substring extraction |
| `find(sv, sub)` | `i` | Index of first occurrence, or -1 if not found |
| `ord(sv)` | `i` | ASCII value of the first character |
| `chr(n)` | `s` | Single-character string from ASCII code |
| `fmt(n)` | `s` | Integer to decimal string |
| `num(sv)` | `i` | Parse string to integer (`std::stoi`) |
| `numf(sv)` | `f` | Parse string to float |
| `numd(sv)` | `d` | Parse string to double |

String concatenation uses `+=`:

```eris
s msg = "Score: ";
msg += fmt(score);
msg += "!";
```

---

### I/O

`out` prints to stdout followed by a newline. Accepts any expression. Multiple comma-separated values print on the same line without a newline between them, then flush with a single newline:

```eris
out "hello";
out score;
out fmt(score);
out "x=", xv, " y=", yv;
```

`in` reads whitespace-delimited input from stdin into an existing variable:

```eris
s name;
in name;
i nv;
in nv;
```

---

### File Inclusion (`add`)

```eris
add "mylib.ers";
add "entities/bullet.ers";
```

Processed at parse time. The file is compiled inline into the same translation unit — there are no separate object files. There are no include guards. Each `.ers` file must be added exactly once. The standard library and game library are injected automatically — never add them manually.

---

### Inline C++ (`raw{}`)

`raw{}` embeds verbatim C++ into the generated output. Raw blocks are placed before `int main()`, making everything they define — functions, structs, static variables, typedefs, includes — globally visible to Eris code.

```eris
raw {
    #include <cstdio>

    static int32_t g_counter = 0;

    void    counter_inc()          { g_counter++; }
    int32_t counter_get()          { return g_counter; }
    void    counter_set(int32_t v) { g_counter = v; }
}

fn v tick()  { counter_inc(); }
fn i count() { ret counter_get(); }
```

#### Linker Flags Pragma

If a raw block requires an external library at link time, embed the pragma as a comment:

```eris
raw {
    // @eris_link X11
    #include <X11/Xlib.h>
    // ...
}
```

The compiler scans the generated C++ for this comment and appends `-lX11` to the compilation command. Multiple `@eris_link` pragmas in the same block or across multiple blocks all apply.

#### Compiler Flags Pragma

For arbitrary flags such as additional include search paths:

```eris
raw {
    // @eris_cflag -I/usr/include/freetype2
    #include <ft2build.h>
    // ...
}
```

#### Mutable Global State

Top-level Eris variables are emitted inside `int main()` and are invisible to all functions. All shared mutable state that functions need to access must live in `raw{}` as C++ `static` variables, exposed through getter and setter functions. This is the standard pattern for all non-trivial Eris programs:

```eris
raw {
    static int32_t g_hp    = 100;
    static int32_t g_maxhp = 100;
    static float   g_x     = 400.0f;
    static float   g_y     = 300.0f;

    void    hp_set(int32_t v)  { g_hp = v; }
    int32_t hp_get()           { return g_hp; }
    float   hp_frac()          { return (float)g_hp / (float)g_maxhp; }
    void    pos_set(float xv, float yv) { g_x = xv; g_y = yv; }
    float   pos_x()            { return g_x; }
    float   pos_y()            { return g_y; }
}

fn v damage(i amount) { hp_set(hp_get() - amount); }
fn b is_dead()        { ret hp_get() lte 0; }
```

---

## Generated Code Structure

Understanding the output order helps diagnose redefinition errors and reason about visibility:

1. Standard library preamble (`stdlib.cpp`) — math, vectors, physics, time, RNG, file I/O, save data
2. Game library source (`glib.cpp` or `gwlib.cpp`) — window, draw, input, audio, noise, etc.
3. Raw blocks from user code — in source order
4. Enum declarations
5. `const` declarations (`constexpr`)
6. Struct declarations
7. Function prototypes for all `fn` declarations (enables forward references)
8. Function definitions
9. `int main() {` — all top-level non-declaration statements, in source order, followed by `return 0;`

---

## Standard Library

Built into the compiler. Available in every `.ers` program without any `add` statement.

> **Name collision warning:** `sin`, `cos`, `tan`, `sqrt`, `floor`, `ceil`, `round`, `clamp`, `min`, `max`, `log`, `exp`, `pow`, `lerp` are defined as global `inline` functions. Defining an Eris function with one of these exact names causes a C++ redefinition error. Use a prefixed name like `game_lerp` or `my_clamp`.

---

### Math

All functions take and return `ld` (long double) unless noted otherwise.

#### Constants

These are zero-argument functions, not values:

`pi()` `tau()` `e()` `phi()` `sqrt2()` `deg2rad()` `rad2deg()`

#### General Arithmetic

| Function | Returns | Description |
|----------|---------|-------------|
| `abso(x)` | `ld` | Absolute value |
| `sign(x)` | `i` | -1, 0, or 1 |
| `min(x, y)` | `ld` | Minimum |
| `max(x, y)` | `ld` | Maximum |
| `clamp(v, lo, hi)` | `ld` | Clamp to range [lo, hi] |
| `lerp(a, b, t)` | `ld` | Linear interpolation |
| `smoothstep(lo, hi, x)` | `ld` | Hermite curve interpolation |
| `smootherstep(lo, hi, x)` | `ld` | Perlin's smoother variant |
| `step(edge, x)` | `ld` | 0 if x < edge, else 1 |
| `remap(v, il, ih, ol, oh)` | `ld` | Map from input range to output range |
| `wrap(v, lo, hi)` | `ld` | Wrap value into [lo, hi) |
| `fmod_manual(x, y)` | `ld` | Floating-point modulo |
| `floor(x)` | `i` | Floor |
| `ceil(x)` | `i` | Ceiling |
| `round(x)` | `i` | Nearest integer |
| `fract(x)` | `ld` | Fractional part |
| `sqrt(x)` | `ld` | Square root; returns -1.0 for negative input |
| `cbrt(x)` | `ld` | Cube root |
| `hypot(x, y)` | `ld` | Hypotenuse |
| `fact(n)` | `ld` | Factorial (takes `i`) |
| `exp(x)` | `ld` | e^x |
| `log(x)` | `ld` | Natural logarithm |
| `log2(x)` | `ld` | Logarithm base 2 |
| `log10(x)` | `ld` | Logarithm base 10 |
| `logb(x, b)` | `ld` | Logarithm base b |
| `pow(base, ex)` | `ld` | Power; handles integer exponents exactly |
| `is_pow2(n)` | `b` | True if n is a power of two |
| `next_pow2(n)` | `i` | Next power of two ≥ n |

#### Integer Utilities

| Function | Returns | Description |
|----------|---------|-------------|
| `iabs(x)` | `i` | Absolute value |
| `imin(x, y)` | `i` | Minimum of two integers |
| `imax(x, y)` | `i` | Maximum of two integers |
| `iclamp(v, lo, hi)` | `i` | Clamp integer to range |

#### Trigonometry

All angles are in radians.

`sin(x)` `cos(x)` `tan(x)` `asin(x)` `acos(x)` `atan(x)` `atan2(y, x)` `to_rad(deg)` `to_deg(rad)` `angle_diff(from, to)` `angle_move(from, to, step)`

`angle_diff` returns the signed shortest angular difference in (-π, π]. `angle_move` moves `from` toward `to` by at most `step` radians.

#### Approximate Equality

`nearly_eq(a, b, eps)` → `b` — true if |a - b| ≤ eps  
`nearly_zero(x, eps)` → `b` — true if |x| ≤ eps

---

### Vec2

2D vector with `ld` components. The `Vec2` struct has fields `x` and `y`.

**Construction:**

```eris
Vec2 pv  = v2(3.0, 4.0);
Vec2 zero = v2_zero();
Vec2 up   = v2_up();         // (0, 1)
Vec2 rt   = v2_right();      // (1, 0)
Vec2 dir  = v2_from_angle(angle);
```

Also: `v2_one()` `v2_down()` `v2_left()`

**Arithmetic:** `v2_add(a, b)` `v2_sub(a, b)` `v2_mul(a, scalar)` `v2_div(a, scalar)` `v2_neg(a)` `v2_scale(a, b)` (component-wise multiply)

**Geometry:**

| Function | Returns | Description |
|----------|---------|-------------|
| `v2_len(a)` | `ld` | Length |
| `v2_len_sq(a)` | `ld` | Length squared (avoids square root) |
| `v2_dist(a, b)` | `ld` | Distance between two points |
| `v2_dist_sq(a, b)` | `ld` | Distance squared |
| `v2_norm(a)` | `Vec2` | Unit vector; returns zero vector if input is zero |
| `v2_norm_or(a, fallback)` | `Vec2` | Unit vector, or fallback if input is zero |
| `v2_dot(a, b)` | `ld` | Dot product |
| `v2_cross(a, b)` | `ld` | 2D cross product (scalar z component) |
| `v2_perp(a)` | `Vec2` | Perpendicular vector: (-y, x) |
| `v2_angle(a)` | `ld` | Angle of the vector in radians |
| `v2_angle_between(a, b)` | `ld` | Signed angle from a to b |
| `v2_rotate(a, angle)` | `Vec2` | Rotate by angle in radians |
| `v2_project(a, b)` | `Vec2` | Project a onto b |
| `v2_reflect(a, n)` | `Vec2` | Reflect around unit normal n |
| `v2_lerp(a, b, t)` | `Vec2` | Linear interpolation |
| `v2_move_toward(a, tgt, md)` | `Vec2` | Move toward target by at most md; snaps when close |
| `v2_abs(a)` | `Vec2` | Component-wise absolute value |
| `v2_min(a, b)` | `Vec2` | Component-wise minimum |
| `v2_max(a, b)` | `Vec2` | Component-wise maximum |
| `v2_clamp(v, lo, hi)` | `Vec2` | Component-wise clamp |
| `v2_floor(a)` | `Vec2` | Component-wise floor |
| `v2_ceil(a)` | `Vec2` | Component-wise ceiling |
| `v2_eq(a, b)` | `b` | Exact equality |
| `v2_nearly_eq(a, b, eps)` | `b` | Approximate equality per component |
| `v2_is_zero(a)` | `b` | True if length squared < 1e-7 |

---

### Vec3

3D vector with `ld` components. The `Vec3` struct has fields `x`, `y`, `z`.

**Construction:** `v3(x, y, z)` `v3_zero()` `v3_one()` `v3_right()` `v3_up()` `v3_fwd()` `v3_left()` `v3_down()` `v3_back()`

**Arithmetic:** `v3_add` `v3_sub` `v3_mul(a, scalar)` `v3_div(a, scalar)` `v3_neg` `v3_scale(a, b)`

**Geometry:**

`v3_len_sq` `v3_len` `v3_dist_sq` `v3_dist` `v3_norm` `v3_norm_or(a, fallback)` `v3_dot` `v3_cross` `v3_project` `v3_reflect` `v3_angle_between` `v3_lerp` `v3_slerp` `v3_move_toward` `v3_abs` `v3_min` `v3_max` `v3_clamp(v, lo, hi)` `v3_floor` `v3_ceil` `v3_eq` `v3_nearly_eq(a, b, eps)` `v3_is_zero`

---

### Calculus

Parametric curves, polynomial evaluation, finite difference formulas, and numerical integration.

#### Bézier Curves (2D)

```eris
Vec2 p0 = v2(0.0,  0.0);
Vec2 p1 = v2(0.0, 10.0);
Vec2 p2 = v2(10.0, 0.0);
Vec2 p3 = v2(10.0,10.0);

Vec2 pt  = bezier_q(p0, p1, p2, 0.5);         // quadratic, point at t
Vec2 tan = bezier_q_tan(p0, p1, p2, 0.5);     // analytic tangent at t
Vec2 pt2 = bezier_c(p0, p1, p2, p3, 0.5);     // cubic, point at t
Vec2 tan2 = bezier_c_tan(p0, p1, p2, p3, 0.5);
Vec2 cr  = catmull_rom2(p0, p1, p2, p3, 0.5); // Catmull-Rom through p1 and p2
```

Catmull-Rom is the standard choice when you have a series of known waypoints and need a smooth path through all of them. At `t=0` the curve starts on the first endpoint; at `t=1` it ends on the last.

#### Bézier Curves (3D)

`bezier3_q(a, b, c, t)` `bezier3_q_tan` `bezier3_c(a, b, c, d, t)` `bezier3_c_tan` `catmull_rom3(a, b, c, d, t)`

#### Polynomial Evaluation

Coefficients are stored in a `ld[]` from lowest to highest degree: `c[0] + c[1]*x + c[2]*x² + ...`. Evaluation uses Horner's method.

```eris
ld[] poly;
arr_push(poly, 1.0);   // constant  1
arr_push(poly, 2.0);   // 2x
arr_push(poly, 1.0);   // x^2
// p(x) = (x+1)^2 = 1 + 2x + x^2

ld val   = poly_eval(poly, 3.0);        // p(3) = 16
ld deriv = poly_deriv_eval(poly, 3.0);  // p'(3) = 8
```

#### Finite Differences

| Function | Description |
|----------|-------------|
| `deriv_fwd(y0, y1, h)` | Forward difference — O(h) |
| `deriv_back(ym1, y0, h)` | Backward difference — O(h) |
| `deriv_cent(ym1, yp1, h)` | Central difference — O(h²), preferred |
| `deriv2_cent(ym1, y0, yp1, h)` | Second derivative |

#### Numerical Integration

Both take a `ld[]` of evenly-spaced samples and a step size `dx`.

| Function | Description |
|----------|-------------|
| `integrate_trap(y[], dx)` | Trapezoidal rule — O(h²) |
| `integrate_simp(y[], dx)` | Simpson's 1/3 rule — O(h⁴), exact for cubics |

---

### Linear Algebra

Matrix types `Mat2`, `Mat3`, `Mat4`, and quaternion `Quat`. All matrices are row-major.

#### Mat2

```eris
Mat2 id   = mat2_id();
Mat2 rot  = mat2_rot(angle);        // rotation by angle radians
Mat2 sc   = mat2_scale(sx, sy);
Mat2 prod = mat2_mul(a, b);
Mat2 inv  = mat2_inv(m);
ld   det  = mat2_det(m);
Vec2 out  = mat2_mul_v2(m, v);
ld   elem = mat2_get(m, row, col);
```

#### Mat3

```eris
Mat3 id   = mat3_id();
Mat3 rx   = mat3_rot_x(angle);
Mat3 ry   = mat3_rot_y(angle);
Mat3 rz   = mat3_rot_z(angle);
Mat3 sc   = mat3_scale(sx, sy, sz);
Mat3 prod = mat3_mul(a, b);
Mat3 inv  = mat3_inv(m);
ld   det  = mat3_det(m);
Vec3 out  = mat3_mul_v3(m, v);
```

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
Mat4 inv  = mat4_inv(m);       // returns identity if singular
Mat4 tr2  = mat4_transpose(m);

Vec3 pt   = mat4_mul_pt(m, v);   // w=1: translation applies
Vec3 dir  = mat4_mul_dir(m, v);  // w=0: translation ignored

// Projection and view
Mat4 proj = mat4_perspective(fov_y, aspect, near_z, far_z);
Mat4 orth = mat4_ortho(left, right, bottom, top, near, far);
Mat4 view = mat4_look_at(eye_v3, target_v3, up_v3);

// Compose TRS matrix from translation Vec3, rotation Quat, scale Vec3
Mat4 trs  = mat4_trs(translation_v3, rotation_q, scale_v3);
```

#### Quat

Unit quaternions for 3D rotations. Fields `x`, `y`, `z`, `w` (w is the scalar part).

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

Vec3 rotv = quat_apply(q, v);
Mat4 mv   = quat_to_mat4(q);
Quat qv3  = quat_from_mat4(m);

ld   ang  = quat_angle(q);
Vec3 axis = quat_axis(q);
```

**`quat_from_euler` axis mapping:**

| Parameter | Rotates around |
|-----------|---------------|
| `pitch` | Y axis |
| `yaw` | Z axis |
| `roll` | X axis |

---

### Physics2D

AABB and circle collision, a simple rigid body, and ray casting.

#### AABB

Stored as centre + half-extents.

```eris
AABB box  = aabb(cx, cy, hw, hh);
AABB box2 = aabb_from_tl(x, y, w, h);     // from top-left corner + full size

b hit      = aabb_overlaps(a, b);
b has_pt   = aabb_contains_pt(box, pt);
b inner    = aabb_contains_aabb(outer, inner);
Vec2 depth = aabb_penetration(a, b);
Vec2 mtv   = aabb_mtv(a, b);               // minimum translation vector

AABB moved  = aabb_move(box, delta_v2);
AABB bigger = aabb_expand(box, amount);
AABB joined = aabb_union(a, b);

ld left = aabb_left(box);   ld right = aabb_right(box);
ld top  = aabb_top(box);    ld bottom = aabb_bottom(box);
Vec2 centre = aabb_centre(box);
Vec2 sz     = aabb_size(box);
```

#### Circle

```eris
Circle cv   = circle(cx, cy, r);
Circle mv   = circle_move(cv, delta_v2);
Vec2 centre = circle_centre(cv);

b hit    = circle_overlaps(a, b);
b has_pt = circle_contains_pt(cv, pt);
Vec2 mtv = circle_mtv(a, b);
b hit2   = circle_aabb_overlaps(cv, box);
Vec2 mtv2 = circle_aabb_mtv(cv, box);
```

#### Body2D

Simple velocity-based rigid body.

```eris
Body2D body = body2d(px, py, mass, drag);

body_impulse(body, ix, iy);           // instant velocity change
body_force(body, fx, fy, dt);         // force applied over one timestep
body_update(body, dt);                // integrate position, apply drag
body_limit_speed(body, max_speed);

Vec2 pos = body_pos(body);
Vec2 vel = body_vel(body);
ld speed = body_speed(body);

AABB   box = body_aabb(body, hw, hh);
Circle cir = body_circle(body, r);

resolve_elastic(a, b, mtv, restitution);  // impulse-based elastic collision
```

#### RayHit

```eris
RayHit hv  = ray_vs_aabb(ox, oy, dx, dy, box);
RayHit hv2 = ray_vs_circle(ox, oy, dx, dy, circ);
// hv.hit → b    hv.t → ld (distance along ray)    hv.nx / hv.ny → ld (surface normal)

RayHit miss = ray_hit_none();   // hit = false sentinel
```

---

### Physics3D

3D rigid body dynamics, sphere and AABB collision, planes, and ray casting.

#### AABB3

```eris
AABB3 box = aabb3(cx, cy, cz, hw, hh, hd);
AABB3 box2 = aabb3_from_tl(x, y, z, w2, h2, d2);
AABB3 mv  = aabb3_move(box, delta_v3);
Vec3 cen  = aabb3_centre(box);

b hit     = aabb3_overlaps(a, b);
b has_pt  = aabb3_contains_pt(box, pt_v3);
Vec3 mtv  = aabb3_mtv(a, b);
```

#### Sphere

```eris
Sphere sp = sphere(cx, cy, cz, r);

b hit  = sphere_overlaps3(a, b);
b has  = sphere_contains_pt3(sp, pt_v3);
Vec3 mtv = sphere_mtv3(a, b);
b hit2 = sphere_aabb3_overlaps(sp, box);
```

#### Body3D

```eris
Body3D bv = body3d(px, py, pz, mass, drag);

body3d_impulse(bv, ix, iy, iz);
body3d_force(bv, fx, fy, fz, dt);
body3d_gravity(bv, 9.81, dt);       // applies downward gravity
body3d_update(bv, dt);
body3d_limit_speed(bv, max_speed);

Vec3 pos   = body3d_pos(bv);
Sphere hts = body3d_sphere(bv, r);
AABB3  htb = body3d_aabb3(bv, hw, hh, hd);

resolve3d_elastic(a, b, mtv_v3, restitution);
```

Drag is exponential: velocity is multiplied by `(1 - drag)^dt` each frame, giving frame-rate-independent behaviour.

#### Plane3

```eris
Plane3 pl  = plane3_from_pt_normal(pt_v3, normal_v3);
Plane3 pl2 = plane3_from_pts(a_v3, b_v3, c_v3);    // CCW winding

ld dist  = plane3_dist(pl, pt_v3);      // signed; positive = front side
b side   = plane3_side(pl, pt_v3);
Vec3 proj = plane3_project_pt(pl, pt_v3);
```

#### Ray3 / RayHit3

```eris
Ray3 rv    = ray3(ox, oy, oz, dx, dy, dz);
Ray3 rv2   = ray3_from_pts(origin_v3, target_v3);
Vec3 pt    = ray3_at(rv, t);

RayHit3 hv  = ray3_vs_sphere(rv, sp);
RayHit3 hv2 = ray3_vs_aabb3(rv, box);
RayHit3 hv3 = ray3_vs_plane3(rv, pl);
// hv.hit → b    hv.t → ld    hv.nx / hv.ny / hv.nz → ld
```

---

### Time and RNG

```eris
time_init();
time_set_fps(60);

lp (win_is_open()) {
    time_frame_begin();
    time_tick();
    f dtv = time_delta();

    // update and render using dtv

    time_frame_end();
}
```

| Function | Returns | Description |
|----------|---------|-------------|
| `time_init()` | `v` | Initialise timing. Call once at startup |
| `time_tick()` | `v` | Compute delta time for this frame |
| `time_delta()` | `f` | Seconds since last `time_tick()`, capped at 0.1 |
| `time_fps()` | `f` | Instantaneous frames per second |
| `time_ms()` | `f` | Milliseconds since `time_init()` |
| `time_sec()` | `f` | Seconds since `time_init()` |
| `time_set_fps(n)` | `v` | Cap frame rate; 0 = uncapped |
| `time_frame_begin()` | `v` | Mark the start of a frame |
| `time_frame_end()` | `v` | Sleep as needed to hit the target frame rate |

| Function | Returns | Description |
|----------|---------|-------------|
| `rng_seed(n)` | `v` | Seed the RNG with an `i` |
| `rng_next()` | `i` | Raw LCG output in [0, 99999] |
| `rng_int(n)` | `i` | Integer in [0, n) |
| `rng_f()` | `f` | Float in [0.0, 1.0) |
| `rng_range(lo, hi)` | `f` | Float in [lo, hi) |

---

### File I/O

All functions return `b` indicating success or failure. Read functions leave the output variable unchanged on failure.

```eris
b ok  = file_write("log.txt", "round 1\n");
b ok2 = file_append("log.txt", "round 2\n");

s content;
b ok3 = file_read("log.txt", content);

b exists  = file_exists("save.dat");
i bytes   = file_size("save.dat");     // returns -1 on failure
b copied  = file_copy("src.txt", "dst.txt");
b deleted = file_delete("tmp.txt");
```

Line-oriented operations work with `s[]`:

```eris
s[] lines;
b ok = file_read_lines("data.txt", lines);
file_write_lines("out.txt", lines);
file_append_line("log.txt", "one more line");
```

---

### Save Data

A typed key-value store for game persistence. Writes are atomic — data is written to a `.tmp` file and then renamed, so a crash during a save never corrupts the save file. Adding new keys to a save format does not break old saves.

```eris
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
| `save_get_i(key, default)` | `i` | Read integer, or default if missing |
| `save_get_f(key, default)` | `f` | Read float, or default if missing |
| `save_get_s(key, default)` | `s` | Read string, or default if missing |
| `save_has(key)` | `b` | True if the key exists |
| `save_remove(key)` | `v` | Delete a key |
| `save_clear()` | `v` | Delete all keys from memory |
| `save_write(path)` | `b` | Write to file atomically |
| `save_read(path)` | `b` | Load from file |
| `save_count()` | `i` | Number of keys currently in memory |

The file format is plain text (`T:key=value` per line, where T is `i`, `f`, or `s`). Lines starting with `#` are comments and are preserved on round-trip.

> **Type contract:** a key stored with `save_set_i` will not be returned by `save_get_f`. The type prefix is part of the key contract — use the matching getter.

---

## Game Library

Built into the compiler. Available in every `.ers` program without any `add` statement.

On Linux, windowing uses X11 (`glib.cpp`) and audio uses `ffplay`. On Windows, windowing uses Win32 and audio uses `waveOut` (`gwlib.cpp`). The Eris API is identical between platforms — use `--windows` to target Win32.

```bash
./eris game.ers              # Linux — compile and run
./eris game.ers --windows    # Windows — produce game.exe, no DLLs required
```

---

### Window

The window owns a flat pixel framebuffer. All drawing writes into this buffer; `win_present()` blits it to the screen. The coordinate origin (0, 0) is the top-left corner; X increases rightward, Y increases downward.

```eris
win_open(800, 600, "My Game");
time_init();
input_init();

lp (win_is_open()) {
    input_update();
    lp (win_poll()) {
        input_on_event();
        chk (win_ev_kind() eq EvKind.EV_QUIT)              { win_close(); }
        chk (win_ev_kind() eq EvKind.EV_KEYDOWN) {
            chk (win_ev_key() eq Key.KEY_ESC)              { win_close(); }
        }
    }

    draw_clear(COL_BLACK);
    // draw calls here
    win_present();
}
```

| Function | Returns | Description |
|----------|---------|-------------|
| `win_open(w, h, title)` | `v` | Open the window |
| `win_close()` | `v` | Close the window |
| `win_present()` | `v` | Blit framebuffer to screen |
| `win_clear(col)` | `v` | Fill framebuffer with colour |
| `win_set_pixel(x, y, col)` | `v` | Write one pixel |
| `win_is_open()` | `b` | True while window is open |
| `win_width()` | `i` | Window width in pixels |
| `win_height()` | `i` | Window height in pixels |
| `win_poll()` | `b` | Dequeue one event; true while events remain |
| `win_ev_kind()` | `i` | Type of the current event (EvKind enum) |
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

Colours are `u` (`uint32_t`) values packed as `0x00RRGGBB`. Alpha is not used.

```eris
u red     = color_rgb(255, 0, 0);
u sunset  = color_hsv(15.0, 0.9, 1.0);
u mid     = color_lerp(COL_RED, COL_BLUE, 0.5);
u darker  = color_darken(red, 0.3);
u shifted = color_hue_shift(red, 120.0);

i rv = color_r(red);
i gv = color_g(red);
i bv = color_b(red);
```

| Function | Returns | Description |
|----------|---------|-------------|
| `color_rgb(r, g, b)` | `u` | Pack from 0–255 integer components |
| `color_r(col)` | `i` | Extract red channel [0, 255] |
| `color_g(col)` | `i` | Extract green channel |
| `color_b(col)` | `i` | Extract blue channel |
| `color_lerp(a, b, t)` | `u` | Interpolate between two colours |
| `color_darken(col, t)` | `u` | Scale brightness down by t [0, 1] |
| `color_lighten(col, t)` | `u` | Blend toward white by t [0, 1] |
| `color_invert(col)` | `u` | Invert all channels |
| `color_gray(lum)` | `u` | Greyscale from a single luminance integer |
| `color_hsv(h, sv, vv)` | `u` | From hue [0, 360], saturation [0, 1], value [0, 1] |
| `color_hue_shift(col, deg)` | `u` | Rotate hue by degrees |
| `color_saturate(col, amt)` | `u` | Add to saturation (negative desaturates) |
| `color_brighten(col, amt)` | `u` | Add to value (negative darkens) |

**Built-in colour constants:**
`COL_BLACK` `COL_WHITE` `COL_RED` `COL_GREEN` `COL_BLUE` `COL_YELLOW` `COL_CYAN` `COL_MAGENTA` `COL_ORANGE` `COL_PURPLE` `COL_PINK` `COL_GRAY` `COL_DKGRAY` `COL_LTGRAY` `COL_DKRED` `COL_DKGREEN` `COL_DKBLUE` `COL_SKY` `COL_TEAL` `COL_BROWN` `COL_CREAM`

---

### Draw

A software rasteriser. Every function writes directly to the window framebuffer. (0, 0) is top-left; X increases right, Y increases down.

#### Primitives

```eris
draw_clear(col);                          // fill framebuffer
draw_pixel(x, y, col);                    // single pixel
```

#### Lines

| Function | Description |
|----------|-------------|
| `draw_hline(x0, x1, y, col)` | Fast horizontal span |
| `draw_vline(x, y0, y1, col)` | Fast vertical span |
| `draw_line(x0, y0, x1, y1, col)` | Bresenham line |
| `draw_line_thick(x0, y0, x1, y1, w, col)` | Thick line via parallel copies |

#### Rectangles

| Function | Description |
|----------|-------------|
| `draw_rect(x, y, w, h, col)` | Outline |
| `draw_rect_fill(x, y, w, h, col)` | Solid fill |
| `draw_rect_thick(x, y, w, h, t, col)` | Outline with pixel thickness t |
| `draw_rect_round(x, y, w, h, r, col)` | Rounded corners — outline |
| `draw_rect_round_fill(x, y, w, h, r, col)` | Rounded corners — solid fill |
| `draw_rect_grad_h(x, y, w, h, col_a, col_b)` | Horizontal gradient fill |
| `draw_rect_grad_v(x, y, w, h, col_a, col_b)` | Vertical gradient fill |

#### Circles, Ellipses, Arcs

| Function | Description |
|----------|-------------|
| `draw_circle(cx, cy, r, col)` | Circle outline |
| `draw_circle_fill(cx, cy, r, col)` | Filled circle |
| `draw_ellipse(cx, cy, rx, ry, col)` | Ellipse outline |
| `draw_ellipse_fill(cx, cy, rx, ry, col)` | Filled ellipse |
| `draw_arc(cx, cy, r, a0, a1, steps, col)` | Arc outline from a0 to a1 (radians) |
| `draw_arc_fill(cx, cy, r, a0, a1, steps, col)` | Filled wedge / pie slice |
| `draw_ring(cx, cy, r_outer, r_inner, col)` | Filled annulus |

#### Triangles and Polygons

| Function | Description |
|----------|-------------|
| `draw_tri(x0,y0, x1,y1, x2,y2, col)` | Triangle outline |
| `draw_tri_fill(x0,y0, x1,y1, x2,y2, col)` | Filled triangle (scanline) |
| `draw_poly(xs[], ys[], col)` | Convex polygon outline |
| `draw_poly_fill(xs[], ys[], col)` | Filled convex polygon |

#### Pixel Blitting

```eris
// Blit a rectangular region of a pixel array (u[]) to the screen
draw_blit(px[], pw, src_x, src_y, src_w, src_h, dst_x, dst_y)

// Same, but skip pixels matching the key colour (transparency)
draw_blit_key(px[], pw, src_x, src_y, src_w, src_h, dst_x, dst_y, key)
```

`px[]` is a `u[]`. `pw` is the total pixel width of the source array.

#### Sprite Blitting

```eris
// Blit one frame from a spritesheet with integer scaling and optional flipping
draw_sprite(px[], pw, frame_x, frame_y, frame_w, frame_h,
            dst_x, dst_y, scale, flip_h, flip_v)

// Same, with a transparency key colour
draw_sprite_key(px[], pw, frame_x, frame_y, frame_w, frame_h,
                dst_x, dst_y, scale, flip_h, flip_v, key)
```

`scale` is an integer pixel multiplier (1 = 1:1, 2 = each pixel becomes 2×2). `flip_h` and `flip_v` are `b`.

---

### Font

A built-in 5×7 bitmap font covers full printable ASCII. Loading a custom font replaces it; all draw functions automatically use whichever font is currently active.

#### Drawing Text

```eris
// Draw a string. Returns the X position after the last character.
i next_x = draw_text(x, y, "Score:", scale, col);

// Draw a single character by ASCII code.
i nx = draw_char(x, y, 65, scale, col);   // 65 = 'A'

// Draw an integer directly.
draw_int(x, y, score, scale, col);

// Draw a float with a given number of decimal places.
draw_float(x, y, 3.14159, 2, scale, col);  // renders "3.14"

// Draw a text label and integer on the same line.
draw_label_int(x, y, "HP:", hp, scale, col);
```

#### Loading a Custom Font

```eris
// BMP spritesheet: 24-bit BMP, 16 glyphs per row, starting at ASCII 32
// Works on both Linux and Windows.
b ok = font_load_bmp("font.bmp", glyph_w, glyph_h);

// TTF via FreeType. Linux only — returns false on Windows.
b ok2 = font_load_ttf("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 18);

font_unload();            // revert to built-in bitmap font
b loaded = font_is_loaded();
```

#### Font Metrics

These always reflect the currently active font:

```eris
i cw  = font_char_w(scale);     // advance width per character
i ch  = font_char_h(scale);     // line height
i asc = font_ascender(scale);   // distance from baseline to top of glyphs
```

> **TTF positioning:** when a TTF font is active, the `y` parameter in all text draw functions is the text **baseline**, not the top of the glyphs. To position text by its top-left corner, add `font_ascender(scale)` to your `y` value.

---

### Input

Translates raw window events into per-frame held/pressed/released state. Call `input_update()` once at the top of each frame, before the event poll loop.

```eris
input_init();   // clear all state — call once at startup

lp (win_is_open()) {
    input_update();              // advance frame state
    lp (win_poll()) {
        input_on_event();        // feed current event into input system
        chk (win_ev_kind() eq EvKind.EV_QUIT) { win_close(); }
    }

    chk (input_held(Key.KEY_LEFT))     { px -= 200.0 * dtv; }
    chk (input_pressed(Key.KEY_SPACE)) { jump(); }    // fires once per press
    chk (input_released(Key.KEY_R))    { reload(); }  // fires once per release

    i mx = input_mouse_x();
    i my = input_mouse_y();
    chk (input_mouse_pressed(MouseBtn.BTN_LEFT)) { fire(mx, my); }

    i ax = input_axis_h();   // A/LEFT = -1,  D/RIGHT = +1, neither = 0
    i ay = input_axis_v();   // W/UP   = -1,  S/DOWN  = +1, neither = 0
}
```

| Function | Returns | Description |
|----------|---------|-------------|
| `input_init()` | `v` | Clear all state |
| `input_update()` | `v` | Advance frame — call before the poll loop |
| `input_on_event()` | `v` | Feed current event — call inside the poll loop |
| `input_held(key)` | `b` | True every frame the key is down |
| `input_pressed(key)` | `b` | True only on the first frame the key goes down |
| `input_released(key)` | `b` | True only on the frame the key comes back up |
| `input_any_held(lo, hi)` | `b` | True if any key in the integer range [lo, hi] is held |
| `input_mouse_x()` | `i` | Current mouse X |
| `input_mouse_y()` | `i` | Current mouse Y |
| `input_mouse_held(btn)` | `b` | Mouse button held |
| `input_mouse_pressed(btn)` | `b` | Mouse button went down this frame |
| `input_mouse_released(btn)` | `b` | Mouse button came up this frame |
| `input_axis_h()` | `i` | Horizontal axis: -1, 0, or +1 |
| `input_axis_v()` | `i` | Vertical axis: -1, 0, or +1 |

---

### Audio

Procedural audio synthesis. Up to 8 sounds play simultaneously.

```eris
audio_init();

audio_play(440.0, 200, 0.7, Wave.SINE);           // freq Hz, ms, vol [0,1], wave
audio_sweep(880.0, 110.0, 300, 0.5, Wave.SAW);    // linear frequency sweep
audio_adsr(220.0, 600, 0.8, Wave.SQUARE,
           0.05, 0.1, 0.6, 0.25);                 // atk, dec, sus, rel as fractions

audio_stop_all();
b ok = audio_ok();    // false on Linux if ffplay is not on PATH
```

**`Wave` enum:** `Wave.SINE` `Wave.SQUARE` `Wave.SAW` `Wave.TRI` `Wave.NOISE`

**Preset sound effects** — one-call helpers for common game sounds:

`sfx_shoot()` `sfx_explode()` `sfx_hit()` `sfx_pickup()` `sfx_powerup()` `sfx_death()` `sfx_coin()` `sfx_jump()` `sfx_land()` `sfx_select()` `sfx_cancel()` `sfx_alert()`

On Linux, each `audio_*` call forks an `ffplay` process to play a synthesised WAV file. On Windows, `waveOut` handles playback natively — no external dependencies.

---

### Noise

Seeded value noise and Perlin noise in 1D, 2D, and 3D, plus fractal Brownian motion.

```eris
noise_seed(42);

f pn = pnoise2(x * 0.01, y * 0.01);                       // Perlin [-1, 1]
f vn = vnoise2(x * 0.05, y * 0.05);                       // Value  [0, 1]
f fb = fnoise2(x * 0.008, y * 0.008, 6, 2.0, 0.5);        // fBm Perlin
```

| Function | Returns | Description |
|----------|---------|-------------|
| `noise_seed(sv)` | `v` | Seed the permutation table |
| `pnoise1(x)` | `f` | 1D Perlin noise, [-1, 1] |
| `vnoise1(x)` | `f` | 1D value noise, [0, 1] |
| `pnoise2(x, y)` | `f` | 2D Perlin noise, [-1, 1] |
| `vnoise2(x, y)` | `f` | 2D value noise, [0, 1] |
| `fnoise2(x, y, oct, lac, gain)` | `f` | 2D fractal Brownian motion |
| `pnoise3(x, y, z)` | `f` | 3D Perlin noise, [-1, 1] |
| `vnoise3(x, y, z)` | `f` | 3D value noise, [0, 1] |
| `fnoise3(x, y, z, oct, lac, gain)` | `f` | 3D fractal Brownian motion |

**fBm parameters:** `oct` = octave count (2–8 typical). `lac` = lacunarity, the frequency multiplier per octave (2.0 typical). `gain` = amplitude multiplier per octave (0.5 typical).

---

### Tween

A 16-slot tween animator plus standalone easing functions.

#### Animator

```eris
tween_init();

// Per frame:
tween_update(dt);

// Start a tween — returns slot [0, 15], or -1 if all slots are busy
i slot = tween_start(0.0, 400.0, 1.2, TW_BACK_OUT);

f val  = tween_val(slot);    // current interpolated value
b done = tween_done(slot);   // true once the tween reaches its target
tween_stop(slot);            // cancel early
```

#### Ease ID Constants

```
TW_LINEAR
TW_QUAD_IN    TW_QUAD_OUT    TW_QUAD_IO
TW_CUBIC_IN   TW_CUBIC_OUT   TW_CUBIC_IO
TW_SINE_IN    TW_SINE_OUT    TW_SINE_IO
TW_EXPO_IN    TW_EXPO_OUT    TW_EXPO_IO
TW_BACK_IN    TW_BACK_OUT    TW_BACK_IO
TW_BOUNCE_IN  TW_BOUNCE_OUT  TW_BOUNCE_IO
TW_ELASTIC_IN TW_ELASTIC_OUT TW_ELASTIC_IO
TW_CIRC_IN    TW_CIRC_OUT    TW_CIRC_IO
TW_QUART_IN   TW_QUART_OUT   TW_QUART_IO
```

#### Standalone Easing Functions

Take `f t` in [0, 1], return eased `f` in [0, 1]. Useful when you want to apply easing to a value you're managing yourself:

`ease_linear` `ease_quad_in` `ease_quad_out` `ease_quad_inout` `ease_cubic_in` `ease_cubic_out` `ease_cubic_inout` `ease_sine_in` `ease_sine_out` `ease_sine_inout` `ease_expo_in` `ease_expo_out` `ease_expo_inout` `ease_back_in` `ease_back_out` `ease_back_inout` `ease_bounce_in` `ease_bounce_out` `ease_bounce_inout` `ease_elastic_in` `ease_elastic_out` `ease_elastic_inout`

---

### Tilemap

A fixed tile grid with an independent floating-point camera. Maximum grid size: 256×256. Maximum tile types: 64 (IDs 0–63). Tile ID 0 with colour 0 is transparent and skipped during rendering.

```eris
tilemap_init(40, 30, 20, 20);           // cols, rows, tile width px, tile height px

tilemap_set_color(0, 0);                // type 0 is transparent (colour 0)
tilemap_set_color(1, color_rgb(60, 120, 40));
tilemap_set_color(2, color_rgb(100, 80, 50));

tilemap_set(col, row, tile_id);
i id   = tilemap_get(col, row);
u col2 = tilemap_get_color(id);

tilemap_cam(cam_x, cam_y);                              // set top-left world position
tilemap_cam_centre(world_x, world_y, scr_w, scr_h);    // centre on a world point

tilemap_draw();
tilemap_draw_bordered(2, COL_BLACK);    // draw with a pixel border between tiles

i tc  = tilemap_world_to_col(world_x);
i tr  = tilemap_world_to_row(world_y);
f wx  = tilemap_tile_to_wx(tc);
f wy  = tilemap_tile_to_wy(tr);

i cols = tilemap_cols();    i rows = tilemap_rows();
i tw   = tilemap_tile_w();  i th   = tilemap_tile_h();
f cx   = tilemap_cam_x();   f cy   = tilemap_cam_y();

// Resize the grid in place (preserves existing tile data)
tilemap_set_dims(new_cols, new_rows);
```

---

### Custom Tilemap

A flexible, programmable tilemap where each cell stores a type, variant, flags, and arbitrary data. You render each tile yourself using a draw iterator — this allows sprites, gradients, patterns, or any draw call per tile type.

```eris
ctilemap_init(32, 24, 16, 16);   // cols, rows, tile width, tile height

// Set cell data: col, row, type, variant, flags, data
ctilemap_set(5, 3, 1, 0, 0, 0);
ctilemap_set(6, 3, 2, 1, 0, 42);

// Read cell data
i tp  = ctilemap_get_type(col, row);
i var = ctilemap_get_variant(col, row);
i flg = ctilemap_get_flags(col, row);
i dat = ctilemap_get_data(col, row);

// Bit-flag helpers
b has = ctilemap_has_flag(col, row, 0x01);
ctilemap_set_flag(col, row, 0x01);
ctilemap_clear_flag(col, row, 0x01);
ctilemap_toggle_flag(col, row, 0x01);

// Camera
ctilemap_cam(cam_x, cam_y);
ctilemap_cam_centre(wx, wy, screen_w, screen_h);
f cx = ctilemap_cam_x();   f cy = ctilemap_cam_y();

// Coordinate helpers
i cv = ctilemap_world_to_col(wx);
i rv = ctilemap_world_to_row(wy);
f wx2 = ctilemap_tile_to_wx(cv);
f wy2 = ctilemap_tile_to_wy(rv);

b vis = ctilemap_visible(col, row, screen_w, screen_h);
i sx  = ctilemap_screen_x(col);
i sy  = ctilemap_screen_y(row);

i cols = ctilemap_cols();   i rows = ctilemap_rows();
i tw   = ctilemap_tile_w(); i th   = ctilemap_tile_h();
```

#### Drawing with the Iterator

The iterator pattern culls off-screen tiles automatically:

```eris
ctilemap_iter_begin(win_width(), win_height());
lp (ctilemap_iter_next()) {
    i sx  = ctilemap_cur_sx();
    i sy  = ctilemap_cur_sy();
    i tw2 = ctilemap_tile_w();
    i th2 = ctilemap_tile_h();
    i tp  = ctilemap_cur_type();
    i var = ctilemap_cur_variant();
    i flg = ctilemap_cur_flags();

    // Render based on type — use any draw_* functions
    chk (tp eq 1) { draw_rect_fill(sx, sy, tw2, th2, COL_GREEN); }
    chk (tp eq 2) { draw_sprite(sheet, pw, var * tw2, 0, tw2, th2, sx, sy, 1, false, false); }
}
```

---

### Camera

A general-purpose 2D world camera. The position is the world-space centre point; zoom scales everything around that centre. This camera is separate from the tilemap camera — it operates on your own draw calls.

```eris
cam_init(800, 600);               // set viewport dimensions

cam_set(wx, wy);                  // move camera centre to world point
cam_move(dx, dy);                 // offset by world-space delta
cam_zoom_set(2.0);                // set absolute zoom (1.0 = 1:1)
cam_zoom_by(1.1);                 // multiply current zoom
cam_follow(tx, ty, 200.0, dt);   // move toward target at 200 world px/s

// Coordinate conversion
i sx   = cam_to_screen_x(wx);
i sy   = cam_to_screen_y(wy);
f wx2  = cam_to_world_x(sx);     // useful for mouse → world mapping
f wy2  = cam_to_world_y(sy);

b vis  = cam_visible(wx, wy, 32.0);  // true if within screen + 32px margin

f cx = cam_x();   f cy = cam_y();   f zv = cam_zoom();
```

`cam_follow` moves at a constant world-space speed and snaps when within one frame's travel distance of the target.

---

### Particles

A 512-slot CPU particle pool. Colour fades linearly over lifetime. Size 1 is a single pixel; larger values draw a filled square. Velocity decays by 5% per frame. When all 512 slots are full the oldest active particle is recycled silently.

```eris
particles_init();

// Per frame — update before drawing, draw after all other rendering
particles_update(dt);
// ... draw background, tilemap, sprites first ...
particles_draw();    // composites on top

particles_emit(x, y, vx, vy, lifetime, size, col);
particles_burst(x, y, count, speed, lifetime, size, col);      // random scatter
particles_burst_ring(x, y, count, speed, lifetime, size, col); // even ring

particles_clear();
i nv = particles_count();
```

---

### Timers

A 16-slot countdown pool (indices 0–15). `timer_tick` returns `true` on exactly the frame the timer expires — safe to use as a one-shot trigger.

```eris
timer_set(0, 3.0);     // slot 0, 3 second countdown

lp (win_is_open()) {
    // ...
    chk (timer_tick(0, dt)) {
        spawn_wave();
        timer_reset(0);    // restart from the original 3 seconds
    }
}

b active = timer_active(0);     // true while counting down
b done   = timer_done(0);       // true once expired, until reset
f rem    = timer_remaining(0);  // seconds remaining
f el     = timer_elapsed(0);    // seconds since last set or reset
f frac   = timer_fraction(0);   // 0.0 (just started) → 1.0 (expired)

timer_stop(0);     // deactivate without triggering done
timer_reset(0);    // restart from the original duration
```

---

### UI Widgets

Immediate-mode UI. Feed mouse state once per frame with `ui_begin`, then call widget functions freely. All text sizing is based on the currently active font.

```eris
// Call once per frame before any widget calls
ui_begin(input_mouse_x(), input_mouse_y(),
         input_mouse_pressed(MouseBtn.BTN_LEFT),
         input_mouse_held(MouseBtn.BTN_LEFT));

// Button — draws itself and returns true on the click frame
chk (ui_button(x, y, w, h, "PLAY", 1, color_rgb(30,50,80), pc_border, COL_WHITE)) {
    start_game();
}

ui_label(x, y, "SCORE", 1, COL_LTGRAY);
ui_panel(x, y, w, h, col_bg, col_border);

// Slider — returns the new value
f vol = ui_slider(x, y, w, h, current_vol, 0.0, 1.0, col_bg, col_fill);

// Progress bar — t is fill fraction [0.0, 1.0]
ui_bar(x, y, w, h, t, col_bg, COL_GREEN);
ui_bar_label(x, y, w, h, t, "75%", 1, col_bg, COL_RED, COL_WHITE);

b hov = ui_hovered(x, y, w, h);   // hover test without drawing
```

`ui_button` brightens on hover and darkens while held. `ui_slider` returns the updated value every frame — compare it to the current value to detect changes.

---

### Float Formatting

```eris
s str  = fmt_f(3.14159, 3);   // → "3.142"
s str2 = fmt_f(-0.5,    1);   // → "-0.5"

draw_float(x, y, 3.14159, 2, scale, col);   // renders "3.14" to screen
```

`fmt_f` uses `snprintf("%.*f", ...)` and rounds to nearest.

---

## Reserved Keywords

These identifiers are reserved and cannot be used as variable, parameter, or function names anywhere in an Eris program.

**Type keywords:** `b` `d` `f` `i` `i8` `i16` `i32` `i64` `l` `ld` `ll` `s` `str` `u` `u8` `u16` `u32` `u64` `v`

**Statement and declaration keywords:** `add` `brk` `case` `cast` `chk` `cnt` `const` `el` `en` `flp` `fn` `in` `lp` `match` `out` `raw` `ret`

**Operator keywords:** `and` `bnd` `bnot` `bor` `bxor` `eq` `gt` `gte` `lt` `lte` `neq` `not` `or` `shl` `shr`

**Literals:** `false` `nil` `true`

---

## Common Pitfalls

**Type keyword used as an identifier.**
All single-letter type keywords are reserved. Common collisions and safe alternatives:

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

**Operator keywords used as identifiers.**
`eq`, `gt`, `lt`, `or`, `and`, `not`, `in` and all other operator keywords are reserved. Common problems: `gt` used for "game type" → use `gtype`; `or` used for "origin" → use `orig`; `in` used for "input" → use `inp` or `input_val`.

**`cnt` used as a loop counter.**
`cnt` is the `continue` keyword. Use `count`, `num`, `nk`, or `total`.

**`const s` causes a compile error.**
`constexpr std::string` is not valid C++. Use a zero-argument function: `fn s title() { ret "My Game"; }`

**Function cannot see a top-level variable.**
Top-level variables are emitted inside `int main()` and are invisible to all `fn` functions. All shared mutable state that functions need to access must live in a `raw{}` block as C++ `static` variables, exposed through getter/setter functions. This is the standard Eris pattern for any game with state.

**`cast(i)` truncates, it does not round.**
`cast(i) 3.9` → `3`. Use `cast(i) round(x)` if you need nearest-integer rounding.

**`draw_text` positioned incorrectly with a TTF font.**
When a TTF font is loaded, the `y` parameter is the text baseline, not the top of the glyphs. Add `font_ascender(scale)` to your target `y` to align by top edge.

**`font_load_ttf` always returns false on Windows builds.**
FreeType is not included in Windows builds. Use `font_load_bmp` or the built-in bitmap font for cross-platform programs.

**`save_get_f` returns the default even though the key exists.**
A key stored with `save_set_i` is typed as integer. It will not be returned by `save_get_f`. The type prefix is part of the key contract.

**`raw{}` constant clashes with an Eris `const`.**
`const i W = 800` emits `constexpr int32_t W`. If a `raw{}` block in the same file defines `static const int W = 800`, the C++ compiler errors on redefinition. Rename one of them.

**Math function name collision.**
`sin`, `cos`, `sqrt`, `floor`, `ceil`, `round`, `clamp`, `min`, `max`, `log`, `exp`, `pow`, `lerp` are defined as global `inline` functions by the stdlib. Declaring an Eris function with one of these names causes a C++ redefinition error at compile time. Use a prefixed name like `game_lerp` or `my_clamp`.

**File included twice causes redefinition errors.**
Eris has no include guards. Each `add` inlines the file unconditionally into the same translation unit. Structure your project so every `.ers` file is added exactly once. The stdlib and game library are injected automatically — never `add` them manually.

**Top-level statements after a function definition are valid.**
Unlike C++, top-level non-declaration statements in Eris are valid anywhere in the file and always land in `int main()`. They are not limited to the bottom of the file. However, they cannot see variables declared in other top-level statements that appear before them if those statements are interleaved with function definitions — function definitions don't affect the ordering of `main` body statements.
