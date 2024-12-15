#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LEN 1000
#define INITIAL_STACK_SIZE 100

enum TokenType {
    END = 0,
    OPERATOR,
    OPERAND
};

struct Token {
    enum TokenType type;
    char operator;
    int operand;
};

struct Stack {
    int *elements;
    int topindex;
    int capacity;
};

void stack_init(struct Stack* s) {
    if (s == NULL) {
        exit(0);
    }
    s->elements = (int*)malloc(INITIAL_STACK_SIZE * sizeof(int));
    if (s->elements == NULL) {
        exit(0);
    }
    s->topindex = -1;
    s->capacity = INITIAL_STACK_SIZE;
}

void stack_free(struct Stack* s) {
    if (s != NULL) {
        free(s->elements);
    }
}

size_t stack_size(struct Stack* s) {
    if (s == NULL) {
        exit(0);
    }
    return s->topindex + 1;
}

void stack_resize(struct Stack* s) {
    if (s == NULL) {
        exit(0);
    }
    s->capacity *= 2;
    s->elements = (int*)realloc(s->elements, s->capacity * sizeof(int));
    if (s->elements == NULL) {
        exit(0);
    }
}

void stack_push(struct Stack* s, int x) {
    if (s == NULL) {
        exit(1);
    }
    if (s->topindex == s->capacity - 1) { // Переполнение
        stack_resize(s);
    }
    s->elements[++s->topindex] = x;
}

int stack_pop(struct Stack* s) {
    if (s == NULL) {
        exit(0);
    }
    if (s->topindex >= 0) {
        return s->elements[s->topindex--];
    }
    exit(0);
}


int stack_peek(struct Stack* s) {
    if (s == NULL) {
        exit(1);
    }
    if (s->topindex >= 0) {
        return s->elements[s->topindex];
    }
    exit(0);
}

int precedence(char op) {
    if (op == '+' || op == '-') return 1;
    if (op == '*' || op == '/') return 2;
    return 0;
}
int is_operator(char c) {
    return c == '+' || c == '-' || c == '*' || c == '/';
}

int tokenize(const char *expression, struct Token *tokens) {
    int i = 0, j = 0;
    while (expression[i] != '\0') {
        if (expression[i] == ' ' || expression[i] == '\t') {
            i++;
            continue;
        }
        if ((expression[i] >= '0' && expression[i] <= '9')) {
            tokens[j].type = OPERAND;
            tokens[j].operand = strtol(&expression[i], NULL, 10);  // Число
            j++;
            while (expression[i] >= '0' && expression[i] <= '9') {
                i++;
            }
        } else if (is_operator(expression[i]) || expression[i] == '(' || expression[i] == ')') {
            tokens[j].type = OPERATOR;
            tokens[j].operator = expression[i];
            j++;
            i++;
        } else {
            return -1; 
        }
    }
    tokens[j].type = END;
    return 0;
}

// Преобразует инфиксное выражение в постфиксное (ОПН)
int infix_to_rpn(struct Token *tokens, struct Token *output) {
    struct Stack op_stack;
    stack_init(&op_stack);
    int output_index = 0, i = 0;
    while (tokens[i].type != END) {
        if (tokens[i].type == OPERAND) {
            output[output_index++] = tokens[i];
        } else if (tokens[i].type == OPERATOR) {
            if (tokens[i].operator == '(') {
                stack_push(&op_stack, tokens[i].operator);
            } else if (tokens[i].operator == ')') {
                while (stack_size(&op_stack) > 0 && stack_peek(&op_stack) != '(') {
                    output[output_index].type = OPERATOR;
                    output[output_index].operator = stack_pop(&op_stack);
                    output_index++;
                }
                if (stack_size(&op_stack) == 0) {
                    return -1;
                }
                stack_pop(&op_stack); // Удаляем '('
            } else {
                while (stack_size(&op_stack) > 0 && precedence(stack_peek(&op_stack)) >= precedence(tokens[i].operator)) {
                    output[output_index].type = OPERATOR;
                    output[output_index].operator = stack_pop(&op_stack);
                    output_index++;
                }
                stack_push(&op_stack, tokens[i].operator);
            }
        }
        i++;
    }
    while (stack_size(&op_stack) > 0) {
        if (stack_peek(&op_stack) == '(') {
            return -1;
        }
        output[output_index].type = OPERATOR;
        output[output_index].operator = stack_pop(&op_stack);
        output_index++;
    }
    output[output_index].type = END;
    stack_free(&op_stack);
    return 0;
}

int evaluate_rpn(struct Token *rpn) {
    struct Stack stack;
    stack_init(&stack);
    int i = 0;
    while (rpn[i].type != END) {
        if (rpn[i].type == OPERAND) {
            stack_push(&stack, rpn[i].operand);
        } else if (rpn[i].type == OPERATOR) {
            int b = stack_pop(&stack);
            int a = stack_pop(&stack);
            switch (rpn[i].operator) {
                case '+': stack_push(&stack, a + b); break;
                case '-': stack_push(&stack, a - b); break;
                case '*': stack_push(&stack, a * b); break;
                case '/':
                    if (b == 0) {
                        printf("division by zero");
                        exit(0);
                    }
                    stack_push(&stack, a / b); break;
                default:
                    exit(0);
            }
        }
        i++;
    }
    int result = stack_pop(&stack);
    stack_free(&stack);
    return result;
}
int main() {
    char expression[MAX_LEN];
    if (fgets(expression, MAX_LEN, stdin) == NULL) {
        return 0;
    }
    expression[strcspn(expression, "\n")] = 0;
    struct Token tokens[MAX_LEN];
    if (tokenize(expression, tokens) == -1) {
        printf("syntax error");
        return 0;
    }
    struct Token rpn[MAX_LEN];
    if (infix_to_rpn(tokens, rpn) != 0) {
        printf("syntax error");
        return 0;
    }
    int result = evaluate_rpn(rpn);
    printf("%d\n", result);
    return 0;
}
