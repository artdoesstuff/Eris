#pragma once
#include "vendor/TextEditor.h"
#include "../src/semantics.hpp"
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <signal.h>
#include <sys/types.h>

// ─────────────────────────────────────────────────────────────────────────────
//  SuggestionItem
// ─────────────────────────────────────────────────────────────────────────────
struct SuggestionItem {
    std::string name;
    std::string type;
    std::string signature;
    bool isFunction = false;
    bool isStruct   = false;
    bool isEnum     = false;
};

class ErisIDE {
public:
    ErisIDE();
    ~ErisIDE();
    void render();
    void loadFile(const std::string& path);
    void saveFile();

private:
    // ── Core render helpers ───────────────────────────────────────────────────
    void renderSidebar();
    void renderEditor(float sidebarW);
    void renderAutocomplete();
    void renderConsole();

    // ── Actions ───────────────────────────────────────────────────────────────
    void updateIntelliSense();
    void triggerAutocomplete();
    void runCurrentFile();
    void killBuild();

    // ── Library / ersl support ────────────────────────────────────────────────
    void loadLibraryFiles();           // scan CWD for *.ersl and merge into semantics
    void parseErsl(const std::string& path);

    // ── Error markers ─────────────────────────────────────────────────────────
    void applyErrorMarkers(const std::string& buildOutput);

    // ── Auto-pair helpers ─────────────────────────────────────────────────────
    // Returns true if the key was consumed (caller should suppress it).
    bool handleAutoPair(ImGuiKey key, char open, char close, const std::string& openStr, const std::string& closeStr);
    void suppressKey(ImGuiKey key);

    // ── Editor ───────────────────────────────────────────────────────────────
    TextEditor  editor;
    std::string currentFilePath;
    std::string projectRoot;           // CWD at startup, used for sidebar

    // ── Clock alias (must appear before any Clock::time_point members) ───────
    using Clock = std::chrono::steady_clock;

    // ── Sidebar state ─────────────────────────────────────────────────────────
    float       sidebarWidth    = 220.f;
    bool        sidebarVisible  = true;
    // Sidebar directory entries: (display name, full path, is_dir)
    struct DirEntry { std::string name; std::string path; bool isDir; };
    std::vector<DirEntry> dirEntries;
    std::string           openedDir;   // currently shown directory
    Clock::time_point     lastDirScan;
    static constexpr int  DIR_SCAN_INTERVAL_MS = 2000;

    // ── New file modal ────────────────────────────────────────────────────
    bool        showNewFileModal  = false;
    char        newFileName[256]  = {};
    std::string newFileDir;        // directory to create the file in
    void        createNewFile();   // opens the modal; call from button/context menu

    void refreshDirEntries();

    // ── Symbol table ─────────────────────────────────────────────────────────
    SymbolTableBuilder semantics;

    // ── Autocomplete ─────────────────────────────────────────────────────────
    bool        showSuggestions = false;
    int         selectedSuggIdx = 0;
    std::string currentPrefix;
    std::vector<SuggestionItem> suggestions;
    ImVec2      suggestionPopupPos = {0, 0};

    // ── IntelliSense debounce ─────────────────────────────────────────────────
    static constexpr int INTELLISENSE_DELAY_MS = 300;
    bool              intelliSensePending  = false;
    Clock::time_point intelliSenseDeadline;

    // ── Build thread ──────────────────────────────────────────────────────────
    std::thread       buildThread;
    std::atomic<bool> buildRunning {false};
    std::atomic<bool> buildPending {false};
    std::mutex        outputMutex;
    std::string       pendingOutput;
    // PID of the child process so we can SIGKILL it.
    std::atomic<pid_t> buildPid {-1};

    // ── Console ───────────────────────────────────────────────────────────────
    std::string consoleOutput;
    bool        consoleVisible = true;
};