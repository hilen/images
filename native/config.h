#define PLUTOVG_DISABLE_FONT_FACE_CACHE_LOAD
#define STBI_NO_STDIO
#define STBI_WRITE_NO_STDIO
#define STBI_NO_SIMD
#define STBI_NO_THREAD_LOCALS
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#define STBI_NO_FAILURE_STRINGS
#define STBI_MAX_DIMENSIONS 1000000
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define __STDC_NO_ATOMICS__ 1
#define malloc hl_alloc
#define realloc hl_resize
#define free hl_free
#define calloc hl_alloc_zero
#define memcmp __builtin_memcmp
#define memcpy __builtin_memcpy
#define memmove __builtin_memmove
#define memset __builtin_memset
#define memchr __builtin_memchr
#define strlen __builtin_strlen
#define strcmp __builtin_strcmp
#define strncmp __builtin_strncmp
#define strchr __builtin_strchr
#define abs __builtin_abs
#define fabs __builtin_fabs
#define fabsf __builtin_fabsf
#define sqrt __builtin_sqrt
#define pow __builtin_pow
#define log __builtin_log
#define log10 __builtin_log10
#define floor img_floor
#define ceil img_ceil
#define fmod img_mod
#define cos __builtin_cos
#define sin img_sin
#define atan2 __builtin_atan2
#define sqrtf(x) ((float)__builtin_sqrt(x))
#define floorf(x) ((float)img_floor(x))
#define ceilf(x) ((float)img_ceil(x))
#define roundf(x) ((float)img_round(x))
#define sinf(x) ((float)img_sin(x))
#define cosf(x) ((float)__builtin_cos(x))
#define tanf(x) ((float)__builtin_tan(x))
#define acosf(x) ((float)__builtin_acos(x))
#define atan2f(x,y) ((float)__builtin_atan2(x,y))
#define fmodf(x,y) ((float)img_mod(x,y))
#define powf(x,y) ((float)__builtin_pow(x,y))
#define logf(x) ((float)__builtin_log(x))
#define FLT_MAX 3.402823466e+38F
#define FLT_EPSILON 1.192092896e-7F
#define va_list __builtin_va_list
#define va_arg __builtin_va_arg
#define va_start __builtin_va_start
#define va_end __builtin_va_end
#define FLT_MIN 1.175494351e-38F
#define acos __builtin_acos
#define hypot __builtin_hypot
#define hypotf(x,y) ((float)__builtin_hypot(x,y))
#define expf(x) ((float)__builtin_exp(x))
#define lroundf(x) ((long)img_round(x))
#define labs __builtin_labs
#define isalpha(c) ((unsigned)(((c) | 32) - 'a') < 26)
#define isxdigit(c) ((unsigned)((c) - '0') < 10 || (unsigned)(((c) | 32) - 'a') < 6)
#define tolower(c) (isalpha(c) ? ((c) | 32) : (c))
#define qsort img_sort
#define bsearch img_find

typedef int (*ImgCompare)(const void *, const void *);

static void *img_find(const void *key, const void *base, size_t count, size_t size, ImgCompare cmp) {
    size_t start = 0;
    while (start < count) {
        size_t mid = start + (count - start) / 2;
        const uint8_t *item = (const uint8_t *)base + mid * size;
        int order = cmp(key, item);
        if (!order) return (void *)item;
        if (order < 0) count = mid;
        else start = mid + 1;
    }
    return NULL;
}

static void img_sort(void *base, size_t count, size_t size, ImgCompare cmp) {
    uint8_t *data = base;
    for (size_t gap = count / 2; gap; gap /= 2) {
        for (size_t i = gap; i < count; i++) {
            for (size_t j = i; j >= gap; j -= gap) {
                uint8_t *a = data + (j - gap) * size, *b = data + j * size;
                if (cmp(a, b) <= 0) break;
                for (size_t k = 0; k < size; k++) {
                    uint8_t value = a[k];
                    a[k] = b[k];
                    b[k] = value;
                }
            }
        }
    }
}

// Keep Clang from combining these calls into platform-specific math functions.
static __attribute__((noinline)) double img_sin(double x) { return __builtin_sin(x); }
static __attribute__((noinline)) double img_mod(double x, double y) { return __builtin_fmod(x, y); }
static __attribute__((noinline)) double img_floor(double x) { return __builtin_floor(x); }
static __attribute__((noinline)) double img_ceil(double x) { return __builtin_ceil(x); }
static __attribute__((noinline)) double img_round(double x) { return __builtin_round(x); }
