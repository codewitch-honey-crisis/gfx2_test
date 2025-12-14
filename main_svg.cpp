#include <gfx.hpp>  // graphics library
#include "plutovg-stb-image-write.h"
#include "plutovg-stb-image.h"

using namespace gfx;
// prints a source as 4-bit grayscale ASCII
template <typename Source>
void print_ascii(const Source& src) {
    // the color table
    static const char* col_table = " .,-~;+=x!1%$O@#";
    // move through the draw source
    for (int y = 0; y < src.dimensions().height; ++y) {
        for (int x = 0; x < src.dimensions().width; ++x) {
            typename Source::pixel_type px;
            // get the pixel at the current point
            src.point(point16(x, y), &px);
            // convert it to 4-bit grayscale (0-15)
            gsc_pixel<4> px2;
            convert(px, &px2);
            // get the solitary "L" (luminosity) channel value off the pixel
            size_t i = px2.template channel<channel_name::L>();
            // use it as an index into the color table
            putchar(col_table[i]);
        }
        putchar('\r');
        putchar('\n');
    }
}

static void convert_rgba_to_bgra(unsigned char* dst, const unsigned char* src, int width, int height)
{
    const uint32_t* src32 = (uint32_t*)src;
    uint32_t* dst32 = (uint32_t*)dst;
    size_t count = (size_t)(width*height);
    while(count--) {
        uint32_t pixel = *(src32++);
        uint32_t a = (pixel >> 24) & 0xFF;
        if(a == 0) {
            *(dst32++) = 0x00000000;
            continue;
        }
        uint32_t b = (pixel >> 16) & 0xFF;
        uint32_t g = (pixel >> 8) & 0xFF;
        uint32_t r = (pixel >> 0) & 0xFF;
        if(a != 255) {
            r = (r * 255) / a;
            g = (g * 255) / a;
            b = (b * 255) / a;
        }
        uint32_t col = (a << 24) | (b << 16) | (g << 8) | r;
        *(dst32++)=col;
    }
}

extern "C" int main(int argc, char** argv) {
    // open the SVG file
    file_stream fs("..\\..\\tiger.svg");
    float scale = 1; // 1x scaling
    // declare the pixel format for our bitmap
    using pixel_t = rgba_pixel<32>;
    // declare the X11 color enumeration for pixel_t
    using color_t = color<pixel_t>;
    // get the dimensions of the SVG
    sizef dim;
    gfx_result r=canvas::svg_dimensions(fs,&dim);
    // create a bitmap of that size
    auto bmp = create_bitmap<pixel_t>(size16(800, 800));
    // fill the bitmap with the transparent color
    decltype(bmp)::pixel_type px;
    px.template channel<channel_name::R,channel_name::G,channel_name::B>(0,0,0); px.opacity(0);
    bmp.fill(bmp.bounds(), px);
    // bind a vector drawing canvas to the bitmap
    canvas cvs(size16(dim.width,dim.height));
    cvs.initialize();
    draw::canvas(bmp, spoint16(-400,100), cvs);
    rectf svg_rect(0,0,cvs.dimensions().width-1,cvs.dimensions().height-1);
    // render the SVG to the canvas
    r=cvs.render_svg(fs,svg_rect);
    fs.close(); // close the file
    // if the pixel format is RGBA8888, save it to a png and jpg. otherwise dump it in ascii
    if(gfx::helpers::is_same<pixel_t,rgba_pixel<32>>::value) {
        // STB imate writers use a different pixel format
        convert_rgba_to_bgra(bmp.begin(),bmp.begin(),bmp.dimensions().width,bmp.dimensions().height);
        if (0 == stbi_write_png("..\\..\\output.png", bmp.dimensions().width,
                                bmp.dimensions().height, 4, bmp.begin(), 0)) {
            puts("PNG write failed");
            return (int)gfx_result::io_error;
        }
        if (0 == stbi_write_jpg("..\\..\\output.jpg", bmp.dimensions().width,
                                bmp.dimensions().height, 4, bmp.begin(), 100)) {
            puts("JPG write failed");
            return (int)gfx_result::io_error;
        }
        puts("Wrote output images");
    } else {
        print_ascii(bmp);
    }
    free(bmp.begin());
    return 0;
}
