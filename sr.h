#pragma once
#include <vector>
#include <string>
#include <cstdint>
#include <cstdarg>

// ============================================================
//  types.h —— 基础类型
// ============================================================

struct Vec2 { float x = 0, y = 0; };
struct Vec3 { float x = 0, y = 0, z = 0; };
struct Vec4 { float x = 0, y = 0, z = 0, w = 1; };
struct Mat4 { float m[4][4] = {}; };   // 列主序 m[col][row]
struct Rect { int x = 0, y = 0, w = 0, h = 0; };

struct Vertex {
    // model space 输入
    Vec3 position;
    Vec3 normal{0, 0, 1};
    Vec2 uv;
    Vec4 color{1, 1, 1, 1};

    // 顶点阶段（A）派生
    Vec4 clipPos;
    Vec3 worldPos;
    Vec3 worldNormal;
    float invW = 1.0f;     // 1 / clipPos.w
};

struct Mesh {
    std::vector<Vertex> vertices;   // 无索引顶点流
};

struct FragmentInput {
    Vec2 uv;
    Vec2 screenUV;         // [0,1] 归一化屏幕坐标，左上原点（B 填：sx/W, sy/H）
    Vec3 worldPos;         // 透视校正后的世界坐标
    Vec3 worldNormal;      // 透视校正后的世界法线（已归一化）
    Vec3 viewDir;          // 从片元指向相机：normalize(eye - worldPos)
    Vec4 color;
    float depth = 0;       // 已映射到 [0,1]
};

// ============================================================
//  math.h —— 向量 / 矩阵 / 投影
// ============================================================

Vec3 operator+(Vec3 a, Vec3 b);
Vec3 operator-(Vec3 a, Vec3 b);
Vec3 operator*(Vec3 a, float s);
float dot(Vec3 a, Vec3 b);
Vec3  cross(Vec3 a, Vec3 b);
Vec3  normalize(Vec3 v);       // 零向量返回 (0,0,1)
float length(Vec3 v);

Mat4 identity();
Vec4 mat4MulVec4(const Mat4& M, const Vec4& v);   // 按 M * v
Mat4 mat4MulMat4(const Mat4& A, const Mat4& B);
Mat4 transpose(const Mat4& M);
Mat4 inverse(const Mat4& M);   // 奇异返回 identity 并告警

Mat4 lookAt(Vec3 eye, Vec3 center, Vec3 up);
Mat4 perspective(float fovyRad, float aspect, float nearZ, float farZ);
Mat4 ortho(float l, float r, float b, float t, float nearZ, float farZ);

Mat4 normalMatrix(const Mat4& model);   // transpose(inverse(model))

// ============================================================
//  texture.h —— 纹理
// ============================================================

class Texture2D {
public:
    enum Wrap   { REPEAT, CLAMP_TO_EDGE };
    enum Filter { NEAREST, BILINEAR };

    Texture2D();
    Texture2D(int w, int h, std::vector<Vec4> pixels);  // 行主序，第 0 行顶部

    // uv(0,0)=左上；像素映射 px = u*w-0.5, py = v*h-0.5；
    // 越界先 wrap；BILINEAR 四邻也先 wrap 再取
    Vec4 sample(Vec2 uv, Wrap w = REPEAT, Filter f = BILINEAR) const;

    int width()  const;
    int height() const;

private:
    int width_ = 0;
    int height_ = 0;
    std::vector<Vec4> pixels_;
};

// ============================================================
//  uniforms.h —— Uniforms / PipelineState
// ============================================================

struct FrameBuffer;   // 前置声明

struct Light {
    Vec3 position;
    Vec3 color{1, 1, 1};
    float intensity = 1.0f;
};

struct Material {
    Vec4 ambient{0.1f, 0.1f, 0.1f, 1};
    Vec4 diffuse{0.8f, 0.8f, 0.8f, 1};
    Vec4 specular{0.5f, 0.5f, 0.5f, 1};
    float shininess = 32.0f;
    int textureId    = -1;   // textures 下标，-1 无
    int shadowMapId  = -1;   // shadowMaps 下标，-1 无
    int mirrorTexId  = -1;   // 实验3 镜面纹理 id，-1 无
    float reflectivity = 0.0f;   // 实验3镜面混合比例：out = lit*(1-refl) + mirror*refl
};

struct Uniforms {
    Mat4 model, view, proj, normalMat;
    Vec3 eye;
    std::vector<Light> lights;
    Material material;
    std::vector<Texture2D> textures;
    std::vector<FrameBuffer*> shadowMaps;

    Mat4  lightSpace;           // world -> light clip（A 在 shadow pass 前设）
    float shadowBias = 0.002f;
    Vec2  mirrorTexSize{0, 0};
    int   debugMode = 0;        // 见 DebugMode

    bool depthOnly = false;     // shadow pass：片元着色器直接返回白，只走深度
};

enum DepthFunc   { LESS, LEQUAL, ALWAYS };
enum BlendFactor { ZERO, ONE, SRC_ALPHA, ONE_MINUS_SRC_ALPHA };
enum CullMode    { CULL_NONE, CULL_BACK, CULL_FRONT };

struct PipelineState {
    bool depthTest = true;
    DepthFunc depthFunc = LESS;
    bool scissorTest = false;
    Rect scissor{0, 0, 0, 0};
    bool blendEnable = false;
    BlendFactor srcFactor = SRC_ALPHA;
    BlendFactor dstFactor = ONE_MINUS_SRC_ALPHA;
    CullMode cull = CULL_BACK;
    bool clipEnable = true;     // 实验1 对照开关

    bool stencilTest = false;
    uint8_t stencilRef = 0;
};

// ============================================================
//  framebuffer.h —— 帧缓冲
// ============================================================

struct FrameBuffer {
    int width = 0, height = 0;
    std::vector<Vec4>    color;    // RGBA float [0,1]
    std::vector<float>   depth;    // 初值 +inf
    std::vector<uint8_t> stencil;

    void resize(int w, int h);
    void clear(Vec4 c, float d = 1e9f, uint8_t s = 0);
};

// ============================================================
//  clip.h —— Sutherland-Hodgman 裁剪
// ============================================================

// 6 平面 x=±w,y=±w,z=±w；clip 空间线性插值 t = d0/(d0-d1)；
// 对 position/worldPos/normal/uv/color 全部插值；退化输入返回空。
std::vector<Vertex> clipTriangle(const Vertex& a, const Vertex& b, const Vertex& c);
std::vector<Vertex> clipLine(const Vertex& a, const Vertex& b);

// ============================================================
//  raster.h —— 光栅化
// ============================================================

struct ScreenVertex {
    float sx = 0, sy = 0, sz = 0;   // sx/sy 浮点像素坐标，左上原点；sz ∈ [0,1]
    float invW = 1.0f;
    Vec3 worldPos, worldNormal;
    Vec2 uv;
    Vec4 color;
};

void rasterizeTriangle(const ScreenVertex& v0, const ScreenVertex& v1,
                       const ScreenVertex& v2,
                       FrameBuffer& fb, const Uniforms& u, const PipelineState& s);

void rasterizeLine(const ScreenVertex& a, const ScreenVertex& b,
                   FrameBuffer& fb, const Uniforms& u, const PipelineState& s);

void rasterizePoint(const ScreenVertex& v,
                    FrameBuffer& fb, const Uniforms& u, const PipelineState& s);

// ============================================================
//  vertex_stage.h —— 顶点阶段 / 视口
// ============================================================

void runVertexShader(Vertex& v, const Uniforms& u);
Vec3 perspectiveDivide(const Vec4& clip);                    // w≈0 返回 {0,0,0}
void viewportTransform(Vec3& ndc, int fbW, int fbH, int vx = 0, int vy = 0);

// ============================================================
//  fragment_shader.h —— 片元着色器
// ============================================================

Vec4 fragmentShader(const FragmentInput& in, const Uniforms& u);

// ============================================================
//  fragment_ops.h —— 片元测试 / 混合
// ============================================================

void perFragmentOperations(int x, int y, const Vec4& color, float depth,
                           FrameBuffer& fb, const PipelineState& s);

// ============================================================
//  output.h —— 图片导出
// ============================================================

void savePPM(const FrameBuffer& fb, const std::string& path);
void saveBMP(const FrameBuffer& fb, const std::string& path);

// ============================================================
//  debug.h —— 调试工具
// ============================================================

enum DebugMode {
    NONE = 0,
    CLIP_POINT  = 1,   // 实验1：裁剪交点打点
    UV_AS_COLOR = 2,   // 实验1：片元直接输出 uv 当颜色
    SHADOW_DBG  = 3,   // 实验2：打印 d_frag/d_shadow/bias + 染色
    MIRROR_TEX  = 4    // 实验3：导出 mirrorTex
};

void debugSetMode(int mode);
void debugMarkPixel(FrameBuffer& fb, int x, int y, Vec4 color, int radius = 3);
void debugMarkClipPoint(FrameBuffer& fb, const Vec4& clipPos,
                        int fbW, int fbH, Vec4 color);
void debugSaveTexture(const FrameBuffer& tex, const std::string& path);
void debugSaveDepthAsGray(const FrameBuffer& fb, const std::string& path);
void debugPrintf(int mode, const char* fmt, ...);

// ============================================================
//  camera.h —— 相机 / 交互
// ============================================================

struct Camera {
    Vec3 eye{0, 0, 5};
    Vec3 worldUp{0, 1, 0};
    float yaw = 0, pitch = 0;   // 弧度，pitch ∈ (-89°, 89°)
    float moveSpeed = 3.0f;

    Vec3 forward() const;
    Vec3 right()   const;
    Vec3 up()      const;
    Mat4 view()    const;

    // W/S 前后、A/D 左右、Q/E 上下；dt 秒
    void move(float dt, bool w, bool s, bool a, bool d, bool q, bool e);
    void setPose(Vec3 eye, float yawRad, float pitchRad);
};

// ============================================================
//  pipeline.h —— 多 pass 渲染入口
// ============================================================

struct DrawParams {
    bool useViewOverride = false;
    Mat4 viewOverride;      // 镜像相机 view
    bool depthOnly = false; // shadow pass：只写深度
};

// 串联：顶点 → 裁剪 → 透视除法 → 视口 → 光栅 → 片元 → 片元测试
// 清屏由调用方负责
void drawMesh(const Mesh& mesh, const Uniforms& u,
              FrameBuffer& fb, const PipelineState& s,
              const DrawParams& dp = {});