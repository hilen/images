set -eu
mkdir -p headers
cd headers
touch inttypes.h assert.h stdlib.h stdio.h string.h stdint.h stddef.h stdbool.h limits.h math.h float.h ctype.h stdarg.h stdatomic.h setjmp.h
cd ..
cp ../../native/config.h inputs.c
sed -e 's/subsample = quality <= 90 ? 1 : 0;/subsample = 0;/' \
    -e '/static unsigned int stbiw__zlib_countm(/,/^}/s/   int i;/   if (limit >= 258 \&\& !memcmp(a, b, 258)) return 258; int i;/' \
    vg/source/plutovg-stb-image-write.h > plutovg-stb-image-write.h
for unit in vg/source/*.c svg/source/plutosvg.c; do
    case "$unit" in
        *surface.c) sed '/^plutovg_surface_t\* plutovg_surface_load_from_image_file(/,/^}/d; /^bool plutovg_surface_write_to_png(/,/^}/d; /^bool plutovg_surface_write_to_jpg(/,/^}/d' "$unit" ;;
        *font.c) sed '/^plutovg_font_face_t\* plutovg_font_face_load_from_file(/,/^}/d; s/plutovg_font_face_load_from_file([^;]*);/NULL;/' "$unit" ;;
        *plutosvg.c) sed '/^static bool plutosvg_load_file(/,/^}/d; /^plutosvg_document_t\* plutosvg_document_load_from_file(/,/^}/d' "$unit" ;;
        *ft-raster.c) sed -e 's/pvg_ft_jmp_buf  jump_buffer;/int overflow;/' \
            -e 's/pvg_ft_longjmp( ras.jump_buffer, 1 );/{ ras.overflow = 1; return NULL; }/' \
            -e '/PCell  cell = gray_find_cell/a\
      if (!cell) return;
' -e 's/if ( pvg_ft_setjmp( ras.jump_buffer ) == 0 )/ras.overflow = 0;/' \
            -e '/gray_convert_glyph_inner( RAS_ARG )/,/^  }/s/^    else$/    if (ras.overflow)/' "$unit" ;;
        *) cat "$unit" ;;
    esac
    echo
done >> inputs.c
cat >> inputs.c <<'EOF'
#include "qrcodegen.c"
#include "src/dsp/cpu.h"
#undef WEBP_DSP_INIT
// The portable build has a fixed CPU configuration and shares tables across callers.
#define WEBP_DSP_INIT(func) do { \
    static int state; \
    int expected = 0; \
    if (__atomic_compare_exchange_n(&state, &expected, 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) { \
        func(); \
        __atomic_store_n(&state, 2, __ATOMIC_RELEASE); \
    } else { \
        while (__atomic_load_n(&state, __ATOMIC_ACQUIRE) != 2) {} \
    } \
} while (0)
EOF
for unit in webp/src/dec/*.c webp/src/dsp/*.c webp/src/utils/*.c webp/src/enc/*.c webp/src/demux/*.c webp/sharpyuv/*.c; do
    case "$unit" in
        *neon*|*mips*|*msa*|*_sse*|*avx*|*sharpyuv_cpu.c) continue ;;
    esac
    prefix=$(basename "$unit" .c)
    names="DoFilter GetPSNR InitMemBuffer MakeARGB32 NearLossless ParseVP8X RemapMemBuffer ResetSegmentHeader TrueMotion clip ColorCodeToMultipliers ColorTransformDelta MemDataSize Shift clip1 clip_8b kAcTable kBModesProba kDcTable kZigzag MemBuffer"
    case "$unit" in *histogram_enc.c) names="$names RED BLUE ALPHA" ;; esac
    for name in $names; do echo "#define $name ${prefix}_$name"; done
    printf '#include "%s"\n' "$unit"
    for name in $names; do echo "#undef $name"; done
    sed -nE 's/^#define ([A-Za-z0-9_]+).*/#undef \1/p' "$unit"
done >> inputs.c
echo "VP8CPUInfo SharpYuvGetCPUInfo = NULL;" >> inputs.c
cat ../../native/bindings.c >> inputs.c
