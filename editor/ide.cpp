#include "ide.hpp"
#include "../src/lexer.hpp"
#include "../src/parser.hpp"
#include "vendor/imgui.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <unordered_set>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>

namespace fs = std::filesystem;

// ─────────────────────────────────────────────────────────────────────────────
//  Helpers
// ─────────────────────────────────────────────────────────────────────────────

static std::string extractPrefix(const TextEditor& editor) {
    auto pos = editor.GetCursorPosition();
    if (pos.mColumn == 0) return "";
    auto lines = editor.GetTextLines();
    if (pos.mLine >= (int)lines.size()) return "";
    const std::string& line = lines[pos.mLine];
    int col   = std::min(pos.mColumn, (int)line.size());
    int start = col;
    while (start > 0 && (std::isalnum((unsigned char)line[start-1]) || line[start-1] == '_'))
        --start;
    return line.substr(start, col - start);
}

static bool matchesPrefix(const std::string& name, const std::string& prefix) {
    if (prefix.empty()) return true;
    if (name.size() < prefix.size()) return false;
    for (size_t i = 0; i < prefix.size(); ++i)
        if (std::tolower((unsigned char)name[i]) != std::tolower((unsigned char)prefix[i]))
            return false;
    return true;
}

static std::string buildLabel(const SuggestionItem& s) {
    std::string label = s.name;
    while ((int)label.size() < 22) label += ' ';
    if      (s.isFunction) label += "fn   " + s.signature;
    else if (s.isStruct)   label += "struct";
    else if (s.isEnum)     label += "enum";
    else                   label += s.type;
    return label;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Custom Eris colour palette
//  Colours are 0xAABBGGRR (ImGui packed ABGR).
// ─────────────────────────────────────────────────────────────────────────────
static TextEditor::Palette makeErisPalette() {
    TextEditor::Palette p = {};
    // ── Background / chrome ────────────────────────────────────────────────
    p[(int)TextEditor::PaletteIndex::Background]              = 0xFF0F0D08;
    p[(int)TextEditor::PaletteIndex::Default]                 = 0xFFD4CFC4; // plain identifiers — warm off-white
    p[(int)TextEditor::PaletteIndex::Cursor]                  = 0xFFE8E3D8;
    p[(int)TextEditor::PaletteIndex::Selection]               = 0x44CC9955;
    p[(int)TextEditor::PaletteIndex::LineNumber]              = 0xFF5A5248;
    p[(int)TextEditor::PaletteIndex::CurrentLineFill]         = 0x18FFFFFF;
    p[(int)TextEditor::PaletteIndex::CurrentLineFillInactive] = 0x0CFFFFFF;
    p[(int)TextEditor::PaletteIndex::CurrentLineEdge]         = 0x30FFFFFF;

    // ── Syntax — colours matched to the tmLanguage scopes ─────────────────
    //   tmLanguage scope            PaletteIndex used     colour
    //   storage.type (i,f,s,b…)  → Keyword             — VS Code blue  #569CD6
    //   keyword.control/fn/io     → Preprocessor        — dusty rose    #C86060
    //   constant.language booleans→ KnownIdentifier     — sage green    #B5CEA8
    //   builtin stdlib functions  → KnownIdentifier     — (same)
    //   keyword.operator (eq,and…)→ Punctuation         — off-white     #CCCCCC
    //   constant.numeric          → Number              — pale gold     #FEDC9C
    //   string.quoted.double      → String              — warm tan      #CE C87E
    //   comment.line / block      → Comment             — grey-green    #6A9955

    // storage.type  →  VS Code blue (0xAABBGGRR: R=56,G=9C,B=D6)
    p[(int)TextEditor::PaletteIndex::Keyword]            = 0xFFD69C56;

    // control flow, fn, in/out  →  dusty rose
    p[(int)TextEditor::PaletteIndex::Preprocessor]       = 0xFF6060C8;

    // true/false/nil + builtin stdlib names  →  sage green
    p[(int)TextEditor::PaletteIndex::Identifier]         = 0xFFD4CFC4; // plain user identifiers — warm off-white
    p[(int)TextEditor::PaletteIndex::KnownIdentifier]    = 0xFFA8CEB5;

    // string.quoted.double  →  warm tan/orange
    p[(int)TextEditor::PaletteIndex::String]             = 0xFF7EC8CE;
    p[(int)TextEditor::PaletteIndex::CharLiteral]        = 0xFF7EC8CE;

    // constant.numeric  →  pale gold
    p[(int)TextEditor::PaletteIndex::Number]             = 0xFF9CCEFC;

    // comments  →  muted grey-green
    p[(int)TextEditor::PaletteIndex::Comment]            = 0xFF6A9955;
    p[(int)TextEditor::PaletteIndex::MultiLineComment]   = 0xFF6A9955;

    // operators/punctuation  →  off-white (stay readable without shouting)
    p[(int)TextEditor::PaletteIndex::Punctuation]        = 0xFFCCCCCC;

    // ── Error / breakpoint markers ────────────────────────────────────────
    p[(int)TextEditor::PaletteIndex::ErrorMarker]        = 0xAAFF3333;
    p[(int)TextEditor::PaletteIndex::Breakpoint]         = 0xFF880000;

    return p;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Construction / destruction
// ─────────────────────────────────────────────────────────────────────────────

ErisIDE::ErisIDE() {
    // Project root = CWD at startup
    projectRoot = fs::current_path().string();
    openedDir   = projectRoot;
    refreshDirEntries();
    lastDirScan = Clock::now();

    // Load any .ersl library files found in CWD immediately
    loadLibraryFiles();

    TextEditor::LanguageDefinition lang;
    lang.mName              = "Eris";
    lang.mCommentStart      = "/*";
    lang.mCommentEnd        = "*/";
    lang.mSingleLineComment = "//";
    lang.mCaseSensitive     = true;
    lang.mAutoIndentation   = true;

    // ── storage.type keywords  →  Keyword colour (blue) ──────────────────
    // These go into mKeywords so the built-in word-boundary tokenizer picks
    // them up and assigns PaletteIndex::Keyword.
    static const char* erisTypeKeywords[] = {
        "i8","u8","i16","u16","i","u","i32","u32","i64","u64",
        "l","ll","f","d","ld","s","str","b","v",
    };
    for (auto kw : erisTypeKeywords) lang.mKeywords.insert(kw);

    // ── operator-words  →  also Keyword colour ────────────────────────────
    static const char* erisOpKeywords[] = {
        "eq","neq","lt","gt","lte","gte",
        "and","or","not",
        "bnd","bor","bxor","bnot","shl","shr",
    };
    for (auto kw : erisOpKeywords) lang.mKeywords.insert(kw);

    // ── Known identifiers — stdlib builtins  →  KnownIdentifier colour ────
    // true/false/nil are also added here so they get the sage-green colour.
    static const char* erisBuiltins[] = {
        // String
        "len","fmt","fmt_f","substr","find","num","numf","numd","chr","ord",
        // Array
        "arr_push","arr_pop","arr_clear","arr_resize","arr_reserve",
        "arr_insert","arr_remove","arr_fill","arr_sort","arr_rev",
        "arr_contains","arr_size","arr_empty","arr_back","arr_front",
        // Math
        "abso","sign","min","max","clamp","lerp","smoothstep","smootherstep",
        "remap","wrap","floor","ceil","round","fract","sqrt","cbrt","hypot",
        "exp","log","log2","log10","logb","pow","fact",
        "sin","cos","tan","asin","acos","atan","atan2",
        "to_rad","to_deg","angle_diff","angle_move","nearly_eq","nearly_zero",
        "pi","tau","e","phi","sqrt2","deg2rad","rad2deg",
        "iabs","imin","imax","iclamp","is_pow2","next_pow2","fmod_manual","step",
        // Vec2
        "v2","v2_zero","v2_one","v2_up","v2_down","v2_left","v2_right","v2_from_angle",
        "v2_add","v2_sub","v2_mul","v2_div","v2_neg","v2_scale",
        "v2_len","v2_len_sq","v2_dist","v2_dist_sq","v2_norm","v2_norm_or",
        "v2_dot","v2_cross","v2_perp","v2_angle","v2_angle_between","v2_rotate",
        "v2_project","v2_reflect","v2_lerp","v2_move_toward",
        "v2_abs","v2_min","v2_max","v2_clamp","v2_floor","v2_ceil",
        "v2_eq","v2_nearly_eq","v2_is_zero",
        // Vec3
        "v3","v3_zero","v3_one","v3_right","v3_up","v3_fwd","v3_left","v3_down","v3_back",
        "v3_add","v3_sub","v3_mul","v3_div","v3_neg","v3_scale",
        "v3_len","v3_len_sq","v3_dist","v3_norm","v3_dot","v3_cross",
        "v3_lerp","v3_slerp","v3_move_toward","v3_eq","v3_is_zero",
        // Window
        "win_open","win_close","win_present","win_clear","win_set_pixel",
        "win_is_open","win_width","win_height",
        "win_poll","win_ev_kind","win_ev_key","win_ev_mx","win_ev_my",
        // Draw
        "draw_clear","draw_pixel",
        "draw_hline","draw_vline","draw_line","draw_line_thick",
        "draw_rect","draw_rect_fill","draw_rect_thick",
        "draw_rect_round","draw_rect_round_fill",
        "draw_rect_grad_h","draw_rect_grad_v",
        "draw_circle","draw_circle_fill",
        "draw_ellipse","draw_ellipse_fill",
        "draw_arc","draw_arc_fill","draw_ring",
        "draw_tri","draw_tri_fill","draw_poly","draw_poly_fill",
        "draw_blit","draw_blit_key","draw_sprite","draw_sprite_key",
        "draw_text","draw_char","draw_int","draw_float","draw_label_int",
        // Colour functions (not constants)
        "color_rgb","color_r","color_g","color_b",
        "color_lerp","color_darken","color_lighten","color_invert",
        "color_gray","color_hsv","color_hue_shift","color_saturate","color_brighten",
        // Font
        "font_load_bmp","font_load_ttf","font_unload","font_is_loaded",
        "font_char_w","font_char_h","font_ascender",
        // Input
        "input_init","input_update","input_on_event",
        "input_held","input_pressed","input_released","input_any_held",
        "input_mouse_x","input_mouse_y",
        "input_mouse_held","input_mouse_pressed","input_mouse_released",
        "input_axis_h","input_axis_v",
        // Audio
        "audio_init","audio_play","audio_sweep","audio_adsr","audio_stop_all","audio_ok",
        "sfx_shoot","sfx_explode","sfx_hit","sfx_pickup","sfx_powerup",
        "sfx_death","sfx_coin","sfx_jump","sfx_land","sfx_select","sfx_cancel","sfx_alert",
        // Time
        "time_init","time_tick","time_delta","time_fps","time_ms","time_sec",
        "time_set_fps","time_frame_begin","time_frame_end",
        // RNG
        "rng_seed","rng_next","rng_int","rng_f","rng_range",
        // Noise
        "noise_seed","pnoise1","vnoise1","pnoise2","vnoise2","fnoise2",
        "pnoise3","vnoise3","fnoise3",
        // Tween
        "tween_init","tween_update","tween_start","tween_val","tween_done","tween_stop",
        "ease_linear","ease_quad_in","ease_quad_out","ease_quad_inout",
        "ease_cubic_in","ease_cubic_out","ease_cubic_inout",
        "ease_sine_in","ease_sine_out","ease_sine_inout",
        "ease_expo_in","ease_expo_out","ease_expo_inout",
        "ease_back_in","ease_back_out","ease_back_inout",
        "ease_bounce_in","ease_bounce_out","ease_bounce_inout",
        "ease_elastic_in","ease_elastic_out","ease_elastic_inout",
        // Tilemap
        "tilemap_init","tilemap_set","tilemap_get","tilemap_draw","tilemap_draw_bordered",
        "tilemap_set_color","tilemap_get_color",
        "tilemap_cam","tilemap_cam_centre","tilemap_cam_x","tilemap_cam_y",
        "tilemap_cols","tilemap_rows","tilemap_tile_w","tilemap_tile_h",
        "tilemap_world_to_col","tilemap_world_to_row",
        "tilemap_tile_to_wx","tilemap_tile_to_wy","tilemap_set_dims",
        // Custom tilemap
        "ctilemap_init","ctilemap_set","ctilemap_cam","ctilemap_cam_centre",
        "ctilemap_cam_x","ctilemap_cam_y","ctilemap_cols","ctilemap_rows",
        "ctilemap_tile_w","ctilemap_tile_h",
        "ctilemap_iter_begin","ctilemap_iter_next",
        "ctilemap_cur_sx","ctilemap_cur_sy","ctilemap_cur_type","ctilemap_cur_variant",
        "ctilemap_cur_flags","ctilemap_cur_data","ctilemap_cur_col","ctilemap_cur_row",
        "ctilemap_get_type","ctilemap_get_variant","ctilemap_get_flags","ctilemap_get_data",
        "ctilemap_set_type","ctilemap_set_variant","ctilemap_set_flags","ctilemap_set_data",
        "ctilemap_fill_rect","ctilemap_fill_circle",
        "ctilemap_has_flag","ctilemap_set_flag","ctilemap_clear_flag","ctilemap_toggle_flag",
        "ctilemap_world_to_col","ctilemap_world_to_row","ctilemap_visible",
        "ctilemap_screen_x","ctilemap_screen_y","ctilemap_tile_to_wx","ctilemap_tile_to_wy",
        // Procedural gen
        "tilegen_heightmap","tilegen_height_at","tilegen_apply",
        "tilegen_smooth_majority","tilegen_smooth_cellular",
        "tilegen_neighbor_flags","tilegen_neighbor_count",
        "dungeon_init","dungeon_gen","dungeon_connect","dungeon_room_count",
        "dungeon_room_x","dungeon_room_y","dungeon_room_w","dungeon_room_h",
        "dungeon_start_col","dungeon_start_row","dungeon_end_col","dungeon_end_row",
        // Camera
        "cam_init","cam_set","cam_move","cam_zoom_set","cam_zoom_by","cam_follow",
        "cam_to_screen_x","cam_to_screen_y","cam_to_world_x","cam_to_world_y",
        "cam_visible","cam_x","cam_y","cam_zoom",
        // Particles
        "particles_init","particles_update","particles_draw","particles_clear",
        "particles_emit","particles_burst","particles_burst_ring","particles_count",
        // Timers
        "timer_set","timer_tick","timer_reset","timer_stop",
        "timer_active","timer_done","timer_remaining","timer_elapsed","timer_fraction",
        // UI
        "ui_begin","ui_button","ui_slider","ui_bar","ui_bar_label",
        "ui_label","ui_panel","ui_hovered",
        // File I/O
        "file_write","file_read","file_append","file_append_line",
        "file_read_lines","file_write_lines",
        "file_exists","file_delete","file_copy","file_size",
        // Save data
        "save_set_i","save_set_f","save_set_s",
        "save_get_i","save_get_f","save_get_s",
        "save_has","save_remove","save_clear","save_write","save_read","save_count",
    };
    for (auto bi : erisBuiltins) {
        TextEditor::Identifier id;
        id.mDeclaration = "(built-in)";
        lang.mIdentifiers.insert({bi, id});
    }

    // true / false / nil  →  KnownIdentifier (sage green)
    // Adding to mIdentifiers makes the word-lookup tokenizer colour them.
    static const char* erisBoolLiterals[] = { "true", "false", "nil" };
    for (auto kw : erisBoolLiterals) {
        TextEditor::Identifier id;
        id.mDeclaration = "(literal)";
        lang.mIdentifiers.insert({kw, id});
    }

    // ── Regex token rules ─────────────────────────────────────────────────
    // TextEditor's regex list uses match_continuous (anchored at current pos),
    // and only upgrades to Keyword/KnownIdentifier when the regex itself returns
    // PaletteIndex::Identifier.  To get a THIRD colour (Preprocessor) for
    // control-flow keywords we use a custom mTokenize callback instead.
    // This fires before the regex list and lets us do a precise whole-word match.

    lang.mTokenize = [](const char* in_begin, const char* in_end,
                        const char*& out_begin, const char*& out_end,
                        TextEditor::PaletteIndex& paletteIndex) -> bool
    {
        // Contract: always set out_begin = in_begin before returning true.
        // TextEditor advances `first` to out_end after a successful match, so
        // out_begin must equal in_begin — any gap causes chars to be skipped or
        // re-scanned and renders them invisible.
        // Unrecognised chars return false; TextEditor advances by 1 and
        // assigns Default colour (space, tab, '@', etc.).
        if (in_begin >= in_end) return false;

        out_begin = in_begin;   // always anchored at current position

        // ── String literal ────────────────────────────────────────────────
        if (*in_begin == '"') {
            ++in_begin;
            while (in_begin < in_end && *in_begin != '"') {
                if (*in_begin == '\\') ++in_begin; // skip escape
                if (in_begin < in_end) ++in_begin;
            }
            if (in_begin < in_end) ++in_begin; // consume closing "
            out_end = in_begin;
            paletteIndex = TextEditor::PaletteIndex::String;
            return true;
        }

        // ── Number (hex or decimal) ───────────────────────────────────────
        if (std::isdigit((unsigned char)*in_begin)) {
            if (*in_begin == '0' && in_begin+1 < in_end &&
                (*(in_begin+1)=='x' || *(in_begin+1)=='X')) {
                in_begin += 2;
                while (in_begin < in_end && std::isxdigit((unsigned char)*in_begin))
                    ++in_begin;
            } else {
                bool hasDot = false;
                while (in_begin < in_end &&
                       (std::isdigit((unsigned char)*in_begin) ||
                        (*in_begin == '.' && !hasDot))) {
                    if (*in_begin == '.') hasDot = true;
                    ++in_begin;
                }
            }
            out_end = in_begin;
            paletteIndex = TextEditor::PaletteIndex::Number;
            return true;
        }

        // ── Identifier / keyword ──────────────────────────────────────────
        if (std::isalpha((unsigned char)*in_begin) || *in_begin == '_') {
            while (in_begin < in_end &&
                   (std::isalnum((unsigned char)*in_begin) || *in_begin == '_'))
                ++in_begin;
            out_end = in_begin;

            std::string tok(out_begin, out_end);

            // Control-flow / fn / io  →  Preprocessor colour (dusty rose)
            static const std::unordered_set<std::string> controlKws = {
                "lp","flp","fn","ret","chk","el","add",
                "brk","cnt","const","en","match","case","cast","raw","in","out"
            };
            if (controlKws.count(tok)) {
                paletteIndex = TextEditor::PaletteIndex::Preprocessor;
                return true;
            }

            // Identifier — engine upgrades to Keyword/KnownIdentifier if matched
            paletteIndex = TextEditor::PaletteIndex::Identifier;
            return true;
        }

        // ── Punctuation ───────────────────────────────────────────────────
        static const std::string puncts = "[]{}!%^&*()-+=~|<>?/;,.:#";
        if (puncts.find(*in_begin) != std::string::npos) {
            out_end = in_begin + 1;
            paletteIndex = TextEditor::PaletteIndex::Punctuation;
            return true;
        }

        // Anything else (space, tab, @, etc.) — return false so TextEditor
        // advances by 1 and assigns Default colour.
        return false;
    };

    // Regex list: only numbers and strings remain (the tokenize callback handles
    // identifiers, so we don't need a catch-all identifier regex here).
    lang.mTokenRegexStrings.push_back({"0[xX][0-9a-fA-F]+",       TextEditor::PaletteIndex::Number});
    lang.mTokenRegexStrings.push_back({"[0-9]+\\.?[0-9]*",         TextEditor::PaletteIndex::Number});
    lang.mTokenRegexStrings.push_back({"\"([^\"\\\\]|\\\\.)*\"",   TextEditor::PaletteIndex::String});

    editor.SetLanguageDefinition(lang);
    editor.SetPalette(makeErisPalette());
    editor.SetShowWhitespaces(false);
    editor.SetTabSize(4);
}

ErisIDE::~ErisIDE() {
    if (buildThread.joinable()) buildThread.join();
}

// ─────────────────────────────────────────────────────────────────────────────
//  File sidebar helpers
// ─────────────────────────────────────────────────────────────────────────────

void ErisIDE::refreshDirEntries() {
    dirEntries.clear();

    // "Go up" entry if we're not at root
    fs::path p(openedDir);
    if (p.has_parent_path() && p.parent_path() != p) {
        dirEntries.push_back({".. (up)", p.parent_path().string(), true});
    }

    std::error_code ec;
    // Collect and sort: dirs first, then files, both alphabetical
    std::vector<DirEntry> dirs, files;
    for (auto& e : fs::directory_iterator(openedDir, ec)) {
        std::string name = e.path().filename().string();
        if (name.empty() || name[0] == '.') continue;  // skip hidden
        bool isDir = e.is_directory(ec);
        if (isDir) {
            dirs.push_back({name, e.path().string(), true});
        } else {
            // Only show .ers and .ersl files (and directories)
            std::string ext = e.path().extension().string();
            if (ext == ".ers" || ext == ".ersl") {
                files.push_back({name, e.path().string(), false});
            }
        }
    }
    std::sort(dirs.begin(), dirs.end(), [](auto& a, auto& b){ return a.name < b.name; });
    std::sort(files.begin(), files.end(), [](auto& a, auto& b){ return a.name < b.name; });
    for (auto& d : dirs)  dirEntries.push_back(d);
    for (auto& f : files) dirEntries.push_back(f);
}

void ErisIDE::renderSidebar() {
    if (!sidebarVisible) return;

    ImGuiIO& io = ImGui::GetIO();
    float totalH = io.DisplaySize.y - (consoleVisible ? 145.f : 24.f);

    ImGui::SetNextWindowPos({0, 0}, ImGuiCond_Always);
    ImGui::SetNextWindowSize({sidebarWidth, totalH}, ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {4, 4});
    ImGui::Begin("##sidebar", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove     | ImGuiWindowFlags_NoBringToFrontOnFocus);

    // Header
    ImGui::TextDisabled("FILES");
    ImGui::SameLine();
    // Refresh button
    if (ImGui::SmallButton("  ↺  ")) refreshDirEntries();
    ImGui::SameLine();
    // New file button
    if (ImGui::SmallButton("  +  ")) {
        newFileDir = openedDir;
        memset(newFileName, 0, sizeof(newFileName));
        showNewFileModal = true;
    }
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::TextUnformatted("New .ers / .ersl file");
        ImGui::EndTooltip();
    }
    ImGui::Separator();

    // Current dir label (truncated)
    fs::path pd(openedDir);
    std::string dirLabel = pd.filename().string();
    if (dirLabel.empty()) dirLabel = openedDir;
    ImGui::TextDisabled("%s", dirLabel.c_str());
    ImGui::Spacing();

    // Auto-refresh every DIR_SCAN_INTERVAL_MS
    if (Clock::now() - lastDirScan > std::chrono::milliseconds(DIR_SCAN_INTERVAL_MS)) {
        refreshDirEntries();
        lastDirScan = Clock::now();
    }

    // Entries
    for (auto& entry : dirEntries) {
        std::string label;
        ImVec4 col;
        if (entry.isDir) {
            label = "  " + entry.name;
            col   = {0.70f, 0.70f, 0.50f, 1.f};
        } else {
            // Colour .ersl differently from .ers
            fs::path ep(entry.path);
            bool isLib = ep.extension() == ".ersl";
            label = (isLib ? "  L " : "  • ") + entry.name;
            col   = isLib ? ImVec4{0.55f, 0.85f, 0.65f, 1.f}
                          : ImVec4{0.85f, 0.85f, 0.85f, 1.f};
            // Highlight current file
            if (entry.path == currentFilePath)
                col = {0.40f, 0.90f, 1.00f, 1.f};
        }

        ImGui::PushStyleColor(ImGuiCol_Text, col);
        if (ImGui::Selectable(label.c_str(), false,
                              ImGuiSelectableFlags_SpanAllColumns, {0, 0})) {
            if (entry.isDir) {
                openedDir = entry.path;
                refreshDirEntries();
            } else {
                loadFile(entry.path);
            }
        }
        ImGui::PopStyleColor();

        // Right-click context menu on a file entry
        if (!entry.isDir && ImGui::BeginPopupContextItem(label.c_str())) {
            if (ImGui::MenuItem("Open")) {
                loadFile(entry.path);
            }
            if (ImGui::MenuItem("New file here...")) {
                newFileDir = fs::path(entry.path).parent_path().string();
                memset(newFileName, 0, sizeof(newFileName));
                showNewFileModal = true;
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Delete")) {
                std::error_code ec;
                fs::remove(entry.path, ec);
                if (entry.path == currentFilePath) {
                    currentFilePath.clear();
                    editor.SetText("");
                }
                refreshDirEntries();
            }
            ImGui::EndPopup();
        }
        // Right-click on a directory entry
        if (entry.isDir && entry.name.substr(0, 2) != ".." && ImGui::BeginPopupContextItem((label + "_dir").c_str())) {
            if (ImGui::MenuItem("New file here...")) {
                newFileDir = entry.path;
                memset(newFileName, 0, sizeof(newFileName));
                showNewFileModal = true;
            }
            ImGui::EndPopup();
        }

        // Tooltip: full path
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::TextUnformatted(entry.path.c_str());
            ImGui::EndTooltip();
        }
    }

    // Right-click on empty sidebar space
    if (ImGui::BeginPopupContextWindow("##sidebar_bg",
            ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems)) {
        if (ImGui::MenuItem("New file here...")) {
            newFileDir = openedDir;
            memset(newFileName, 0, sizeof(newFileName));
            showNewFileModal = true;
        }
        if (ImGui::MenuItem("Refresh")) refreshDirEntries();
        ImGui::EndPopup();
    }

    ImGui::End();
    ImGui::PopStyleVar();

    // ── New File modal ────────────────────────────────────────────────────
    if (showNewFileModal) {
        ImGui::OpenPopup("New File");
        showNewFileModal = false;
    }
    if (ImGui::BeginPopupModal("New File", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextDisabled("in: %s", newFileDir.c_str());
        ImGui::Spacing();
        ImGui::SetNextItemWidth(280.f);
        // Auto-focus the input on first frame
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        bool commit = ImGui::InputText("##newfilename", newFileName, sizeof(newFileName),
                                       ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        ImGui::TextDisabled(".ers");
        ImGui::Spacing();
        ImGui::TextDisabled("Name without extension. Append .ersl for a library file.");
        ImGui::Spacing();

        if (ImGui::Button("Create", {90, 0}) || commit) {
            std::string name = newFileName;
            if (!name.empty()) {
                // If user typed an explicit extension honour it, else default .ers
                if (name.size() < 5 ||
                    (name.substr(name.size()-4) != ".ers" &&
                     name.substr(name.size()-5) != ".ersl")) {
                    name += ".ers";
                }
                std::string fullPath = (fs::path(newFileDir) / name).string();
                // Create empty file
                std::ofstream nf(fullPath);
                nf.close();
                refreshDirEntries();
                loadFile(fullPath);
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", {90, 0})) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  .ersl library parsing
//  .ersl files contain Eris declarations only (fn, str, en, const).
//  We parse them quietly and merge their globals into the root scope so
//  autocomplete can see library-defined functions and types.
// ─────────────────────────────────────────────────────────────────────────────

void ErisIDE::parseErsl(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) return;
    std::ostringstream ss;
    ss << f.rdbuf();

    Lexer lex(ss.str());
    lex.quiet = true;
    auto tokens = lex.tokenize();
    if (lex.hadError) return;

    Parser parser(tokens, nullptr, nullptr, false);
    parser.quiet = true;
    try {
        auto program = parser.parse();
        if (!program) return;
        // Merge globals from the library program into our symbol table's root scope.
        // We do this by temporarily pointing semantics.current at the root and calling
        // visitGlobal for each node.  We can't call semantics.build() directly because
        // that would reset and overwrite the current file's symbols.
        // Instead, build a throw-away builder and copy its root symbols into ours.
        SymbolTableBuilder libSemantics;
        libSemantics.build(program.get());
        // Merge the library root symbols into our root (without overwriting existing)
        for (auto& [name, sym] : libSemantics.root->symbols) {
            semantics.root->symbols.emplace(name, sym);
        }
    } catch (...) {}
}

void ErisIDE::loadLibraryFiles() {
    std::error_code ec;
    for (auto& e : fs::directory_iterator(projectRoot, ec)) {
        if (e.path().extension() == ".ersl") {
            parseErsl(e.path().string());
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  IntelliSense
// ─────────────────────────────────────────────────────────────────────────────

void ErisIDE::updateIntelliSense() {
    std::string source = editor.GetText();
    Lexer lex(source);
    lex.quiet = true;
    auto tokens = lex.tokenize();
    if (lex.hadError) return;

    Parser parser(tokens, nullptr, nullptr, false);
    parser.quiet = true;
    try {
        auto program = parser.parse();
        if (program) {
            semantics.build(program.get());
            // Re-merge library symbols after rebuild (build() resets the table)
            loadLibraryFiles();
        }
    } catch (...) {}
}

// ─────────────────────────────────────────────────────────────────────────────
//  Error markers — parse build output for "Parser Error at line N: …"
// ─────────────────────────────────────────────────────────────────────────────

void ErisIDE::applyErrorMarkers(const std::string& buildOutput) {
    TextEditor::ErrorMarkers markers;
    std::istringstream ss(buildOutput);
    std::string line;
    while (std::getline(ss, line)) {
        // Pattern: "Parser Error at line 12: ..." or "…:12: error: …" (clang)
        // We handle both.

        // Eris parser format
        {
            const char* tag = "Parser Error at line ";
            auto pos = line.find(tag);
            if (pos != std::string::npos) {
                int lineNo = 0;
                std::string rest = line.substr(pos + strlen(tag));
                try { lineNo = std::stoi(rest); } catch (...) {}
                if (lineNo > 0) {
                    auto colon = rest.find(':');
                    std::string msg = colon != std::string::npos
                                    ? rest.substr(colon + 2) : rest;
                    // Remove trailing whitespace
                    while (!msg.empty() && (msg.back() == '\n' || msg.back() == '\r' || msg.back() == ' '))
                        msg.pop_back();
                    markers[lineNo] = msg;
                    continue;
                }
            }
        }

        // clang/gcc format: "file.cpp:LINE:COL: error: ..."
        {
            // Look for pattern ":N:N: error:"
            std::istringstream ls(line);
            std::string tok;
            // Simple heuristic: split on ':' and look for a number followed by another number
            size_t p1 = line.find(':');
            if (p1 != std::string::npos) {
                size_t p2 = line.find(':', p1 + 1);
                if (p2 != std::string::npos) {
                    std::string maybeLineNo = line.substr(p1 + 1, p2 - p1 - 1);
                    int lineNo = 0;
                    try { lineNo = std::stoi(maybeLineNo); } catch (...) { lineNo = 0; }
                    if (lineNo > 0 && line.find("error:") != std::string::npos) {
                        auto emsg = line.substr(line.find("error:") + 6);
                        while (!emsg.empty() && emsg[0] == ' ') emsg = emsg.substr(1);
                        while (!emsg.empty() && (emsg.back() == '\n' || emsg.back() == '\r'))
                            emsg.pop_back();
                        // Map compiler line to user line — the preamble is large,
                        // so we don't add markers for very large line numbers.
                        // A rough heuristic: only apply if lineNo is plausibly in the user's file.
                        // We skip this for now since the temp file includes the stdlib.
                    }
                }
            }
        }
    }
    editor.SetErrorMarkers(markers);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Auto-pair insertion
// ─────────────────────────────────────────────────────────────────────────────

void ErisIDE::suppressKey(ImGuiKey key) {
    if (key >= ImGuiKey_NamedKey_BEGIN && key < ImGuiKey_NamedKey_END) {
        auto& kd = ImGui::GetIO().KeysData[key - ImGuiKey_NamedKey_BEGIN];
        kd.Down = false;
        kd.DownDuration = -1.0f;
        kd.DownDurationPrev = -1.0f;
    }
}

// Handles auto-pairing for one pair type.
// `key` — the ImGui key to intercept.
// `open` / `close` — the actual characters.
// `openStr` / `closeStr` — single-char strings for insertion.
// Returns true if it consumed the keypress.
bool ErisIDE::handleAutoPair(ImGuiKey key, char /*open*/, char /*close*/,
                              const std::string& openStr, const std::string& closeStr) {
    if (!ImGui::IsKeyPressed(key, false)) return false;
    // Insert open + close, then move cursor left by 1 to sit between them.
    editor.InsertText(openStr + closeStr);
    // Move cursor one position left (into the pair).
    // TextEditor exposes MoveLeft; we call it via its public API.
    auto cur = editor.GetCursorPosition();
    if (cur.mColumn > 0) {
        auto lines = editor.GetTextLines();
        if (cur.mLine < (int)lines.size()) {
            int newCol = cur.mColumn - 1;
            editor.SetCursorPosition({cur.mLine, newCol});
        }
    }
    suppressKey(key);
    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Autocomplete
// ─────────────────────────────────────────────────────────────────────────────

void ErisIDE::triggerAutocomplete() {
    currentPrefix = extractPrefix(editor);
    auto pos      = editor.GetCursorPosition();

    Scope* scope = semantics.findScope(pos.mLine + 1);
    std::unordered_map<std::string, const Symbol*> visible;
    if (scope) scope->collectVisible(visible);

    suggestions.clear();

    // User-defined symbols from AST
    for (auto const& [name, sym] : visible) {
        if (!matchesPrefix(name, currentPrefix)) continue;
        SuggestionItem item;
        item.name       = sym->name;
        item.type       = sym->type;
        item.signature  = sym->signature;
        item.isFunction = sym->isFunction;
        item.isStruct   = sym->isStruct;
        item.isEnum     = sym->isEnum;
        suggestions.push_back(std::move(item));
    }

    // Language keywords
    struct KwEntry { const char* name; const char* hint; };
    static const KwEntry keywords[] = {
        {"i8","type"},{"u8","type"},{"i16","type"},{"u16","type"},
        {"i","type"},{"u","type"},{"i32","type"},{"u32","type"},
        {"i64","type"},{"u64","type"},{"l","type"},{"ll","type"},
        {"f","type"},{"d","type"},{"ld","type"},
        {"s","type"},{"str","keyword"},{"b","type"},{"v","type"},
        {"true","bool"},{"false","bool"},{"nil","literal"},
        {"fn","keyword"},{"ret","keyword"},{"chk","keyword"},{"el","keyword"},
        {"lp","keyword"},{"flp","keyword"},{"brk","keyword"},{"cnt","keyword"},
        {"match","keyword"},{"case","keyword"},
        {"const","keyword"},{"en","keyword"},{"add","keyword"},
        {"raw","keyword"},{"cast","keyword"},
        {"in","keyword"},{"out","keyword"},
        {"and","op"},{"or","op"},{"not","op"},
        {"eq","op"},{"neq","op"},{"lt","op"},{"gt","op"},
        {"lte","op"},{"gte","op"},
        {"bnd","op"},{"bor","op"},{"bxor","op"},{"bnot","op"},
        {"shl","op"},{"shr","op"},
    };
    for (auto const& kw : keywords) {
        if (visible.count(kw.name)) continue;
        if (!matchesPrefix(kw.name, currentPrefix)) continue;
        SuggestionItem item;
        item.name = kw.name;
        item.type = kw.hint;
        suggestions.push_back(std::move(item));
    }

    std::sort(suggestions.begin(), suggestions.end(),
        [&](const SuggestionItem& a, const SuggestionItem& b) {
            bool aE = !currentPrefix.empty() &&
                      a.name.size() >= currentPrefix.size() &&
                      a.name.substr(0, currentPrefix.size()) == currentPrefix;
            bool bE = !currentPrefix.empty() &&
                      b.name.size() >= currentPrefix.size() &&
                      b.name.substr(0, currentPrefix.size()) == currentPrefix;
            if (aE != bE) return aE > bE;
            return a.name < b.name;
        });

    selectedSuggIdx = 0;
    showSuggestions = !suggestions.empty();
}

void ErisIDE::renderAutocomplete() {
    if (!showSuggestions || suggestions.empty()) return;

    selectedSuggIdx = std::clamp(selectedSuggIdx, 0, (int)suggestions.size() - 1);

    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) { showSuggestions = false; return; }
    if (ImGui::IsKeyPressed(ImGuiKey_DownArrow, true))
        selectedSuggIdx = std::min(selectedSuggIdx + 1, (int)suggestions.size() - 1);
    if (ImGui::IsKeyPressed(ImGuiKey_UpArrow, true))
        selectedSuggIdx = std::max(selectedSuggIdx - 1, 0);

    ImGui::SetNextWindowPos(suggestionPopupPos, ImGuiCond_Always);
    ImGui::SetNextWindowSizeConstraints({340, 0}, {640, 280});

    constexpr ImGuiWindowFlags popupFlags =
        ImGuiWindowFlags_NoTitleBar      | ImGuiWindowFlags_NoResize  |
        ImGuiWindowFlags_NoMove          | ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoFocusOnAppearing;

    if (!ImGui::Begin("##autocomplete", nullptr, popupFlags)) { ImGui::End(); return; }

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4, 2));

    const int maxVisible = 10;
    int scrollTo = selectedSuggIdx - maxVisible / 2;
    if (scrollTo > 0)
        ImGui::SetScrollY((float)scrollTo * ImGui::GetTextLineHeightWithSpacing());

    for (int i = 0; i < (int)suggestions.size(); ++i) {
        const auto& s   = suggestions[i];
        bool selected   = (i == selectedSuggIdx);
        std::string lbl = buildLabel(s);

        ImVec4 textCol = {0.80f, 0.80f, 0.80f, 1.f};
        if      (s.isFunction) textCol = {0.40f, 0.80f, 1.00f, 1.f};
        else if (s.isStruct)   textCol = {0.90f, 0.70f, 0.30f, 1.f};
        else if (s.isEnum)     textCol = {0.70f, 0.50f, 1.00f, 1.f};

        ImGui::PushStyleColor(ImGuiCol_Text, textCol);
        if (ImGui::Selectable(lbl.c_str(), selected, ImGuiSelectableFlags_DontClosePopups)) {
            std::string ins = s.name.substr(currentPrefix.size());
            editor.InsertText(ins);
            showSuggestions = false;
        }
        ImGui::PopStyleColor();
        if (selected) ImGui::SetItemDefaultFocus();
    }

    if (ImGui::IsKeyPressed(ImGuiKey_Enter, false)) {
        if (!suggestions.empty()) {
            std::string ins = suggestions[selectedSuggIdx].name.substr(currentPrefix.size());
            editor.InsertText(ins);
        }
        showSuggestions = false;
    }

    ImGui::PopStyleVar();
    ImGui::End();
}

// ─────────────────────────────────────────────────────────────────────────────
//  Build — threaded, killable via SIGKILL to process group
// ─────────────────────────────────────────────────────────────────────────────

void ErisIDE::killBuild() {
    pid_t pid = buildPid.load();
    if (pid > 0) {
        // Kill the whole process group so eris + clang++ both die
        ::killpg(pid, SIGKILL);
        buildPid.store(-1);
    }
}

void ErisIDE::runCurrentFile() {
    if (buildRunning.load()) {
        consoleOutput = "[Build already in progress — use Kill to stop it]\n";
        return;
    }

    std::string source = editor.GetText();
    if (buildThread.joinable()) buildThread.join();

    buildRunning.store(true);
    buildPending.store(false);
    buildPid.store(-1);
    consoleOutput = "[Building...]\n";

    buildThread = std::thread([this, src = std::move(source)]() {
        const std::string tmpPath = "/tmp/__eris_ide_run__.ers";
        {
            std::ofstream f(tmpPath);
            if (!f) {
                std::lock_guard<std::mutex> lk(outputMutex);
                pendingOutput = "[Error: could not write temp file]\n";
                buildPending.store(true);
                buildRunning.store(false);
                return;
            }
            f << src;
        }

        // Use fork+exec so we can get the PID and kill it.
        // We pipe stdout+stderr back via a pipe.
        int pipefd[2];
        if (::pipe(pipefd) != 0) {
            std::lock_guard<std::mutex> lk(outputMutex);
            pendingOutput = "[Error: pipe() failed]\n";
            buildPending.store(true);
            buildRunning.store(false);
            return;
        }

        pid_t child = ::fork();
        if (child < 0) {
            ::close(pipefd[0]);
            ::close(pipefd[1]);
            std::lock_guard<std::mutex> lk(outputMutex);
            pendingOutput = "[Error: fork() failed]\n";
            buildPending.store(true);
            buildRunning.store(false);
            return;
        }

        if (child == 0) {
            // Child process
            // Create a new process group so we can killpg() the whole tree.
            ::setpgid(0, 0);
            // Redirect stdout and stderr to pipe write-end
            ::dup2(pipefd[1], STDOUT_FILENO);
            ::dup2(pipefd[1], STDERR_FILENO);
            ::close(pipefd[0]);
            ::close(pipefd[1]);
            // Execute eris
            const char* args[] = { "./eris", tmpPath.c_str(), nullptr };
            ::execv("./eris", const_cast<char* const*>(args));
            // If exec fails:
            const char* msg = "[Error: execv('./eris') failed]\n";
            ::write(STDERR_FILENO, msg, strlen(msg));
            ::_exit(1);
        }

        // Parent: store PID so Kill button can reach it
        buildPid.store(child);
        ::close(pipefd[1]);

        // Read all output
        std::string output;
        char buf[512];
        ssize_t n;
        while ((n = ::read(pipefd[0], buf, sizeof(buf) - 1)) > 0) {
            buf[n] = '\0';
            output += buf;
        }
        ::close(pipefd[0]);

        // Reap child
        int status = 0;
        ::waitpid(child, &status, 0);
        buildPid.store(-1);

        bool ok = WIFEXITED(status) && WEXITSTATUS(status) == 0;
        bool killed = WIFSIGNALED(status);

        std::string header;
        if (killed)    header = "[Build killed]\n";
        else if (ok)   header = "[Build OK]\n";
        else           header = "[Build failed]\n";

        output = header + output;

        {
            std::lock_guard<std::mutex> lk(outputMutex);
            pendingOutput = std::move(output);
        }
        buildPending.store(true);
        buildRunning.store(false);
    });
}

// ─────────────────────────────────────────────────────────────────────────────
//  File operations
// ─────────────────────────────────────────────────────────────────────────────

void ErisIDE::loadFile(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) {
        consoleOutput = "[Error: could not open " + path + "]\n";
        return;
    }
    std::ostringstream ss;
    ss << f.rdbuf();
    editor.SetText(ss.str());
    editor.SetErrorMarkers({});   // clear stale markers when opening a new file
    currentFilePath = path;

    // If it is a .ersl file, just parse it as a library (read-only view)
    if (fs::path(path).extension() == ".ersl") {
        parseErsl(path);
    } else {
        updateIntelliSense();
    }
}

void ErisIDE::saveFile() {
    if (currentFilePath.empty()) return;
    std::ofstream f(currentFilePath);
    f << editor.GetText();
}

// ─────────────────────────────────────────────────────────────────────────────
//  Console
// ─────────────────────────────────────────────────────────────────────────────

void ErisIDE::renderConsole() {
    if (!consoleVisible) return;
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.06f, 0.05f, 0.04f, 1.f));
    ImGui::BeginChild("##console", ImVec2(0, 120), true);
    ImGui::TextUnformatted(consoleOutput.c_str());
    if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
        ImGui::SetScrollHereY(1.0f);
    ImGui::EndChild();
    ImGui::PopStyleColor();
}

// ─────────────────────────────────────────────────────────────────────────────
//  render() — called every frame
// ─────────────────────────────────────────────────────────────────────────────

void ErisIDE::render() {
    ImGuiIO& io    = ImGui::GetIO();
    float consoleH = consoleVisible ? 145.0f : 24.0f;
    float editorH  = io.DisplaySize.y - consoleH;

    // ── Poll build result ─────────────────────────────────────────────────
    if (buildPending.load()) {
        buildPending.store(false);
        std::string out;
        {
            std::lock_guard<std::mutex> lk(outputMutex);
            out = std::move(pendingOutput);
            pendingOutput.clear();
        }
        consoleOutput  = out;
        consoleVisible = true;
        // Apply error squiggles from the build output
        applyErrorMarkers(out);
    }

    // ── Sidebar ───────────────────────────────────────────────────────────
    renderSidebar();
    float sbW = sidebarVisible ? sidebarWidth : 0.f;

    // ── Editor window ─────────────────────────────────────────────────────
    ImGui::SetNextWindowPos({sbW, 0}, ImGuiCond_Always);
    ImGui::SetNextWindowSize({io.DisplaySize.x - sbW, editorH}, ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {4, 4});
    ImGui::Begin("##editor_win", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove     | ImGuiWindowFlags_MenuBar  |
        ImGuiWindowFlags_NoBringToFrontOnFocus);

    // ── Menu bar ─────────────────────────────────────────────────────────
    if (ImGui::BeginMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Save", "Ctrl+S")) saveFile();
            ImGui::Separator();
            if (ImGui::MenuItem("Refresh Files")) refreshDirEntries();
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Build")) {
            bool busy = buildRunning.load();
            if (ImGui::MenuItem(busy ? "Running..." : "Run", "F5", false, !busy))
                runCurrentFile();
            if (ImGui::MenuItem("Kill", "F6", false, busy))
                killBuild();
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Sidebar",  nullptr, &sidebarVisible);
            ImGui::MenuItem("Console",  nullptr, &consoleVisible);
            ImGui::EndMenu();
        }

        // Right side: spinner + cursor pos
        auto  cpos = editor.GetCursorPosition();
        bool  busy = buildRunning.load();
        char  posStr[64];
        std::snprintf(posStr, sizeof(posStr), "Ln %d  Col %d",
                      cpos.mLine + 1, cpos.mColumn + 1);
        float rightW = ImGui::CalcTextSize(posStr).x + 16.f;
        if (busy) rightW += ImGui::CalcTextSize("[building -]").x + 8.f;

        ImGui::SameLine(ImGui::GetContentRegionAvail().x - rightW);
        if (busy) {
            static const char spinner[] = "|/-\\";
            int tick = (int)(ImGui::GetTime() * 8.0) & 3;
            char spinStr[32];
            std::snprintf(spinStr, sizeof(spinStr), "[building %c]  ", spinner[tick]);
            ImGui::TextColored({0.4f, 1.0f, 0.6f, 1.f}, "%s", spinStr);
            ImGui::SameLine();
        }
        ImGui::TextDisabled("%s", posStr);
        ImGui::EndMenuBar();
    }

    // ── Keyboard shortcuts ────────────────────────────────────────────────
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S, false))  saveFile();
    if (ImGui::IsKeyPressed(ImGuiKey_F5, false))                runCurrentFile();
    if (ImGui::IsKeyPressed(ImGuiKey_F6, false))                killBuild();

    // ── IntelliSense debounce ─────────────────────────────────────────────
    if (editor.IsTextChanged()) {
        intelliSensePending  = true;
        intelliSenseDeadline = Clock::now() + std::chrono::milliseconds(INTELLISENSE_DELAY_MS);

        std::string prefix = extractPrefix(editor);
        if (showSuggestions) {
            if (prefix.empty()) showSuggestions = false;
            else if (prefix != currentPrefix) triggerAutocomplete();
        } else {
            if (prefix.size() >= 2) triggerAutocomplete();
        }
    }

    if (intelliSensePending && Clock::now() >= intelliSenseDeadline) {
        intelliSensePending = false;
        updateIntelliSense();
        std::string prefix = extractPrefix(editor);
        if (showSuggestions || prefix.size() >= 2) triggerAutocomplete();
    }

    // ── Explicit autocomplete triggers ────────────────────────────────────
    bool ctrlSpace = io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Space, false);
    bool dotKey    = ImGui::IsKeyPressed(ImGuiKey_Period, false);
    if (ctrlSpace || dotKey) triggerAutocomplete();

    if (showSuggestions && ImGui::IsKeyPressed(ImGuiKey_Space, false))
        showSuggestions = false;

    // ── Tab: commit autocomplete ──────────────────────────────────────────
    if (showSuggestions && ImGui::IsKeyPressed(ImGuiKey_Tab, false)) {
        if (!suggestions.empty()) {
            std::string ins = suggestions[selectedSuggIdx].name.substr(currentPrefix.size());
            editor.InsertText(ins);
        }
        showSuggestions = false;
        suppressKey(ImGuiKey_Tab);
    }

    // ── Auto-pair insertion ───────────────────────────────────────────────
    // Intercepts typed characters before TextEditor sees them.
    //
    //  Opening chars  →  insert pair, move cursor inside
    //  Closing chars  →  if the char to the right is already that closer,
    //                    skip over it instead of inserting a duplicate
    //  '"'            →  if next char is '"', skip over (avoids triple-quote
    //                    bug); otherwise insert "" and step inside
    //
    if (!showSuggestions) {
        auto lines = editor.GetTextLines();
        auto cur   = editor.GetCursorPosition();
        char nextCh = '\0';
        if (cur.mLine < (int)lines.size()) {
            const auto& ln = lines[cur.mLine];
            if (cur.mColumn < (int)ln.size())
                nextCh = ln[cur.mColumn];
        }

        for (int ci = 0; ci < io.InputQueueCharacters.Size; ++ci) {
            ImWchar ch = io.InputQueueCharacters[ci];
            bool consumed = false;

            auto consume = [&]() {
                io.InputQueueCharacters.erase(&io.InputQueueCharacters[ci]);
                --ci;
                consumed = true;
            };
            auto skipOver = [&]() {
                editor.SetCursorPosition({cur.mLine, cur.mColumn + 1});
                consume();
            };
            auto insertPair = [&](const char* pair) {
                editor.InsertText(pair);
                auto c2 = editor.GetCursorPosition();
                if (c2.mColumn > 0)
                    editor.SetCursorPosition({c2.mLine, c2.mColumn - 1});
                consume();
            };

            if      (ch == '(') { if (nextCh == ')') skipOver(); else insertPair("()"); }
            else if (ch == ')') { if (nextCh == ')') skipOver(); }
            else if (ch == '[') { if (nextCh == ']') skipOver(); else insertPair("[]"); }
            else if (ch == ']') { if (nextCh == ']') skipOver(); }
            else if (ch == '{') { if (nextCh == '}') skipOver(); else insertPair("{}"); }
            else if (ch == '}') { if (nextCh == '}') skipOver(); }
            else if (ch == '"') {
                // If already sitting before a closing quote, just step past it.
                // This prevents the triple-quote bug on the very first press.
                if (nextCh == '"') skipOver();
                else               insertPair("\"\"");
            }

            if (consumed) {
                // Refresh cursor/nextCh in case a later char in the queue also matters
                cur = editor.GetCursorPosition();
                nextCh = '\0';
                if (cur.mLine < (int)lines.size()) {
                    const auto& ln = lines[cur.mLine];
                    if (cur.mColumn < (int)ln.size())
                        nextCh = ln[cur.mColumn];
                }
            }
        }
    }

    // ── Text editor ───────────────────────────────────────────────────────
    editor.Render("##text_editor");

    // ── Popup anchor (after editor.Render) ───────────────────────────────
    if (showSuggestions) {
        ImVec2 editorOrigin = ImGui::GetItemRectMin();
        float  lineH        = ImGui::GetTextLineHeightWithSpacing();
        float  charW        = ImGui::GetFontSize() * 0.60f;
        float  gutterW      = ImGui::CalcTextSize("9999  ").x;
        auto   cur          = editor.GetCursorPosition();

        suggestionPopupPos.x = editorOrigin.x + gutterW + (float)cur.mColumn * charW;
        suggestionPopupPos.y = editorOrigin.y + (float)(cur.mLine + 1) * lineH;

        const float popupW = 340.f, popupH = 280.f;
        if (suggestionPopupPos.x + popupW > io.DisplaySize.x)
            suggestionPopupPos.x = io.DisplaySize.x - popupW - 4.f;
        if (suggestionPopupPos.y + popupH > io.DisplaySize.y)
            suggestionPopupPos.y = editorOrigin.y + (float)(cur.mLine - 1) * lineH - popupH;
    }

    ImGui::End();
    ImGui::PopStyleVar();

    renderAutocomplete();

    // ── Console window ────────────────────────────────────────────────────
    ImGui::SetNextWindowPos({sbW, editorH}, ImGuiCond_Always);
    ImGui::SetNextWindowSize({io.DisplaySize.x - sbW, consoleH}, ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {4, 4});
    ImGui::Begin("##console_win", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove     | ImGuiWindowFlags_NoBringToFrontOnFocus);

    if (ImGui::SmallButton(consoleVisible ? "▼ Console" : "▶ Console"))
        consoleVisible = !consoleVisible;

    if (consoleVisible) {
        ImGui::SameLine();
        if (ImGui::SmallButton("Clear")) consoleOutput.clear();
        if (buildRunning.load()) {
            ImGui::SameLine();
            ImGui::TextColored({0.4f, 1.0f, 0.6f, 1.f}, "  compiling...");
            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Button,        {0.5f, 0.1f, 0.1f, 1.f});
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, {0.7f, 0.1f, 0.1f, 1.f});
            ImGui::PushStyleColor(ImGuiCol_ButtonActive,  {0.9f, 0.1f, 0.1f, 1.f});
            if (ImGui::SmallButton("  ✕ Kill  ")) killBuild();
            ImGui::PopStyleColor(3);
        }
        renderConsole();
    }

    ImGui::End();
    ImGui::PopStyleVar();
}