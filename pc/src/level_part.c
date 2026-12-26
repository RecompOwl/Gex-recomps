/* Parts of the level files (LEV).

   The original reads a part into blocks of 8 KB and uses it in place: it turns the "block pointers" of the file into
   addresses with 32 bits. Here a part stays as it is in the file, and normal C structures are made from it. So the size of
   an address, the alignment and the byte order of the computer do not matter, and a damaged file cannot lead outside of the
   part.

   A block pointer is a number of a block, an offset in it and bit 0 = 1. In this module and in the loaders "pos" is a
   place in the part, counted from its start */
#include "gex.h"

/* Memory of the structures: large pieces that are freed together with the part */
#define PART_PIECE_SIZE 0x10000

struct PartMemory {
    PartMemory *pme_next;
    size_t pme_size;
    size_t pme_used;
    MaxAlign pme_bytes[1];
};

/* A structure that was already made: others may point to the same one */
struct PartEntry {
    uint pen_pos; /* 0 = free */
    int pen_kind;
    void *pen_struct;
};

static void PART_Damaged(LevelPart *part, uint pos)
{
    ERR_Fatal("Part %d of a level file is damaged (position %x of %x)", part->lpt_number, pos, part->lpt_size);
}

/* Bytes of the part; ends the program when they are not all inside of it */
byte *PART_GetBytes(LevelPart *part, uint pos, uint size)
{
    if (pos > part->lpt_size || size > part->lpt_size - pos) {
        PART_Damaged(part, pos);
    }
    return part->lpt_data + pos;
}

ushort PART_GetU16(LevelPart *part, uint pos)
{
    return UTL_ReadU16(PART_GetBytes(part, pos, 2));
}

uint PART_GetU32(LevelPart *part, uint pos)
{
    return UTL_ReadU32(PART_GetBytes(part, pos, 4));
}

/* Place of a block pointer, 0 when the value is none */
static uint PART_GetBlockPos(LevelPart *part, uint blockPtr)
{
    uint pos;

    if (!IS_BLOCK_PTR(blockPtr)) {
        return 0;
    }
    pos = BLOCK_PTR_NUMBER(blockPtr) * BLOCK_SIZE + BLOCK_PTR_OFFSET(blockPtr);
    PART_GetBytes(part, pos, 1);
    return pos;
}

/* Where the block pointer at pos leads to, 0 = nowhere */
uint PART_Follow(LevelPart *part, uint pos)
{
    return PART_GetBlockPos(part, PART_GetU32(part, pos));
}

/* Text with its ending 0 */
char *PART_GetText(LevelPart *part, uint pos)
{
    PART_GetBytes(part, pos, 1);
    if (memchr(part->lpt_data + pos, 0, part->lpt_size - pos) == NULL) {
        PART_Damaged(part, pos);
    }
    return (char *)part->lpt_data + pos;
}

/* Number of block pointers in the list at pos, which ends with 0 */
int PART_CountPointers(LevelPart *part, uint pos)
{
    int n;

    for (n = 0; PART_Follow(part, pos + n * 4) != 0; n++) {
    }
    return n;
}

/* Memory for a structure, all 0 */
void *PART_Alloc(LevelPart *part, size_t size)
{
    PartMemory *memory;
    size_t pieceSize;
    void *result;

    size = (size + sizeof(MaxAlign) - 1) / sizeof(MaxAlign);
    memory = part->lpt_memory;
    if (memory == NULL || memory->pme_size - memory->pme_used < size) {
        pieceSize = max(size, PART_PIECE_SIZE / sizeof(MaxAlign));
        memory = RIMP_Malloc(sizeof(PartMemory) + pieceSize * sizeof(MaxAlign));
        memory->pme_size = pieceSize;
        memory->pme_next = part->lpt_memory;
        part->lpt_memory = memory;
    }
    result = &memory->pme_bytes[memory->pme_used];
    memory->pme_used += size;
    return result;
}

static PartEntry *PART_FindEntry(PartEntry *entries, uint nEntries, int kind, uint pos)
{
    uint i;

    /* Open hash table: go on until the entry or a free one */
    for (i = (pos / 2 + kind) % nEntries; entries[i].pen_pos != 0; i = (i + 1) % nEntries) {
        if (entries[i].pen_pos == pos && entries[i].pen_kind == kind) {
            break;
        }
    }
    return &entries[i];
}

/* The structure that was made from this place, NULL = not yet */
void *PART_Find(LevelPart *part, E_PARTSTRUCT kind, uint pos)
{
    return part->lpt_nMaxEntries == 0 ? NULL
                                      : PART_FindEntry(part->lpt_entries, part->lpt_nMaxEntries, kind, pos)->pen_struct;
}

/* PART_Alloc for a structure that others can point to as well: PART_Find finds it from now on */
void *PART_AllocShared(LevelPart *part, E_PARTSTRUCT kind, uint pos, size_t size)
{
    PartEntry *newEntries;
    PartEntry *entry;
    uint nNewMax;
    uint i;

    if (part->lpt_nEntries >= part->lpt_nMaxEntries / 2) {
        nNewMax = part->lpt_nMaxEntries == 0 ? 1024 : part->lpt_nMaxEntries * 2;
        newEntries = RIMP_Malloc(nNewMax * sizeof(PartEntry));
        for (i = 0; i < part->lpt_nMaxEntries; i++) {
            entry = &part->lpt_entries[i];
            if (entry->pen_pos != 0) {
                *PART_FindEntry(newEntries, nNewMax, entry->pen_kind, entry->pen_pos) = *entry;
            }
        }
        RIMP_Free(part->lpt_entries);
        part->lpt_entries = newEntries;
        part->lpt_nMaxEntries = nNewMax;
    }
    entry = PART_FindEntry(part->lpt_entries, part->lpt_nMaxEntries, kind, pos);
    entry->pen_pos = pos;
    entry->pen_kind = kind;
    entry->pen_struct = PART_Alloc(part, size);
    part->lpt_nEntries++;
    return entry->pen_struct;
}

/* Loads a part of an open file. NULL when the file does not have it: parts that are not used have less than a sector */
LevelPart *PART_Load(CDIO_Directory *dir, int partNo)
{
    LevelPart *part;
    byte *data;
    uint size;
    int nBlocks;

    data = CDIO_GetPart(dir, partNo, &size);
    if (data == NULL || size < SECTOR_SIZE) {
        DEBUG_Printf("No file %d for this level!\n", partNo);
        return NULL;
    }
    part = RIMP_Malloc(sizeof(LevelPart));
    part->lpt_number = partNo;
    part->lpt_size = size;
    /* A copy: the scripts of the level have variables in it */
    part->lpt_data = RIMP_Malloc(size);
    memcpy(part->lpt_data, data, size);
    /* The part starts with room for a list of its blocks and 0. The first number behind it leads to everything else */
    nBlocks = (size + BLOCK_SIZE - 1) / BLOCK_SIZE;
    part->lpt_root = PART_Follow(part, (nBlocks + 1) * 4);
    if (part->lpt_root == 0) {
        PART_Damaged(part, (nBlocks + 1) * 4);
    }
    return part;
}

/* Frees a part and all structures made from it */
void PART_Free(LevelPart *part)
{
    PartMemory *memory;
    PartMemory *next;

    if (part == NULL) {
        return;
    }
    for (memory = part->lpt_memory; memory != NULL; memory = next) {
        next = memory->pme_next;
        /* The texture cache notes its slots in the pictures and palettes */
        DRAW_ForgetOwners(memory->pme_bytes, memory->pme_used * sizeof(MaxAlign));
        RIMP_Free(memory);
    }
    RIMP_Free(part->lpt_entries);
    RIMP_Free(part->lpt_data);
    RIMP_Free(part);
}
