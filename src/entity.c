#ifndef ENTITY_C
#define ENTITY_C

#include "vector3.c"
#include "mesh.c"

typedef struct
{
    Mesh mesh;
    unsigned int shaderProgram;
    unsigned int texture;
    Vector3 position;
    Vector3 rotation;
    Vector3 scale;
} Entity;

#endif