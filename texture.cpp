#include "sr/texture.h"
#include <cmath>
#include <algorithm>
#include <utility>

namespace {

	float clampf(float v, float lo, float hi)
	{
		if (v < lo) return lo;
		if (v > hi) return hi;
		return v;
	}

	int clampi(int v, int lo, int hi)
	{
		if (v < lo) return lo;
		if (v > hi) return hi;
		return v;
	}

	float wrapCoord(float t, Texture2D::Wrap wrapMode)
	{
		if (wrapMode == Texture2D::CLAMP_TO_EDGE) {
			return clampf(t, 0.0f, 1.0f);
		}
		// REPEAT: u - floor(u)
		return t - std::floor(t);
	}

	int wrapIndex(int i, int n, Texture2D::Wrap wrapMode)
	{
		if (n <= 0) return 0;

		if (wrapMode == Texture2D::CLAMP_TO_EDGE) {
			return clampi(i, 0, n - 1);
		}

		int r = i % n;
		if (r < 0) r += n;
		return r;
	}

	Vec4 lerp4(const Vec4& a, const Vec4& b, float t)
	{
		return Vec4{
			a.x + (b.x - a.x) * t,
			a.y + (b.y - a.y) * t,
			a.z + (b.z - a.z) * t,
			a.w + (b.w - a.w) * t
		};
	}

} // namespace

Texture2D::Texture2D()
	: width_(0), height_(0)
{
}

Texture2D::Texture2D(int w, int h, std::vector<Vec4> pixels)
	: width_(w), height_(h), pixels_(std::move(pixels))
{
	// 非法尺寸或数据长度不匹配时退化为空纹理，sample 返回白色，不越界。
	if (width_ <= 0 || height_ <= 0 ||
		pixels_.size() != static_cast<size_t>(width_) * static_cast<size_t>(height_)) {
		width_ = 0;
		height_ = 0;
		pixels_.clear();
	}
}

int Texture2D::width() const
{
	return width_;
}

int Texture2D::height() const
{
	return height_;
}

Vec4 Texture2D::sample(Vec2 uv, Wrap wrapMode, Filter filter) const
{
	if (width_ <= 0 || height_ <= 0 || pixels_.empty()) {
		return Vec4{ 1.0f, 1.0f, 1.0f, 1.0f };
	}

	// 约定：越界先 wrap
	float u = wrapCoord(uv.x, wrapMode);
	float v = wrapCoord(uv.y, wrapMode);

	if (filter == Filter::NEAREST) {
		// 像素映射 px = u*w - 0.5, py = v*h - 0.5
		// 最近像素中心 -> floor(px + 0.5) = floor(u*w)
		int ix = static_cast<int>(std::floor(u * static_cast<float>(width_)));
		int iy = static_cast<int>(std::floor(v * static_cast<float>(height_)));

		ix = wrapIndex(ix, width_, wrapMode);
		iy = wrapIndex(iy, height_, wrapMode);

		return pixels_[static_cast<size_t>(iy) * static_cast<size_t>(width_) + static_cast<size_t>(ix)];
	}

	// BILINEAR：像素中心对齐
	float px = u * static_cast<float>(width_) - 0.5f;
	float py = v * static_cast<float>(height_) - 0.5f;

	int x0 = static_cast<int>(std::floor(px));
	int y0 = static_cast<int>(std::floor(py));
	int x1 = x0 + 1;
	int y1 = y0 + 1;

	float fx = px - static_cast<float>(x0);
	float fy = py - static_cast<float>(y0);

	auto fetch = [&](int x, int y) -> Vec4 {
		x = wrapIndex(x, width_, wrapMode);
		y = wrapIndex(y, height_, wrapMode);
		return pixels_[static_cast<size_t>(y) * static_cast<size_t>(width_) + static_cast<size_t>(x)];
	};

	Vec4 c00 = fetch(x0, y0);
	Vec4 c10 = fetch(x1, y0);
	Vec4 c01 = fetch(x0, y1);
	Vec4 c11 = fetch(x1, y1);

	Vec4 top = lerp4(c00, c10, fx);
	Vec4 bot = lerp4(c01, c11, fx);
	return lerp4(top, bot, fy);
}