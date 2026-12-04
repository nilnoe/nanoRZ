// main.c -std=c23
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>

#include <SDL3/SDL.h>
#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL_main.h>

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

Color rz_unwrap_color32(Uint32 color) {
    return (Color) {
        .r = (color >>  0) & 0xFF,
        .g = (color >>  8) & 0xFF,
        .b = (color >> 16) & 0xFF,
        .a = (color >> 24) & 0xFF,
    };
}

Uint32 rz_wrap_scolor(Color c) {
    return 0xFF << 24 | c.b << 16 | c.g << 8 | c.r;
}

Uint32 rz_wrap_fcolor(float r, float g, float b) {
    return 0xFF << 24 | (Uint8)b << 16 | (Uint8)g << 8 | (Uint8)r;
}

float rz_cross2(float ax, float ay, float bx, float by) {
    return ax * by - ay * bx;
}

bool rz_compute_barycentric(
    const RasterVertex *A, const RasterVertex *B,
    const RasterVertex *C, float px, float py,
    Barycentric *bc) {

    float area = rz_cross2(B->x - A->x,B->y- A->y, C->x - A->x,C->y - A->y);
    if (fabsf(area) < 1e-8f) { return false; }
    bc->a = rz_cross2(B->x - px,B->y - py,C->x - px,C->y - py) / area;
    bc->b = rz_cross2(C->x - px,C->y - py,A->x - px,A->y - py) / area;
    bc->c = 1.0f - bc->a - bc->b;
    return true;
}

Uint32 rz_interpolate_color
(Uint32 color_a, Uint32 color_b, Uint32 color_c, Barycentric bc) {
    float ar = (color_a >> 16) & 0xFF;
    float ag = (color_a >>  8) & 0xFF;
    float ab =  color_a        & 0xFF;

    float br = (color_b >> 16) & 0xFF;
    float bg = (color_b >>  8) & 0xFF;
    float bb =  color_b        & 0xFF;

    float cr = (color_c >> 16) & 0xFF;
    float cg = (color_c >>  8) & 0xFF;
    float cb =  color_c        & 0xFF;

    Uint32 r = (Uint32)(bc.a * ar + bc.b * br + bc.c * cr);
    Uint32 g = (Uint32)(bc.a * ag + bc.b * bg + bc.c * cg);
    Uint32 b = (Uint32)(bc.a * ab + bc.b * bb + bc.c * cb);

    return (r << 16) | (g << 8) | b;
}

Scene rz_init_scene(Application *app) {
    Vertex *vertices = calloc(8, sizeof(*vertices));
    vertices[0] = (Vertex){ .x = -1.0f, .y =  1.0f, .z =  1.0f, .color = 0xFF0000FF };
    vertices[1] = (Vertex){ .x =  1.0f, .y =  1.0f, .z =  1.0f, .color = 0xFF00FF00 };
    vertices[2] = (Vertex){ .x =  1.0f, .y = -1.0f, .z =  1.0f, .color = 0xFFFF0000 };
    vertices[3] = (Vertex){ .x = -1.0f, .y = -1.0f, .z =  1.0f, .color = 0xFFFFFF00 };
    vertices[4] = (Vertex){ .x = -1.0f, .y =  1.0f, .z = -1.0f, .color = 0xFF00FFFF };
    vertices[5] = (Vertex){ .x =  1.0f, .y =  1.0f, .z = -1.0f, .color = 0xFFFF00FF };
    vertices[6] = (Vertex){ .x =  1.0f, .y = -1.0f, .z = -1.0f, .color = 0xFFFFFFFF };
    vertices[7] = (Vertex){ .x = -1.0f, .y = -1.0f, .z = -1.0f, .color = 0xFF808080 };
    Uint32 *indices = calloc(36, sizeof(*indices));
    Uint32 cubeIndices[36] = {
        0, 1, 2,  0,  2,  3,
        5, 4, 7,  5, 7, 6,
        4, 0, 3,  4, 3, 7,
        1, 5, 6,  1, 6, 2,
        4, 5, 1,  4, 1, 0,
        3, 2, 6,  3, 6, 7,
    };
    memcpy(indices, cubeIndices, sizeof(cubeIndices));
    Mesh *mesh = calloc(1, sizeof(*mesh));
    mesh[0] = (Mesh){
        .vertices = vertices,
        .indices  = indices,
        .vertex_count = 8,
        .index_count  = 36
    };
    Object *objects = calloc(1, sizeof(*objects));
    Mat4x4f mat = {
        .columns[0] = { .x =  0.8660254f, .y =  0.0f,       .z = -0.5f,      .w = 0.0f },
        .columns[1] = { .x =  0.1710101f, .y =  0.9396926f, .z =  0.2961981f, .w = 0.0f },
        .columns[2] = { .x =  0.4698463f, .y = -0.3420201f, .z =  0.8137977f, .w = 0.0f },
        .columns[3] = { .x =  0.0f,       .y =  0.0f,       .z =  5.0f,      .w = 1.0f },
    };
    // Mat4x4f mat = {
    //     .columns[0] = (Vec4f){ .x = 1.0f, .y = 0.0f, .z = 0.0f, .w = 0.0f },
    //     .columns[1] = (Vec4f){ .x = 0.0f, .y = 1.0f, .z = 0.0f, .w = 0.0f },
    //     .columns[2] = (Vec4f){ .x = 0.0f, .y = 0.0f, .z = 1.0f, .w = 0.0f },
    //     .columns[3] = (Vec4f){ .x = 0.0f, .y = 0.0f, .z = 5.0f, .w = 1.0f },
    // };
    objects[0] = (Object){ .mesh = mesh, .model_to_world = mat};
    Scene scene = { .objects = objects, .object_count = 1};
    Camera camera = {
        .position = { .x = 0.0f, .y = 0.0f, .z = 0.0f},
        .look_at  = { .x = 0.0f, .y = 0.0f, .z = 1.0f},
        .up       = { .x = 0.0f, .y = 1.0f, .z = 0.0f},
        .fov      = la_deg_to_rad(60.0f),
        .near     = 0.1f,
        .far      = 100.0f
    };
    app->camera = camera;
    return scene;
}

Mat4x4f rz_compute_view_matrix(Camera camera) {
    Vec3f forward = la_vec3f_normalize(la_vec3f_sub(camera.look_at, camera.position));
    Vec3f right   = la_vec3f_normalize(la_vec3f_cross(forward, camera.up));
    Vec3f up = la_vec3f_cross(right, forward);
    Mat4x4f w2c = la_mat4x4f_identity();
    w2c.columns[0] = (Vec4f){ .x = up.x, .y = right.x, .z = forward.x, .w = 0.0f };
    w2c.columns[1] = (Vec4f){ .x = up.y, .y = right.y, .z = forward.y, .w = 0.0f };
    w2c.columns[2] = (Vec4f){ .x = up.z, .y = right.z, .z = forward.z, .w = 0.0f };
    Vec3f neg_pos = la_vec3f_scale(camera.position, -1.0f);
    w2c.columns[3] = (Vec4f){
        .x = la_vec3f_dot(up, neg_pos),
        .y = la_vec3f_dot(right,    neg_pos),
        .z = la_vec3f_dot(forward,   neg_pos),
        .w = 1.0f,
    };
    return w2c;
}

Mat4x4f rz_compute_projection_matrix(Camera camera, float aspect) {
    float f = 1.0f / tanf(camera.fov * 0.5f);
    Mat4x4f proj = {
        .columns[0].x = f / aspect,
        .columns[1].y = f,
        .columns[2].z = camera.far / (camera.near - camera.far),
        .columns[2].w = 1.0f,
        .columns[3].z = (camera.near * camera.far) / (camera.near - camera.far),
    };
    return proj;
}

Mat4x4f rz_compute_mvp_matrix(Application *app) {
    Mat4x4f m2w = app->scene.objects->model_to_world;
    Mat4x4f w2c = rz_compute_view_matrix(app->camera);
    float aspect = (float)app->window_width / app->window_height;
    Mat4x4f proj = rz_compute_projection_matrix(app->camera, aspect);
    Mat4x4f mv = la_mat4x4f_mul(w2c, m2w);
    Mat4x4f mvp = la_mat4x4f_mul(proj, mv);
    return mvp;
}

bool rz_transform_vertex(Application *app, Vertex v, Mat4x4f mvp, RasterVertex *result) {
    Vec4f p     = { .x = v.x, .y = v.y, .z = v.z, .w = 1.0f };
    Vec4f clip = la_mat4x4f_mul_vec4f(mvp, p);
    if (clip.w <= 0.0f) return false;
    float inv_w = 1.0f / clip.w;
    float ndc_x = clip.x * inv_w;
    float ndc_y = clip.y * inv_w;
    float ndc_z = clip.z * inv_w;
    float w = (float)app->window_width;
    float h = (float)app->window_height;
    result->x = (ndc_x * 0.5f + 0.5f) * w;
    result->y = (1.0f - (ndc_y * 0.5f + 0.5f)) * h;
    result->z_depth  = ndc_z;
    result->inv_w    = inv_w;
    Color c = rz_unwrap_color32(v.color);
    result->r_over_w = c.r * inv_w;
    result->g_over_w = c.g * inv_w;
    result->b_over_w = c.b * inv_w;
    return true;
}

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

[[nodiscard]] SDL_Window *rz_create_sdl_window() {
    const char *title    = "nanoRZ";
    constexpr int width  = 800; constexpr int height = 600;
    constexpr SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    SDL_Window *window   = scp(SDL_CreateWindow(title, width, height, flags));
    return window;
}

bool rz_init_framebuffer(Application *app) {
    if (!scc(SDL_GetWindowSizeInPixels(app->window, &app->window_width, &app->window_height))) { return false; }
    Uint32 *buffer = calloc((size_t)app->window_width * app->window_height, sizeof(Uint32));
    if (buffer) { app->framebuffer = buffer; } else { return false; }
    for (int h = 0; h < app->window_height; ++h) {
        for (int w = 0; w < app->window_width; ++w) {
            app->framebuffer[w + h * app->window_width] = 0xFF928070;
        }
    } return true;
}

bool rz_init_depthbuffer(Application *app) {
    float *buffer = calloc((size_t)app->window_width * app->window_height, sizeof(Uint32));
    if (buffer) { app->depthbuffer = buffer; } else { return false; }
    for (int h = 0; h < app->window_height; ++h) {
        for (int w = 0; w < app->window_width; ++w) {
            app->depthbuffer[w + h * app->window_width] = INFINITY;
        }
    } return true;
}

static inline bool rz_draw_point(Application *app, Vec2i P, Uint32 color) {
    if (P.x < 0 || P.y < 0) return false;
    if (P.x < app->window_width && P.y < app->window_height) {
        app->framebuffer[P.x + P.y * app->window_width] = color;
        return true;
    }
    return false;
}

bool rz_draw_line(Application *app, Vec2i P0, Vec2i P1, Uint32 color) {
    if (abs(P1.y - P0.y) < abs(P1.x - P0.x)) {
        if (P1.x < P0.x) { rz_swapi2(&P0, &P1); }
        auto a = (float)(P1.y - P0.y) / (P1.x - P0.x);
        float y = P0.y;
        for (int x = P0.x; x < P1.x; ++x) {
            rz_draw_point(app, (Vec2i){.x = x, .y = floorf(y)}, color);
            y = y + a;
        }
    } else {
        if (P1.y < P0.y) { rz_swapi2(&P0, &P1); }
        auto a = (float)(P1.x - P0.x) / (P1.y - P0.y);
        float x = P0.x;
        for (int y = P0.y; y < P1.y; ++y) {
            rz_draw_point(app, (Vec2i){.x = floorf(x), .y = y}, color);
            x = x + a;
        }
    }
    return true;
}

float rz_compute_slope(float d1, float d2, float i1, float i2) {
    return (i2 != i1) ? (d2 - d1) / (i2 - i1) : 0.0f;
}

bool rz_draw_shaded_triangle_barycentric
(Application *app, RasterVertex *A, RasterVertex *B, RasterVertex *C) {
    int min_x = (int)floorf(fminf(A->x, fminf(B->x, C->x)));
    int max_x = (int)ceilf (fmaxf(A->x, fmaxf(B->x, C->x)));
    int min_y = (int)floorf(fminf(A->y, fminf(B->y, C->y)));
    int max_y = (int)ceilf (fmaxf(A->y, fmaxf(B->y, C->y)));

    min_x = SDL_max(min_x, 0);
    max_x = SDL_min(max_x, app->window_width - 1);
    min_y = SDL_max(min_y, 0);
    max_y = SDL_min(max_y, app->window_height - 1);

    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            Barycentric bc;
            if (!rz_compute_barycentric(
                        A, B, C,
                        x + 0.5f,
                        y + 0.5f,
                        &bc)) {
                return false;
            }
            if (bc.a < 0.0f || bc.b < 0.0f || bc.c < 0.0f) { continue; }
            int index = y * app->window_width + x;
            float z = bc.a * A->z_depth
                    + bc.b * B->z_depth
                    + bc.c * C->z_depth;
            if (z >= app->depthbuffer[index]) { continue; }
            app->depthbuffer[index] = z;
            float inv_w = bc.a * A->inv_w
                        + bc.b * B->inv_w
                        + bc.c * C->inv_w;
            float r = (bc.a * A->r_over_w
                     + bc.b * B->r_over_w
                     + bc.c * C->r_over_w) / inv_w;
            float g = (bc.a * A->g_over_w
                     + bc.b * B->g_over_w
                     + bc.c * C->g_over_w) / inv_w;
            float b = (bc.a * A->b_over_w
                     + bc.b * B->b_over_w
                     + bc.c * C->b_over_w) / inv_w;
            Uint32 color = rz_wrap_fcolor(r, g, b);
            app->framebuffer[y * app->window_width + x] = color;
        }
    }
    return true;
}

bool rz_draw_shaded_triangle_scanline
(Application *app, /* RasterVertex */ Vertex P0, Vertex P1, Vertex P2) {
    // THIS FUCKING FUNCTION IS MAKING ME SO IRRITABLE !!!!!!!!!!!!!!!
    if (P1.y < P0.y) rz_swap_vertex(&P0, &P1);
    if (P2.y < P1.y) rz_swap_vertex(&P2, &P1);
    if (P1.y < P0.y) rz_swap_vertex(&P0, &P1); // bubble sort;

    Color P0_rawc = rz_unwrap_color32(P0.color); // P0 raw color;
    Color P1_rawc = rz_unwrap_color32(P1.color);
    Color P2_rawc = rz_unwrap_color32(P2.color);

    float a02 = rz_compute_slope(P2.x, P0.x, P2.y, P0.y);
    float a01 = rz_compute_slope(P0.x, P1.x, P0.y, P1.y);
    float a12 = rz_compute_slope(P1.x, P2.x, P1.y, P2.y);

    float c02r = rz_compute_slope(P0_rawc.r, P2_rawc.r, P0.y, P2.y);
    float c02g = rz_compute_slope(P0_rawc.g, P2_rawc.g, P0.y, P2.y);
    float c02b = rz_compute_slope(P0_rawc.b, P2_rawc.b, P0.y, P2.y);

    float c01r = rz_compute_slope(P0_rawc.r, P1_rawc.r, P0.y, P1.y);
    float c01g = rz_compute_slope(P0_rawc.g, P1_rawc.g, P0.y, P1.y);
    float c01b = rz_compute_slope(P0_rawc.b, P1_rawc.b, P0.y, P1.y);

    float c12r = rz_compute_slope(P2_rawc.r, P1_rawc.r, P2.y, P1.y);
    float c12g = rz_compute_slope(P2_rawc.g, P1_rawc.g, P2.y, P1.y);
    float c12b = rz_compute_slope(P2_rawc.b, P1_rawc.b, P2.y, P1.y);

    // x0t2 means The x-coordinate of point p0, interpolated along point p2; t means to;
    float x0t2 = P0.x, x0t1 = P0.x, x1t2 = P1.x;
    float c0t2r = P0_rawc.r, c0t2g = P0_rawc.g, c0t2b = P0_rawc.b;
    float c0t1r = P0_rawc.r, c0t1g = P0_rawc.g, c0t1b = P0_rawc.b;
    float c1t2r = P1_rawc.r, c1t2g = P1_rawc.g, c1t2b = P1_rawc.b;

    for (int y = P0.y; y < P2.y; ++y) {
        x0t2 += a02;
        c0t2r += c02r, c0t2g += c02g, c0t2b += c02b;
        float left_x, right_x, left_r, right_r, left_g, right_g, left_b, right_b;
        if (y < P1.y) {
            x0t1   +=  a01, c0t1r += c01r, c0t1g += c01g, c0t1b += c01b;
            right_x = x0t1, right_r = c0t1r, right_g = c0t1g, right_b = c0t1b;
        } else {
            x1t2   +=  a12, c1t2r += c12r, c1t2g += c12g, c1t2b += c12b;
            right_x = x1t2, right_r = c1t2r, right_g = c1t2g, right_b = c1t2b;
        }
        left_x  = x0t2, left_r = c0t2r, left_g = c0t2g, left_b = c0t2b;

        if (left_x > right_x) {
            rz_swapf(&left_x, &right_x);
            rz_swapf(&left_r, &right_r);
            rz_swapf(&left_g, &right_g);
            rz_swapf(&left_b, &right_b);
        }
        float  r = left_r, g = left_g, b = left_b;
        float dr = ((int)left_x != (int)right_x) ?
                   (right_r - left_r) / (right_x - left_x) : 0.0f;
        float dg = ((int)left_x != (int)right_x) ?
                   (right_g - left_g) / (right_x - left_x) : 0.0f;
        float db = ((int)left_x != (int)right_x) ?
                   (right_b - left_b) / (right_x - left_x) : 0.0f;
        for (int x = left_x; x < right_x; ++x) {
            Uint32 mix_color = ((Uint8)r    <<  0)
                             | ((Uint8)g    <<  8)
                             | ((Uint8)b    << 16)
                             | ((Uint8)0xFF << 24);
            rz_draw_point(app, (Vec2i){.x = x, .y = y}, mix_color);
            r += dr, g += dg, b += db;
        }
    }
    return true;
}

void foo(Application *app) {
    size_t count = (size_t)app->window_width * app->window_height;
    Mat4x4f mvp = rz_compute_mvp_matrix(app);
    for (size_t i = 0; i < count; ++i) {
        app->depthbuffer[i] = INFINITY;
    }
    Mesh *mesh = app->scene.objects[0].mesh;
    for (size_t i = 0; i < mesh->index_count; i += 3) {
        Vertex *v0 = &mesh->vertices[mesh->indices[i + 0]];
        Vertex *v1 = &mesh->vertices[mesh->indices[i + 1]];
        Vertex *v2 = &mesh->vertices[mesh->indices[i + 2]];

        RasterVertex A, B, C;

        rz_transform_vertex(app, *v0, mvp, &A);
        rz_transform_vertex(app, *v1, mvp, &B);
        rz_transform_vertex(app, *v2, mvp, &C);

        rz_draw_shaded_triangle_barycentric(
            app, &A, &B, &C
        );
    }
    // rz_draw_shaded_triangle_scanline(app,
    //         (Vertex){.x = 800, .y = 50, .color = 0xFF0000FF},
    //         (Vertex){.x = 400, .y = 800, .color = 0xFF00FF00},
    //         (Vertex){.x = 1200, .y = 1000, .color = 0xFFFF0000});
}

SDL_AppResult SDL_AppInit
(void **appstate, [[maybe_unused]] int argc, [[maybe_unused]] char *argv[]) {
    Application *app    = calloc(1, sizeof(*app));
    *appstate           = app;
    if (! app)                                              return SDL_APP_FAILURE;
    if (! scc(      SDL_Init(SDL_INIT_VIDEO))) return SDL_APP_FAILURE;
    if (!(app->window   = rz_create_sdl_window()))          return SDL_APP_FAILURE;
    if (!(app->renderer = scp(SDL_CreateRenderer(app->window, nullptr)))) return SDL_APP_FAILURE;
    if (! scc(      SDL_SetRenderVSync(app->renderer, 1))) { printf("vsync is not enabled\n"); }
    if (! rz_init_framebuffer(app))                          return SDL_APP_FAILURE;
    if (! rz_init_depthbuffer(app))                          return SDL_APP_FAILURE;
    if (!(app->texture  = scp(SDL_CreateTexture(app->renderer,
                        SDL_PIXELFORMAT_ABGR8888,
                        SDL_TEXTUREACCESS_STREAMING,
                        app->window_width, app->window_height)))) {
          return SDL_APP_FAILURE;
    }
    app->scene = rz_init_scene(app);
    //remember to turn off below in right time;
    scc(SDL_SetTextureBlendMode(app->texture, SDL_BLENDMODE_NONE));
    scc(SDL_SetRenderDrawColor(app->renderer, 255, 0, 0, 255));
    app->dirty = true;
    printf("Ok\n");
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
    Application *app = appstate;
    if (app->dirty) { // only one frame is rendered for now;
        scc(SDL_RenderClear(app->renderer));
        foo(app);
        scc(SDL_UpdateTexture(app->texture, nullptr,
                app->framebuffer, app->window_width * sizeof(Uint32)));
        scc(SDL_RenderTexture(app->renderer, app->texture, nullptr, nullptr));
        scc(SDL_RenderPresent(app->renderer));
        app->dirty = false;
    }
    SDL_Delay(16);
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
    (void)appstate;
    if (event->type == SDL_EVENT_QUIT) return SDL_APP_SUCCESS;
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, [[maybe_unused]] SDL_AppResult result) {
    Application *app = appstate;
    if (!app)          return;
    if (app->depthbuffer)   free(app->depthbuffer);
    if (app->framebuffer)   free(app->framebuffer);
    if (app->texture)  SDL_DestroyTexture(app->texture);
    if (app->renderer) SDL_DestroyRenderer(app->renderer);
    if (app->window)   SDL_DestroyWindow(app->window);
    free(app);
}
