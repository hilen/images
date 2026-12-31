static int64_t img_dimensions(uint32_t w, uint32_t h) {
    return w <= INT32_MAX && h <= INT32_MAX ? ((int64_t)w << 32) | h : 0;
}

static int64_t img_raster_size(const uint8_t *p, size_t n) {
    int w, h, channels;
    if (n > INT32_MAX || !stbi_info_from_memory(p, n, &w, &h, &channels)) return 0;
    return img_dimensions(w, h);
}

static uint32_t img_be32(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

int64_t img_png_size(const uint8_t *p, size_t n) {
    if (n > INT32_MAX || n < 8) return 0;
    size_t pos = 8;
    while (n - pos >= 12) {
        uint32_t length = img_be32(p + pos);
        if (length > n - pos - 12) return 0;
        const uint8_t *chunk = p + pos + 4;
        if (stbiw__crc32((uint8_t *)chunk, length + 4) != img_be32(chunk + length + 4)) return 0;
        pos += length + 12;
        if (!memcmp(chunk, "IEND", 4)) return pos == n && !length ? img_raster_size(p, n) : 0;
    }
    return 0;
}

int64_t img_jpeg_size(const uint8_t *p, size_t n) {
    return n >= 4 && p[n-2] == 255 && p[n-1] == 217 ? img_raster_size(p, n) : 0;
}

static bool img_raster_read(const uint8_t *p, size_t n, uint8_t *out, size_t len) {
    int w, h, channels;
    if (n > INT32_MAX) return false;
    uint8_t *rgba = stbi_load_from_memory(p, n, &w, &h, &channels, 4);
    if (!rgba) return false;
    bool ok = (uint64_t)w * h * 4 == len;
    if (ok) memcpy(out, rgba, len);
    stbi_image_free(rgba);
    return ok;
}

bool img_png_read(const uint8_t *p, size_t n, uint8_t *out, size_t len) {
    return img_raster_read(p, n, out, len);
}

bool img_jpeg_read(const uint8_t *p, size_t n, uint8_t *out, size_t len) {
    return img_raster_read(p, n, out, len);
}

typedef struct ImgSink {
    uint8_t *out;
    size_t capacity, used;
} ImgSink;

static void img_write(void *handle, void *chunk, int length) {
    ImgSink *sink = handle;
    if (length <= 0) return;
    if (sink->used <= sink->capacity && (size_t)length <= sink->capacity - sink->used)
        memcpy(sink->out + sink->used, chunk, length);
    sink->used += length;
}

int64_t img_jpeg_write(const uint8_t *p, size_t n, int32_t w, int32_t h, int32_t quality, uint8_t *out, size_t len) {
    if (w > 65535 || h > 65535 || (int64_t)w * h * 4 != n) return 0;
    ImgSink sink = {out, len, 0};
    return stbi_write_jpg_to_func(img_write, &sink, w, h, 4, p, quality) ? sink.used : 0;
}

int32_t img_qr(const uint8_t *p, size_t n, uint8_t *out, size_t len) {
    uint8_t data[qrcodegen_BUFFER_LEN_MAX], code[qrcodegen_BUFFER_LEN_MAX];
    if (!n || n > sizeof(data)) return 0;
    memcpy(data, p, n);
    if (!qrcodegen_encodeBinary(data, n, code, qrcodegen_Ecc_MEDIUM, 1, 40, qrcodegen_Mask_AUTO, false)) return 0;
    int side = qrcodegen_getSize(code);
    if ((size_t)side * side > len) return 0;
    for (int y = 0; y < side; y++)
        for (int x = 0; x < side; x++)
            out[y * side + x] = qrcodegen_getModule(code, x, y);
    return side;
}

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
        img_dimensions(ceilf(w), ceilf(h)) : 0;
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

int64_t img_webp_size(const uint8_t *p, size_t n) {
    int w, h;
    return WebPGetInfo(p, n, &w, &h) ? img_dimensions(w, h) : 0;
}

ImgWebp img_webp_open(const uint8_t *p, size_t n) {
    WebPData data = {p, n};
    return WebPAnimDecoderNew(&data, NULL);
}

int64_t img_webp_info(ImgWebp dec) {
    WebPAnimInfo info;
    return WebPAnimDecoderGetInfo(dec, &info) ? img_dimensions(info.frame_count, info.loop_count) : 0;
}

int64_t img_webp_next(ImgWebp dec, uint8_t *out, size_t len) {
    WebPAnimInfo info;
    int timestamp;
    uint8_t *rgba;
    if (!WebPAnimDecoderGetInfo(dec, &info) || (uint64_t)info.canvas_width * info.canvas_height * 4 != len ||
        !WebPAnimDecoderGetNext(dec, &rgba, &timestamp)) return -1;
    __builtin_memcpy(out, rgba, len);
    return timestamp;
}

void img_webp_close(ImgWebp dec) {
    WebPAnimDecoderDelete(dec);
}

typedef struct EncodedImage {
    uint8_t *bytes;
    size_t size;
    bool webp;
} EncodedImage;

ImgEncoded img_png_encode(const uint8_t *p, size_t n, int32_t w, int32_t h) {
    if (w <= 0 || h <= 0 || n > 268435456 || (int64_t)w * h != n / 4 || n % 4) return NULL;
    EncodedImage *data = malloc(sizeof(*data));
    if (!data) return NULL;
    int length = 0;
    data->bytes = stbi_write_png_to_mem(p, w * 4, w, h, 4, &length);
    if (!data->bytes || length <= 0 || length > 268435456) {
        free(data->bytes);
        free(data);
        return NULL;
    }
    data->size = length;
    data->webp = false;
    return data;
}

ImgEncoded img_webp_encode(const uint8_t *p, size_t n, int32_t w, int32_t h) {
    if ((int64_t)w * h != n / 4) return NULL;
    EncodedImage *data = malloc(sizeof(*data));
    if (!data) return NULL;
    uint8_t *bytes = NULL;
    data->size = WebPEncodeLosslessRGBA(p, w, h, w * 4, &bytes);
    if (!data->size) {
        free(data);
        return NULL;
    }
    data->bytes = bytes;
    data->webp = true;
    return data;
}

int64_t img_encoded_size(ImgEncoded handle) {
    return ((EncodedImage *)handle)->size;
}

bool img_encoded_copy(ImgEncoded handle, uint8_t *out, size_t len) {
    EncodedImage *data = handle;
    if (len != data->size) return false;
    __builtin_memcpy(out, data->bytes, len);
    return true;
}

void img_encoded_drop(ImgEncoded handle) {
    EncodedImage *data = handle;
    if (data->webp) WebPFree(data->bytes);
    else free(data->bytes);
    free(handle);
}
