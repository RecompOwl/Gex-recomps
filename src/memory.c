#include "gex.h"

/* In front of every piece of memory: all of them are in a list, so that RIMP_FreeAll finds them */
typedef struct MemoryPiece MemoryPiece;
struct MemoryPiece {
    MemoryPiece *mpc_next;
    MemoryPiece *mpc_prev;
    MaxAlign mpc_data[1];
};

static MemoryPiece *pMemoryPieces;

/* 0x4096C0
   Allocates zeroed memory. The original allows only 32 pieces at a time */
void *RIMP_Malloc(size_t size)
{
    MemoryPiece *piece;

    piece = calloc(1, offsetof(MemoryPiece, mpc_data) + size);
    if (piece == NULL) {
        ERR_Fatal("Not enough memory");
    }
    piece->mpc_next = pMemoryPieces;
    if (pMemoryPieces != NULL) {
        pMemoryPieces->mpc_prev = piece;
    }
    pMemoryPieces = piece;
    return piece->mpc_data;
}

/* 0x409740
   Frees memory from RIMP_Malloc */
void RIMP_Free(void *mem)
{
    MemoryPiece *piece;

    if (mem == NULL) {
        return;
    }
    piece = (MemoryPiece *)(void *)((byte *)mem - offsetof(MemoryPiece, mpc_data));
    if (piece->mpc_next != NULL) {
        piece->mpc_next->mpc_prev = piece->mpc_prev;
    }
    if (piece->mpc_prev != NULL) {
        piece->mpc_prev->mpc_next = piece->mpc_next;
    }
    else {
        pMemoryPieces = piece->mpc_next;
    }
    free(piece);
}

/* 0x4097B0
   Frees everything RIMP_Malloc gave out */
void RIMP_FreeAll(void)
{
    MemoryPiece *next;

    for (; pMemoryPieces != NULL; pMemoryPieces = next) {
        next = pMemoryPieces->mpc_next;
        free(pMemoryPieces);
    }
}
