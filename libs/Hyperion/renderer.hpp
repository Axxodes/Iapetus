#pragma once

#include "properties_classes.hpp"
#include "renderer_classes.hpp"

#include <windows.h>

#include "framebuffer.hpp"
#include "button_manager.hpp"
#include "object_manager.hpp"

#include <cmath>
#include "math.hpp"
#include <cstdlib>

#include <thread>
#include <iostream>

#include <algorithm>
#include <array>

#include <thread>

extern HWND window;

int widthRenderer {};
int heightRenderer {};

inline void updateRenderDimensions(int widthIn, int heightIn)
{
    widthRenderer = widthIn;
    heightRenderer = heightIn;
}

// Incase this ever changes
constexpr double pi {3.141592653589793};

inline void setPixelOnScreen(int x, int y, Color3 colorIn)
{
    if (0 > x or 0 > y)
    {
        return;
    }

    if (x < widthRenderer and y < heightRenderer)
    {
        changePixel(x,y,colorIn);
        return;
    }
}

inline Color3 getGradient(const Color3& background,const Color3& lineColor,double coverage)
{
    coverage = std::clamp(coverage, 0.0, 1.0);

    const auto blend = [coverage](std::uint8_t bg, std::uint8_t line)
    {
        const double value = bg + (static_cast<double>(line) - bg) * coverage;
        return static_cast<std::uint8_t>(std::clamp(std::lround(value), 0L, 255L));
    };

    return {blend(background.red,lineColor.red),blend(background.green,lineColor.green),blend(background.blue, lineColor.blue)};
}



inline void drawCircle(Vector2 midpoint,int radius, Color3 color)
{
    int x {0};
    int y {-radius};
    int p {-radius};

    while (x < -y)
    {
        if (p>0)
        {
            y+=1;
            p+=2*(x+y)+1;
        }
        else
        {
            p+=2*x+1;
        }

        setPixelOnScreen(midpoint.x+x, midpoint.y+y, color);
        setPixelOnScreen(midpoint.x-x, midpoint.y+y, color);
        setPixelOnScreen(midpoint.x+x, midpoint.y-y, color);
        setPixelOnScreen(midpoint.x-x, midpoint.y-y, color);

        setPixelOnScreen(midpoint.x+y, midpoint.y+x, color);
        setPixelOnScreen(midpoint.x+y, midpoint.y-x, color);
        setPixelOnScreen(midpoint.x-y, midpoint.y+x, color);
        setPixelOnScreen(midpoint.x-y, midpoint.y-x, color);
        x+=1;
    }
}

inline void drawLine(Vector2 vec1, Vector2 vec2, Color3 color)
{
    const double x1 = static_cast<double>(vec1.x);
    const double y1 = static_cast<double>(vec1.y);
    const double dx = static_cast<double>(vec2.x) - x1;
    const double dy = static_cast<double>(vec2.y) - y1;

    const double span = std::max(std::abs(dx), std::abs(dy));

    if (span == 0.0)
    {
        setPixelOnScreen(vec1.x, vec1.y, color);
        return;
    }

    const int steps = static_cast<int>(std::ceil(span));
    const bool xMajor = std::abs(dx) >= std::abs(dy);

    for (int step = 0; step <= steps; ++step)
    {
        const double t = static_cast<double>(step) / steps;
        const double exactX = x1 + dx * t;
        const double exactY = y1 + dy * t;

        if (xMajor)
        {
            const int x = static_cast<int>(std::floor(exactX));
            const int y = static_cast<int>(std::floor(exactY));
            const double fraction = exactY - y;

            setPixelOnScreen(
                x, y,
                getGradient(getPixelColor(x, y), color, 1.0 - fraction));
            setPixelOnScreen(
                x, y + 1,
                getGradient(getPixelColor(x, y + 1), color, fraction));
        }
        else
        {
            const int x = static_cast<int>(std::floor(exactX));
            const int y = static_cast<int>(std::floor(exactY));
            const double fraction = exactX - x;

            setPixelOnScreen(x,y,getGradient(getPixelColor(x, y), color, 1.0 - fraction));
            setPixelOnScreen(x+1,y,getGradient(getPixelColor(x + 1, y), color, fraction));
        }
    }
}

inline void bresenhamLineDraw(int x1, int y1, int x2, int y2, Color3 color)
{
    const int dx = std::abs(x2 - x1);
    const int sx = (x1 < x2) ? 1 : -1;
    const int dy = -std::abs(y2 - y1);
    const int sy = (y1 < y2) ? 1 : -1;
    int err = dx + dy;

    while (true)
    {
        setPixelOnScreen(x1, y1, color);

        if (x1 == x2 && y1 == y2)
            break;

        const int e2 = 2 * err;

        if (e2 >= dy)
        {
            err += dy;
            x1 += sx;
        }
        if (e2 <= dx)
        {
            err += dx;
            y1 += sy;
        }
    }
}

inline void drawBezierCurve(Vector2 pos1, Vector2 pos2, Vector2 anchor, int res)
{
    for(int i{0};i<res;i++)
    {
        double t;
        if(i!=0) t = static_cast<double>(i)/res;
        else t=0;

        Vector2 pixelPos = (1-t)*((1-t)*pos1+(t*anchor))+t*((1-t)*anchor+t*pos2);
        setPixelOnScreen(pixelPos.x,pixelPos.y,Color3(255,255,255));
    }
}

inline void drawRectangle(Vector2 position,int sizeX,int sizeY,Color3 colorIn)
{
    if(position.x+sizeX>widthRenderer || position.y+sizeY>heightRenderer)
    {
        return;
    }
    for (int x=0;x<sizeX;x++)
    {
        for (int y=0;y<sizeY;y++)
        {
            changePixel(position.x+x,position.y+y,colorIn);
        }
    }
}

inline Vector2 cartesianToStandard(Vector2 point)
{
    return {(point.x+1)/2*widthRenderer,
            (1 - (point.y + 1)/2)*heightRenderer};
}

inline Vector2 project(Vector3 point)
{
    return {point.x/point.z,point.y/point.z};
}

inline void renderButtons()
{
    auto buttons = getButtons();
    for(const Button& button : buttons)
    {
        drawRectangle(Vector2(button.x,button.y),button.width,button.height,button.color);
    }
}

inline void rayCast(Camera* camera,const std::vector<Object>& objects)
{
    std::vector<const PolyMesh*> polyMeshes;

    for(size_t i{0};i<objects.size();i++)
    { 
        const PolyMesh* polyMesh = std::get_if<PolyMesh>(&objects[i].attribute);
        if(polyMesh != nullptr)
        {
            polyMeshes.push_back(polyMesh);
        }
    }

    if(polyMeshes.size() == 0)
    {
        printf("No polyMeshes loaded into objectArray, cannot raycast.");
    }

    DepthBuffer depthBuffer = setupDepthBuffer(widthRenderer,heightRenderer);

    for(size_t i{0};i<polyMeshes.size();i++)
    { 
        const PolyMesh* polyMesh = polyMeshes[i];
        for(size_t p{0};p<polyMesh->triangles.size();p++)
        {
            // initial triangle
            const Triangle* triangle = &polyMesh->triangles[p];

            //edges

            Vector3 edge1 = triangle->point1 - triangle->point0;
            Vector3 edge2 = triangle->point2 - triangle->point0;

            // extra

            double weightPreCalc1 = edge2*edge2;
            double weightPreCalc2 = edge1*edge2;
            double weightPreCalc3 = edge1*edge1;

            double denom = weightPreCalc3 * weightPreCalc1 - weightPreCalc2 * weightPreCalc2;
            // it just happened that this used the same calcs as barycentric weights,
            // so i used the precalcs for this calc, mb dude

            if (std::abs(denom) < 1e-12) continue;

            Vector3 normal {
                edge1.y*edge2.z-edge1.z*edge2.y,
                edge1.z*edge2.x-edge1.x*edge2.z,
                edge1.x*edge2.y-edge1.y*edge2.x
            };

            double halfWidthRenderer = widthRenderer/2.0;
            double halfHeightRenderer = heightRenderer/2.0;

            double tPreCalc = normal*(triangle->point0-camera->origin);

            // bounding box

            /*Vector2 projectedCoord1 = Vector2{(triangle->point0.x/triangle->point0.z+1)/2*widthRenderer,(1-(triangle->point0.y/triangle->point0.z+1)/2)*heightRenderer};
            Vector2 projectedCoord2 = Vector2{(triangle->point1.x/triangle->point1.z+1)/2*widthRenderer,(1-(triangle->point1.y/triangle->point1.z+1)/2)*heightRenderer};
            Vector2 projectedCoord3 = Vector2{(triangle->point2.x/triangle->point2.z+1)/2*widthRenderer,(1-(triangle->point2.y/triangle->point2.z+1)/2)*heightRenderer};*/

            Vector2 projectedCoord1 = cartesianToStandard(project(triangle->point0));
            Vector2 projectedCoord2 = cartesianToStandard(project(triangle->point1));
            Vector2 projectedCoord3 = cartesianToStandard(project(triangle->point2));

            int xMin = std::min({projectedCoord1.x,projectedCoord2.x,projectedCoord3.x});
            int xMax = std::floor(std::max({projectedCoord1.x,projectedCoord2.x,projectedCoord3.x}))+1;

            int yMin = std::min({projectedCoord1.y,projectedCoord2.y,projectedCoord3.y});
            int yMax = std::floor(std::max({projectedCoord1.y,projectedCoord2.y,projectedCoord3.y}))+1;

            for(auto x{xMin};x<xMax;x++)
            {
                for(auto y{yMin};y<yMax;y++)
                {
                    Vector3 rayDirection {(static_cast<double>(x) - halfWidthRenderer) / halfHeightRenderer,(halfHeightRenderer - static_cast<double>(y)) / halfHeightRenderer,camera->direction.z};                        
                    double rayDenom = normal * rayDirection;
                    if (std::abs(rayDenom) < 1e-12) continue;

                    double t = tPreCalc/rayDenom;

                    if(t > depthBuffer.memory[convertCoordsFrameBuffer(x,y)])
                    {
                        continue;
                    }

                    depthBuffer.memory[convertCoordsFrameBuffer(x,y)] = t;

                    if(t<0) continue;

                    Vector3 q = (camera->origin + (t*rayDirection)) - triangle->point0;

                    double weightMidCalc1 = q * edge1;
                    double weightMidCalc2 = q * edge2;

                    double w1 = (weightPreCalc1 * weightMidCalc1 - weightPreCalc2 * weightMidCalc2) / denom;
                    double w2 = (weightPreCalc3 * weightMidCalc2 - weightPreCalc2 * weightMidCalc1) / denom;
                    double w3 = 1.0 - w1 - w2;

                    if(w1<0||w3<0||w2<0)
                    {
                        continue;
                    }

                    if (!std::isfinite(w1) || !std::isfinite(w2) || !std::isfinite(w3))
                    {
                        OUTPUT_ERROR("Raycast may be inaccurate or incomplete due to the barycentric-coordinates calculation failing. (hint: returned NaN on a value)");
                        continue;
                    }

                    // try to get correct lighting here with another ray

                    // set the actual pixel in framebuffer

                    changePixel(x,y,triangle->color);
                }
            }
        }
    }
}

inline void renderloop()
{
    renderButtons();

    Camera testCamera = Camera(Vector3(0,0,0),Vector3(0,0,1));
    rayCast(&testCamera,ObjectArray);

    std::cout << "Renderloop finished normally" << std::endl;
}