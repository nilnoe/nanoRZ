// main.c -std=c23
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>

#include <SDL3/SDL.h>

#include "la.h"

typedef struct {
    float a, b, c;
} Barycentric;

typedef struct {
    float x, y, z;
    Uint32 color;
} Vertex;

typedef struct {
    float x, y;
    float z_depth;
    float inv_w; // inverse w;
    float r_over_w;
    float g_over_w;
    float b_over_w;
} RasterVertex;

typedef struct {
    Vertex *vertices;
    size_t vertex_count;
    Uint32 *indices;
    size_t index_count;
} Mesh;

typedef struct {
    Mesh *mesh;
    Mat4x4f model_to_world;
} Object;

typedef struct {
    Object *objects;
    size_t object_count;
} Scene;

typedef struct {
    Uint8 r, g, b, a;
} Color;

typedef struct {
    Vec3f position;
    Vec3f look_at;
    Vec3f up;
    float fov;
    float near;
    float far;
} Camera;

typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;
    int window_width;  // = 800 * 2
    int window_height; // = 600 * 2
    Uint32 *framebuffer;
    float *depthbuffer;
    Camera camera;
    Scene scene;
    bool dirty;
} Application;

static inline bool scc(bool code) {
    //scc means sdl check code, remember only use in sdl functions, avoid redundancy;
    if (!code) {
        fprintf(stderr, "Error: %s\n", SDL_GetError());
        return false;
    }
    return true;
}

static inline void *scp(void *ptr) {
    //scp means sdl check ptr, remember only use in sdl functions;
    if (!ptr) {
        fprintf(stderr, "Error: %s\n", SDL_GetError());
        return nullptr;
    }
    return ptr;
}

// static inline void rz_swapi(int *x, int *y) { int tmp = *x; *x = *y; *y = tmp; }
static inline void rz_swapf(float *x, float *y) { float tmp = *x; *x = *y; *y = tmp; }
static inline void rz_swapi2(Vec2i *v1, Vec2i *v2) { Vec2i tmp = *v1; *v1 = *v2; *v2 = tmp; }
// static inline void rz_swapi3(Vec3i *v1, Vec3i *v2) { Vec3i tmp = *v1; *v1 = *v2; *v2 = tmp; }
static inline void rz_swap_vertex(Vertex *v1, Vertex *v2) { Vertex tmp = *v1; *v1 = *v2; *v2 = tmp; }

static inline Color rz_unwrap_color32(Uint32 color) {
    return (Color) {
        .r = (color >>  0) & 0xFF,
        .g = (color >>  8) & 0xFF,
        .b = (color >> 16) & 0xFF,
        .a = (color >> 24) & 0xFF,
    };
}

static inline Uint32 rz_wrap_scolor(Color c) {
    return 0xFF << 24 | c.b << 16 | c.g << 8 | c.r;
}

static inline Uint32 rz_wrap_fcolor(float r, float g, float b) {
    return 0xFF << 24 | (Uint8)b << 16 | (Uint8)g << 8 | (Uint8)r;
}

static inline float rz_cross2(float ax, float ay, float bx, float by) {
    return ax * by - ay * bx;
}
static inline float rz_compute_slope(float d1, float d2, float i1, float i2) {
    return (i2 != i1) ? (d2 - d1) / (i2 - i1) : 0.0f;
}

static inline bool rz_draw_point(Application *app, Vec2i P, Uint32 color) {
    if (P.x < 0 || P.y < 0) return false;
    if (P.x < app->window_width && P.y < app->window_height) {
        app->framebuffer[P.x + P.y * app->window_width] = color;
        return true;
    }
    return false;
}

bool rz_compute_barycentric(
    const RasterVertex *A, const RasterVertex *B,
    const RasterVertex *C, float px, float py,
    Barycentric *bc);

Scene rz_init_scene(Application *app);

Mat4x4f rz_compute_view_matrix(Camera camera);
Mat4x4f rz_compute_projection_matrix(Camera camera, float aspect);
Mat4x4f rz_compute_mvp_matrix(Application *app);
bool rz_transform_vertex(Application *app, Vertex v, Mat4x4f mvp, RasterVertex *result);

[[nodiscard]] SDL_Window *rz_create_sdl_window();

bool rz_init_framebuffer(Application *app);

bool rz_init_depthbuffer(Application *app);

bool rz_draw_line(Application *app, Vec2i P0, Vec2i P1, Uint32 color);

bool rz_draw_shaded_triangle_barycentric
(Application *app, RasterVertex *A, RasterVertex *B, RasterVertex *C);

bool rz_draw_shaded_triangle_scanline
(Application *app, /* RasterVertex */ Vertex P0, Vertex P1, Vertex P2);
    // THIS FUCKING FUNCTION IS MAKING ME SO IRRITABLE !!!!!!!!!!!!!!

void foo(Application *app);
