#pragma once

#include <cmath>

#include "raylib.h"

inline Vector3 Vector3Add(Vector3 lhs, Vector3 rhs)
{
    return Vector3{ lhs.x + rhs.x, lhs.y + rhs.y, lhs.z + rhs.z };
}

inline Vector3 Vector3Subtract(Vector3 lhs, Vector3 rhs)
{
    return Vector3{ lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z };
}

inline Vector3 Vector3Scale(Vector3 vector, float scalar)
{
    return Vector3{ vector.x * scalar, vector.y * scalar, vector.z * scalar };
}

inline float Vector3Length(Vector3 vector)
{
    return std::sqrt(vector.x * vector.x + vector.y * vector.y + vector.z * vector.z);
}

inline Vector3 Vector3Normalize(Vector3 vector)
{
    const float length = Vector3Length(vector);
    if (length <= 0.00001f)
    {
        return Vector3{ 0.0f, 0.0f, 0.0f };
    }

    return Vector3{ vector.x / length, vector.y / length, vector.z / length };
}

inline Vector3 Vector3CrossProduct(Vector3 lhs, Vector3 rhs)
{
    return Vector3{
        lhs.y * rhs.z - lhs.z * rhs.y,
        lhs.z * rhs.x - lhs.x * rhs.z,
        lhs.x * rhs.y - lhs.y * rhs.x,
    };
}

inline float Vector3DotProduct(Vector3 lhs, Vector3 rhs)
{
    return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z;
}
