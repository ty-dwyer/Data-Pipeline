#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

uint8_t hamming_encode(uint8_t data)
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

uint8_t hamming_decode(uint8_t code, int *corrected)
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

static inline int compute_out_bits(int b, int s1, int s2)
{
    int o1 = b ^ s1 ^ s2;
    int o2 = b ^ s2;
    return (o1 << 1) | o2;
}

uint16_t convolution_encode(uint8_t code)
{
    int s1 = 0, s2 = 0;
    uint16_t out = 0;
    int out_pos = 13;

    for (int i = 0; i < 7; i++)
    {
        int b = (code >> (6 - i)) & 1;

        int bits = compute_out_bits(b, s1, s2);

        out |= ((bits >> 1) & 1) << out_pos--;
        out |= (bits & 1) << out_pos--;

        s2 = s1;
        s1 = b;
    }

    return out;
}

uint8_t convolution_decode(uint16_t code)
{
    int metric_curr[4]; // 4 states 00,01,10,11
    int metric_next[4];
    uint8_t path_curr[4];
    uint8_t path_next[4];

    for (int s = 0; s < 4; s++)
    {
        metric_curr[s] = 999999; // uses 999999 so that state is initially impossible to reach
        path_curr[s] = 0;
    }
    metric_curr[0] = 0;

    for (int i = 0; i < 7; i++) // breaks down into pairs of 2
    {
        int r = (code >> (12 - 2 * i)) & 0x3;

        for (int s = 0; s < 4; s++)
            metric_next[s] = 999999; // resets all future steps

        for (int s = 0; s < 4; s++)
        {
            if (metric_curr[s] >= 999999)
                continue;

            int s1 = (s >> 1) & 1;
            int s2 = s & 1;

            {
                int ns1 = 0;
                int ns2 = s1;
                int next_state = (ns1 << 1) | ns2;

                int expected = compute_out_bits(0, s1, s2);
                int d = ((expected >> 1) & 1) != ((r >> 1) & 1);
                d += ((expected & 1) != (r & 1));

                int new_metric = metric_curr[s] + d;

                if (new_metric < metric_next[next_state])
                {
                    metric_next[next_state] = new_metric;
                    path_next[next_state] = (path_curr[s] << 1) | 0;
                }
            }

            {
                int ns1 = 1;
                int ns2 = s1;
                int next_state = (ns1 << 1) | ns2;

                int expected = compute_out_bits(1, s1, s2);
                int d = ((expected >> 1) & 1) != ((r >> 1) & 1);
                d += ((expected & 1) != (r & 1));

                int new_metric = metric_curr[s] + d;

                if (new_metric < metric_next[next_state])
                {
                    metric_next[next_state] = new_metric;
                    path_next[next_state] = (path_curr[s] << 1) | 1;
                }
            }
        }

        for (int s = 0; s < 4; s++)
        {
            metric_curr[s] = metric_next[s];
            path_curr[s] = path_next[s];
        }
    }

    int best = 0;
    for (int s = 1; s < 4; s++)
        if (metric_curr[s] < metric_curr[best])
            best = s;

    return path_curr[best] & 0x7F;
}

void print_bits(uint16_t value, int bits)
{
    for (int i = bits - 1; i >= 0; i--)
    {
        printf("%d", (value >> i) & 1);
    }
}

int main()
{
    char input[256];
    srand(time(NULL));

    while (1)
    {
        printf("Enter binary message: ");
        if (!scanf("%255s", input))
            continue;

        int valid = 1;
        for (int i = 0; input[i]; i++)
        {
            if (input[i] != '0' && input[i] != '1')
            {
                valid = 0;
                break;
            }
        }

        if (!valid)
        {
            printf("Invalid input. Please try again\n");
            continue;
        }

        break;
    }

    int len = 0;
    while (input[len]) len++;

    int pad = (4 - (len % 4)) % 4;

    printf("\nInput length: %d bits, padding with %d zeros.\n", len, pad);

    int total_bits = len + pad;
    uint8_t bits[300];
    int index = 0;

    for (int i = 0; i < pad; i++)
        bits[index++] = 0;

    for (int i = 0; i < len; i++)
        bits[index++] = input[i] - '0';

    int blocks = total_bits / 4;
    printf("Processing %d blocks of 4 bits...\n\n", blocks);

    uint8_t final_output_bits[300];
    int out_pos = 0;

    for (int b = 0; b < blocks; b++)
    {
        printf("=== BLOCK %d ===\n", b + 1);

        uint8_t d =
            (bits[b*4 + 0] << 3) |
            (bits[b*4 + 1] << 2) |
            (bits[b*4 + 2] << 1) |
            (bits[b*4 + 3] << 0);

        printf("Input 4 bits:       ");
        print_bits(d, 4);
        printf("\n");

        // hamming encoded
        uint8_t h = hamming_encode(d);
        printf("Hamming encoded:    ");
        print_bits(h, 7);
        printf("\n");

        // convolution encoding
        uint16_t ce = convolution_encode(h);
        printf("Convolution encoded:");
        print_bits(ce, 14);
        printf("\n");

        // random bit flips for each block
        int bit = rand() % 14;
        uint16_t noise = ce ^ (1 << bit);
        printf("Noise received (bit %d flipped): ", bit);
        print_bits(noise, 14);
        printf("\n");


        // convolution decode
        uint8_t hd = convolution_decode(noise);
        printf("Conv decoded:       ");
        print_bits(hd, 7);
        printf("\n");

        // hamming decode
        int corrected;
        uint8_t final = hamming_decode(hd, &corrected);
        printf("Final 4-bit output: ");
        print_bits(final, 4);
        printf("\n");
        printf("\n");

        final_output_bits[out_pos++] = (final >> 3) & 1;
        final_output_bits[out_pos++] = (final >> 2) & 1;
        final_output_bits[out_pos++] = (final >> 1) & 1;
        final_output_bits[out_pos++] = (final >> 0) & 1;
    }

    printf("==== FINAL OUTPUT ====\n");
    for (int i = 0; i < out_pos; i++)
        printf("%d", final_output_bits[i]);
    printf("\n");

    return 0;
}
