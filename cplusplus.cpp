#include <gfx.hpp>  // graphics library
#define PLUTOVG_STB_IMAGE_WRITE_IMPLEMENTATION
#include "plutovg-stb-image-write.h"
#define PLUTOVG_STB_IMAGE_IMPLEMENTATION
#include "plutovg-stb-image.h"
#define TIGER_TVG_IMPLEMENTATION
#include "tiger_tvg.h"
#define TIGER_SVG_IMPLEMENTATION
#include "tiger_svg.h"
#define PIPBOY_IMPLEMENTATION
#include "pipboy.h"
#define FONT6X8_IMPLEMENTATION
#include "font6x8.h"
#define VGA_8X8_IMPLEMENTATION
#include "vga_8x8.h"
#define ATI_9X14_IMPLEMENTATION
#include "ati_9x14.h"
#define BM_6X8_IMPLEMENTATION
#include "bm_6x8.h"
#define FONT font6x8
#define COMPASS_IMPLEMENTATION
#include "compass.hpp"
using namespace gfx;

namespace gfx {
namespace helpers {
static constexpr const rgb_pixel<24> cga_map[] = {
    rgb_pixel<24>(0x00, 0x00, 0x00),
    rgb_pixel<24>(0x00, 0x00, 0xAA),
    rgb_pixel<24>(0x00, 0xAA, 0x00),
    rgb_pixel<24>(0x00, 0xAA, 0xAA),
    rgb_pixel<24>(0xAA, 0x00, 0x00),
    rgb_pixel<24>(0xAA, 0x00, 0xAA),
    rgb_pixel<24>(0xAA, 0x55, 0x00),
    rgb_pixel<24>(0xAA, 0xAA, 0xAA),
    rgb_pixel<24>(0x55, 0x55, 0x55),
    rgb_pixel<24>(0x55, 0x55, 0xFF),
    rgb_pixel<24>(0x55, 0xFF, 0x55),
    rgb_pixel<24>(0x55, 0xFF, 0xFF),
    rgb_pixel<24>(0xFF, 0x55, 0x55),
    rgb_pixel<24>(0xFF, 0x55, 0xFF),
    rgb_pixel<24>(0xFF, 0xFF, 0x55),
    rgb_pixel<24>(0xFF, 0xFF, 0xFF)};
}
}  // namespace gfx
template <typename MappedPixelType, uint8_t Mode = 0, bool Intense = false, bool ColorBurst = true, uint8_t BackgroundColorIndex = 0>
struct cga_palette {
    static_assert(!MappedPixelType::template has_channel_names<channel_name::index>::value, "Mapped pixel must not be indexed");

   public:
    static constexpr const uint8_t mode = Mode & 1;
    static constexpr const bool intense = Intense;
    static constexpr const bool color_burst = ColorBurst;
    static constexpr const uint8_t background_color_index = BackgroundColorIndex & 15;

   private:
    constexpr static gfx_result index_to_mapped(int idx, MappedPixelType* result) {
        rgb_pixel<24> px;
        if (idx == 0) {
            px = gfx::helpers::cga_map[background_color_index];
            return convert(px, result);
        }
        idx &= 3;
        if (color_burst) {
            switch (mode) {
                case 0:
                    px = gfx::helpers::cga_map[(idx * 2) + 8 * intense];
                    break;
                case 1:
                    px = gfx::helpers::cga_map[1 + (idx * 2) + 8 * intense];
                    break;
            }
        } else {
            switch (idx) {
                case 1:
                    px = gfx::helpers::cga_map[3 + 8 * intense];
                    break;
                case 2:
                    px = gfx::helpers::cga_map[4 + 8 * intense];
                    break;
                default:
                    px = gfx::helpers::cga_map[7 + 8 * intense];
                    break;
            }
        }
        return convert(px, result);
    }

   public:
    using type = cga_palette;
    using pixel_type = indexed_pixel<2>;
    using mapped_pixel_type = MappedPixelType;
    constexpr static const bool writable = false;
    constexpr static const size_t size = 4;

    gfx_result map(pixel_type pixel, mapped_pixel_type* mapped_pixel) const {
        return index_to_mapped(pixel.template channel<channel_name::index>(), mapped_pixel);
    }
    gfx_result nearest(mapped_pixel_type mapped_pixel, pixel_type* pixel) const {
        if (nullptr == pixel) {
            return gfx_result::invalid_argument;
        }
        mapped_pixel_type mpx;
        gfx_result r = index_to_mapped(0, &mpx);
        if (gfx_result::success != r) {
            return r;
        }
        auto least = mpx.difference_fast(mapped_pixel);
        if (0.0 == least) {
            pixel->native_value = 0;
            return gfx_result::success;
        }
        int ii = 0;
        for (int i = 1; i < size; ++i) {
            r = index_to_mapped(i, &mpx);
            if (gfx_result::success != r) {
                return r;
            }
            auto cmp = mpx.difference_fast(mapped_pixel);
            if (0.0 == cmp) {
                ii = i;
                least = 0.0;
                break;
            }
            if (cmp < least) {
                least = cmp;
                ii = i;
            }
        }
        pixel->template channel<channel_name::index>(ii);
        // printf("nearest was %d\r\n",ii);
        return gfx_result::success;
    }
};

static void convert_rgba_to_bgra(unsigned char* dst, const unsigned char* src, int width, int height) {
    const uint32_t* src32 = (uint32_t*)src;
    uint32_t* dst32 = (uint32_t*)dst;
    size_t count = (size_t)(width * height);
    while (count--) {
        uint32_t pixel = *(src32++);
#ifndef HTCW_GFX_NO_SWAP
        uint32_t a = (pixel >> 24) & 0xFF;
#else
        uint32_t a = (pixel >> 0) & 0xFF;
#endif
        if (a == 0) {
            *(dst32++) = 0x00000000;
            continue;
        }
#ifndef HTCW_GFX_NO_SWAP
        uint32_t b = (pixel >> 16) & 0xFF;
        uint32_t g = (pixel >> 8) & 0xFF;
        uint32_t r = (pixel >> 0) & 0xFF;
#else
        uint32_t r = (pixel >> 24) & 0xFF;
        uint32_t g = (pixel >> 16) & 0xFF;
        uint32_t b = (pixel >> 8) & 0xFF;
#endif
        if (a != 255) {
            r = (r * 255) / a;
            g = (g * 255) / a;
            b = (b * 255) / a;
        }
        uint32_t col = (a << 24) | (b << 16) | (g << 8) | r;
        *(dst32++) = col;
    }
}

template <typename Source>
static gfx_result dump_to_output(const Source& source, const char* base_name) {
    using pixel_t = typename Source::pixel_type;
    char name[1024];

    auto bmp2 = create_bitmap<rgba_pixel<32>>(source.dimensions());
    bmp2.clear(bmp2.bounds());

    draw::bitmap(bmp2, bmp2.bounds(), source, source.bounds());
    // STB image writers use a different pixel format
    convert_rgba_to_bgra(bmp2.begin(), bmp2.begin(), bmp2.dimensions().width, bmp2.dimensions().height);
    strcpy(name, base_name);
    strcat(name, ".png");
    if (0 == stbi_write_png(name, bmp2.dimensions().width,
                            bmp2.dimensions().height, 4, bmp2.begin(), 0)) {
        puts("PNG write failed");
        return gfx_result::io_error;
    }
    strcpy(name, base_name);
    strcat(name, ".jpg");
    if (0 == stbi_write_jpg(name, bmp2.dimensions().width,
                            bmp2.dimensions().height, 4, bmp2.begin(), 100)) {
        puts("JPG write failed");
        return gfx_result::io_error;
    }
    free(bmp2.begin());
    puts("Wrote output images");

    return gfx_result::success;
}

// prints a source as 4-bit grayscale ASCII
template <typename Source>
void print_ascii(const Source& src, bool invert = false) {
    // the color table
    const char* col_table = invert ? "#@O$%1!x=+;~-,. " : " .,-~;+=x!1%$O@#";
    // move through the draw source
    for (int y = 0; y < src.dimensions().height; ++y) {
        for (int x = 0; x < src.dimensions().width; ++x) {
            typename Source::pixel_type px;
            // get the pixel at the current point
            src.point(point16(x, y), &px);
            // convert it to 8-bit grayscale (0-255)
            gsc_pixel<8> px2;
            convert(px, &px2);
            // get the solitary "L" (luminosity) channel value off the pixel
            // convert it to 4 bit
            size_t i = px2.template channel<0>() >> 4;
            // use it as an index into the color table
            putchar(col_table[i]);
        }
        putchar('\r');
        putchar('\n');
    }
}

extern "C" int main(int argc, char** argv) {
    using mpx_t = rgba_pixel<32>; // gsc_pixel<8>; // rgba_pixel<32>;
    using pal_t =  palette_none<mpx_t>; // ega_palette<mpx_t,true>;
    using px_t = pal_t::pixel_type;
    pal_t palette;
    // first '+'
    spoint16 plus1[] = {
        {111,100},   // start: left tip (pokey)
        {126,100},
        {126, 85},   // top tip (pokey)
        {126,100},
        {126,115},   // bottom tip (pokey)
        {126,100},
        {141,100}    // end: right tip (pokey)
    };

    // second '+'
    spoint16 plus2[] = {
        {149,100},   // start: left tip (pokey)
        {164,100},
        {164, 85},   // top tip (pokey)
        {164,100},
        {164,115},   // bottom tip (pokey)
        {164,100},
        {179,100}    // end: right tip (pokey)
    };
    const size_t plus_size = sizeof(plus1)/sizeof(plus1[0]);
    // create a 200x200 bitmap in the above format
    auto bmp = create_bitmap<px_t,pal_t>({200, 200},::malloc,&palette);
    bmp.clear(bmp.bounds());
    // recycle the mask cache for max performance
    mask_draw_cache draw_cache;
    const int16_t width = 20;     
    srect16 sr(10,10,190,190); 
    using color32_t = color<rgba_pixel<32>>;
    draw::aa_arc(bmp,sr, color32_t::red.opacity8(192),
        60, // start angle
        300, // stop angle
        30, // width
        line_cap::round,
        &draw_cache);
    spath16 path(plus_size,plus1);
    draw::aa_polyline(bmp,path,color32_t::yellow.opacity8(192),width/2,line_cap::round,line_join::round,4,&draw_cache);
    spath16 path2(plus_size,plus2);
    draw::aa_polyline(bmp,path2,color32_t::yellow.opacity8(192),width/2,line_cap::round,line_join::round,4,&draw_cache);
    
    // write it to output.png/.jpg files
    dump_to_output(bmp, "..\\..\\output");
    // free the bitmap's memory
    free(bmp.begin());
    return 0;
}
