#ifndef MESH_C
#define MESH_C

#include "vector3.c"
#include "types.h"

#define FNL_IMPL
#include "FastNoiseLite.h"

typedef struct
{
    unsigned int vao;
    int faceCount;
    int indexCount;    
} Mesh;


typedef struct {
    float x, y, z;
    float u, v;
    float nx, ny, nz;
} Vertex;

void *grow_array(void *ptr, int count, int *capacity, size_t element_size)
{
    if (count >= *capacity)
    {
        *capacity = (*capacity == 0) ? 256 : (*capacity * 2);
        return realloc(ptr, (*capacity) * element_size);
    }
    return ptr;
}

Mesh upload_to_gpu(Vertex *vertices, u32 vertexCount, u32 *indices, u32 indexCount) {

    u32 vao, vbo, ebo;

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertexCount * sizeof(Vertex), vertices, GL_STATIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indexCount * sizeof(u32), indices, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0); // Pos
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glEnableVertexAttribArray(1); // UV
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(3 * sizeof(f32)));
    glEnableVertexAttribArray(2); // Normal
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(5 * sizeof(f32)));

    glBindVertexArray(0);

    return (Mesh){.vao = vao, .indexCount = indexCount};
}

Mesh load_obj(const char *filename)
{
    // Temp raw data
    Vector3 *tmp_pos = NULL;
    int p_cap = 0, p_count = 0;
    Vector2 *tmp_uv = NULL;
    int u_cap = 0, u_count = 0;
    Vector3 *tmp_norm = NULL;
    int n_cap = 0, n_count = 0;

    // Final GPU data
    Vertex *unique_verts = NULL;
    int v_cap = 0, v_count = 0;
    unsigned int *indices = NULL;
    int i_cap = 0, i_count = 0;

    FILE *file = fopen(filename, "r");
    if (!file)
        return (Mesh){0};

    char line[256];
    while (fgets(line, sizeof(line), file))
    {
        if (line[0] == 'v' && line[1] == ' ')
        {
            tmp_pos = grow_array(tmp_pos, p_count, &p_cap, sizeof(Vector3));
            sscanf(line, "v %f %f %f", &tmp_pos[p_count].x, &tmp_pos[p_count].y, &tmp_pos[p_count].z);
            p_count++;
        }
        else if (line[0] == 'v' && line[1] == 't')
        {
            tmp_uv = grow_array(tmp_uv, u_count, &u_cap, sizeof(Vector2));
            sscanf(line, "vt %f %f", &tmp_uv[u_count].x, &tmp_uv[u_count].y);
            u_count++;
        }
        else if (line[0] == 'v' && line[1] == 'n')
        {
            tmp_norm = grow_array(tmp_norm, n_count, &n_cap, sizeof(Vector3));
            sscanf(line, "vn %f %f %f", &tmp_norm[n_count].x, &tmp_norm[n_count].y, &tmp_norm[n_count].z);
            n_count++;
        }
        else if (line[0] == 'f')
        {
            int p_idx[3], u_idx[3], n_idx[3];
            // Matches f v/vt/vn v/vt/vn v/vt/vn
            int matches = sscanf(line, "f %d/%d/%d %d/%d/%d %d/%d/%d",
                                 &p_idx[0], &u_idx[0], &n_idx[0],
                                 &p_idx[1], &u_idx[1], &n_idx[1],
                                 &p_idx[2], &u_idx[2], &n_idx[2]);

            if (matches == 9)
            {
                for (int i = 0; i < 3; i++)
                {
                    Vertex current_v = {
                        tmp_pos[p_idx[i] - 1].x, tmp_pos[p_idx[i] - 1].y, tmp_pos[p_idx[i] - 1].z,
                        tmp_uv[u_idx[i] - 1].x, tmp_uv[u_idx[i] - 1].y,
                        tmp_norm[n_idx[i] - 1].x, tmp_norm[n_idx[i] - 1].y, tmp_norm[n_idx[i] - 1].z};

                    // Simple Deduplication (Linear Search)
                    int found_idx = -1;
                    for (int j = 0; j < v_count; j++)
                    {
                        if (memcmp(&unique_verts[j], &current_v, sizeof(Vertex)) == 0)
                        {
                            found_idx = j;
                            break;
                        }
                    }

                    indices = grow_array(indices, i_count, &i_cap, sizeof(unsigned int));
                    if (found_idx >= 0)
                    {
                        indices[i_count++] = found_idx;
                    }
                    else
                    {
                        unique_verts = grow_array(unique_verts, v_count, &v_cap, sizeof(Vertex));
                        unique_verts[v_count] = current_v;
                        indices[i_count++] = v_count;
                        v_count++;
                    }
                }
            }
        }
    }
    fclose(file);

    printf("Vertex count: %d\n", v_count);

    Mesh mesh = upload_to_gpu(unique_verts, v_count, indices, i_count);

    // Free all temp memory
    free(tmp_pos);
    free(tmp_uv);
    free(tmp_norm);
    free(unique_verts);
    free(indices);

    return mesh;
}

Mesh create_plane()
{
    Vertex topLeft = {
        .x = -0.5f,
        .y = 0.5f,
        .z = 0.0f,
        .u = 0.0f,
        .v = 0.0f,
        .nx = 0.0f,
        .ny = 0.0f,
        .nz = 1.0};

    Vertex bottomLeft = {
        .x = -0.5f,
        .y = -0.5f,
        .z = 0.0f,
        .u = 0.0f,
        .v = 1.0f,
        .nx = 0.0f,
        .ny = 0.0f,
        .nz = 1.0};

    Vertex topRight = {
        .x = 0.5f,
        .y = 0.5f,
        .z = 0.0f,
        .u = 1.0f,
        .v = 0.0f,
        .nx = 0.0f,
        .ny = 0.0f,
        .nz = 1.0};

    Vertex bottomRight = {
        .x = 0.5f,
        .y = -0.5f,
        .z = 0.0f,
        .u = 0.0f,
        .v = 0.0f,
        .nx = 0.0f,
        .ny = 0.0f,
        .nz = 1.0};

    Vertex vertices[] = {topLeft, topRight, bottomLeft, bottomRight};
    int indices[] = {0, 1, 2, 1, 2, 3};

    Mesh mesh = upload_to_gpu(vertices, 4, indices, 6);
    return mesh;
}

Mesh create_cube(f32 size) {

    float s = size / 2.0f; 

    Vertex vertices[] = {
        // Position (x, y, z)          UV (u, v)     Normal (nx, ny, nz)
        
        // Top Face (Z+)
        {-s, -s,  s,  0.0f, 0.0f,  0.0f, 0.0f, 1.0f},
        { s, -s,  s,  1.0f, 0.0f,  0.0f, 0.0f, 1.0f},
        { s,  s,  s,  1.0f, 1.0f,  0.0f, 0.0f, 1.0f},
        {-s,  s,  s,  0.0f, 1.0f,  0.0f, 0.0f, 1.0f},

        // Bottom Face (Z-)
        {-s, -s, -s,  0.0f, 0.0f,  0.0f, 0.0f, -1.0f},
        { s, -s, -s,  1.0f, 0.0f,  0.0f, 0.0f, -1.0f},
        { s,  s, -s,  1.0f, 1.0f,  0.0f, 0.0f, -1.0f},
        {-s,  s, -s,  0.0f, 1.0f,  0.0f, 0.0f, -1.0f},

        // Front Face (Y-)
        {-s, -s, -s,  0.0f, 0.0f,  0.0f, -1.0f, 0.0f},
        { s, -s, -s,  1.0f, 0.0f,  0.0f, -1.0f, 0.0f},
        { s, -s,  s,  1.0f, 1.0f,  0.0f, -1.0f, 0.0f},
        {-s, -s,  s,  0.0f, 1.0f,  0.0f, -1.0f, 0.0f},

        // Back Face (Y+)
        {-s,  s, -s,  0.0f, 0.0f,  0.0f, 1.0f, 0.0f},
        { s,  s, -s,  1.0f, 0.0f,  0.0f, 1.0f, 0.0f},
        { s,  s,  s,  1.0f, 1.0f,  0.0f, 1.0f, 0.0f},
        {-s,  s,  s,  0.0f, 1.0f,  0.0f, 1.0f, 0.0f},

        // Left Face (X-)
        {-s, -s, -s,  0.0f, 0.0f, -1.0f, 0.0f, 0.0f},
        {-s,  s, -s,  1.0f, 0.0f, -1.0f, 0.0f, 0.0f},
        {-s,  s,  s,  1.0f, 1.0f, -1.0f, 0.0f, 0.0f},
        {-s, -s,  s,  0.0f, 1.0f, -1.0f, 0.0f, 0.0f},

        // Right Face (X+)
        { s, -s, -s,  0.0f, 0.0f,  1.0f, 0.0f, 0.0f},
        { s,  s, -s,  1.0f, 0.0f,  1.0f, 0.0f, 0.0f},
        { s,  s,  s,  1.0f, 1.0f,  1.0f, 0.0f, 0.0f},
        { s, -s,  s,  0.0f, 1.0f,  1.0f, 0.0f, 0.0f}
    };

    unsigned int indices[] = {
        0, 1, 2,  2, 3, 0,       // Top
        4, 5, 6,  6, 7, 4,       // Bottom
        8, 9, 10, 10, 11, 8,     // Front
        12, 13, 14, 14, 15, 12,  // Back
        16, 17, 18, 18, 19, 16,  // Left
        20, 21, 22, 22, 23, 20   // Right
    };

    int vertexCount = 24;
    int indexCount = 36;

    Mesh mesh = upload_to_gpu(vertices, vertexCount, indices, indexCount);

    return mesh;
}

Mesh create_grid(int grid_size, float world_size) {

    int vertexCount = (grid_size + 1) * (grid_size + 1);
    int indexCount = grid_size * grid_size * 6;

    Vertex* vertices = malloc(vertexCount * sizeof(Vertex));
    unsigned int* indices = malloc(indexCount * sizeof(unsigned int));

    float halfSize = world_size / 2.0f;
    float step = world_size / (float)grid_size;

    // Generate Vertices
    for (int y = 0; y <= grid_size; y++) {
        for (int x = 0; x <= grid_size; x++) {
            int i = y * (grid_size + 1) + x;
            
            vertices[i].x = (x * step) - halfSize;
            vertices[i].z = 0.0f; // Height is handled in shader
            vertices[i].y = (y * step) - halfSize;
            
            // UVs for tiling textures
            vertices[i].u = (float)x / grid_size;
            vertices[i].v = (float)y / grid_size;
            
            // Initial Normal (pointing up)
            vertices[i].nx = 0.0f;
            vertices[i].ny = 0.0f;
            vertices[i].nz = 1.0f;
        }
    }

    // Generate Indices (Triangles)
    int pointer = 0;
    for (int z = 0; z < grid_size; z++) {
        for (int x = 0; x < grid_size; x++) {
            int topLeft = z * (grid_size + 1) + x;
            int topRight = topLeft + 1;
            int bottomLeft = (z + 1) * (grid_size + 1) + x;
            int bottomRight = bottomLeft + 1;

            // First Triangle
            indices[pointer++] = topLeft;
            indices[pointer++] = bottomLeft;
            indices[pointer++] = topRight;
            // Second Triangle
            indices[pointer++] = topRight;
            indices[pointer++] = bottomLeft;
            indices[pointer++] = bottomRight;
        }
    }

    Mesh mesh = upload_to_gpu(vertices, vertexCount, indices, indexCount);

    free(vertices);
    free(indices);

    return mesh;
}

Mesh generate_terrain(int grid_size, float world_size, float heightScale) {

    fnl_state noise = fnlCreateState();
    noise.seed = 2025;
    noise.noise_type = FNL_NOISE_PERLIN;
    noise.frequency = 0.05;
    // noise.fractal_type = FNL_FRACTAL_PINGPONG;
    noise.fractal_type = FNL_FRACTAL_FBM;
    noise.octaves = 5;

    int vertexCount = (grid_size + 1) * (grid_size + 1);
    int indexCount = grid_size * grid_size * 6;

    Vertex* vertices = malloc(vertexCount * sizeof(Vertex));
    unsigned int* indices = malloc(indexCount * sizeof(unsigned int));

    float halfSize = world_size / 2.0f;
    float step = world_size / (float)grid_size;

    // Generate Vertices
    for (int y = 0; y <= grid_size; y++) {
        for (int x = 0; x <= grid_size; x++) {
            int i = y * (grid_size + 1) + x;
            
            vertices[i].x = (x * step) - halfSize;
            vertices[i].y = (y * step) - halfSize;
            vertices[i].z = fnlGetNoise2D(&noise, vertices[i].x, vertices[i].y)  * heightScale;

            vertices[i].u = (float)x / grid_size;
            vertices[i].v = (float)y / grid_size;
            
            // Initial Normal (pointing up)
            vertices[i].nx = 0.0f;
            vertices[i].ny = 0.0f;
            vertices[i].nz = 1.0f;
        }
    }

    // Generate Indices (Triangles)
    int pointer = 0;
    for (int z = 0; z < grid_size; z++) {
        for (int x = 0; x < grid_size; x++) {
            int topLeft = z * (grid_size + 1) + x;
            int topRight = topLeft + 1;
            int bottomLeft = (z + 1) * (grid_size + 1) + x;
            int bottomRight = bottomLeft + 1;

            // First Triangle
            indices[pointer++] = topLeft;
            indices[pointer++] = bottomLeft;
            indices[pointer++] = topRight;
            // Second Triangle
            indices[pointer++] = topRight;
            indices[pointer++] = bottomLeft;
            indices[pointer++] = bottomRight;
        }
    }

    Mesh mesh = upload_to_gpu(vertices, vertexCount, indices, indexCount);

    free(vertices);
    free(indices);

    return mesh;
}

#endif