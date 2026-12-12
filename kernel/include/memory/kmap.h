#ifndef __MERCURY__MEMORY__KMAP_H
#define __MERCURY__MEMORY__KMAP_H

#define NUM_SLOTS KMAP_SIZE / PAGE_SIZE

void* kmap(void* page);
void kunmap(void* page);

#endif
