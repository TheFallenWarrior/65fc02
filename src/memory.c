/**
 * 65FC02
 * by TheFallenWarrior
 * Licensed under the MIT license
 */

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "memory.h"

/* Total size of addressable memory in kilobytes.
   Valid values:
	4:  for 6503, 6505, 6506, 6513, and 6515;
	8:  for 6504, 6507, and 6514;
	64: for 6501, 6502, and 6512. */
static uint8_t addrSpace;

static MemoryRegion *memoryMap;
static uint8_t memoryMapLen;

// Data bus buffer for open bus emulation
static uint8_t dataBus;

// Check if memory map is valid and malloc dynamic regions
uint8_t initMemory(MemoryRegion *map, uint8_t mapLen, uint8_t addrSpc){
	uint32_t memTotal = 0;
	void *tmp;
	uint8_t i, failed = 0;

	memoryMap = map;
	memoryMapLen = mapLen;
	addrSpace = addrSpc;

	if(
		addrSpace != 4  &&
		addrSpace != 8  &&
		addrSpace != 64
	) return 1;

	for(i=0;i<memoryMapLen;++i){
		memTotal += memoryMap[i].size;

		if((memoryMap[i].mode&MM_DYNAMIC) && !memoryMap[i].addr){
			tmp = malloc(memoryMap[i].size);
			if(!tmp){
				failed = 1;
				break;
			} memoryMap[i].addr = tmp;
		}
	}

	// The cast to uint32_t is needed because int might be 16-bit
	if(!failed && memTotal == (uint32_t)addrSpace*1024) return 0;

	deinitMemory();
	return 1;
}

void deinitMemory(){
	int i;
	for(i=0;i<memoryMapLen;++i){
		if((memoryMap[i].mode&MM_DYNAMIC) && memoryMap[i].addr){
			free(memoryMap[i].addr);
			memoryMap[i].addr = NULL;
		}
	}
}

// Get host memory address from guest memory address
static void *unmapMemory(uint16_t guestAddr, uint8_t *mode){
	uint32_t memCount = 0;
	uint8_t i;

	switch(addrSpace){
		case 4:
		guestAddr = guestAddr & 0x0fff;
		break;

		case 8:
		guestAddr = guestAddr & 0x1fff;
	}

	for(i=0;i<memoryMapLen;++i){
		if((memCount+memoryMap[i].size) > guestAddr){
			*mode = memoryMap[i].mode;
			
			if(!memoryMap[i].addr) return NULL;
			else return ((uint8_t*)memoryMap[i].addr + (guestAddr-memCount));
		}
		memCount += memoryMap[i].size;
	}

	*mode = MM_OPENBUS;
	return NULL;
}

uint8_t readMemory(uint16_t guestAddr){
	uint8_t mode;
	uint8_t *addr;

	addr = unmapMemory(guestAddr, &mode);

	if(mode&MM_READ && addr)
		return (dataBus = *addr);

	if(mode&MM_PULLDN)
		return (dataBus = 0);

	return dataBus;
}

uint8_t readMemoryZp(uint8_t guestAddr){
	return readMemory(guestAddr);
}

uint16_t readMemory16(uint16_t guestAddr){
	return readMemory(guestAddr) | (uint16_t)(readMemory(1+guestAddr) << 8);
}

uint16_t readMemoryZp16(uint8_t guestAddr){
	return readMemoryZp(guestAddr) | (uint16_t)(readMemoryZp(1+guestAddr) << 8);
}

void writeMemory(uint16_t guestAddr, uint8_t byte){
	uint8_t mode;
	uint8_t *addr;

	addr = unmapMemory(guestAddr, &mode);
	dataBus = byte;

	if(!addr) return;

	if(mode&MM_WRITE){
		*addr = byte;
		return;
	} else if((mode&MM_WRITEBC) && (mode&MM_READ))
		dataBus = byte & *addr;
}