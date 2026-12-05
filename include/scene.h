#include <stdint.h>
#include <stddef.h>
#include "la.h"

#define LA_DEG_TO_RAD(d) ((d) * 3.14159265358979323846f / 180.0f)

typedef struct {
    float x, y, z;
    uint32_t color;
} Vertex;

typedef struct {
    Vertex *vertices;
    size_t vertex_count;
    uint32_t *indices;
    size_t index_count;
} Mesh;

typedef struct {
    Mesh *mesh;
    Mat4x4f model_to_world;
} Object;

typedef struct {
    Vec3f position;
    Vec3f look_at;
    Vec3f up;
    float fov;
    float near;
    float far;
} Camera;

typedef struct {
    Object *objects;
    size_t object_count;
    Camera camera;
} Scene;

static const Vertex vertices[] = {
    (Vertex){ .x = -1.0f, .y =  1.0f, .z =  1.0f, .color = 0xFF0000FF },
    (Vertex){ .x =  1.0f, .y =  1.0f, .z =  1.0f, .color = 0xFF00FF00 },
    (Vertex){ .x =  1.0f, .y = -1.0f, .z =  1.0f, .color = 0xFFFF0000 },
    (Vertex){ .x = -1.0f, .y = -1.0f, .z =  1.0f, .color = 0xFFFFFF00 },
    (Vertex){ .x = -1.0f, .y =  1.0f, .z = -1.0f, .color = 0xFF00FFFF },
    (Vertex){ .x =  1.0f, .y =  1.0f, .z = -1.0f, .color = 0xFFFF00FF },
    (Vertex){ .x =  1.0f, .y = -1.0f, .z = -1.0f, .color = 0xFFFFFFFF },
    (Vertex){ .x = -1.0f, .y = -1.0f, .z = -1.0f, .color = 0xFF808080 },
};

static const uint32_t indices[] = {
    0, 1, 2,  0,  2,  3,
    5, 4, 7,  5, 7, 6,
    4, 0, 3,  4, 3, 7,
    1, 5, 6,  1, 6, 2,
    4, 5, 1,  4, 1, 0,
    3, 2, 6,  3, 6, 7,
};

static const Mesh mesh[] = {
    (Mesh){
        .vertices = (Vertex *)vertices,
        .indices  = (uint32_t *)indices,
        .vertex_count = 8,
        .index_count  = 36
    },
};

static const Object objects[] = {
    (Object){ .mesh = (Mesh *)mesh, .model_to_world = (Mat4x4f){
        .columns[0] = { .x =  0.8660254f, .y =  0.0f,       .z = -0.5f,      .w = 0.0f },
        .columns[1] = { .x =  0.1710101f, .y =  0.9396926f, .z =  0.2961981f, .w = 0.0f },
        .columns[2] = { .x =  0.4698463f, .y = -0.3420201f, .z =  0.8137977f, .w = 0.0f },
        .columns[3] = { .x =  0.0f,       .y =  0.0f,       .z =  5.0f,      .w = 1.0f },
    }},
};

static inline const Scene *rz_get_scene(void) {
    static const Scene scene = {
        .objects = (Object *)objects,
        .object_count = 1,
        .camera = (Camera) {
            .position = { .x = 0.0f, .y = 0.0f, .z = 0.0f},
            .look_at  = { .x = 0.0f, .y = 0.0f, .z = 1.0f},
            .up       = { .x = 0.0f, .y = 1.0f, .z = 0.0f},
            .fov      = LA_DEG_TO_RAD(60.0f),
            .near     = 0.1f,
            .far      = 100.0f
        },
    };
    return &scene;
}

