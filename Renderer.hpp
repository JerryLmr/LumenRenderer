//
// Created by goksu on 2/25/20.
//
#include "Scene.hpp"

#pragma once
#include "LightField.hpp"
struct hit_payload
{
    float tNear;
    uint32_t index;
    Vector2f uv;
    Object* hit_obj;
};

class Renderer
{
public:
    LightField Render(const Scene& scene);

private:
};
