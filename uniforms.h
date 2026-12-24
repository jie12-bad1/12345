#pragma once
#pragma once
#include <vector>
#include "types.h"
#include "texture.h"

struct FrameBuffer;

struct Light {
    Vec3 position;
    Vec3 color{ 1, 1, 1 };
    float intensity = 1.0f;
};

struct Material {
    Vec4 ambient{ 0.1f, 0.1f, 0.1f, 1 };
    Vec4 diffuse{ 0.8f, 0.8f, 0.8f, 1 };
    Vec4 specular{ 0.5f, 0.5f, 0.5f, 1 };
    float shininess = 32.0f;
    int textureId = -1;
    int shadowMapId = -1;
    int mirrorTexId = -1;
};

struct Uniforms {
    Mat4 model, view, proj, normalMat;
    Vec3 eye;
    std::vector<Light> lights;
    Material material;
    std::vector<Texture2D> textures;
    std::vector<FrameBuffer*> shadowMaps;

    Mat4  lightSpace;
    float shadowBias = 0.002f;
    Vec2  mirrorTexSize{ 0, 0 };
    int   debugMode = 0;
};

enum DepthFunc { LESS, LEQUAL, ALWAYS };
enum BlendFactor { ZERO, ONE, SRC_ALPHA, ONE_MINUS_SRC_ALPHA };
enum CullMode { CULL_NONE, CULL_BACK, CULL_FRONT };

struct PipelineState {
    bool depthTest = true;
    DepthFunc depthFunc = LESS;
    bool scissorTest = false;
    Rect scissor{ 0, 0, 0, 0 };
    bool blendEnable = false;
    BlendFactor srcFactor = SRC_ALPHA;
    BlendFactor dstFactor = ONE_MINUS_SRC_ALPHA;
    CullMode cull = CULL_BACK;
    bool clipEnable = true;
};