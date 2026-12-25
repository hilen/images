#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

int64_t img_png_size(const uint8_t *, size_t);
bool img_png_read(const uint8_t *, size_t, uint8_t *, size_t);
int64_t img_png_write(const uint8_t *, size_t, int32_t, int32_t, uint8_t *, size_t);
int64_t img_jpeg_size(const uint8_t *, size_t);
bool img_jpeg_read(const uint8_t *, size_t, uint8_t *, size_t);
int64_t img_jpeg_write(const uint8_t *, size_t, int32_t, int32_t, int32_t, uint8_t *, size_t);

typedef void *ImgVector;
ImgVector img_svg_open(const uint8_t *, size_t);
int64_t img_svg_size(ImgVector);
bool img_svg_render(ImgVector, int32_t, int32_t, uint8_t *, size_t);
void img_svg_close(ImgVector);
int32_t img_qr(const uint8_t *, size_t, uint8_t *, size_t);

typedef void *ImgWebp;
typedef void *ImgEncoded;
int64_t img_webp_size(const uint8_t *, size_t);
ImgWebp img_webp_open(const uint8_t *, size_t);
int64_t img_webp_info(ImgWebp);
int64_t img_webp_next(ImgWebp, uint8_t *, size_t);
void img_webp_close(ImgWebp);
ImgEncoded img_webp_encode(const uint8_t *, size_t, int32_t, int32_t);
int64_t img_encoded_size(ImgEncoded);
bool img_encoded_copy(ImgEncoded, uint8_t *, size_t);
void img_encoded_drop(ImgEncoded);
