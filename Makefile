.DEFAULT_GOAL := images
include ../tooling/portable.mk

HILEN_TEST_COMPILER ?= hl
INPUT = target/input
vg_url = https://codeload.github.com/sammycage/plutovg/tar.gz/bbd91f0d06a71491691b36330f29dffa4af87ccf
vg_hash = 19edc7777470bd5737526a6a339ea518892861960cf3563572d5847dd007ccdc
svg_url = https://codeload.github.com/sammycage/plutosvg/tar.gz/fd8a080b3d0bccc41f1ae708d3785e7f08398a58
svg_hash = 2194ea7a2c2313410e0e69960c29d21cb082fea49e7db6dacd8ae708add72ccb
qr_url = https://codeload.github.com/nayuki/QR-Code-generator/tar.gz/720f62bddb7226106071d4728c292cb1df519ceb
qr_hash = d80795686f3e58448c7b76830bb5c40847b7eaae1996c28f0422a029b66c2bb0
webp_url = https://codeload.github.com/webmproject/libwebp/tar.gz/4fa21912338357f89e4fd51cf2368325b59e9bd9
webp_hash = 923f3382a47a2af185c3240c954cf004428b237bd7317413a95146d01eb4b94b

$(INPUT)/%.tar.gz:
	mkdir -p $(@D)
	curl -fsSL --retry 2 "$($*_url)" -o $@.part
	printf '%s  %s\n' "$($*_hash)" $@.part | shasum -a 256 -c -
	mv $@.part $@

$(INPUT)/%/.ready: $(INPUT)/%.tar.gz
	mkdir -p $(@D)
	printf '%s  %s\n' "$($*_hash)" $< | shasum -a 256 -c -
	tar xzf $< -C $(@D) --strip-components=1
	touch $@

.PHONY: images test
images: native/engine.c
	mkdir -p target/licenses
	cp $(INPUT)/vg/LICENSE target/licenses/plutovg
	cp $(INPUT)/vg/source/FTL.TXT target/licenses/freetype
	cp $(INPUT)/svg/LICENSE target/licenses/plutosvg
	cp $(INPUT)/webp/COPYING $(INPUT)/webp/PATENTS target/licenses/
	sed -n '1,/^ \*\//p' $(INPUT)/qr/c/qrcodegen.c > target/licenses/qrcodegen

native/engine.c: Makefile native/config.h native/prepare.sh native/bindings.c ../tooling/portable.mk $(addprefix $(INPUT)/,vg/.ready svg/.ready qr/.ready webp/.ready)
	cd $(INPUT) && sh ../../native/prepare.sh
	$(call portable_source,$(INPUT),-Ivg/include -Ivg/source -Isvg/source -Iwebp -Iwebp/src -Iqr/c -Wno-macro-redefined)
	printf '%s\n' '#include "../std/core.h"' '#include <limits.h>' '#include <stdatomic.h>' > $(INPUT)/engine.c
	cat $(INPUT)/library.c >> $(INPUT)/engine.c
	mv $(INPUT)/engine.c $@

test: images
	"$(HILEN_TEST_COMPILER)" test .
