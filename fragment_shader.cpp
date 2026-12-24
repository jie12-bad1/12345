#include "sr/fragment_shader.h"
#include "sr/uniforms.h"
#include "sr/texture.h"
#include "sr/framebuffer.h"
#include "sr/debug.h"

#include <cmath>
#include <algorithm>

namespace {

	int clampi(int v, int lo, int hi)
	{
		if (v < lo) return lo;
		if (v > hi) return hi;
		return v;
	}

	Vec3 vadd(const Vec3& a, const Vec3& b)
	{
		return Vec3{ a.x + b.x, a.y + b.y, a.z + b.z };
	}

	Vec3 vsub(const Vec3& a, const Vec3& b)
	{
		return Vec3{ a.x - b.x, a.y - b.y, a.z - b.z };
	}

	Vec3 vscale(const Vec3& a, float s)
	{
		return Vec3{ a.x * s, a.y * s, a.z * s };
	}

	float vdot(const Vec3& a, const Vec3& b)
	{
		return a.x * b.x + a.y * b.y + a.z * b.z;
	}

	Vec3 vnorm(const Vec3& a)
	{
		float len2 = vdot(a, a);
		if (len2 < 1e-12f) {
			// 约定：normalize(0) = (0,0,1)
			return Vec3{ 0.0f, 0.0f, 1.0f };
		}
		float inv = 1.0f / std::sqrt(len2);
		return Vec3{ a.x * inv, a.y * inv, a.z * inv };
	}

	Vec4 vmul4(const Vec4& a, const Vec4& b)
	{
		return Vec4{
			a.x * b.x,
			a.y * b.y,
			a.z * b.z,
			a.w * b.w
		};
	}

	float clamp01(float v)
	{
		if (v < 0.0f) return 0.0f;
		if (v > 1.0f) return 1.0f;
		return v;
	}

	// 列主序 m[col][row]，按 M * v
	Vec4 mat4MulVec4Local(const Mat4& M, const Vec4& v)
	{
		return Vec4{
			M.m[0][0] * v.x + M.m[1][0] * v.y + M.m[2][0] * v.z + M.m[3][0] * v.w,
			M.m[0][1] * v.x + M.m[1][1] * v.y + M.m[2][1] * v.z + M.m[3][1] * v.w,
			M.m[0][2] * v.x + M.m[1][2] * v.y + M.m[2][2] * v.z + M.m[3][2] * v.w,
			M.m[0][3] * v.x + M.m[1][3] * v.y + M.m[2][3] * v.z + M.m[3][3] * v.w
		};
	}

	struct ShadowInfo {
		float vis = 1.0f;
		float dFrag = 0.0f;
		float dShadow = 0.0f;
		bool valid = false;
		bool inShadow = false;
	};

	ShadowInfo computeShadow(const FragmentInput& in, const Uniforms& u)
	{
		ShadowInfo si;

		int id = u.material.shadowMapId;
		if (id < 0 || id >= static_cast<int>(u.shadowMaps.size())) {
			return si;
		}

		FrameBuffer* sm = u.shadowMaps[static_cast<size_t>(id)];
		if (sm == nullptr || sm->width <= 0 || sm->height <= 0 || sm->depth.empty()) {
			return si;
		}

		Vec4 lp = mat4MulVec4Local(
			u.lightSpace,
			Vec4{ in.worldPos.x, in.worldPos.y, in.worldPos.z, 1.0f }
		);

		if (std::fabs(lp.w) < 1e-6f) {
			return si;
		}

		float ndcX = lp.x / lp.w;
		float ndcY = lp.y / lp.w;
		float ndcZ = lp.z / lp.w;

		// 深度缓冲存 [0,1]
		float dFrag = ndcZ * 0.5f + 0.5f;

		// 约定：shadowUV = (ndcX*0.5+0.5, 1 - (ndcY*0.5+0.5))
		float su = ndcX * 0.5f + 0.5f;
		float sv = 1.0f - (ndcY * 0.5f + 0.5f);

		si.dFrag = dFrag;

		// 不在阴影图覆盖范围 / 深度不在 [0,1]：视为无遮挡
		if (su < 0.0f || su > 1.0f ||
			sv < 0.0f || sv > 1.0f ||
			dFrag < 0.0f || dFrag > 1.0f) {
			return si;
		}

		int sx = static_cast<int>(su * static_cast<float>(sm->width));
		int sy = static_cast<int>(sv * static_cast<float>(sm->height));

		sx = clampi(sx, 0, sm->width - 1);
		sy = clampi(sy, 0, sm->height - 1);

		size_t idx = static_cast<size_t>(sy) * static_cast<size_t>(sm->width) + static_cast<size_t>(sx);
		if (idx >= sm->depth.size()) {
			return si;
		}

		float dShadow = sm->depth[idx];
		si.dShadow = dShadow;
		si.valid = true;

		// 约定：inShadow = d_frag > d_shadow + shadowBias
		si.inShadow = dFrag > dShadow + u.shadowBias;
		si.vis = si.inShadow ? 0.0f : 1.0f;

		return si;
	}

} // namespace

Vec4 fragmentShader(const FragmentInput& in, const Uniforms& u)
{
	// 实验1 调试：直接输出 uv 当颜色
	if (u.debugMode == UV_AS_COLOR) {
		return Vec4{
			clamp01(in.uv.x),
			clamp01(in.uv.y),
			0.0f,
			1.0f
		};
	}

	ShadowInfo shadow = computeShadow(in, u);

	// 实验2 调试：阴影染色
	// 红=遮挡，绿=可达，蓝=无有效阴影图/越界
	if (u.debugMode == SHADOW_DBG) {
		if (!shadow.valid) {
			return Vec4{ 0.0f, 0.0f, 1.0f, 1.0f };
		}
		return shadow.inShadow
			? Vec4{ 1.0f, 0.0f, 0.0f, 1.0f }
		: Vec4{ 0.0f, 1.0f, 0.0f, 1.0f };
	}

	// 1. 基础色：纹理 × 材质 diffuse × 顶点色
	Vec4 texColor{ 1.0f, 1.0f, 1.0f, 1.0f };

	int texId = u.material.textureId;
	if (texId >= 0 && texId < static_cast<int>(u.textures.size())) {
		texColor = u.textures[static_cast<size_t>(texId)].sample(in.uv);
	}

	Vec4 base = vmul4(texColor, u.material.diffuse);
	base = vmul4(base, in.color);

	Vec3 N = vnorm(in.worldNormal);

	// 约定 viewDir = normalize(eye - worldPos)，从片元指向相机
	Vec3 V = vnorm(vsub(u.eye, in.worldPos));

	// 2. 环境光
	Vec3 outRgb{
		u.material.ambient.x * base.x,
		u.material.ambient.y * base.y,
		u.material.ambient.z * base.z
	};

	float shininess = std::max(1.0f, u.material.shininess);
	float vis = shadow.vis;

	// 3. 多光源 Blinn-Phong 直接光
	for (const Light& light : u.lights) {
		Vec3 L = vnorm(vsub(light.position, in.worldPos));
		float ndl = std::max(0.0f, vdot(N, L));

		Vec3 H = vnorm(vadd(L, V));
		float ndh = std::max(0.0f, vdot(N, H));

		float spec = 0.0f;
		if (ndl > 0.0f) {
			spec = std::pow(ndh, shininess);
		}

		float lr = light.color.x * light.intensity;
		float lg = light.color.y * light.intensity;
		float lb = light.color.z * light.intensity;

		outRgb.x += (base.x * ndl + u.material.specular.x * spec) * lr * vis;
		outRgb.y += (base.y * ndl + u.material.specular.y * spec) * lg * vis;
		outRgb.z += (base.z * ndl + u.material.specular.z * spec) * lb * vis;
	}

	// 4. 实验3：一次镜面反射
	// 约定：mirrorTex 按 FragmentInput.screenUV 直接采，
	// CLAMP_TO_EDGE + BILINEAR，不做 ray trace。
	if (u.material.mirrorTexId >= 0 &&
		u.material.mirrorTexId < static_cast<int>(u.textures.size())) {
		Vec4 mir = u.textures[static_cast<size_t>(u.material.mirrorTexId)].sample(
			in.screenUV,
			Texture2D::CLAMP_TO_EDGE,
			Texture2D::BILINEAR
		);

		// 一次间接光贡献直接叠加；alpha 不参与预乘
		outRgb.x += mir.x;
		outRgb.y += mir.y;
		outRgb.z += mir.z;
	}

	// 颜色全 float [0,1] 线性空间，最终 clamp；alpha 非预乘，保留基础 alpha
	return Vec4{
		clamp01(outRgb.x),
		clamp01(outRgb.y),
		clamp01(outRgb.z),
		clamp01(base.w)
	};
}