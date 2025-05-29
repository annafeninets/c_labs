#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define MAX_SIZE 256
#define BLOCK_SIZE 65536

// Error codes
#define ERR_OK 0
#define ERR_MEMORY -1
#define ERR_READ -2
#define ERR_INVALID -3
#define ERR_CODE_LENGTH -4

// Structure BitBuffer for bit-wise operations
typedef struct BitBuffer {
    unsigned char* data;
    size_t size;        // Size in bits
    size_t capacity;    // Capacity in bytes
    size_t bit_pos;     // Current bit position for reading
} BitBuffer;

int BitBuffer_Init(BitBuffer* bb, size_t initial_capacity) {
    if (initial_capacity > SIZE_MAX / 2) {
        return ERR_MEMORY;
    }
    bb->data = (unsigned char*)malloc(initial_capacity);
    if (!bb->data) {
        return ERR_MEMORY;
    }
    bb->size = 0;
    bb->capacity = initial_capacity;
    bb->bit_pos = 0;
    memset(bb->data, 0, initial_capacity);
    return ERR_OK;
}

int BitBuffer_EnsureCapacity(BitBuffer* bb, size_t additional_bits) {
    size_t required_bytes = (bb->size + additional_bits + 7) / 8;
    if (required_bytes > bb->capacity) {
        size_t new_capacity = (size_t)(bb->capacity * 2.0);
        if (new_capacity < required_bytes) new_capacity = required_bytes;
        unsigned char* new_data = (unsigned char*)realloc(bb->data, new_capacity);
        if (!new_data) {
            return ERR_MEMORY;
        }
        bb->data = new_data;
        memset(bb->data + bb->capacity, 0, new_capacity - bb->capacity);
        bb->capacity = new_capacity;
    }
    return ERR_OK;
}

int BitBuffer_AddBit(BitBuffer* bb, int bit) {
    if (BitBuffer_EnsureCapacity(bb, 1) != ERR_OK) return ERR_MEMORY;
    size_t byte_index = bb->size / 8;
    size_t bit_index = 7 - (bb->size % 8);
    if (bit) {
        bb->data[byte_index] |= (1 << bit_index);
    } else {
        bb->data[byte_index] &= ~(1 << bit_index);
    }
    bb->size++;
    return ERR_OK;
}

int BitBuffer_AddByte(BitBuffer* bb, unsigned char value) {
    if (BitBuffer_EnsureCapacity(bb, 8) != ERR_OK) return ERR_MEMORY;
    if (bb->size % 8 == 0) {
        bb->data[bb->size / 8] = value;
        bb->size += 8;
    } else {
        for (int i = 7; i >= 0; i--) {
            if (BitBuffer_AddBit(bb, (value >> i) & 1) != ERR_OK) return ERR_MEMORY;
        }
    }
    return ERR_OK;
}

int BitBuffer_AddBits(BitBuffer* bb, uint64_t value, int num_bits) {
    if (num_bits < 0 || num_bits > 64) return ERR_INVALID;
    if (BitBuffer_EnsureCapacity(bb, num_bits) != ERR_OK) return ERR_MEMORY;
    for (int i = num_bits - 1; i >= 0; i--) {
        if (BitBuffer_AddBit(bb, (value >> i) & 1) != ERR_OK) return ERR_MEMORY;
    }
    return ERR_OK;
}

int BitBuffer_GetBit(BitBuffer* bb, size_t index) {
    if (index >= bb->size) {
        return -1;
    }
    size_t byte_index = index / 8;
    size_t bit_index = 7 - (index % 8);
    return (bb->data[byte_index] >> bit_index) & 1;
}

int BitBuffer_ReadBits(BitBuffer* bb, int num_bits, uint64_t* value) {
    if (bb->bit_pos + num_bits > bb->size) {
        return ERR_INVALID;
    }
    *value = 0;
    for (int i = 0; i < num_bits; i++) {
        int bit = BitBuffer_GetBit(bb, bb->bit_pos++);
        if (bit == -1) {
            return ERR_INVALID;
        }
        *value = (*value << 1) | bit;
    }
    return ERR_OK;
}

void BitBuffer_WriteToFile(BitBuffer* bb, FILE* out) {
    size_t bytes_to_write = (bb->size + 7) / 8;
    fwrite(bb->data, 1, bytes_to_write, out);
}

void BitBuffer_Destroy(BitBuffer* bb) {
    if (bb->data) {
        free(bb->data);
        bb->data = NULL;
    }
    bb->size = 0;
    bb->capacity = 0;
    bb->bit_pos = 0;
}

typedef struct Node {
    unsigned char data;
    unsigned long freq;
    struct Node *left, *right;
} Node;

typedef struct PairingNode {
    Node* node;
    struct PairingNode *child, *sibling, *prev;
} PairingNode;

typedef struct PairingHeap {
    PairingNode *root;
} PairingHeap;

typedef struct Code {
    uint64_t bits;
    int length;
} Code;

Node* newNode(unsigned char data, unsigned long freq) {
    Node* node = (Node*)malloc(sizeof(Node));
    if (!node) {
        return NULL;
    }
    node->data = data;
    node->freq = freq;
    node->left = node->right = NULL;
    return node;
}

PairingNode* newPairingNode(Node* node) {
    PairingNode* pnode = (PairingNode*)malloc(sizeof(PairingNode));
    if (!pnode) {
        return NULL;
    }
    pnode->node = node;
    pnode->child = pnode->sibling = pnode->prev = NULL;
    return pnode;
}

PairingHeap* createPairingHeap() {
    PairingHeap* heap = (PairingHeap*)malloc(sizeof(PairingHeap));
    if (!heap) {
        return NULL;
    }
    heap->root = NULL;
    return heap;
}

int comparePairingNodes(PairingNode* a, PairingNode* b) {
    return a->node->freq < b->node->freq ? -1 : (a->node->freq > b->node->freq ? 1 : 0);
}

PairingNode* mergePairingHeaps(PairingNode* a, PairingNode* b) {
    if (!a) return b;
    if (!b) return a;

    if (comparePairingNodes(a, b) <= 0) {
        a->prev = NULL;
        b->prev = a;
        b->sibling = a->child;
        if (a->child) a->child->prev = b;
        a->child = b;
        return a;
    } else {
        b->prev = NULL;
        a->prev = b;
        a->sibling = b->child;
        if (b->child) b->child->prev = a;
        b->child = a;
        return b;
    }
}

void insertPairingHeap(PairingHeap* heap, Node* node) {
    if (!node) return;
    PairingNode* pnode = newPairingNode(node);
    if (!pnode) {
        free(node);
        return;
    }
    heap->root = mergePairingHeaps(heap->root, pnode);
}

PairingNode* twoPassMerge(PairingNode* list) {
    if (!list || !list->sibling) return list;

    PairingNode *a = list;
    PairingNode *b = list->sibling;
    PairingNode *next = b ? b->sibling : NULL;

    a->sibling = NULL;
    if (b) b->sibling = NULL;

    PairingNode* merged = mergePairingHeaps(a, b);
    PairingNode* rest = twoPassMerge(next);
    return mergePairingHeaps(merged, rest);
}

Node* extractMinPairingHeap(PairingHeap* heap) {
    if (!heap->root) return NULL;

    PairingNode* minNode = heap->root;
    Node* result = minNode->node;

    heap->root = twoPassMerge(minNode->child);
    if (heap->root) heap->root->prev = NULL;

    free(minNode);
    return result;
}
void freePairingNode(PairingNode* pnode) {
    if (!pnode) return;
    freePairingNode(pnode->child);
    freePairingNode(pnode->sibling);
    free(pnode->node);
    free(pnode);
}
void freePairingHeap(PairingHeap* heap) {
    if (!heap) return;
    freePairingNode(heap->root);
    free(heap);
}
PairingHeap* createAndBuildPairingHeap(unsigned char data[], unsigned long freq[], int size) {
    PairingHeap* heap = createPairingHeap();
    if (!heap) return NULL;
    for (int i = 0; i < size; ++i) {
        Node* node = newNode(data[i], freq[i]);
        if (!node) {
            freePairingHeap(heap);
            return NULL;
        }
        insertPairingHeap(heap, node);
    }
    return heap;
}
void freeHuffmanTree(Node* root) {
    if (!root) return;
    freeHuffmanTree(root->left);
    freeHuffmanTree(root->right);
    free(root);
}
Node* buildHuffmanTree(unsigned char data[], unsigned long freq[], int size) {
    if (size < 1) return NULL;
    if (size == 1) {
        Node* root = newNode(255, freq[0]);
        if (!root) return NULL;
        root->left = newNode(data[0], freq[0]);
        if (!root->left) {
            free(root);
            return NULL;
        }
        return root;
    }
    Node *left, *right, *top;
    PairingHeap* heap = createAndBuildPairingHeap(data, freq, size);
    if (!heap) return NULL;
    while (heap->root && (heap->root->sibling || heap->root->child)) {
        left = extractMinPairingHeap(heap);
        if (!left) {
            freePairingHeap(heap);
            return NULL;
        }
        right = extractMinPairingHeap(heap);
        if (!right) {
            freeHuffmanTree(left);
            freePairingHeap(heap);
            return NULL;
        }
        top = newNode(255, left->freq + right->freq);
        if (!top) {
            freeHuffmanTree(left);
            freeHuffmanTree(right);
            freePairingHeap(heap);
            return NULL;
        }
        top->left = left;
        top->right = right;
        insertPairingHeap(heap, top);
    }
    Node* root = extractMinPairingHeap(heap);
    freePairingHeap(heap);
    return root;
}
int storeCodes(Node* root, int arr[], int top, Code* codes, int* symbol_to_index) {
    if (root->left) {
        arr[top] = 0;
        if (storeCodes(root->left, arr, top + 1, codes, symbol_to_index) != ERR_OK) {
            return ERR_CODE_LENGTH;
        }
    }
    if (root->right) {
        arr[top] = 1;
        if (storeCodes(root->right, arr, top + 1, codes, symbol_to_index) != ERR_OK) {
            return ERR_CODE_LENGTH;
        }
    }
    if (!root->left && !root->right) {
        int index = symbol_to_index[root->data];
        if (index >= 0) {
            if (top > 64) {
                return ERR_CODE_LENGTH;
            }
            codes[index].length = top;
            codes[index].bits = 0;
            for (int i = 0; i < top; i++) {
                codes[index].bits = (codes[index].bits << 1) | arr[i];
            }
        }
    }
    return ERR_OK;
}
int serializeHuffmanTree(Node* root, BitBuffer* bb) {
    if (!root) {
        return ERR_INVALID;
    }
    if (!root->left && !root->right) {
        if (BitBuffer_AddBit(bb, 1) != ERR_OK) return ERR_MEMORY;
        if (BitBuffer_AddByte(bb, root->data) != ERR_OK) return ERR_MEMORY;
    } else {
        if (BitBuffer_AddBit(bb, 0) != ERR_OK) return ERR_MEMORY;
        if (serializeHuffmanTree(root->left, bb) != ERR_OK) return ERR_MEMORY;
        if (serializeHuffmanTree(root->right, bb) != ERR_OK) return ERR_MEMORY;
    }
    return ERR_OK;
}
Node* deserializeHuffmanTree(BitBuffer* bb) {
    if (bb->bit_pos >= bb->size) {
        return NULL;
    }
    int bit = BitBuffer_GetBit(bb, bb->bit_pos++);
    if (bit == -1) {
        return NULL;
    }
    if (bit == 1) {
        if (bb->bit_pos + 8 > bb->size) {
            return NULL;
        }
        uint64_t c;
        if (BitBuffer_ReadBits(bb, 8, &c) != ERR_OK) {
            return NULL;
        }
        return newNode((unsigned char)c, 0);
    } else {
        Node* node = newNode(255, 0);
        if (!node) return NULL;
        node->left = deserializeHuffmanTree(bb);
        if (!node->left) {
            free(node);
            return NULL;
        }
        node->right = deserializeHuffmanTree(bb);
        if (!node->right) {
            freeHuffmanTree(node->left);
            free(node);
            return NULL;
        }
        return node;
    }
}
int refillBitBuffer(BitBuffer* bb, FILE* in, size_t* bytes_remaining, size_t chunk_size) {
    if (bb->bit_pos >= bb->size) {
        bb->size = 0;
        bb->bit_pos = 0;
        if (*bytes_remaining > 0) {
            size_t bytes_to_read = *bytes_remaining < chunk_size ? *bytes_remaining : chunk_size;
            size_t bytes_read = fread(bb->data, 1, bytes_to_read, in);
            if (bytes_read == 0 && *bytes_remaining > 0 && !feof(in)) {
                return ERR_READ;
            }
            bb->size = bytes_read * 8;
            *bytes_remaining -= bytes_read;
            memset(bb->data + bytes_read, 0, bb->capacity - bytes_read);
        }
    }
    return ERR_OK;
}
Node* deserializeHuffmanTreeChunked(BitBuffer* bb, FILE* in, size_t* bytes_remaining, size_t chunk_size, size_t* leaf_count, size_t* bits_consumed) {
    if (bb->bit_pos >= bb->size && *bytes_remaining > 0) {
        if (refillBitBuffer(bb, in, bytes_remaining, chunk_size) != ERR_OK) {
            return NULL;
        }
    }

    if (bb->bit_pos >= bb->size && *bytes_remaining == 0) {
        return NULL;
    }

    int bit = BitBuffer_GetBit(bb, bb->bit_pos++);
    if (bit == -1) {
        return NULL;
    }
    (*bits_consumed)++;

    if (bit == 1) {
        unsigned char c = 0;
        for (int i = 7; i >= 0; i--) {
            if (bb->bit_pos >= bb->size && *bytes_remaining > 0) {
                if (refillBitBuffer(bb, in, bytes_remaining, chunk_size) != ERR_OK) {
                    return NULL;
                }
            }
            if (bb->bit_pos >= bb->size) {
                return NULL;
            }
            int b = BitBuffer_GetBit(bb, bb->bit_pos++);
            if (b == -1) {
                return NULL;
            }
            c |= (b << i);
            (*bits_consumed)++;
        }
        (*leaf_count)++;
        return newNode(c, 0);
    } else {
        Node* node = newNode(255, 0);
        if (!node) {
            return NULL;
        }
        node->left = deserializeHuffmanTreeChunked(bb, in, bytes_remaining, chunk_size, leaf_count, bits_consumed);
        if (!node->left) {
            free(node);
            return NULL;
        }
        node->right = deserializeHuffmanTreeChunked(bb, in, bytes_remaining, chunk_size, leaf_count, bits_consumed);
        if (!node->right) {
            freeHuffmanTree(node->left);
            free(node);
            return NULL;
        }
        return node;
    }
}
size_t countLeaves(Node* root) {
    if (!root) return 0;
    if (!root->left && !root->right) return 1;
    return countLeaves(root->left) + countLeaves(root->right);
}
void logHuffmanCodes(Node* root, int* arr, int top, FILE* fp) {
    if (root->left) {
        arr[top] = 0;
        logHuffmanCodes(root->left, arr, top + 1, fp);
    }
    if (root->right) {
        arr[top] = 1;
        logHuffmanCodes(root->right, arr, top + 1, fp);
    }
    if (!root->left && !root->right) {
        uint64_t code = 0;
        for (int i = 0; i < top; i++) {
            code = (code << 1) | arr[i];
        }
    }
}
static int calc_required_bits(uint64_t n) {
    if (n == 0) return 1;
    int bits = 0;
    uint64_t temp = n;
    while (temp > 0) {
        temp >>= 1;
        bits++;
    }
    return bits;
}

int compressData(FILE* in, size_t file_size, FILE* out) {
    if (file_size == 0) {
        BitBuffer bb;
        if (BitBuffer_Init(&bb, 8) != ERR_OK) {
            return ERR_MEMORY;
        }
        if (BitBuffer_AddByte(&bb, 0) != ERR_OK) {
            BitBuffer_Destroy(&bb);
            return ERR_MEMORY;
        }
        BitBuffer_WriteToFile(&bb, out);
        BitBuffer_Destroy(&bb);
        return ERR_OK;
    }

    unsigned long freq[MAX_SIZE] = {0};
    unsigned char* buffer = (unsigned char*)malloc(BLOCK_SIZE);
    if (!buffer) {
        return ERR_MEMORY;
    }
    size_t bytes_remaining = file_size;
    fseek(in, 1, SEEK_SET);
    while (bytes_remaining > 0) {
        size_t bytes_to_read = bytes_remaining < BLOCK_SIZE ? bytes_remaining : BLOCK_SIZE;
        size_t bytes_read = fread(buffer, 1, bytes_to_read, in);
        if (bytes_read != bytes_to_read) {
            free(buffer);
            return ERR_READ;
        }
        for (size_t i = 0; i < bytes_read; i++) {
            freq[buffer[i]]++;
        }
        bytes_remaining -= bytes_read;
    }

    int unique_chars = 0;
    for (int i = 0; i < MAX_SIZE; i++) {
        if (freq[i] > 0) unique_chars++;
    }

    unsigned char unique_chars_to_write = (unique_chars == 256) ? 255 : unique_chars;

    if (unique_chars == 1) {
        BitBuffer bb;
        if (BitBuffer_Init(&bb, 16) != ERR_OK) {
            free(buffer);
            return ERR_MEMORY;
        }
        if (BitBuffer_AddByte(&bb, 1) != ERR_OK) {
            free(buffer);
            BitBuffer_Destroy(&bb);
            return ERR_MEMORY;
        }
        int freq_bits = calc_required_bits(file_size);
        if (freq_bits > 32) {
            free(buffer);
            BitBuffer_Destroy(&bb);
            return ERR_INVALID;
        }
        if (BitBuffer_AddBits(&bb, freq_bits, 5) != ERR_OK) {
            free(buffer);
            BitBuffer_Destroy(&bb);
            return ERR_MEMORY;
        }
        for (int i = 0; i < MAX_SIZE; i++) {
            if (freq[i] > 0) {
                if (BitBuffer_AddByte(&bb, i) != ERR_OK ||
                    BitBuffer_AddBits(&bb, freq[i], freq_bits) != ERR_OK) {
                    free(buffer);
                    BitBuffer_Destroy(&bb);
                    return ERR_MEMORY;
                }
                break;
            }
        }
        BitBuffer_WriteToFile(&bb, out);
        BitBuffer_Destroy(&bb);
        free(buffer);
        return ERR_OK;
    }

    size_t data_size = unique_chars;
    size_t codes_size = unique_chars * sizeof(Code);
    size_t data_offset = 0;
    size_t codes_offset = (data_size + 7) & ~7;
    size_t total_size = codes_offset + codes_size;

    unsigned char* huffman_buffer = (unsigned char*)malloc(total_size);
    if (!huffman_buffer) {
        free(buffer);
        return ERR_MEMORY;
    }

    unsigned char* data = huffman_buffer + data_offset;
    unsigned long* freq_data = (unsigned long*)malloc(unique_chars * sizeof(unsigned long));
    if (!freq_data) {
        free(buffer);
        free(huffman_buffer);
        return ERR_MEMORY;
    }
    Code* codes = (Code*)(huffman_buffer + codes_offset);
    memset(codes, 0, codes_size);

    int symbol_to_index[MAX_SIZE];
    memset(symbol_to_index, -1, sizeof(symbol_to_index));

    int idx = 0;
    for (int i = 0; i < MAX_SIZE; i++) {
        if (freq[i] > 0) {
            data[idx] = i;
            freq_data[idx] = freq[i];
            symbol_to_index[i] = idx;
            idx++;
        }
    }

    Node* root = buildHuffmanTree(data, freq_data, unique_chars);
    if (!root) {
        free(buffer);
        free(huffman_buffer);
        free(freq_data);
        return ERR_MEMORY;
    }

    int arr[256];
    if (storeCodes(root, arr, 0, codes, symbol_to_index) != ERR_OK) {
        free(buffer);
        free(huffman_buffer);
        free(freq_data);
        freeHuffmanTree(root);
        return ERR_CODE_LENGTH;
    }

    size_t data_bits = 0;
    fseek(in, 1, SEEK_SET);
    bytes_remaining = file_size;
    size_t total_symbols = 0;
    while (bytes_remaining > 0) {
        size_t bytes_to_read = bytes_remaining < BLOCK_SIZE ? bytes_remaining : BLOCK_SIZE;
        size_t bytes_read = fread(buffer, 1, bytes_to_read, in);
        if (bytes_read != bytes_to_read) {
            free(buffer);
            free(huffman_buffer);
            free(freq_data);
            freeHuffmanTree(root);
            return ERR_READ;
        }
        for (size_t i = 0; i < bytes_read; i++) {
            int index = symbol_to_index[buffer[i]];
            if (index < 0 || index >= unique_chars) {
                free(buffer);
                free(huffman_buffer);
                free(freq_data);
                freeHuffmanTree(root);
                return ERR_INVALID;
            }
            data_bits += codes[index].length;
            total_symbols++;
        }
        bytes_remaining -= bytes_read;
    }
    if (total_symbols != file_size) {
        free(buffer);
        free(huffman_buffer);
        free(freq_data);
        freeHuffmanTree(root);
        return ERR_INVALID;
    }

    int data_bits_length = calc_required_bits(data_bits);
    if (data_bits_length > 32) {
        free(buffer);
        free(huffman_buffer);
        free(freq_data);
        freeHuffmanTree(root);
        return ERR_INVALID;
    }

    BitBuffer bb;
    size_t tree_bits = unique_chars * 9 + (unique_chars - 1);
    size_t header_bits = 8 + 5 + data_bits_length;
    size_t total_bits = header_bits + tree_bits + data_bits;
    size_t min_capacity = (total_bits + 7) / 8;
    size_t estimated_capacity = (size_t)(min_capacity * 1.5);
    if (estimated_capacity < 524288) estimated_capacity = 524288;

    int init_attempts = 0;
    const int max_attempts = 3;
    size_t current_capacity = estimated_capacity;

    while (init_attempts < max_attempts) {
        if (BitBuffer_Init(&bb, current_capacity) == ERR_OK) {
            break;
        }
        init_attempts++;
        if (init_attempts == 1) {
            current_capacity = min_capacity + 262144;
        } else if (init_attempts == 2) {
            current_capacity = min_capacity;
        }
    }

    if (init_attempts >= max_attempts) {
        size_t chunk_size = BLOCK_SIZE * 4;
        size_t chunk_capacity = (chunk_size * 8 + 7) / 8;
        if (BitBuffer_Init(&bb, chunk_capacity) != ERR_OK) {
            free(buffer);
            free(huffman_buffer);
            free(freq_data);
            freeHuffmanTree(root);
            return ERR_MEMORY;
        }

        if (BitBuffer_AddByte(&bb, unique_chars_to_write) != ERR_OK ||
            serializeHuffmanTree(root, &bb) != ERR_OK ||
            BitBuffer_AddBits(&bb, data_bits_length, 5) != ERR_OK ||
            BitBuffer_AddBits(&bb, data_bits, data_bits_length) != ERR_OK) {
            freeHuffmanTree(root);
            free(buffer);
            free(huffman_buffer);
            free(freq_data);
            BitBuffer_Destroy(&bb);
            return ERR_MEMORY;
        }

        size_t header_bytes = (bb.size + 7) / 8;
        size_t total_bytes_written = header_bytes;
        fwrite(bb.data, 1, header_bytes, out);
        total_bytes_written += header_bytes;
        total_bytes_written = header_bytes;
        bb.size = 0;
        bb.bit_pos = 0;
        memset(bb.data, 0, bb.capacity);

        fseek(in, 1, SEEK_SET);
        bytes_remaining = file_size;
        size_t total_data_bits_written = 0;

        while (bytes_remaining > 0) {
            size_t bytes_to_read = bytes_remaining < BLOCK_SIZE ? bytes_remaining : BLOCK_SIZE;
            size_t bytes_read = fread(buffer, 1, bytes_to_read, in);
            if (bytes_read != bytes_to_read) {
                free(buffer);
                free(huffman_buffer);
                free(freq_data);
                freeHuffmanTree(root);
                BitBuffer_Destroy(&bb);
                return ERR_READ;
            }
            for (size_t i = 0; i < bytes_read; i++) {
                int index = symbol_to_index[buffer[i]];
                if (index < 0 || index >= unique_chars) {
                    free(buffer);
                    free(huffman_buffer);
                    free(freq_data);
                    freeHuffmanTree(root);
                    BitBuffer_Destroy(&bb);
                    return ERR_INVALID;
                }
                uint64_t code = codes[index].bits;
                int len = codes[index].length;

                if (BitBuffer_AddBits(&bb, code, len) != ERR_OK) {
                    free(buffer);
                    free(huffman_buffer);
                    free(freq_data);
                    freeHuffmanTree(root);
                    BitBuffer_Destroy(&bb);
                    return ERR_MEMORY;
                }
                total_data_bits_written += len;

                size_t bytes_in_buffer = (bb.size + 7) / 8;
                if (bytes_in_buffer >= chunk_capacity - 512) {
                    size_t complete_bytes = bb.size / 8;
                    if (complete_bytes > 0) {
                        fwrite(bb.data, 1, complete_bytes, out);
                        total_bytes_written += complete_bytes;
                        size_t remaining_bits = bb.size % 8;
                        if (remaining_bits > 0) {
                            unsigned char last_byte = bb.data[complete_bytes];
                            bb.data[0] = last_byte;
                            bb.size = remaining_bits;
                        } else {
                            bb.size = 0;
                        }
                        bb.bit_pos = 0;
                        memset(bb.data + (bb.size + 7) / 8, 0, bb.capacity - (bb.size + 7) / 8);
                    }
                }
            }
            bytes_remaining -= bytes_read;
        }

        if (total_data_bits_written != data_bits) {
            free(buffer);
            free(huffman_buffer);
            free(freq_data);
            freeHuffmanTree(root);
            BitBuffer_Destroy(&bb);
            return ERR_INVALID;
        }

        if (bb.size > 0) {
            size_t total_bits_written_so_far = total_bytes_written * 8;
            size_t remaining_bits_needed = total_bits - total_bits_written_so_far;

            if (remaining_bits_needed > bb.size) {
                free(buffer);
                free(huffman_buffer);
                free(freq_data);
                freeHuffmanTree(root);
                BitBuffer_Destroy(&bb);
                return ERR_INVALID;
            }
            bb.size = remaining_bits_needed;

            size_t bytes_to_write = (remaining_bits_needed + 7) / 8;
            if (remaining_bits_needed % 8 != 0) {
                size_t complete_bytes = remaining_bits_needed / 8;
                size_t extra_bits = remaining_bits_needed % 8;
                if (extra_bits > 0) {
                    unsigned char mask = 0xFF << (8 - extra_bits);
                    bb.data[complete_bytes] &= mask;
                }
            }

            fwrite(bb.data, 1, bytes_to_write, out);
            total_bytes_written += bytes_to_write;
        }
    } else {
        if (BitBuffer_AddByte(&bb, unique_chars_to_write) != ERR_OK ||
            serializeHuffmanTree(root, &bb) != ERR_OK ||
            BitBuffer_AddBits(&bb, data_bits_length, 5) != ERR_OK ||
            BitBuffer_AddBits(&bb, data_bits, data_bits_length) != ERR_OK) {
            freeHuffmanTree(root);
            free(buffer);
            free(huffman_buffer);
            free(freq_data);
            BitBuffer_Destroy(&bb);
            return ERR_MEMORY;
        }

        fseek(in, 1, SEEK_SET);
        bytes_remaining = file_size;
        size_t total_data_bits_written = 0;

        while (bytes_remaining > 0) {
            size_t bytes_to_read = bytes_remaining < BLOCK_SIZE ? bytes_remaining : BLOCK_SIZE;
            size_t bytes_read = fread(buffer, 1, bytes_to_read, in);
            if (bytes_read != bytes_to_read) {
                free(buffer);
                free(huffman_buffer);
                free(freq_data);
                freeHuffmanTree(root);
                BitBuffer_Destroy(&bb);
                return ERR_READ;
            }
            for (size_t i = 0; i < bytes_read; i++) {
                int index = symbol_to_index[buffer[i]];
                if (index < 0 || index >= unique_chars) {
                    free(buffer);
                    free(huffman_buffer);
                    free(freq_data);
                    freeHuffmanTree(root);
                    BitBuffer_Destroy(&bb);
                    return ERR_INVALID;
                }
                uint64_t code = codes[index].bits;
                int len = codes[index].length;

                if (BitBuffer_AddBits(&bb, code, len) != ERR_OK) {
                    free(buffer);
                    free(huffman_buffer);
                    free(freq_data);
                    freeHuffmanTree(root);
                    BitBuffer_Destroy(&bb);
                    return ERR_MEMORY;
                }
                total_data_bits_written += len;
            }
            bytes_remaining -= bytes_read;
        }

        if (total_data_bits_written != data_bits) {
            free(buffer);
            free(huffman_buffer);
            free(freq_data);
            freeHuffmanTree(root);
            BitBuffer_Destroy(&bb);
            return ERR_INVALID;
        }

        size_t bytes_to_write = (bb.size + 7) / 8;
        if (bb.size == total_bits && total_bits % 8 == 0) {
            bytes_to_write = total_bits / 8;
        }
        fwrite(bb.data, 1, bytes_to_write, out);
    }

    free(buffer);
    free(huffman_buffer);
    free(freq_data);
    freeHuffmanTree(root);
    BitBuffer_Destroy(&bb);
    return ERR_OK;
}
int decompressData(FILE* in, size_t file_size, FILE* out) {
    if (file_size < 1) {
        return ERR_INVALID;
    }

    fseek(in, 1, SEEK_SET);
    long current_pos = ftell(in);
    if (current_pos != 1) {
        return ERR_INVALID;
    }

    BitBuffer bb;
    size_t chunk_size = BLOCK_SIZE;
    size_t initial_read_size = file_size < chunk_size ? file_size : chunk_size;
    if (BitBuffer_Init(&bb, chunk_size) != ERR_OK) {
        return ERR_MEMORY;
    }

    size_t bytes_remaining = file_size;
    size_t bytes_read = fread(bb.data, 1, initial_read_size, in);
    if (bytes_read != initial_read_size || bytes_read == 0) {
        BitBuffer_Destroy(&bb);
        return ERR_READ;
    }
    bb.size = bytes_read * 8;
    bytes_remaining -= bytes_read;

    uint64_t unique_chars;
    if (BitBuffer_ReadBits(&bb, 8, &unique_chars) != ERR_OK) {
        BitBuffer_Destroy(&bb);
        return ERR_INVALID;
    }
    if (unique_chars == 255) unique_chars = 256;

    if (unique_chars == 0) {
        BitBuffer_Destroy(&bb);
        return ERR_OK;
    }

    if (unique_chars == 1) {
        if (refillBitBuffer(&bb, in, &bytes_remaining, chunk_size) != ERR_OK) {
            BitBuffer_Destroy(&bb);
            return ERR_READ;
        }
        uint64_t freq_bits;
        if (BitBuffer_ReadBits(&bb, 5, &freq_bits) != ERR_OK) {
            BitBuffer_Destroy(&bb);
            return ERR_INVALID;
        }
        if (freq_bits < 1 || freq_bits > 32) {
            BitBuffer_Destroy(&bb);
            return ERR_INVALID;
        }
        uint64_t c, freq;
        if (BitBuffer_ReadBits(&bb, 8, &c) != ERR_OK ||
            BitBuffer_ReadBits(&bb, freq_bits, &freq) != ERR_OK) {
            BitBuffer_Destroy(&bb);
            return ERR_INVALID;
        }
        unsigned char ch = (unsigned char)c;
        unsigned char output_buffer[BLOCK_SIZE];
        size_t output_index = 0;
        for (uint64_t i = 0; i < freq; i++) {
            output_buffer[output_index++] = ch;
            if (output_index >= BLOCK_SIZE) {
                if (fwrite(output_buffer, 1, output_index, out) != output_index) {
                    BitBuffer_Destroy(&bb);
                    return ERR_READ;
                }
                output_index = 0;
            }
        }
        if (output_index > 0) {
            if (fwrite(output_buffer, 1, output_index, out) != output_index) {
                BitBuffer_Destroy(&bb);
                return ERR_READ;
            }
        }
        BitBuffer_Destroy(&bb);
        return ERR_OK;
    }

    size_t leaf_count = 0;
    size_t bits_consumed = 0;
    Node* root = deserializeHuffmanTreeChunked(&bb, in, &bytes_remaining, chunk_size, &leaf_count, &bits_consumed);
    if (!root) {
        BitBuffer_Destroy(&bb);
        return ERR_INVALID;
    }
    if (leaf_count != unique_chars) {
        freeHuffmanTree(root);
        BitBuffer_Destroy(&bb);
        return ERR_INVALID;
    }

    if (bb.bit_pos >= bb.size && bytes_remaining > 0) {
        if (refillBitBuffer(&bb, in, &bytes_remaining, chunk_size) != ERR_OK) {
            freeHuffmanTree(root);
            BitBuffer_Destroy(&bb);
            return ERR_READ;
        }
    }
    uint64_t data_bits_length;
    if (BitBuffer_ReadBits(&bb, 5, &data_bits_length) != ERR_OK) {
        freeHuffmanTree(root);
        BitBuffer_Destroy(&bb);
        return ERR_INVALID;
    }
    if (data_bits_length < 1 || data_bits_length > 32) {
        freeHuffmanTree(root);
        BitBuffer_Destroy(&bb);
        return ERR_INVALID;
    }
    bits_consumed += 5;

    if (bb.bit_pos + data_bits_length > bb.size && bytes_remaining > 0) {
        if (refillBitBuffer(&bb, in, &bytes_remaining, chunk_size) != ERR_OK) {
            freeHuffmanTree(root);
            BitBuffer_Destroy(&bb);
            return ERR_READ;
        }
    }
    uint64_t data_bits;
    if (BitBuffer_ReadBits(&bb, data_bits_length, &data_bits) != ERR_OK) {
        freeHuffmanTree(root);
        BitBuffer_Destroy(&bb);
        return ERR_INVALID;
    }
    bits_consumed += data_bits_length;

    size_t expected_tree_bits = (unique_chars - 1) + unique_chars * (1 + 8);
    size_t expected_header_bits = 8 + expected_tree_bits + 5 + data_bits_length;
    if (bb.bit_pos < expected_header_bits && bytes_remaining > 0) {
        if (refillBitBuffer(&bb, in, &bytes_remaining, chunk_size) != ERR_OK) {
            freeHuffmanTree(root);
            BitBuffer_Destroy(&bb);
            return ERR_READ;
        }
    }
    if (bb.bit_pos != expected_header_bits) {
        bb.bit_pos = expected_header_bits;
    }

    size_t total_bits_expected = expected_header_bits + data_bits;
    size_t file_bits_available = file_size * 8;
    if (file_bits_available < total_bits_expected) {
        freeHuffmanTree(root);
        BitBuffer_Destroy(&bb);
        return ERR_INVALID;
    }

    Node* current = root;
    size_t bits_processed = 0;
    unsigned char output_buffer[BLOCK_SIZE];
    size_t output_index = 0;
    size_t total_symbols = 0;

    while (bits_processed < data_bits) {
        if (bb.bit_pos >= bb.size && bits_processed < data_bits) {
            if (bytes_remaining > 0) {
                if (refillBitBuffer(&bb, in, &bytes_remaining, chunk_size) != ERR_OK) {
                    freeHuffmanTree(root);
                    BitBuffer_Destroy(&bb);
                    return ERR_READ;
                }
            } else if (bits_processed < data_bits) {
                freeHuffmanTree(root);
                BitBuffer_Destroy(&bb);
                return ERR_INVALID;
            }
        }

        if (bits_processed >= data_bits) {
            break;
        }

        if (bb.bit_pos >= bb.size) {
            freeHuffmanTree(root);
            BitBuffer_Destroy(&bb);
            return ERR_INVALID;
        }

        int bit = BitBuffer_GetBit(&bb, bb->bit_pos++);
        if (bit == -1) {
            freeHuffmanTree(root);
            BitBuffer_Destroy(&bb);
            return ERR_INVALID;
        }
        bits_processed++;

        current = bit ? current->right : current->left;
        if (!current) {
            freeHuffmanTree(root);
            BitBuffer_Destroy(&bb);
            return ERR_INVALID;
        }
        if (!current->left && !current->right) {
            output_buffer[output_index++] = current->data;
            total_symbols++;
            if (output_index >= BLOCK_SIZE) {
                if (fwrite(output_buffer, 1, output_index, out) != output_index) {
                    freeHuffmanTree(root);
                    BitBuffer_Destroy(&bb);
                    return ERR_READ;
                }
                output_index = 0;
            }
            current = root;
        }
    }

    if (current != root) {
        freeHuffmanTree(root);
        BitBuffer_Destroy(&bb);
        return ERR_INVALID;
    }

    if (output_index > 0) {
        if (fwrite(output_buffer, 1, output_index, out) != output_index) {
            freeHuffmanTree(root);
            BitBuffer_Destroy(&bb);
            return ERR_READ;
        }
    }

    if (bits_processed != data_bits) {
        freeHuffmanTree(root);
        BitBuffer_Destroy(&bb);
        return ERR_INVALID;
    }

    size_t excess_bits = (bytes_remaining * 8) + (bb.size - bb.bit_pos);
    if (excess_bits > 7) {
        freeHuffmanTree(root);
        BitBuffer_Destroy(&bb);
        return ERR_INVALID;
    }

    freeHuffmanTree(root);
    BitBuffer_Destroy(&bb);
    return ERR_OK;
}
int main() {
    FILE* in = fopen("in.txt", "rb");
    if (!in) {
        return 1;
    }

    fseek(in, 0, SEEK_END);
    size_t file_size = ftell(in);
    fseek(in, 0, SEEK_SET);

    char mode;
    if (fread(&mode, 1, 1, in) != 1) {
        fclose(in);
        return 1;
    }

    if (file_size < 1 || (mode != 'c' && mode != 'd')) {
        fclose(in);
        return 1;
    }

    file_size -= 1;

    FILE* out = fopen("out.txt", "wb");
    if (!out) {
        fclose(in);
        return 1;
    }

    int result;
    if (mode == 'c') {
        result = compressData(in, file_size, out);
    } else if (mode == 'd') {
        result = decompressData(in, file_size, out);
    } else {
        result = ERR_INVALID;
    }

    fclose(in);
    fclose(out);
    return result == ERR_OK ? 0 : 1;
}
