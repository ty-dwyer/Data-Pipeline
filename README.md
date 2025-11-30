# project-ty-dwyer

## 1. Project Overview

This project implements a data communication pipeline using two combined coding schemes:

**Hamming(7,4) Block Code:**
- Encodes 4 data bits → 7-bit codeword
- Adds 3 parity bits
- Corrects single bit errors

**Rate 1/2 Convolutional Code + Viterbi Decoder:**
- Encodes each 7-bit Hamming output into a 14-bit sequence
- Uses a 2 state convolutional encoder
- The receiver applies a Viterbi decoding to recover the most likely bit sequence and to account for noise

Pipeline Summary
```
User Input → Hamming Encode → Convolution Encode → (Noise) → Viterbi Decode → Hamming Decode → Final Output
```

The program also supports any input length by splitting the input into 4-bit blocks and processed separately 

## 2. How to Use the Implementation

#### [Watch the video demo here](https://youtu.be/PrCOTVe95oc)

On FABRIC run the code cells in order:

```bash
!gcc main.c -o main -Wall -Wextra
```
```bash
!pip install pexpect
```
This final block will then prompt you for input
```python
import pexpect

process = pexpect.spawn("./main", encoding='utf-8')

while True:
    try:
        i = process.expect([
            "Enter binary message",
            "Invalid input",          
            pexpect.EOF
        ])
        
        if i == 0:
            print("Enter binary message: ", end="")
            user = input()
            process.sendline(user)

        elif i == 1:
            print(process.before, end="")
            print(process.after)

        elif i == 2:
            print(process.before)
            break

    except pexpect.exceptions.EOF:
        break
```

If using a terminal run these commands, and ignore run.ipynb:

```bash
gcc main.c -o main -Wall -Wextra
```

```bash
./main
```

This will then prompt the user for input

After an valid binary message of any length is inputted the program will:

Pad to a multiple of 4 bits, process each block through Hamming + Convolutional encoding, flip one random bit in each block, decode via Viterbi + Hamming, and print corrected output

## 3. Limitations

**Hamming Code:**
Only corrects single-bit errors, and breakdowns occur if 2+ bits flip in the same 7-bit block

**Convolutional Code:**
Fixed to a 2 bit encoder, and Viterbi decoder only supports this one code

**Processing:**
Message is divided into independent 4-bit blocks, and multiple errors can cause problems in both codes

**Noise:**
Current implementation only supports random single-bit flips

**Jupyter Integration:**
Requires pexpect for interactive input, and direct !./main input does not work on FABRIC notebooks

## 4. Future Work

If given 3 more months of development time, I would add the following additions to the system:

**Stronger Convolutional Codes:**
- Constraint length K = 3, 5, 7
- Multiple generator polynomials
- Higher free distance

**P2P Messaging:**
- Code would send messages across systems in FABRIC
- Function more like a traditional messaging or data commincation system

**Better Error Correction:**
- Allow Hamming + convolutional codes to correct more errors

**Visualization Tools:**
- Visually see what step of the pipeline the code is currently working through
- Error distribution heatmaps
- Larger errors in order to see where code is being bottlenecked
