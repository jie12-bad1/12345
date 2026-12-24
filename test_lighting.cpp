#include "sr/debug.h"
#include "sr/fragment_shader.h"
#include "sr/uniforms.h"
#include "sr/framebuffer.h"
#include "sr/texture.h"

#include <cassert>
#include <cmath>
#include <vector>

static bool nearf(float a, float b)
{
	return std::fabs(a - b) < 1e-4f;
}

static Mat4 identityLocal()
{
	Mat4 m{};
	m.m[0][0] = 1.0f;
	m.m[1][1] = 1.0f;
	m.m[2][2] = 1.0f;
	m.m[3][3] = 1.0f;
	return m;
}

static Uniforms makeUniforms()
{
	Uniforms u{};
	u.eye = Vec3{ 0.0f, 0.0f, 2.0f };

	u.material.ambient = Vec4{ 0.0f, 0.0f, 0.0f, 1.0f };
	u.material.diffuse = Vec4{ 1.0f, 1.0f, 1.0f, 1.0f };
	u.material.specular = Vec4{ 0.0f, 0.0f, 0.0f, 1.0f };
	u.material.shininess = 1.0f;

	u.material.textureId = -1;
	u.material.shadowMapId = -1;
	u.material.mirrorTexId = -1;

	u.shadowBias = 0.0f;
	u.debugMode = NONE;

	return u;
}

static FragmentInput makeInput()
{
	FragmentInput in{};
	in.uv = Vec2{ 0.0f, 0.0f };
	in.screenUV = Vec2{ 0.5f, 0.5f };
	in.worldPos = Vec3{ 0.0f, 0.0f, 0.0f };
	in.worldNormal = Vec3{ 0.0f, 0.0f, 1.0f };
	in.viewDir = Vec3{ 0.0f, 0.0f, 1.0f };
	in.color = Vec4{ 1.0f, 1.0f, 1.0f, 1.0f };
	in.depth = 0.5f;
	return in;
}

int main()
{
	// 1) 正面光：diffuse=1，法线/光线同向
	{
		Uniforms u = makeUniforms();
		Light l;
		l.position = Vec3{ 0.0f, 0.0f, 1.0f };
		l.color = Vec3{ 1.0f, 1.0f, 1.0f };
		l.intensity = 1.0f;
		u.lights.push_back(l);

		FragmentInput in = makeInput();
		Vec4 out = fragmentShader(in, u);

		assert(nearf(out.x, 1.0f));
		assert(nearf(out.y, 1.0f));
		assert(nearf(out.z, 1.0f));
		assert(nearf(out.w, 1.0f));
	}

	// 2) 背面光：ndl=0，直接光为 0
	{
		Uniforms u = makeUniforms();
		Light l;
		l.position = Vec3{ 0.0f, 0.0f, -1.0f };
		l.color = Vec3{ 1.0f, 1.0f, 1.0f };
		l.intensity = 1.0f;
		u.lights.push_back(l);

		FragmentInput in = makeInput();
		Vec4 out = fragmentShader(in, u);

		assert(nearf(out.x, 0.0f));
		assert(nearf(out.y, 0.0f));
		assert(nearf(out.z, 0.0f));
	}

	// 3) 纯高光：diffuse=0，specular=1，H 与 N 同向
	{
		Uniforms u = makeUniforms();
		u.material.diffuse = Vec4{ 0.0f, 0.0f, 0.0f, 1.0f };
		u.material.specular = Vec4{ 1.0f, 1.0f, 1.0f, 1.0f };
		u.material.shininess = 2.0f;

		Light l;
		l.position = Vec3{ 0.0f, 0.0f, 1.0f };
		l.color = Vec3{ 1.0f, 1.0f, 1.0f };
		l.intensity = 1.0f;
		u.lights.push_back(l);

		FragmentInput in = makeInput();
		Vec4 out = fragmentShader(in, u);

		assert(nearf(out.x, 1.0f));
		assert(nearf(out.y, 1.0f));
		assert(nearf(out.z, 1.0f));
	}

	// 4) 阴影：lightSpace=I，worldPos=0 -> d_frag=0.5, shadowUV=(0.5,0.5)
	//    shadow depth=0.4, bias=0 -> 0.5 > 0.4 => 遮挡，直接光为 0
	{
		Uniforms u = makeUniforms();
		u.lightSpace = identityLocal();

		FrameBuffer shadowMap;
		shadowMap.width = 1;
		shadowMap.height = 1;
		shadowMap.depth = std::vector<float>{ 0.4f };

		u.shadowMaps.push_back(&shadowMap);
		u.material.shadowMapId = 0;

		Light l;
		l.position = Vec3{ 0.0f, 0.0f, 1.0f };
		l.color = Vec3{ 1.0f, 1.0f, 1.0f };
		l.intensity = 1.0f;
		u.lights.push_back(l);

		FragmentInput in = makeInput();
		Vec4 out = fragmentShader(in, u);

		assert(nearf(out.x, 0.0f));
		assert(nearf(out.y, 0.0f));
		assert(nearf(out.z, 0.0f));
	}

	// 5) 阴影：shadow depth=0.6 -> 0.5 > 0.6 为假 => 不遮挡，直接光恢复
	{
		Uniforms u = makeUniforms();
		u.lightSpace = identityLocal();

		FrameBuffer shadowMap;
		shadowMap.width = 1;
		shadowMap.height = 1;
		shadowMap.depth = std::vector<float>{ 0.6f };

		u.shadowMaps.push_back(&shadowMap);
		u.material.shadowMapId = 0;

		Light l;
		l.position = Vec3{ 0.0f, 0.0f, 1.0f };
		l.color = Vec3{ 1.0f, 1.0f, 1.0f };
		l.intensity = 1.0f;
		u.lights.push_back(l);

		FragmentInput in = makeInput();
		Vec4 out = fragmentShader(in, u);

		assert(nearf(out.x, 1.0f));
		assert(nearf(out.y, 1.0f));
		assert(nearf(out.z, 1.0f));
	}

	// 6) 实验3：mirrorTex 按 screenUV 直接采，CLAMP_TO_EDGE + BILINEAR
	//    mirror 红纹理，screenUV(0,0) -> 左上红，基础色为 0，输出红
	{
		Uniforms u = makeUniforms();
		u.material.ambient = Vec4{ 0.0f, 0.0f, 0.0f, 1.0f };
		u.material.diffuse = Vec4{ 0.0f, 0.0f, 0.0f, 1.0f };
		u.material.specular = Vec4{ 0.0f, 0.0f, 0.0f, 1.0f };

		Texture2D mirrorTex(
			1, 1,
			std::vector<Vec4>{Vec4{ 1.0f, 0.0f, 0.0f, 1.0f }}
		);
		u.textures.push_back(mirrorTex);
		u.material.mirrorTexId = 0;

		FragmentInput in = makeInput();
		in.screenUV = Vec2{ 0.0f, 0.0f };

		Vec4 out = fragmentShader(in, u);

		assert(nearf(out.x, 1.0f));
		assert(nearf(out.y, 0.0f));
		assert(nearf(out.z, 0.0f));
		assert(nearf(out.w, 1.0f));
	}

	// 7) 调试模式：UV_AS_COLOR
	{
		Uniforms u = makeUniforms();
		u.debugMode = UV_AS_COLOR;

		FragmentInput in = makeInput();
		in.uv = Vec2{ 0.25f, 0.75f };

		Vec4 out = fragmentShader(in, u);
		assert(nearf(out.x, 0.25f));
		assert(nearf(out.y, 0.75f));
		assert(nearf(out.z, 0.0f));
		assert(nearf(out.w, 1.0f));
	}

	return 0;
}