/* STUDENT FILE: Part 3 - Direct-mapped L1 plus victim cache.
 * Implement only this mode here; cache.c supplies initialization/dispatch.
 * Keep helpers static and in this file. Do not call another student module.
 * Record CPU and lookup events through stats_record(). Memory transfers
 * record their own events automatically; never record those twice.
 */
#include "cache_impl.h"
#include "memory.h"
#include "stats.h"
#include <stddef.h>
#include <string.h>


static int find_victim(Cache *cache, uint32_t block_number) {
    for (uint32_t i = 0; i < VICTIM_BLOCKS; i++) {
        if (cache->victim[i].valid && cache->victim[i].block_number == block_number) {
            return (int)i;
        }
    }
    return -1;
}

static int get_victim_lru(Cache *cache) {
    int lru_idx = 0;
    uint64_t min_time = UINT64_MAX;
    for (uint32_t i = 0; i < VICTIM_BLOCKS; i++) {
        if (cache->victim[i].valid && cache->victim[i].last_used < min_time) {
            min_time = cache->victim[i].last_used;
            lru_idx = (int)i;
        }
    }
    return lru_idx;
}


static int get_victim_empty(Cache *cache) {
    for (uint32_t i = 0; i < VICTIM_BLOCKS; i++) {
        if (!cache->victim[i].valid) return (int)i;
    }
    return -1;
}


static void update_victim_recency(Cache *cache, int v_idx) {
    cache->clock++;
    cache->victim[v_idx].last_used = cache->clock;
}

static L1Line *victim_access(Cache *cache, uint32_t address) {
    uint32_t block = address / BLOCK_SIZE;
    uint32_t index = block % L1_LINES;
    uint32_t tag = block / L1_LINES;
    L1Line *l1_line = &cache->l1[index];

    // 1. L1 HIT
    if (l1_line->valid && l1_line->tag == tag) {
        stats_record(EVENT_L1_HIT);
        return l1_line;
    }

    // 2. L1 MISS
    stats_record(EVENT_L1_MISS);
    int v_idx = find_victim(cache, block);

    if (v_idx != -1) {
        // 3. VICTIM HIT
        stats_record(EVENT_VICTIM_HIT);
        VictimEntry *v_entry = &cache->victim[v_idx];

        if (l1_line->valid) {
            // Swap
            uint32_t old_l1_block = l1_line->tag * L1_LINES + index;
            uint8_t old_l1_data[BLOCK_SIZE];
            memcpy(old_l1_data, l1_line->data, BLOCK_SIZE);
            bool old_l1_dirty = l1_line->dirty;

            // Passa o da Victim para a L1
            memcpy(l1_line->data, v_entry->data, BLOCK_SIZE);
            l1_line->tag = tag;
            l1_line->dirty = v_entry->dirty;
            l1_line->valid = true;

            // Passa o antigo da L1 para a Victim
            memcpy(v_entry->data, old_l1_data, BLOCK_SIZE);
            v_entry->block_number = old_l1_block;
            v_entry->dirty = old_l1_dirty;
            v_entry->valid = true;
            
            update_victim_recency(cache, v_idx);
        } else {
            // L1 estava inválida: só move da Victim para a L1 e invalida a Victim
            memcpy(l1_line->data, v_entry->data, BLOCK_SIZE);
            l1_line->tag = tag;
            l1_line->dirty = v_entry->dirty;
            l1_line->valid = true;
            v_entry->valid = false;
        }
        return l1_line;
    }

    // 4. VICTIM MISS
    stats_record(EVENT_VICTIM_MISS);
    
    if (l1_line->valid) {
        // L1 full, move the old block to the Victim cache
        int target_v = get_victim_empty(cache);
        if (target_v == -1) {
            target_v = get_victim_lru(cache);
            // if the victim to evict is dirty, write it back to memory
            VictimEntry *victim_to_evict = &cache->victim[target_v];
            if (victim_to_evict->dirty) {
                memory_write_block(victim_to_evict->block_number * BLOCK_SIZE, victim_to_evict->data);
            }
        }
        
        // move the old L1 block to the victim cache
        VictimEntry *v_entry = &cache->victim[target_v];
        uint32_t old_l1_block = l1_line->tag * L1_LINES + index;
        memcpy(v_entry->data, l1_line->data, BLOCK_SIZE);
        v_entry->block_number = old_l1_block;
        v_entry->dirty = l1_line->dirty;
        v_entry->valid = true;
        update_victim_recency(cache, target_v);
    }

    // move the new block from memory to L1
    memory_read_block(block * BLOCK_SIZE, l1_line->data);
    l1_line->valid = true;
    l1_line->dirty = false;
    l1_line->tag = tag;

    return l1_line;
}

uint8_t victim_read(Cache *cache, uint32_t address)
{
    stats_record(EVENT_CPU_READ);
    L1Line *line = victim_access(cache, address);
    return line->data[address % BLOCK_SIZE];
}

void victim_write(Cache *cache, uint32_t address, uint8_t value)
{
    stats_record(EVENT_CPU_WRITE);
    L1Line *line = victim_access(cache, address);
    line->data[address % BLOCK_SIZE] = value;
    line->dirty = true;
}

void victim_flush(Cache *cache)
{
    for (uint32_t i = 0; i < L1_LINES; i++) {
        L1Line *line = &cache->l1[i];
        if (line->valid && line->dirty) {
            uint32_t block = line->tag * L1_LINES + i;
            memory_write_block(block * BLOCK_SIZE, line->data);
            line->dirty = false;
        }
    }
    for (uint32_t i = 0; i < VICTIM_BLOCKS; i++) {
        VictimEntry *v = &cache->victim[i];
        if (v->valid && v->dirty) {
            memory_write_block(v->block_number * BLOCK_SIZE, v->data);
            v->dirty = false;
        }
    }
}
