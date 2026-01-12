#ifndef MATRIX4X4_C
#define MATRIX4X4_C

#include "vector3.c"

#include <math.h>
#include "SDL_stdinc.h"

#define DEG2RAD(x) x * M_PI / 180.0f
#define RAD2DEG(x) x * 180.0f / M_PI

// {
//     [0][0], [0][1], [0][2], [0][3],
//     [1][0], [1][1], [1][2], [1][3],
//     [2][0], [2][1], [2][2], [2][3],
//     [3][0], [3][1], [3][2], [3][3],
// };

typedef struct
{
    float mat[4][4];
    
} Matrix4x4;

typedef struct 
{
    float mat[3][3];
    
} Matrix3x3;

//all matrix are in row major
Matrix3x3 Matrix3x3Identity()
{
    Matrix3x3 idMatrix =
    {
        1,0,0,
        0,1,0,
        0,0,1,
    };
    
    return idMatrix;
}

Matrix4x4 Matrix4x4Zero()
{
    Matrix4x4 zeroMatrix = {
        .mat = {
            {0, 0, 0, 0},
            {0, 0, 0, 0},
            {0, 0, 0, 0},
            {0, 0, 0, 0},
        }
    };
    return zeroMatrix;
}

Matrix4x4 Matrix4x4Identity()
{
    Matrix4x4 idMatrix = {
        .mat = {
            {1, 0, 0, 0},
            {0, 1, 0, 0},
            {0, 0, 1, 0},
            {0, 0, 0, 1},
        }
    };
    return idMatrix;
}

// Matrix4x4
// {
//     [0][0], [0][1], [0][2], [0][3],
//     [1][0], [1][1], [1][2], [1][3],
//     [2][0], [2][1], [2][2], [2][3],
//     [3][0], [3][1], [3][2], [3][3],
// };

float Matrix3x3Determinant(Matrix3x3 m)
{
    float det = 
        m.mat[0][0] * (m.mat[1][1] * m.mat[2][2] - m.mat[1][2] * m.mat[2][1]) -
        m.mat[0][1] * (m.mat[1][0] * m.mat[2][2] - m.mat[1][2] * m.mat[2][0]) +
        m.mat[0][2] * (m.mat[1][0] * m.mat[2][1] - m.mat[1][1] * m.mat[2][0]);
    
    return det;
}

float Matrix4x4Determinant(Matrix4x4 m)
{
    float m00 = 
        m.mat[1][1] * (m.mat[2][2] * m.mat[3][3] - m.mat[2][3] * m.mat[3][2]) - 
        m.mat[1][2] * (m.mat[2][1] * m.mat[3][3] - m.mat[2][3] * m.mat[3][1]) + 
        m.mat[1][3] * (m.mat[2][1] * m.mat[3][2] - m.mat[2][2] * m.mat[3][1]);
    
    float m01 = 
        m.mat[1][0] * (m.mat[2][2] * m.mat[3][3] - m.mat[2][3] * m.mat[3][2]) - 
        m.mat[1][2] * (m.mat[2][0] * m.mat[3][3] - m.mat[2][3] * m.mat[3][0]) + 
        m.mat[1][3] * (m.mat[2][0] * m.mat[3][2] - m.mat[2][2] * m.mat[3][0]);
    
    float m02 = 
        m.mat[1][0] * (m.mat[2][1] * m.mat[3][3] - m.mat[2][3] * m.mat[3][1]) - 
        m.mat[1][1] * (m.mat[2][0] * m.mat[3][3] - m.mat[2][3] * m.mat[3][0]) + 
        m.mat[1][3] * (m.mat[2][0] * m.mat[3][1] - m.mat[2][1] * m.mat[3][0]);
    
    float m03 = 
        m.mat[1][0] * (m.mat[2][1] * m.mat[3][2] - m.mat[2][2] * m.mat[3][1]) - 
        m.mat[1][1] * (m.mat[2][0] * m.mat[3][2] - m.mat[2][2] * m.mat[3][0]) + 
        m.mat[1][2] * (m.mat[2][0] * m.mat[3][1] - m.mat[2][1] * m.mat[3][0]);
    
    return (m.mat[0][0] * m00 - m.mat[0][1] * m01 + m.mat[0][2] * m02 - m.mat[0][3] * m03);
}

Matrix4x4 Matrix4x4Inverse(Matrix4x4 m)
{
    Matrix3x3 m00 = {
        m.mat[1][1],
        m.mat[1][2],
        m.mat[1][3],
        m.mat[2][1],
        m.mat[2][2],
        m.mat[2][3],
        m.mat[3][1],
        m.mat[3][2],
        m.mat[3][3],
    };
    
    Matrix3x3 m01 = {
        m.mat[1][0],
        m.mat[1][2],
        m.mat[1][3],
        m.mat[2][0],
        m.mat[2][2],
        m.mat[2][3],
        m.mat[3][0],
        m.mat[3][2],
        m.mat[3][3],
    };
    
    Matrix3x3 m02 = {
        m.mat[1][0],
        m.mat[1][1],
        m.mat[1][3],
        m.mat[2][0],
        m.mat[2][1],
        m.mat[2][3],
        m.mat[3][0],
        m.mat[3][1],
        m.mat[3][3],
    };
    
    Matrix3x3 m03 = {
        m.mat[1][0],
        m.mat[1][1],
        m.mat[1][2],
        m.mat[2][0],
        m.mat[2][1],
        m.mat[2][2],
        m.mat[3][0],
        m.mat[3][1],
        m.mat[3][2],
    };
    
    Matrix3x3 m10 = {
        m.mat[0][1],
        m.mat[0][2],
        m.mat[0][3],
        m.mat[2][1],
        m.mat[2][2],
        m.mat[2][3],
        m.mat[3][1],
        m.mat[3][2],
        m.mat[3][3],
    };
    
    Matrix3x3 m11 = {
        m.mat[0][0],
        m.mat[0][2],
        m.mat[0][3],
        m.mat[2][0],
        m.mat[2][2],
        m.mat[2][3],
        m.mat[3][0],
        m.mat[3][2],
        m.mat[3][3],
    };
    
    Matrix3x3 m12 = {
        m.mat[0][0],
        m.mat[0][1],
        m.mat[0][3],
        m.mat[2][0],
        m.mat[2][1],
        m.mat[2][3],
        m.mat[3][0],
        m.mat[3][1],
        m.mat[3][3],
    };
    
    Matrix3x3 m13 = {
        m.mat[0][0],
        m.mat[0][1],
        m.mat[0][2],
        m.mat[2][0],
        m.mat[2][1],
        m.mat[2][2],
        m.mat[3][0],
        m.mat[3][1],
        m.mat[3][2],
    };
    
    Matrix3x3 m20 = {
        m.mat[0][1],
        m.mat[0][2],
        m.mat[0][3],
        m.mat[1][1],
        m.mat[1][2],
        m.mat[1][3],
        m.mat[3][1],
        m.mat[3][2],
        m.mat[3][3],
    };
    
    Matrix3x3 m21 = {
        m.mat[0][0],
        m.mat[0][2],
        m.mat[0][3],
        m.mat[1][0],
        m.mat[1][2],
        m.mat[1][3],
        m.mat[3][0],
        m.mat[3][2],
        m.mat[3][3],
    };
    
    Matrix3x3 m22 = {
        m.mat[0][0],
        m.mat[0][1],
        m.mat[0][3],
        m.mat[1][0],
        m.mat[1][1],
        m.mat[1][3],
        m.mat[3][0],
        m.mat[3][1],
        m.mat[3][3],
    };
    
    Matrix3x3 m23 = {
        m.mat[0][0],
        m.mat[0][1],
        m.mat[0][2],
        m.mat[1][0],
        m.mat[1][1],
        m.mat[1][2],
        m.mat[3][0],
        m.mat[3][1],
        m.mat[3][2],
    };
    
    Matrix3x3 m30 = {
        m.mat[0][1],
        m.mat[0][2],
        m.mat[0][3],
        m.mat[1][1],
        m.mat[1][2],
        m.mat[1][3],
        m.mat[2][1],
        m.mat[2][2],
        m.mat[2][3],
    };
    
    Matrix3x3 m31 = {
        m.mat[0][0],
        m.mat[0][2],
        m.mat[0][3],
        m.mat[1][0],
        m.mat[1][2],
        m.mat[1][3],
        m.mat[2][0],
        m.mat[2][2],
        m.mat[2][3],
    };
    
    Matrix3x3 m32 = {
        m.mat[0][0],
        m.mat[0][1],
        m.mat[0][3],
        m.mat[1][0],
        m.mat[1][1],
        m.mat[1][3],
        m.mat[2][0],
        m.mat[2][1],
        m.mat[2][3],
    };
    
    Matrix3x3 m33 = {
        m.mat[0][0],
        m.mat[0][1],
        m.mat[0][2],
        m.mat[1][0],
        m.mat[1][1],
        m.mat[1][2],
        m.mat[2][0],
        m.mat[2][1],
        m.mat[2][2],
    };
    
    float a00 = Matrix3x3Determinant(m00);  // 11
    float a01 = -Matrix3x3Determinant(m01); // 12
    float a02 = Matrix3x3Determinant(m02);  // 13
    float a03 = -Matrix3x3Determinant(m03); // 14
    float a10 = -Matrix3x3Determinant(m10); // 21
    float a11 = Matrix3x3Determinant(m11);  // 22
    float a12 = -Matrix3x3Determinant(m12); // 23
    float a13 = Matrix3x3Determinant(m13);  // 24
    float a20 = Matrix3x3Determinant(m20);  // 31
    float a21 = -Matrix3x3Determinant(m21); // 32
    float a22 = Matrix3x3Determinant(m22);  // 33
    float a23 = -Matrix3x3Determinant(m23); // 34
    float a30 = -Matrix3x3Determinant(m30); // 41
    float a31 = Matrix3x3Determinant(m31);  // 42
    float a32 = -Matrix3x3Determinant(m32); // 43
    float a33 = Matrix3x3Determinant(m33);  // 44
    
    float det = Matrix4x4Determinant(m);
    
    // Matrix4x4 result = {
    //     a00 / det,
    //     a01 / det,
    //     a02 / det,
    //     a03 / det,
    //     a10 / det,
    //     a11 / det,
    //     a12 / det,
    //     a13 / det,
    //     a20 / det,
    //     a21 / det,
    //     a22 / det,
    //     a23 / det,
    //     a30 / det,
    //     a31 / det,
    //     a32 / det,
    //     a33 / det,
    // };

    Matrix4x4 result = {
        a00 / det, a10 / det, a20 / det, a30 / det,  // Column 0
        a01 / det, a11 / det, a21 / det, a31 / det,  // Column 1
        a02 / det, a12 / det, a22 / det, a32 / det,  // Column 2
        a03 / det, a13 / det, a23 / det, a33 / det   // Column 3
    };
    
    return result;
}

Matrix4x4 Matrix4x4Transpose(Matrix4x4 m)
{
    Matrix4x4 transpose =
    {
        .mat = {
            [0] = {m.mat[0][0], m.mat[1][0], m.mat[2][0], m.mat[3][0]},
            [1] = {m.mat[0][1], m.mat[1][1], m.mat[2][1], m.mat[3][1]},
            [2] = {m.mat[0][2], m.mat[1][2], m.mat[2][2], m.mat[3][2]},
            [3] = {m.mat[0][3], m.mat[1][3], m.mat[2][3], m.mat[3][3]},
        }
    };
    
    return transpose;
}

Matrix4x4 Matrix4x4Multiply(Matrix4x4 m1, Matrix4x4 m2)
{
    Matrix4x4 resultMat = {0};
    
    // 1st row
    resultMat.mat[0][0] =
        m1.mat[0][0] * m2.mat[0][0] + m1.mat[0][1] * m2.mat[1][0] +
        m1.mat[0][2] * m2.mat[2][0] + m1.mat[0][3] * m2.mat[3][0];
    resultMat.mat[0][1] =
        m1.mat[0][0] * m2.mat[0][1] + m1.mat[0][1] * m2.mat[1][1] +
        m1.mat[0][2] * m2.mat[2][1] + m1.mat[0][3] * m2.mat[3][1];
    resultMat.mat[0][2] =
        m1.mat[0][0] * m2.mat[0][2] + m1.mat[0][1] * m2.mat[1][2] +
        m1.mat[0][2] * m2.mat[2][2] + m1.mat[0][3] * m2.mat[3][2];
    resultMat.mat[0][3] =
        m1.mat[0][0] * m2.mat[0][3] + m1.mat[0][1] * m2.mat[1][3] +
        m1.mat[0][2] * m2.mat[2][3] + m1.mat[0][3] * m2.mat[3][3];
    
    // 2nd row
    resultMat.mat[1][0] =
        m1.mat[1][0] * m2.mat[0][0] + m1.mat[1][1] * m2.mat[1][0] +
        m1.mat[1][2] * m2.mat[2][0] + m1.mat[1][3] * m2.mat[3][0];
    resultMat.mat[1][1] =
        m1.mat[1][0] * m2.mat[0][1] + m1.mat[1][1] * m2.mat[1][1] +
        m1.mat[1][2] * m2.mat[2][1] + m1.mat[1][3] * m2.mat[3][1];
    resultMat.mat[1][2] =
        m1.mat[1][0] * m2.mat[0][2] + m1.mat[1][1] * m2.mat[1][2] +
        m1.mat[1][2] * m2.mat[2][2] + m1.mat[1][3] * m2.mat[3][2];
    resultMat.mat[1][3] =
        m1.mat[1][0] * m2.mat[0][3] + m1.mat[1][1] * m2.mat[1][3] +
        m1.mat[1][2] * m2.mat[2][3] + m1.mat[1][3] * m2.mat[3][3];
    
    // 3rd row
    resultMat.mat[2][0] =
        m1.mat[2][0] * m2.mat[0][0] + m1.mat[2][1] * m2.mat[1][0] +
        m1.mat[2][2] * m2.mat[2][0] + m1.mat[2][3] * m2.mat[3][0];
    resultMat.mat[2][1] =
        m1.mat[2][0] * m2.mat[0][1] + m1.mat[2][1] * m2.mat[1][1] +
        m1.mat[2][2] * m2.mat[2][1] + m1.mat[2][3] * m2.mat[3][1];
    resultMat.mat[2][2] =
        m1.mat[2][0] * m2.mat[0][2] + m1.mat[2][1] * m2.mat[1][2] +
        m1.mat[2][2] * m2.mat[2][2] + m1.mat[2][3] * m2.mat[3][2];
    resultMat.mat[2][3] =
        m1.mat[2][0] * m2.mat[0][3] + m1.mat[2][1] * m2.mat[1][3] +
        m1.mat[2][2] * m2.mat[2][3] + m1.mat[2][3] * m2.mat[3][3];
    
    // 4th row
    resultMat.mat[3][0] =
        m1.mat[3][0] * m2.mat[0][0] + m1.mat[3][1] * m2.mat[1][0] +
        m1.mat[3][2] * m2.mat[2][0] + m1.mat[3][3] * m2.mat[3][0];
    resultMat.mat[3][1] =
        m1.mat[3][0] * m2.mat[0][1] + m1.mat[3][1] * m2.mat[1][1] +
        m1.mat[3][2] * m2.mat[2][1] + m1.mat[3][3] * m2.mat[3][1];
    resultMat.mat[3][2] =
        m1.mat[3][0] * m2.mat[0][2] + m1.mat[3][1] * m2.mat[1][2] +
        m1.mat[3][2] * m2.mat[2][2] + m1.mat[3][3] * m2.mat[3][2];
    resultMat.mat[3][3] =
        m1.mat[3][0] * m2.mat[0][3] + m1.mat[3][1] * m2.mat[1][3] +
        m1.mat[3][2] * m2.mat[2][3] + m1.mat[3][3] * m2.mat[3][3];
    
    return resultMat;
}

Vector4 Matrix4x4MultiplyVector4(Matrix4x4 m, Vector4 v) {
    Vector4 result;

    result.x = m.mat[0][0] * v.x + m.mat[0][1] * v.y + m.mat[0][2] * v.z + m.mat[0][3] * v.w;
    result.y = m.mat[1][0] * v.x + m.mat[1][1] * v.y + m.mat[1][2] * v.z + m.mat[1][3] * v.w;
    result.z = m.mat[2][0] * v.x + m.mat[2][1] * v.y + m.mat[2][2] * v.z + m.mat[2][3] * v.w;
    result.w = m.mat[3][0] * v.x + m.mat[3][1] * v.y + m.mat[3][2] * v.z + m.mat[3][3] * v.w;

    return result;
}

Matrix4x4 Scale(float x, float y, float z)
{
    Matrix4x4 scale =
    {
        .mat = {
            {x, 0, 0, 0},
            {0, y, 0, 0},
            {0, 0, z, 0},
            {0, 0, 0, 1}
        }
    };
    
    return scale;
}

Matrix4x4 Translate(float x, float y, float z)
{
    Matrix4x4 translate =
    {
        .mat = {
            [0] = {1, 0, 0, x},
            [1] = {0, 1, 0, y},
            [2] = {0, 0, 1, z},
            [3] = {0, 0, 0, 1}
        }
    };
    
    return translate;
}

Matrix4x4 Rotate(float xTheta, float yTheta, float zTheta)
{
    Matrix4x4 rotatedMatrix = Matrix4x4Identity();
    
    xTheta *= M_PI / 180.0f;
    yTheta *= M_PI / 180.0f;
    zTheta *= M_PI / 180.0f;
    
    float cosX = cosf(xTheta);
    float cosY = cosf(yTheta);
    float cosZ = cosf(zTheta);
    float sinX = sinf(xTheta);
    float sinY = sinf(yTheta);
    float sinZ = sinf(zTheta);
    
    Matrix4x4 xRotate = {
        .mat = {   
            [0] = {1, 0, 0, 0},
            [1] = {0, cosX, -sinX, 0},
            [2] = {0, sinX, cosX, 0},
            [3] = {0, 0, 0, 1}
        }
    };
    
    Matrix4x4 yRotate = {
        .mat = {
            [0] = {cosY, 0, sinY, 0},
            [1] = {0, 1, 0, 0},
            [2] = {-sinY, 0, cosY, 0},
            [3] = {0, 0, 0, 1}
        }
    };
    
    Matrix4x4 zRotate = {
        .mat = {
            [0] = {cosZ, -sinZ, 0, 0},
            [1] = {sinZ, cosZ, 0, 0},
            [2] = {0, 0, 1, 0},
            [3] = {0, 0, 0, 1}
        }
    };
    
    rotatedMatrix = Matrix4x4Multiply(xRotate, rotatedMatrix);
    rotatedMatrix = Matrix4x4Multiply(yRotate, rotatedMatrix);
    rotatedMatrix = Matrix4x4Multiply(zRotate, rotatedMatrix);
    
    return rotatedMatrix;
}

Matrix4x4 CreatePrespectiveProjectionMatrix(float aspectRatio, float fieldOfView, float nearPlane, float farPlane)
{
    float scale = 1 / (tan(DEG2RAD(fieldOfView / 2.0f)));
    float fn = farPlane - nearPlane;
    
    Matrix4x4 projection = {
        .mat = {
            [0] = {scale / aspectRatio, 0, 0, 0},
            [1] = {0, scale, 0, 0},
            [2] = {0, 0, -(farPlane + nearPlane) / fn, -2 * (farPlane * nearPlane) / fn},
            [3] = {0, 0, -1, 0}
        }
    };
    
    return projection;
}

Matrix4x4 CreateOrthoProjectionMatrix(float r, float l, float b, float t, float near, float far)
{
    Matrix4x4 ortho = {
        .mat = {
            [0] = { 2 / (r - l), 0, 0, -(r + l) / (r - l)}, 
            [1] = {0, 2 / (t - b), 0, -(t + b) / (t - b)}, 
            [2] = {0, 0, -2 / (far - near), -(far + near) / (far - near)},
            [3] = {0, 0, 0, 1}
        }
    };
    
    return ortho;
}

Matrix4x4 LookAt(Vector3 position, Vector3 lookAt, Vector3 up)
{
    Vector3 forwardVect = Vector3Subtract(position, lookAt);
    forwardVect = Vector3Normalize(forwardVect);
    
    Vector3 rightVect = Vector3Cross(up, forwardVect);
    Vector3 upVect = Vector3Cross(forwardVect, rightVect);
    
    Matrix4x4 view =
    {
        .mat = {
            [0] = {rightVect.x, rightVect.y, rightVect.z, -Vector3Dot(rightVect, position)},
            [1] = {upVect.x, upVect.y, upVect.z, -Vector3Dot(upVect, position)},
            [2] = {forwardVect.x, forwardVect.y, forwardVect.z, -Vector3Dot(forwardVect, position)},
            [3] = {0, 0, 0, 1}
        }
    };
    
    return view;
}

Matrix4x4 FPSView(Vector3 position, float pitch, float yaw)
{
    pitch = DEG2RAD(pitch);
    yaw = DEG2RAD(yaw);
    
    float cosPitch = cosf(pitch);
    float sinPitch = sinf(pitch);
    float cosYaw = cosf(yaw);
    float sinYaw = sinf(yaw);
    
    Vector3 xaxis = {cosYaw, 0.0f, -sinYaw};
    Vector3 yaxis = {sinYaw * sinPitch, cosPitch, cosYaw * sinPitch};
    Vector3 zaxis = {sinYaw * cosPitch, -sinPitch, cosPitch * cosYaw};
    
    Matrix4x4 view =
    {
        xaxis.x, xaxis.y, xaxis.z, -Vector3Dot(xaxis, position),
        yaxis.x, yaxis.y, yaxis.z, -Vector3Dot(yaxis, position),
        zaxis.x, zaxis.y, zaxis.z, -Vector3Dot(zaxis, position),
        0, 0, 0, 1
    };
    
    return view;
}

// for debug
void PrintMatrix4x4(Matrix4x4 m)
{
    printf("Matrix4x4 : \n");
    printf("| %f | %f | %f | %f |\n", m.mat[0][0], m.mat[0][1], m.mat[0][2], m.mat[0][3]);
    printf("| %f | %f | %f | %f |\n", m.mat[1][0], m.mat[1][1], m.mat[1][2], m.mat[1][3]);
    printf("| %f | %f | %f | %f |\n", m.mat[2][0], m.mat[2][1], m.mat[2][2], m.mat[2][3]);
    printf("| %f | %f | %f | %f |\n", m.mat[3][0], m.mat[3][1], m.mat[3][2], m.mat[3][3]);
}

#endif