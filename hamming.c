#include <stdio.h>
#include <stdint.h>

uint8_t hamming_encode_4bit(uint8_t data)
{
    int d0 = (data >> 0) & 1;
    int d1 = (data >> 1) & 1;
    int d2 = (data >> 2) & 1;
    int d3 = (data >> 3) & 1;

    int p1 = d3 ^ d2 ^ d0;
    int p2 = d3 ^ d1 ^ d0;
    int p3 = d2 ^ d1 ^ d0;

    uint8_t out = 0;
    out |= (p1 << 6);
    out |= (p2 << 5);
    out |= (d3 << 4);
    out |= (p3 << 3);
    out |= (d2 << 2);
    out |= (d1 << 1);
    out |= (d0 << 0);

    return out;
}

uint8_t hamming_decode_7bit(uint8_t code, int *corrected)
{
    int b1 = (code >> 6) & 1;
    int b2 = (code >> 5) & 1;
    int b3 = (code >> 4) & 1;
    int b4 = (code >> 3) & 1;
    int b5 = (code >> 2) & 1;
    int b6 = (code >> 1) & 1;
    int b7 = (code >> 0) & 1;

    int s1 = b1 ^ b3 ^ b5 ^ b7;
    int s2 = b2 ^ b3 ^ b6 ^ b7;
    int s3 = b4 ^ b5 ^ b6 ^ b7;

    int syndrome = (s1 << 2) | (s2 << 1) | s3;
    *corrected = 0;

    if (syndrome != 0)
    {
        *corrected = 1;
        int errorPos = 7 - (syndrome - 1);

        code ^= (1 << errorPos);
    }

    int d3 = (code >> 4) & 1;
    int d2 = (code >> 2) & 1;
    int d1 = (code >> 1) & 1;
    int d0 = (code >> 0) & 1;

    return (d3 << 3) | (d2 << 2) | (d1 << 1) | d0;
}

void print_bits(uint8_t value, int bits)
{
    for (int i = bits - 1; i >= 0; i--)
    {
        printf("%d", (value >> i) & 1);
    }
}

int main()
{
    uint8_t data = 0x0;
    uint8_t encoded = hamming_encode_4bit(data);

    printf("Original 4-bit: ");
    print_bits(data, 4);
    printf("\n");
    printf("Encoded 7-bit: ");
    print_bits(encoded, 7);
    printf("\n");

    uint8_t noise = encoded ^ (1 << 2);

    printf("\nCorrupted code: ");
    print_bits(noise, 7);

    int corrected = 0;
    uint8_t decoded = hamming_decode_7bit(noise, &corrected);

    printf("Decoded 4-bit: ");
    print_bits(decoded, 4);
    printf("\n");

    printf("Corrected? %s\n", corrected ? "YES" : "NO");
    return 0;
}