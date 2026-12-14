#include "../../src/io/ppm_header.h"
#include "../util/test.h"

void test_ppm_header(void)
{
    unsigned char pixels[] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 10, 32, 0};
    const char header[] = "P6\n2 2\n255\n";
    char bytes[sizeof(header) + sizeof(pixels)] = {0};
    FILE *file = fmemopen_(bytes, sizeof(bytes), "w");
    assert_not_null(file);
    assert_long_equal(ppm_write_file(file, 2, 2, pixels), csErrorNone);
    assert_long_equal(ftell(file), sizeof(bytes) - 1);
    assert_long_equal(fclose_(file), 0);
    assert_long_equal(memcmp(bytes, header, sizeof(header) - 1), 0);
    assert_long_equal(memcmp(bytes + sizeof(header) - 1, pixels, sizeof(pixels)), 0);

    // In-place compaction must preserve the original blue component of each pixel.
    unsigned char bgra[] = {1, 2, 3, 255, 4, 5, 6, 255, 7, 8, 9, 255};
    unsigned char rgb[] = {3, 2, 1, 6, 5, 4, 9, 8, 7};
    ppm_bgra_to_rgb(bgra, 3, 1);
    assert_long_equal(memcmp(bgra, rgb, sizeof(rgb)), 0);
}
