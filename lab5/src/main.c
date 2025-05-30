#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define BYTE_SIZE 8
#define MAX_CODE_BYTES 16

typedef uint8_t byte;
typedef uint64_t freq_t;

typedef struct Node{
    freq_t freq;
    byte symbol;
    struct Node *left, *right;
} Node;

typedef struct
{
    int length;
    byte bit_arr[MAX_CODE_BYTES];
} Code;

typedef struct
{
    FILE *out;
    byte current;
    int bit_pos;
} bitWrite;

typedef struct
{
    FILE *in;
    byte current;
    int bit_pos;
} bitRead;

typedef struct
{
    Node **nodes;
    int size;
    int capacity;
} PriorityQueue;

Node *CreateLeaf(byte sym, freq_t freq)
{
    Node *node = (Node *)calloc(1, sizeof(Node));
    if (!node) {
        fprintf(stderr, "Failed to allocate memory for leaf node\n");
        return NULL;
    }
    node->freq = freq;
    node->symbol = sym;
    node->left = NULL;
    node->right = NULL;
    return node;
}

Node *newInNode(Node *left, Node *right)
{
    Node *node = (Node *)calloc(1, sizeof(Node));
    if (!node)
        return NULL;
    node->freq = left->freq + right->freq;
    node->left = left;
    node->right = right;
    return node;
}

void freeHuffmanTree(Node *node)
{
    if (node)
    {
        freeHuffmanTree(node->left);
        freeHuffmanTree(node->right);
        free(node);
    }
}

void AddBit(Code *code, int bit_value)
{
    if (code->length >= MAX_CODE_BYTES * BYTE_SIZE) {
        fprintf(stderr, "Code length exceeds maximum (%d bits)\n", MAX_CODE_BYTES * BYTE_SIZE);
        return;
    }
    int byte_idx = code->length / BYTE_SIZE;
    int bit_idx = code->length % BYTE_SIZE;
    if (bit_idx == 0)
        code->bit_arr[byte_idx] = 0;
    if (bit_value)
        code->bit_arr[byte_idx] |= (1 << (BYTE_SIZE - 1 - bit_idx));
    code->length++;
}

void initBitWrite(bitWrite *bw, FILE *out)
{
    bw->out = out;
    bw->current = 0;
    bw->bit_pos = 0;
}

void WriteBit(bitWrite *bw, int bit_value)
{
    if (bw->bit_pos == BYTE_SIZE)
    {
        fwrite(&bw->current, 1, 1, bw->out);
        bw->current = 0;
        bw->bit_pos = 0;
    }
    if (bit_value)
        bw->current |= (1 << (BYTE_SIZE - 1 - bw->bit_pos));
    bw->bit_pos++;
}

void WriteBits(bitWrite *bw, byte sym)
{
    for (int i = BYTE_SIZE-1; i >= 0; --i)
    {
        WriteBit(bw, (sym >> i) & 1);
    }
}

void flushBitWrite(bitWrite *bw)
{
    if (bw->bit_pos > 0)
    {
        fwrite(&bw->current, 1, 1, bw->out);
        bw->current = 0;
        bw->bit_pos = 0;
    }
}

void initBitRead(bitRead *br, FILE *in)
{
    br->in = in;
    br->current = 0;
    br->bit_pos = BYTE_SIZE;
}

int ReadBit(bitRead *br)
{
    if (br->bit_pos == BYTE_SIZE)
    {
        if (fread(&br->current, 1, 1, br->in) != 1)
            return -1;
        br->bit_pos = 0;
    }
    int bit_value = (br->current >> (BYTE_SIZE-1 - br->bit_pos)) & 1;
    br->bit_pos++;
    return bit_value;
}

byte ReadBits(bitRead *br)
{
    byte sym = 0;
    for (int i = 0; i < BYTE_SIZE; ++i)
    {
        int bit = ReadBit(br);
        if (bit == -1)
            break;
        sym = (sym << 1) | bit;
    }
    return sym;
}

void initPriorityQueue(PriorityQueue *pq, int capacity)
{
    if (capacity <= 0) {
    fprintf(stderr, "Invalid priority queue capacity\n");
    return;
    }
    pq->nodes = (Node **)malloc(sizeof(Node *) * capacity);
    if (!pq->nodes) {
        fprintf(stderr, "Failed to allocate memory for priority queue\n");
        return;
    }
    pq->size = 0;
    pq->capacity = capacity;
}

void swapNodes(Node **a, Node **b)
{
    Node *t = *a;
    *a = *b;
    *b = t;
}

void heapify(PriorityQueue *pq, int idx)
{
    int smallest = idx;
    int left = 2 * idx + 1;
    int right = 2 * idx + 2;
    if (left < pq->size && pq->nodes[left]->freq < pq->nodes[smallest]->freq)
        smallest = left;
    if (right < pq->size && pq->nodes[right]->freq < pq->nodes[smallest]->freq)
        smallest = right;
    if (smallest != idx)
    {
        swapNodes(&pq->nodes[idx], &pq->nodes[smallest]);
        heapify(pq, smallest);
    }
}

void insNode(PriorityQueue *pq, Node *node)
{
    if (pq->size == pq->capacity) {
        fprintf(stderr, "Priority queue is full\n");
        return;
    }
    pq->nodes[pq->size] = node;
    int idx = pq->size++;
    while (idx > 0 && pq->nodes[(idx - 1) / 2]->freq > pq->nodes[idx]->freq)
    {
        swapNodes(&pq->nodes[idx], &pq->nodes[(idx - 1) / 2]);
        idx = (idx - 1) / 2;
    }
}

Node *extractMinNode(PriorityQueue *pq)
{
    if (pq->size == 0)
        return NULL;
    Node *min_node = pq->nodes[0];
    pq->nodes[0] = pq->nodes[--pq->size];
    heapify(pq, 0);
    return min_node;
}

freq_t freqCount(FILE *in, freq_t freq[256], int header, long offset)
{
    byte sym;
    freq_t total_size = 0;
    if (fseek(in, header ? offset : 0, SEEK_SET) != 0) {
        fprintf(stderr, "Failed to seek in input file\n");
        return 0;
    }
    while (fread(&sym, 1, 1, in) == 1)
    {
        freq[sym]++;
        total_size++;
    }
    return total_size;
}

void makeCodeTable(const Node *node, Code temp, Code table[256])
{
    if (!node)
        return;
    if (!node->left && !node->right)
    {
        table[node->symbol] = temp;
    }
    else
    {
        Code code_left = temp;
        AddBit(&code_left, 0);
        makeCodeTable(node->left, code_left, table);
        Code code_right = temp;
        AddBit(&code_right, 1);
        makeCodeTable(node->right, code_right, table);
    }
}

Node *buildHuffmanTree(freq_t freq[256])
{
    PriorityQueue pq;
    initPriorityQueue(&pq, 256);
    for (int i = 0; i < 256; ++i)
    {
        if (freq[i] > 0)
        {
            Node *node = CreateLeaf((byte)i, freq[i]);
            if (node)
                insNode(&pq, node);
        }
    }
    while (pq.size > 1)
    {
        Node *left_node = extractMinNode(&pq);
        Node *right_node = extractMinNode(&pq);
        if (left_node && right_node)
        {
            Node *parent = newInNode(left_node, right_node);
            if (parent)
                insNode(&pq, parent);
        }
    }
    Node *root = extractMinNode(&pq);
    free(pq.nodes);
    return root;
}

void serializeHuffmanTree(const Node *node, bitWrite *bw)
{
    if (!node)
        return;
    if (!node->left && !node->right) //если лист
    {
        WriteBit(bw, 0);
        WriteBits(bw, node->symbol);
    }
    else
    {
        WriteBit(bw, 1);
        serializeHuffmanTree(node->left, bw);
        serializeHuffmanTree(node->right, bw);
    }
}

Node *deserializeHuffmanTree(bitRead *br)
{
    int bit = ReadBit(br);
    if (bit == -1)
        return NULL;
    if (bit == 0)
    {
        byte sym = ReadBits(br);
        return CreateLeaf(sym, 0);
    }
    Node *left = deserializeHuffmanTree(br);
    if (!left)
        return NULL;
    Node *right = deserializeHuffmanTree(br);
    if (!right)
    {
        freeHuffmanTree(left);
        return NULL;
    }
    return newInNode(left, right);
}

void compressData(FILE *in, FILE *out, int header, long offset)
{
    freq_t freq[256] = {0};
    freq_t file_size = freqCount(in, freq, header, offset);
    if (file_size == 0)
    {
        uint32_t size = 0;
        fwrite(&size, sizeof(uint32_t), 1, out);
        return;
    }

    Node *root_node = buildHuffmanTree(freq);
    if (!root_node)
        return;

    uint32_t size = (uint32_t)file_size;
    fwrite(&size, sizeof(uint32_t), 1, out);

    bitWrite bw;
    initBitWrite(&bw, out);
    serializeHuffmanTree(root_node, &bw);

    Code table[256] = {{0}};
    Code empty_code = {0};
    makeCodeTable(root_node, empty_code, table);
    if (fseek(in, header ? offset : 0, SEEK_SET) != 0) {
        fprintf(stderr, "Failed to seek in input file\n");
        freeHuffmanTree(root_node);
        return;
    }

    byte sym;
    while (fread(&sym, 1, 1, in) == 1)
    {
        Code code = table[sym];
        for (int i = 0; i < code.length; ++i)
        {
            int byte_idx = i / BYTE_SIZE;
            int bit_pos = i % BYTE_SIZE;
            int bit = (code.bit_arr[byte_idx] >> (BYTE_SIZE - 1 - bit_pos)) & 1;
            WriteBit(&bw, bit);
        }
    }
    flushBitWrite(&bw);
    freeHuffmanTree(root_node);
}

void decompressData(FILE *in, FILE *out, int header)
{
    if (fseek(in, header ? 1 : 0, SEEK_SET) != 0) {
        fprintf(stderr, "Failed to seek in input file\n");
        return;
    }
    uint32_t data_length;
    if (fread(&data_length, sizeof(uint32_t), 1, in) != 1)
        return;
    if (data_length == 0)
        return;

    bitRead br;
    initBitRead(&br, in);
    Node *root_node = deserializeHuffmanTree(&br);
    if (!root_node)
    {
        printf("Incorrect tree\n");
        return;
    }

    if (!root_node->left && !root_node->right)
    {
        byte sym = root_node->symbol;
        for (uint32_t i = 0; i < data_length; ++i)
        {
            fwrite(&sym, 1, 1, out);
        }
    }
    else
    {
        uint32_t dec_freq = 0;
        Node *current = root_node;
        while (dec_freq < data_length)
        {
            int bit = ReadBit(&br);
            if (bit == -1)
            {
                printf("Unexpected end of file\n");
                break;
            }
            current = bit ? current->right : current->left;
            if (!current)
            {
                printf("Invalid code\n");
                break;
            }
            if (!current->left && !current->right)
            {
                fwrite(&current->symbol, 1, 1, out);
                dec_freq++;
                current = root_node;
            }
        }
        if (dec_freq != data_length)
        {
            printf("Decompressed %u symbols, expected %u\n", dec_freq, data_length);
        }
    }
    freeHuffmanTree(root_node);
}

int main(int argc, char *argv[])
{
    FILE *in = NULL;
    FILE *out = NULL;
    byte mode = 0;
    long file_offset = 0;
    int skip_first_byte = 0;

    if (argc == 1)
    {
        skip_first_byte = 1;
        in = fopen("in.txt", "rb");
        if (!in)
        {
            printf("Failed to open input file\n");
            return 1;
        }
        if (fread(&mode, 1, 1, in) != 1)
        {
            printf("Failed to read mode byte\n");
            fclose(in);
            return 1;
        }
        if (mode != 'c' && mode != 'd')
        {
            printf("Invalid mode (%c)\n", mode);
            fclose(in);
            return 1;
        }
        file_offset = ftell(in);
        out = fopen("out.txt", "wb");
        if (!out)
        {
            printf("Failed to open output file\n");
            fclose(in);
            return 1;
        }
    }
    else if (argc == 4)
    {
        if (strcmp(argv[1], "-c") == 0)
        {
            mode = 'c';
        }
        else if (strcmp(argv[1], "-d") == 0)
        {
            mode = 'd';
        }
        else
        {
            printf("Invalid mode (%s)\n", argv[1]);
            return 1;
        }
        in = fopen(argv[2], "rb");
        if (!in)
        {
            printf("Failed to open %s\n", argv[2]);
            return 1;
        }
        out = fopen(argv[3], "wb");
        if (!out)
        {
            printf("Failed to open %s\n", argv[3]);
            fclose(in);
            return 1;
        }
        file_offset = 0;
    }
    else
    {
        printf("Use: %s [-c|-d input_file output_file]\n", argv[0]);
        return 1;
    }

    if (mode == 'c')
    {
        compressData(in, out, skip_first_byte, file_offset);
    }
    else if (mode == 'd')
    {
        decompressData(in, out, skip_first_byte);
    }
    else
    {
        printf("Invalid mode (%c)\n", mode);
    }
    fclose(in);
    fclose(out);
    return 0;
}
