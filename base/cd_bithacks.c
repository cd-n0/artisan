/* aka broadcasting */
uptr cd_bithacks_repeated_byte_word(u8 byte) {
    /* https://graphics.stanford.edu/~seander/bithacks.html#ValueInWord rhs of
     * xor 0xffffff... % 0xff = 0x010101... <- word sized x 0xB0 = 0xB0B0B0...
     */
    return ((uptr)-1 / 0xff) * byte;
}

/* https://graphics.stanford.edu/~seander/bithacks.html#ZeroInWord */
uptr cd_bithacks_word_find_zeros(uptr word) {
    /* Almost all of them compile down to same assembly but this is the fastest
     * method for debug builds on my machine from my testing. */
    /* For a zero byte:
     *   1. word & mask -> 0x00 (clear high bit)
     *   2. + mask      -> 0x7f (add 0x7f: 0x00 + 0x7f = 0x7f, no bit-7 carry)
     *   3. | word      -> 0x7f (OR with original word 0x00 = still 0x7f)
     *   4. | mask      -> 0x7f (OR with 0x7f = still 0x7f)
     *   5. ~           -> 0x80 (invert 0x7f = 1000 0000 in this byte)
     *
     * For a non-zero byte like 0x42:
     *   1. word & mask -> 0x42 (0x42 & 0x7f = 0x42, becomes <= 0x7f)
     *   2. + mask      -> 0xC1 (0x42 + 0x7f = 0xC1, sets bit-7)
     *   3. | word      -> 0xC3 (0xC1 | 0x42 = 0xC3)
     *   4. | mask      -> 0xFF (0xC3 | 0x7f = 0xFF)
     *   5. ~           -> 0x00 (invert 0xFF = 0x00 in this byte)
     * Actual bit wizardry
     */
    uptr mask = cd_bithacks_repeated_byte_word(0x7f);
    return ~(((word & mask) + mask) | word | mask);
}

uptr cd_bithacks_word_find_byte(uptr word, u8 byte) {
    /* https://graphics.stanford.edu/~seander/bithacks.html#ValueInWord
     * x ^ x = 0
     *  when y != x => y ^ x != 0
     *  find zeros => find bytes */
    return cd_bithacks_word_find_zeros(word ^
                                       cd_bithacks_repeated_byte_word(byte));
}

/* Used for finding the match offset of word_find functions
 * Note: found must be nonzero */
usize cd_bithacks_word_find_match_offset(uptr found) {
    /* Each matching byte has 7th bit set, look at the comment on
     * find functions for explanation */
    /* Assumes little-endian (byte 0 = lowest address = LSB of word) */
    /* TODO: Big-endian */
    for (usize i = 0; i < sizeof(uptr); i++) {
        if (found & ((uptr)0x80 << (i * 8)))
            return i;
    }

    return 0;
}

/* https://graphics.stanford.edu/~seander/bithacks.html#ZerosOnRightParallel */
usize cd_bithacks_count_trailing_zeros_u32(u32 word) {
    usize c = sizeof(word) * 8;
    word &= ~word + 1; /* isolate the lowest set bit */
    if (word)
        c--;

    if (word & 0x0000FFFF)
        c -= 16;
    if (word & 0x00FF00FF)
        c -= 8;
    if (word & 0x0F0F0F0F)
        c -= 4;
    if (word & 0x33333333)
        c -= 2;
    if (word & 0x55555555)
        c -= 1;

    return c;
}

/* Might be useful for AVX512, I don't think I'll support it tho. It was a good
 * practice anyway. */
/* Extended to 64 bits
 * https://graphics.stanford.edu/~seander/bithacks.html#ZerosOnRightParallel */
usize cd_bithacks_count_trailing_zeros_u64(u64 word) {
    usize c = sizeof(word) * 8;
    word &= ~word + 1;
    if (word)
        c--;

    if (word & 0x00000000FFFFFFFFULL)
        c -= 32;
    if (word & 0x0000FFFF0000FFFFULL)
        c -= 16;
    if (word & 0x00FF00FF00FF00FFULL)
        c -= 8;
    if (word & 0x0F0F0F0F0F0F0F0FULL)
        c -= 4;
    if (word & 0x3333333333333333ULL)
        c -= 2;
    if (word & 0x5555555555555555ULL)
        c -= 1;

    return c;
}

/* https://graphics.stanford.edu/~seander/bithacks.html#IntegerLog */
usize cd_bithacks_count_leading_zeros_u32(u32 word) {
    usize r;
    usize shift;

    if (!word)
        return sizeof(word) * 8;

    /* r = floor(log2(word)) */
    r = (usize)(word > 0xFFFF) << 4;
    word >>= r;
    shift = (usize)(word > 0xFF) << 3;
    word >>= shift;
    r |= shift;
    shift = (usize)(word > 0xF) << 2;
    word >>= shift;
    r |= shift;
    shift = (usize)(word > 0x3) << 1;
    word >>= shift;
    r |= shift;
    r |= (word >> 1);

    return (sizeof(word) * 8 - 1) - r;
}

/* Extended to 64 bits */
usize cd_bithacks_count_leading_zeros_u64(u64 word) {
    usize r;
    usize shift;

    if (!word)
        return sizeof(word) * 8;

    r = (usize)(word > 0xFFFFFFFFULL) << 5;
    word >>= r;
    shift = (usize)(word > 0xFFFF) << 4;
    word >>= shift;
    r |= shift;
    shift = (usize)(word > 0xFF) << 3;
    word >>= shift;
    r |= shift;
    shift = (usize)(word > 0xF) << 2;
    word >>= shift;
    r |= shift;
    shift = (usize)(word > 0x3) << 1;
    word >>= shift;
    r |= shift;
    r |= (word >> 1);

    return (sizeof(word) * 8 - 1) - r;
}
