#include "gex.h"

/* 0x444930
   Small sprintf: %d %x %s %c with width, - and 0. args = address of the first argument on the stack of the
   caller */
int TXT_FormatString(char *dest, char *src, uint *args)
{
    char buffer[12];
    char *text;
    char flag;
    char fill;
    char width;
    char length;
    char c;
    int iSrc;
    int iDest;
    int nPad;

    iDest = 0;
    iSrc = 0;
    while (src[iSrc] != '\0') {
        if (src[iSrc] != '%') {
            dest[iDest] = src[iSrc];
            iSrc++;
            iDest++;
            continue;
        }
        iSrc++;
        flag = src[iSrc];
        if (flag == '-') {
            iSrc++;
        }
        /* Fill character: '0' or a space */
        fill = src[iSrc];
        if (fill == '0') {
            iSrc++;
        }
        width = 0;
        for (; src[iSrc] >= '0' && src[iSrc] <= '9'; iSrc++) {
            width = width * 10 + src[iSrc] - '0';
        }
        /* Size letters are skipped */
        for (; (c = src[iSrc], c == 'N' || c == 'F') || c == 'h' || c == 'l' || c == 'L'; iSrc++) {
        }
        c = src[iSrc];
        iSrc++;
        /* Text of the argument */
        if (c == 'c') {
            text = buffer;
            buffer[0] = (char)*args;
            buffer[1] = '\0';
        }
        else if (c == 's') {
            text = (char *)*args;
        }
        else {
            text = TXT_NumberToString(*args, buffer, c == 'x' ? 16 : 10);
        }
        args++;
        length = (char)strlen(text);
        if (width == 0 || length >= width) {
            strcpy(dest + iDest, text);
            iDest += length;
        }
        else {
            fill = fill == '0' ? '0' : ' ';
            nPad = width - length;
            if (flag != '-') {
                /* Right-aligned */
                if (nPad > 0) {
                    memset(dest + iDest, fill, nPad);
                    iDest += nPad;
                }
                strcpy(dest + iDest, text);
                iDest += length;
            }
            else {
                strcpy(dest + iDest, text);
                iDest += length;
                if (nPad > 0) {
                    memset(dest + iDest, fill, nPad);
                    iDest += nPad;
                }
            }
        }
    }
    dest[iDest] = '\0';
    return (int)dest;
}

/* 0x444BF0
   Like itoa */
char *TXT_NumberToString(uint value, char *buffer, uint base)
{
    byte digits[32];
    int nDigits;
    int length;

    if (value == 0) {
        strcpy(buffer, "0");
        return buffer;
    }
    if ((int)base < 2 || (int)base > 36) {
        base = 10;
    }
    length = 0;
    if (base == 10 && (int)value < 0) {
        buffer[length++] = '-';
        value = -value;
    }
    /* Last digit first */
    for (nDigits = 0; value != 0; value /= base) {
        digits[nDigits++] = value % base;
    }
    while (nDigits > 0) {
        nDigits--;
        buffer[length++] = digits[nDigits] < 10 ? '0' + digits[nDigits] : 'a' + digits[nDigits] - 10;
    }
    buffer[length] = '\0';
    return buffer;
}
