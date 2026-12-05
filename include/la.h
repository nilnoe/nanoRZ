//la.h
#ifndef LA_H
#define LA_H

#include <math.h>

typedef struct {int x, y;} Vec2i;
typedef struct {int x, y;} Vec2f;
typedef struct {int x, y; float h;} Vec3i; // discarded; //h means half;

static inline float la_deg_to_rad(float deg) {
    return deg * (3.14159265358979323846f / 180.0f);
}
static inline float la_rad_to_deg(float rad) {
    return rad * (180.0f / 3.14159265358979323846f);
}

// Vec3f
typedef struct { union { struct { float x, y, z; }; struct { float r, g, b; }; }; } Vec3f;
static inline Vec3f la_vec3f_add(Vec3f a, Vec3f b) {
    return (Vec3f) { .x = a.x + b.x, .y = a.y + b.y, .z = a.z + b.z };
}
static inline Vec3f la_vec3f_sub(Vec3f a, Vec3f b) {
    return (Vec3f){ .x = a.x - b.x, .y = a.y - b.y, .z = a.z - b.z };
}
static inline Vec3f la_vec3f_mul(Vec3f v1, Vec3f v2) {
    return (Vec3f){ .x = v1.x * v2.x, .y = v1.y * v2.y, .z = v1.z * v2.z };
}
static inline Vec3f la_vec3f_div(Vec3f v1, Vec3f v2) {
    return (Vec3f){ .x = v1.x / v2.x, .y = v1.y / v2.y, .z = v1.z / v2.z };
}
static inline Vec3f la_vec3f_scale(Vec3f v, float s) {
    return (Vec3f){ .x = v.x * s, .y = v.y * s, .z = v.z * s };
}
static inline float la_vec3f_dot(Vec3f a, Vec3f b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
static inline float la_vec3f_length(Vec3f v) {
    return sqrtf(la_vec3f_dot(v, v));
}
static inline Vec3f la_vec3f_normalize(Vec3f v) {
    float len = la_vec3f_length(v);
    if (len == 0.0f) return v;
    float inv = 1.0f / len;
    return la_vec3f_scale(v, inv);
}
static inline Vec3f la_vec3f_cross(Vec3f a, Vec3f b) {
    return (Vec3f){
        .x = a.y * b.z - a.z * b.y,
        .y = a.z * b.x - a.x * b.z,
        .z = a.x * b.y - a.y * b.x,
    };
}

// Vec4f
typedef struct { union { struct { float x, y, z, w; }; struct { float r, g, b, a; }; }; } Vec4f;
static inline Vec4f la_vec4f_add(Vec4f a, Vec4f b) {
    return (Vec4f){ .x = a.x + b.x, .y = a.y + b.y, .z = a.z + b.z, .w = a.w + b.w };
}
static inline Vec4f la_vec4f_sub(Vec4f a, Vec4f b) {
    return (Vec4f){ .x = a.x - b.x, .y = a.y - b.y, .z = a.z - b.z, .w = a.w - b.w };
}
static inline Vec4f la_vec4f_mul(Vec4f v1, Vec4f v2) {
    return (Vec4f){ .x = v1.x * v2.x, .y = v1.y * v2.y, .z = v1.z * v2.z, .w = v1.w * v2.w };
}
static inline Vec4f la_vec4f_div(Vec4f v1, Vec4f v2) {
    return (Vec4f){ .x = v1.x / v2.x, .y = v1.y / v2.y, .z = v1.z / v2.z, .w = v1.w / v2.w };
}
static inline Vec4f la_vec4f_scale(Vec4f v, float s) {
    return (Vec4f){ .x = v.x * s, .y = v.y * s, .z = v.z * s, .w = v.w * s };
}
static inline float la_vec4f_dot(Vec4f a, Vec4f b) {
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}
static inline float la_vec4f_length(Vec4f v) {
    return sqrtf(la_vec4f_dot(v, v));
}
static inline Vec4f la_vec4f_normalize(Vec4f v) {
    float len = la_vec4f_length(v);
    if (len == 0.0f) return v;
    float inv = 1.0f / len;
    return la_vec4f_scale(v, inv);
}

//Mat4x4f
typedef struct { Vec4f columns[4]; } Mat4x4f;
static inline Vec4f la_mat4x4f_mul_vec4f(Mat4x4f m, Vec4f v) {
    return la_vec4f_add(
        la_vec4f_add(la_vec4f_scale(m.columns[0], v.x),
                     la_vec4f_scale(m.columns[1], v.y)),
        la_vec4f_add(la_vec4f_scale(m.columns[2], v.z),
                     la_vec4f_scale(m.columns[3], v.w)));
}
static inline Mat4x4f la_mat4x4f_mul(Mat4x4f a, Mat4x4f b) {
    Mat4x4f r;
    for (int i = 0; i < 4; i++)
        r.columns[i] = la_mat4x4f_mul_vec4f(a, b.columns[i]);
    return r;
}
static inline Mat4x4f la_mat4x4f_add(Mat4x4f a, Mat4x4f b) {
    Mat4x4f r;
    for (int i = 0; i < 4; i++)
        r.columns[i] = la_vec4f_add(a.columns[i], b.columns[i]);
    return r;
}
static inline Mat4x4f la_mat4x4f_sub(Mat4x4f a, Mat4x4f b) {
    Mat4x4f r;
    for (int i = 0; i < 4; i++)
        r.columns[i] = la_vec4f_sub(a.columns[i], b.columns[i]);
    return r;
}
static inline Mat4x4f la_mat4x4f_scale(Mat4x4f m, float s) {
    Mat4x4f r;
    for (int i = 0; i < 4; i++)
        r.columns[i] = la_vec4f_scale(m.columns[i], s);
    return r;
}
static inline Mat4x4f la_mat4x4f_identity(void) {
    return (Mat4x4f) {
        .columns[0].x = 1.0f,
        .columns[1].y = 1.0f,
        .columns[2].z = 1.0f,
        .columns[3].w = 1.0f,
    };
}
static inline Mat4x4f la_mat4x4f_transpose(Mat4x4f m) {
    Mat4x4f r;
    r.columns[0] = (Vec4f){ .x = m.columns[0].x, .y = m.columns[1].x, .z = m.columns[2].x, .w = m.columns[3].x };
    r.columns[1] = (Vec4f){ .x = m.columns[0].y, .y = m.columns[1].y, .z = m.columns[2].y, .w = m.columns[3].y };
    r.columns[2] = (Vec4f){ .x = m.columns[0].z, .y = m.columns[1].z, .z = m.columns[2].z, .w = m.columns[3].z };
    r.columns[3] = (Vec4f){ .x = m.columns[0].w, .y = m.columns[1].w, .z = m.columns[2].w, .w = m.columns[3].w };
    return r;
}

#endif // LA_H
