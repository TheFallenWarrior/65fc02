/**
 * 65FC02
 * by TheFallenWarrior
 * Licensed under the MIT license
 */

#ifndef _65FC_MEMORY_H
#define _65FC_MEMORY_H

#include <stdint.h>

// Definition of a memory region.
typedef struct{
	uint16_t size;  // Length of memory region in bytes
	void    *addr;  // Pointer to region in host's memory
	uint8_t  mode;  // Region attribute flags
    uint8_t (*rhook)(uint16_t addr);             // Read callback for MMIO
    void (*whook)(uint16_t addr, uint8_t byte);  // Write callback
} MemoryRegion;

enum _memory_map_modes {
    MM_READ    = 0x01,  // Reads come from backing memory
    MM_WRITE   = 0x02,  // Writes go to backing memory
    MM_PULLDN  = 0x04,  // Unmapped reads return 0 (pulled down when not driven)
    MM_READBC  = 0x08,  // Read bus conflict between ROM and MMIO
    MM_WRITEBC = 0x10,  // Write bus conflict between CPU and ROM/MMIO
    MM_DYNAMIC = 0x20,  // Backing memory was malloc'd
    MM_OPENBUS = 0x00,  // Floating bus lines: not readable, not writeable, not pulled down
};

uint8_t initMemory(MemoryRegion *map, uint8_t mapLen, uint8_t addrSpc);
void deinitMemory();
uint8_t readMemory(uint16_t guestAddr);
uint8_t readMemoryZp(uint8_t guestAddr);
uint16_t readMemory16(uint16_t guestAddr);
uint16_t readMemoryZp16(uint8_t guestAddr);
void writeMemory(uint16_t guestAddr, uint8_t byte);

#endif