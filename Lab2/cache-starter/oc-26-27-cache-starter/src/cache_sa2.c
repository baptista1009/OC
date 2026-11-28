/* STUDENT FILE: Part 2 - Two-way set-associative cache.
 * Implement only this mode here; cache.c supplies initialization/dispatch.
 * Keep helpers static and in this file. Do not call another student module.
 * Record CPU and lookup events through stats_record(). Memory transfers
 * record their own events automatically; never record those twice.
 */
#include "cache_impl.h"
#include "memory.h"
#include "stats.h"
#include <stddef.h>

static L1Line *find_line_sa2(Cache *cache, uint32_t address) {
    uint32_t block = address / BLOCK_SIZE;
    uint32_t set = block % (L1_LINES / 2); // Metade dos conjuntos
    uint32_t tag = block / (L1_LINES / 2);

    L1Line *way0 = &cache->l1[2 * set];
    L1Line *way1 = &cache->l1[2 * set + 1];
    L1Line *target = NULL;

    // 1. Hit
    if (way0->valid && way0->tag == tag) {
        target = way0;
        stats_record(EVENT_L1_HIT);
    } else if (way1->valid && way1->tag == tag) {
        target = way1;
        stats_record(EVENT_L1_HIT);
    } else {
        // 2. Miss
        stats_record(EVENT_L1_MISS);

        if (!way0->valid) {
            target = way0; // Via 0 inválida tem prioridade
        } else if (!way1->valid) {
            target = way1; // Via 1 inválida
        } else {
            // LRU
            target = (way0->last_used <= way1->last_used) ? way0 : way1;
        }

        // 3. If dirty, write
        if (target->valid && target->dirty) {
            uint32_t old_block = target->tag * (L1_LINES / 2) + set;
            memory_write_block(old_block * BLOCK_SIZE, target->data);
        }

        // 4. read new block
        memory_read_block(block * BLOCK_SIZE, target->data);
        target->valid = true;
        target->dirty = false;
        target->tag = tag;
    }

    // 5. Refresh clock
    cache->clock++;
    target->last_used = cache->clock;

    return target;
}

uint8_t sa2_read(Cache *cache, uint32_t address)
{
    stats_record(EVENT_CPU_READ);
    L1Line *line = find_line_sa2(cache, address);
    return line->data[address % BLOCK_SIZE];
}

void sa2_write(Cache *cache, uint32_t address, uint8_t value)
{
    stats_record(EVENT_CPU_WRITE);
    L1Line *line = find_line_sa2(cache, address);
    line->data[address % BLOCK_SIZE] = value;
    line->dirty = true;

}

void sa2_flush(Cache *cache)
{
    for (uint32_t i = 0; i < L1_LINES; i++) {
        L1Line *line = &cache->l1[i];
        if (line->valid && line->dirty) {
            uint32_t set = i / 2;
            uint32_t block = line->tag * (L1_LINES / 2) + set;
            memory_write_block(block * BLOCK_SIZE, line->data);
            line->dirty = false;
        }
    }
}
