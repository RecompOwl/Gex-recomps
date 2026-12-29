/* Codes that are entered with the pad while the right shift button is held */
#include "gex.h"

/* 0xA480
   Number of the code that has just been completed, from 1 on; 0 = none. Call it every tick. The original keeps the
   last 30 or 40 states of the pad, with the pauses between the buttons, here only the buttons are stored */
int CheckInputCodes(uint bits, InputCodes *codes)
{
    static const struct {
        uint bits;
        char letter;
    } aLetters[] = {
        {PADBIT_LEFT, 'L'}, {PADBIT_RIGHT, 'R'}, {PADBIT_UP, 'U'}, {PADBIT_DOWN, 'D'},
        {PADBIT_A, 'A'},    {PADBIT_B, 'B'},     {PADBIT_C, 'C'},  {PADBIT_START, 'P'},
    };
    size_t length;
    char letter;
    int i;

    /* The real tick enters the code */
    if (bits == codes->icd_lastBits || bLookingAhead) {
        return 0;
    }
    codes->icd_lastBits = bits;
    if (bits == 0) {
        /* The original does not store this, so the button can be let go and pressed again */
        return 0;
    }
    if (bits == PADBIT_RIGHT_SHIFT) {
        /* Between two buttons. A code is complete when its last button is up again */
        codes->icd_bBetween = 1;
        for (i = 0; codes->icd_codes[i] != NULL; i++) {
            length = strlen(codes->icd_codes[i]);
            if (codes->icd_length >= (int)length &&
                strcmp(codes->icd_entered + codes->icd_length - length, codes->icd_codes[i]) == 0) {
                ClearInputCodes(codes);
                return i + 1;
            }
        }
        return 0;
    }
    letter = '\0';
    for (i = 0; i < COUNT_OF(aLetters); i++) {
        if (bits == (PADBIT_RIGHT_SHIFT | aLetters[i].bits)) {
            letter = aLetters[i].letter;
        }
    }
    if (letter == '\0' || codes->icd_bBetween == 0) {
        /* Something else, or two buttons without a pause: start again */
        ClearInputCodes(codes);
        return 0;
    }
    codes->icd_bBetween = 0;
    if (codes->icd_length == MAX_CODE_LENGTH) {
        codes->icd_length--;
        memmove(codes->icd_entered, codes->icd_entered + 1, MAX_CODE_LENGTH - 1);
    }
    codes->icd_entered[codes->icd_length] = letter;
    codes->icd_length++;
    codes->icd_entered[codes->icd_length] = '\0';
    return 0;
}

/* 0xA5BC */
void ClearInputCodes(InputCodes *codes)
{
    codes->icd_length = 0;
    codes->icd_entered[0] = '\0';
    codes->icd_bBetween = 0;
}
