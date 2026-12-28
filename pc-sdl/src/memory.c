#include "gex.h"

/* In front of every piece of memory: all of them are in a list, so that RIMP_FreeAll finds them */
typedef struct MemoryPiece MemoryPiece;
struct MemoryPiece {
    MemoryPiece *mpc_next;
    MemoryPiece *mpc_prev;
    size_t mpc_size; /* with this head */
    MaxAlign mpc_data[1];
};

static MemoryPiece *pMemoryPieces;
/* The newest piece at the time of RIMP_SaveState */
static MemoryPiece *pSavedPieces;

/* 0x4096C0
   Allocates zeroed memory. The original allows only 32 pieces at a time */
void *RIMP_Malloc(size_t size)
{
    MemoryPiece *piece;

    size += offsetof(MemoryPiece, mpc_data);
    piece = calloc(1, size);
    if (piece == NULL) {
        ERR_Fatal("Not enough memory");
    }
    piece->mpc_size = size;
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

    /* The look ahead must be able to take it back */
    if (mem == NULL || bLookingAhead) {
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

/* For the look ahead: how much RIMP_SaveState writes */
size_t RIMP_GetStateSize(void)
{
    MemoryPiece *piece;
    size_t size;

    size = 0;
    for (piece = pMemoryPieces; piece != NULL; piece = piece->mpc_next) {
        size += piece->mpc_size;
    }
    return size;
}

/* Copies all pieces. Returns the end of the copy */
byte *RIMP_SaveState(byte *copy)
{
    MemoryPiece *piece;

    pSavedPieces = pMemoryPieces;
    for (piece = pMemoryPieces; piece != NULL; piece = piece->mpc_next) {
        memcpy(copy, piece, piece->mpc_size);
        copy += piece->mpc_size;
    }
    return copy;
}

/* Everything as it was at RIMP_SaveState. No piece has been freed since then, new ones are at the start of the list */
const byte *RIMP_RestoreState(const byte *copy)
{
    MemoryPiece *piece;
    MemoryPiece *next;
    size_t size;

    for (piece = pMemoryPieces; piece != pSavedPieces; piece = next) {
        next = piece->mpc_next;
        free(piece);
    }
    pMemoryPieces = pSavedPieces;
    for (piece = pMemoryPieces; piece != NULL; piece = piece->mpc_next) {
        size = piece->mpc_size;
        memcpy(piece, copy, size);
        copy += size;
    }
    return copy;
}
