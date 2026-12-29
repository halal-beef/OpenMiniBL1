#pragma once
#include <stdbool.h>

void detect_and_patch_decrypted_epbl(void);
bool load_epbl_usb(void);
bool load_epbl_ufs(uint32_t host);
void jump_to_epbl(void);