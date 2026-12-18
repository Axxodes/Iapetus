#pragma once

#include "properties_classes.hpp"
#include <windows.h>

#include <macros.hpp>

struct Vector3 
{
 
	double x {};
	double y {};
	double z {};

    void changeVector(double xIn,double yIn,double zIn)
    {
        x = xIn;
        y = yIn;
        z = zIn;
    }

    Vector3 operator+(Vector3 vec2)
    {
        return Vector3(x+vec2.x,y+vec2.y,z+vec2.z);
    }

    Vector3 operator-(Vector3 vec2) const
    {
        return Vector3(x-vec2.x,y-vec2.y,z-vec2.z);
    }

    Vector3 operator*(double multiplier) const
    {
        return {x*multiplier,y*multiplier,z*multiplier};
    }

    friend Vector3 operator*(double multiplier, Vector3 v)
    {
        return v*multiplier;
    }

    double operator*(const Vector3& other) const
    {
        return x * other.x + y * other.y + z * other.z;
    }
};

struct Vector2
{
	double x {};
	double y {};

    void changeVector(double xIn,double yIn)
    {
        x = xIn;
        y = yIn;
    }

    Vector2 operator+(Vector2 vec2)
    {
        return Vector2(x+vec2.x,y+vec2.y);
    }

    Vector2 operator*(double multiplier) const
    {
        return {x*multiplier,y*multiplier};
    }

    friend Vector2 operator*(double multiplier, Vector2 v)
    {
        return v*multiplier;
    }
};

struct DepthBuffer
{   
    size_t capacity;
    float* memory;
};

inline DepthBuffer setupDepthBuffer(int width, int height)
{
    size_t size = static_cast<size_t>(width*height);

    DepthBuffer depthBuffer;
    depthBuffer.memory = static_cast<float*>(malloc(sizeof(float)*size));

    if(!depthBuffer.memory)
    {
        return {};
    }

    for(size_t i{0};i<size;i++)
    {
        depthBuffer.memory[i] = MAX_FLOAT;
    }

    depthBuffer.capacity = size;
    return depthBuffer;
}