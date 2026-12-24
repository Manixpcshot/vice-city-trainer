#pragma once

#include <cstddef>
#include <cstdint>

// Borrowed UTF-8 strings and arrays are valid only during the synchronous draw call.
// Keep this layout and the callback signatures in sync with f8_menu.rs.
struct F8MenuRow {
    const char* title;
    const char* detail;
    const char* value;
    uint8_t adjustable;
};

struct F8Armory {
    const char* filter;
    const char* weaponCategory;
    size_t count;
    size_t selected;
    int32_t category;
    int32_t texture; // -1 when no custom image is available
};

struct F8MenuFrame {
    const char* const* tabs;
    size_t tabCount;
    const F8MenuRow* rows;
    size_t rowCount;
    const F8Armory* armory; // null for a regular page
    const char* subpage; // null for a top-level page
    const char* status; // null when idle
    const char* menuKey;
    size_t selectedTab;
    size_t selectedRow;
    float scale;
    float openProgress;
    float artProgress;
    int32_t headerArt; // -1 when the texture is unavailable
    uint8_t rightToLeft;
    uint8_t supported;
    uint8_t usingController;
};

extern "C" {
typedef void F8DrawRect(float x, float y, float w, float h, uint32_t color);
typedef void F8DrawText(const char* label, float x, float y, float maxWidth, float size, uint32_t color, int32_t align);
typedef void F8DrawImage(int32_t texture, float x, float y, float w, float h, float opacity);
typedef const char* F8WeaponName(size_t index);
}

struct F8MenuHost {
    F8DrawRect* rect;
    F8DrawText* text;
    F8DrawImage* image;
    F8WeaponName* weaponName;
};

extern "C" void vice_f8_draw(const F8MenuFrame* frame, const F8MenuHost* host);
