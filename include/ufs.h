#pragma once

#include <stdint.h>
#include <stdbool.h>

#define UFS_BLOCK_SIZE 4096
#define UFS_BOOT_LUN 0xB0

bool prepare_ufs(uint32_t host);
void cancel_transfer_slot(uint32_t host, uint32_t slot);
uint32_t ufs_read(uint32_t slot, uint32_t tag, uint32_t lun, void *destination, uint32_t lba, uint32_t block_count, uint32_t block_size);