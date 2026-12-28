/* The loads, once at the start. The original's bytes come from the player's file, and our
 * masks and pictures from the end of the NEX. */
#include <stdint.h>
#include <arch/zxn.h>

#include "file/file.h"
#include "mem/mem.h"
#include "spooge.h"
#include "game/data.h"
#include "game/pages.h"
#include "flow/flow.h"

/* The blocks of the tape, and where its loader puts them. */
static const struct {
    uint32_t pos;
    uint16_t at, len;
} blocks[4] = { { 8939, 0x5B00, 10304 }, { 19247, 0x8800, 20000 }, { 39251, 0xD620, 9000 }, { 48255, 0xF948, 1384 } };

uint8_t load_all(void)
{
    uint8_t n;
    uint16_t k;
    uint32_t left;

    for (n = 0; n != 4; ++n) {
        load_request.file = 0;
        load_request.pos = blocks[n].pos;
        load_request.len = blocks[n].len;
        load_request.page = PAGE_ORIG - 2 + (uint8_t)(blocks[n].at >> 13);
        load_request.off = blocks[n].at & 0x1FFF;
        if (sp_far8_ptr(orig_read, &load_request, SPO_PAGE_DISK))
            return 0;
    }
    if (sp_nex_data_seek(0UL - DATA_SIZE))
        return 0;
    left = DATA_SIZE;
    for (n = PAGE_DATA; left; ++n) {
        k = left > 8192 ? 8192 : (uint16_t)left;
        ZXN_WRITE_MMU3(n);
        if (sp_nex_data_read((void *)0x6000, k) != k)
            left = k + 1UL;
        left -= k;
        if (left == 1)
            break;
    }
    ZXN_WRITE_MMU3(11);
    return left != 1;
}
