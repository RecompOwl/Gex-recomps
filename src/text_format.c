#include "gex.h"

/* 0x444930
   Small sprintf: %d %x %s %c with width, - and 0. args = address of the first argument on the stack of the
   caller */
int TXT_FormatString(char *dest, char *src, uint *args)
{
    char fill;
    char *text;
    char c;
    uint n;
    uint nDwords;
    int iSrc;
    int i;
    char *dst;
    char width;
    int iDest;
    char buffer;
    char bufferEnd;
    char flag;

    iDest = 0;
    iSrc = 0;
    flag = *src;
    do {
        if (flag == '\0') {
            dest[iDest] = '\0';
            return (int)dest;
        }
        text = src + iSrc;
        if (*text == '%') {
            flag = src[iSrc + 1];
            i = iSrc + 1;
            if (flag == '-') {
                i = iSrc + 2;
            }
            /* Fill character: '0' or a space */
            fill = src[i];
            if (fill == '0') {
                i++;
            }
            width = '\0';
            c = src[i];
            for (; ('/' < c && (src[i] < ':')); i++) {
                c = src[i + 1];
                width = src[i] + -0x30 + width * '\n';
            }
            for (; (((c = src[i], c == 'N' || (c == 'F')) || (c == 'h')) || ((c == 'l' || (c == 'L')))); i++) {
            }
            c = src[i];
            /* Text of the argument */
            if (c == 'c') {
                text = &buffer;
                bufferEnd = '\0';
                buffer = (char)*args;
            }
            else if (c == 's') {
                text = (char *)*args;
            }
            else {
                if (c == 'x') {
                    n = 0x10;
                }
                else {
                    n = 10;
                }
                text = TXT_NumberToString(*args,&buffer,n);
            }
            args++;
            iSrc = i + 1;
            i = -1;
            dst = text;
            do {
                if (i == 0) break;
                i--;
                c = *dst;
                dst++;
            } while (c != '\0');
            /* Length of the text */
            c = ~(byte)i - 1;
            /* No width: copy the text */
            if (width == '\0') {
                n = 0xffffffff;
                do {
                    dst = text;
                    if (n == 0) break;
                    n--;
                    dst = text + 1;
                    flag = *text;
                    text = dst;
                } while (flag != '\0');
                n = ~n;
                text = dst + -n;
                dst = dest + iDest;
                for (nDwords = n >> 2; nDwords != 0; nDwords--) {
                    *(uint *)dst = *(uint *)text;
                    text += 4;
                    dst += 4;
                }
                for (n = n & 3; n != 0; n--) {
                    *dst = *text;
                    text++;
                    dst++;
                }
                iDest += c;
            }
            else if (c < width) {
                fill = (-(fill != '0') & 0xf0U) + 0x30;
                if (flag != '-') {
                    n = (int)width - (int)c;
                    if (0 < (int)n) {
                        dst = dest + iDest;
                        for (nDwords = n >> 2; nDwords != 0; nDwords--) {
                            *(uint *)dst = CONCAT22(CONCAT11(fill,fill),CONCAT11(fill,fill));
                            dst += 4;
                        }
                        for (nDwords = n & 3; nDwords != 0; nDwords--) {
                            *dst = fill;
                            dst++;
                        }
                        iDest += n;
                    }
                    n = 0xffffffff;
                    do {
                        dst = text;
                        if (n == 0) break;
                        n--;
                        dst = text + 1;
                        flag = *text;
                        text = dst;
                    } while (flag != '\0');
                    n = ~n;
                    text = dst + -n;
                    dst = dest + iDest;
                    for (nDwords = n >> 2; nDwords != 0; nDwords--) {
                        *(uint *)dst = *(uint *)text;
                        text += 4;
                        dst += 4;
                    }
                    for (n = n & 3; n != 0; n--) {
                        *dst = *text;
                        text++;
                        dst++;
                    }
                    iDest += c;
                }
                else {
                    n = 0xffffffff;
                    do {
                        dst = text;
                        if (n == 0) break;
                        n--;
                        dst = text + 1;
                        flag = *text;
                        text = dst;
                    } while (flag != '\0');
                    n = ~n;
                    text = dst + -n;
                    dst = dest + iDest;
                    for (nDwords = n >> 2; nDwords != 0; nDwords--) {
                        *(uint *)dst = *(uint *)text;
                        text += 4;
                        dst += 4;
                    }
                    for (n = n & 3; n != 0; n--) {
                        *dst = *text;
                        text++;
                        dst++;
                    }
                    n = (int)width - (int)c;
                    iDest += c;
                    if (0 < (int)n) {
                        text = dest + iDest;
                        for (nDwords = n >> 2; nDwords != 0; nDwords--) {
                            *(uint *)text = CONCAT22(CONCAT11(fill,fill),CONCAT11(fill,fill));
                            text += 4;
                        }
                        for (nDwords = n & 3; nDwords != 0; nDwords--) {
                            *text = fill;
                            text++;
                        }
                        iDest += n;
                    }
                }
            }
            else {
                n = 0xffffffff;
                do {
                    dst = text;
                    if (n == 0) break;
                    n--;
                    dst = text + 1;
                    flag = *text;
                    text = dst;
                } while (flag != '\0');
                n = ~n;
                text = dst + -n;
                dst = dest + iDest;
                for (nDwords = n >> 2; nDwords != 0; nDwords--) {
                    *(uint *)dst = *(uint *)text;
                    text += 4;
                    dst += 4;
                }
                for (n = n & 3; n != 0; n--) {
                    *dst = *text;
                    text++;
                    dst++;
                }
                iDest += c;
            }
        }
        else {
            iSrc++;
            dest[iDest] = *text;
            iDest++;
        }
        flag = src[iSrc];
    } while (true);
}

/* 0x444BF0
   Like itoa */
char *TXT_NumberToString(uint value, char *buffer, uint base)
{
    char c;
    char *pDigit;
    char *out;
    char digits [32];

    if (value == 0) {
        strcpy(buffer, "0");
        return buffer;
    }
    if ((0x24 < (int)base) || ((int)base < 2)) {
        base = 10;
    }
    pDigit = digits;
    out = buffer;
    if ((base == 10) && (pDigit = digits, (int)value < 0)) {
        out = buffer + 1;
        *buffer = '-';
        value = -value;
        pDigit = digits;
    }
    for (; value != 0; value = value / base) {
        *pDigit = (char)(value % base);
        pDigit++;
    }
    pDigit--;
    if (digits <= pDigit) {
        do {
            c = *pDigit;
            if (c < '\n') {
                c += '0';
            }
            else {
                c += 'W';
            }
            *out = c;
            pDigit--;
            out++;
        } while (digits <= pDigit);
    }
    *out = '\0';
    return buffer;
}
