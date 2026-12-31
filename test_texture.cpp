#include "sr/texture.h"
#include <cassert>
#include <cmath>
#include <vector>

static bool nearf(float a, float b)
{
	return std::fabs(a - b) < 1e-4f;
}

int main()
{
	Vec4 tl{ 0.0f, 0.0f, 0.0f, 1.0f };
	Vec4 tr{ 1.0f, 0.0f, 0.0f, 1.0f };
	Vec4 bl{ 0.0f, 1.0f, 0.0f, 1.0f };
	Vec4 br{ 1.0f, 1.0f, 0.0f, 1.0f };

	// 行主序：第 0 行顶部
	Texture2D tex(2, 2, std::vector<Vec4>{tl, tr, bl, br});

	assert(tex.width() == 2);
	assert(tex.height() == 2);

	// NEAREST + CLAMP：左上角
	Vec4 c = tex.sample(
		Vec2{ 0.0f, 0.0f },
		Texture2D::CLAMP_TO_EDGE,
		Texture2D::NEAREST
	);
	assert(nearf(c.x, 0.0f) && nearf(c.y, 0.0f));

	// NEAREST + CLAMP：右下角
	c = tex.sample(
		Vec2{ 1.0f, 1.0f },
		Texture2D::CLAMP_TO_EDGE,
		Texture2D::NEAREST
	);
	assert(nearf(c.x, 1.0f) && nearf(c.y, 1.0f));

	// NEAREST + REPEAT：uv(1,1) 回到左上角
	c = tex.sample(
		Vec2{ 1.0f, 1.0f },
		Texture2D::REPEAT,
		Texture2D::NEAREST
	);
	assert(nearf(c.x, 0.0f) && nearf(c.y, 0.0f));

	// 像素中心对齐：uv(0.25,0.25) 应取左上
	c = tex.sample(
		Vec2{ 0.25f, 0.25f },
		Texture2D::CLAMP_TO_EDGE,
		Texture2D::NEAREST
	);
	assert(nearf(c.x, 0.0f) && nearf(c.y, 0.0f));

	// 像素中心对齐：uv(0.75,0.75) 应取右下
	c = tex.sample(
		Vec2{ 0.75f, 0.75f },
		Texture2D::CLAMP_TO_EDGE,
		Texture2D::NEAREST
	);
	assert(nearf(c.x, 1.0f) && nearf(c.y, 1.0f));

	// BILINEAR + CLAMP：中心平均四像素 -> (0.5,0.5)
	c = tex.sample(
		Vec2{ 0.5f, 0.5f },
		Texture2D::CLAMP_TO_EDGE,
		Texture2D::BILINEAR
	);
	assert(nearf(c.x, 0.5f) && nearf(c.y, 0.5f));

	// BILINEAR + CLAMP：uv(0,0) 四邻都 clamp 到左上
	c = tex.sample(
		Vec2{ 0.0f, 0.0f },
		Texture2D::CLAMP_TO_EDGE,
		Texture2D::BILINEAR
	);
	assert(nearf(c.x, 0.0f) && nearf(c.y, 0.0f));

	// BILINEAR + REPEAT：uv(0,0) 四邻 wrap，得到 (0.5,0.5,0)
	c = tex.sample(
		Vec2{ 0.0f, 0.0f },
		Texture2D::REPEAT,
		Texture2D::BILINEAR
	);
	assert(nearf(c.x, 0.5f) && nearf(c.y, 0.5f));

	// 越界 + CLAMP：(-1,2) => (0,1) 左下
	c = tex.sample(
		Vec2{ -1.0f, 2.0f },
		Texture2D::CLAMP_TO_EDGE,
		Texture2D::NEAREST
	);
	assert(nearf(c.x, 0.0f) && nearf(c.y, 1.0f));

	// 空纹理不崩，返回白色
	Texture2D empty;
	c = empty.sample(Vec2{ 0.3f, 0.7f });
	assert(nearf(c.x, 1.0f) && nearf(c.y, 1.0f) &&
		nearf(c.z, 1.0f) && nearf(c.w, 1.0f));

	return 0;
}