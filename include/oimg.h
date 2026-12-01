#ifndef OIMG_H
#define OIMG_H

#include <stdint.h>

/* Open Image (OIMG) 64-byte header for Stage-2 / Kernel in OneNAND Block 2+ */
#define OIMG_MAGIC      0x474D494FU /* "OIMG" */
#define OIMG_VERSION    1U

typedef struct __attribute__((packed)) {
    uint32_t magic;        /* OIMG_MAGIC */
    uint32_t version;      /* OIMG_VERSION */
    uint32_t flags;        /* 0 = raw ARM binary */
    uint32_t load_addr;    /* Target SDRAM address */
    uint32_t entry_addr;   /* Entry point address */
    uint32_t payload_size; /* Size of payload bytes following this 64-byte header */
    uint32_t crc32;        /* IEEE 802.3 CRC32 of payload */
    uint32_t reserved[5];  /* Reserved (0) */
    char     name[16];     /* NUL-padded image name */
} oimg_header_t;

#endif /* OIMG_H */
