#include <images.h>

// Universal Hilen objects compile without platform system headers.
extern void *malloc(size_t);
extern void free(void *);

typedef struct {
    void *opaque;
    uint32_t version, width, height, format, flags, entries, error;
    char message[64];
} ImgPng;
extern int png_image_begin_read_from_memory(ImgPng *, const void *, size_t);
extern int png_image_finish_read(ImgPng *, const void *, void *, int32_t, void *);
extern void png_image_free(ImgPng *);
extern int png_image_write_to_memory(ImgPng *, void *, size_t *, int, const void *, int32_t, const void *);

static int64_t img_dimensions(uint32_t w, uint32_t h) {
    return w <= INT32_MAX && h <= INT32_MAX ? ((int64_t)w << 32) | h : 0;
}

int64_t img_png_size(const uint8_t *p, size_t n) {
    ImgPng png = {.version = 1};
    int ok = png_image_begin_read_from_memory(&png, p, n);
    png_image_free(&png);
    return ok ? img_dimensions(png.width, png.height) : 0;
}

bool img_png_read(const uint8_t *p, size_t n, uint8_t *out, size_t len) {
    ImgPng png = {.version = 1};
    int ok = png_image_begin_read_from_memory(&png, p, n);
    png.format = 3;
    ok = ok && (uint64_t)png.width * png.height == len / 4 &&
         png_image_finish_read(&png, NULL, out, 0, NULL);
    png_image_free(&png);
    return ok;
}

int64_t img_png_write(const uint8_t *p, size_t n, int32_t w, int32_t h, uint8_t *out, size_t len) {
    ImgPng png = {.version = 1, .width = w, .height = h, .format = 3};
    if ((int64_t)w * h != n / 4) return 0;
    return png_image_write_to_memory(&png, len ? out : NULL, &len, 0, p, 0, NULL) ? len : 0;
}

extern void *tjInitDecompress(void);
extern void *tjInitCompress(void);
extern int tjDestroy(void *);
extern int tjDecompressHeader3(void *, const uint8_t *, unsigned long, int *, int *, int *, int *);
extern int tjDecompress2(void *, const uint8_t *, unsigned long, uint8_t *, int, int, int, int, int);
extern unsigned long tjBufSize(int, int, int);
extern int tjCompress2(void *, const uint8_t *, int, int, int, int, uint8_t **, unsigned long *, int, int, int);
enum { IMG_RGBA = 7, IMG_STOP_ON_WARNING = 8192, IMG_NO_REALLOC = 1024 };

int64_t img_jpeg_size(const uint8_t *p, size_t n) {
    void *tj = tjInitDecompress();
    if (!tj) return 0;
    int w, h, sampling, space;
    int status = tjDecompressHeader3(tj, p, n, &w, &h, &sampling, &space);
    tjDestroy(tj);
    return status == 0 ? img_dimensions(w, h) : 0;
}

bool img_jpeg_read(const uint8_t *p, size_t n, uint8_t *out, size_t len) {
    void *tj = tjInitDecompress();
    if (!tj) return false;
    int w, h, sampling, space;
    bool ok = tjDecompressHeader3(tj, p, n, &w, &h, &sampling, &space) == 0 &&
              (int64_t)w * h == len / 4 &&
              tjDecompress2(tj, p, n, out, w, 0, h, IMG_RGBA, IMG_STOP_ON_WARNING) == 0;
    tjDestroy(tj);
    return ok;
}

int64_t img_jpeg_write(const uint8_t *p, size_t n, int32_t w, int32_t h, int32_t quality, uint8_t *out, size_t len) {
    if (!len) return tjBufSize(w, h, 0);
    if ((int64_t)w * h != n / 4 || len < tjBufSize(w, h, 0)) return 0;
    void *tj = tjInitCompress();
    if (!tj) return 0;
    unsigned long size = len;
    int status = tjCompress2(tj, p, w, 0, h, IMG_RGBA, &out, &size, 0, quality, IMG_NO_REALLOC);
    tjDestroy(tj);
    return status == 0 ? size : 0;
}

extern void *plutosvg_document_load_from_data(const char *, int, float, float, void (*)(void *), void *);
extern float plutosvg_document_get_width(const void *);
extern float plutosvg_document_get_height(const void *);
extern void *plutosvg_document_render_to_surface(const void *, const char *, int, int, const void *, void *, void *);
extern void plutosvg_document_destroy(void *);
extern void plutovg_surface_destroy(void *);
extern unsigned char *plutovg_surface_get_data(const void *);
extern void plutovg_convert_argb_to_rgba(unsigned char *, const unsigned char *, int, int, int);

ImgVector img_svg_open(const uint8_t *p, size_t n) {
    if (!p || !n || n > INT32_MAX) return NULL;
    // PlutoSVG reads attributes from the source buffer on every draw.
    char *source = malloc(n);
    if (!source) return NULL;
    __builtin_memcpy(source, p, n);
    return plutosvg_document_load_from_data(source, n, -1, -1, free, source);
}

int64_t img_svg_size(ImgVector doc) {
    float w = plutosvg_document_get_width(doc), h = plutosvg_document_get_height(doc);
    return w > 0 && h > 0 && w < 0x1p31f && h < 0x1p31f ?
        img_dimensions(__builtin_ceilf(w), __builtin_ceilf(h)) : 0;
}

bool img_svg_render(ImgVector doc, int32_t w, int32_t h, uint8_t *out, size_t len) {
    if ((int64_t)w * h != len / 4) return false;
    void *s = plutosvg_document_render_to_surface(doc, NULL, w, h, NULL, NULL, NULL);
    if (!s) return false;
    plutovg_convert_argb_to_rgba(out, plutovg_surface_get_data(s), w, h, w * 4);
    plutovg_surface_destroy(s);
    return true;
}

void img_svg_close(ImgVector doc) {
    plutosvg_document_destroy(doc);
}

typedef struct { int version, width; unsigned char *data; } ImgQr;
extern ImgQr *QRcode_encodeData(int, const unsigned char *, int, int);
extern void QRcode_free(ImgQr *);

int32_t img_qr(const uint8_t *p, size_t n, uint8_t *out, size_t len) {
    if (n > INT32_MAX) return 0;
    ImgQr *qr = QRcode_encodeData(n, p, 0, 1);
    if (!qr) return 0;
    int side = qr->width;
    if ((size_t)side * side <= len) __builtin_memcpy(out, qr->data, side * side);
    else side = 0;
    QRcode_free(qr);
    return side;
}

typedef struct { const uint8_t *bytes; size_t length; } ImgData;
typedef struct { uint32_t width, height, loops, background, count, pad[4]; } ImgInfo;
extern int WebPGetInfo(const uint8_t *, size_t, int *, int *);
extern void *WebPAnimDecoderNewInternal(const ImgData *, const void *, int);
extern int WebPAnimDecoderGetInfo(const void *, ImgInfo *);
extern int WebPAnimDecoderGetNext(void *, uint8_t **, int *);
extern void WebPAnimDecoderDelete(void *);
extern size_t WebPEncodeLosslessRGBA(const uint8_t *, int, int, int, uint8_t **);
extern void WebPFree(void *);

int64_t img_webp_size(const uint8_t *p, size_t n) {
    int w, h;
    return WebPGetInfo(p, n, &w, &h) ? img_dimensions(w, h) : 0;
}

ImgWebp img_webp_open(const uint8_t *p, size_t n) {
    ImgData data = {p, n};
    return WebPAnimDecoderNewInternal(&data, NULL, 0x0107);
}

int64_t img_webp_info(ImgWebp dec) {
    ImgInfo info;
    return WebPAnimDecoderGetInfo(dec, &info) ? img_dimensions(info.count, info.loops) : 0;
}

int64_t img_webp_next(ImgWebp dec, uint8_t *out, size_t len) {
    ImgInfo info;
    int timestamp;
    uint8_t *rgba;
    if (!WebPAnimDecoderGetInfo(dec, &info) || (uint64_t)info.width * info.height * 4 != len ||
        !WebPAnimDecoderGetNext(dec, &rgba, &timestamp)) return -1;
    __builtin_memcpy(out, rgba, len);
    return timestamp;
}

void img_webp_close(ImgWebp dec) {
    WebPAnimDecoderDelete(dec);
}

ImgEncoded img_webp_encode(const uint8_t *p, size_t n, int32_t w, int32_t h) {
    if ((int64_t)w * h != n / 4) return NULL;
    ImgData *data = malloc(sizeof(*data));
    if (!data) return NULL;
    uint8_t *bytes = NULL;
    data->length = WebPEncodeLosslessRGBA(p, w, h, w * 4, &bytes);
    if (!data->length) {
        free(data);
        return NULL;
    }
    data->bytes = bytes;
    return data;
}

int64_t img_encoded_size(ImgEncoded handle) {
    return ((ImgData *)handle)->length;
}

bool img_encoded_copy(ImgEncoded handle, uint8_t *out, size_t len) {
    ImgData *data = handle;
    if (len != data->length) return false;
    __builtin_memcpy(out, data->bytes, len);
    return true;
}

void img_encoded_drop(ImgEncoded handle) {
    WebPFree((void *)((ImgData *)handle)->bytes);
    free(handle);
}
