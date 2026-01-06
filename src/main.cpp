#include <cstdio>
#include <cstdlib>
#include <ctime>

#include "SDL3/SDL_surface.h"
#include "SDL3/SDL_timer.h"
#include <libpng16/png.h>

typedef struct {
    int width;
    int height;
    unsigned char *pixels; // RGBA, 4 bytes per pixel
} Image;

Image load_png(const char *filename) {
    Image img = {0};

    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        fprintf(stderr, "Failed to open %s\n", filename);
        return img;
    }

    unsigned char header[8];
    fread(header, 1, 8, fp);
    if (png_sig_cmp(header, 0, 8)) {
        fprintf(stderr, "Not a PNG file\n");
        fclose(fp);
        return img;
    }

    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png) {
        fclose(fp);
        return img;
    }

    png_infop info = png_create_info_struct(png);
    if (!info) {
        png_destroy_read_struct(&png, NULL, NULL);
        fclose(fp);
        return img;
    }

    if (setjmp(png_jmpbuf(png))) {
        fprintf(stderr, "libpng error\n");
        png_destroy_read_struct(&png, &info, NULL);
        fclose(fp);
        free(img.pixels);
        img.pixels = NULL;
        return img;
    }

    png_init_io(png, fp);
    png_set_sig_bytes(png, 8);

    png_read_info(png, info);

    img.width = png_get_image_width(png, info);
    img.height = png_get_image_height(png, info);
    png_byte color_type = png_get_color_type(png, info);
    png_byte bit_depth = png_get_bit_depth(png, info);

    if (bit_depth == 16)
        png_set_strip_16(png);

    if (color_type == PNG_COLOR_TYPE_PALETTE)
        png_set_palette_to_rgb(png);

    if (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8)
        png_set_expand_gray_1_2_4_to_8(png);

    if (png_get_valid(png, info, PNG_INFO_tRNS))
        png_set_tRNS_to_alpha(png);

    if (color_type == PNG_COLOR_TYPE_RGB || color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_PALETTE)
        png_set_filler(png, 0xFF, PNG_FILLER_AFTER);

    if (color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_GRAY_ALPHA)
        png_set_gray_to_rgb(png);

    png_read_update_info(png, info);

    int rowbytes = png_get_rowbytes(png, info);
    img.pixels = (unsigned char *)malloc(rowbytes * img.height);

    png_bytep *rows = (png_byte **)malloc(sizeof(png_bytep) * img.height);
    for (int y = 0; y < img.height; y++)
        rows[y] = img.pixels + y * rowbytes;

    png_read_image(png, rows);

    free(rows);
    png_destroy_read_struct(&png, &info, NULL);
    fclose(fp);

    return img;
}

int main() {
    puts("sdl3-png-benchmark");

    const int count = 64;

    {
        auto before = SDL_GetTicks();

        for (int i{0}; i < count; ++i) {
            auto surface = SDL_LoadPNG("test.png");
        }

        auto after = SDL_GetTicks();

        printf("SDL_LoadPNG : %ims\n", int(after - before));
    }

    {
        auto before = SDL_GetTicks();

        for (int i{0}; i < count; ++i) {
            auto image = load_png("test.png");
            auto surface = SDL_CreateSurfaceFrom(image.width, image.height, SDL_PIXELFORMAT_RGBA32, image.pixels, 0);
        }

        auto after = SDL_GetTicks();

        printf("libpng + SDL_CreateSurface : %ims\n", int(after - before));
    }

    return 0;
}
