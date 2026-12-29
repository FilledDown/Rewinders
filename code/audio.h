// audio. recorded sfx + music from art/sounds.bin (all CC0) plus some synth sounds, mixed on a separate thread
#pragma once
#include "core.h"
#pragma warning(push, 0)
#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c" // stb_vorbis (public domain)
#include "dr_mp3.h" // dr_mp3 (public domain), for custom music
#pragma warning(pop)

namespace audio {
constexpr int SR = 44100, LOOPS = 7;
struct Sound { std::vector<float> l, r; };
enum Id { ROOM, MUSIC, RUSH, TRAIN, AIR, SHOP, MENU_, /* the rest play once */ TICK, PUNCH_, SMASH_, BLOCK_, PARRY_, CHARGE_, DASH_, SPRING_, SWING, TINK, DING, OUCH, KILL, REWIND, STOPPED, BOOM, JUMP_, LAND, SLIDE_, STEP_, DRY, HORN, CLICK, FLAP, CASH, WIN, LOSE, GO,
    HOVER, COINS, CHIPS, THUD, EPIC, DONE, OPEN, SHUT, OK, NOPE, CONFIRM, TAKEN, COUNT };
// recording names from art/sounds.py. empty = synth only
inline const char* RECORDED[COUNT] = {"", "MUSIC", "RUSH", "", "", "SHOP", "MENU", "", "PUNCH", "SMASH", "BLOCK", "PARRY", "", "", "", "SWING", "TINK", "", "", "", "", "", "BOOM", "", "LAND", "", "STEP", "DRY", "", "CLICK", "FLAP", "CASH", "WIN", "LOSE", "",
    "HOVER", "COINS", "CHIPS", "THUD", "EPIC", "DONE", "OPEN", "SHUT", "OK", "NOPE", "", ""};
inline Sound bank[COUNT];
inline std::vector<Sound> takes[COUNT];
inline std::atomic<bool> ready{false}, quit{false};
inline std::atomic<float> loop_goal[LOOPS], master{0.7f};
struct Stream { stb_vorbis* v = nullptr; short buf[1024 * 2]; };
inline Stream streams[LOOPS];

struct Voice { const Sound* s; double pos; float rate, l, r; };
inline std::vector<Voice> voices;
inline std::mutex lock;
inline std::thread maker, mixer;

// pan: -1 left, 1 right
inline void play(Id id, float vol = 1, float rate = 1, float pan = 0) {
    if (!ready || vol < 0.02f) return;
    static DWORD last[COUNT];
    static Rng pick(GetTickCount());
    DWORD t = GetTickCount();
    if (t - last[id] < 18) return;
    last[id] = t;
    const Sound* s = takes[id].empty() ? &bank[id] : &takes[id][pick.below((int)takes[id].size())];
    std::lock_guard<std::mutex> g(lock);
    if (voices.size() < 48) voices.push_back({s, 0, rate, vol * sqrtf(1 - pan * 0.8f), vol * sqrtf(1 + pan * 0.8f)});
}

// --- synthesis ---
inline float hz(float m) { return 440 * powf(2, (m - 69) / 12); }
inline float sine(float turns) {
    static const std::vector<float> table = [] { std::vector<float> t(4097); for (int i = 0; i < 4097; i++) t[i] = sinf(i * TAU / 4096); return t; }();
    turns -= floorf(turns);
    return table[int(turns * 4096)];
}
inline float rnd() { static Rng r(77); return r.f() * 2 - 1; }
inline void stamp(Sound& s, float at, float secs, float pan, float gain, const std::function<float(float)>& f) {
    size_t n = s.l.size(), start = size_t(at * SR), count = size_t(secs * SR);
    float gl = gain * sqrtf((1 - pan) / 2), gr = gain * sqrtf((1 + pan) / 2);
    for (size_t i = 0; i < count; i++) {
        float x = f(float(i) / SR);
        size_t k = (start + i) % n; // wraps so loops don't click
        s.l[k] += x * gl; s.r[k] += x * gr;
    }
}
inline void blank(Sound& s, float secs) { s.l.assign(size_t(secs * SR), 0); s.r = s.l; }
// comb + allpass reverb, run twice so the tail wraps into the start
inline void reverb(Sound& s, float mix, float feedback, bool loop) {
    for (int ch = 0; ch < 2; ch++) {
        auto& x = ch ? s.r : s.l;
        std::vector<float> wet(x.size());
        int combs[6] = {1557, 1617, 1491, 1422, 1277, 1356}, passes[3] = {556, 441, 341};
        for (int c : combs) {
            std::vector<float> d(c + ch * 23); size_t p = 0; float lp = 0;
            for (int rep = loop ? 0 : 1; rep < 2; rep++) for (size_t i = 0; i < x.size(); i++) {
                float o = d[p]; lp = o * 0.75f + lp * 0.25f;
                d[p] = x[i] + lp * feedback; p = (p + 1) % d.size();
                if (rep) wet[i] += o / 6;
            }
        }
        for (int c : passes) {
            std::vector<float> d(c + ch * 23); size_t p = 0;
            for (int rep = loop ? 0 : 1; rep < 2; rep++) for (size_t i = 0; i < x.size(); i++) {
                float o = d[p], in = wet[i];
                d[p] = in + o * 0.5f; p = (p + 1) % d.size();
                if (rep) wet[i] = o - in * 0.5f;
            }
        }
        for (size_t i = 0; i < x.size(); i++) x[i] += wet[i] * mix;
    }
}
inline void level(Sound& s, float peak) {
    float m = 1e-6f;
    for (auto* c : {&s.l, &s.r}) for (float v : *c) m = std::max(m, fabsf(v));
    for (auto* c : {&s.l, &s.r}) for (float& v : *c) v *= peak / m;
}
// filtered noise whose pitch can move
inline void hiss(Sound& s, const std::function<float(float)>& cutoff, float q, const std::function<float(float)>& env) {
    for (int ch = 0; ch < 2; ch++) {
        float lo = 0, band = 0;
        auto& x = ch ? s.r : s.l;
        for (size_t i = 0; i < x.size(); i++) {
            float t = float(i) / SR, f = 2 * sinf(PI * std::min(cutoff(t), 7000.f) / SR);
            lo += f * band;
            float hi = rnd() - lo - q * band;
            band += f * hi;
            x[i] += band * env(t);
        }
    }
}
inline void seam(Sound& s, float secs) {
    size_t n = size_t(secs * SR), m = s.l.size() - n;
    for (auto* c : {&s.l, &s.r}) {
        for (size_t i = 0; i < n; i++) { float t = float(i) / n; (*c)[i] = (*c)[i] * sqrtf(t) + (*c)[m + i] * sqrtf(1 - t); }
        c->resize(m);
    }
}
inline float bell(float m, float t, float secs) {
    static const float part[4][3] = {{1, 1, 5}, {2, 0.5f, 7}, {2.76f, 0.35f, 9}, {5.4f, 0.2f, 14}};
    float s = 0;
    for (auto& p : part) s += p[1] * sine(hz(m) * p[0] * t) * expf(-t * p[2] / secs);
    return s * clampf(t / 0.002f, 0, 1);
}
inline float clack(float t, float f) { return t < 0 ? 0 : (sine(f * t) * 0.6f + rnd() * 0.5f) * expf(-t * 120); }

// recorded sounds + music from the SOUNDS resource. punches keep a bit of synth thump under them
inline void load_recordings() {
#ifdef _WIN32
    HRSRC r = FindResourceW(nullptr, L"SOUNDS", RT_RCDATA);
    if (!r) return;
    const unsigned char* p = (const unsigned char*)LockResource(LoadResource(nullptr, r));
    const unsigned char* end = p + SizeofResource(nullptr, r);
#else
    const unsigned char* p = _binary_sounds_bin_start;
    const unsigned char* end = _binary_sounds_bin_end;
#endif
    if (end - p < 8 || memcmp(p, "RWSN", 4)) return;
    uint32_t n; memcpy(&n, p + 4, 4); p += 8;
    for (uint32_t i = 0; i < n && end - p >= 20 && !quit; i++) {
        char name[17] = {}; memcpy(name, p, 16);
        uint32_t size; memcpy(&size, p + 16, 4); p += 20;
        if (size > uint32_t(end - p)) return;
        int id = -1;
        for (int k = 0; k < COUNT; k++) if (!strcmp(RECORDED[k], name)) id = k;
        if (id >= 0 && id < LOOPS) streams[id].v = stb_vorbis_open_memory(p, (int)size, nullptr, nullptr);
        else if (id >= 0) {
            int ch = 0, rate = 0; short* pcm = nullptr;
            int frames = stb_vorbis_decode_memory(p, (int)size, &ch, &rate, &pcm);
            if (frames > 0 && ch > 0) {
                Sound s; s.l.resize(frames);
                for (int f = 0; f < frames; f++) s.l[f] = pcm[f * ch] / 32768.f;
                float peak = 0; for (float v : bank[id].l) peak = std::max(peak, fabsf(v));
                if (id == PUNCH_ || id == SMASH_) { s.l.resize(std::max(s.l.size(), bank[id].l.size())); for (size_t f = 0; f < bank[id].l.size(); f++) s.l[f] += bank[id].l[f] * 0.4f; }
                s.r = s.l;
                level(s, peak > 0 ? peak : id == HOVER ? 0.16f : id == OPEN || id == SHUT ? 0.3f : id == EPIC ? 0.8f : 0.5f);
                takes[id].push_back(std::move(s));
            }
            free(pcm);
        }
        p += size;
    }
}
inline void make_all() {
    blank(bank[ROOM], 7);
    hiss(bank[ROOM], [](float t) { return 220 + 60 * sinf(t * TAU / 3); }, 0.6f, [](float) { return 1.f; });
    seam(bank[ROOM], 1); level(bank[ROOM], 0.4f);
    blank(bank[AIR], 5);
    hiss(bank[AIR], [](float t) { return 700 + 250 * sinf(t * TAU / 2); }, 0.7f, [](float) { return 1.f; });
    seam(bank[AIR], 1); level(bank[AIR], 0.5f);
    blank(bank[TRAIN], 2);
    hiss(bank[TRAIN], [](float) { return 160.f; }, 0.3f, [](float) { return 1.2f; });
    for (int i = 0; i < 4; i++) for (float d : {0.f, 0.11f}) stamp(bank[TRAIN], i * 0.5f + d, 0.2f, 0, 1.6f, [](float t) { return (sine(95 * t) + rnd() * 0.5f) * expf(-t * 22); });
    level(bank[TRAIN], 0.8f);

    auto one = [](Id id, float secs, float peak, float wet, const std::function<float(float)>& f) {
        blank(bank[id], secs);
        stamp(bank[id], 0, secs - 0.01f, 0, 1.4f, f);
        if (wet > 0) reverb(bank[id], wet, 0.8f, false);
        level(bank[id], peak);
    };
    auto thump = [](float t, float f, float drop, float fall) { return sine(f * t + drop * (1 - expf(-t * 26))) * expf(-t * fall); };
    // hit and got-hit are the same family so you learn them fast. yours is brighter
    one(CONFIRM, 0.2f, 0.55f, 0.05f, [=](float t) { return (sine(1850 * t) + 0.6f * sine(2790 * t)) * expf(-t * 45) + rnd() * expf(-t * 160) * 0.6f + thump(t, 170, 1.5f, 30) * 0.8f; });
    one(TAKEN, 0.32f, 0.6f, 0.1f, [=](float t) { return thump(t, 72, 2.5f, 14) * 1.3f + (sine(520 * t) + 0.5f * sine(760 * t)) * expf(-t * 30) * 0.35f + rnd() * expf(-t * 40) * 0.25f; });
    one(TICK, 0.12f, 0.5f, 0.1f, [](float t) { return clack(t, 2300) + sine(3900 * t) * expf(-t * 200) * 0.3f; });
    one(PUNCH_, 0.35f, 0.75f, 0.08f, [=](float t) { return thump(t, 105, 2.4f, 20) * 1.3f + rnd() * expf(-t * 55) * 0.7f + (sine(410 * t) + sine(655 * t)) * expf(-t * 26) * 0.25f; });
    one(SMASH_, 1.0f, 0.95f, 0.25f, [=](float t) { float w = 1 + 0.2f * sine(11 * t); return thump(t, 52, 4, 8) * 1.8f + rnd() * expf(-t * 22) * 0.8f + (sine(300 * t) + sine(487 * t)) * expf(-t * 12) * 0.35f + sine(210 * w * t) * expf(-t * 6) * 0.35f; });
    one(BLOCK_, 0.4f, 0.6f, 0.15f, [](float t) { return (sine(520 * t) + sine(1270 * t) * 0.7f + sine(2310 * t) * 0.4f) * expf(-t * 20) + rnd() * expf(-t * 90) * 0.6f; });
    one(PARRY_, 1.0f, 0.75f, 0.4f, [](float t) { return bell(93, t, 0.9f) + bell(100, t, 0.8f) * 0.7f + (sine(760 * t) + rnd()) * expf(-t * 30) * 0.5f; });
    blank(bank[DASH_], 0.45f);
    hiss(bank[DASH_], [](float t) { return 900 + 5200 * expf(-t * 9); }, 0.35f, [](float t) { return expf(-t * 9) * clampf(t / 0.012f, 0, 1); });
    stamp(bank[DASH_], 0, 0.3f, 0, 0.5f, [=](float t) { return thump(t, 120, 2, 18) + clack(t - 0.02f, 1900) * 0.6f; });
    level(bank[DASH_], 0.6f);
    one(CHARGE_, 0.3f, 0.5f, 0.2f, [](float t) { return bell(86, t, 0.4f) + clack(t, 1500); });
    one(SPRING_, 0.8f, 0.7f, 0.2f, [=](float t) { float w = 1 + 0.25f * sine(13 * t) * expf(-t * 3); return thump(t, 90, 2, 16) + sine(310 * w * t) * expf(-t * 7) * 0.7f + sine(617 * w * t) * expf(-t * 9) * 0.4f; });
    blank(bank[SWING], 0.35f);
    hiss(bank[SWING], [](float t) { return 500 + 5000 * t; }, 0.25f, [](float t) { return expf(-t * 11) * clampf(t / 0.05f, 0, 1); });
    level(bank[SWING], 0.5f);
    one(TINK, 0.16f, 0.35f, 0, [](float t) { return (sine(2100 * t) + sine(3470 * t) * 0.6f) * expf(-t * 38) + rnd() * expf(-t * 200) * 0.4f; });
    one(DING, 0.4f, 0.45f, 0, [](float t) { return bell(98, t, 0.5f); });
    one(OUCH, 0.3f, 0.6f, 0, [=](float t) { return thump(t, 110, 2, 16) + (sine(640 * t) + sine(1010 * t)) * expf(-t * 30) * 0.4f; });
    // A kill: a crisp bell, the key winding back up, and a snap
    one(KILL, 1.1f, 0.8f, 0.25f, [=](float t) {
        float s = tanhf(2 * (sine(hz(77) * t) + sine(hz(84) * t))) * expf(-t * 9) * 0.8f + thump(t, 44, 3, 9) * 1.4f;
        for (int i = 0; i < 12; i++) s += clack(t - (0.03f + 0.25f * powf(i / 12.f, 0.8f)), 1200.f + i * 130) * 0.8f;
        return s + (t > 0.29f ? clack(t - 0.29f, 600) * 1.6f : 0);
    });
    one(REWIND, 0.6f, 0.65f, 0.3f, [=](float t) {
        float s = 0;
        for (int i = 0; i < 14; i++) s += clack(t - 0.35f * powf(i / 14.f, 0.7f), 900.f + i * 160) * 0.6f;
        return s + sine(t * (240 + 900 * t)) * smooth(0, 0.3f, t) * (t < 0.36f ? 0.5f : expf(-(t - 0.36f) * 25) * 0.5f);
    });
    one(STOPPED, 1.6f, 0.75f, 0.3f, [=](float t) {
        float s = 0;
        for (int i = 0; i < 9; i++) s += clack(t - 0.9f * powf(i / 9.f, 1.7f), 1900.f - i * 140) * 0.8f;
        float w = 1 + 0.3f * sine(9 * t);
        return s + (t > 0.95f ? sine(190 * w * (t - 0.95f)) * expf(-(t - 0.95f) * 6) : 0);
    });
    one(BOOM, 1.3f, 0.9f, 0.4f, [=](float t) { return thump(t, 42, 4, 6) * 1.7f + rnd() * expf(-t * 8) * 0.8f + sine(420 * (1 + 0.2f * sine(17 * t)) * t) * expf(-t * 6) * 0.25f; });
    one(JUMP_, 0.2f, 0.22f, 0, [](float t) { return sine(t * (260 + 900 * t)) * expf(-t * 18); });
    one(LAND, 0.22f, 0.4f, 0, [=](float t) { return thump(t, 90, 1, 24) + rnd() * expf(-t * 60) * 0.4f; });
    blank(bank[SLIDE_], 0.8f);
    hiss(bank[SLIDE_], [](float t) { return 2400 - 1600 * t; }, 0.4f, [](float t) { return expf(-t * 3) * clampf(t / 0.03f, 0, 1); });
    level(bank[SLIDE_], 0.35f);
    one(STEP_, 0.12f, 0.3f, 0, [=](float t) { return thump(t, 160, 0.6f, 50) + clack(t, 1300) * 0.5f; });
    one(DRY, 0.15f, 0.3f, 0, [](float t) { return clack(t, 500); });
    one(HORN, 2.2f, 0.8f, 0.7f, [](float t) { float e = clampf(t / 0.06f, 0, 1) * ((t > 0.45f && t < 0.6f) ? 0.f : 1.f) * clampf((1.7f - t) / 0.4f, 0, 1), s = 0; for (float m : {65.f, 69.f, 72.f, 74.f}) for (int k = 1; k < 4; k++) s += sine(hz(m) * k * t) / k; return s * e + rnd() * 0.25f * e; });
    one(CLICK, 0.15f, 0.4f, 0.1f, [](float t) { return clack(t, 900) + sine(420 * t) * expf(-t * 50) * 0.4f; });
    one(FLAP, 0.06f, 0.22f, 0, [](float t) { return rnd() * expf(-t * 160) + sine(700 * t) * expf(-t * 120) * 0.5f; });
    one(CASH, 1.2f, 0.7f, 0.2f, [](float t) { float s = clack(t, 700) * 1.2f + clack(t - 0.07f, 420) * 1.4f + (t > 0.14f ? bell(100, t - 0.14f, 0.9f) : 0) + (t > 0.2f ? bell(105, t - 0.2f, 0.9f) * 0.7f : 0); for (int i = 0; i < 6; i++) s += clack(t - 0.3f - i * 0.035f, 3200.f + i * 170) * 0.35f; return s; });
    one(GO, 0.9f, 0.6f, 0.4f, [](float t) { return tanhf(3 * (sine(hz(53) * t) + sine(hz(60) * t) + 0.6f * sine(hz(65) * t))) * expf(-t * 5) + rnd() * expf(-t * 30) * 0.4f; });
    blank(bank[WIN], 4);
    const int up[7] = {53, 56, 60, 65, 68, 72, 77};
    for (int i = 0; i < 7; i++) stamp(bank[WIN], i * 0.11f, 2.5f, (i - 3) * 0.2f, 1, [m = up[i]](float t) { return tanhf(2.5f * (sine(hz(float(m)) * t) + 0.7f * sine(hz(float(m)) * 1.504f * t))) * expf(-t * 4.5f); });
    reverb(bank[WIN], 0.6f, 0.84f, false); level(bank[WIN], 0.7f);
    blank(bank[LOSE], 4);
    const int down[5] = {65, 63, 60, 56, 53};
    for (int i = 0; i < 5; i++) stamp(bank[LOSE], i * (0.16f + i * 0.05f), 2, 0, 1, [m = down[i]](float t) { return tanhf(2 * sine(hz(float(m - 12)) * t)) * expf(-t * 4); });
    reverb(bank[LOSE], 0.6f, 0.84f, false); level(bank[LOSE], 0.6f);
    load_recordings();
    ready = true;
}

// --- custom music (.ogg/.mp3 from a folder) ---
inline std::vector<std::vector<unsigned char>> mine;
inline std::vector<std::string> mine_names;
inline std::atomic<int> song_now{-1}, song_serial{0};
inline std::atomic<bool> skip_song{false}, shuffle{false};
inline std::atomic<bool> use_mine{false};
struct Own { int track = -1; stb_vorbis* v = nullptr; drmp3* m = nullptr; int rate = SR, ch = 2; std::vector<float> fifo; double pos = 0; };
inline Own own;
inline void own_close() { if (own.v) stb_vorbis_close(own.v); if (own.m) { drmp3_uninit(own.m); delete own.m; } own.v = nullptr; own.m = nullptr; own.fifo.clear(); own.pos = 0; }
inline bool own_open(int k) {
    own_close();
    if (mine.empty()) return false;
    own.track = ((k % (int)mine.size()) + (int)mine.size()) % (int)mine.size();
    if (shuffle && mine.size() > 2 && k != 0) { static Rng r(GetTickCount()); int pick; do pick = r.below((int)mine.size()); while (pick == song_now); own.track = pick; }
    song_now = own.track; song_serial++;
    const auto& b = mine[own.track];
    if (b.size() > 4 && !memcmp(b.data(), "OggS", 4)) {
        own.v = stb_vorbis_open_memory(b.data(), (int)b.size(), nullptr, nullptr);
        if (own.v) { stb_vorbis_info i = stb_vorbis_get_info(own.v); own.rate = (int)i.sample_rate; own.ch = i.channels; }
    } else {
        own.m = new drmp3;
        if (drmp3_init_memory(own.m, b.data(), b.size(), nullptr)) { own.rate = (int)own.m->sampleRate; own.ch = (int)own.m->channels; } else { delete own.m; own.m = nullptr; }
    }
    if (own.rate < 8000 || own.rate > 192000 || own.ch < 1) { own_close(); return false; }
    return own.v || own.m;
}
inline int own_raw(float* out, int frames) { // 0 when the song's over
    static short tmp[4096 * 8];
    frames = std::min(frames, 4096);
    int got = 0;
    if (own.v) got = stb_vorbis_get_samples_short_interleaved(own.v, 2, tmp, frames * 2);
    else if (own.m) { got = (int)drmp3_read_pcm_frames_s16(own.m, frames, tmp); if (own.ch == 1) for (int i = got - 1; i >= 0; i--) { tmp[i * 2] = tmp[i]; tmp[i * 2 + 1] = tmp[i]; } else if (own.ch > 2) for (int i = 0; i < got; i++) { tmp[i * 2] = tmp[i * own.ch]; tmp[i * 2 + 1] = tmp[i * own.ch + 1]; } }
    for (int i = 0; i < got * 2; i++) out[i] = tmp[i] / 32768.f;
    return got;
}
inline void own_fill(float* dst, int N) {
    if (skip_song.exchange(false) && !mine.empty()) own_open(own.track + 1);
    if (own.track < 0 && !own_open(0)) { std::fill(dst, dst + N * 2, 0.f); return; }
    const double step = double(own.rate) / SR;
    const size_t need = size_t(own.pos + N * step) + 2;
    static float chunk[4096 * 2];
    for (int tries = 0; own.fifo.size() / 2 < need && tries < (int)mine.size() + 2;) {
        int got = (own.v || own.m) ? own_raw(chunk, 1024) : 0;
        if (got > 0) own.fifo.insert(own.fifo.end(), chunk, chunk + got * 2);
        else { tries++; own_open(own.track + 1); }
    }
    for (int i = 0; i < N; i++) {
        const size_t a = size_t(own.pos); const float f = float(own.pos - a);
        if ((a + 1) * 2 + 1 < own.fifo.size()) for (int c = 0; c < 2; c++) dst[i * 2 + c] = own.fifo[a * 2 + c] * (1 - f) + own.fifo[(a + 1) * 2 + c] * f; else dst[i * 2] = dst[i * 2 + 1] = 0;
        own.pos += step;
    }
    const size_t used = std::min(size_t(own.pos), own.fifo.size() / 2);
    own.fifo.erase(own.fifo.begin(), own.fifo.begin() + used * 2); own.pos -= double(used);
}
// max 40 songs, 60MB each, so a weird folder can't eat all the memory
inline int load_mine(const std::string& dir) {
    std::vector<std::vector<unsigned char>> got; std::vector<std::string> names_;
#ifdef _WIN32
    const std::wstring wdir(dir.begin(), dir.end());
    for (const wchar_t* ext : {L"\\*.ogg", L"\\*.mp3"}) {
        WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((wdir + ext).c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE) continue;
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY || fd.nFileSizeHigh || fd.nFileSizeLow > 60u << 20 || got.size() >= 40) continue;
            HANDLE f = CreateFileW((wdir + L"\\" + fd.cFileName).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
            if (f == INVALID_HANDLE_VALUE) continue;
            std::vector<unsigned char> b(fd.nFileSizeLow); DWORD n = 0;
            if (ReadFile(f, b.data(), (DWORD)b.size(), &n, nullptr) && n == b.size() && n > 1024) {
                got.push_back(std::move(b));
                std::string name; for (const wchar_t* c = fd.cFileName; *c && *c != L'.'; c++) name += *c >= 32 && *c < 127 ? char(*c) : '?';
                for (char& c : name) if (c == '_') c = ' ';
                names_.push_back(name.substr(0, 40));
            }
            CloseHandle(f);
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
#else
    std::error_code ec;
    std::vector<std::filesystem::path> files;
    for (const auto& e : std::filesystem::directory_iterator(dir, ec)) {
        if (!e.is_regular_file(ec)) continue;
        std::string ext = e.path().extension().string();
        for (char& c : ext) c = char(tolower((unsigned char)c));
        if (ext != ".ogg" && ext != ".mp3") continue;
        const auto sz = e.file_size(ec);
        if (ec || sz > (60u << 20) || sz <= 1024) continue;
        files.push_back(e.path());
        if (files.size() >= 40) break;
    }
    std::sort(files.begin(), files.end());
    for (const auto& path : files) {
        FILE* f = fopen(path.c_str(), "rb"); if (!f) continue;
        std::vector<unsigned char> b((size_t)std::filesystem::file_size(path, ec));
        const size_t n = fread(b.data(), 1, b.size(), f); fclose(f);
        if (n == b.size() && n > 1024) {
            got.push_back(std::move(b));
            std::string name = path.stem().string();
            for (char& c : name) if (c == '_') c = ' ';
            names_.push_back(name.substr(0, 40));
        }
    }
#endif
    std::lock_guard<std::mutex> g(lock);
    own_close(); own.track = -1; mine = std::move(got); mine_names = std::move(names_); song_now = -1;
    return (int)mine.size();
}
// fills n (up to 512) stereo frames. the speaker thread calls it, and so does --clip, one video frame at a time
inline void mix_block(int16_t* out, int N) {
    static float vol[LOOPS] = {}; static size_t at[LOOPS] = {}; static float lv = master, own_vol = 0; static float own_buf[512 * 2];
    std::lock_guard<std::mutex> g(lock);
    bool live[LOOPS] = {};
    const bool yours = use_mine && !mine.empty();
    const float own_goal = yours ? std::max(loop_goal[MENU_].load(), loop_goal[MUSIC].load()) : 0.f;
    const bool own_live = own_vol > 1e-4f || own_goal > 1e-4f;
    if (ready && own_live) own_fill(own_buf, N);
    if (ready) for (int k = 0; k < LOOPS; k++) {
        Stream& st = streams[k];
        if (!st.v || (vol[k] < 1e-4f && loop_goal[k] < 1e-4f) || (yours && (k == MENU_ || k == MUSIC))) continue;
        int got = 0, tries = 0;
        while (got < N && tries < 3) { int m = stb_vorbis_get_samples_short_interleaved(st.v, 2, st.buf + got * 2, (N - got) * 2); if (m > 0) got += m; else { stb_vorbis_seek_start(st.v); tries++; } }
        for (int i = got * 2; i < N * 2; i++) st.buf[i] = 0;
        live[k] = true;
    }
    for (int i = 0; i < N; i++) {
        float L = 0, R = 0;
        if (ready) {
            for (int k = 0; k < LOOPS; k++) {
                vol[k] += ((yours && (k == MENU_ || k == MUSIC) ? 0.f : loop_goal[k].load()) - vol[k]) * 0.00008f;
                if (streams[k].v) { if (live[k]) { L += streams[k].buf[i * 2] * (vol[k] / 32768); R += streams[k].buf[i * 2 + 1] * (vol[k] / 32768); } continue; }
                auto& s = bank[k];
                if (s.l.empty()) continue;
                L += s.l[at[k]] * vol[k]; R += s.r[at[k]] * vol[k];
                at[k] = (at[k] + 1) % s.l.size();
            }
            own_vol += (own_goal - own_vol) * 0.00008f;
            if (own_live) { L += own_buf[i * 2] * own_vol * 1.4f; R += own_buf[i * 2 + 1] * own_vol * 1.4f; }
            for (auto& v : voices) {
                auto& s = *v.s; size_t p = size_t(v.pos);
                if (p < s.l.size()) { L += s.l[p] * v.l; R += s.r[p] * v.r; }
                v.pos += v.rate;
            }
        }
        lv += (master - lv) * 0.0005f;
        out[i * 2] = int16_t(tanhf(L * lv) * 32000); out[i * 2 + 1] = int16_t(tanhf(R * lv) * 32000);
    }
    std::erase_if(voices, [](const Voice& v) { return size_t(v.pos) >= v.s->l.size(); });
}
inline void mix_loop() {
#ifdef _WIN32
    HANDLE ev = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    WAVEFORMATEX wf{WAVE_FORMAT_PCM, 2, SR, SR * 4, 4, 16, 0};
    HWAVEOUT out;
    if (waveOutOpen(&out, WAVE_MAPPER, &wf, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return; // no audio device, run silent
    constexpr int N = 512, B = 4;
    static int16_t buf[B][N * 2];
    WAVEHDR hd[B] = {};
    for (int i = 0; i < B; i++) { hd[i].lpData = (LPSTR)buf[i]; hd[i].dwBufferLength = sizeof buf[i]; waveOutPrepareHeader(out, &hd[i], sizeof hd[i]); hd[i].dwFlags |= WHDR_DONE; }
    while (!quit) {
        for (int b = 0; b < B; b++) {
            if (!(hd[b].dwFlags & WHDR_DONE)) continue;
            mix_block(buf[b], N);
            hd[b].dwFlags &= ~WHDR_DONE;
            waveOutWrite(out, &hd[b], sizeof hd[b]);
        }
        WaitForSingleObject(ev, 50);
    }
    waveOutReset(out);
    waveOutClose(out);
#else
    SDL_AudioSpec want{}; want.freq = SR; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 1024;
    SDL_AudioDeviceID dev = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);
    if (!dev) return; // no audio device, run silent
    SDL_PauseAudioDevice(dev, 0);
    constexpr int N = 512;
    static int16_t buf[N * 2];
    while (!quit) {
        if (SDL_GetQueuedAudioSize(dev) <= sizeof buf * 2) { mix_block(buf, N); SDL_QueueAudio(dev, buf, sizeof buf); }
        else SDL_Delay(2);
    }
    SDL_CloseAudioDevice(dev);
#endif
}
inline void start() {
#ifndef _WIN32
    SDL_InitSubSystem(SDL_INIT_AUDIO); // main thread opens the subsystem; the device itself opens on the mixer thread
#endif
    maker = std::thread(make_all); mixer = std::thread(mix_loop);
}
inline void stop() { quit = true; if (maker.joinable()) maker.join(); if (mixer.joinable()) mixer.join(); }
} // namespace audio
