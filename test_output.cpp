#include "sr/framebuffer.h"
#include "sr/fragment_ops.h"
#include "sr/output.h"
#include "sr/uniforms.h"

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>
namespace {

    bool fileExists(const std::string& p) {
        std::ifstream f(p, std::ios::binary);
        return static_cast<bool>(f);
    }

    uint16_t read16(std::ifstream& in) {
        unsigned char b[2];
        in.read(reinterpret_cast<char*>(b), 2);
        return static_cast<uint16_t>(b[0]) |
            (static_cast<uint16_t>(b[1]) << 8);
    }

    uint32_t read32(std::ifstream& in) {
        unsigned char b[4];
        in.read(reinterpret_cast<char*>(b), 4);
        return static_cast<uint32_t>(b[0]) |
            (static_cast<uint32_t>(b[1]) << 8) |
            (static_cast<uint32_t>(b[2]) << 16) |
            (static_cast<uint32_t>(b[3]) << 24);
    }

} 

int main() {
    FrameBuffer fb;
    fb.width = 2;
    fb.height = 2;
    fb.clear(Vec4{ 0.1f, 0.2f, 0.3f, 1.0f }, 1e9f, 7);

    assert(fb.color.size() == 4);
    assert(fb.depth.size() == 4);
    assert(fb.stencil.size() == 4);
    assert(fb.color[0].x == 0.1f);
    assert(fb.depth[0] == 1e9f);
    assert(fb.stencil[0] == 7);

    PipelineState st;
    st.depthTest = true;
    st.depthFunc = LESS;
    st.blendEnable = false;
    st.scissorTest = false;

    perFragmentOperations(0, 0, Vec4{ 1, 0, 0, 1 }, 0.5f, fb, st);
    assert(fb.depth[0] == 0.5f);
    assert(fb.color[0].x == 1.0f);

    perFragmentOperations(0, 0, Vec4{ 0, 1, 0, 1 }, 0.7f, fb, st);
    assert(fb.depth[0] == 0.5f);
    assert(fb.color[0].x == 1.0f); 

    st.depthFunc = LEQUAL;
    perFragmentOperations(0, 0, Vec4{ 0, 1, 0, 1 }, 0.5f, fb, st);
    assert(fb.color[0].y == 1.0f);

    FrameBuffer fb2;
    fb2.width = 2;
    fb2.height = 1;
    fb2.clear(Vec4{ 0, 0, 0, 1 }, 1e9f, 0);

    PipelineState st2;
    st2.depthTest = false;
    st2.scissorTest = true;
    st2.scissor = Rect{ 0, 0, 1, 1 };

    perFragmentOperations(0, 0, Vec4{ 1, 0, 0, 1 }, 0.1f, fb2, st2);
    perFragmentOperations(1, 0, Vec4{ 0, 1, 0, 1 }, 0.1f, fb2, st2);

    assert(fb2.color[0].x == 1.0f);
    assert(fb2.color[1].x == 0.0f);
    assert(fb2.color[1].y == 0.0f);

    FrameBuffer fb3;
    fb3.width = 1;
    fb3.height = 1;
    fb3.clear(Vec4{ 0, 0, 0, 1 }, 1e9f, 0);

    PipelineState st3;
    st3.depthTest = false;
    st3.blendEnable = true;
    st3.srcFactor = SRC_ALPHA;
    st3.dstFactor = ONE_MINUS_SRC_ALPHA;

    perFragmentOperations(0, 0, Vec4{ 1, 0, 0, 0.5f }, 0.1f, fb3, st3);
    assert(fb3.color[0].x > 0.49f && fb3.color[0].x < 0.51f);
    assert(fb3.color[0].y == 0.0f);

    FrameBuffer outFb;
    outFb.width = 2;
    outFb.height = 1;
    outFb.clear(Vec4{ 0, 0, 0, 1 }, 1e9f, 0);
    outFb.color[0] = Vec4{ 1.0f, 0.0f, 0.0f, 1.0f };
    outFb.color[1] = Vec4{ 0.0f, 1.0f, 0.0f, 1.0f };

    const std::string ppmPath = "test_output_tmp.ppm";
    savePPM(outFb, ppmPath);
    assert(fileExists(ppmPath));

    {
        std::ifstream in(ppmPath, std::ios::binary);
        std::string magic;
        in >> magic;
        assert(magic == "P6");

        int w = 0, h = 0, maxv = 0;
        in >> w >> h >> maxv;
        assert(w == 2 && h == 1 && maxv == 255);

        char ch = 0;
        in.get(ch);

        unsigned char rgb[6] = {};
        in.read(reinterpret_cast<char*>(rgb), 6);

        assert(rgb[0] == 255 && rgb[1] == 0 && rgb[2] == 0);
        assert(rgb[3] == 0 && rgb[4] == 255 && rgb[5] == 0);
    }

    const std::string bmpPath = "test_output_tmp.bmp";
    saveBMP(outFb, bmpPath);
    assert(fileExists(bmpPath));

    {
        std::ifstream in(bmpPath, std::ios::binary);
        char sig[2] = {};
        in.read(sig, 2);
        assert(sig[0] == 'B' && sig[1] == 'M');

        in.seekg(18, std::ios::beg);
        const uint32_t w = read32(in);
        const uint32_t h = read32(in);
        in.seekg(28, std::ios::beg);
        const uint16_t bpp = read16(in);

        assert(w == 2u);
        assert(h == 1u);
        assert(bpp == 24u);
    }

    std::remove(ppmPath.c_str());
    std::remove(bmpPath.c_str());
    return 0;
}