// Profile pictures. Yours is any PNG, JPEG or BMP, cropped square and shrunk to 128 pixels, kept in your account folder.
// Everyone's sits in one strip of nine squares on the graphics card: one per player in the match, then yours, big.
// Online, each picture travels as 32 by 32 pixels. Anyone without one gets a block face in their colour.
#pragma once
#include <commdlg.h>
#include "stb_image.h" // declarations only; stb_image.c builds it

namespace avatar {
constexpr int BIG = 128, LITTLE = 32, SLOTS = PLAYERS + 1, MINE = PLAYERS;
inline GLuint tex = 0;
inline std::vector<uint8_t> big; // yours, BIG x BIG RGBA, or empty
inline uint8_t little[LITTLE * LITTLE * 3]; // yours, for sending
inline void ensure() {
    if (tex) return;
    glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, BIG * SLOTS, BIG, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    for (GLenum k : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, k, GL_LINEAR);
    for (GLenum k : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, k, GL_CLAMP_TO_EDGE);
}
inline void put(int slot, const uint8_t* rgba) { ensure(); glBindTexture(GL_TEXTURE_2D, tex); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexSubImage2D(GL_TEXTURE_2D, 0, slot * BIG, 0, BIG, BIG, GL_RGBA, GL_UNSIGNED_BYTE, rgba); }
inline void put_little(int slot, const uint8_t* rgb) { // 32 to 128, each pixel a 4x4 block: it looks like the fighters
    static uint8_t o[BIG * BIG * 4];
    for (int y = 0; y < BIG; y++) for (int x = 0; x < BIG; x++) { const uint8_t* p = rgb + ((y / 4) * LITTLE + x / 4) * 3; uint8_t* q = o + (y * BIG + x) * 4; q[0] = p[0]; q[1] = p[1]; q[2] = p[2]; q[3] = 255; }
    put(slot, o);
}
// No picture: a blocky face in their colour, with eyes that depend on who they are
inline void made_up(int slot, V3 c, int who) {
    static uint8_t o[BIG * BIG * 4];
    auto g8 = [](float v) { return uint8_t(std::clamp(powf(std::max(v, 0.f), 1 / 2.2f), 0.f, 1.f) * 255); };
    const int eyes = who % 4;
    for (int y = 0; y < BIG; y++) for (int x = 0; x < BIG; x++) {
        const int bx = x / 16, by = y / 16; V3 k = c * 0.25f; // an 8 by 8 picture, scaled up
        if (bx >= 1 && bx <= 6 && by >= 1) k = c * (by == 1 ? 1.15f : 0.9f); // the head
        if (by >= 3 && by <= 4 && bx >= 2 && bx <= 5) k = {0.05f, 0.05f, 0.06f}; // the visor
        if (by == 3 && ((eyes == 0 && (bx == 2 || bx == 5)) || (eyes == 1 && bx >= 2 && bx <= 5) || (eyes == 2 && (bx == 3 || bx == 4)) || (eyes == 3 && bx == 2))) k = bright_of(c) * 1.2f;
        uint8_t* q = o + (y * BIG + x) * 4; q[0] = g8(k.x); q[1] = g8(k.y); q[2] = g8(k.z); q[3] = 255;
    }
    put(slot, o);
}
inline std::string path() { return account.empty() ? "" : accounts::folder(account) + "\\avatar.rgba"; }
inline void shrink() { for (int y = 0; y < LITTLE; y++) for (int x = 0; x < LITTLE; x++) for (int c = 0; c < 3; c++) { int sum = 0; for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) sum += big[((y * 4 + j) * BIG + x * 4 + i) * 4 + c]; little[(y * LITTLE + x) * 3 + c] = uint8_t(sum / 16); } }
inline void load_mine() { // after signing in
    big.clear();
    FILE* f; const std::string p = path();
    if (!p.empty() && !fopen_s(&f, p.c_str(), "rb")) { big.resize(BIG * BIG * 4); if (fread(big.data(), 1, big.size(), f) != big.size()) big.clear(); fclose(f); }
    if (big.empty()) { made_up(MINE, PAINTS[save.paint], 0); return; }
    put(MINE, big.data()); shrink();
}
// Opens a picture: at most 10 MB, at most 8192 pixels a side, decoded by stb_image, cropped to the middle square, averaged down.
inline std::string from_file(const std::wstring& file) {
    HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return "Couldn't open that file.";
    LARGE_INTEGER size{}; GetFileSizeEx(h, &size);
    if (size.QuadPart <= 0 || size.QuadPart > (10 << 20)) { CloseHandle(h); return "Pictures can be up to 10 MB."; }
    std::vector<uint8_t> bytes((size_t)size.QuadPart); DWORD n = 0;
    const bool read_ = ReadFile(h, bytes.data(), (DWORD)bytes.size(), &n, nullptr) && n == bytes.size(); CloseHandle(h);
    if (!read_) return "Couldn't read that file.";
    int w = 0, hh = 0, ch = 0;
    unsigned char* px = stbi_load_from_memory(bytes.data(), (int)bytes.size(), &w, &hh, &ch, 4);
    if (!px || w < 16 || hh < 16) { if (px) stbi_image_free(px); return "That isn't a picture this can read (PNG, JPEG or BMP)."; }
    const int side = std::min(w, hh), ox = (w - side) / 2, oy = (hh - side) / 2;
    big.assign(BIG * BIG * 4, 255);
    for (int y = 0; y < BIG; y++) for (int x = 0; x < BIG; x++) { // average every source pixel that lands in this one
        const int x0 = ox + x * side / BIG, x1 = std::max(x0 + 1, ox + (x + 1) * side / BIG), y0 = oy + y * side / BIG, y1 = std::max(y0 + 1, oy + (y + 1) * side / BIG);
        uint32_t s[4] = {}; int cnt = 0;
        for (int j = y0; j < y1; j += std::max(1, (y1 - y0) / 4)) for (int i = x0; i < x1; i += std::max(1, (x1 - x0) / 4)) { const unsigned char* p = px + (j * w + i) * 4; for (int c = 0; c < 4; c++) s[c] += p[c]; cnt++; }
        for (int c = 0; c < 3; c++) big[(y * BIG + x) * 4 + c] = uint8_t(s[c] / cnt);
    }
    stbi_image_free(px);
    FILE* f; if (!path().empty() && !fopen_s(&f, path().c_str(), "wb")) { fwrite(big.data(), 1, big.size(), f); fclose(f); }
    put(MINE, big.data()); shrink();
    return "";
}
inline void remove_mine() { big.clear(); if (!path().empty()) DeleteFileA(path().c_str()); made_up(MINE, PAINTS[save.paint], 0); }
inline std::wstring choose() { // the usual Windows "open a file" box
    wchar_t file[MAX_PATH] = L"";
    OPENFILENAMEW o{sizeof o}; o.hwndOwner = wnd; o.lpstrFilter = L"Pictures (PNG, JPEG, BMP)\0*.png;*.jpg;*.jpeg;*.bmp\0"; o.lpstrFile = file; o.nMaxFile = MAX_PATH; o.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    return GetOpenFileNameW(&o) ? std::wstring(file) : L"";
}
} // namespace avatar
