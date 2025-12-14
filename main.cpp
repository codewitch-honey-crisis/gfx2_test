#include <gfx.hpp>  // graphics library
#include "plutovg-stb-image-write.h"
#include "plutovg-stb-image.h"
#define TIGER_TVG_IMPLEMENTATION
#include "tiger_tvg.h"
#define TIGER_SVG_IMPLEMENTATION
#include "tiger_svg.h"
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
template<typename Source>
static gfx_result dump_to_output(Source& source, const char* base_name) {
    using pixel_t = typename Source::pixel_type;
    char name[1024];
    
    if(gfx::helpers::is_same<pixel_t,rgba_pixel<32>>::value) {
        // STB imate writers use a different pixel format
        convert_rgba_to_bgra(source.begin(),source.begin(),source.dimensions().width,source.dimensions().height);
        strcpy(name,base_name);
        strcat(name,".png");
        if (0 == stbi_write_png(name, source.dimensions().width,
                                source.dimensions().height, 4, source.begin(), 0)) {
            puts("PNG write failed");
            return gfx_result::io_error;
        }
        strcpy(name,base_name);
        strcat(name,".jpg");
        if (0 == stbi_write_jpg(name, source.dimensions().width,
                                source.dimensions().height, 4, source.begin(), 100)) {
            puts("JPG write failed");
            return gfx_result::io_error;
        }
        puts("Wrote output images");
    } else {
        auto bmp2=create_bitmap<rgba_pixel<32>>(source.dimensions());
        bmp2.clear(source.bounds());
        draw::bitmap(bmp2,bmp2.bounds(),source,source.bounds());
        // STB imate writers use a different pixel format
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
    } 
    return gfx_result::success;
}
extern "C" int main(int argc, char** argv) {
    const char* input_img = "..\\..\\tiger.svg";
    const char* input_fnt = "..\\..\\Impact_Label.ttf";
    const float scale = 1; // 1x scaling
    // open the SVG/TVG file
    const char ext_char = *(input_img+strlen(input_img)-3);
    const bool is_tvg= ext_char =='t' || ext_char == 'T';
    file_stream img_fs(input_img);
    file_stream txt_fs(input_fnt);
    using pal_t =//palette<pixel_t,pixel_t>;
        ega_palette<rgba_pixel<32>,true>;
    pal_t pal;
    
    // defined the bitmap, and color enum
    using txt_t = bitmap<typename pal_t::pixel_type,pal_t>;
    //using txt_col = color<typename txt_t::pixel_type>;
    // create a 64x64 bitmap
    txt_t txt = create_bitmap<typename txt_t::pixel_type,pal_t>({64,64},malloc,&pal);
    // make it yellow
    txt.fill(txt.bounds(), pal_t::dark_gray);
    // create a canvas the same dimensions as the bitmap
    canvas tcvs(txt.dimensions());
    tcvs.initialize();
    // bind the canvas to the bitmap at (0,0) 
    draw::canvas(txt,spoint16::zero(),tcvs);
    sizef tdim;
    // get the dimensions of the svg
    canvas::svg_dimensions(img_fs,&tdim);
    // render the SVG/TVG to the canvas (scaling to fit)
    matrix txfrm = matrix::create_fit_to(tdim ,rectf(0,0,txt.dimensions().width-1,txt.dimensions().height-1));
    //txfrm.rotate(math::deg2rad(-15));
    tcvs.render_svg(img_fs,txfrm);
    tcvs.deinitialize();
    dump_to_output(txt,"..\\..\\texture");
    // change the following to use the different read/write methods:
  
    using pixel_t =  //vector_pixel; // aligned callbacks) works
                    //rgb_pixel<24>; // (callbacks, not direct) no alpha WORKS
                    //rgb_pixel<16>; // (direct RGB16) WORKS
                    rgba_pixel<32>; // (direct RGBA32) WORKS
                    //rgb_pixel<18>; // unaligned (use callbacks, not direct) WORKS
                    //gsc_pixel<4>; // callbacks - correct
                    //indexed_pixel<4>; // callbacks, correct, slow, uses indexed color matching. change palette below to ega_palette

    
    
    // declare the X11 color enumeration for pixel_t
    //using color_t = color<pixel_t>;
    using vcolor_t = color<vector_pixel>;
    // get the dimensions of the SVG
    sizef dim;
    gfx_result r;//=is_tvg?canvas::tvg_dimensions(img_fs,&dim):canvas::svg_dimensions(img_fs,&dim);
    // if(r!=gfx_result::success) {
    //     printf("ERROR: %d\n",(int)r);    
    //     return 1;
    // }
    // float aspect = dim.aspect_ratio();
    dim = {200,200};
    // create a bitmap of that size
    auto bmp = create_bitmap<pixel_t,pal_t>(size16(dim.width*scale,dim.height*scale),::malloc,&pal);
    bmp.clear(bmp.bounds());
    // fill the bitmap with the transparent color
    pixel_t px;
    px = color<decltype(bmp)::pixel_type>::white;
    
    //px.channel<0>(15);
    bmp.fill(bmp.bounds(),px);
    
    // bind a vector drawing canvas to the bitmap
    canvas cvs(bmp.dimensions());
    cvs.initialize();
    draw::canvas(bmp,spoint16(0,0), cvs);
    rectf img_rect(0,0,cvs.dimensions().width-1,cvs.dimensions().height-1);
    // render the SVG/TVG to the canvas
    // matrix transform = matrix::create_fit_to(dim ,img_rect);
    // //transform.rotate(math::deg2rad(-21));
    // canvas_style style = cvs.style();
    // r=is_tvg?cvs.render_tvg(img_fs,transform):cvs.render_svg(img_fs,transform);
    // if(r!=gfx_result::success) {
    //     printf("ERROR: %d\n",(int)r);    
    //     return 1;
    // }
    //img_fs.close(); // close the file
    // reset the style
    //cvs.rectangle(img_rect.inflate(-20,-20));
    //const_bitmap<typename txt_t::pixel_type> ctxt=txt;
    texture t;
    texture::create_from(txt,&t);
    t.transform = matrix::create_identity();
    t.transform.rotate_inplace(math::deg2rad(15));
    t.type = texture_type::tiled;
    cvs.fill_texture(t);
    canvas_text_info txt_inf;
    txt_inf.ttf_font=&txt_fs;
    txt_inf.text_sz("AMD");
    txt_inf.font_size = 100.f;
    txt_inf.ttf_font_face = 0;
    cvs.transform(matrix::create_rotate(math::deg2rad(-15)));
    cvs.font_size(txt_inf.font_size);
    cvs.text({-15.f,140.f},txt_inf); // I used 0,100 here so that the text will be positioned inside the canvas
    cvs.render();
    // if the pixel format is RGBA8888, save it to a png and jpg. otherwise dump it in ascii
    dump_to_output(bmp,"..\\..\\output");
    img_fs.close();
    txt_fs.close();
    free(bmp.begin());
    free(txt.begin());
    return 0;
}
