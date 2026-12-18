#pragma once
#include <array>
#include <string>
#include <cstdlib>

#include <vector>
#include <variant>

#include "renderer_classes.hpp"

#define ALL_OBJECTS Triangle,PolyMesh,Camera,Light

struct Triangle
{
    Vector3 point0 {};
    Vector3 point1 {};
    Vector3 point2 {};

    Vector3 normal {};
    Color3  color  {};
};

struct PolyMesh
{
    std::vector<Triangle> triangles {};
};

struct Camera
{
    Vector3 origin    {};
    Vector3 direction {};

    double fov        {};
};

struct Light
{
    Color3 color {};
    double value {};

    Vector3 position {};
};

struct Object
{
    int id       {};
    int parentId {0}; // 0 just means the normal workspace

    std::variant<ALL_OBJECTS> attribute; // e.g. Triangle, PolyMesh, Camera
};

int objectCount {};

std::vector<Object> ObjectArray {};

void createTriangle(Vector3 positionVertex1,Vector3 positionVertex2,Vector3 positionVertex3,Color3 color)
{
    Triangle triangle;

    triangle.point0 = positionVertex1;
    triangle.point1 = positionVertex2;
    triangle.point2 = positionVertex3;
    triangle.color = color;

    triangle.normal = cross(positionVertex2-positionVertex1,positionVertex3-positionVertex1);

    PolyMesh mesh;
    mesh.triangles.push_back(triangle);

    Object object;
    object.id = objectCount++;
    object.attribute = mesh;

    ObjectArray.push_back(std::move(object));
}

void addTriangle(Vector3 positionVertex1,Vector3 positionVertex2,Vector3 positionVertex3,Color3 color)
{
    Triangle triangle;

    triangle.point0 = positionVertex1;
    triangle.point1 = positionVertex2;
    triangle.point2 = positionVertex3;
    triangle.color = color;

    triangle.normal = cross(positionVertex2-positionVertex1,positionVertex3-positionVertex1);

    std::get<PolyMesh>(ObjectArray[0].attribute).triangles.push_back(triangle);
}

void changeTriangleColor()
{
    std::get<PolyMesh>(ObjectArray[0].attribute).triangles[0].color = std::get<PolyMesh>(ObjectArray[0].attribute).triangles[0].color + Color3{25,25,25};
}