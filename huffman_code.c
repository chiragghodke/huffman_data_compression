#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define LETTER_COUNT 27
#define INTERNAL_NODE 127
#define SPACE_INDEX 26
#define BIT_BUFFER_SIZE 8

#define digit_count(x) ((int)log10(x) + 1)

/* Structure for Huffman Tree Node */
typedef struct Node {
    int frequency;
    char letter;
    struct Node *left, *right;
} Node;

/* Letter frequencies based on English usage (Wikipedia source) */
int letterFrequencies[LETTER_COUNT] = {
    81, 15, 28, 43, 128, 23, 20, 61, 71, 2, 1, 40, 24,
    69, 76, 20, 1, 61, 64, 91, 28, 10, 24, 1, 20, 1, 130
};

int findMin(Node *forest[], int excludeIndex) {
    int i, minIndex = -1;

    for (i = 0; i < LETTER_COUNT; i++) {
        if (forest[i]->frequency == -1 || i == excludeIndex)
            continue;

        if (minIndex == -1 || forest[i]->frequency < forest[minIndex]->frequency)
            minIndex = i;
    }

    return minIndex;
}

void buildHuffmanTree(Node **tree) {
    Node *forest[LETTER_COUNT];
    int i, activeTrees = LETTER_COUNT;

    for (i = 0; i < LETTER_COUNT; i++) {
        forest[i] = malloc(sizeof(Node));
        forest[i]->frequency = letterFrequencies[i];
        forest[i]->letter = i;
        forest[i]->left = forest[i]->right = NULL;
    }

    while (activeTrees > 1) {
        int min1 = findMin(forest, -1);
        int min2 = findMin(forest, min1);

        Node *combined = malloc(sizeof(Node));
        combined->frequency = forest[min1]->frequency + forest[min2]->frequency;
        combined->letter = INTERNAL_NODE;
        combined->left = forest[min2];
        combined->right = forest[min1];

        forest[min1] = combined;
        forest[min2]->frequency = -1;

        activeTrees--;
    }

    *tree = forest[findMin(forest, -1)];
}

void generateCodeTable(int table[], Node *tree, int currentCode) {
    if (tree->letter < LETTER_COUNT) {
        table[(int)tree->letter] = currentCode;
        return;
    }

    generateCodeTable(table, tree->left, currentCode * 10 + 1);
    generateCodeTable(table, tree->right, currentCode * 10 + 2);
}

void reverseCodes(int original[], int reversed[]) {
    for (int i = 0; i < LETTER_COUNT; i++) {
        int val = original[i], reversedVal = 0;

        while (val > 0) {
            reversedVal = reversedVal * 10 + val % 10;
            val /= 10;
        }

        reversed[i] = reversedVal;
    }
}

void compress(FILE *input, FILE *output, int codeTable[]) {
    char c, bitByte = 0;
    int code, bitsRemaining = BIT_BUFFER_SIZE;
    int originalBits = 0, compressedBits = 0;

    while ((c = fgetc(input)) != '\n' && c != EOF) {
        originalBits++;

        if (c == ' ') {
            code = codeTable[SPACE_INDEX];
        } else {
            code = codeTable[c - 'a'];
        }

        int length = digit_count(code);

        while (length--) {
            char bit = (code % 10) - 1;
            code /= 10;

            bitByte |= bit;
            bitsRemaining--;
            compressedBits++;

            if (bitsRemaining == 0) {
                fputc(bitByte, output);
                bitByte = 0;
                bitsRemaining = BIT_BUFFER_SIZE;
            }

            bitByte <<= 1;
        }
    }

    if (bitsRemaining != BIT_BUFFER_SIZE) {
        bitByte <<= (bitsRemaining - 1);
        fputc(bitByte, output);
    }

    fprintf(stderr, "Original bits: %d\n", originalBits * 8);
    fprintf(stderr, "Compressed bits: %d\n", compressedBits);
    fprintf(stderr, "Compression Ratio: %.2f%%\n", ((float)compressedBits / (originalBits * 8)) * 100);
}

void decompress(FILE *input, FILE *output, Node *tree) {
    Node *current = tree;
    char byte;
    int i;

    while ((byte = fgetc(input)) != EOF) {
        for (i = 0; i < 8; i++) {
            char bit = byte & (1 << 7);
            byte <<= 1;

            current = (bit == 0) ? current->left : current->right;

            if (current->letter != INTERNAL_NODE) {
                if (current->letter == SPACE_INDEX)
                    fputc(' ', output);
                else
                    fputc(current->letter + 'a', output);

                current = tree;
            }
        }
    }
}

int main() {
    Node *tree;
    int codeTable[LETTER_COUNT], reversedTable[LETTER_COUNT];
    int choice;
    char filename[100];
    FILE *input, *output;

    printf("Enter file name to process: ");
    scanf("%s", filename);

    printf("Enter 1 to compress or 2 to decompress: ");
    scanf("%d", &choice);

    input = fopen(filename, "r");
    output = fopen("output.txt", "w");

    if (!input || !output) {
        perror("File error");
        return 1;
    }

    buildHuffmanTree(&tree);
    generateCodeTable(codeTable, tree, 0);
    reverseCodes(codeTable, reversedTable);

    if (choice == 1)
        compress(input, output, reversedTable);
    else
        decompress(input, output, tree);

    fclose(input);
    fclose(output);

    return 0;
}
