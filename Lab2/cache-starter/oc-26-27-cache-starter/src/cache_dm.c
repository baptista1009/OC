/* STUDENT FILE: Part 1 - Direct-mapped cache.
 * Implement only this mode here; cache.c supplies initialization/dispatch.
 * Keep helpers static and in this file. Do not call another student module.
 * Record CPU and lookup events through stats_record(). Memory transfers
 * record their own events automatically; never record those twice.
 */
#include "cache_impl.h"
#include "memory.h"
#include "stats.h"


/* Devolve a linha da cache que tem o bloco do endereço dado. Caso seja miss, trata de,
 primeiro, escrever o bloco antigo se estiver dirty e, depois, ir buscar o bloco novo à memória. 
 No fim, emite o evento de lookup. */
 static L1Line *find_line(Cache *cache, uint32_t address) {
    uint32_t block = address / BLOCK_SIZE;  // número do bloco
    uint32_t index = block % L1_LINES;      // linha onde o bloco vai
    uint32_t tag = block / L1_LINES;        // identifica o bloco na linha
    L1Line *line = &cache->l1[index];

    if (line->valid && line->tag == tag) {
        stats_record(EVENT_L1_HIT);         
        return line;
    }

    stats_record(EVENT_L1_MISS);            

     /* Antes de substituir: se a linha tem um bloco dirty, escreve-o de volta
     no seu endereco original (bloco antigo = tag antiga + mesmo index). */
    if (line->valid && line->dirty) {
        uint32_t old_block = line->tag * L1_LINES + index;
        memory_write_block(old_block * BLOCK_SIZE, line->data);
    }

    /* Vai buscar o bloco alinhado e deixa-o limpo. */
    memory_read_block(block * BLOCK_SIZE, line->data);
    line->valid = true;
    line->dirty = false;
    line->tag = tag;
    return line;
 }


uint8_t dm_read(Cache *cache, uint32_t address)
{
    /* TODO: read one byte using this mode's mapping/replacement rules.
     * Emit one CPU_READ event and the appropriate lookup events.
     */

     stats_record(EVENT_CPU_READ);
     L1Line *line = find_line(cache, address);
     return line->data[address % BLOCK_SIZE];
}

void dm_write(Cache *cache, uint32_t address, uint8_t value)
{
    /* TODO: write-back/write-allocate for this mode.
     * Emit one CPU_WRITE event and the appropriate lookup events.
     */

     stats_record(EVENT_CPU_WRITE);
     L1Line *line = find_line(cache, address);
     line->data[address % BLOCK_SIZE] = value;  // só o byte endereçado
     line->dirty = 1;
}

void dm_flush(Cache *cache)
{
    /* TODO: flush this mode without invalidation or recency changes.
     * Emit no CPU/lookup events. Memory writes record their own events.
     */

    /* Linhas por ordem crescente de índice e só escreve as válidas e dirty. */
    for (uint32_t i = 0; i < L1_LINES; i++) {
          L1Line *line = &cache->l1[i];
          if (line->valid && line->dirty) {
            uint32_t block = line->tag * L1_LINES + i;
            memory_write_block(block * BLOCK_SIZE, line->data);
            line->dirty = 0;
          }
    }
}
