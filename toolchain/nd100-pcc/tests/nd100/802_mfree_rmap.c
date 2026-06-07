struct mapent { unsigned m_size; unsigned m_addr; };
struct map { struct mapent *m_map; struct mapent *m_limit; char *m_name; };

mfree(mp, size, addr)
    struct map *mp;
    unsigned size, addr;
{
    struct mapent *bp, *ep, *start;
    bp = mp->m_map;
    for (; bp->m_size && bp->m_addr <= addr; bp++);
    ep = bp - 1;
    if (bp > mp->m_map && (ep->m_addr + ep->m_size) == addr) {
        ep->m_size += size;
        if (bp->m_size && addr + size >= bp->m_addr) {
            ep->m_size += bp->m_size;
            do { *++ep = *++bp; } while (bp->m_size);
        }
        return;
    }
    if (bp->m_size && addr + size >= bp->m_addr) {
        bp->m_addr = addr;
        bp->m_size += size;
        return;
    }
    for (start = bp; bp->m_size; ++bp);
    if (++bp > mp->m_limit)
        ;
    else {
        for (ep = bp - 1; ep >= start; *bp-- = *ep--);
        start->m_addr = addr;
        start->m_size = size;
    }
}

struct mapent ents[50];
struct map hdr;

main()
{
    int i;
    for (i = 0; i < 50; i++) { ents[i].m_size = 0; ents[i].m_addr = 0; }
    hdr.m_map = ents;
    hdr.m_limit = &ents[49];
    hdr.m_name = 0;
    mfree(&hdr, 1877, 171);
    if (ents[0].m_size != 1877) return 1;
    if (ents[0].m_addr != 171) return 2;
    return 0;
}
