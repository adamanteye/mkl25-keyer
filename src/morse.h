#ifndef MORSE_H_
#define MORSE_H_

#define INVALID   0
#define DOT       1
#define DASH      2
#define SPACE     3
#define MORSE_MAX 5

/* A zero terminates short codes. Digits use all five slots. */
static const unsigned char L2C[][MORSE_MAX] = {
    {DOT, DASH},             /* A */
    {DASH, DOT, DOT, DOT},   /* B */
    {DASH, DOT, DASH, DOT},  /* C */
    {DASH, DOT, DOT},        /* D */
    {DOT},                   /* E */
    {DOT, DOT, DASH, DOT},   /* F */
    {DASH, DASH, DOT},       /* G */
    {DOT, DOT, DOT, DOT},    /* H */
    {DOT, DOT},              /* I */
    {DOT, DASH, DASH, DASH}, /* J */
    {DASH, DOT, DASH},       /* K */
    {DOT, DASH, DOT, DOT},   /* L */
    {DASH, DASH},            /* M */
    {DASH, DOT},             /* N */
    {DASH, DASH, DASH},      /* O */
    {DOT, DASH, DASH, DOT},  /* P */
    {DASH, DASH, DOT, DASH}, /* Q */
    {DOT, DASH, DOT},        /* R */
    {DOT, DOT, DOT},         /* S */
    {DASH},                  /* T */
    {DOT, DOT, DASH},        /* U */
    {DOT, DOT, DOT, DASH},   /* V */
    {DOT, DASH, DASH},       /* W */
    {DASH, DOT, DOT, DASH},  /* X */
    {DASH, DOT, DASH, DASH}, /* Y */
    {DASH, DASH, DOT, DOT}   /* Z */
};

static const unsigned char N2C[][MORSE_MAX] = {
    {DASH, DASH, DASH, DASH, DASH}, /* 0 */
    {DOT, DASH, DASH, DASH, DASH},  /* 1 */
    {DOT, DOT, DASH, DASH, DASH},   /* 2 */
    {DOT, DOT, DOT, DASH, DASH},    /* 3 */
    {DOT, DOT, DOT, DOT, DASH},     /* 4 */
    {DOT, DOT, DOT, DOT, DOT},      /* 5 */
    {DASH, DOT, DOT, DOT, DOT},     /* 6 */
    {DASH, DASH, DOT, DOT, DOT},    /* 7 */
    {DASH, DASH, DASH, DOT, DOT},   /* 8 */
    {DASH, DASH, DASH, DASH, DOT}   /* 9 */
};

/* Keep the holes in each level. Some empty nodes have valid children. */
/* clang-format off */
static const unsigned char MORSE[] = {
    0,
    'E', 'T',
    'I', 'A', 'N', 'M',
    'S', 'U', 'R', 'W', 'D', 'K', 'G', 'O',
    'H', 'V', 'F',  0,  'L',  0,  'P', 'J', 'B', 'X', 'C', 'Y', 'Z', 'Q',  0,   0,
    '5', '4',  0,  '3',  0,   0,   0,  '2',  0,   0,   0,   0,   0,   0,   0,  '1',
    '6',  0,   0,   0,   0,   0,   0,   0,  '7',  0,   0,   0,  '8',  0,  '9', '0'
};
/* clang-format on */

static inline int morse_next_index(int index, char input)
{
    /* Only nodes above the last level have children. */
    if (index < 0 || index >= (1 << MORSE_MAX) - 1 || (input != DOT && input != DASH))
        return 0;
    return 2 * index + input;
}

static inline const unsigned char *morse_encode(char ch)
{
    if (ch >= 'A' && ch <= 'Z')
        return L2C[ch - 'A'];
    if (ch >= '0' && ch <= '9')
        return N2C[ch - '0'];
    return 0;
}

#endif
