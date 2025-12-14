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
            rgb_pixel<24>(0x00,0x00,0x00),
            rgb_pixel<24>(0x00,0x00,0xAA),
            rgb_pixel<24>(0x00,0xAA,0x00),
            rgb_pixel<24>(0x00,0xAA,0xAA),
            rgb_pixel<24>(0xAA,0x00,0x00),
            rgb_pixel<24>(0xAA,0x00,0xAA),
            rgb_pixel<24>(0xAA,0x55,0x00),
            rgb_pixel<24>(0xAA,0xAA,0xAA),
            rgb_pixel<24>(0x55,0x55,0x55),
            rgb_pixel<24>(0x55,0x55,0xFF),
            rgb_pixel<24>(0x55,0xFF,0x55),
            rgb_pixel<24>(0x55,0xFF,0xFF),
            rgb_pixel<24>(0xFF,0x55,0x55),
            rgb_pixel<24>(0xFF,0x55,0xFF),
            rgb_pixel<24>(0xFF,0xFF,0x55),
            rgb_pixel<24>(0xFF,0xFF,0xFF)
    };
}
}
template<typename MappedPixelType,uint8_t Mode = 0, bool Intense = false, bool ColorBurst = true, uint8_t BackgroundColorIndex = 0>
struct cga_palette {
    static_assert(!MappedPixelType::template has_channel_names<channel_name::index>::value,"Mapped pixel must not be indexed");
public:
    static constexpr const uint8_t mode = Mode&1;
    static constexpr const bool intense = Intense;
    static constexpr const bool color_burst = ColorBurst;
    static constexpr const uint8_t background_color_index = BackgroundColorIndex&15;
    
private:

    constexpr static gfx_result index_to_mapped(int idx,MappedPixelType* result) {
        rgb_pixel<24> px;
        if(idx==0) {
            px = gfx::helpers::cga_map[background_color_index];
            return convert(px,result);
        }
        idx&=3;
        if(color_burst) {
            switch(mode) {
                case 0:
                    px= gfx::helpers::cga_map[(idx*2)+8*intense]; break;
                case 1:
                    px= gfx::helpers::cga_map[1+(idx*2)+8*intense]; break;
            }
        } else {
            switch(idx) {
                case 1:
                    px = gfx::helpers::cga_map[3+8*intense]; break;
                case 2:
                    px = gfx::helpers::cga_map[4+8*intense]; break;
                default:
                    px = gfx::helpers::cga_map[7+8*intense]; break;
            }
        }
        return convert(px,result);
        
    }
public:
    using type = cga_palette;
    using pixel_type =  indexed_pixel<2>;
    using mapped_pixel_type = MappedPixelType;
    constexpr static const bool writable = false;
    constexpr static const size_t size = 4;
    
    gfx_result map(pixel_type pixel,mapped_pixel_type* mapped_pixel) const {
        return index_to_mapped(pixel.template channel<channel_name::index>(),mapped_pixel);
    }
    gfx_result nearest(mapped_pixel_type mapped_pixel,pixel_type* pixel) const {
        
        if(nullptr==pixel) {
            return gfx_result::invalid_argument;
        }
        mapped_pixel_type mpx;
        gfx_result r = index_to_mapped(0,&mpx);
        if(gfx_result::success!=r) {
            return r;
        }
        double least = mpx.difference(mapped_pixel);
        if(0.0==least) {
            pixel->native_value = 0;
            return gfx_result::success;
        }
        int ii=0;
        for(int i = 1;i<size;++i) {
            r=index_to_mapped(i,&mpx);
            if(gfx_result::success!=r) {
                return r;
            }
            double cmp = mpx.difference(mapped_pixel);
            if(0.0==cmp) {
                ii=i;
                least = 0.0;
                break;
            }
            if(cmp<least) {
                least = cmp;
                ii=i;
            }
        }
        pixel->template channel<channel_name::index>(ii);
        //printf("nearest was %d\r\n",ii);
        return gfx_result::success;
    }
    
};

// prints a source as 4-bit grayscale ASCII
template <typename Source>
void print_ascii(const Source& src, bool invert = false) {
    // the color table
    const char* col_table = invert?"#@O$%1!x=+;~-,. ":" .,-~;+=x!1%$O@#";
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
            size_t i = px2.template channel<0>()>>4;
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
#ifndef HTCW_GFX_NO_SWAP
        uint32_t a = (pixel >> 24) & 0xFF;
#else
        uint32_t a = (pixel >> 0) & 0xFF;
#endif
        if(a == 0) {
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
        if(a != 255) {
            r = (r * 255) / a;
            g = (g * 255) / a;
            b = (b * 255) / a;
        }
        uint32_t col = (a << 24) | (b << 16) | (g << 8) | r;
        *(dst32++)=col;
    }
}

template<typename Source>
static gfx_result dump_to_output(const Source& source, const char* base_name) {
    using pixel_t = typename Source::pixel_type;
    char name[1024];
    
    
    auto bmp2=create_bitmap<rgba_pixel<32>>(source.dimensions());
    bmp2.clear(bmp2.bounds());

    draw::bitmap(bmp2,bmp2.bounds(),source,source.bounds());
    // STB image writers use a different pixel format
    convert_rgba_to_bgra(bmp2.begin(),bmp2.begin(),bmp2.dimensions().width,bmp2.dimensions().height);
    strcpy(name,base_name);
    strcat(name,".png");
    if (0 == stbi_write_png(name, bmp2.dimensions().width,
                            bmp2.dimensions().height, 4, bmp2.begin(), 0)) {
        puts("PNG write failed");
        return gfx_result::io_error;
    }
    strcpy(name,base_name);
    strcat(name,".jpg");
    if (0 == stbi_write_jpg(name, bmp2.dimensions().width,
                            bmp2.dimensions().height, 4, bmp2.begin(), 100)) {
        puts("JPG write failed");
        return gfx_result::io_error;
    }
    free(bmp2.begin());
    puts("Wrote output images");

    return gfx_result::success;
}
extern "C" int main2(int argc, char** argv) {
   using px_t = rgb_pixel<16>;
    using color_t = color<px_t>;   
    auto bmp = create_bitmap<px_t>({50,24});
    bmp.fill(bmp.bounds(),color_t::orange);
    bmp.fill(bmp.bounds().inflate(-4,-4),color_t::purple);
    print_ascii(bmp);
    dump_to_output(bmp,"..\\..\\output");
    
    free(bmp.begin());
    return 0;
}
extern "C" int main3(int argc, char** argv) {
    using px_t = rgba_pixel<18>;
    using color_t = color<px_t>;
    using vcolor_t = color<vector_pixel>;
    
    auto bmp = create_bitmap<px_t>({50,24});
    // clear the bitmap without running code we're debugging
    memset(bmp.begin(),0,decltype(bmp)::sizeof_buffer(bmp.dimensions()));
    canvas cvs(bmp.dimensions());
    cvs.initialize();
    draw::canvas(bmp,cvs);
    cvs.rectangle((rectf)cvs.bounds());
    cvs.fill_color(vcolor_t::orange);
    cvs.fill_paint_type(paint_type::solid);
    cvs.stroke_paint_type(paint_type::none);
    cvs.render();
    cvs.circle({25.f,12.f},10.f);
    cvs.fill_color(vcolor_t::white);
    cvs.fill_paint_type(paint_type::solid);
    cvs.stroke_color(vcolor_t::blue);
    cvs.stroke_paint_type(paint_type::solid);
    cvs.render();
    //const_buffer_stream cbs(FONT,sizeof(FONT));
    //win_font fnt(cbs);
    //fnt.initialize();
    //text_info ti("hello!",fnt);
    //draw::text(bmp,bmp.bounds(),ti,color_t::orange);
    print_ascii(bmp);
    dump_to_output(bmp,"..\\..\\output");
    
    free(bmp.begin());
    
    return 0;
}

extern "C" int main(int argc, char** argv) {
    // native pixel format
    using px_t = rgb_pixel<24>;
    // back to the 1980s!
    using pal_t = cga_palette<px_t,1,true>;//palette<px_t,px_t>;//ega_palette<px_t>;
    using color_t = color<px_t>;   
    pal_t palette;
    file_stream image_stm("..\\..\\tiger.svg");
    sizef sdim;
    canvas::svg_dimensions(image_stm,&sdim);
    printf("size: (%0.0f, %0.0f)\n",sdim.width,sdim.height);
    float scale = 160.f/sdim.width;
    rectf bmp_rect(pointf(0.f,0.f),sizef(sdim.width*scale,sdim.height*scale));
    printf("scaled size: (%0.0f, %0.0f)\n",bmp_rect.width(),bmp_rect.height());
    auto bmp = create_bitmap<pal_t::pixel_type,pal_t>(size16(ceilf(bmp_rect.width()),ceilf(bmp_rect.height())),malloc,&palette);
    px_t px_src = color_t::black;
    pal_t::pixel_type px_dst;
    convert_palette_from(bmp,px_src,&px_dst);
    bmp.fill(bmp.bounds(),px_dst);
    canvas cvs(bmp.dimensions());
    cvs.initialize();
    draw::canvas(bmp,cvs);
    matrix xfrm = matrix::create_fit_to(sdim,(rectf)cvs.bounds());
    cvs.render_svg(image_stm,xfrm);
    image_stm.close();
    file_stream font_stm("..\\..\\ShareTech-Regular.ttf");
    canvas_text_info txt_inf;
    txt_inf.font_size = 30;
    txt_inf.text_sz(gfx::helpers::is_same<ega_palette<px_t>,pal_t>::value?"EGA Graphics":"CGA Graphics");
    txt_inf.ttf_font = &font_stm;
    cvs.text({5.f,bmp_rect.height()-20.f},txt_inf);
    px_src = color_t::white;
    vector_pixel vpx_dst;
    convert(px_src,&vpx_dst);
    cvs.stroke_paint_type(paint_type::none);
    cvs.fill_paint_type(paint_type::solid);
    cvs.fill_color(vpx_dst);
    cvs.transform(matrix::create_identity());
    cvs.render();
    dump_to_output(bmp,"..\\..\\output");
    //print_ascii(bmp,false);
    free(bmp.begin());
    font_stm.close();
    return 0;
}