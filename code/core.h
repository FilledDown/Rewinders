// math, rng, noise, and loading GL functions by hand. no libraries on purpose
#pragma once
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <GL/gl.h>
#else
#include "linux_compat.h"
#include <SDL2/SDL.h>
#include <GL/gl.h>
#endif
// #include <filesystem> (in core.h for linux)
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <chrono>
#include <utility>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

constexpr float PI = 3.14159265f, TAU = 6.2831853f;
inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
inline float toward(float x, float goal, float step) { return x < goal ? std::min(x + step, goal) : std::max(x - step, goal); }
inline float ease(float rate, float dt) { return 1 - expf(-rate * dt); }

struct V3 { float x = 0, y = 0, z = 0; };
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator-(V3 a) { return {-a.x, -a.y, -a.z}; }
inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline V3 operator*(V3 a, V3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline V3& operator+=(V3& a, V3 b) { return a = a + b; }
inline V3& operator-=(V3& a, V3 b) { return a = a - b; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(V3 a) { return sqrtf(dot(a, a)); }
inline V3 norm(V3 a) { float l = len(a); return l > 1e-8f ? a * (1 / l) : V3{0, 1, 0}; }
inline V3 mix(V3 a, V3 b, float t) { return a + (b - a) * t; }
inline V3 turn(V3 a, V3 b, float t) {
    if (dot(a, b) < -0.98f) b = norm(b + V3{0.23f, 0.11f, 0.17f});
    return norm(mix(a, b, clampf(t, 0, 1)));
}
inline V3 hex(unsigned c) {
    auto f = [](unsigned v) { return powf(v / 255.f, 2.2f); };
    return {f(c >> 16 & 255), f(c >> 8 & 255), f(c & 255)};
}

struct M4 { float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; };
inline M4 frame(V3 x, V3 y, V3 z, V3 p) { return {{x.x, x.y, x.z, 0, y.x, y.y, y.z, 0, z.x, z.y, z.z, 0, p.x, p.y, p.z, 1}}; }
inline V3 col(const M4& a, int c) { return {a.m[c * 4], a.m[c * 4 + 1], a.m[c * 4 + 2]}; }
inline V3 rotate(const M4& a, V3 v) { return col(a, 0) * v.x + col(a, 1) * v.y + col(a, 2) * v.z; }
inline V3 apply(const M4& a, V3 v) { return rotate(a, v) + col(a, 3); }
inline M4 operator*(const M4& a, const M4& b) {
    M4 r;
    for (int c = 0; c < 4; c++) for (int i = 0; i < 4; i++) {
        float s = 0;
        for (int k = 0; k < 4; k++) s += a.m[k * 4 + i] * b.m[c * 4 + k];
        r.m[c * 4 + i] = s;
    }
    return r;
}
inline M4 move(V3 p) { return frame({1, 0, 0}, {0, 1, 0}, {0, 0, 1}, p); }
inline M4 scale(V3 s) { return frame({s.x, 0, 0}, {0, s.y, 0}, {0, 0, s.z}, {}); }
inline M4 rotX(float a) { float c = cosf(a), s = sinf(a); return frame({1, 0, 0}, {0, c, s}, {0, -s, c}, {}); }
inline M4 rotY(float a) { float c = cosf(a), s = sinf(a); return frame({c, 0, -s}, {0, 1, 0}, {s, 0, c}, {}); }
inline M4 rotZ(float a) { float c = cosf(a), s = sinf(a); return frame({c, s, 0}, {-s, c, 0}, {0, 0, 1}, {}); }
// looking down -Z: yaw, pitch, roll
inline M4 euler(float pitch, float yaw, float roll) { return rotY(yaw) * rotX(pitch) * rotZ(roll); }

struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed = 1) : s(seed * 2654435761u + 1013904223u) { u(); u(); }
    uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; if (!s) s = 88675123; return s; }
    float f() { return (u() >> 8) / 16777216.f; }
    float in(float a, float b) { return a + f() * (b - a); }
    int below(int n) { return int(u() % uint32_t(n)); }
};
inline uint32_t hash3(int x, int y, int z, uint32_t seed = 0) {
    uint32_t h = x * 374761393u ^ y * 668265263u ^ z * 1440662683u ^ seed * 2246822519u;
    h = (h ^ h >> 13) * 1274126177u;
    return h ^ h >> 16;
}
// smooth noise, -1 to 1
inline float noise(V3 p, uint32_t seed = 0) {
    int X = (int)floorf(p.x), Y = (int)floorf(p.y), Z = (int)floorf(p.z);
    float u = p.x - X, v = p.y - Y, w = p.z - Z;
    u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v); w = w * w * (3 - 2 * w);
    auto h = [&](int a, int b, int c) { return hash3(X + a, Y + b, Z + c, seed) / 4294967296.f; };
    float a = lerpf(lerpf(h(0, 0, 0), h(1, 0, 0), u), lerpf(h(0, 1, 0), h(1, 1, 0), u), v);
    float b = lerpf(lerpf(h(0, 0, 1), h(1, 0, 1), u), lerpf(h(0, 1, 1), h(1, 1, 1), u), v);
    return lerpf(a, b, w) * 2 - 1;
}

// --- GL loader (anything past 1.1 has to be fetched by hand) ---
typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;
#ifdef _WIN32
enum {
    GL_VERTEX_SHADER = 0x8B31, GL_FRAGMENT_SHADER = 0x8B30, GL_COMPILE_STATUS = 0x8B81, GL_LINK_STATUS = 0x8B82,
    GL_ARRAY_BUFFER = 0x8892, GL_UNIFORM_BUFFER = 0x8A11, GL_STATIC_DRAW = 0x88E4, GL_DYNAMIC_DRAW = 0x88E8,
    GL_FRAMEBUFFER = 0x8D40, GL_READ_FRAMEBUFFER = 0x8CA8, GL_DRAW_FRAMEBUFFER = 0x8CA9, GL_RENDERBUFFER = 0x8D41,
    GL_COLOR_ATTACHMENT0 = 0x8CE0, GL_DEPTH_ATTACHMENT = 0x8D00, GL_FRAMEBUFFER_COMPLETE = 0x8CD5,
    GL_RGBA16F = 0x881A, GL_DEPTH_COMPONENT32F = 0x8CAC, GL_HALF_FLOAT = 0x140B, GL_R8 = 0x8229, GL_RED_ = 0x1903,
    GL_TEXTURE0 = 0x84C0, GL_CLAMP_TO_EDGE = 0x812F, GL_MULTISAMPLE = 0x809D, GL_COMPARE_MODE_ = 0x884C, GL_COMPARE_REF_ = 0x884E,
};
#else
// gl.h already has every constant above except these three (same values)
enum { GL_RED_ = 0x1903, GL_COMPARE_MODE_ = 0x884C, GL_COMPARE_REF_ = 0x884E };
#endif
#ifdef _WIN32
#define GL_ACTIVE(X) X(void, ActiveTexture, (GLenum)) // windows: fetched like the rest
#else
#define GL_ACTIVE(X) // linux: glActiveTexture is core GL 1.3, straight from libGL
#endif
#define GL_FUNCS(X) \
    X(GLuint, CreateShader, (GLenum)) X(void, ShaderSource, (GLuint, GLsizei, const GLchar* const*, const GLint*)) X(void, CompileShader, (GLuint)) \
    X(void, GetShaderiv, (GLuint, GLenum, GLint*)) X(void, GetShaderInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*)) X(GLuint, CreateProgram, (void)) \
    X(void, AttachShader, (GLuint, GLuint)) X(void, LinkProgram, (GLuint)) X(void, GetProgramiv, (GLuint, GLenum, GLint*)) \
    X(void, GetProgramInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*)) X(void, UseProgram, (GLuint)) X(GLint, GetUniformLocation, (GLuint, const GLchar*)) \
    X(void, Uniform1i, (GLint, GLint)) X(void, Uniform1f, (GLint, GLfloat)) X(void, Uniform2f, (GLint, GLfloat, GLfloat)) \
    X(void, Uniform4f, (GLint, GLfloat, GLfloat, GLfloat, GLfloat)) X(void, UniformMatrix4fv, (GLint, GLsizei, GLboolean, const GLfloat*)) \
    X(void, GenBuffers, (GLsizei, GLuint*)) X(void, BindBuffer, (GLenum, GLuint)) X(void, BufferData, (GLenum, GLsizeiptr, const void*, GLenum)) \
    X(void, BindBufferBase, (GLenum, GLuint, GLuint)) X(GLuint, GetUniformBlockIndex, (GLuint, const GLchar*)) X(void, UniformBlockBinding, (GLuint, GLuint, GLuint)) \
    X(void, GenVertexArrays, (GLsizei, GLuint*)) X(void, BindVertexArray, (GLuint)) X(void, EnableVertexAttribArray, (GLuint)) \
    X(void, VertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void*)) X(void, VertexAttribDivisor, (GLuint, GLuint)) \
    X(void, DrawArraysInstanced, (GLenum, GLint, GLsizei, GLsizei)) X(void, GenFramebuffers, (GLsizei, GLuint*)) X(void, BindFramebuffer, (GLenum, GLuint)) \
    X(void, DeleteFramebuffers, (GLsizei, const GLuint*)) X(void, FramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint)) \
    X(void, GenRenderbuffers, (GLsizei, GLuint*)) X(void, BindRenderbuffer, (GLenum, GLuint)) X(void, DeleteRenderbuffers, (GLsizei, const GLuint*)) \
    X(void, RenderbufferStorageMultisample, (GLenum, GLsizei, GLenum, GLsizei, GLsizei)) X(void, FramebufferRenderbuffer, (GLenum, GLenum, GLenum, GLuint)) \
    X(void, BlitFramebuffer, (GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum)) X(GLenum, CheckFramebufferStatus, (GLenum)) \
    GL_ACTIVE(X) X(void, GenerateMipmap, (GLenum)) X(void, BlendFuncSeparate, (GLenum, GLenum, GLenum, GLenum))
#define X(ret, name, args) inline ret(APIENTRY* gl##name) args = nullptr;
GL_FUNCS(X)
GL_ACTIVE(X)
#undef X

inline void fatal(const std::string& what) {
#ifdef _WIN32
    MessageBoxA(nullptr, what.c_str(), "Rewinders could not start", MB_ICONERROR);
    ExitProcess(1);
#else
    fprintf(stderr, "Rewinders: %s\n", what.c_str());
    if (SDL_WasInit(SDL_INIT_VIDEO)) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Rewinders could not start", what.c_str(), nullptr);
    std::exit(1);
#endif
}
inline void load_gl() {
#ifdef _WIN32
#define X(ret, name, args) gl##name = (ret(APIENTRY*) args)wglGetProcAddress("gl" #name); if (!gl##name) fatal("Your graphics driver is missing gl" #name ". Update it and try again.");
#else
#define X(ret, name, args) gl##name = (ret(APIENTRY*) args) SDL_GL_GetProcAddress("gl" #name); if (!gl##name) fatal("Your graphics driver is missing gl" #name ". Update it and try again.");
#endif
    GL_FUNCS(X)
    GL_ACTIVE(X)
#undef X
}
