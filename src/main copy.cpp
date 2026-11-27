#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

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
#define ROBOTOCONDENSED_IMPLEMENTATION
#include "RobotoCondensed.hpp"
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
template <typename PixelType>
struct waveshare5in65f_palette {
   private:
    constexpr static gfx::gfx_result index_to_mapped(int idx, PixelType* result) {
        switch (idx) {
            case 0:
                return gfx::convert(gfx::rgb_pixel<16>(0, 0, 0), result);
            case 1:
                return gfx::convert(gfx::rgb_pixel<16>(31, 63, 31), result);
            case 2:
                return gfx::convert(gfx::rgb_pixel<16>(0, 63, 0), result);
            case 3:
                return gfx::convert(gfx::rgb_pixel<16>(0, 0, 31), result);
            case 4:
                return gfx::convert(gfx::rgb_pixel<16>(31, 0, 0), result);
            case 5:
                return gfx::convert(gfx::rgb_pixel<16>(31, 63, 0), result);
            default:  // case 6:
                return gfx::convert(gfx::rgb_pixel<16>(31, 31, 0), result);
        }
    }

   public:
    using type = waveshare5in65f_palette;
    using pixel_type = gfx::pixel<gfx::channel_traits<gfx::channel_name::index, 4, 0, 6>>;
    using mapped_pixel_type = PixelType;
    constexpr static const bool writable = false;
    constexpr static const size_t size = 7;
    constexpr static const pixel_type black = pixel_type(0);
    constexpr static const pixel_type white = pixel_type(1);
    constexpr static const pixel_type green = pixel_type(2);
    constexpr static const pixel_type blue = pixel_type(3);
    constexpr static const pixel_type red = pixel_type(4);
    constexpr static const pixel_type yellow = pixel_type(5);
    constexpr static const pixel_type orange = pixel_type(6);
    
    gfx::gfx_result map(pixel_type pixel, mapped_pixel_type* mapped_pixel) const {
        return index_to_mapped(pixel.channel<gfx::channel_name::index>(), mapped_pixel);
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
static int64_t get_ticks() {
    LARGE_INTEGER li;
    QueryPerformanceCounter(&li);
    return li.QuadPart;
}
static double ticks_to_ms(int64_t ticks) {
    LARGE_INTEGER li;
    QueryPerformanceFrequency(&li);
    return (double)ticks / (double)(li.QuadPart / 1000);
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
            convert_palette_to(src, px, &px2);
            // get the solitary "L" (luminosity) channel value off the pixel
            // convert it to 4 bit
            size_t i = px2.template channel8<0>() >> 4;
            // use it as an index into the color table
            putchar(col_table[i]);
        }
        putchar('\r');
        putchar('\n');
    }
}

template <typename Destination>
void lines_demo(Destination& dst) {
    using color_t = color<rgba_pixel<32>>;
    draw::filled_rectangle(dst, (srect16)dst.bounds(), color_t::white);
    for (int i = 1; i < 100; i += 2) {
        // calculate our extents
        srect16 r(i * (dst.dimensions().width / 100.0),
                  i * (dst.dimensions().height / 100.0),
                  dst.dimensions().width - i * (dst.dimensions().width / 100.0) - 1,
                  dst.dimensions().height - i * (dst.dimensions().height / 100.0) - 1);
        // draw the four lines
        draw::line(dst, srect16(0, r.y1, r.x1, dst.dimensions().height - 1), color_t::light_blue.opacity8(128));
        draw::line(dst, srect16(r.x2, 0, dst.dimensions().width - 1, r.y2), color_t::hot_pink.opacity8(128));
        draw::line(dst, srect16(0, r.y2, r.x1, 0), color_t::pale_green.opacity8(128));
        draw::line(dst, srect16(dst.dimensions().width - 1, r.y1, r.x2, dst.dimensions().height - 1), color_t::yellow.opacity8(128));
    }
}

template <typename Destination>
void aa_lines_demo(Destination& dst) {
    using color_t = color<rgba_pixel<32>>;
    mask_draw_cache cache;
    cache.ensure(dst.dimensions().width);
    // draw::filled_rectangle(dst,(srect16)dst.bounds(),color_t::white);
    for (int i = 1; i < 100; i += 2) {
        // calculate our extents
        srect16 r(i * (dst.dimensions().width / 100.0),
                  i * (dst.dimensions().height / 100.0),
                  dst.dimensions().width - i * (dst.dimensions().width / 100.0) - 1,
                  dst.dimensions().height - i * (dst.dimensions().height / 100.0) - 1);
        const int16_t width = 1;
        // draw the four lines
        draw::aa_line(dst, srect16(0, r.y1, r.x1, dst.dimensions().height - 1), color_t::light_blue.opacity8(128), width, line_cap::butt, &cache);
        draw::aa_line(dst, srect16(r.x2, 0, dst.dimensions().width - 1, r.y2), color_t::hot_pink.opacity8(128), width, line_cap::butt, &cache);
        draw::aa_line(dst, srect16(0, r.y2, r.x1, 0), color_t::pale_green.opacity8(128), width, line_cap::butt, &cache);
        draw::aa_line(dst, srect16(dst.dimensions().width - 1, r.y1, r.x2, dst.dimensions().height - 1), color_t::yellow.opacity8(128), width, line_cap::butt, &cache);
    }
}

template <typename Destination>
void aa_dots_demo(Destination& dst, bool filled = true) {
    using color_t = color<typename Destination::pixel_type>;
    mask_draw_cache cache;
    cache.ensure(dst.dimensions().width);
    // draw::filled_rectangle(dst,(srect16)dst.bounds(),color_t::white);
    for (int i = 0; i < 100; ++i) {
        typename Destination::pixel_type::int_type pv;
        pv = rand();
        Destination::pixel_type color(pv, true);
        int16_t r = rand() % (dst.dimensions().width / 5 + dst.dimensions().width / 5);
        int16_t x = rand() % (dst.dimensions().width);
        int16_t y = rand() % (dst.dimensions().height);
        rgba_pixel<32> col32;
        convert(color, &col32);
        if (filled) {
            draw::aa_filled_arc(dst, srect16(spoint16(x, y), r), col32.opacity8(64), 0, 360, &cache);
        } else {
            draw::aa_arc(dst, srect16(spoint16(x, y), r), col32.opacity8(64), 0, 360, r / 20, line_cap::butt, &cache);
        }
    }
}

template <typename Destination>
void dots_demo(Destination& dst, bool filled = true) {
    using color_t = color<typename Destination::pixel_type>;
    // draw::filled_rectangle(dst,(srect16)dst.bounds(),color_t::white);
    for (int i = 0; i < 100; ++i) {
        typename Destination::pixel_type::int_type pv;
        pv = rand();
        Destination::pixel_type color(pv, true);
        rgba_pixel<32> col32;
        convert(color, &col32);
        int16_t r = rand() % (dst.dimensions().width / 5 + dst.dimensions().width / 5);
        int16_t x = rand() % (dst.dimensions().width);
        int16_t y = rand() % (dst.dimensions().height);
        if (filled) {
            draw::filled_ellipse(dst, srect16(spoint16(x, y), r), col32.opacity8(64));
        } else {
            draw::ellipse(dst, srect16(spoint16(x, y), r), col32.opacity8(64));
        }
    }
}
static void scale_and_center_points(spoint16* path, size_t path_size, int divisor,
                                    int src_cx, int src_cy,
                                    int dst_cx, int dst_cy) {
    spoint16* p = path;
    for (size_t i = 0; i < path_size; ++i) {
        // signed offset from center; C truncation is symmetric
        p->x = (int16_t)(dst_cx + (p->x - src_cx) / divisor);
        p->y = (int16_t)(dst_cy + (p->y - src_cy) / divisor);
        ++p;
    }
}
static void scale_and_center_points(srect16& bounds, int divisor,
                                    int src_cx, int src_cy,
                                    int dst_cx, int dst_cy) {
    // signed offset from center; C truncation is symmetric
    bounds.x1 = (int16_t)(dst_cx + (bounds.x1 - src_cx) / divisor);
    bounds.y1 = (int16_t)(dst_cy + (bounds.y1 - src_cy) / divisor);
    bounds.x2 = (int16_t)(dst_cx + (bounds.x2 - src_cx) / divisor);
    bounds.y2 = (int16_t)(dst_cy + (bounds.y2 - src_cy) / divisor);
}
// Quarter-turn the battery path so the terminal cap moves from the right to the
// TOP (portrait). Rotates about the art center (288,256); winding and seam are
// preserved, so the hole still punches under either fill rule. Afterward the art
// spans 320 wide x 576 tall, still centered on (288,256).
static void orient_vertical(spath16& path) {
    const int cx = 288, cy = 256;
    spoint16* p = path.begin();
    for (size_t i = 0; i < path.size(); ++i) {
        const int rx = p->x - cx, ry = p->y - cy;
        p->x = (int16_t)(cx + ry);  // (rx,ry) -> (ry,-rx)
        p->y = (int16_t)(cy - rx);
        ++p;
    }
}
template <typename Destination, typename PixelType>
void draw_battery(Destination& dst, const srect16& bounds, PixelType color, PixelType innerColor, int level) {
    // 38 points: outer body -> seam -> reverse-wound inner RECTANGLE (hard corners).
    gfx::spoint16 points[] = {
        {0, 256},
        {0, 176},
        {4, 151},
        {15, 129},
        {33, 111},
        {55, 100},
        {80, 96},
        {464, 96},
        {489, 100},
        {511, 111},
        {529, 129},
        {540, 151},
        {544, 176},
        {544, 192},
        {567, 201},
        {576, 224},
        {576, 288},
        {567, 311},
        {544, 320},
        {544, 336},
        {540, 361},
        {529, 383},
        {511, 401},
        {489, 412},
        {464, 416},
        {80, 416},
        {55, 412},
        {33, 401},
        {15, 383},
        {4, 361},
        {0, 336},
        {0, 256},
        {64, 256},
        {64, 352},
        {480, 352},
        {480, 160},
        {64, 160},
        {64, 256},
    };

    gfx::spath16 path(sizeof(points) / sizeof(points[0]), points);

    srect16 b = bounds.normalize();
    const int bw = b.x2 - b.x1 + 1, bh = b.y2 - b.y1 + 1;
    if (bw < 2 || bh < 2) return;

    const bool vertical = (bh > bw);   // portrait bounds -> stand it up
    int art_w = 576, art_h = 320;      // horizontal spans
    srect16 inner(64, 160, 480, 340);  // horizontal interior
    if (vertical) {
        orient_vertical(path);
        art_w = 320;
        art_h = 576;  // dims swap
        // inner = srect16(192, 64, 384, 480);  // rotated interior
        inner = srect16(192, 64, 370, 480);
    }

    const int div_x = (art_w + (bw - 2)) / (bw - 1);
    const int div_y = (art_h + (bh - 2)) / (bh - 1);
    const int div = (div_x > div_y ? div_x : div_y);

    const int dcx = b.x1 + (bw - 1) / 2, dcy = b.y1 + (bh - 1) / 2;
    scale_and_center_points(path.begin(), path.size(), div, 288, 256, dcx, dcy);
    uint8_t buffer[1024];
    mask_draw_cache cache(buffer, sizeof(buffer));
    draw::aa_filled_polygon(dst, path, color, fill_rule::even_odd, &cache);
    // level 0..100: horizontal fills left->right, vertical fills bottom->top
    srect16 cell = inner;
    scale_and_center_points(cell, div, 288, 256, dcx, dcy);
    if (level > 0) {
        if (!vertical) {
            int fw = ((cell.x2 - cell.x1 + 1) * level) / 100;
            if (fw > 0) draw::filled_rectangle(dst, srect16(cell.x1, cell.y1, cell.x1 + fw - 1, cell.y2), innerColor);
        } else {
            int fh = ((cell.y2 - cell.y1 + 1) * level) / 100;
            if (fh > 0) draw::filled_rectangle(dst, srect16(cell.x1, cell.y2 - fh + 1, cell.x2, cell.y2), innerColor);
        }
    }
}


template <int BitDepth>
struct gsc_palette {
  
   public:
    using type = gsc_palette;
    using pixel_type = gfx::pixel<gfx::channel_traits<gfx::channel_name::index, BitDepth>>;
    using mapped_pixel_type = gfx::gsc_pixel<BitDepth>;
    constexpr static const bool writable = false;
    constexpr static const size_t size = 2^BitDepth;
    constexpr static const pixel_type black = pixel_type(0);
    constexpr static const pixel_type gray = pixel_type(size>>1);
    constexpr static const pixel_type white = pixel_type(size-1);
    gfx::gfx_result map(pixel_type pixel, mapped_pixel_type* mapped_pixel) const {
        mapped_pixel->template channel<0>(pixel.template channel<0>());
        return gfx::gfx_result::success;
    }
    gfx_result nearest(mapped_pixel_type mapped_pixel, pixel_type* pixel) const {
        if (nullptr == pixel) {
            return gfx_result::invalid_argument;
        }
        mapped_pixel_type mpx;
        const auto mval = mapped_pixel.template channel<0>();
        auto least = mval;
        if (0 == least) {
            pixel->native_value = 0;
            return gfx_result::success;
        }
        int ii = 0;
        for (int i = 1; i < size; ++i) {
            auto cmp = mval-i;
            if(cmp<0) cmp = -cmp;
            if (0 == cmp) {
                ii = i;
                least = 0;
                break;
            }
            if (cmp < least) {
                least = cmp;
                ii = i;
            }
        }
        pixel->template channel<channel_name::index>(ii);
        return gfx_result::success;
    }
};

extern "C" int main_(int argc, char** argv) {
    using color32_t = color<rgba_pixel<32>>;
    using mpx_t = rgb_pixel<24>;
    //using pal_t = ega_palette<mpx_t, false>;
    using pal_t = cga_palette<mpx_t,0,true>;
    //using pal_t = palette_none<mpx_t>;
    using px_t = typename pal_t::pixel_type;
    pal_t pal;
    file_stream fs("..\\..\\nora.png");
    png_image img(fs);
    img.initialize();
    dither_cache dc;
    auto bmp2 = create_bitmap<mpx_t>(img.dimensions());
    bmp2.clear(bmp2.bounds());
    draw::image(bmp2, bmp2.bounds(), img);
    //aa_lines_demo(bmp2);
    uint8_t opacity = 0;
    fs.close();
    int64_t start = get_ticks();
    //draw::filled_rectangle(bmp2,bmp2.bounds(),color32_t::green.opacity8(63));
    auto bmp = create_bitmap<px_t, pal_t>(bmp2.dimensions(), ::malloc, &pal);
    if constexpr(px_t::template has_channel_names<channel_name::index>::value) {
        draw::dithered(bmp, bmp.bounds(), bmp2, bmp2.bounds(), &dc);
    } else {
        draw::bitmap(bmp, bmp.bounds(), bmp2, bmp2.bounds());
    }
    int64_t end = get_ticks();
    dump_to_output(bmp, "..\\..\\output");
    free(bmp.begin());
    free(bmp2.begin());
    printf("Drew in %0.2fms\r\n", ticks_to_ms(end - start));
    return 0;
}
extern "C" int main(int argc, char** argv) {
    using mpx_t = rgb_pixel<16>;
    auto bmp = create_bitmap<mpx_t>({80,80});
    bmp.clear(bmp.bounds());
    tt_font fnt(RobotoCondensed,30,font_size_units::px);
    gfx::srect16 content_rect = static_cast<srect16>(bmp.bounds()).inflate(-1, -1);
    content_rect.y1 = 16;
    fnt.initialize();
    text_info ti("Test Text",fnt);
    draw::text(bmp,content_rect,ti,color<mpx_t>::white);
    dump_to_output(bmp, "..\\..\\output");
    free(bmp.begin());
}