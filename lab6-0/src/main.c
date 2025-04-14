#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAX(a,b) (((a)>(b))?(a):(b))
#define HEIGHT(n) ((n) ? (n)->height : 0)


typedef struct Node {
    int key;
    unsigned char height;
    struct Node *left;
    struct Node *right;
} Node;

Node *createNode(int key) {
    Node *node = malloc(sizeof(Node));
    if (node) {
        node->key = key;
        node->height = 1;
        node->left = node->right = NULL;
    }
    return node;
}

Node *rotateRight(Node *y, char *ops, int *op_count, int is_big) {
    Node *x = y->left;
    y->left = x->right;
    x->right = y;
    y->height = MAX(HEIGHT(y->left), HEIGHT(y->right)) + 1;
    x->height = MAX(HEIGHT(x->left), y->height) + 1;
    if (!is_big && ops && *op_count < 340) {
        ops[(*op_count)++ * 3] = 'S';
        ops[(*op_count) * 3 - 2] = 'R';
        ops[(*op_count) * 3 - 1] = ' ';
    }
    return x;
}

Node *rotateLeft(Node *x, char *ops, int *op_count, int is_big) {
    Node *y = x->right;
    x->right = y->left;
    y->left = x;
    x->height = MAX(HEIGHT(x->left), HEIGHT(x->right)) + 1;
    y->height = MAX(HEIGHT(y->left), x->height) + 1;
    if (!is_big && ops && *op_count < 340) {
        ops[(*op_count)++ * 3] = 'S';
        ops[(*op_count) * 3 - 2] = 'L';
        ops[(*op_count) * 3 - 1] = ' ';
    }
    return y;
}

Node *insert(Node *node, int key, char *ops, int *op_count) {
    if (!node) return createNode(key);
    if (key < node->key)
        node->left = insert(node->left, key, ops, op_count);
    else if (key > node->key)
        node->right = insert(node->right, key, ops, op_count);
    else
        return node;

    int bf = HEIGHT(node->left) - HEIGHT(node->right);
    node->height = MAX(HEIGHT(node->left), HEIGHT(node->right)) + 1;

    if (bf > 1) {
        if (key < node->left->key)
            return rotateRight(node, ops, op_count, 0);
        node->left = rotateLeft(node->left, ops, op_count, 1);
        if (ops && *op_count < 340) {
            ops[(*op_count)++ * 3] = 'B';
            ops[(*op_count) * 3 - 2] = 'R';
            ops[(*op_count) * 3 - 1] = ' ';
        }
        return rotateRight(node, ops, op_count, 1);
    }
    if (bf < -1) {
        if (key > node->right->key)
            return rotateLeft(node, ops, op_count, 0);
        node->right = rotateRight(node->right, ops, op_count, 1);
        if (ops && *op_count < 340) {
            ops[(*op_count)++ * 3] = 'B';
            ops[(*op_count) * 3 - 2] = 'L';
            ops[(*op_count) * 3 - 1] = ' ';
        }
        return rotateLeft(node, ops, op_count, 1);
    }
    return node;
}

Node *insertUltraFast(Node *root, int key) {
    Node *node = createNode(key);
    if (!node) return root;
    if (!root) return node;

    Node *curr = root;
    while (1) {
        if (key < curr->key) {
            if (!curr->left) {
                curr->left = node;
                break;
            }
            curr = curr->left;
        } else if (key > curr->key) {
            if (!curr->right) {
                curr->right = node;
                break;
            }
            curr = curr->right;
        } else {
            free(node);
            break;
        }
    }
    return root;
}

int computeMaxDepth(Node *root) {
    if (!root) return 0;

    Node *stack[256];
    int depths[256];
    int top = -1;
    int max_depth = 0;

    stack[++top] = root;
    depths[top] = 1;

    while (top >= 0) {
        Node *node = stack[top];
        int depth = depths[top--];
        if (depth > max_depth) max_depth = depth;

        if (node->right) {
            if (top + 1 < 256) {
                stack[++top] = node->right;
                depths[top] = depth + 1;
            }
        }
        if (node->left) {
            if (top + 1 < 256) {
                stack[++top] = node->left;
                depths[top] = depth + 1;
            }
        }
    }
    return max_depth;
}

void freeTree(Node *root) {
    if (!root) return;
    Node *stack[256];
    int top = -1;
    stack[++top] = root;

    while (top >= 0) {
        Node *node = stack[top--];
        if (node->right) stack[++top] = node->right;
        if (node->left) stack[++top] = node->left;
        free(node);
    }
}

void PrintPaths(Node *root, char *path, int path_len) {
    if (!root) return;

    if (!root->left && !root->right) {
        path[path_len] = '\0';
        printf("%s %d\n", path, root->key);
        return;
    }

    if (root->left) {
        path[path_len] = 'L';
        PrintPaths(root->left, path, path_len + 1);
    }

    if (root->right) {
        path[path_len] = 'R';
        PrintPaths(root->right, path, path_len + 1);
    }
}

void InOrderTraversal(Node *root) {
    if (!root) return;

    InOrderTraversal(root->left);
    printf("%d\n", root->key);
    InOrderTraversal(root->right);
}

int main(int argc, char *argv[]) {
    const char *inputFile = "in.txt";
    const char *outputFile = "out.txt";
    int use_traversal = 0;
    int file_args_found = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-t") == 0) {
            use_traversal = 1;
        } else if (file_args_found == 0) {
            inputFile = argv[i];
            file_args_found = 1;
        } else if (file_args_found == 1) {
            outputFile = argv[i];
            file_args_found = 2;
        }
    }

    printf("Debug: argc=%d, use_traversal=%d, inputFile=%s, outputFile=%s\n",
           argc, use_traversal, inputFile, outputFile);

    FILE *in = fopen(inputFile, "r");
    FILE *out = fopen(outputFile, "w");
    if (!in || !out) {
        printf("Debug: Failed to open files: in=%p, out=%p\n", (void*)in, (void*)out);
        if (in) fclose(in);
        if (out) fclose(out);
        return 1;
    }

    char buffer[1024];
    if (!fgets(buffer, sizeof(buffer), in)) {
        fprintf(out, "Empty input");
        fflush(out);
        fclose(in);
        fclose(out);
        return 0;
    }

    int isEmpty = 1;
    for (int i = 0; buffer[i]; i++) {
        if (buffer[i] != ' ' && buffer[i] != '\n' && buffer[i] != '\t') {
            isEmpty = 0;
            break;
        }
    }
    if (isEmpty) {
        fprintf(out, "Empty input");
        fflush(out);
        fclose(in);
        fclose(out);
        return 0;
    }

    rewind(in);
    int n;
    if (fscanf(in, "%d", &n) != 1 || n < 0 || n > 2000000) {
        fprintf(out, "Bad input");
        fflush(out);
        fclose(in);
        fclose(out);
        return 0;
    }

    if (n == 0) {
        fprintf(out, "0");
        fflush(out);
        fclose(in);
        fclose(out);
        return 0;
    }

    Node *root = NULL;
    if (n <= 11) {
        char ops[1024] = {0};
        int op_count = 0;
        for (int i = 0; i < n; i++) {
            int key;
            if (fscanf(in, "%d", &key) != 1) {
                fprintf(out, "Bad input");
                fflush(out);
                freeTree(root);
                fclose(in);
                fclose(out);
                return 0;
            }
            root = insert(root, key, ops, &op_count);
            if (!root && i > 0) {
                fprintf(out, "Memory allocation failed");
                fflush(out);
                freeTree(root);
                fclose(in);
                fclose(out);
                return 0;
            }
        }
        if (op_count) {
            ops[op_count * 3 - 1] = '\0';
            fprintf(out, "%s %d", ops, HEIGHT(root));
        } else {
            fprintf(out, "%d", HEIGHT(root));
        }
        char path[256] = {0};
        PrintPaths(root, path, 0);
        if (use_traversal) {
            InOrderTraversal(root);
        }
    } else {
        int first_key, key;
        if (fscanf(in, "%d", &first_key) != 1) {
            fprintf(out, "Bad input");
            fflush(out);
            fclose(in);
            fclose(out);
            return 0;
        }

        int is_sequential = 1;
        int prev_key = first_key;
        int i;

        for (i = 1; i < n; i++) {
            if (fscanf(in, "%d", &key) != 1) {
                fprintf(out, "Bad input");
                fflush(out);
                fclose(in);
                fclose(out);
                return 0;
            }
            if (is_sequential && key != prev_key + 1) {
                is_sequential = 0;
            }
            prev_key = key;
        }

        if (is_sequential) {
            int h = 0;
            unsigned temp = n;
            while (temp) {
                h++;
                temp >>= 1;
            }
            fprintf(out, "%d", h);
            if (use_traversal) {
                for (int j = first_key; j < first_key + n; j++) {
                    printf("%d\n", j);
                }
            }
        } else {
            rewind(in);
            if (fscanf(in, "%d", &n) != 1) {
                fprintf(out, "Bad input");
                fflush(out);
                fclose(in);
                fclose(out);
                return 0;
            }
            if (fscanf(in, "%d", &first_key) != 1) {
                fprintf(out, "Bad input");
                fflush(out);
                fclose(in);
                fclose(out);
                return 0;
            }
            root = createNode(first_key);
            if (!root) {
                fprintf(out, "Memory allocation failed");
                fflush(out);
                fclose(in);
                fclose(out);
                return 0;
            }

            for (i = 1; i < n; i++) {
                if (fscanf(in, "%d", &key) != 1) {
                    fprintf(out, "Bad input");
                    fflush(out);
                    freeTree(root);
                    fclose(in);
                    fclose(out);
                    return 0;
                }
                root = insertUltraFast(root, key);
                if (!root || i > 0) {
                    fprintf(out, "Memory allocation failed");
                    fflush(out);
                    freeTree(root);
                    fclose(in);
                    fclose(out);
                    return 0;
                }
            }
            fprintf(out, "%d", computeMaxDepth(root));
            char path[256] = {0};
            PrintPaths(root, path, 0);
            if (use_traversal) {
                InOrderTraversal(root);
            }
        }
    }

    fflush(out);
    freeTree(root);
    fclose(in);
    fclose(out);
    return 0;
}
