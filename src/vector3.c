#ifndef VECTOR3D_C
#define VECTOR3D_C

#include <math.h>

typedef struct
{
	float x; 
	float y; 
	float z;
	float w;
    
} Vector4;

typedef struct
{
	float x; 
	float y; 
	float z;
    
} Vector3;

typedef struct Vector2
{
    float x;
    float y;
    
} Vector2;

Vector3 NewVector3(float x, float y, float z)
{
	Vector3 v = {0};

	v.x = x;
	v.y = y;
	v.z = z;

	return v;
}

float Vector3Mag(Vector3 v)
{
	return sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

float Vector3SqrMag(Vector3 v)
{
	return (v.x * v.x + v.y * v.y + v.z * v.z);
}

float Vector3Length(Vector3 v1, Vector3 v2)
{
	return sqrt(pow((v1.x - v2.x), 2) + pow((v1.y - v2.y), 2) + pow((v1.z - v2.z), 2));
}

float Vector3SqrLength(Vector3 v1, Vector3 v2)
{
	return (pow((v1.x - v2.x), 2) + pow((v1.y - v2.y), 2) + pow((v1.z - v2.z), 2));
}

Vector3 Vector3Normalize(Vector3 v)
{
	float mag = Vector3Mag(v);

	Vector3 normalizedVect = v;

	normalizedVect.x /= mag;
	normalizedVect.y /= mag;
	normalizedVect.z /= mag;

	return normalizedVect;
}

Vector3 Vector3Add(Vector3 v1, Vector3 v2)
{
	Vector3 v = {0};

	v.x = v1.x + v2.x;
	v.y = v1.y + v2.y;
	v.z = v1.z + v2.z;

	return v;
}

Vector3 Vector3Subtract(Vector3 v1, Vector3 v2)
{
	Vector3 v = {0};

	v.x = v1.x - v2.x;
	v.y = v1.y - v2.y;
	v.z = v1.z - v2.z;

	return v;
}

float Vector3Dot(Vector3 v1, Vector3 v2)
{
	return (v1.x * v2.x + v1.y * v2.y + v1.z * v2.z);
}

void Vector3Scale(Vector3 *v, float scale)
{
	v->x *= scale;
	v->y *= scale;
	v->z *= scale;
}

Vector3 Vector3ScalarMul(Vector3 v, float scalar)
{
	Vector3 scaled = {0};

	scaled.x = v.x * scalar;
	scaled.y = v.y * scalar;
	scaled.z = v.z * scalar;

	return scaled;
}

Vector3 Vector3Cross(Vector3 v1, Vector3 v2)
{
	Vector3 result = {0};

	result.x = (v1.y * v2.z) - (v1.z * v2.y);
	result.y = (v1.z * v2.x) - (v1.x * v2.z);
	result.z = (v1.x * v2.y) - (v1.y * v2.x);

	return result;
}

// NOTE(abhicv): debug print
void PrintVector3(Vector3 v, const char *label)
{
	printf(label);
	printf("( %lf , %lf , %lf )\n", v.x, v.y, v.z);
}

#endif
