#ifndef MESH_C
#define MESH_C

#include "vector3.c"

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

Mesh LoadObjToVAO(const char *objFileName)
{
    Vector3 *vertices = 0;
    Vector2 *texCoords = 0;
    Vector3 *normals = 0;

    Vector3 *tmpVertices = 0;
    Vector2 *tmpTexCoords = 0;
    Vector3 *tmpNormals = 0;

    unsigned int *vertexIndices = 0;
    unsigned int *texCoordIndices = 0;
    unsigned int *normalIndices = 0;

    int vertexCount = 0;
    int texCoordCount = 0;
    int normalCount = 0;
    int faceCount = 0;

    FILE *objFile = fopen(objFileName, "r");

    char c = 0;

    while (c != EOF)
    {
        c = fgetc(objFile);

        if (c == 'v')
        {
            char c1 = 0;
            fscanf(objFile, "%c", &c1);

            if (c1 == ' ') // vertex position
            {
                vertexCount++;

                if (vertexCount == 1)
                {
                    tmpVertices = (Vector3 *)malloc(sizeof(Vector3) * vertexCount);
                }
                else
                {
                    tmpVertices = (Vector3 *)realloc(tmpVertices, sizeof(Vector3) * vertexCount);
                }

                int index = vertexCount - 1;
                fscanf(objFile, "%f %f %f\n", &tmpVertices[index].x, &tmpVertices[index].y, &tmpVertices[index].z);
            }
            else if (c1 == 'n') // face normals
            {
                normalCount++;

                if (normalCount == 1)
                {
                    tmpNormals = (Vector3 *)malloc(sizeof(Vector3) * normalCount);
                }
                else
                {
                    tmpNormals = (Vector3 *)realloc(tmpNormals, sizeof(Vector3) * normalCount);
                }

                int index = normalCount - 1;
                fscanf(objFile, "%f %f %f\n", &tmpNormals[index].x, &tmpNormals[index].y, &tmpNormals[index].z);
            }
            else if (c1 == 't') // texture coordinates
            {
                texCoordCount++;

                if (texCoordCount == 1)
                {
                    tmpTexCoords = (Vector2 *)malloc(sizeof(Vector2) * texCoordCount);
                }
                else
                {
                    tmpTexCoords = (Vector2 *)realloc(tmpTexCoords, sizeof(Vector2) * texCoordCount);
                }

                int index = texCoordCount - 1;

                fscanf(objFile, "%f %f\n", &tmpTexCoords[index].x, &tmpTexCoords[index].y);
            }
        }
        else if (c == 'f') // index
        {
            char c1 = 0;

            fscanf(objFile, "%c", &c1);

            if (c1 == ' ')
            {
                faceCount++;

                if (faceCount == 1)
                {
                    vertexIndices = (unsigned int *)malloc(sizeof(unsigned int) * faceCount * 3);
                    texCoordIndices = (unsigned int *)malloc(sizeof(unsigned int) * faceCount * 3);
                    normalIndices = (unsigned int *)malloc(sizeof(unsigned int) * faceCount * 3);
                }
                else
                {
                    vertexIndices = (unsigned int *)realloc(vertexIndices, sizeof(unsigned int) * faceCount * 3);
                    texCoordIndices = (unsigned int *)realloc(texCoordIndices, sizeof(unsigned int) * faceCount * 3);
                    normalIndices = (unsigned int *)realloc(normalIndices, sizeof(unsigned int) * faceCount * 3);
                }

                int index = (faceCount - 1) * 3;

                fscanf(objFile, "%d/%d/%d %d/%d/%d %d/%d/%d\n",
                       &vertexIndices[index], &texCoordIndices[index], &normalIndices[index],
                       &vertexIndices[index + 1], &texCoordIndices[index + 1], &normalIndices[index + 1],
                       &vertexIndices[index + 2], &texCoordIndices[index + 2], &normalIndices[index + 2]);

                vertexIndices[index] -= 1;
                vertexIndices[index + 1] -= 1;
                vertexIndices[index + 2] -= 1;

                texCoordIndices[index] -= 1;
                texCoordIndices[index + 1] -= 1;
                texCoordIndices[index + 2] -= 1;

                normalIndices[index] -= 1;
                normalIndices[index + 1] -= 1;
                normalIndices[index + 2] -= 1;
            }
        }
    }

    texCoords = (Vector2 *)malloc(sizeof(Vector2) * texCoordCount);
    normals = (Vector3 *)malloc(sizeof(Vector3) * vertexCount);

    printf("OBJ %s loaded => vertex_count: %d, tex_coord_count: %d, normals_count: %d, face_count: %d\n", objFileName, vertexCount, texCoordCount, normalCount, faceCount);

    for (int n = 0; n < faceCount; n++)
    {
        int index = n * 3;

        texCoords[vertexIndices[index]] = tmpTexCoords[texCoordIndices[index]];
        texCoords[vertexIndices[index + 1]] = tmpTexCoords[texCoordIndices[index + 1]];
        texCoords[vertexIndices[index + 2]] = tmpTexCoords[texCoordIndices[index + 2]];

        normals[vertexIndices[index]] = tmpNormals[normalIndices[index]];
        normals[vertexIndices[index + 1]] = tmpNormals[normalIndices[index + 1]];
        normals[vertexIndices[index + 2]] = tmpNormals[normalIndices[index + 2]];
    }

    // vertex buffers
    unsigned int vao;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    // vertex position(xyz)
    unsigned int vertexBufferID = 0;
    glGenBuffers(1, &vertexBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Vector3) * vertexCount, (float *)tmpVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);

    // texture coordinates(uv)
    unsigned int texCoordBuffer = 0;
    glGenBuffers(1, &texCoordBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, texCoordBuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Vector2) * texCoordCount, (float *)texCoords, GL_STATIC_DRAW);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, 0);

    // normals
    unsigned int normalBuffer = 0;
    glGenBuffers(1, &normalBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, normalBuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Vector3) * vertexCount, (float *)normals, GL_STATIC_DRAW);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, 0);

    // vertex indicies
    unsigned int elementBuffer = 0;
    glGenBuffers(1, &elementBuffer);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, elementBuffer);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, faceCount * 3 * sizeof(unsigned int), vertexIndices, GL_STATIC_DRAW);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    free(vertices);
    free(texCoords);
    free(normals);
    free(tmpVertices);
    free(tmpTexCoords);
    free(tmpNormals);
    free(vertexIndices);
    free(texCoordIndices);
    free(normalIndices);

    fclose(objFile);

    Mesh mesh = {0};
    mesh.faceCount = faceCount;
    mesh.vao = vao;

    return mesh;
}

Mesh LoadObjToVAO_2(const char *objFileName)
{
    Vector3 *vertices = 0;
    Vector2 *texCoords = 0;
    Vector3 *normals = 0;

    Vector3 *tmpVertices = 0;
    Vector2 *tmpTexCoords = 0;
    Vector3 *tmpNormals = 0;

    unsigned int *vertexIndices = 0;
    unsigned int *texCoordIndices = 0;
    unsigned int *normalIndices = 0;

    int vertexCount = 0;
    int texCoordCount = 0;
    int normalCount = 0;
    int faceCount = 0;

    FILE *objFile = fopen(objFileName, "r");

    char c = 0;

    while (c != EOF)
    {
        c = fgetc(objFile);

        if (c == 'v')
        {
            char c1 = 0;
            fscanf(objFile, "%c", &c1);

            if (c1 == ' ') // vertex position
            {
                vertexCount++;

                if (vertexCount == 1)
                {
                    tmpVertices = (Vector3 *)malloc(sizeof(Vector3) * vertexCount);
                }
                else
                {
                    tmpVertices = (Vector3 *)realloc(tmpVertices, sizeof(Vector3) * vertexCount);
                }

                int index = vertexCount - 1;
                fscanf(objFile, "%f %f %f\n", &tmpVertices[index].x, &tmpVertices[index].y, &tmpVertices[index].z);
            }
            else if (c1 == 'n') // face normals
            {
                normalCount++;

                if (normalCount == 1)
                {
                    tmpNormals = (Vector3 *)malloc(sizeof(Vector3) * normalCount);
                }
                else
                {
                    tmpNormals = (Vector3 *)realloc(tmpNormals, sizeof(Vector3) * normalCount);
                }

                int index = normalCount - 1;
                fscanf(objFile, "%f %f %f\n", &tmpNormals[index].x, &tmpNormals[index].y, &tmpNormals[index].z);
            }
            else if (c1 == 't') // texture coordinates
            {
                texCoordCount++;

                if (texCoordCount == 1)
                {
                    tmpTexCoords = (Vector2 *)malloc(sizeof(Vector2) * texCoordCount);
                }
                else
                {
                    tmpTexCoords = (Vector2 *)realloc(tmpTexCoords, sizeof(Vector2) * texCoordCount);
                }

                int index = texCoordCount - 1;

                fscanf(objFile, "%f %f\n", &tmpTexCoords[index].x, &tmpTexCoords[index].y);
            }
        }
        else if (c == 'f') // index
        {
            char c1 = 0;

            fscanf(objFile, "%c", &c1);

            if (c1 == ' ')
            {
                faceCount++;

                if (faceCount == 1)
                {
                    vertexIndices = (unsigned int *)malloc(sizeof(unsigned int) * faceCount * 3);
                    texCoordIndices = (unsigned int *)malloc(sizeof(unsigned int) * faceCount * 3);
                    normalIndices = (unsigned int *)malloc(sizeof(unsigned int) * faceCount * 3);
                }
                else
                {
                    vertexIndices = (unsigned int *)realloc(vertexIndices, sizeof(unsigned int) * faceCount * 3);
                    texCoordIndices = (unsigned int *)realloc(texCoordIndices, sizeof(unsigned int) * faceCount * 3);
                    normalIndices = (unsigned int *)realloc(normalIndices, sizeof(unsigned int) * faceCount * 3);
                }

                int index = (faceCount - 1) * 3;

                fscanf(objFile, "%d/%d/%d %d/%d/%d %d/%d/%d\n",
                       &vertexIndices[index], &texCoordIndices[index], &normalIndices[index],
                       &vertexIndices[index + 1], &texCoordIndices[index + 1], &normalIndices[index + 1],
                       &vertexIndices[index + 2], &texCoordIndices[index + 2], &normalIndices[index + 2]);

                vertexIndices[index] -= 1;
                vertexIndices[index + 1] -= 1;
                vertexIndices[index + 2] -= 1;

                texCoordIndices[index] -= 1;
                texCoordIndices[index + 1] -= 1;
                texCoordIndices[index + 2] -= 1;

                normalIndices[index] -= 1;
                normalIndices[index + 1] -= 1;
                normalIndices[index + 2] -= 1;
            }
        }
    }

    vertices = (Vector3 *)malloc(sizeof(Vector3) * faceCount * 3);
    texCoords = (Vector2 *)malloc(sizeof(Vector2) * faceCount * 3);
    normals = (Vector3 *)malloc(sizeof(Vector3) * faceCount * 3);

    printf("OBJ %s loaded => vertex_count: %d, tex_coord_count: %d, normals_count: %d, face_count: %d\n", objFileName, vertexCount, texCoordCount, normalCount, faceCount);

    for (int n = 0; n < faceCount; n++)
    {
        int index = n * 3;

        vertices[index] = tmpVertices[vertexIndices[index]];
        vertices[index + 1] = tmpVertices[vertexIndices[index + 1]];
        vertices[index + 2] = tmpVertices[vertexIndices[index + 2]];

        texCoords[index] = tmpTexCoords[texCoordIndices[index]];
        texCoords[index + 1] = tmpTexCoords[texCoordIndices[index + 1]];
        texCoords[index + 2] = tmpTexCoords[texCoordIndices[index + 2]];

        normals[index] = tmpNormals[normalIndices[index]];
        normals[index + 1] = tmpNormals[normalIndices[index + 1]];
        normals[index + 2] = tmpNormals[normalIndices[index + 2]];
    }

    // vertex buffers
    unsigned int vao;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    // vertex position(xyz)
    unsigned int vertexBufferID = 0;
    glGenBuffers(1, &vertexBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Vector3) * faceCount * 3, (float *)vertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);

    // texture coordinates(uv)
    unsigned int texCoordBuffer = 0;
    glGenBuffers(1, &texCoordBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, texCoordBuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Vector2) * faceCount * 3, (float *)texCoords, GL_STATIC_DRAW);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, 0);

    // normals
    unsigned int normalBuffer = 0;
    glGenBuffers(1, &normalBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, normalBuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Vector3) * faceCount * 3, (float *)normals, GL_STATIC_DRAW);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, 0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    free(vertices);
    free(texCoords);
    free(normals);
    free(tmpVertices);
    free(tmpTexCoords);
    free(tmpNormals);
    free(vertexIndices);
    free(texCoordIndices);
    free(normalIndices);

    fclose(objFile);

    Mesh mesh = {0};
    mesh.faceCount = faceCount;
    mesh.vao = vao;

    return mesh;
}

void *grow_array(void *ptr, int count, int *capacity, size_t element_size)
{
    if (count >= *capacity)
    {
        *capacity = (*capacity == 0) ? 256 : (*capacity * 2);
        return realloc(ptr, (*capacity) * element_size);
    }
    return ptr;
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

    // --- GPU Setup (Same as before) ---
    unsigned int vao, vbo, ebo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, v_count * sizeof(Vertex), unique_verts, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, i_count * sizeof(unsigned int), indices, GL_STATIC_DRAW);

    // Attr 0: Pos, Attr 1: UV, Attr 2: Norm
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)(5 * sizeof(float)));

    glBindVertexArray(0);

    // Free all temp memory
    free(tmp_pos);
    free(tmp_uv);
    free(tmp_norm);
    free(unique_verts);
    free(indices);

    return (Mesh){.vao = vao, .indexCount = i_count};
}

typedef struct
{
    int *table; // Stores the index of the vertex in unique_verts
    int size;   // Must be a power of 2 for speed
} VertexMap;

// Initialize with -1 (empty)
VertexMap create_map(int capacity)
{
    VertexMap m;
    m.size = capacity;
    m.table = malloc(sizeof(int) * m.size);
    for (int i = 0; i < m.size; i++)
        m.table[i] = -1;
    return m;
}

uint32_t hash_vertex(const Vertex *v)
{
    uint32_t hash = 2166136261u;
    const uint8_t *data = (const uint8_t *)v;
    for (size_t i = 0; i < sizeof(Vertex); i++)
    {
        hash ^= data[i];
        hash *= 16777619u;
    }
    return hash;
}

Mesh load_obj_fast(const char *filename)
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

    VertexMap v_map = create_map(1073741824);
    uint32_t mask = v_map.size - 1;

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

                    uint32_t h = hash_vertex(&current_v);
                    int found_idx = -1;

                    // 2. Linear Probing: Look for existing vertex
                    for (uint32_t slot = h & mask; v_map.table[slot] != -1; slot = (slot + 1) & mask)
                    {
                        int candidate_idx = v_map.table[slot];
                        if (memcmp(&unique_verts[candidate_idx], &current_v, sizeof(Vertex)) == 0)
                        {
                            found_idx = candidate_idx;
                            break;
                        }
                    }

                    // 3. Add to indices
                    indices = grow_array(indices, i_count, &i_cap, sizeof(unsigned int));
                    if (found_idx >= 0)
                    {
                        indices[i_count++] = found_idx;
                    }
                    else
                    {
                        // New unique vertex!
                        unique_verts = grow_array(unique_verts, v_count, &v_cap, sizeof(Vertex));
                        unique_verts[v_count] = current_v;

                        // Record in Hash Map
                        uint32_t slot = h & mask;
                        while (v_map.table[slot] != -1)
                            slot = (slot + 1) & mask; // Find empty slot
                        v_map.table[slot] = v_count;

                        indices[i_count++] = v_count;
                        v_count++;
                    }
                }
            }
        }
    }
    fclose(file);

    printf("Vertex count: %d\n", v_count);

    unsigned int vao, vbo, ebo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, v_count * sizeof(Vertex), unique_verts, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, i_count * sizeof(unsigned int), indices, GL_STATIC_DRAW);

    // Attr 0: Pos, Attr 1: UV, Attr 2: Norm
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)(5 * sizeof(float)));

    glBindVertexArray(0);

    // Free all temp memory
    free(tmp_pos);
    free(tmp_uv);
    free(tmp_norm);
    free(unique_verts);
    free(indices);

    return (Mesh){.vao = vao, .indexCount = i_count};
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

    unsigned int vao, vbo, ebo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, 4 * sizeof(Vertex), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, 6 * sizeof(unsigned int), indices, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)(5 * sizeof(float)));

    glBindVertexArray(0);

    return (Mesh){.vao = vao, .indexCount = 6};
}

#endif