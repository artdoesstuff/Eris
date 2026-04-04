#include "glib.hpp"

std::string getBuiltinGLibSource() {
    return R"ERIS_GLIB(
        // === window ===
        raw {
            // @eris_link X11
            #include <X11/Xlib.h>
            #include <X11/Xutil.h>
            #include <X11/keysym.h>
            #include <cstdint>
            #include <vector>
            #include <algorithm>



            struct De_Ctx {
                Display*              dpy      = nullptr;
                ::Window              win      = 0;
                GC                    gc       = 0;
                XImage*               img      = nullptr;
                std::vector<uint32_t> px;
                int  w        = 0;
                int  h        = 0;
                bool open     = false;

                int  ev_kind  = 0;
                int  ev_key   = 0;
                int  ev_mx    = 0;
                int  ev_my    = 0;
            };

            static De_Ctx de_ctx;



            static int de_map_key(KeySym ks) {
                switch (ks) {
                    case XK_Up:        return 1;
                    case XK_Down:      return 2;
                    case XK_Left:      return 3;
                    case XK_Right:     return 4;
                    case XK_w: case XK_W: return 5;
                    case XK_a: case XK_A: return 6;
                    case XK_s: case XK_S: return 7;
                    case XK_d: case XK_D: return 8;
                    case XK_space:     return 9;
                    case XK_Return:    return 10;
                    case XK_Escape:    return 11;
                    case XK_0:         return 12;
                    case XK_1:         return 13;
                    case XK_2:         return 14;
                    case XK_3:         return 15;
                    case XK_4:         return 16;
                    case XK_5:         return 17;
                    case XK_6:         return 18;
                    case XK_7:         return 19;
                    case XK_8:         return 20;
                    case XK_9:         return 21;
                    case XK_f: case XK_F: return 22;
                    case XK_r: case XK_R: return 23;
                    case XK_q: case XK_Q: return 24;
                    case XK_e: case XK_E: return 25;
                    case XK_z: case XK_Z: return 26;
                    case XK_x: case XK_X: return 27;
                    case XK_c: case XK_C: return 28;
                    case XK_Tab:       return 29;
                    case XK_BackSpace: return 30;
                    case XK_b: case XK_B: return 31;
                    case XK_g: case XK_G: return 32;
                    case XK_h: case XK_H: return 33;
                    case XK_i: case XK_I: return 34;
                    case XK_j: case XK_J: return 35;
                    case XK_k: case XK_K: return 36;
                    case XK_l: case XK_L: return 37;
                    case XK_m: case XK_M: return 38;
                    case XK_n: case XK_N: return 39;
                    case XK_o: case XK_O: return 40;
                    case XK_p: case XK_P: return 41;
                    case XK_t: case XK_T: return 42;
                    case XK_u: case XK_U: return 43;
                    case XK_v: case XK_V: return 44;
                    case XK_y: case XK_Y: return 45;
                    case XK_F1: return 46;
                    case XK_F2: return 47;
                    case XK_F3: return 48;
                    case XK_F4: return 49;
                    case XK_F5: return 50;
                    case XK_F6: return 51;
                    case XK_F7: return 52;
                    case XK_F8: return 53;
                    case XK_F9: return 54;
                    case XK_F10: return 55;
                    case XK_F11: return 56;
                    case XK_F12: return 57;
                    case XK_Shift_L: return 58;
                    case XK_Shift_R: return 59;
                    case XK_Control_L: return 60;
                    case XK_Control_R: return 61;
                    case XK_Alt_L: return 62;
                    case XK_Alt_R: return 63;
                    case XK_Super_L: return 64;
                    case XK_Super_R: return 65;
                    case XK_Caps_Lock: return 66;
                    case XK_Insert: return 67;
                    case XK_Delete: return 68;
                    case XK_Home: return 69;
                    case XK_End: return 70;
                    case XK_Prior: return 71;
                    case XK_Next: return 72;
                    case XK_Pause: return 73;
                    case XK_Print: return 74;
                    case XK_Scroll_Lock: return 75;
                    case XK_Num_Lock: return 76;
                    case XK_KP_0: return 77;
                    case XK_KP_1: return 78;
                    case XK_KP_2: return 79;
                    case XK_KP_3: return 80;
                    case XK_KP_4: return 81;
                    case XK_KP_5: return 82;
                    case XK_KP_6: return 83;
                    case XK_KP_7: return 84;
                    case XK_KP_8: return 85;
                    case XK_KP_9: return 86;
                    case XK_KP_Add: return 87;
                    case XK_KP_Subtract: return 88;
                    case XK_KP_Multiply: return 89;
                    case XK_KP_Divide: return 90;
                    case XK_KP_Decimal: return 91;
                    case XK_KP_Enter: return 92;
                    case XK_minus: case XK_underscore: return 93;
                    case XK_equal: case XK_plus: return 94;
                    case XK_bracketleft: case XK_braceleft: return 95;
                    case XK_bracketright: case XK_braceright: return 96;
                    case XK_backslash: case XK_bar: return 97;
                    case XK_semicolon: case XK_colon: return 98;
                    case XK_apostrophe: case XK_quotedbl: return 99;
                    case XK_grave: case XK_asciitilde: return 100;
                    case XK_comma: case XK_less: return 101;
                    case XK_period: case XK_greater: return 102;
                    case XK_slash: case XK_question: return 103;
                    default:           return 0;
                }
            }



            static uint32_t de_to_x11(uint32_t col) {
                uint8_t rv = (col >> 16) & 0xFF;
                uint8_t gv = (col >> 8)  & 0xFF;
                uint8_t bv =  col        & 0xFF;
                return 0xFF000000u | ((uint32_t)rv << 16) | ((uint32_t)gv << 8) | bv;
            }



            void de_win_open(int w, int h, const std::string& title) {
                de_ctx.dpy = XOpenDisplay(nullptr);
                if (!de_ctx.dpy) return;
                de_ctx.w = w;
                de_ctx.h = h;
                de_ctx.px.assign((size_t)w * h, 0xFF000000u);

                int screen = DefaultScreen(de_ctx.dpy);
                de_ctx.win = XCreateSimpleWindow(
                    de_ctx.dpy, RootWindow(de_ctx.dpy, screen),
                    0, 0, (unsigned)w, (unsigned)h, 0,
                    BlackPixel(de_ctx.dpy, screen),
                    BlackPixel(de_ctx.dpy, screen));

                XStoreName(de_ctx.dpy, de_ctx.win, title.c_str());
                XSelectInput(de_ctx.dpy, de_ctx.win,
                    ExposureMask | KeyPressMask | KeyReleaseMask |
                    ButtonPressMask | ButtonReleaseMask | PointerMotionMask);

                de_ctx.gc  = XCreateGC(de_ctx.dpy, de_ctx.win, 0, nullptr);
                de_ctx.img = XCreateImage(
                    de_ctx.dpy, DefaultVisual(de_ctx.dpy, screen),
                    (unsigned)DefaultDepth(de_ctx.dpy, screen),
                    ZPixmap, 0, (char*)de_ctx.px.data(),
                    (unsigned)w, (unsigned)h, 32, 0);


                Atom wm_del = XInternAtom(de_ctx.dpy, "WM_DELETE_WINDOW", False);
                XSetWMProtocols(de_ctx.dpy, de_ctx.win, &wm_del, 1);

                XMapWindow(de_ctx.dpy, de_ctx.win);
                XFlush(de_ctx.dpy);
                de_ctx.open = true;
            }

            void de_win_close() {
                if (!de_ctx.open) return;
                if (de_ctx.img) {
                    de_ctx.img->data = nullptr;
                    XFree(de_ctx.img);
                    de_ctx.img = nullptr;
                }
                XFreeGC(de_ctx.dpy, de_ctx.gc);
                XDestroyWindow(de_ctx.dpy, de_ctx.win);
                XCloseDisplay(de_ctx.dpy);
                de_ctx.open = false;
            }



            void de_win_present() {
                if (!de_ctx.open) return;
                XPutImage(de_ctx.dpy, de_ctx.win, de_ctx.gc,
                          de_ctx.img, 0, 0, 0, 0,
                          (unsigned)de_ctx.w, (unsigned)de_ctx.h);
                XFlush(de_ctx.dpy);
            }



            void de_win_set_pixel(int x, int y, uint32_t col) {
                if (x < 0 || x >= de_ctx.w || y < 0 || y >= de_ctx.h) return;
                de_ctx.px[(size_t)y * de_ctx.w + x] = de_to_x11(col);
            }

            void de_win_clear(uint32_t col) {
                uint32_t xc = de_to_x11(col);
                std::fill(de_ctx.px.begin(), de_ctx.px.end(), xc);
            }



            bool de_win_is_open() { return de_ctx.open;  }
            int  de_win_width()   { return de_ctx.w;      }
            int  de_win_height()  { return de_ctx.h;      }



            bool de_win_poll() {
                if (!de_ctx.open || XPending(de_ctx.dpy) == 0) {
                    de_ctx.ev_kind = 0;
                    return false;
                }
                XEvent xe;
                XNextEvent(de_ctx.dpy, &xe);
                Atom wm_del = XInternAtom(de_ctx.dpy, "WM_DELETE_WINDOW", False);
                de_ctx.ev_key = 0;
                de_ctx.ev_mx  = 0;
                de_ctx.ev_my  = 0;

                switch (xe.type) {
                    case ClientMessage:
                        if ((Atom)xe.xclient.data.l[0] == wm_del) {
                            de_ctx.ev_kind = 1;
                            de_ctx.open    = false;
                        }
                        break;
                    case KeyPress: {
                        de_ctx.ev_kind = 2;
                        de_ctx.ev_key  = de_map_key(XLookupKeysym(&xe.xkey, 0));
                        break;
                    }
                    case KeyRelease: {
                        de_ctx.ev_kind = 3;
                        de_ctx.ev_key  = de_map_key(XLookupKeysym(&xe.xkey, 0));
                        break;
                    }
                    case MotionNotify:
                        de_ctx.ev_kind = 4;
                        de_ctx.ev_mx   = xe.xmotion.x;
                        de_ctx.ev_my   = xe.xmotion.y;
                        break;
                    case ButtonPress:
                        de_ctx.ev_kind = 5;
                        de_ctx.ev_mx   = xe.xbutton.x;
                        de_ctx.ev_my   = xe.xbutton.y;
                        de_ctx.ev_key  = (int)xe.xbutton.button;
                        break;
                    case ButtonRelease:
                        de_ctx.ev_kind = 6;
                        de_ctx.ev_mx   = xe.xbutton.x;
                        de_ctx.ev_my   = xe.xbutton.y;
                        de_ctx.ev_key  = (int)xe.xbutton.button;
                        break;
                    default:
                        de_ctx.ev_kind = 0;
                        break;
                }
                return true;
            }

            int de_ev_kind() { return de_ctx.ev_kind; }
            int de_ev_key()  { return de_ctx.ev_key;  }
            int de_ev_mx()   { return de_ctx.ev_mx;   }
            int de_ev_my()   { return de_ctx.ev_my;   }
        }

        en EvKind {
            EV_NONE     = 0,
            EV_QUIT     = 1,
            EV_KEYDOWN  = 2,
            EV_KEYUP    = 3,
            EV_MOUSEMOVE = 4,
            EV_MOUSEDOWN = 5,
            EV_MOUSEUP   = 6
        };

        en Key {
            KEY_NONE      = 0,
            KEY_UP        = 1,
            KEY_DOWN      = 2,
            KEY_LEFT      = 3,
            KEY_RIGHT     = 4,
            KEY_W         = 5,
            KEY_A         = 6,
            KEY_S         = 7,
            KEY_D         = 8,
            KEY_SPACE     = 9,
            KEY_ENTER     = 10,
            KEY_ESC       = 11,
            KEY_0         = 12,
            KEY_1         = 13,
            KEY_2         = 14,
            KEY_3         = 15,
            KEY_4         = 16,
            KEY_5         = 17,
            KEY_6         = 18,
            KEY_7         = 19,
            KEY_8         = 20,
            KEY_9         = 21,
            KEY_F         = 22,
            KEY_R         = 23,
            KEY_Q         = 24,
            KEY_E         = 25,
            KEY_Z         = 26,
            KEY_X         = 27,
            KEY_C         = 28,
            KEY_TAB       = 29,
            KEY_BACKSPACE = 30,
            KEY_B = 31,
            KEY_G = 32,
            KEY_H = 33,
            KEY_I = 34,
            KEY_J = 35,
            KEY_K = 36,
            KEY_L = 37,
            KEY_M = 38,
            KEY_N = 39,
            KEY_O = 40,
            KEY_P = 41,
            KEY_T = 42,
            KEY_U = 43,
            KEY_V = 44,
            KEY_Y = 45,
            KEY_F1 = 46,
            KEY_F2 = 47,
            KEY_F3 = 48,
            KEY_F4 = 49,
            KEY_F5 = 50,
            KEY_F6 = 51,
            KEY_F7 = 52,
            KEY_F8 = 53,
            KEY_F9 = 54,
            KEY_F10 = 55,
            KEY_F11 = 56,
            KEY_F12 = 57,
            KEY_LSHIFT = 58,
            KEY_RSHIFT = 59,
            KEY_LCTRL = 60,
            KEY_RCTRL = 61,
            KEY_LALT = 62,
            KEY_RALT = 63,
            KEY_LSUPER = 64,
            KEY_RSUPER = 65,
            KEY_CAPSLOCK = 66,
            KEY_INSERT = 67,
            KEY_DELETE = 68,
            KEY_HOME = 69,
            KEY_END = 70,
            KEY_PAGEUP = 71,
            KEY_PAGEDOWN = 72,
            KEY_PAUSE = 73,
            KEY_PRINTSCR = 74,
            KEY_SCROLLLOCK = 75,
            KEY_NUMLOCK = 76,
            KEY_NP0 = 77,
            KEY_NP1 = 78,
            KEY_NP2 = 79,
            KEY_NP3 = 80,
            KEY_NP4 = 81,
            KEY_NP5 = 82,
            KEY_NP6 = 83,
            KEY_NP7 = 84,
            KEY_NP8 = 85,
            KEY_NP9 = 86,
            KEY_NP_ADD = 87,
            KEY_NP_SUB = 88,
            KEY_NP_MUL = 89,
            KEY_NP_DIV = 90,
            KEY_NP_DOT = 91,
            KEY_NP_ENTER = 92,
            KEY_MINUS = 93,
            KEY_EQUALS = 94,
            KEY_LBRACKET = 95,
            KEY_RBRACKET = 96,
            KEY_BACKSLASH = 97,
            KEY_SEMICOLON = 98,
            KEY_APOSTROPHE = 99,
            KEY_GRAVE = 100,
            KEY_COMMA = 101,
            KEY_PERIOD = 102,
            KEY_SLASH = 103
        };

        en MouseBtn {
            BTN_LEFT   = 1,
            BTN_MIDDLE = 2,
            BTN_RIGHT  = 3
        };

        fn u color_rgb(i rv, i gv, i bv) {
            ret cast(u) ((rv shl 16) bor (gv shl 8) bor bv);
        }

        fn i color_r(u col) { ret cast(i) ((col shr 16) bnd 255); }
        fn i color_g(u col) { ret cast(i) ((col shr 8)  bnd 255); }
        fn i color_b(u col) { ret cast(i) ( col          bnd 255); }

        fn u color_lerp(u a, u other, f t) {
            i rv = color_r(a) + cast(i) (cast(f) (color_r(other) - color_r(a)) * t);
            i gv = color_g(a) + cast(i) (cast(f) (color_g(other) - color_g(a)) * t);
            i bv = color_b(a) + cast(i) (cast(f) (color_b(other) - color_b(a)) * t);
            ret color_rgb(rv, gv, bv);
        }

        fn u color_darken(u col, f t) {
            i rv = cast(i) (cast(f) color_r(col) * (1.0 - t));
            i gv = cast(i) (cast(f) color_g(col) * (1.0 - t));
            i bv = cast(i) (cast(f) color_b(col) * (1.0 - t));
            ret color_rgb(rv, gv, bv);
        }

        fn u color_lighten(u col, f t) {
            i rv = color_r(col) + cast(i) (cast(f) (255 - color_r(col)) * t);
            i gv = color_g(col) + cast(i) (cast(f) (255 - color_g(col)) * t);
            i bv = color_b(col) + cast(i) (cast(f) (255 - color_b(col)) * t);
            ret color_rgb(rv, gv, bv);
        }

        fn u color_invert(u col) {
            ret color_rgb(255 - color_r(col), 255 - color_g(col), 255 - color_b(col));
        }

        fn u color_gray(i lum) {
            ret color_rgb(lum, lum, lum);
        }

        const u COL_BLACK    = 0;
        const u COL_WHITE    = 16777215;
        const u COL_RED      = 16711680;
        const u COL_GREEN    = 65280;
        const u COL_BLUE     = 255;
        const u COL_YELLOW   = 16776960;
        const u COL_CYAN     = 65535;
        const u COL_MAGENTA  = 16711935;
        const u COL_ORANGE   = 16744192;
        const u COL_PURPLE   = 8388736;
        const u COL_PINK     = 16761035;
        const u COL_GRAY     = 8421504;
        const u COL_DKGRAY   = 4210752;
        const u COL_LTGRAY   = 12632256;
        const u COL_DKRED    = 8388608;
        const u COL_DKGREEN  = 32768;
        const u COL_DKBLUE   = 128;
        const u COL_SKY      = 5599615;
        const u COL_TEAL     = 32896;
        const u COL_BROWN    = 10824234;
        const u COL_CREAM    = 16775920;

        fn v win_open(i w, i h, s title) {
            de_win_open(w, h, title);
        }

        fn v win_close() {
            de_win_close();
        }

        fn v win_present() {
            de_win_present();
        }

        fn b win_is_open()  { ret de_win_is_open(); }
        fn i win_width()    { ret de_win_width();   }
        fn i win_height()   { ret de_win_height();  }

        fn v win_set_pixel(i x, i y, u col) {
            de_win_set_pixel(x, y, col);
        }

        fn v win_clear(u col) {
            de_win_clear(col);
        }

        fn b win_poll()     { ret de_win_poll();  }
        fn i win_ev_kind()  { ret de_ev_kind();   }
        fn i win_ev_key()   { ret de_ev_key();    }
        fn i win_ev_mx()    { ret de_ev_mx();     }
        fn i win_ev_my()    { ret de_ev_my();     }

        // === draw ===
        fn v draw_clear(u col) {
            win_clear(col);
        }

        fn v draw_pixel(i x, i y, u col) {
            win_set_pixel(x, y, col);
        }

        fn v draw_hline(i x0, i x1, i y, u col) {
            chk(y < 0 or y >= win_height()) { ret; }
            i lx = x0;
            i rx = x1;
            chk(lx > rx) { i tmp = lx; lx = rx; rx = tmp; }
            chk(lx < 0)  { lx = 0; }
            i mxw = win_width() - 1;
            chk(rx > mxw) { rx = mxw; }
            i xv = lx;
            lp(xv <= rx) {
                win_set_pixel(xv, y, col);
                xv = xv + 1;
            }
        }

        fn v draw_vline(i x, i y0, i y1, u col) {
            chk(x < 0 or x >= win_width()) { ret; }
            i ty = y0;
            i by = y1;
            chk(ty > by) { i tmp = ty; ty = by; by = tmp; }
            chk(ty < 0)  { ty = 0; }
            i mxh = win_height() - 1;
            chk(by > mxh) { by = mxh; }
            i yv = ty;
            lp(yv <= by) {
                win_set_pixel(x, yv, col);
                yv = yv + 1;
            }
        }

        fn v draw_line(i x0, i y0, i x1, i y1, u col) {
            i dx = x1 - x0;
            chk(dx < 0) { dx = 0 - dx; }
            i dy = y1 - y0;
            chk(dy < 0) { dy = 0 - dy; }

            i sx = 1;
            chk(x0 > x1) { sx = -1; }
            i sy = 1;
            chk(y0 > y1) { sy = -1; }

            i err   = dx - dy;
            i xv    = x0;
            i yv    = y0;
            i going = 1;

            lp(going eq 1) {
                win_set_pixel(xv, yv, col);
                chk(xv eq x1 and yv eq y1) {
                    going = 0;
                } el {
                    i e2 = err * 2;
                    chk(e2 > 0 - dy) { err = err - dy; xv = xv + sx; }
                    chk(e2 < dx)     { err = err + dx; yv = yv + sy; }
                }
            }
        }

        fn v draw_line_thick(i x0, i y0, i x1, i y1, i wt, u col) {
            i half = wt / 2;
            i k = 0 - half;
            lp(k <= half) {
                i adx = x1 - x0;
                i ady = y1 - y0;
                chk(adx < 0) { adx = 0 - adx; }
                chk(ady < 0) { ady = 0 - ady; }
                chk(adx >= ady) {
                    draw_line(x0, y0 + k, x1, y1 + k, col);
                } el {
                    draw_line(x0 + k, y0, x1 + k, y1, col);
                }
                k = k + 1;
            }
        }

        fn v draw_rect(i x, i y, i w, i h, u col) {
            draw_hline(x,         x + w - 1, y,         col);
            draw_hline(x,         x + w - 1, y + h - 1, col);
            draw_vline(x,         y + 1,     y + h - 2, col);
            draw_vline(x + w - 1, y + 1,     y + h - 2, col);
        }

        fn v draw_rect_fill(i x, i y, i w, i h, u col) {
            i yv = y;
            lp(yv < y + h) {
                draw_hline(x, x + w - 1, yv, col);
                yv = yv + 1;
            }
        }

        fn v draw_rect_thick(i x, i y, i w, i h, i t, u col) {
            i k = 0;
            lp(k < t) {
                draw_rect(x + k, y + k, w - k * 2, h - k * 2, col);
                k = k + 1;
            }
        }

        fn v draw_rect_grad_h(i x, i y, i w, i h, u a, u other) {
            i xv = x;
            lp(xv < x + w) {
                f t = cast(f) (xv - x) / cast(f) w;
                u col = color_lerp(a, other, t);
                draw_vline(xv, y, y + h - 1, col);
                xv = xv + 1;
            }
        }

        fn v draw_rect_grad_v(i x, i y, i w, i h, u a, u other) {
            i yv = y;
            lp(yv < y + h) {
                f t = cast(f) (yv - y) / cast(f) h;
                u col = color_lerp(a, other, t);
                draw_hline(x, x + w - 1, yv, col);
                yv = yv + 1;
            }
        }

        fn v draw_circle_pts(i cx, i cy, i px, i py, u col) {
            win_set_pixel(cx + px, cy + py, col);
            win_set_pixel(cx - px, cy + py, col);
            win_set_pixel(cx + px, cy - py, col);
            win_set_pixel(cx - px, cy - py, col);
            win_set_pixel(cx + py, cy + px, col);
            win_set_pixel(cx - py, cy + px, col);
            win_set_pixel(cx + py, cy - px, col);
            win_set_pixel(cx - py, cy - px, col);
        }

        fn v draw_circle(i cx, i cy, i r, u col) {
            i xv = 0;
            i yv = r;
            i dv = 3 - 2 * r;
            draw_circle_pts(cx, cy, xv, yv, col);
            lp(yv >= xv) {
                xv = xv + 1;
                chk(dv > 0) {
                    yv = yv - 1;
                    dv = dv + 4 * (xv - yv) + 10;
                } el {
                    dv = dv + 4 * xv + 6;
                }
                draw_circle_pts(cx, cy, xv, yv, col);
            }
        }

        fn v draw_circle_spans(i cx, i cy, i px, i py, u col) {
            draw_hline(cx - px, cx + px, cy + py, col);
            draw_hline(cx - px, cx + px, cy - py, col);
            draw_hline(cx - py, cx + py, cy + px, col);
            draw_hline(cx - py, cx + py, cy - px, col);
        }

        fn v draw_circle_fill(i cx, i cy, i r, u col) {
            i xv = 0;
            i yv = r;
            i dv = 3 - 2 * r;
            draw_circle_spans(cx, cy, xv, yv, col);
            lp(yv >= xv) {
                xv = xv + 1;
                chk(dv > 0) {
                    yv = yv - 1;
                    dv = dv + 4 * (xv - yv) + 10;
                } el {
                    dv = dv + 4 * xv + 6;
                }
                draw_circle_spans(cx, cy, xv, yv, col);
            }
        }

        fn v draw_ellipse(i cx, i cy, i rx, i ry, u col) {
            i xv  = 0;
            i yv  = ry;
            i rx2 = rx * rx;
            i ry2 = ry * ry;
            i d1  = ry2 - rx2 * ry + rx2 / 4;
            i dx  = 0;
            i dy  = 2 * rx2 * yv;

            lp(dx < dy) {
                win_set_pixel(cx + xv, cy + yv, col);
                win_set_pixel(cx - xv, cy + yv, col);
                win_set_pixel(cx + xv, cy - yv, col);
                win_set_pixel(cx - xv, cy - yv, col);
                xv = xv + 1;
                dx = dx + 2 * ry2;
                chk(d1 < 0) {
                    d1 = d1 + dx + ry2;
                } el {
                    yv = yv - 1;
                    dy = dy - 2 * rx2;
                    d1 = d1 + dx - dy + ry2;
                }
            }

            i d2 = ry2 * xv * xv + rx2 * (yv - 1) * (yv - 1) - rx2 * ry2;
            lp(yv >= 0) {
                win_set_pixel(cx + xv, cy + yv, col);
                win_set_pixel(cx - xv, cy + yv, col);
                win_set_pixel(cx + xv, cy - yv, col);
                win_set_pixel(cx - xv, cy - yv, col);
                yv = yv - 1;
                dy = dy - 2 * rx2;
                chk(d2 > 0) {
                    d2 = d2 - dy + rx2;
                } el {
                    xv = xv + 1;
                    dx = dx + 2 * ry2;
                    d2 = d2 + dx - dy + rx2;
                }
            }
        }

        fn v draw_ellipse_fill(i cx, i cy, i rx, i ry, u col) {
            i xv  = 0;
            i yv  = ry;
            i rx2 = rx * rx;
            i ry2 = ry * ry;
            i d1  = ry2 - rx2 * ry + rx2 / 4;
            i dx  = 0;
            i dy  = 2 * rx2 * yv;

            lp(dx < dy) {
                draw_hline(cx - xv, cx + xv, cy + yv, col);
                draw_hline(cx - xv, cx + xv, cy - yv, col);
                xv = xv + 1;
                dx = dx + 2 * ry2;
                chk(d1 < 0) {
                    d1 = d1 + dx + ry2;
                } el {
                    yv = yv - 1;
                    dy = dy - 2 * rx2;
                    d1 = d1 + dx - dy + ry2;
                }
            }

            i d2 = ry2 * xv * xv + rx2 * (yv - 1) * (yv - 1) - rx2 * ry2;
            lp(yv >= 0) {
                draw_hline(cx - xv, cx + xv, cy + yv, col);
                draw_hline(cx - xv, cx + xv, cy - yv, col);
                yv = yv - 1;
                dy = dy - 2 * rx2;
                chk(d2 > 0) {
                    d2 = d2 - dy + rx2;
                } el {
                    xv = xv + 1;
                    dx = dx + 2 * ry2;
                    d2 = d2 + dx - dy + rx2;
                }
            }
        }

        fn v draw_rect_round(i x, i y, i w, i h, i r, u col) {

            draw_hline(x + r, x + w - r - 1, y,         col);
            draw_hline(x + r, x + w - r - 1, y + h - 1, col);
            draw_vline(x,         y + r, y + h - r - 1, col);
            draw_vline(x + w - 1, y + r, y + h - r - 1, col);

            i xv = 0;
            i yv = r;
            i dv = 3 - 2 * r;
            lp(yv >= xv) {
                win_set_pixel(x + w - r + xv, y + r     - yv, col);
                win_set_pixel(x + r     - xv, y + r     - yv, col);
                win_set_pixel(x + w - r + xv, y + h - r + yv, col);
                win_set_pixel(x + r     - xv, y + h - r + yv, col);
                win_set_pixel(x + w - r + yv, y + r     - xv, col);
                win_set_pixel(x + r     - yv, y + r     - xv, col);
                win_set_pixel(x + w - r + yv, y + h - r + xv, col);
                win_set_pixel(x + r     - yv, y + h - r + xv, col);
                xv = xv + 1;
                chk(dv > 0) {
                    yv = yv - 1;
                    dv = dv + 4 * (xv - yv) + 10;
                } el {
                    dv = dv + 4 * xv + 6;
                }
            }
        }

        fn v draw_rect_round_fill(i x, i y, i w, i h, i r, u col) {

            draw_rect_fill(x, y + r, w, h - r * 2, col);

            draw_hline(x + r, x + w - r - 1, y,         col);
            draw_hline(x + r, x + w - r - 1, y + h - 1, col);

            draw_circle_fill(x + r,         y + r,         r, col);
            draw_circle_fill(x + w - r - 1, y + r,         r, col);
            draw_circle_fill(x + r,         y + h - r - 1, r, col);
            draw_circle_fill(x + w - r - 1, y + h - r - 1, r, col);

            draw_rect_fill(x + r, y,         w - r * 2, r, col);
            draw_rect_fill(x + r, y + h - r, w - r * 2, r, col);
        }

        fn v draw_vsort(i& ax, i& ay, i& bx, i& by) {
            chk(ay > by) {
                i tmp = ax; ax = bx; bx = tmp;
                tmp = ay; ay = by; by = tmp;
            }
        }

        fn v draw_tri(i x0, i y0, i x1, i y1, i x2, i y2, u col) {
            draw_line(x0, y0, x1, y1, col);
            draw_line(x1, y1, x2, y2, col);
            draw_line(x2, y2, x0, y0, col);
        }

        fn v draw_tri_fill(i x0, i y0, i x1, i y1, i x2, i y2, u col) {

            draw_vsort(x0, y0, x1, y1);
            draw_vsort(x0, y0, x2, y2);
            draw_vsort(x1, y1, x2, y2);

            i dy02 = y2 - y0;
            chk(dy02 eq 0) { ret; }
            i dy01 = y1 - y0;
            i dy12 = y2 - y1;

            i yv = y0;
            lp(yv <= y2) {

                i rx = x0 + (x2 - x0) * (yv - y0) / dy02;
                i lx = rx;


                chk(yv <= y1 and dy01 > 0) {
                    lx = x0 + (x1 - x0) * (yv - y0) / dy01;
                } el chk(dy12 > 0) {
                    lx = x1 + (x2 - x1) * (yv - y1) / dy12;
                } el {
                    lx = x1;
                }

                chk(lx > rx) { i tmp = lx; lx = rx; rx = tmp; }
                draw_hline(lx, rx, yv, col);
                yv = yv + 1;
            }
        }

        fn v draw_blit(u[] px, i pw, i sx, i sy, i sw, i sh, i dx, i dy) {
            i row = 0;
            lp(row < sh) {
                i col = 0;
                lp(col < sw) {
                    u pxcol = px[(sy + row) * pw + (sx + col)];
                    win_set_pixel(dx + col, dy + row, pxcol);
                    col = col + 1;
                }
                row = row + 1;
            }
        }

        fn v draw_blit_key(u[] px, i pw, i sx, i sy, i sw, i sh, i dx, i dy, u key) {
            i row = 0;
            lp(row < sh) {
                i col = 0;
                lp(col < sw) {
                    u pxcol = px[(sy + row) * pw + (sx + col)];
                    chk(pxcol neq key) {
                        win_set_pixel(dx + col, dy + row, pxcol);
                    }
                    col = col + 1;
                }
                row = row + 1;
            }
        }

        // === font ===
        raw {
            // @eris_cflag -I/usr/include/freetype2
            // @eris_link freetype
            #include <cstdio>
            #include <cstring>
            #include <cmath>
            #include <cstdint>
            #include <vector>
            #include <ft2build.h>
            #include FT_FREETYPE_H

            static int de_font_mode = 0;

            struct DeFontBmp {
                int glyph_w=0,glyph_h=0,atlas_w=0,atlas_h=0;
                std::vector<uint8_t> pixels;
            };
            static DeFontBmp de_bmp;

            static bool de_font_load_bmp(const std::string& path,int glyph_w,int glyph_h){
                FILE* f=fopen(path.c_str(),"rb");
                if(!f) return false;
                uint8_t hdr[54];
                if(fread(hdr,1,54,f)<54){fclose(f);return false;}
                if(hdr[0]!='B'||hdr[1]!='M'){fclose(f);return false;}
                uint32_t data_off=*(uint32_t*)(hdr+10);
                int32_t img_w=*(int32_t*)(hdr+18),img_h=*(int32_t*)(hdr+22);
                uint16_t bpp=*(uint16_t*)(hdr+28);
                uint32_t cmp=*(uint32_t*)(hdr+30);
                if(cmp!=0||bpp!=24){fclose(f);return false;}
                bool top_down=img_h<0;
                if(img_h<0) img_h=-img_h;
                int stride=((img_w*3+3)/4)*4;
                std::vector<uint8_t> bmp_data((size_t)stride*img_h);
                fseek(f,data_off,SEEK_SET);
                fread(bmp_data.data(),1,bmp_data.size(),f);
                fclose(f);
                de_bmp.glyph_w=glyph_w;de_bmp.glyph_h=glyph_h;
                de_bmp.atlas_w=img_w;de_bmp.atlas_h=img_h;
                de_bmp.pixels.resize((size_t)img_w*img_h);
                for(int y=0;y<img_h;y++){
                    int sy=top_down?y:(img_h-1-y);
                    for(int x=0;x<img_w;x++){
                        uint8_t b=bmp_data[(size_t)sy*stride+x*3+0];
                        uint8_t g=bmp_data[(size_t)sy*stride+x*3+1];
                        uint8_t r=bmp_data[(size_t)sy*stride+x*3+2];
                        de_bmp.pixels[(size_t)y*img_w+x]=(r>127||g>127||b>127)?1:0;
                    }
                }
                de_font_mode=1;
                return true;
            }

            static int de_font_row_bmp(int ch,int r){
                if(de_font_mode!=1) return -1;
                int idx=ch-32;
                if(idx<0||idx>=96) return -1;
                int gc=idx%16,gr=idx/16;
                int py=gr*de_bmp.glyph_h+r;
                if(py>=de_bmp.atlas_h) return 0;
                int px0=gc*de_bmp.glyph_w,mask=0;
                int w=de_bmp.glyph_w<5?de_bmp.glyph_w:5;
                for(int px=0;px<w;px++){
                    int ax=px0+px;
                    if(ax>=de_bmp.atlas_w) break;
                    if(de_bmp.pixels[(size_t)py*de_bmp.atlas_w+ax]) mask|=(1<<(4-px));
                }
                return mask;
            }

            int de_font_row_custom(int ch,int r){
                if(de_font_mode==1) return de_font_row_bmp(ch,r);
                return -1;
            }

            static int32_t de_bmp_draw_char(int32_t x,int32_t y,int32_t ch,int32_t sc,uint32_t col){
                int idx=ch-32;
                if(idx<0||idx>=96) return x+(de_bmp.glyph_w+1)*sc;
                int gc=idx%16,gr=idx/16;
                int px0=gc*de_bmp.glyph_w,py0=gr*de_bmp.glyph_h;
                for(int py=0;py<de_bmp.glyph_h;py++){
                    int ay=py0+py;
                    if(ay>=de_bmp.atlas_h) break;
                    for(int px=0;px<de_bmp.glyph_w;px++){
                        int ax=px0+px;
                        if(ax>=de_bmp.atlas_w) break;
                        if(!de_bmp.pixels[(size_t)ay*de_bmp.atlas_w+ax]) continue;
                        int dx=x+px*sc,dy=y+py*sc;
                        if(sc<=1) de_win_set_pixel(dx,dy,col);
                        else for(int sy=0;sy<sc;sy++) for(int sx=0;sx<sc;sx++) de_win_set_pixel(dx+sx,dy+sy,col);
                    }
                }
                return x+(de_bmp.glyph_w+1)*sc;
            }

            struct DeTTFGlyph {
                std::vector<uint8_t> bitmap;
                int width=0,rows=0,bearing_x=0,bearing_y=0,advance=0;
                bool valid=false;
            };
            static FT_Library  de_ft_lib=nullptr;
            static FT_Face     de_ft_face=nullptr;
            static DeTTFGlyph  de_ttf_glyphs[96];
            static int         de_ttf_ascender=16,de_ttf_line_h=20,de_ttf_avg_adv=10;

            static bool de_font_load_ttf_impl(const std::string& path,int size_px){
                if(!de_ft_lib && FT_Init_FreeType(&de_ft_lib)!=0) return false;
                if(de_ft_face){FT_Done_Face(de_ft_face);de_ft_face=nullptr;}
                if(FT_New_Face(de_ft_lib,path.c_str(),0,&de_ft_face)!=0) return false;
                if(FT_Set_Pixel_Sizes(de_ft_face,0,(FT_UInt)size_px)!=0){
                    FT_Done_Face(de_ft_face);de_ft_face=nullptr;return false;
                }
                de_ttf_ascender=(int)(de_ft_face->size->metrics.ascender>>6);
                de_ttf_line_h  =(int)(de_ft_face->size->metrics.height>>6);
                if(de_ttf_line_h<=0) de_ttf_line_h=size_px+size_px/4;
                int total_adv=0,adv_count=0;
                for(int ch=32;ch<128;ch++){
                    DeTTFGlyph& g=de_ttf_glyphs[ch-32];
                    g.valid=false; g.bitmap.clear();
                    FT_UInt gidx=FT_Get_Char_Index(de_ft_face,(FT_ULong)ch);
                    if(FT_Load_Glyph(de_ft_face,gidx,FT_LOAD_RENDER)!=0) continue;
                    FT_GlyphSlot slot=de_ft_face->glyph;
                    g.width=slot->bitmap.width; g.rows=slot->bitmap.rows;
                    g.bearing_x=slot->bitmap_left; g.bearing_y=slot->bitmap_top;
                    g.advance=(int)(slot->advance.x>>6); g.valid=true;
                    if(g.width>0&&g.rows>0){
                        g.bitmap.resize((size_t)g.width*g.rows);
                        memcpy(g.bitmap.data(),slot->bitmap.buffer,(size_t)g.width*g.rows);
                    }
                    total_adv+=g.advance; adv_count++;
                }
                de_ttf_avg_adv=adv_count>0?total_adv/adv_count:size_px/2;
                de_font_mode=2;
                return true;
            }

            static int32_t de_ttf_draw_char(int32_t pen_x,int32_t baseline_y,int32_t ch,int32_t sc,uint32_t col){
                int idx=ch-32;
                if(idx<0||idx>=96) return pen_x+de_ttf_avg_adv*sc;
                const DeTTFGlyph& g=de_ttf_glyphs[idx];
                if(!g.valid) return pen_x+g.advance*sc;
                int dst_x=pen_x+g.bearing_x*sc, dst_y=baseline_y-g.bearing_y*sc;
                for(int row=0;row<g.rows;row++){
                    for(int col2=0;col2<g.width;col2++){
                        uint8_t alpha=g.bitmap[(size_t)row*g.width+col2];
                        if(alpha<32) continue;
                        uint8_t fr=(uint8_t)(((col>>16)&0xFF)*alpha/255);
                        uint8_t fg=(uint8_t)(((col>>8)&0xFF)*alpha/255);
                        uint8_t fb=(uint8_t)((col&0xFF)*alpha/255);
                        uint32_t blended=((uint32_t)fr<<16)|((uint32_t)fg<<8)|fb;
                        int px=dst_x+col2*sc, py=dst_y+row*sc;
                        if(sc<=1) de_win_set_pixel(px,py,blended);
                        else for(int sy=0;sy<sc;sy++) for(int sx=0;sx<sc;sx++) de_win_set_pixel(px+sx,py+sy,blended);
                    }
                }
                return pen_x+g.advance*sc;
            }

            bool de_font_load_bmp_pub(const std::string& path,int glyph_w,int glyph_h){ return de_font_load_bmp(path,glyph_w,glyph_h); }
            bool de_font_load_ttf_pub(const std::string& path,int size_px)             { return de_font_load_ttf_impl(path,size_px); }
            void de_font_unload(){
                if(de_ft_face){FT_Done_Face(de_ft_face);de_ft_face=nullptr;}
                de_bmp.pixels.clear(); de_font_mode=0;
            }
            bool    de_font_is_loaded()   { return de_font_mode!=0; }
            int32_t de_font_draw_char(int32_t x,int32_t y,int32_t ch,int32_t sc,uint32_t col){
                if(de_font_mode==1) return de_bmp_draw_char(x,y,ch,sc,col);
                if(de_font_mode==2) return de_ttf_draw_char(x,y,ch,sc,col);
                return x;
            }
            int32_t de_font_char_w(int32_t sc){
                if(de_font_mode==1) return (de_bmp.glyph_w+1)*sc;
                if(de_font_mode==2) return de_ttf_avg_adv*sc;
                return 6*sc;
            }
            int32_t de_font_char_h(int32_t sc){
                if(de_font_mode==1) return de_bmp.glyph_h*sc;
                if(de_font_mode==2) return de_ttf_line_h*sc;
                return 7*sc;
            }
            int32_t de_font_ascender(int32_t sc){
                if(de_font_mode==2) return de_ttf_ascender*sc;
                return de_font_char_h(sc);
            }
        }

        fn b font_load_bmp(s path, i glyph_w, i glyph_h) { ret de_font_load_bmp_pub(path, glyph_w, glyph_h); }
        fn b font_load_ttf(s path, i size_px)             { ret de_font_load_ttf_pub(path, size_px); }
        fn v font_unload()       { de_font_unload(); }
        fn b font_is_loaded()    { ret de_font_is_loaded(); }
        fn i font_char_w(i sc)   { ret de_font_char_w(sc); }
        fn i font_char_h(i sc)   { ret de_font_char_h(sc); }
        fn i font_ascender(i sc) { ret de_font_ascender(sc); }

        fn i font_row(i c, i r) {
            i custom_row = de_font_row_custom(c, r);
            chk(custom_row gte 0) { ret custom_row; }
            chk(c eq 32) {
                ret 0; }
            chk(c eq 33) {
                i[7] rows; rows[0]=4; rows[1]=4; rows[2]=4; rows[3]=4;
                rows[4]=4; rows[5]=0; rows[6]=4; ret rows[r]; }
            chk(c eq 34) {
                i[7] rows; rows[0]=10; rows[1]=10; rows[2]=0; rows[3]=0;
                rows[4]=0; rows[5]=0; rows[6]=0; ret rows[r]; }
            chk(c eq 35) {
                i[7] rows; rows[0]=10; rows[1]=31; rows[2]=10; rows[3]=31;
                rows[4]=10; rows[5]=0; rows[6]=0; ret rows[r]; }
            chk(c eq 37) {
                i[7] rows; rows[0]=17; rows[1]=2; rows[2]=4; rows[3]=8;
                rows[4]=17; rows[5]=0; rows[6]=0; ret rows[r]; }
            chk(c eq 39) {
                i[7] rows; rows[0]=4; rows[1]=4; rows[2]=0; rows[3]=0;
                rows[4]=0; rows[5]=0; rows[6]=0; ret rows[r]; }
            chk(c eq 40) {
                i[7] rows; rows[0]=2; rows[1]=4; rows[2]=8; rows[3]=8;
                rows[4]=8; rows[5]=4; rows[6]=2; ret rows[r]; }
            chk(c eq 41) {
                i[7] rows; rows[0]=8; rows[1]=4; rows[2]=2; rows[3]=2;
                rows[4]=2; rows[5]=4; rows[6]=8; ret rows[r]; }
            chk(c eq 42) {
                i[7] rows; rows[0]=0; rows[1]=21; rows[2]=14; rows[3]=31;
                rows[4]=14; rows[5]=21; rows[6]=0; ret rows[r]; }
            chk(c eq 43) {
                i[7] rows; rows[0]=0; rows[1]=4; rows[2]=4; rows[3]=31;
                rows[4]=4; rows[5]=4; rows[6]=0; ret rows[r]; }
            chk(c eq 44) {
                i[7] rows; rows[0]=0; rows[1]=0; rows[2]=0; rows[3]=0;
                rows[4]=4; rows[5]=4; rows[6]=8; ret rows[r]; }
            chk(c eq 45) {
                i[7] rows; rows[0]=0; rows[1]=0; rows[2]=0; rows[3]=31;
                rows[4]=0; rows[5]=0; rows[6]=0; ret rows[r]; }
            chk(c eq 46) {
                i[7] rows; rows[0]=0; rows[1]=0; rows[2]=0; rows[3]=0;
                rows[4]=0; rows[5]=0; rows[6]=4; ret rows[r]; }
            chk(c eq 47) {
                i[7] rows; rows[0]=1; rows[1]=2; rows[2]=2; rows[3]=4;
                rows[4]=8; rows[5]=8; rows[6]=16; ret rows[r]; }
            chk(c eq 48) {
                i[7] rows; rows[0]=14; rows[1]=17; rows[2]=19; rows[3]=21;
                rows[4]=25; rows[5]=17; rows[6]=14; ret rows[r]; }
            chk(c eq 49) {
                i[7] rows; rows[0]=4; rows[1]=12; rows[2]=4; rows[3]=4;
                rows[4]=4; rows[5]=4; rows[6]=14; ret rows[r]; }
            chk(c eq 50) {
                i[7] rows; rows[0]=14; rows[1]=17; rows[2]=1; rows[3]=6;
                rows[4]=8; rows[5]=16; rows[6]=31; ret rows[r]; }
            chk(c eq 51) {
                i[7] rows; rows[0]=31; rows[1]=1; rows[2]=2; rows[3]=6;
                rows[4]=1; rows[5]=17; rows[6]=14; ret rows[r]; }
            chk(c eq 52) {
                i[7] rows; rows[0]=2; rows[1]=6; rows[2]=10; rows[3]=18;
                rows[4]=31; rows[5]=2; rows[6]=2; ret rows[r]; }
            chk(c eq 53) {
                i[7] rows; rows[0]=31; rows[1]=16; rows[2]=30; rows[3]=1;
                rows[4]=1; rows[5]=17; rows[6]=14; ret rows[r]; }
            chk(c eq 54) {
                i[7] rows; rows[0]=6; rows[1]=8; rows[2]=16; rows[3]=30;
                rows[4]=17; rows[5]=17; rows[6]=14; ret rows[r]; }
            chk(c eq 55) {
                i[7] rows; rows[0]=31; rows[1]=1; rows[2]=2; rows[3]=4;
                rows[4]=8; rows[5]=8; rows[6]=8; ret rows[r]; }
            chk(c eq 56) {
                i[7] rows; rows[0]=14; rows[1]=17; rows[2]=17; rows[3]=14;
                rows[4]=17; rows[5]=17; rows[6]=14; ret rows[r]; }
            chk(c eq 57) {
                i[7] rows; rows[0]=14; rows[1]=17; rows[2]=17; rows[3]=15;
                rows[4]=1; rows[5]=2; rows[6]=12; ret rows[r]; }
            chk(c eq 58) {
                i[7] rows; rows[0]=0; rows[1]=4; rows[2]=0; rows[3]=0;
                rows[4]=0; rows[5]=4; rows[6]=0; ret rows[r]; }
            chk(c eq 59) {
                i[7] rows; rows[0]=0; rows[1]=4; rows[2]=0; rows[3]=0;
                rows[4]=4; rows[5]=4; rows[6]=8; ret rows[r]; }
            chk(c eq 60) {
                i[7] rows; rows[0]=2; rows[1]=4; rows[2]=8; rows[3]=16;
                rows[4]=8; rows[5]=4; rows[6]=2; ret rows[r]; }
            chk(c eq 61) {
                i[7] rows; rows[0]=0; rows[1]=0; rows[2]=31; rows[3]=0;
                rows[4]=31; rows[5]=0; rows[6]=0; ret rows[r]; }
            chk(c eq 62) {
                i[7] rows; rows[0]=8; rows[1]=4; rows[2]=2; rows[3]=1;
                rows[4]=2; rows[5]=4; rows[6]=8; ret rows[r]; }
            chk(c eq 63) {
                i[7] rows; rows[0]=14; rows[1]=17; rows[2]=1; rows[3]=6;
                rows[4]=4; rows[5]=0; rows[6]=4; ret rows[r]; }
            chk(c eq 64) {
                i[7] rows; rows[0]=14; rows[1]=17; rows[2]=23; rows[3]=21;
                rows[4]=23; rows[5]=16; rows[6]=14; ret rows[r]; }
            chk(c eq 65) {
                i[7] rows; rows[0]=4; rows[1]=10; rows[2]=17; rows[3]=31;
                rows[4]=17; rows[5]=17; rows[6]=17; ret rows[r]; }
            chk(c eq 66) {
                i[7] rows; rows[0]=30; rows[1]=17; rows[2]=17; rows[3]=30;
                rows[4]=17; rows[5]=17; rows[6]=30; ret rows[r]; }
            chk(c eq 67) {
                i[7] rows; rows[0]=14; rows[1]=17; rows[2]=16; rows[3]=16;
                rows[4]=16; rows[5]=17; rows[6]=14; ret rows[r]; }
            chk(c eq 68) {
                i[7] rows; rows[0]=28; rows[1]=18; rows[2]=17; rows[3]=17;
                rows[4]=17; rows[5]=18; rows[6]=28; ret rows[r]; }
            chk(c eq 69) {
                i[7] rows; rows[0]=31; rows[1]=16; rows[2]=16; rows[3]=30;
                rows[4]=16; rows[5]=16; rows[6]=31; ret rows[r]; }
            chk(c eq 70) {
                i[7] rows; rows[0]=31; rows[1]=16; rows[2]=16; rows[3]=30;
                rows[4]=16; rows[5]=16; rows[6]=16; ret rows[r]; }
            chk(c eq 71) {
                i[7] rows; rows[0]=14; rows[1]=17; rows[2]=16; rows[3]=23;
                rows[4]=17; rows[5]=17; rows[6]=14; ret rows[r]; }
            chk(c eq 72) {
                i[7] rows; rows[0]=17; rows[1]=17; rows[2]=17; rows[3]=31;
                rows[4]=17; rows[5]=17; rows[6]=17; ret rows[r]; }
            chk(c eq 73) {
                i[7] rows; rows[0]=14; rows[1]=4; rows[2]=4; rows[3]=4;
                rows[4]=4; rows[5]=4; rows[6]=14; ret rows[r]; }
            chk(c eq 74) {
                i[7] rows; rows[0]=7; rows[1]=2; rows[2]=2; rows[3]=2;
                rows[4]=2; rows[5]=18; rows[6]=12; ret rows[r]; }
            chk(c eq 75) {
                i[7] rows; rows[0]=17; rows[1]=18; rows[2]=20; rows[3]=24;
                rows[4]=20; rows[5]=18; rows[6]=17; ret rows[r]; }
            chk(c eq 76) {
                i[7] rows; rows[0]=16; rows[1]=16; rows[2]=16; rows[3]=16;
                rows[4]=16; rows[5]=16; rows[6]=31; ret rows[r]; }
            chk(c eq 77) {
                i[7] rows; rows[0]=17; rows[1]=27; rows[2]=21; rows[3]=21;
                rows[4]=17; rows[5]=17; rows[6]=17; ret rows[r]; }
            chk(c eq 78) {
                i[7] rows; rows[0]=17; rows[1]=25; rows[2]=25; rows[3]=21;
                rows[4]=19; rows[5]=19; rows[6]=17; ret rows[r]; }
            chk(c eq 79) {
                i[7] rows; rows[0]=14; rows[1]=17; rows[2]=17; rows[3]=17;
                rows[4]=17; rows[5]=17; rows[6]=14; ret rows[r]; }
            chk(c eq 80) {
                i[7] rows; rows[0]=30; rows[1]=17; rows[2]=17; rows[3]=30;
                rows[4]=16; rows[5]=16; rows[6]=16; ret rows[r]; }
            chk(c eq 81) {
                i[7] rows; rows[0]=14; rows[1]=17; rows[2]=17; rows[3]=17;
                rows[4]=21; rows[5]=18; rows[6]=13; ret rows[r]; }
            chk(c eq 82) {
                i[7] rows; rows[0]=30; rows[1]=17; rows[2]=17; rows[3]=30;
                rows[4]=20; rows[5]=18; rows[6]=17; ret rows[r]; }
            chk(c eq 83) {
                i[7] rows; rows[0]=14; rows[1]=17; rows[2]=16; rows[3]=14;
                rows[4]=1; rows[5]=17; rows[6]=14; ret rows[r]; }
            chk(c eq 84) {
                i[7] rows; rows[0]=31; rows[1]=4; rows[2]=4; rows[3]=4;
                rows[4]=4; rows[5]=4; rows[6]=4; ret rows[r]; }
            chk(c eq 85) {
                i[7] rows; rows[0]=17; rows[1]=17; rows[2]=17; rows[3]=17;
                rows[4]=17; rows[5]=17; rows[6]=14; ret rows[r]; }
            chk(c eq 86) {
                i[7] rows; rows[0]=17; rows[1]=17; rows[2]=17; rows[3]=17;
                rows[4]=17; rows[5]=10; rows[6]=4; ret rows[r]; }
            chk(c eq 87) {
                i[7] rows; rows[0]=17; rows[1]=17; rows[2]=17; rows[3]=21;
                rows[4]=21; rows[5]=27; rows[6]=17; ret rows[r]; }
            chk(c eq 88) {
                i[7] rows; rows[0]=17; rows[1]=17; rows[2]=10; rows[3]=4;
                rows[4]=10; rows[5]=17; rows[6]=17; ret rows[r]; }
            chk(c eq 89) {
                i[7] rows; rows[0]=17; rows[1]=17; rows[2]=10; rows[3]=4;
                rows[4]=4; rows[5]=4; rows[6]=4; ret rows[r]; }
            chk(c eq 90) {
                i[7] rows; rows[0]=31; rows[1]=1; rows[2]=2; rows[3]=4;
                rows[4]=8; rows[5]=16; rows[6]=31; ret rows[r]; }
            chk(c eq 91) {
                i[7] rows; rows[0]=14; rows[1]=8; rows[2]=8; rows[3]=8;
                rows[4]=8; rows[5]=14; rows[6]=0; ret rows[r]; }
            chk(c eq 92) {
                i[7] rows; rows[0]=16; rows[1]=8; rows[2]=4; rows[3]=2;
                rows[4]=1; rows[5]=0; rows[6]=0; ret rows[r]; }
            chk(c eq 93) {
                i[7] rows; rows[0]=14; rows[1]=2; rows[2]=2; rows[3]=2;
                rows[4]=2; rows[5]=14; rows[6]=0; ret rows[r]; }
            chk(c eq 94) {
                i[7] rows; rows[0]=4; rows[1]=10; rows[2]=17; rows[3]=0;
                rows[4]=0; rows[5]=0; rows[6]=0; ret rows[r]; }
            chk(c eq 95) {
                i[7] rows; rows[0]=0; rows[1]=0; rows[2]=0; rows[3]=0;
                rows[4]=0; rows[5]=31; rows[6]=0; ret rows[r]; }
            chk(c eq 97) {
                i[7] rows; rows[0]=0; rows[1]=14; rows[2]=1; rows[3]=15;
                rows[4]=17; rows[5]=15; rows[6]=0; ret rows[r]; }
            chk(c eq 98) {
                i[7] rows; rows[0]=16; rows[1]=16; rows[2]=30; rows[3]=17;
                rows[4]=17; rows[5]=30; rows[6]=0; ret rows[r]; }
            chk(c eq 99) {
                i[7] rows; rows[0]=0; rows[1]=14; rows[2]=16; rows[3]=16;
                rows[4]=16; rows[5]=14; rows[6]=0; ret rows[r]; }
            chk(c eq 100) {
                i[7] rows; rows[0]=1; rows[1]=1; rows[2]=15; rows[3]=17;
                rows[4]=17; rows[5]=15; rows[6]=0; ret rows[r]; }
            chk(c eq 101) {
                i[7] rows; rows[0]=0; rows[1]=14; rows[2]=17; rows[3]=31;
                rows[4]=16; rows[5]=14; rows[6]=0; ret rows[r]; }
            chk(c eq 102) {
                i[7] rows; rows[0]=6; rows[1]=8; rows[2]=30; rows[3]=8;
                rows[4]=8; rows[5]=8; rows[6]=0; ret rows[r]; }
            chk(c eq 103) {
                i[7] rows; rows[0]=0; rows[1]=15; rows[2]=17; rows[3]=15;
                rows[4]=1; rows[5]=14; rows[6]=0; ret rows[r]; }
            chk(c eq 104) {
                i[7] rows; rows[0]=16; rows[1]=16; rows[2]=30; rows[3]=17;
                rows[4]=17; rows[5]=17; rows[6]=0; ret rows[r]; }
            chk(c eq 105) {
                i[7] rows; rows[0]=0; rows[1]=4; rows[2]=0; rows[3]=12;
                rows[4]=4; rows[5]=14; rows[6]=0; ret rows[r]; }
            chk(c eq 106) {
                i[7] rows; rows[0]=0; rows[1]=2; rows[2]=0; rows[3]=2;
                rows[4]=2; rows[5]=6; rows[6]=24; ret rows[r]; }
            chk(c eq 107) {
                i[7] rows; rows[0]=16; rows[1]=16; rows[2]=18; rows[3]=28;
                rows[4]=18; rows[5]=17; rows[6]=0; ret rows[r]; }
            chk(c eq 108) {
                i[7] rows; rows[0]=12; rows[1]=4; rows[2]=4; rows[3]=4;
                rows[4]=4; rows[5]=14; rows[6]=0; ret rows[r]; }
            chk(c eq 109) {
                i[7] rows; rows[0]=0; rows[1]=26; rows[2]=21; rows[3]=21;
                rows[4]=21; rows[5]=21; rows[6]=0; ret rows[r]; }
            chk(c eq 110) {
                i[7] rows; rows[0]=0; rows[1]=28; rows[2]=17; rows[3]=17;
                rows[4]=17; rows[5]=17; rows[6]=0; ret rows[r]; }
            chk(c eq 111) {
                i[7] rows; rows[0]=0; rows[1]=14; rows[2]=17; rows[3]=17;
                rows[4]=17; rows[5]=14; rows[6]=0; ret rows[r]; }
            chk(c eq 112) {
                i[7] rows; rows[0]=0; rows[1]=30; rows[2]=17; rows[3]=30;
                rows[4]=16; rows[5]=16; rows[6]=0; ret rows[r]; }
            chk(c eq 113) {
                i[7] rows; rows[0]=0; rows[1]=15; rows[2]=17; rows[3]=15;
                rows[4]=1; rows[5]=1; rows[6]=0; ret rows[r]; }
            chk(c eq 114) {
                i[7] rows; rows[0]=0; rows[1]=22; rows[2]=24; rows[3]=16;
                rows[4]=16; rows[5]=16; rows[6]=0; ret rows[r]; }
            chk(c eq 115) {
                i[7] rows; rows[0]=0; rows[1]=14; rows[2]=16; rows[3]=14;
                rows[4]=1; rows[5]=14; rows[6]=0; ret rows[r]; }
            chk(c eq 116) {
                i[7] rows; rows[0]=8; rows[1]=30; rows[2]=8; rows[3]=8;
                rows[4]=8; rows[5]=7; rows[6]=0; ret rows[r]; }
            chk(c eq 117) {
                i[7] rows; rows[0]=0; rows[1]=17; rows[2]=17; rows[3]=17;
                rows[4]=17; rows[5]=15; rows[6]=0; ret rows[r]; }
            chk(c eq 118) {
                i[7] rows; rows[0]=0; rows[1]=17; rows[2]=17; rows[3]=17;
                rows[4]=10; rows[5]=4; rows[6]=0; ret rows[r]; }
            chk(c eq 119) {
                i[7] rows; rows[0]=0; rows[1]=17; rows[2]=17; rows[3]=21;
                rows[4]=21; rows[5]=10; rows[6]=0; ret rows[r]; }
            chk(c eq 120) {
                i[7] rows; rows[0]=0; rows[1]=17; rows[2]=10; rows[3]=4;
                rows[4]=10; rows[5]=17; rows[6]=0; ret rows[r]; }
            chk(c eq 121) {
                i[7] rows; rows[0]=0; rows[1]=17; rows[2]=17; rows[3]=15;
                rows[4]=1; rows[5]=14; rows[6]=0; ret rows[r]; }
            chk(c eq 122) {
                i[7] rows; rows[0]=0; rows[1]=31; rows[2]=2; rows[3]=4;
                rows[4]=8; rows[5]=31; rows[6]=0; ret rows[r]; }
            chk(c eq 124) {
                i[7] rows; rows[0]=4; rows[1]=4; rows[2]=4; rows[3]=4;
                rows[4]=4; rows[5]=4; rows[6]=4; ret rows[r]; }
            chk(c eq 126) {
                i[7] rows; rows[0]=0; rows[1]=8; rows[2]=21; rows[3]=2;
                rows[4]=0; rows[5]=0; rows[6]=0; ret rows[r]; }
            ret 0;
        }

        fn i draw_char(i x, i y, i ch, i sc, u col) {
            chk(de_font_is_loaded()) { ret de_font_draw_char(x, y, ch, sc, col); }
            i row = 0;
            lp(row < 7) {
                i mask = font_row(ch, row);
                i bit = 4;
                lp(bit >= 0) {
                    chk((mask shr bit) bnd 1) {
                        i pcx = x + (4 - bit) * sc;
                        i pcy = y + row * sc;
                        draw_rect_fill(pcx, pcy, sc, sc, col);
                    }
                    bit = bit - 1;
                }
                row = row + 1;
            }
            ret x + 6 * sc;
        }

        fn i draw_text(i x, i y, s txt, i sc, u col) {
            i xv = x; i k = 0;
            lp(k < len(txt)) {
                i ch = ord(substr(txt, k, 1));
                xv = draw_char(xv, y, ch, sc, col);
                k = k + 1;
            }
            ret xv;
        }

        fn i draw_int(i x, i y, i n, i sc, u col) {
            chk(n < 0) { draw_char(x, y, 45, sc, col); x += 6 * sc; n = 0 - n; }
            s sv = fmt(n);
            ret draw_text(x, y, sv, sc, col);
        }

        fn v draw_label_int(i x, i y, s label, i n, i sc, u col) {
            i xv = draw_text(x, y, label, sc, col);
            draw_int(xv, y, n, sc, col);
        }

        // === input ===
        const i MAX_KEYS = 32;

        raw {
            static bool    de_in_key_cur[32]  = {};
            static bool    de_in_key_prev[32] = {};
            static bool    de_in_btn_cur[4]   = {};
            static bool    de_in_btn_prev[4]  = {};
            static int32_t de_in_mx = 0;
            static int32_t de_in_my = 0;


            bool    de_in_key_get_cur(int k)     { return de_in_key_cur[k];  }
            bool    de_in_key_get_prev(int k)    { return de_in_key_prev[k]; }
            void    de_in_key_set_cur(int k, bool v)  { if(k>=0&&k<32) de_in_key_cur[k]=v;  }

            bool    de_in_btn_get_cur(int b)     { return de_in_btn_cur[b];  }
            bool    de_in_btn_get_prev(int b)    { return de_in_btn_prev[b]; }
            void    de_in_btn_set_cur(int b, bool v)  { if(b>=0&&b<4) de_in_btn_cur[b]=v;   }

            int32_t de_in_get_mx() { return de_in_mx; }
            int32_t de_in_get_my() { return de_in_my; }
            void    de_in_set_mx(int32_t v) { de_in_mx = v; }
            void    de_in_set_my(int32_t v) { de_in_my = v; }

            void de_in_tick() {
                for (int i=0;i<32;i++) de_in_key_prev[i]=de_in_key_cur[i];
                for (int i=0;i<4; i++) de_in_btn_prev[i]=de_in_btn_cur[i];
            }

            void de_in_reset() {
                for (int i=0;i<32;i++) { de_in_key_cur[i]=false; de_in_key_prev[i]=false; }
                for (int i=0;i<4; i++) { de_in_btn_cur[i]=false; de_in_btn_prev[i]=false; }
                de_in_mx=0; de_in_my=0;
            }
        }

        fn v input_init() {
            de_in_reset();
        }

        fn v input_on_event() {
            i kind = win_ev_kind();
            i kval  = win_ev_key();

            chk(kind eq EvKind.EV_KEYDOWN) {
                de_in_key_set_cur(kval, true);
            }
            chk(kind eq EvKind.EV_KEYUP) {
                de_in_key_set_cur(kval, false);
            }
            chk(kind eq EvKind.EV_MOUSEMOVE) {
                de_in_set_mx(win_ev_mx());
                de_in_set_my(win_ev_my());
            }
            chk(kind eq EvKind.EV_MOUSEDOWN) {
                de_in_btn_set_cur(win_ev_key(), true);
                de_in_set_mx(win_ev_mx());
                de_in_set_my(win_ev_my());
            }
            chk(kind eq EvKind.EV_MOUSEUP) {
                de_in_btn_set_cur(win_ev_key(), false);
            }
        }

        fn v input_update() {
            de_in_tick();
        }

        fn b input_held(i key) {
            chk(key < 0 or key >= MAX_KEYS) { ret false; }
            ret de_in_key_get_cur(key);
        }

        fn b input_pressed(i key) {
            chk(key < 0 or key >= MAX_KEYS) { ret false; }
            ret de_in_key_get_cur(key) and not de_in_key_get_prev(key);
        }

        fn b input_released(i key) {
            chk(key < 0 or key >= MAX_KEYS) { ret false; }
            ret not de_in_key_get_cur(key) and de_in_key_get_prev(key);
        }

        fn b input_any_held(i lo, i hi) {
            i k = lo;
            lp(k <= hi and k < MAX_KEYS) {
                chk(de_in_key_get_cur(k)) { ret true; }
                k = k + 1;
            }
            ret false;
        }

        fn i input_mouse_x() { ret de_in_get_mx(); }
        fn i input_mouse_y() { ret de_in_get_my(); }

        fn b input_mouse_held(i btn) {
            chk(btn < 0 or btn >= 4) { ret false; }
            ret de_in_btn_get_cur(btn);
        }

        fn b input_mouse_pressed(i btn) {
            chk(btn < 0 or btn >= 4) { ret false; }
            ret de_in_btn_get_cur(btn) and not de_in_btn_get_prev(btn);
        }

        fn b input_mouse_released(i btn) {
            chk(btn < 0 or btn >= 4) { ret false; }
            ret not de_in_btn_get_cur(btn) and de_in_btn_get_prev(btn);
        }

        fn i input_axis_h() {
            i axis = 0;
            chk(input_held(Key.KEY_LEFT)  or input_held(Key.KEY_A)) { axis = axis - 1; }
            chk(input_held(Key.KEY_RIGHT) or input_held(Key.KEY_D)) { axis = axis + 1; }
            ret axis;
        }

        fn i input_axis_v() {
            i axis = 0;
            chk(input_held(Key.KEY_UP)   or input_held(Key.KEY_W)) { axis = axis - 1; }
            chk(input_held(Key.KEY_DOWN) or input_held(Key.KEY_S)) { axis = axis + 1; }
            ret axis;
        }

        // === audio ===
        raw {
            // @eris_link
            #include <cstdio>
            #include <cstdlib>
            #include <cstring>
            #include <cmath>
            #include <cstdint>
            #include <unistd.h>
            #include <sys/wait.h>
            #include <sys/stat.h>



            static const int  DE_AU_SR       = 44100;
            static const int  DE_AU_CHANNELS = 8;
            static const int  DE_AU_MAX_SAMP = DE_AU_SR * 8;



            struct DeAuChannel {
                pid_t pid     = -1;
                char  path[64];
                bool  active  = false;
            };

            static DeAuChannel de_au_pool[8];
            static bool        de_au_ready     = false;
            static bool        de_au_available = false;



            static void de_au_write_wav(const char* path, const float* samples, int n) {
                FILE* f = fopen(path, "wb");
                if (!f) return;
                int16_t* pcm = (int16_t*)malloc(n * 2);
                for (int i = 0; i < n; i++) {
                    float v = samples[i];
                    if (v >  1.0f) v =  1.0f;
                    if (v < -1.0f) v = -1.0f;
                    pcm[i] = (int16_t)(v * 32767.0f);
                }
                int data_bytes = n * 2;
                int chunk_size = 36 + data_bytes;
                int byte_rate  = DE_AU_SR * 2;
                int16_t channels = 1, bits = 16, block_align = 2, audio_fmt = 1;
                int     fmt_size = 16;

                fwrite("RIFF", 1, 4, f);
                fwrite(&chunk_size,   4, 1, f);
                fwrite("WAVE",        1, 4, f);
                fwrite("fmt ",        1, 4, f);
                fwrite(&fmt_size,     4, 1, f);
                fwrite(&audio_fmt,    2, 1, f);
                fwrite(&channels,     2, 1, f);
                fwrite(&DE_AU_SR,     4, 1, f);
                fwrite(&byte_rate,    4, 1, f);
                fwrite(&block_align,  2, 1, f);
                fwrite(&bits,         2, 1, f);
                fwrite("data",        1, 4, f);
                fwrite(&data_bytes,   4, 1, f);
                fwrite(pcm,           2, n, f);
                fclose(f);
                free(pcm);
            }



            static void de_au_reap() {
                for (int i = 0; i < DE_AU_CHANNELS; i++) {
                    if (de_au_pool[i].active && de_au_pool[i].pid > 0) {
                        int status;
                        pid_t r = waitpid(de_au_pool[i].pid, &status, WNOHANG);
                        if (r > 0 || r == -1) {
                            de_au_pool[i].active = false;
                            de_au_pool[i].pid    = -1;
                        }
                    }
                }
            }



            static int de_au_free_ch() {
                for (int i = 0; i < DE_AU_CHANNELS; i++)
                    if (!de_au_pool[i].active) return i;

                if (de_au_pool[0].pid > 0) kill(de_au_pool[0].pid, SIGKILL);
                de_au_pool[0].active = false;
                return 0;
            }



            static void de_au_play_file(int ch) {
                pid_t pid = fork();
                if (pid == 0) {

                    freopen("/dev/null", "w", stdout);
                    freopen("/dev/null", "w", stderr);
                    execlp("ffplay", "ffplay", "-nodisp", "-autoexit",
                           de_au_pool[ch].path, (char*)nullptr);
                    _exit(1);
                }
                de_au_pool[ch].pid    = pid;
                de_au_pool[ch].active = (pid > 0);
            }




            static float de_au_sine(double phase) {
                return (float)sin(phase);
            }

            static float de_au_square(double phase, double duty) {
                double p = fmod(phase, 2.0 * M_PI) / (2.0 * M_PI);
                return p < duty ? 1.0f : -1.0f;
            }

            static float de_au_saw(double phase) {
                double p = fmod(phase, 2.0 * M_PI) / (2.0 * M_PI);
                return (float)(2.0 * p - 1.0);
            }

            static float de_au_tri(double phase) {
                double p = fmod(phase, 2.0 * M_PI) / (2.0 * M_PI);
                return (float)(p < 0.5 ? 4.0 * p - 1.0 : 3.0 - 4.0 * p);
            }

            static float de_au_noise(uint32_t* seed) {
                *seed = *seed * 1664525u + 1013904223u;
                return ((float)(*seed >> 16) / 32767.5f) - 1.0f;
            }





            static float de_au_adsr(int i, int n_total,
                                     float atk, float dec, float sus, float rel) {
                float t = (float)i / (float)n_total;
                float atk_end = atk;
                float dec_end = atk + dec;
                float rel_start = 1.0f - rel;
                if (t < atk_end) {
                    return t / atk_end;
                } else if (t < dec_end) {
                    float p = (t - atk_end) / dec;
                    return 1.0f - p * (1.0f - sus);
                } else if (t < rel_start) {
                    return sus;
                } else {
                    float p = (t - rel_start) / rel;
                    return sus * (1.0f - p);
                }
            }



            void de_audio_init() {
                for (int i = 0; i < DE_AU_CHANNELS; i++) {
                    snprintf(de_au_pool[i].path, 64, "/tmp/de_sfx_%d.wav", i);
                    de_au_pool[i].active = false;
                    de_au_pool[i].pid    = -1;
                }

                de_au_available = (system("which ffplay > /dev/null 2>&1") == 0);
                de_au_ready = true;
            }

            bool de_audio_available() { return de_au_available; }



            void de_audio_play(float freq, int dur_ms, float vol, int wave) {
                if (!de_au_ready || !de_au_available) return;
                de_au_reap();
                int ch = de_au_free_ch();
                int n  = (int)((float)DE_AU_SR * dur_ms / 1000.0f);
                if (n > DE_AU_MAX_SAMP) n = DE_AU_MAX_SAMP;
                if (n <= 0) return;

                float* buf = (float*)malloc(n * sizeof(float));
                double phase = 0.0;
                double phase_inc = 2.0 * M_PI * freq / DE_AU_SR;
                uint32_t nseed = 0x12345678u ^ (uint32_t)(freq * 100);

                for (int i = 0; i < n; i++) {
                    float s = 0.0f;
                    switch (wave) {
                        case 0: s = de_au_sine(phase);          break;
                        case 1: s = de_au_square(phase, 0.5);   break;
                        case 2: s = de_au_saw(phase);            break;
                        case 3: s = de_au_tri(phase);            break;
                        case 4: s = de_au_noise(&nseed);         break;
                        default: s = de_au_sine(phase);          break;
                    }

                    float env = 1.0f;
                    float fade_start = 0.8f;
                    float t = (float)i / (float)n;
                    if (t > fade_start) env = 1.0f - (t - fade_start) / (1.0f - fade_start);
                    buf[i] = s * vol * env;
                    phase += phase_inc;
                }

                de_au_write_wav(de_au_pool[ch].path, buf, n);
                free(buf);
                de_au_play_file(ch);
            }



            void de_audio_adsr(float freq, int dur_ms, float vol, int wave,
                               float atk, float dec, float sus, float rel) {
                if (!de_au_ready || !de_au_available) return;
                de_au_reap();
                int ch = de_au_free_ch();
                int n  = (int)((float)DE_AU_SR * dur_ms / 1000.0f);
                if (n > DE_AU_MAX_SAMP) n = DE_AU_MAX_SAMP;
                if (n <= 0) return;

                float* buf = (float*)malloc(n * sizeof(float));
                double phase = 0.0;
                double phase_inc = 2.0 * M_PI * freq / DE_AU_SR;
                uint32_t nseed = 0xDEADBEEFu ^ (uint32_t)(freq * 100);

                for (int i = 0; i < n; i++) {
                    float s = 0.0f;
                    switch (wave) {
                        case 0: s = de_au_sine(phase);          break;
                        case 1: s = de_au_square(phase, 0.5);   break;
                        case 2: s = de_au_saw(phase);            break;
                        case 3: s = de_au_tri(phase);            break;
                        case 4: s = de_au_noise(&nseed);         break;
                        default: s = de_au_sine(phase);          break;
                    }
                    float env = de_au_adsr(i, n, atk, dec, sus, rel);
                    buf[i] = s * vol * env;
                    phase += phase_inc;
                }

                de_au_write_wav(de_au_pool[ch].path, buf, n);
                free(buf);
                de_au_play_file(ch);
            }


            void de_audio_sweep(float freq_start, float freq_end,
                                int dur_ms, float vol, int wave) {
                if (!de_au_ready || !de_au_available) return;
                de_au_reap();
                int ch = de_au_free_ch();
                int n  = (int)((float)DE_AU_SR * dur_ms / 1000.0f);
                if (n > DE_AU_MAX_SAMP) n = DE_AU_MAX_SAMP;
                if (n <= 0) return;

                float* buf = (float*)malloc(n * sizeof(float));
                double phase = 0.0;
                uint32_t nseed = 0xCAFEu;

                for (int i = 0; i < n; i++) {
                    float t    = (float)i / (float)n;
                    float freq = freq_start + (freq_end - freq_start) * t;
                    float s = 0.0f;
                    switch (wave) {
                        case 0: s = de_au_sine(phase);          break;
                        case 1: s = de_au_square(phase, 0.5);   break;
                        case 2: s = de_au_saw(phase);            break;
                        case 3: s = de_au_tri(phase);            break;
                        case 4: s = de_au_noise(&nseed);         break;
                        default: s = de_au_sine(phase);          break;
                    }
                    float env = 1.0f;
                    if (t > 0.75f) env = 1.0f - (t - 0.75f) / 0.25f;
                    buf[i] = s * vol * env;
                    phase += 2.0 * M_PI * freq / DE_AU_SR;
                }

                de_au_write_wav(de_au_pool[ch].path, buf, n);
                free(buf);
                de_au_play_file(ch);
            }

            void de_audio_stop_all() {
                for (int i = 0; i < DE_AU_CHANNELS; i++) {
                    if (de_au_pool[i].pid > 0)
                        kill(de_au_pool[i].pid, SIGKILL);
                    de_au_pool[i].active = false;
                    de_au_pool[i].pid    = -1;
                }
            }
        }

        en Wave {
            SINE   = 0,
            SQUARE = 1,
            SAW    = 2,
            TRI    = 3,
            NOISE  = 4
        };

        fn v audio_init() {
            de_audio_init();
        }

        fn b audio_ok() {
            ret de_audio_available();
        }

        fn v audio_play(f freq, i dur_ms, f vol, i wave) {
            de_audio_play(freq, dur_ms, vol, wave);
        }

        fn v audio_adsr(f freq, i dur_ms, f vol, i wave, f atk, f dec, f sus, f rel) {
            de_audio_adsr(freq, dur_ms, vol, wave, atk, dec, sus, rel);
        }

        fn v audio_sweep(f freq_start, f freq_end, i dur_ms, f vol, i wave) {
            de_audio_sweep(freq_start, freq_end, dur_ms, vol, wave);
        }

        fn v audio_stop_all() {
            de_audio_stop_all();
        }

        fn v sfx_shoot() {
            audio_sweep(880.0, 220.0, 80, 0.22, Wave.SQUARE);
        }

        fn v sfx_explode() {
            audio_adsr(60.0, 500, 0.40, Wave.NOISE, 0.01, 0.1, 0.4, 0.4);
        }

        fn v sfx_hit() {
            audio_adsr(180.0, 150, 0.30, Wave.NOISE, 0.0, 0.05, 0.3, 0.5);
        }

        fn v sfx_pickup() {
            audio_sweep(440.0, 880.0, 120, 0.22, Wave.SINE);
        }

        fn v sfx_powerup() {
            audio_adsr(523.0, 300, 0.26, Wave.SINE, 0.05, 0.1, 0.7, 0.15);
        }

        fn v sfx_death() {
            audio_sweep(440.0, 55.0, 800, 0.35, Wave.SAW);
        }

        fn v sfx_coin() {
            audio_play(1046.0, 60, 0.20, Wave.SINE);
        }

        fn v sfx_jump() {
            audio_sweep(300.0, 600.0, 150, 0.22, Wave.SQUARE);
        }

        fn v sfx_land() {
            audio_adsr(120.0, 120, 0.26, Wave.TRI, 0.0, 0.3, 0.1, 0.5);
        }

        fn v sfx_select() {
            audio_play(660.0, 80, 0.18, Wave.SINE);
        }

        fn v sfx_cancel() {
            audio_play(330.0, 80, 0.18, Wave.SINE);
        }

        fn v sfx_alert() {
            audio_play(880.0, 200, 0.26, Wave.SQUARE);
        }

        // === noise ===
        raw {
            #include <cmath>
            #include <cstdint>



            static uint8_t de_perm[512];
            static bool    de_perm_ready = false;

            static void de_perm_init() {

                for (int i = 0; i < 256; i++) de_perm[i] = (uint8_t)i;
                de_perm_ready = true;

                for (int i = 0; i < 256; i++) de_perm[256 + i] = de_perm[i];
            }

            void de_noise_seed(int32_t sv) {
                for (int i = 0; i < 256; i++) de_perm[i] = (uint8_t)i;

                uint32_t rng = (uint32_t)sv;
                for (int i = 255; i > 0; i--) {
                    rng = rng * 1664525u + 1013904223u;
                    int j = (int)(rng >> 24) % (i + 1);
                    uint8_t tmp = de_perm[i]; de_perm[i] = de_perm[j]; de_perm[j] = tmp;
                }
                for (int i = 0; i < 256; i++) de_perm[256 + i] = de_perm[i];
                de_perm_ready = true;
            }

            static inline uint8_t de_p(int i) {
                if (!de_perm_ready) de_perm_init();
                return de_perm[i & 255];
            }


            static inline float de_fade(float t) {
                return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
            }

            static inline float de_lerp(float a, float b, float t) {
                return a + t * (b - a);
            }



            static inline float de_vhash1(int x) {
                uint8_t h = de_p(x);
                return (float)h / 255.0f;
            }
            static inline float de_vhash2(int x, int y) {
                uint8_t h = de_p(de_p(x) + y);
                return (float)h / 255.0f;
            }
            static inline float de_vhash3(int x, int y, int zv) {
                uint8_t h = de_p(de_p(de_p(x) + y) + zv);
                return (float)h / 255.0f;
            }


            float de_vnoise1(float x) {
                if (!de_perm_ready) de_perm_init();
                int xi = (int)floorf(x);
                float xf = x - (float)xi;
                float u  = de_fade(xf);
                float a  = de_vhash1(xi);
                float b  = de_vhash1(xi + 1);
                return de_lerp(a, b, u);
            }


            float de_vnoise2(float x, float y) {
                if (!de_perm_ready) de_perm_init();
                int xi = (int)floorf(x), yi = (int)floorf(y);
                float xf = x - (float)xi, yf = y - (float)yi;
                float u = de_fade(xf), v = de_fade(yf);
                float aa = de_vhash2(xi,   yi);
                float ba = de_vhash2(xi+1, yi);
                float ab = de_vhash2(xi,   yi+1);
                float bb = de_vhash2(xi+1, yi+1);
                return de_lerp(de_lerp(aa, ba, u), de_lerp(ab, bb, u), v);
            }


            float de_vnoise3(float x, float y, float zv) {
                if (!de_perm_ready) de_perm_init();
                int xi = (int)floorf(x), yi = (int)floorf(y), zi = (int)floorf(zv);
                float xf = x-(float)xi, yf = y-(float)yi, zf = zv-(float)zi;
                float u = de_fade(xf), v = de_fade(yf), w = de_fade(zf);
                float aaa = de_vhash3(xi,   yi,   zi);
                float baa = de_vhash3(xi+1, yi,   zi);
                float aba = de_vhash3(xi,   yi+1, zi);
                float bba = de_vhash3(xi+1, yi+1, zi);
                float aab = de_vhash3(xi,   yi,   zi+1);
                float bab = de_vhash3(xi+1, yi,   zi+1);
                float abb = de_vhash3(xi,   yi+1, zi+1);
                float bbb = de_vhash3(xi+1, yi+1, zi+1);
                return de_lerp(
                    de_lerp(de_lerp(aaa,baa,u), de_lerp(aba,bba,u), v),
                    de_lerp(de_lerp(aab,bab,u), de_lerp(abb,bbb,u), v), w);
            }



            static inline float de_grad2(int h, float x, float y) {
                int hh = h & 7;
                float u = hh < 4 ? x : y;
                float v = hh < 4 ? y : x;
                return ((hh & 1) ? -u : u) + ((hh & 2) ? -v : v);
            }


            static inline float de_grad3(int h, float x, float y, float zv) {
                int hh = h & 15;
                float u = hh < 8 ? x : y;
                float v = hh < 4 ? y : (hh == 12 || hh == 14 ? x : zv);
                return ((hh & 1) ? -u : u) + ((hh & 2) ? -v : v);
            }


            float de_pnoise1(float x) {
                if (!de_perm_ready) de_perm_init();
                int xi  = (int)floorf(x);
                float xf = x - (float)xi;
                float u  = de_fade(xf);
                float a  = de_grad2(de_p(xi),     xf,     0.0f);
                float b  = de_grad2(de_p(xi+1),   xf-1.0f, 0.0f);
                return de_lerp(a, b, u);
            }


            float de_pnoise2(float x, float y) {
                if (!de_perm_ready) de_perm_init();
                int xi = (int)floorf(x), yi = (int)floorf(y);
                float xf = x-(float)xi, yf = y-(float)yi;
                float u = de_fade(xf), v = de_fade(yf);
                int aa = de_p(de_p(xi)+yi),   ba = de_p(de_p(xi+1)+yi);
                int ab = de_p(de_p(xi)+yi+1), bb = de_p(de_p(xi+1)+yi+1);
                float r = de_lerp(
                    de_lerp(de_grad2(aa, xf,      yf),      de_grad2(ba, xf-1.0f, yf),      u),
                    de_lerp(de_grad2(ab, xf,      yf-1.0f), de_grad2(bb, xf-1.0f, yf-1.0f), u), v);

                return r * 1.41421356f;
            }


            float de_pnoise3(float x, float y, float zv) {
                if (!de_perm_ready) de_perm_init();
                int xi = (int)floorf(x), yi = (int)floorf(y), zi = (int)floorf(zv);
                float xf = x-(float)xi, yf = y-(float)yi, zf = zv-(float)zi;
                float u = de_fade(xf), v = de_fade(yf), w = de_fade(zf);
                int aaa = de_p(de_p(de_p(xi)+yi)+zi);
                int baa = de_p(de_p(de_p(xi+1)+yi)+zi);
                int aba = de_p(de_p(de_p(xi)+yi+1)+zi);
                int bba = de_p(de_p(de_p(xi+1)+yi+1)+zi);
                int aab = de_p(de_p(de_p(xi)+yi)+zi+1);
                int bab = de_p(de_p(de_p(xi+1)+yi)+zi+1);
                int abb = de_p(de_p(de_p(xi)+yi+1)+zi+1);
                int bbb = de_p(de_p(de_p(xi+1)+yi+1)+zi+1);
                float r = de_lerp(
                    de_lerp(
                        de_lerp(de_grad3(aaa,xf,      yf,      zf),      de_grad3(baa,xf-1.f,yf,      zf),      u),
                        de_lerp(de_grad3(aba,xf,      yf-1.f,  zf),      de_grad3(bba,xf-1.f,yf-1.f,  zf),      u), v),
                    de_lerp(
                        de_lerp(de_grad3(aab,xf,      yf,      zf-1.f),  de_grad3(bab,xf-1.f,yf,      zf-1.f),  u),
                        de_lerp(de_grad3(abb,xf,      yf-1.f,  zf-1.f),  de_grad3(bbb,xf-1.f,yf-1.f,  zf-1.f),  u), v), w);
                return r * 1.41421356f;
            }



            float de_fnoise2(float x, float y, int oct, float lac, float gain) {
                float val = 0.0f, amp = 1.0f, freq = 1.0f, max_val = 0.0f;
                for (int i = 0; i < oct; i++) {
                    val     += de_pnoise2(x * freq, y * freq) * amp;
                    max_val += amp;
                    amp  *= gain;
                    freq *= lac;
                }
                return val / max_val;
            }


            float de_fnoise3(float x, float y, float zv, int oct, float lac, float gain) {
                float val = 0.0f, amp = 1.0f, freq = 1.0f, max_val = 0.0f;
                for (int i = 0; i < oct; i++) {
                    val     += de_pnoise3(x*freq, y*freq, zv*freq) * amp;
                    max_val += amp;
                    amp  *= gain;
                    freq *= lac;
                }
                return val / max_val;
            }
        }

        fn v noise_seed(i sv) { de_noise_seed(sv); }

        fn f vnoise1(f x) { ret de_vnoise1(x); }

        fn f pnoise1(f x) { ret de_pnoise1(x); }

        fn f vnoise2(f x, f y) { ret de_vnoise2(x, y); }

        fn f pnoise2(f x, f y) { ret de_pnoise2(x, y); }

        fn f fnoise2(f x, f y, i oct, f lac, f gain) {
            ret de_fnoise2(x, y, oct, lac, gain);
        }

        fn f vnoise3(f x, f y, f zv) { ret de_vnoise3(x, y, zv); }

        fn f pnoise3(f x, f y, f zv) { ret de_pnoise3(x, y, zv); }

        fn f fnoise3(f x, f y, f zv, i oct, f lac, f gain) {
            ret de_fnoise3(x, y, zv, oct, lac, gain);
        }

        // === tween ===
        raw {
            #include <cmath>
            #include <cstdint>



            static float tw_ease_linear(float t)    { return t; }
            static float tw_ease_quad_in(float t)   { return t*t; }
            static float tw_ease_quad_out(float t)  { return t*(2.0f-t); }
            static float tw_ease_quad_io(float t)   {
                return t < 0.5f ? 2.0f*t*t : -1.0f+(4.0f-2.0f*t)*t;
            }
            static float tw_ease_cubic_in(float t)  { return t*t*t; }
            static float tw_ease_cubic_out(float t) { float s=t-1.0f; return s*s*s+1.0f; }
            static float tw_ease_cubic_io(float t)  {
                return t < 0.5f ? 4.0f*t*t*t : (t-1.0f)*(2.0f*t-2.0f)*(2.0f*t-2.0f)+1.0f;
            }
            static float tw_ease_quart_in(float t)  { return t*t*t*t; }
            static float tw_ease_quart_out(float t) { float s=t-1.0f; return 1.0f-s*s*s*s; }
            static float tw_ease_quart_io(float t)  {
                if (t < 0.5f) return 8.0f*t*t*t*t;
                float s = t-1.0f; return 1.0f-8.0f*s*s*s*s;
            }
            static float tw_ease_sine_in(float t)   { return 1.0f - cosf(t * 1.5707963f); }
            static float tw_ease_sine_out(float t)  { return sinf(t * 1.5707963f); }
            static float tw_ease_sine_io(float t)   { return -(cosf(3.1415927f*t)-1.0f)*0.5f; }
            static float tw_ease_expo_in(float t)   { return t == 0.0f ? 0.0f : powf(2.0f, 10.0f*t-10.0f); }
            static float tw_ease_expo_out(float t)  { return t == 1.0f ? 1.0f : 1.0f - powf(2.0f,-10.0f*t); }
            static float tw_ease_expo_io(float t)   {
                if (t == 0.0f) return 0.0f; if (t == 1.0f) return 1.0f;
                return t < 0.5f ? powf(2.0f,20.0f*t-10.0f)*0.5f
                                : (2.0f-powf(2.0f,-20.0f*t+10.0f))*0.5f;
            }
            static float tw_ease_circ_in(float t)   { return 1.0f - sqrtf(1.0f - t*t); }
            static float tw_ease_circ_out(float t)  { float s=t-1.0f; return sqrtf(1.0f-s*s); }
            static float tw_ease_circ_io(float t)   {
                return t < 0.5f ? (1.0f-sqrtf(1.0f-4.0f*t*t))*0.5f
                                : (sqrtf(1.0f-(2.0f*t-2.0f)*(2.0f*t-2.0f))+1.0f)*0.5f;
            }
            static float tw_ease_back_in(float t)   {
                const float c = 1.70158f;
                return (c+1.0f)*t*t*t - c*t*t;
            }
            static float tw_ease_back_out(float t)  {
                const float c = 1.70158f; float s = t-1.0f;
                return 1.0f + (c+1.0f)*s*s*s + c*s*s;
            }
            static float tw_ease_back_io(float t)   {
                const float c = 2.5949095f;
                return t < 0.5f
                    ? (4.0f*t*t*((c+1.0f)*2.0f*t - c))*0.5f
                    : ((2.0f*t-2.0f)*(2.0f*t-2.0f)*((c+1.0f)*(t*2.0f-2.0f)+c)+2.0f)*0.5f;
            }
            static float tw_ease_bounce_out(float t) {
                const float n = 7.5625f, d = 2.75f;
                if (t < 1.0f/d)      return n*t*t;
                if (t < 2.0f/d)      { t -= 1.5f/d;   return n*t*t + 0.75f; }
                if (t < 2.5f/d)      { t -= 2.25f/d;  return n*t*t + 0.9375f; }
                t -= 2.625f/d; return n*t*t + 0.984375f;
            }
            static float tw_ease_bounce_in(float t)  { return 1.0f - tw_ease_bounce_out(1.0f-t); }
            static float tw_ease_bounce_io(float t)  {
                return t < 0.5f ? (1.0f - tw_ease_bounce_out(1.0f-2.0f*t))*0.5f
                                : (1.0f + tw_ease_bounce_out(2.0f*t-1.0f))*0.5f;
            }
            static float tw_ease_elastic_out(float t) {
                if (t == 0.0f || t == 1.0f) return t;
                return powf(2.0f,-10.0f*t)*sinf((t*10.0f-0.75f)*2.0943951f)+1.0f;
            }
            static float tw_ease_elastic_in(float t) {
                if (t == 0.0f || t == 1.0f) return t;
                return -powf(2.0f,10.0f*t-10.0f)*sinf((t*10.0f-10.75f)*2.0943951f);
            }
            static float tw_ease_elastic_io(float t) {
                if (t == 0.0f || t == 1.0f) return t;
                return t < 0.5f
                    ? -(powf(2.0f,20.0f*t-10.0f)*sinf((20.0f*t-11.125f)*1.3962634f))*0.5f
                    :  (powf(2.0f,-20.0f*t+10.0f)*sinf((20.0f*t-11.125f)*1.3962634f))*0.5f+1.0f;
            }


            static float tw_apply(int id, float t) {
                if (t <= 0.0f) return 0.0f;
                if (t >= 1.0f) return 1.0f;
                switch (id) {
                    case  0: return tw_ease_linear(t);
                    case  1: return tw_ease_quad_in(t);
                    case  2: return tw_ease_quad_out(t);
                    case  3: return tw_ease_quad_io(t);
                    case  4: return tw_ease_cubic_in(t);
                    case  5: return tw_ease_cubic_out(t);
                    case  6: return tw_ease_cubic_io(t);
                    case  7: return tw_ease_sine_in(t);
                    case  8: return tw_ease_sine_out(t);
                    case  9: return tw_ease_sine_io(t);
                    case 10: return tw_ease_expo_in(t);
                    case 11: return tw_ease_expo_out(t);
                    case 12: return tw_ease_expo_io(t);
                    case 13: return tw_ease_back_in(t);
                    case 14: return tw_ease_back_out(t);
                    case 15: return tw_ease_back_io(t);
                    case 16: return tw_ease_bounce_in(t);
                    case 17: return tw_ease_bounce_out(t);
                    case 18: return tw_ease_bounce_io(t);
                    case 19: return tw_ease_elastic_in(t);
                    case 20: return tw_ease_elastic_out(t);
                    case 21: return tw_ease_elastic_io(t);
                    default: return t;
                }
            }


            #define TW_MAX 16
            struct TwSlot {
                float from, to, dur, elapsed;
                int   ease_id;
                bool  active, done;
            };
            static TwSlot tw_slots[TW_MAX];
            static bool   tw_ready = false;

            void tw_init() {
                for (int i = 0; i < TW_MAX; i++)
                    tw_slots[i] = {0,0,1,0,0,false,true};
                tw_ready = true;
            }

            void tw_update(float dt) {
                if (!tw_ready) tw_init();
                for (int i = 0; i < TW_MAX; i++) {
                    if (!tw_slots[i].active) continue;
                    tw_slots[i].elapsed += dt;
                    if (tw_slots[i].elapsed >= tw_slots[i].dur) {
                        tw_slots[i].elapsed = tw_slots[i].dur;
                        tw_slots[i].active  = false;
                        tw_slots[i].done    = true;
                    }
                }
            }


            int32_t tw_start(float from, float to, float dur, int ease_id) {
                if (!tw_ready) tw_init();
                for (int i = 0; i < TW_MAX; i++) {
                    if (tw_slots[i].active) continue;
                    tw_slots[i] = {from, to, dur > 0.0001f ? dur : 0.0001f, 0.0f, ease_id, true, false};
                    return i;
                }
                return -1;
            }

            float tw_val(int32_t slot) {
                if (slot < 0 || slot >= TW_MAX) return 0.0f;
                TwSlot& s = tw_slots[slot];
                float t = s.dur > 0.0f ? s.elapsed / s.dur : 1.0f;
                float e = tw_apply(s.ease_id, t);
                return s.from + (s.to - s.from) * e;
            }

            bool tw_done(int32_t slot) {
                if (slot < 0 || slot >= TW_MAX) return true;
                return tw_slots[slot].done;
            }

            void tw_stop(int32_t slot) {
                if (slot < 0 || slot >= TW_MAX) return;
                tw_slots[slot].active = false;
                tw_slots[slot].done   = true;
            }


            float tw_ease(int32_t id, float t) { return tw_apply(id, t); }
        }

        const i TW_LINEAR     = 0;
        const i TW_QUAD_IN    = 1;
        const i TW_QUAD_OUT   = 2;
        const i TW_QUAD_IO    = 3;
        const i TW_CUBIC_IN   = 4;
        const i TW_CUBIC_OUT  = 5;
        const i TW_CUBIC_IO   = 6;
        const i TW_SINE_IN    = 7;
        const i TW_SINE_OUT   = 8;
        const i TW_SINE_IO    = 9;
        const i TW_EXPO_IN    = 10;
        const i TW_EXPO_OUT   = 11;
        const i TW_EXPO_IO    = 12;
        const i TW_BACK_IN    = 13;
        const i TW_BACK_OUT   = 14;
        const i TW_BACK_IO    = 15;
        const i TW_BOUNCE_IN  = 16;
        const i TW_BOUNCE_OUT = 17;
        const i TW_BOUNCE_IO  = 18;
        const i TW_ELASTIC_IN  = 19;
        const i TW_ELASTIC_OUT = 20;
        const i TW_ELASTIC_IO  = 21;

        fn f ease_linear(f t)       { ret tw_ease(TW_LINEAR,      t); }
        fn f ease_quad_in(f t)      { ret tw_ease(TW_QUAD_IN,     t); }
        fn f ease_quad_out(f t)     { ret tw_ease(TW_QUAD_OUT,    t); }
        fn f ease_quad_inout(f t)   { ret tw_ease(TW_QUAD_IO,     t); }
        fn f ease_cubic_in(f t)     { ret tw_ease(TW_CUBIC_IN,    t); }
        fn f ease_cubic_out(f t)    { ret tw_ease(TW_CUBIC_OUT,   t); }
        fn f ease_cubic_inout(f t)  { ret tw_ease(TW_CUBIC_IO,    t); }
        fn f ease_sine_in(f t)      { ret tw_ease(TW_SINE_IN,     t); }
        fn f ease_sine_out(f t)     { ret tw_ease(TW_SINE_OUT,    t); }
        fn f ease_sine_inout(f t)   { ret tw_ease(TW_SINE_IO,     t); }
        fn f ease_expo_in(f t)      { ret tw_ease(TW_EXPO_IN,     t); }
        fn f ease_expo_out(f t)     { ret tw_ease(TW_EXPO_OUT,    t); }
        fn f ease_expo_inout(f t)   { ret tw_ease(TW_EXPO_IO,     t); }
        fn f ease_back_in(f t)      { ret tw_ease(TW_BACK_IN,     t); }
        fn f ease_back_out(f t)     { ret tw_ease(TW_BACK_OUT,    t); }
        fn f ease_back_inout(f t)   { ret tw_ease(TW_BACK_IO,     t); }
        fn f ease_bounce_in(f t)    { ret tw_ease(TW_BOUNCE_IN,   t); }
        fn f ease_bounce_out(f t)   { ret tw_ease(TW_BOUNCE_OUT,  t); }
        fn f ease_bounce_inout(f t) { ret tw_ease(TW_BOUNCE_IO,   t); }
        fn f ease_elastic_in(f t)   { ret tw_ease(TW_ELASTIC_IN,  t); }
        fn f ease_elastic_out(f t)  { ret tw_ease(TW_ELASTIC_OUT, t); }
        fn f ease_elastic_inout(f t){ ret tw_ease(TW_ELASTIC_IO,  t); }

        fn v tween_init() { tw_init(); }

        fn v tween_update(f dt) { tw_update(dt); }

        fn i tween_start(f from, f to, f dur, i ease_id) {
            ret tw_start(from, to, dur, ease_id);
        }

        fn f tween_val(i slot) { ret tw_val(slot); }

        fn b tween_done(i slot) { ret tw_done(slot); }

        fn v tween_stop(i slot) { tw_stop(slot); }

        // === tilemap ===
        raw {
            #include <cstdint>
            #include <cstring>

            #define TM_MAXW   512
            #define TM_MAXH   512
            #define TM_TYPES   64

            struct TmState {
                int32_t  cols, rows;
                int32_t  tile_w, tile_h;
                float    cam_x, cam_y;
                uint8_t  grid[TM_MAXW * TM_MAXH];
                uint32_t colors[TM_TYPES];
            };

            static TmState tm;
            static bool    tm_ready = false;

            void tm_init(int32_t cols, int32_t rows, int32_t tw, int32_t th) {
                tm.cols   = cols   < TM_MAXW ? cols   : TM_MAXW;
                tm.rows   = rows   < TM_MAXH ? rows   : TM_MAXH;
                tm.tile_w = tw > 0 ? tw : 16;
                tm.tile_h = th > 0 ? th : 16;
                tm.cam_x  = 0.0f;
                tm.cam_y  = 0.0f;
                memset(tm.grid, 0, sizeof(tm.grid));
                memset(tm.colors, 0, sizeof(tm.colors));
                tm_ready = true;
            }

            void tm_set(int32_t col, int32_t row, int32_t id) {
                if (!tm_ready) return;
                if (col < 0 || col >= tm.cols || row < 0 || row >= tm.rows) return;
                tm.grid[row * tm.cols + col] = (uint8_t)(id < TM_TYPES ? id : 0);
            }

            int32_t tm_get(int32_t col, int32_t row) {
                if (!tm_ready) return 0;
                if (col < 0 || col >= tm.cols || row < 0 || row >= tm.rows) return 0;
                return (int32_t)tm.grid[row * tm.cols + col];
            }

            void tm_set_color(int32_t id, uint32_t col) {
                if (id >= 0 && id < TM_TYPES) tm.colors[id] = col;
            }

            uint32_t tm_get_color(int32_t id) {
                if (id < 0 || id >= TM_TYPES) return 0;
                return tm.colors[id];
            }

            void tm_cam(float wx, float wy) {
                tm.cam_x = wx;
                tm.cam_y = wy;
            }


            int32_t tm_world_to_col(float wx) { return (int32_t)(wx / (float)tm.tile_w); }

            int32_t tm_world_to_row(float wy) { return (int32_t)(wy / (float)tm.tile_h); }

            float tm_tile_to_wx(int32_t tc) { return (float)(tc * tm.tile_w); }

            float tm_tile_to_wy(int32_t tr) { return (float)(tr * tm.tile_h); }


            int32_t tm_get_cols()   { return tm.cols; }
            int32_t tm_get_rows()   { return tm.rows; }
            int32_t tm_get_tile_w() { return tm.tile_w; }
            int32_t tm_get_tile_h() { return tm.tile_h; }
                void    tm_set_tile_sz(int32_t tw, int32_t th) { if(tw>0) tm.tile_w=tw; if(th>0) tm.tile_h=th; }
                // Resize the logical grid without clearing data or colours.
                // Safe to call before regenerating with a larger noise region.
                void    tm_set_dims(int32_t c, int32_t r) {
                    if(c>=1&&c<=TM_MAXW) tm.cols=c;
                    if(r>=1&&r<=TM_MAXH) tm.rows=r;
                }
            float   tm_get_cam_x()  { return tm.cam_x; }
            float   tm_get_cam_y()  { return tm.cam_y; }


            static inline int32_t tm_clamp_i(int32_t v, int32_t lo, int32_t hi) {
                return v < lo ? lo : (v > hi ? hi : v);
            }
        }

        fn v tilemap_init(i cols, i rows, i tile_w, i tile_h) {
            tm_init(cols, rows, tile_w, tile_h);
        }

        fn v tilemap_set(i col, i row, i id) { tm_set(col, row, id); }

        fn i tilemap_get(i col, i row) { ret tm_get(col, row); }

        fn v tilemap_set_color(i id, u col) { tm_set_color(id, col); }

        fn u tilemap_get_color(i id) { ret tm_get_color(id); }

        fn v tilemap_cam(f wx, f wy) { tm_cam(wx, wy); }

        fn v tilemap_cam_centre(f wx, f wy, i screen_w, i screen_h) {
            tm_cam(wx - cast(f) screen_w * 0.5, wy - cast(f) screen_h * 0.5);
        }

        fn i tilemap_cols()   { ret tm_get_cols(); }
        fn i tilemap_rows()   { ret tm_get_rows(); }
        fn i tilemap_tile_w() { ret tm_get_tile_w(); }
        fn i tilemap_tile_h() { ret tm_get_tile_h(); }
        fn v tilemap_set_tile_size(i tw, i th) { tm_set_tile_sz(tw, th); }
        fn v tilemap_set_dims(i cols, i rows)  { tm_set_dims(cols, rows); }

        fn f tilemap_cam_x() { ret tm_get_cam_x(); }
        fn f tilemap_cam_y() { ret tm_get_cam_y(); }

        fn i tilemap_world_to_col(f wx) { ret tm_world_to_col(wx); }

        fn i tilemap_world_to_row(f wy) { ret tm_world_to_row(wy); }

        fn f tilemap_tile_to_wx(i tc) { ret tm_tile_to_wx(tc); }

        fn f tilemap_tile_to_wy(i tr) { ret tm_tile_to_wy(tr); }

        fn v tilemap_draw() {
            i tw = tilemap_tile_w();
            i th = tilemap_tile_h();
            f cx = tilemap_cam_x();
            f cy = tilemap_cam_y();
            i sw = win_width();
            i sh = win_height();


            i start_c = cast(i) cx / tw;
            i start_r = cast(i) cy / th;
            chk(start_c < 0) { start_c = 0; }
            chk(start_r < 0) { start_r = 0; }


            i end_c = start_c + sw / tw + 2;
            i end_r = start_r + sh / th + 2;
            chk(end_c > tilemap_cols()) { end_c = tilemap_cols(); }
            chk(end_r > tilemap_rows()) { end_r = tilemap_rows(); }

            i row = start_r;
            lp(row < end_r) {
                i col = start_c;
                lp(col < end_c) {
                    i id = tilemap_get(col, row);
                    u col_color = tilemap_get_color(id);
                    chk(col_color neq 0) {
                        i sx = col * tw - cast(i) cx;
                        i sy = row * th - cast(i) cy;
                        draw_rect_fill(sx, sy, tw, th, col_color);
                    }
                    col = col + 1;
                }
                row = row + 1;
            }
        }

        fn v tilemap_draw_bordered(i border_px, u border_col) {
            i tw = tilemap_tile_w();
            i th = tilemap_tile_h();
            f cx = tilemap_cam_x();
            f cy = tilemap_cam_y();
            i sw = win_width();
            i sh = win_height();

            i start_c = cast(i) cx / tw;
            i start_r = cast(i) cy / th;
            chk(start_c < 0) { start_c = 0; }
            chk(start_r < 0) { start_r = 0; }
            i end_c = start_c + sw / tw + 2;
            i end_r = start_r + sh / th + 2;
            chk(end_c > tilemap_cols()) { end_c = tilemap_cols(); }
            chk(end_r > tilemap_rows()) { end_r = tilemap_rows(); }

            i row = start_r;
            lp(row < end_r) {
                i col = start_c;
                lp(col < end_c) {
                    i id = tilemap_get(col, row);
                    u col_color = tilemap_get_color(id);
                    chk(col_color neq 0) {
                        i sx = col * tw - cast(i) cx;
                        i sy = row * th - cast(i) cy;
                        draw_rect_fill(sx + border_px, sy + border_px,
                                       tw - border_px, th - border_px, col_color);
                        chk(border_px > 0) {
                            draw_rect(sx, sy, tw, th, border_col);
                        }
                    }
                    col = col + 1;
                }
                row = row + 1;
            }
        }

        // === color_ext ===
        raw {
            #include <cmath>
            #include <cstdint>
            static uint32_t de_color_hsv(float h,float s,float v){
                h=fmodf(h,360.0f);if(h<0)h+=360.0f;
                float c=v*s,x=c*(1.0f-fabsf(fmodf(h/60.0f,2.0f)-1.0f)),m=v-c;
                float r=0,g=0,b=0;
                switch((int)(h/60.0f)%6){
                    case 0:r=c;g=x;b=0;break;case 1:r=x;g=c;b=0;break;
                    case 2:r=0;g=c;b=x;break;case 3:r=0;g=x;b=c;break;
                    case 4:r=x;g=0;b=c;break;default:r=c;g=0;b=x;break;
                }
                int ri=(int)((r+m)*255),gi=(int)((g+m)*255),bi=(int)((b+m)*255);
                if(ri>255)ri=255;if(gi>255)gi=255;if(bi>255)bi=255;
                if(ri<0)ri=0;if(gi<0)gi=0;if(bi<0)bi=0;
                return(uint32_t)((ri<<16)|(gi<<8)|bi);
            }
            static void de_color_to_hsv(uint32_t col,float*h,float*s,float*v){
                float r=((col>>16)&0xFF)/255.0f,g=((col>>8)&0xFF)/255.0f,b=(col&0xFF)/255.0f;
                float mx=r>g?(r>b?r:b):(g>b?g:b),mn=r<g?(r<b?r:b):(g<b?g:b),d=mx-mn;
                *v=mx;*s=(mx>0.0001f)?d/mx:0.0f;
                if(d<0.0001f){*h=0;return;}
                if(mx==r)*h=60.0f*fmodf((g-b)/d,6.0f);
                else if(mx==g)*h=60.0f*((b-r)/d+2.0f);
                else *h=60.0f*((r-g)/d+4.0f);
                if(*h<0)*h+=360.0f;
            }
            uint32_t de_color_hsv_pub(float h,float s,float v){return de_color_hsv(h,s,v);}
            uint32_t de_color_hue_shift(uint32_t c,float deg){float h,s,v;de_color_to_hsv(c,&h,&s,&v);return de_color_hsv(h+deg,s,v);}
            uint32_t de_color_saturate(uint32_t c,float a){float h,s,v;de_color_to_hsv(c,&h,&s,&v);s+=a;if(s>1)s=1;if(s<0)s=0;return de_color_hsv(h,s,v);}
            uint32_t de_color_brighten(uint32_t c,float a){float h,s,v;de_color_to_hsv(c,&h,&s,&v);v+=a;if(v>1)v=1;if(v<0)v=0;return de_color_hsv(h,s,v);}
        }
        fn u color_hsv(f h, f sv, f vv)        { ret de_color_hsv_pub(h, sv, vv); }
        fn u color_hue_shift(u col, f degrees) { ret de_color_hue_shift(col, degrees); }
        fn u color_saturate(u col, f amount)   { ret de_color_saturate(col, amount); }
        fn u color_brighten(u col, f amount)   { ret de_color_brighten(col, amount); }

        // === sprite ===
        fn v draw_sprite(u[] px, i pw, i fx, i fy, i fw, i fh, i dx, i dy, i sc, b flip_h, b flip_v) {
            i row = 0;
            lp(row < fh) {
                i col = 0;
                lp(col < fw) {
                    i src_col = col; i src_row = row;
                    chk(flip_h) { src_col = fw - 1 - col; }
                    chk(flip_v) { src_row = fh - 1 - row; }
                    u pxcol = px[(fy + src_row) * pw + (fx + src_col)];
                    i dest_x = dx + col * sc; i dest_y = dy + row * sc;
                    chk(sc lte 1) { win_set_pixel(dest_x, dest_y, pxcol); }
                    el { draw_rect_fill(dest_x, dest_y, sc, sc, pxcol); }
                    col++;
                }
                row++;
            }
        }
        fn v draw_sprite_key(u[] px, i pw, i fx, i fy, i fw, i fh, i dx, i dy, i sc, b flip_h, b flip_v, u key) {
            i row = 0;
            lp(row < fh) {
                i col = 0;
                lp(col < fw) {
                    i src_col = col; i src_row = row;
                    chk(flip_h) { src_col = fw - 1 - col; }
                    chk(flip_v) { src_row = fh - 1 - row; }
                    u pxcol = px[(fy + src_row) * pw + (fx + src_col)];
                    chk(pxcol neq key) {
                        i dest_x = dx + col * sc; i dest_y = dy + row * sc;
                        chk(sc lte 1) { win_set_pixel(dest_x, dest_y, pxcol); }
                        el { draw_rect_fill(dest_x, dest_y, sc, sc, pxcol); }
                    }
                    col++;
                }
                row++;
            }
        }

        // === particles ===
        raw {
            #include <cmath>
            #include <cstdint>
            static const int DE_PAR_MAX=512;
            struct DeParticle{float x,y,vx,vy,life,max_life,size;uint32_t col;bool alive;};
            static DeParticle de_particles[DE_PAR_MAX];
            static bool de_par_ready=false;
            static void de_par_do_init_internal(){for(int i=0;i<DE_PAR_MAX;i++)de_particles[i].alive=false;de_par_ready=true;}
            static int de_par_alloc(){if(!de_par_ready)de_par_do_init_internal();for(int i=0;i<DE_PAR_MAX;i++)if(!de_particles[i].alive)return i;return 0;}
            void de_par_do_init(){de_par_do_init_internal();}
            void de_par_emit(float x,float y,float vx,float vy,float life,float size,uint32_t col){
                if(!de_par_ready)de_par_do_init_internal();
                int i=de_par_alloc();
                de_particles[i]={x,y,vx,vy,life,life,size,col,true};
            }
            void de_par_burst(float x,float y,int count,float speed,float life,float size,uint32_t col){
                if(!de_par_ready)de_par_do_init_internal();
                static uint32_t rng=0xBEEF1234u;
                for(int k=0;k<count;k++){
                    rng=rng*1664525u+1013904223u;
                    float ang=((float)(rng>>16)/65535.0f)*6.28318530f;
                    float spd=speed*(0.5f+0.5f*(float)(rng&0xFFFF)/65535.0f);
                    de_par_emit(x,y,cosf(ang)*spd,sinf(ang)*spd,life,size,col);
                }
            }
            void de_par_burst_ring(float x,float y,int count,float speed,float life,float size,uint32_t col){
                if(!de_par_ready)de_par_do_init_internal();
                for(int k=0;k<count;k++){
                    float ang=(float)k/(float)count*6.28318530f;
                    de_par_emit(x,y,cosf(ang)*speed,sinf(ang)*speed,life,size,col);
                }
            }
            void de_par_update(float dt){
                if(!de_par_ready)return;
                for(int i=0;i<DE_PAR_MAX;i++){
                    if(!de_particles[i].alive)continue;
                    de_particles[i].x+=de_particles[i].vx*dt;
                    de_particles[i].y+=de_particles[i].vy*dt;
                    de_particles[i].vx*=0.95f;de_particles[i].vy*=0.95f;
                    de_particles[i].life-=dt;
                    if(de_particles[i].life<=0)de_particles[i].alive=false;
                }
            }
            void de_par_draw(){
                if(!de_par_ready)return;
                for(int i=0;i<DE_PAR_MAX;i++){
                    if(!de_particles[i].alive)continue;
                    float alpha=de_particles[i].life/de_particles[i].max_life;
                    uint32_t col=de_particles[i].col;
                    uint8_t r=(uint8_t)(((col>>16)&0xFF)*alpha);
                    uint8_t g=(uint8_t)(((col>>8)&0xFF)*alpha);
                    uint8_t b=(uint8_t)((col&0xFF)*alpha);
                    uint32_t fc=((uint32_t)r<<16)|((uint32_t)g<<8)|b;
                    int px=(int)de_particles[i].x,py=(int)de_particles[i].y,sz=(int)de_particles[i].size;
                    if(sz<=1)de_win_set_pixel(px,py,fc);
                    else for(int dy=0;dy<sz;dy++)for(int dx=0;dx<sz;dx++)de_win_set_pixel(px+dx,py+dy,fc);
                }
            }
            void de_par_clear(){for(int i=0;i<DE_PAR_MAX;i++)de_particles[i].alive=false;}
            int32_t de_par_count(){int32_t n=0;for(int i=0;i<DE_PAR_MAX;i++)if(de_particles[i].alive)n++;return n;}
        }
        fn v particles_init()   { de_par_do_init(); }
        fn v particles_update(f dt) { de_par_update(dt); }
        fn v particles_draw()   { de_par_draw(); }
        fn v particles_clear()  { de_par_clear(); }
        fn i particles_count()  { ret de_par_count(); }
        fn v particles_emit(f x, f y, f vx, f vy, f life, f sz, u col) { de_par_emit(x,y,vx,vy,life,sz,col); }
        fn v particles_burst(f x, f y, i count, f speed, f life, f sz, u col) { de_par_burst(x,y,count,speed,life,sz,col); }
        fn v particles_burst_ring(f x, f y, i count, f speed, f life, f sz, u col) { de_par_burst_ring(x,y,count,speed,life,sz,col); }

        // === ui ===
        raw {
            #include <cstdint>
            static int32_t de_ui_mx=0,de_ui_my=0;
            static bool de_ui_pressed=false,de_ui_held=false;
            void de_ui_begin(int32_t mx,int32_t my,bool pressed,bool held){de_ui_mx=mx;de_ui_my=my;de_ui_pressed=pressed;de_ui_held=held;}
            bool de_ui_hit(int32_t x,int32_t y,int32_t w,int32_t h){return de_ui_mx>=x&&de_ui_mx<x+w&&de_ui_my>=y&&de_ui_my<y+h;}
            bool de_ui_clicked(int32_t x,int32_t y,int32_t w,int32_t h){return de_ui_pressed&&de_ui_hit(x,y,w,h);}
            bool de_ui_held_on(int32_t x,int32_t y,int32_t w,int32_t h){return de_ui_held&&de_ui_hit(x,y,w,h);}
        }
        fn v ui_begin(i mx, i my, b pressed, b held) { de_ui_begin(mx, my, pressed, held); }
        fn b ui_hovered(i x, i y, i w, i h)          { ret de_ui_hit(x, y, w, h); }
        fn b ui_button(i x, i y, i w, i h, s label, i sc, u col_bg, u col_border, u col_text) {
            b hov=de_ui_hit(x,y,w,h); b pressed=de_ui_held_on(x,y,w,h);
            u bg=col_bg;
            chk(hov and not pressed) { bg=color_brighten(col_bg, 0.12); }
            chk(pressed)             { bg=color_brighten(col_bg, -0.12); }
            draw_rect_fill(x,y,w,h,bg);
            draw_rect(x,y,w,h,col_border);
            i tx=x+(w-len(label)*font_char_w(sc))/2;
            i ty=y+(h-font_char_h(sc))/2;
            draw_text(tx,ty,label,sc,col_text);
            ret de_ui_clicked(x,y,w,h);
        }
        fn v ui_label(i x, i y, s text, i sc, u col) { draw_text(x, y, text, sc, col); }
        fn v ui_panel(i x, i y, i w, i h, u col_bg, u col_border) {
            draw_rect_fill(x,y,w,h,col_bg); draw_rect(x,y,w,h,col_border);
        }
        fn v ui_bar(i x, i y, i w, i h, f t, u col_bg, u col_fill) {
            draw_rect_fill(x,y,w,h,col_bg);
            chk(t > 0.0) {
                i fw=cast(i)(cast(f)w*t);
                chk(fw>w){fw=w;} chk(fw>0){draw_rect_fill(x,y,fw,h,col_fill);}
            }
            draw_rect(x,y,w,h,color_darken(col_fill,0.3));
        }
        fn v ui_bar_label(i x, i y, i w, i h, f t, s label, i sc, u col_bg, u col_fill, u col_text) {
            ui_bar(x,y,w,h,t,col_bg,col_fill);
            i tx=x+(w-len(label)*font_char_w(sc))/2;
            i ty=y+(h-font_char_h(sc))/2;
            draw_text(tx,ty,label,sc,col_text);
        }
        fn f ui_slider(i x, i y, i w, i h, f val, f min_v, f max_v, u col_bg, u col_fill) {
            f cur = val;
            chk(cur lt min_v) { cur = min_v; }
            chk(cur gt max_v) { cur = max_v; }

            b hov = ui_hovered(x, y, w, h);
            b held = input_mouse_held(MouseBtn.BTN_LEFT);

            chk(hov and held) {
                f nx = cast(f)(input_mouse_x() - x) / cast(f)w;
                chk(nx lt 0.0) { nx = 0.0; }
                chk(nx gt 1.0) { nx = 1.0; }
                cur = min_v + nx * (max_v - min_v);
            }

            f t = (cur - min_v) / (max_v - min_v);
            draw_rect_fill(x, y, w, h, col_bg);
            i fw = cast(i)(cast(f)w * t);
            chk(fw gt w) { fw = w; }
            chk(fw gt 0) { draw_rect_fill(x, y, fw, h, col_fill); }
            draw_rect(x, y, w, h, color_darken(col_fill, 0.3));

            ret cur;
        }


        // === timers ===
        raw {
            #include <cstdint>
            static const int DE_TIMER_MAX = 16;
            struct DeTimer { float duration, remaining; bool active; };
            static DeTimer de_timers[DE_TIMER_MAX] = {};

            void    de_timer_set(int slot, float dur) {
                if (slot<0||slot>=DE_TIMER_MAX) return;
                de_timers[slot] = {dur > 0.0f ? dur : 0.0f,
                                   dur > 0.0f ? dur : 0.0f, true};
            }
            bool    de_timer_tick(int slot, float dt) {
                if (slot<0||slot>=DE_TIMER_MAX||!de_timers[slot].active) return false;
                if (de_timers[slot].remaining <= 0.0f) return false;
                de_timers[slot].remaining -= dt;
                if (de_timers[slot].remaining <= 0.0f) {
                    de_timers[slot].remaining = 0.0f;
                    return true;
                }
                return false;
            }
            bool    de_timer_done(int slot)  { return slot>=0&&slot<DE_TIMER_MAX && de_timers[slot].active && de_timers[slot].remaining<=0.0f; }
            bool    de_timer_active(int slot){ return slot>=0&&slot<DE_TIMER_MAX && de_timers[slot].active && de_timers[slot].remaining>0.0f; }
            void    de_timer_reset(int slot) { if (slot>=0&&slot<DE_TIMER_MAX) de_timers[slot].remaining=de_timers[slot].duration; }
            void    de_timer_stop(int slot)  { if (slot>=0&&slot<DE_TIMER_MAX) de_timers[slot].active=false; }
            float   de_timer_remaining(int slot)  { return (slot>=0&&slot<DE_TIMER_MAX)?de_timers[slot].remaining:0.0f; }
            float   de_timer_elapsed(int slot) {
                if (slot<0||slot>=DE_TIMER_MAX) return 0.0f;
                return de_timers[slot].duration - de_timers[slot].remaining;
            }
            float   de_timer_fraction(int slot) {
                if (slot<0||slot>=DE_TIMER_MAX||de_timers[slot].duration<=0.0f) return 1.0f;
                float fr = 1.0f - de_timers[slot].remaining / de_timers[slot].duration;
                return fr < 0.0f ? 0.0f : (fr > 1.0f ? 1.0f : fr);
            }
        }

        fn v timer_set(i slot, f dur)        { de_timer_set(slot, dur); }
        fn b timer_tick(i slot, f dt)        { ret de_timer_tick(slot, dt); }
        fn b timer_done(i slot)              { ret de_timer_done(slot); }
        fn b timer_active(i slot)            { ret de_timer_active(slot); }
        fn v timer_reset(i slot)             { de_timer_reset(slot); }
        fn v timer_stop(i slot)              { de_timer_stop(slot); }
        fn f timer_remaining(i slot)         { ret de_timer_remaining(slot); }
        fn f timer_elapsed(i slot)           { ret de_timer_elapsed(slot); }
        fn f timer_fraction(i slot)          { ret de_timer_fraction(slot); }

        // === camera ===
        raw {
            #include <cmath>
            #include <cstdint>
            struct DeCamera { float x=0,y=0,zoom=1.0f; int vp_w=800,vp_h=600; };
            static DeCamera de_cam;

            void  de_cam_init(int w,int h)            { de_cam.vp_w=w;de_cam.vp_h=h;de_cam.zoom=1.0f;de_cam.x=0;de_cam.y=0; }
            void  de_cam_set(float x,float y)         { de_cam.x=x;de_cam.y=y; }
            void  de_cam_move(float dx,float dy)      { de_cam.x+=dx;de_cam.y+=dy; }
            void  de_cam_zoom_set(float z)            { if(z>0.01f) de_cam.zoom=z; }
            void  de_cam_zoom_by(float factor)        { de_cam.zoom*=factor; if(de_cam.zoom<0.01f)de_cam.zoom=0.01f; }
            void  de_cam_follow(float tx,float ty,float speed,float dt) {
                float dx=tx-de_cam.x,dy=ty-de_cam.y;
                float dist=sqrtf(dx*dx+dy*dy);
                float move=speed*dt;
                if(dist<=move||dist<0.001f){de_cam.x=tx;de_cam.y=ty;}
                else{de_cam.x+=dx/dist*move;de_cam.y+=dy/dist*move;}
            }
            float de_cam_get_x()    { return de_cam.x; }
            float de_cam_get_y()    { return de_cam.y; }
            float de_cam_get_zoom() { return de_cam.zoom; }
            float de_cam_wtsx(float wx) { return (wx-de_cam.x)*de_cam.zoom+(float)de_cam.vp_w*0.5f; }
            float de_cam_wtsy(float wy) { return (wy-de_cam.y)*de_cam.zoom+(float)de_cam.vp_h*0.5f; }
            float de_cam_stwx(float sx) { return (sx-(float)de_cam.vp_w*0.5f)/de_cam.zoom+de_cam.x; }
            float de_cam_stwy(float sy) { return (sy-(float)de_cam.vp_h*0.5f)/de_cam.zoom+de_cam.y; }
            bool  de_cam_visible(float wx,float wy,float margin) {
                float sx=de_cam_wtsx(wx),sy=de_cam_wtsy(wy);
                return sx>=-margin&&sx<=(float)de_cam.vp_w+margin&&
                       sy>=-margin&&sy<=(float)de_cam.vp_h+margin;
            }
        }

        fn v cam_init(i w, i h)                      { de_cam_init(w, h); }
        fn v cam_set(f x, f y)                       { de_cam_set(x, y); }
        fn v cam_move(f dx, f dy)                    { de_cam_move(dx, dy); }
        fn v cam_zoom_set(f zv)                      { de_cam_zoom_set(zv); }
        fn v cam_zoom_by(f factor)                   { de_cam_zoom_by(factor); }
        fn v cam_follow(f tx, f ty, f speed, f dt)   { de_cam_follow(tx, ty, speed, dt); }
        fn f cam_x()                                 { ret de_cam_get_x(); }
        fn f cam_y()                                 { ret de_cam_get_y(); }
        fn f cam_zoom()                              { ret de_cam_get_zoom(); }
        fn i cam_to_screen_x(f wx)                  { ret cast(i) de_cam_wtsx(wx); }
        fn i cam_to_screen_y(f wy)                  { ret cast(i) de_cam_wtsy(wy); }
        fn f cam_to_world_x(f sx)                   { ret de_cam_stwx(sx); }
        fn f cam_to_world_y(f sy)                   { ret de_cam_stwy(sy); }
        fn b cam_visible(f wx, f wy, f margin)       { ret de_cam_visible(wx, wy, margin); }

        // === fmt_float ===
        raw {
            #include <cstdio>
            #include <string>
            std::string de_fmt_f(float val, int decimals) {
                if (decimals < 0) decimals = 0;
                if (decimals > 10) decimals = 10;
                char buf[64];
                snprintf(buf, sizeof(buf), "%.*f", decimals, (double)val);
                return std::string(buf);
            }
        }

        fn s fmt_f(f val, i decimals)  { ret de_fmt_f(val, decimals); }

        fn i draw_float(i x, i y, f val, i decimals, i sc, u col) {
            s sv = fmt_f(val, decimals);
            ret draw_text(x, y, sv, sc, col);
        }

        // === draw_extras ===
        raw {
            #include <cmath>
            #include <cstdint>

            static void de_arc_line(int x0,int y0,int x1,int y1,uint32_t col) {
                int dx=abs(x1-x0),dy=abs(y1-y0);
                int sx=x0<x1?1:-1,sy=y0<y1?1:-1,err=dx-dy;
                for(;;) {
                    de_win_set_pixel(x0,y0,col);
                    if(x0==x1&&y0==y1) break;
                    int e2=err*2;
                    if(e2>-dy){err-=dy;x0+=sx;}
                    if(e2< dx){err+=dx;y0+=sy;}
                }
            }

            void de_draw_arc(int cx,int cy,int r,float a0,float a1,uint32_t col,int steps) {
                if(steps<2) steps=2;
                float step=(a1-a0)/(float)(steps-1);
                int px=cx+(int)(cosf(a0)*r), py=cy+(int)(sinf(a0)*r);
                for(int i=1;i<steps;i++){
                    float a=a0+step*i;
                    int nx=cx+(int)(cosf(a)*r), ny=cy+(int)(sinf(a)*r);
                    de_arc_line(px,py,nx,ny,col);
                    px=nx; py=ny;
                }
            }

            void de_draw_arc_fill(int cx,int cy,int r,float a0,float a1,uint32_t col,int steps) {
                if(steps<2) steps=2;
                float step=(a1-a0)/(float)(steps-1);
                int px=cx+(int)(cosf(a0)*r), py=cy+(int)(sinf(a0)*r);
                for(int i=1;i<steps;i++){
                    float a=a0+step*i;
                    int nx=cx+(int)(cosf(a)*r), ny=cy+(int)(sinf(a)*r);
                    // filled: draw triangle fan from center
                    // scanline the triangle (cx,cy)-(px,py)-(nx,ny)
                    int ax=cx,ay=cy,bx=px,by=py,ex=nx,ey=ny;
                    // sort by y
                    if(ay>by){int t;t=ax;ax=bx;bx=t;t=ay;ay=by;by=t;}
                    if(ay>ey){int t;t=ax;ax=ex;ex=t;t=ay;ay=ey;ey=t;}
                    if(by>ey){int t;t=bx;bx=ex;ex=t;t=by;by=ey;ey=t;}
                    int dy02=ey-ay; if(dy02==0) { px=nx;py=ny;continue; }
                    for(int y=ay;y<=ey;y++){
                        int lx2=ax+(ex-ax)*(y-ay)/dy02;
                        int rx2=lx2;
                        int dy01=by-ay,dy12=ey-by;
                        if(y<=by&&dy01>0) lx2=ax+(bx-ax)*(y-ay)/dy01;
                        else if(dy12>0)   lx2=bx+(ex-bx)*(y-by)/dy12;
                        if(lx2>rx2){int t=lx2;lx2=rx2;rx2=t;}
                        for(int xv=lx2;xv<=rx2;xv++) de_win_set_pixel(xv,y,col);
                    }
                    px=nx; py=ny;
                }
            }

            void de_draw_ring(int cx,int cy,int ro,int ri,uint32_t col) {
                for(int dy=-ro;dy<=ro;dy++){
                    float dy2=(float)(dy*dy);
                    float ro2=(float)(ro*ro);
                    if(dy2>ro2) continue;
                    int ox=(int)sqrtf(ro2-dy2);
                    int x0=cx-ox,x1=cx+ox;
                    int abs_dy=dy<0?-dy:dy;
                    if(ri>0&&abs_dy<ri){
                        float ri2=(float)(ri*ri)-dy2;
                        int ix=(ri2>0.0f)?(int)sqrtf(ri2):0;
                        for(int xv=x0;xv<=cx-ix-1;xv++) de_win_set_pixel(xv,cy+dy,col);
                        for(int xv=cx+ix+1;xv<=x1;xv++) de_win_set_pixel(xv,cy+dy,col);
                    } else {
                        for(int xv=x0;xv<=x1;xv++) de_win_set_pixel(xv,cy+dy,col);
                    }
                }
            }
        }

        fn v draw_arc(i cx, i cy, i r, f a0, f a1, i steps, u col) {
            de_draw_arc(cx, cy, r, a0, a1, col, steps);
        }

        fn v draw_arc_fill(i cx, i cy, i r, f a0, f a1, i steps, u col) {
            de_draw_arc_fill(cx, cy, r, a0, a1, col, steps);
        }

        fn v draw_ring(i cx, i cy, i r_outer, i r_inner, u col) {
            de_draw_ring(cx, cy, r_outer, r_inner, col);
        }

        fn v draw_poly(i[] xs, i[] ys, u col) {
            i n = arr_size(xs);
            chk(n < 2) { ret; }
            i k = 0;
            lp(k < n) {
                i nx = (k + 1) % n;
                draw_line(xs[k], ys[k], xs[nx], ys[nx], col);
                k++;
            }
        }

        fn v draw_poly_fill(i[] xs, i[] ys, u col) {
            i n = arr_size(xs);
            chk(n < 3) { ret; }
            i k = 1;
            lp(k < n - 1) {
                draw_tri_fill(xs[0], ys[0], xs[k], ys[k], xs[k+1], ys[k+1], col);
                k++;
            }
        }

        // === procgen ===

        raw {
            // ---- heightmap ----
            static float    tg_hmap[256*256];
            static int32_t  tg_hcols = 0, tg_hrows = 0;

            void  tg_set_dims(int c,int r){ tg_hcols=c; tg_hrows=r; }
            void  tg_set_h(int c,int r,float v){
                if(c>=0&&c<tg_hcols&&r>=0&&r<tg_hrows) tg_hmap[r*tg_hcols+c]=v;
            }
            float tg_get_h(int c,int r){
                if(c<0||c>=tg_hcols||r<0||r>=tg_hrows) return 0.0f;
                return tg_hmap[r*tg_hcols+c];
            }
            void tg_normalize(){
                int n=tg_hcols*tg_hrows; if(n<=0) return;
                float mn=tg_hmap[0],mx=tg_hmap[0];
                for(int k=1;k<n;k++){ if(tg_hmap[k]<mn)mn=tg_hmap[k]; if(tg_hmap[k]>mx)mx=tg_hmap[k]; }
                float rng=mx-mn; if(rng<1e-7f)rng=1.0f;
                for(int k=0;k<n;k++) tg_hmap[k]=(tg_hmap[k]-mn)/rng;
            }
            int32_t tg_majority4(int32_t a,int32_t b2,int32_t c2,int32_t d2){
                int32_t v[4]={a,b2,c2,d2},best=v[0],bc=0;
                for(int i=0;i<4;i++){ int ct=0; for(int j=0;j<4;j++) if(v[j]==v[i])ct++; if(ct>bc){bc=ct;best=v[i];} }
                return best;
            }

            // ---- custom tilemap ----
            static const int CTM_CAP=256*256;
            static int32_t ctm_tp[CTM_CAP],ctm_vr[CTM_CAP],ctm_fl[CTM_CAP],ctm_da[CTM_CAP];
            static int32_t ctm_nc=0,ctm_nr=0,ctm_tw=20,ctm_th=20;
            static float   ctm_cx=0.0f,ctm_cy=0.0f;
            // iterator state
            static int32_t ctm_it_c=0,ctm_it_r=0,ctm_it_sw=0,ctm_it_sh=0;
            static bool    ctm_it_started=false;

            static bool    ctm_ok(int c,int r){ return c>=0&&c<ctm_nc&&r>=0&&r<ctm_nr; }
            static int32_t ctm_ix(int c,int r){ return r*ctm_nc+c; }

            void ctm_do_init(int c,int r,int tw,int th){
                ctm_nc=c;ctm_nr=r;ctm_tw=tw;ctm_th=th;ctm_cx=0;ctm_cy=0;
                int n=c*r; for(int k=0;k<n;k++){ctm_tp[k]=ctm_vr[k]=ctm_fl[k]=ctm_da[k]=0;}
            }
            void    ctm_do_set(int c,int r,int tp,int vr,int fl,int da){
                if(!ctm_ok(c,r))return; int k=ctm_ix(c,r);
                ctm_tp[k]=tp;ctm_vr[k]=vr;ctm_fl[k]=fl;ctm_da[k]=da;
            }
            int32_t ctm_gtp(int c,int r){ return ctm_ok(c,r)?ctm_tp[ctm_ix(c,r)]:0; }
            int32_t ctm_gvr(int c,int r){ return ctm_ok(c,r)?ctm_vr[ctm_ix(c,r)]:0; }
            int32_t ctm_gfl(int c,int r){ return ctm_ok(c,r)?ctm_fl[ctm_ix(c,r)]:0; }
            int32_t ctm_gda(int c,int r){ return ctm_ok(c,r)?ctm_da[ctm_ix(c,r)]:0; }
            void    ctm_stp(int c,int r,int v){ if(ctm_ok(c,r))ctm_tp[ctm_ix(c,r)]=v; }
            void    ctm_svr(int c,int r,int v){ if(ctm_ok(c,r))ctm_vr[ctm_ix(c,r)]=v; }
            void    ctm_sfl(int c,int r,int v){ if(ctm_ok(c,r))ctm_fl[ctm_ix(c,r)]=v; }
            void    ctm_sda(int c,int r,int v){ if(ctm_ok(c,r))ctm_da[ctm_ix(c,r)]=v; }
            void    ctm_cam(float x,float y){ ctm_cx=x; ctm_cy=y; }
            float   ctm_gcx(){ return ctm_cx; }
            float   ctm_gcy(){ return ctm_cy; }
            int32_t ctm_cols(){ return ctm_nc; }
            int32_t ctm_rows(){ return ctm_nr; }
            int32_t ctm_gtw() { return ctm_tw; }
            int32_t ctm_gth() { return ctm_th; }
            int32_t ctm_sx(int c){ return (int32_t)((float)c*(float)ctm_tw-ctm_cx); }
            int32_t ctm_sy(int r){ return (int32_t)((float)r*(float)ctm_th-ctm_cy); }
            bool    ctm_vis(int c,int r,int sw,int sh){
                int32_t sx=(int32_t)((float)c*(float)ctm_tw-ctm_cx);
                int32_t sy=(int32_t)((float)r*(float)ctm_th-ctm_cy);
                return sx+ctm_tw>0&&sx<sw&&sy+ctm_th>0&&sy<sh;
            }
            int32_t ctm_wtc(float wx){ return (int32_t)(wx/(float)ctm_tw); }
            int32_t ctm_wtr(float wy){ return (int32_t)(wy/(float)ctm_th); }
            float   ctm_ttx(int c)   { return (float)c*(float)ctm_tw; }
            float   ctm_tty(int r)   { return (float)r*(float)ctm_th; }

            void ctm_fill_rect(int32_t c1, int32_t r1, int32_t c2, int32_t r2, int32_t tp, int32_t vr, int32_t fl, int32_t da) {
                int32_t min_c = c1 < c2 ? c1 : c2;
                int32_t max_c = c1 > c2 ? c1 : c2;
                int32_t min_r = r1 < r2 ? r1 : r2;
                int32_t max_r = r1 > r2 ? r1 : r2;
                for (int32_t r = min_r; r <= max_r; r++) {
                    for (int32_t c = min_c; c <= max_c; c++) {
                        ctm_do_set(c, r, tp, vr, fl, da);
                    }
                }
            }

            void ctm_fill_circle(int32_t cx, int32_t cy, int32_t radius, int32_t tp, int32_t vr, int32_t fl, int32_t da) {
                for (int32_t r = cy - radius; r <= cy + radius; r++) {
                    for (int32_t c = cx - radius; c <= cx + radius; c++) {
                        int32_t dx = c - cx;
                        int32_t dy = r - cy;
                        if (dx * dx + dy * dy <= radius * radius) {
                            ctm_do_set(c, r, tp, vr, fl, da);
                        }
                    }
                }
            }

            // iterator: begin scan of visible cells
            void ctm_iter_begin(int sw, int sh){
                ctm_it_sw=sw; ctm_it_sh=sh;
                ctm_it_c=-1; ctm_it_r=0; ctm_it_started=true;
            }
            // advance to next visible cell; returns true while more remain
            bool ctm_iter_next(){
                if(!ctm_it_started) return false;
                while(true){
                    ctm_it_c++;
                    if(ctm_it_c>=ctm_nc){ ctm_it_c=0; ctm_it_r++; }
                    if(ctm_it_r>=ctm_nr){ ctm_it_started=false; return false; }
                    if(ctm_vis(ctm_it_c,ctm_it_r,ctm_it_sw,ctm_it_sh)) return true;
                }
            }
            int32_t ctm_ic()  { return ctm_it_c; }
            int32_t ctm_ir()  { return ctm_it_r; }
            int32_t ctm_isx() { return ctm_sx(ctm_it_c); }
            int32_t ctm_isy() { return ctm_sy(ctm_it_r); }
            int32_t ctm_itp() { return ctm_gtp(ctm_it_c,ctm_it_r); }
            int32_t ctm_ivr() { return ctm_gvr(ctm_it_c,ctm_it_r); }
            int32_t ctm_ifl() { return ctm_gfl(ctm_it_c,ctm_it_r); }
            int32_t ctm_ida() { return ctm_gda(ctm_it_c,ctm_it_r); }

            // ---- dungeon ----
            static const int DG_CAP=64;
            struct DgRoom { int32_t x,y,w,h; };
            static DgRoom  dg_rm[64];
            static int32_t dg_rct=0,dg_mc=0,dg_mr=0,dg_flr=0,dg_wll=1;

            void    dg_init(int c,int r,int fl,int wl){ dg_mc=c;dg_mr=r;dg_flr=fl;dg_wll=wl;dg_rct=0; }
            int32_t dg_mc_get()  { return dg_mc; }
            int32_t dg_mr_get()  { return dg_mr; }
            int32_t dg_flr_get() { return dg_flr; }
            int32_t dg_rct_get() { return dg_rct; }
            int32_t dg_rx(int k) { return k>=0&&k<dg_rct?dg_rm[k].x:0; }
            int32_t dg_ry(int k) { return k>=0&&k<dg_rct?dg_rm[k].y:0; }
            int32_t dg_rw(int k) { return k>=0&&k<dg_rct?dg_rm[k].w:0; }
            int32_t dg_rh(int k) { return k>=0&&k<dg_rct?dg_rm[k].h:0; }
            bool    dg_overlap(int ax,int ay,int aw,int ah,int bx,int by,int bw,int bh){
                return ax-1<bx+bw&&ax+aw+1>bx&&ay-1<by+bh&&ay+ah+1>by;
            }
            bool dg_try(int x,int y,int w,int h){
                if(x<1||y<1||x+w>=dg_mc-1||y+h>=dg_mr-1) return false;
                if(dg_rct>=DG_CAP) return false;
                for(int k=0;k<dg_rct;k++)
                    if(dg_overlap(x,y,w,h,dg_rm[k].x,dg_rm[k].y,dg_rm[k].w,dg_rm[k].h)) return false;
                dg_rm[dg_rct++]={x,y,w,h}; return true;
            }
        }

        // ---- Heightmap ----

        fn v tilegen_heightmap(i cols, i rows, f scale, i oct, f lac, f gain, f ox, f oy) {
            tg_set_dims(cols, rows);
            i row = 0;
            lp (row lt rows) {
                i col = 0;
                lp (col lt cols) {
                    tg_set_h(col, row, fnoise2((ox + cast(f)col)*scale, (oy + cast(f)row)*scale, oct, lac, gain));
                    col++;
                }
                row++;
            }
            tg_normalize();
        }

        fn f tilegen_height_at(i col, i row) { ret tg_get_h(col, row); }

        fn v tilegen_apply(f[] thresholds, i[] tile_ids) {
            i rows = tilemap_rows();
            i cols = tilemap_cols();
            i row = 0;
            lp (row lt rows) {
                i col = 0;
                lp (col lt cols) {
                    f hv = tg_get_h(col, row);
                    i tid = tile_ids[arr_size(tile_ids) - 1];
                    i k = 0;
                    lp (k lt arr_size(thresholds)) {
                        chk (hv lt thresholds[k]) { tid = tile_ids[k]; brk; }
                        k++;
                    }
                    tilemap_set(col, row, tid);
                    col++;
                }
                row++;
            }
        }

        fn v tilegen_smooth_majority(i passes) {
            i cols = tilemap_cols();
            i rows = tilemap_rows();
            i pass = 0;
            lp (pass lt passes) {
                i row = 1;
                lp (row lt rows - 1) {
                    i col = 1;
                    lp (col lt cols - 1) {
                        i tn = tilemap_get(col, row-1);
                        i ts = tilemap_get(col, row+1);
                        i te = tilemap_get(col+1, row);
                        i tw = tilemap_get(col-1, row);
                        tilemap_set(col, row, tg_majority4(tn, ts, te, tw));
                        col++;
                    }
                    row++;
                }
                pass++;
            }
        }

        fn v tilegen_smooth_cellular(i passes, i birth, i death_lim, i solid_id, i empty_id) {
            i cols = tilemap_cols();
            i rows = tilemap_rows();
            i pass = 0;
            lp (pass lt passes) {
                i row = 1;
                lp (row lt rows - 1) {
                    i col = 1;
                    lp (col lt cols - 1) {
                        i nsolid = 0;
                        i dr = -1;
                        lp (dr lte 1) {
                            i dc = -1;
                            lp (dc lte 1) {
                                chk (not (dr eq 0 and dc eq 0)) {
                                    chk (tilemap_get(col+dc, row+dr) eq solid_id) { nsolid++; }
                                }
                                dc++;
                            }
                            dr++;
                        }
                        i cur = tilemap_get(col, row);
                        chk (cur eq solid_id) { chk (nsolid lt death_lim) { tilemap_set(col, row, empty_id); } }
                        el                    { chk (nsolid gte birth)    { tilemap_set(col, row, solid_id); } }
                        col++;
                    }
                    row++;
                }
                pass++;
            }
        }

        fn i tilegen_neighbor_flags(i col, i row, i match_id) {
            i flg = 0;
            chk (tilemap_get(col,   row-1) eq match_id) { flg = flg bor 1;   }
            chk (tilemap_get(col,   row+1) eq match_id) { flg = flg bor 2;   }
            chk (tilemap_get(col+1, row  ) eq match_id) { flg = flg bor 4;   }
            chk (tilemap_get(col-1, row  ) eq match_id) { flg = flg bor 8;   }
            chk (tilemap_get(col+1, row-1) eq match_id) { flg = flg bor 16;  }
            chk (tilemap_get(col+1, row+1) eq match_id) { flg = flg bor 32;  }
            chk (tilemap_get(col-1, row+1) eq match_id) { flg = flg bor 64;  }
            chk (tilemap_get(col-1, row-1) eq match_id) { flg = flg bor 128; }
            ret flg;
        }

        fn i tilegen_neighbor_count(i col, i row, i match_id) {
            i num = 0;
            chk (tilemap_get(col,   row-1) eq match_id) { num++; }
            chk (tilemap_get(col,   row+1) eq match_id) { num++; }
            chk (tilemap_get(col+1, row  ) eq match_id) { num++; }
            chk (tilemap_get(col-1, row  ) eq match_id) { num++; }
            ret num;
        }

        // ---- Dungeon ----

        fn v dungeon_init(i cols, i rows, i floor_id, i wall_id) {
            dg_init(cols, rows, floor_id, wall_id);
            i row = 0;
            lp (row lt rows) {
                i col = 0;
                lp (col lt cols) { tilemap_set(col, row, wall_id); col++; }
                row++;
            }
        }

        fn v dungeon_gen(i max_rooms, i min_sz, i max_sz) {
            i sz_range = max_sz - min_sz + 1;
            i attempts = max_rooms * 5;
            i atmp = 0;
            lp (atmp lt attempts) {
                i rw = min_sz + rng_int(sz_range);
                i rh = min_sz + rng_int(sz_range);
                i xrange = dg_mc_get() - rw - 2;
                i yrange = dg_mr_get() - rh - 2;
                chk (xrange gt 0 and yrange gt 0) {
                    i rx = 1 + rng_int(xrange);
                    i ry = 1 + rng_int(yrange);
                    chk (dg_try(rx, ry, rw, rh)) {
                        i rr = ry;
                        lp (rr lt ry + rh) {
                            i rc = rx;
                            lp (rc lt rx + rw) { tilemap_set(rc, rr, dg_flr_get()); rc++; }
                            rr++;
                        }
                    }
                }
                atmp++;
            }
        }

        fn v dungeon_connect() {
            i num = dg_rct_get();
            i k = 0;
            lp (k lt num - 1) {
                i ax = dg_rx(k)   + dg_rw(k)   / 2;
                i ay = dg_ry(k)   + dg_rh(k)   / 2;
                i bx = dg_rx(k+1) + dg_rw(k+1) / 2;
                i by = dg_ry(k+1) + dg_rh(k+1) / 2;
                i cx = ax;
                lp (cx neq bx) { tilemap_set(cx, ay, dg_flr_get()); chk (cx lt bx) { cx++; } el { cx--; } }
                i cy = ay;
                lp (cy neq by) { tilemap_set(bx, cy, dg_flr_get()); chk (cy lt by) { cy++; } el { cy--; } }
                tilemap_set(bx, by, dg_flr_get());
                k++;
            }
        }

        fn i dungeon_room_count() { ret dg_rct_get(); }
        fn i dungeon_room_x(i k)  { ret dg_rx(k); }
        fn i dungeon_room_y(i k)  { ret dg_ry(k); }
        fn i dungeon_room_w(i k)  { ret dg_rw(k); }
        fn i dungeon_room_h(i k)  { ret dg_rh(k); }
        fn i dungeon_start_col()  { chk (dg_rct_get() gt 0) { ret dg_rx(0) + dg_rw(0)/2; } ret 0; }
        fn i dungeon_start_row()  { chk (dg_rct_get() gt 0) { ret dg_ry(0) + dg_rh(0)/2; } ret 0; }
        fn i dungeon_end_col()    { i n = dg_rct_get(); chk (n gt 0) { ret dg_rx(n-1) + dg_rw(n-1)/2; } ret 0; }
        fn i dungeon_end_row()    { i n = dg_rct_get(); chk (n gt 0) { ret dg_ry(n-1) + dg_rh(n-1)/2; } ret 0; }

        // ---- Custom Tilemap ----
        //
        // Each cell holds: type, variant, flags (bitfield), data
        // Draw by starting an iterator, then looping until ctilemap_next() returns false.
        // Inside the loop, use ctilemap_cur_* to get the current cell's info and
        // draw it with any draw_* primitives you like.

        fn v ctilemap_init(i cols, i rows, i tile_w, i tile_h) { ctm_do_init(cols, rows, tile_w, tile_h); }

        fn v ctilemap_set(i col, i row, i typ, i variant, i flags, i dat) {
            ctm_do_set(col, row, typ, variant, flags, dat);
        }
        fn i ctilemap_get_type(i col, i row)    { ret ctm_gtp(col, row); }
        fn i ctilemap_get_variant(i col, i row) { ret ctm_gvr(col, row); }
        fn i ctilemap_get_flags(i col, i row)   { ret ctm_gfl(col, row); }
        fn i ctilemap_get_data(i col, i row)    { ret ctm_gda(col, row); }
        fn v ctilemap_set_type(i col, i row, i val)    { ctm_stp(col, row, val); }
        fn v ctilemap_set_variant(i col, i row, i val) { ctm_svr(col, row, val); }
        fn v ctilemap_set_flags(i col, i row, i val)   { ctm_sfl(col, row, val); }
        fn v ctilemap_set_data(i col, i row, i val)    { ctm_sda(col, row, val); }
        fn v ctilemap_fill_rect(i c1, i r1, i c2, i r2, i typ, i variant, i flags, i dat) {
            ctm_fill_rect(c1, r1, c2, r2, typ, variant, flags, dat);
        }
        fn v ctilemap_fill_circle(i cx, i cy, i radius, i typ, i variant, i flags, i dat) {
            ctm_fill_circle(cx, cy, radius, typ, variant, flags, dat);
        }

        fn b ctilemap_has_flag(i col, i row, i bit) { ret (ctm_gfl(col, row) bnd bit) neq 0; }
        fn v ctilemap_set_flag(i col, i row, i bit) { ctm_sfl(col, row, ctm_gfl(col, row) bor bit); }
        fn v ctilemap_clear_flag(i col, i row, i bit) { ctm_sfl(col, row, ctm_gfl(col, row) bnd (bnot bit)); }
        fn v ctilemap_toggle_flag(i col, i row, i bit) { ctm_sfl(col, row, ctm_gfl(col, row) bxor bit); }

        fn v ctilemap_cam(f wx, f wy)                     { ctm_cam(wx, wy); }
        fn v ctilemap_cam_centre(f wx, f wy, i sw, i sh)  { ctm_cam(wx - cast(f)sw*0.5, wy - cast(f)sh*0.5); }
        fn f ctilemap_cam_x()   { ret ctm_gcx(); }
        fn f ctilemap_cam_y()   { ret ctm_gcy(); }
        fn i ctilemap_cols()    { ret ctm_cols(); }
        fn i ctilemap_rows()    { ret ctm_rows(); }
        fn i ctilemap_tile_w()  { ret ctm_gtw(); }
        fn i ctilemap_tile_h()  { ret ctm_gth(); }
        fn i ctilemap_screen_x(i col) { ret ctm_sx(col); }
        fn i ctilemap_screen_y(i row) { ret ctm_sy(row); }
        fn b ctilemap_visible(i col, i row, i sw, i sh) { ret ctm_vis(col, row, sw, sh); }
        fn i ctilemap_world_to_col(f wx) { ret ctm_wtc(wx); }
        fn i ctilemap_world_to_row(f wy) { ret ctm_wtr(wy); }
        fn f ctilemap_tile_to_wx(i col)  { ret ctm_ttx(col); }
        fn f ctilemap_tile_to_wy(i row)  { ret ctm_tty(row); }

        // Iterator — draw loop pattern:
        //   ctilemap_iter_begin(screen_w, screen_h);
        //   lp (ctilemap_iter_next()) {
        //       i sx = ctilemap_cur_sx();  i sy = ctilemap_cur_sy();
        //       i tw = ctilemap_tile_w();  i th = ctilemap_tile_h();
        //       i typ = ctilemap_cur_type();
        //       // draw based on typ using any draw_* primitives
        //   }
        fn v ctilemap_iter_begin(i sw, i sh) { ctm_iter_begin(sw, sh); }
        fn b ctilemap_iter_next()            { ret ctm_iter_next(); }
        fn i ctilemap_cur_col()     { ret ctm_ic(); }
        fn i ctilemap_cur_row()     { ret ctm_ir(); }
        fn i ctilemap_cur_sx()      { ret ctm_isx(); }
        fn i ctilemap_cur_sy()      { ret ctm_isy(); }
        fn i ctilemap_cur_type()    { ret ctm_itp(); }
        fn i ctilemap_cur_variant() { ret ctm_ivr(); }
        fn i ctilemap_cur_flags()   { ret ctm_ifl(); }
        fn i ctilemap_cur_data()    { ret ctm_ida(); }
    )ERIS_GLIB";
}