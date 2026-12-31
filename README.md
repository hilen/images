# Images

Read and resize images, encode photos, render vector graphics and generate
QR codes. The [public interface](export.hl) also supports animated GIF and
WebP images.

Keep [tooling](https://github.com/hilen/tooling) beside this checkout.
Run `make images` to prepare the portable C source. The build verifies
the source archives and puts dependency notices in `target/licenses`.
Run `make test` for the package tests.

The portable object contains the image codecs. The raster code uses the
stb readers and writers from PlutoVG. JPEG output keeps full color detail
at every quality setting. PNG input checks each chunk checksum. PlutoSVG
and PlutoVG render vector images. The build also includes libwebp and
Nayuki's QR Code generator.

The [consumer](tests/portable/main.hl) uses the version in its manifest.
Set `HILEN_REGISTRY` to a local registry with that binary release to test it.

The PNG encoder compresses each image once and copies the resulting
bytes into a Hilen array. The [image tests](src/images_tests.hl) check
transparent pixels and a full recording frame.
