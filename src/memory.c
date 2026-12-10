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

// Data bus latch for open bus emulation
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
static void *unmapMemory(uint16_t guestAddr, MemoryRegion **region){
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
			*region = &memoryMap[i];
			
			if(!memoryMap[i].addr) return NULL;
			else return ((uint8_t*)memoryMap[i].addr + (guestAddr-memCount));
		}
		memCount += memoryMap[i].size;
	}

	*region = NULL;
	return NULL;
}

static uint8_t _read(uint8_t* addr, uint8_t mode, int16_t rhook){
	if((mode&MM_READ) && addr){
		dataBus = *addr;

		if(rhook >= 0 && mode&MM_READBC)
			dataBus &= (uint8_t)rhook;

		return dataBus;
	}

	if(rhook >= 0)
		return (dataBus = rhook);

	if(mode&MM_PULLDN)
		return (dataBus = 0);

	return dataBus;
}

uint8_t readMemory(uint16_t guestAddr){
	MemoryRegion *region;
	uint8_t *addr;
	int16_t mmio_read;

	addr = unmapMemory(guestAddr, &region);

	if(!region)
		return dataBus;

	mmio_read = (region->rhook ? region->rhook(guestAddr) : -1);
	return _read(addr, region->mode, mmio_read);
}

uint8_t readMemoryZp(uint8_t guestAddr){
	return readMemory(guestAddr);
}

uint16_t readMemory16(uint16_t guestAddr){
	uint8_t tmp = readMemory(guestAddr);
	return tmp | ((uint16_t)readMemory(1+guestAddr) << 8);
}

uint16_t readMemoryZp16(uint8_t guestAddr){
	uint8_t tmp = readMemory(guestAddr);
	return tmp | ((uint16_t)readMemory(1+guestAddr) << 8);
}

void writeMemory(uint16_t guestAddr, uint8_t byte){
	MemoryRegion *region;
	uint8_t *addr;
	int16_t mmio_read;

	addr = unmapMemory(guestAddr, &region);
	dataBus = byte;

	if(!region) return;

	if(addr){
		if(region->mode&MM_WRITEBC){
			mmio_read = (region->rhook ? region->rhook(guestAddr) : -1);
			dataBus = byte & _read(addr, region->mode, mmio_read);
		}

		if(region->mode&MM_WRITE)
			*addr = dataBus;
	}

	if(region->whook)
		region->whook(guestAddr, dataBus);
}