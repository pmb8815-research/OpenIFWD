#ifndef OPENIFWD_DFFS_H
#define OPENIFWD_DFFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* IFS XSR2 + FAT16 geometry (PMB8815 / GT-S5222) */
#define IFS_XSR2_SECTORS_PER_BLOCK  240U
#define IFS_XSR2_LOGICAL_BLOCKS     623U
#define IFS_FAT16_TOTAL_SECTORS     (IFS_XSR2_LOGICAL_BLOCKS * IFS_XSR2_SECTORS_PER_BLOCK) /* 149520 */
#define IFS_FAT16_IMAGE_SIZE        ((size_t)IFS_FAT16_TOTAL_SECTORS * 512U) /* 76554240 */

#define IFS_PART_START_BLOCK        340U
#define IFS_PART_BLOCK_COUNT        638U

/* Initialize a blank 76,554,240-byte KFAT0 FAT16 volume. */
int dffs_init_empty_fat16(uint8_t *img, size_t img_size);

/* Validate that img starts with a matching KFAT0 FAT16 BPB. */
bool dffs_is_valid_fat16_bpb(const uint8_t *img, size_t img_size);

/* Parse an IDF@ (DFFS) container and write/update all ELIF entries in img.
 * Returns 0 on success, -1 on error. */
int dffs_apply_idf(uint8_t *img, size_t img_size,
                   const uint8_t *idf, size_t idf_len);

/* Build a 2048-byte main + 64-byte spare XSR2 page 0 header.
 * For free/erased pool blocks, pass lbn = 0xFFFFFFFF, gen = 0xFFFFFFFF. */
void dffs_build_xsr2_p00(uint8_t *main_2048, uint8_t *spare_64,
                         uint32_t lbn, uint32_t gen,
                         uint32_t erase_cnt, uint32_t active);

/* Build a 64-byte spare area for an XSR2 data page (pages 1..60).
 * sec_base is the first sector index in the logical block (0, 4, ..., 236). */
void dffs_build_xsr2_data_spare(uint8_t *spare_64, uint8_t sec_base);

#ifdef __cplusplus
}
#endif

#endif /* OPENIFWD_DFFS_H */
