# Eris

A compiled language that transpiles to C++. Terse, explicit, close to the metal — a thin layer over C++ with a complete game library baked in: windowing, rendering, input, audio, physics, tilemaps, particles, networking, and more. No imports, no setup.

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

**Optional dependencies** (Linux only):

| Dependency | Purpose | Install |
|------------|---------|---------|
| FreeType | TTF font loading | `sudo apt install libfreetype6-dev` |
| ffplay | Audio playback at runtime | `sudo apt install ffmpeg` |
| MinGW | Cross-compile to Windows | `sudo apt install mingw-w64` |

---

## Usage

```bash
./eris game.ers                 # compile and run immediately
./eris game.ers --emit          # print generated C++ without compiling
./eris game.ers -o mygame       # compile to a named binary
./eris game.ers --windows       # cross-compile — produces game.exe
```

On Linux the binary runs immediately then is deleted. Windows `.exe` files are statically linked and self-contained — no DLLs required.

---

## Hello, World

```eris
// hello.ers
s name = "Eris";
out "Hello, ", name, "!";

flp (i k = 1; k lte 5; k++) {
    out k, " squared = ", k * k;
}
```

Run it: `./eris hello.ers`

---

## The Game Loop

Every graphical Eris program follows this skeleton. Copy it, run it, and build from there.

```eris
win_open(800, 600, "My Game");
time_init();
time_set_fps(60);
input_init();
audio_init();

lp (win_is_open()) {
    time_frame_begin();
    time_tick();
    f dt = time_delta();

    input_update();
    lp (win_poll()) {
        input_on_event();
        chk (win_ev_kind() eq EvKind.EV_QUIT)    { win_close(); }
        chk (win_ev_kind() eq EvKind.EV_KEYDOWN) {
            chk (win_ev_key() eq Key.KEY_ESC)    { win_close(); }
        }
    }

    // update logic here

    draw_clear(COL_BLACK);

    // draw calls here

    win_present();
    time_frame_end();
}
```

`dt` (delta time in seconds) is what you multiply speeds and physics by to keep behaviour frame-rate independent.

---

## Language Cheatsheet

### Types

Every type keyword is reserved — it cannot be used as a variable or function name.

```eris
i score  = 0;        // int32_t       — default integer
f speed  = 1.5;      // float         — 32-bit float
b alive  = true;     // bool
s name   = "hero";   // std::string
u col    = 0xFF8800; // uint32_t      — used for packed colours
ld angle = 0.0;      // long double   — used by the math stdlib
i64 big  = 1000000000000;
```

Full type list: `i` `i8` `i16` `i32` `i64` `u` `u8` `u16` `u32` `u64` `f` `d` `ld` `l` `ll` `b` `s` `v`

### I/O

`out` prints to stdout followed by a newline. Multiple comma-separated values print on the same line:

```eris
out "score:", score;
out "x=", px, " y=", py;
```

`in` reads whitespace-delimited input from stdin into an existing variable:

```eris
s name;
in name;
i age;
in age;
out "Hello,", name, "- age", age;
```

### Strings

All string operations are free functions — there is no method syntax:

```eris
s msg = "Hello, " + name + "!";
msg += " How are you?";

i n   = len(msg);           // length
s sub = substr(msg, 0, 5);  // "Hello"
i pos = find(msg, "are");   // first index, or -1

s ns  = fmt(score);         // integer → string
i nv  = num("42");          // string → integer
f fv  = numf("3.14");       // string → float
```

### Operators

Comparison uses keyword operators — `==` `!=` `<` `>` are not valid in Eris source (they work inside `raw{}` C++ blocks):

```eris
chk (hp lt 20 and alive)  { heal(); }
chk (x eq 0 or y neq 0)   { reset(); }
chk (score gte 1000)       { next_level(); }
```

`eq` `neq` `lt` `lte` `gt` `gte` — comparison  
`and` `or` `not` — logical  
`bnd` `bor` `bxor` `bnot` `shl` `shr` — bitwise

Arithmetic and compound assignment work as in C: `+` `-` `*` `/` `%` `++` `--` `+=` `-=` `*=` `/=` etc.

Casting truncates — use `round()` first for nearest-integer:

```eris
i n = cast(i) round(3.9);           // 4
f r = cast(f) count / cast(f) total;
u c = cast(u) some_int;
```

### Control Flow

```eris
// if / else if / else
chk (state eq 0) { run_menu(); }
el chk (state eq 1) { run_game(); }
el { run_credits(); }

// switch — integer compiles to C++ switch, string to if/else chain
match (dir) {
    case 0 { move_up(); }
    case 1 { move_down(); }
    el     { stop(); }
}

// while
lp (win_is_open()) { update(); }

lp (true) {
    chk (done) { brk; }   // brk = break
    process();
}

// for — increment slot accepts ++, --, +=, -=, *=, /=, or plain assignment
flp (i k = 0; k lt 10; k++)               { process(k); }
flp (i x = 0; x lt w; x += tile)          { draw_col(x); }
flp (i k = arr_size(v) - 1; k gte 0; k--) { check(k); }
```

`brk` = break, `cnt` = continue. **Never name a variable `cnt`.**

### Functions

```eris
fn i add(i xv, i yv)  { ret xv + yv; }
fn b is_dead(i hp)    { ret hp lte 0; }
fn v log_score(i sc)  { out "score:", sc; }

// pass by reference
fn v swap(i& av, i& bv) { i tmp = av; av = bv; bv = tmp; }

// array parameters need []&
fn v scale_all(f[]& data, f factor) {
    flp (i k = 0; k lt arr_size(data); k++) { data[k] *= factor; }
}

// returning a custom type
fn Vec2 midpoint(Vec2 av, Vec2 bv) {
    ret v2((av.x + bv.x) * 0.5, (av.y + bv.y) * 0.5);
}
```

All functions are forward-declared automatically — call order within a file doesn't matter.

### Structs and Enums

```eris
str Bullet {
    f xv; f yv;
    f vx; f vy;
    b alive;
};

en State { MENU = 0, PLAY = 1, OVER = 2 };

Bullet bul;
bul.xv = 100.0; bul.vx = 5.0; bul.alive = true;

Bullet[] bullets;
arr_push(bullets, bul);

i cur = State.MENU;
match (cur) {
    case State.MENU { draw_menu(); }
    case State.PLAY { draw_game(); }
    case State.OVER { draw_over(); }
}
```

### Arrays

```eris
i[10]    fixed;     // fixed-size C array
i[]      dynamic;   // std::vector<int32_t>
Bullet[] pool;      // vectors of custom types work too

arr_push(dynamic, 42);
i n  = arr_size(dynamic);
arr_remove(dynamic, 0);    // remove by index
arr_sort(dynamic);
arr_clear(dynamic);
b ok = arr_contains(dynamic, 42);
```

### Constants

```eris
const i TILE = 32;
const f GRAV = 9.81;
const u SKY  = 0x87CEEB;
```

`const` emits `constexpr`. Numeric and boolean types only — `const s` doesn't compile. For constant strings, use a zero-argument function:

```eris
fn s window_title() { ret "My Game"; }
```

### Inline C++ (`raw{}`)

`raw{}` embeds verbatim C++ and is placed before `int main()` in the generated output, making everything inside globally visible to all Eris functions.

```eris
raw {
    static float g_px = 400.0f, g_py = 300.0f;
    static int   g_hp = 100;

    float px()                     { return g_px; }
    float py()                     { return g_py; }
    int   hp()                     { return g_hp; }
    void  move(float dx, float dy) { g_px += dx; g_py += dy; }
    void  damage(int d)            { g_hp -= d; if (g_hp < 0) g_hp = 0; }
}

fn v player_update(f dt) {
    move(cast(f) input_axis_h() * 200.0 * dt, 0.0);
    chk (hp() lte 0) { game_over(); }
}
```

**Top-level Eris variables land inside `int main()` and are invisible to functions.** All shared mutable state must live in `raw{}` as `static` C++ variables. This is the standard pattern for any Eris program beyond a few lines.

`raw{}` can also request linker flags:

```eris
raw {
    // @eris_link ssl
    #include <openssl/ssl.h>
}
```

### File Inclusion

```eris
add "entities.ers";
add "ui/hud.ers";
```

No include guards — each file is inlined unconditionally. The stdlib and game library are injected automatically; never `add` them manually.

### Eris Libraries (`.ersl`)

Reusable packages wrapped in a namespace block. Everything valid at the top level of a `.ers` file is valid inside `ns { }`:

```eris
// physics.ersl
ns Physics {

raw {
    static float g_gravity = 9.81f;
}

fn v set_gravity(f gv) { g_gravity = gv; }
fn f gravity()         { ret g_gravity;  }
fn v apply(f& vy, f dt){ vy += g_gravity * dt; }

}
```

```eris
add "physics.ersl";

Physics.set_gravity(14.0);
Physics.apply(vel_y, dt);
```

---

## Generated Code Structure

Understanding the output order explains why some things work and others don't:

1. Standard library preamble — math, vectors, physics, time, RNG, file I/O, networking
2. Game library — window, draw, input, audio, noise, tilemap, etc.
3. User `raw{}` blocks — in source order
4. Enum declarations
5. `const` declarations (as `constexpr`)
6. Struct declarations
7. Function prototypes for all `fn` declarations
8. Function definitions
9. `int main()` — all top-level non-declaration statements, in source order

This is why `fn` bodies can't see top-level variables (functions are step 8, top-level statements are step 9), why `raw{}` C++ can freely call stdlib and game library functions (step 3 comes after steps 1–2), and why a `static const int W` in `raw{}` collides with `const i W` at top level (both land in the same translation unit near steps 3 and 5).

---

## Standard Library Taste

Built into every program — no `add` required. Full reference: [stdlib.html](stdlib.html)

```eris
// Math — functions take and return ld (long double)
f dist  = cast(f) sqrt(dx*dx + dy*dy);
f t     = cast(f) clamp(elapsed / duration, 0.0, 1.0);
f ang   = cast(f) atan2(dy, dx);
f eased = cast(f) smoothstep(0.0, 1.0, t);
f lv    = cast(f) lerp(0.0, 100.0, t);
f wv    = cast(f) wrap(angle + delta, 0.0, tau());

// Vec2 / Vec3
Vec2 pos = v2(100.0, 200.0);
Vec2 dir = v2_norm(v2_sub(target, pos));
f dist2  = cast(f) v2_dist(pos, target);
pos = v2_add(pos, v2_mul(dir, cast(ld) speed * dt));

// Physics 2D
AABB player = aabb(px, py, 8.0, 12.0);
AABB wall   = aabb_from_tl(tx * 16, ty * 16, 16.0, 16.0);
chk (aabb_overlaps(player, wall)) {
    Vec2 mtv = aabb_mtv(player, wall);
    px += cast(f) mtv.x;
    py += cast(f) mtv.y;
}

// Time and RNG
time_init();
time_set_fps(60);
f dt   = time_delta();
rng_seed(cast(i) time_ms());
i roll = rng_int(100);

// File I/O and Save Data
file_append_line("run.log", "round started at " + fmt(cast(i) time_sec()) + "s");
save_set_i("hi", best);
save_write("game.sav");
save_read("game.sav");
i hi = save_get_i("hi", 0);

// Networking
net_init();
i sock = net_tcp_connect("127.0.0.1", 9000);
lp (not net_tcp_connected(sock)) {}
net_send(sock, "HELLO\n");
s reply = net_recv(sock, 1024);
net_close(sock);
```

---

## Game Library Taste

Also built in — no `add` required. Full reference: [gamelib.html](gamelib.html)

```eris
// Colour — packed 0x00RRGGBB
u red  = color_rgb(255, 0, 0);
u sky  = color_hsv(200.0, 0.8, 1.0);
u mid  = color_lerp(COL_RED, COL_BLUE, 0.5);
u dark = color_darken(red, 0.4);

// Draw — origin (0,0) is top-left, X right, Y down
draw_clear(COL_BLACK);
draw_rect_fill(x, y, w, h, col);
draw_circle_fill(cx, cy, r, col);
draw_line(x0, y0, x1, y1, col);
draw_rect_round_fill(x, y, w, h, 6, col);
draw_text(x, y, "Score: " + fmt(score), 2, COL_WHITE);
draw_sprite(sheet, sheet_w, frame_x, frame_y, fw, fh, dx, dy, scale, false, false);

// Input
chk (input_held(Key.KEY_LEFT))     { px -= 200.0 * dt; }
chk (input_pressed(Key.KEY_SPACE)) { jump(); }
chk (input_released(Key.KEY_R))    { reload(); }
i mx = input_mouse_x();
i my = input_mouse_y();
chk (input_mouse_pressed(MouseBtn.BTN_LEFT)) { fire(mx, my); }
i ax = input_axis_h();   // -1 / 0 / 1
i ay = input_axis_v();

// Audio
audio_init();
audio_play(440.0, 200, 0.7, Wave.SINE);
audio_sweep(880.0, 220.0, 300, 0.5, Wave.SAW);
sfx_shoot(); sfx_explode(); sfx_coin(); sfx_jump(); sfx_hit();

// Tilemap
tilemap_init(80, 22, 16, 16);
tilemap_set_color(1, color_rgb(70, 100, 60));
tilemap_set(col, row, 1);
tilemap_cam_centre(cam_x(), cam_y(), 800, 480);
tilemap_draw();
i tc = tilemap_world_to_col(px);
i tr = tilemap_world_to_row(py);

// Camera
cam_init(800, 480);
cam_follow(player_x, player_y, 200.0, dt);
i sx = cam_to_screen_x(world_x);
i sy = cam_to_screen_y(world_y);

// Particles
particles_init();
particles_burst(x, y, 12, 100.0, 0.5, 2.0, COL_ORANGE);
particles_burst_ring(x, y, 20, 150.0, 0.8, 1.5, COL_YELLOW);
particles_update(dt);
particles_draw();

// Timers (16 slots, indices 0–15)
timer_set(0, 3.0);
chk (timer_tick(0, dt)) { spawn_wave(); timer_reset(0); }
f frac = timer_fraction(0);   // 0.0 → 1.0

// Noise and Tweens
noise_seed(42);
f h    = fnoise2(wx * 0.008, wy * 0.008, 6, 2.0, 0.5);
tween_init();
i slot = tween_start(0.0, 400.0, 1.2, TW_BACK_OUT);
f val  = tween_val(slot);

// Immediate-mode UI
ui_begin(input_mouse_x(), input_mouse_y(),
         input_mouse_pressed(MouseBtn.BTN_LEFT),
         input_mouse_held(MouseBtn.BTN_LEFT));
chk (ui_button(10, 10, 80, 30, "PLAY", 1, COL_DKGRAY, COL_GRAY, COL_WHITE)) {
    start_game();
}
f vol = ui_slider(10, 50, 200, 20, volume, 0.0, 1.0, COL_DKGRAY, COL_TEAL);
ui_bar(10, 80, 140, 12, hp_frac, color_rgb(40, 10, 10), COL_RED);
```

---

## Common Pitfalls

**Single-letter type keywords are reserved.** `b` `f` `i` `s` `u` `v` `d` `l` cannot be variable names. Use `ok`, `freq`, `idx`, `msg`, `col`, `vel`, `dist`, `len` instead.

**`cnt` is `continue`, not a counter.** Use `count`, `num`, or `nk`.

**`const s` doesn't compile.** `constexpr std::string` is invalid C++. Use a zero-argument function instead.

**Functions can't see top-level variables.** They land in `main`. Put shared state in `raw{}` as `static` variables.

**`cast(i)` truncates.** `cast(i) 3.9` → `3`. Use `cast(i) round(x)` for rounding.

**Constants used inside `raw{}` must also be inside `raw{}`.** `constexpr` Eris `const` values are not visible inside C++ `raw{}` blocks. Define them as `static const int` in `raw{}` instead, or reference them from the Eris side only.

**`raw{}` names clash with Eris `const`.** `const i W = 800` emits `constexpr int32_t W`. A `raw{}` block that also defines `static const int W` in the same file is a C++ redefinition error. Rename one.

**Math names are taken.** `sin` `cos` `sqrt` `floor` `ceil` `round` `min` `max` `log` `pow` `lerp` and others are global `inline` functions. Declaring an Eris `fn` with the same name is a C++ redefinition error. Prefix yours: `game_lerp`, `my_clamp`.

**TCP packets need reassembly.** `net_recv` may return partial data. Accumulate bytes into a buffer and split on your delimiter — never assume one call equals one complete packet.

**No include guards on `add`.** Each `add` inlines the file unconditionally. Add each `.ers` file exactly once. Never `add` the stdlib or game library.

---

## Full Documentation

| Page | Contents |
|------|---------|
| [Language](language.html) | Types, operators, control flow, structs, enums, arrays, strings, `raw{}` |
| [Standard Library](stdlib.html) | Math, vectors, physics, linear algebra, time, RNG, file I/O, save data, networking |
| [Game Library](gamelib.html) | Window, draw, font, input, audio, noise, tween, tilemap, camera, particles, UI |
| [Eris Libraries](ersl.html) | `.ersl` authoring, namespaces, sharing types across files |
| [Advanced](advanced.html) | `raw{}` patterns, multi-file projects, cross-compilation, optimisation |
| [Examples](examples.html) | 23 complete programs from Hello World to SDF ray marching |
