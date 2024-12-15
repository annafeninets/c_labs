#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h> // Для функции isdigit

#define MAX_LEN 1000
#define STACK_SIZE 100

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
    int topid;
    int capacity;
};

void init_stack(struct Stack* s) {
    if (s == NULL) {
        exit(1);
    }
    s->elements = (int*)malloc(STACK_SIZE * sizeof(int));
    if (s->elements == NULL) {
        exit(1);
    }
    s->topid = -1;
    s->capacity = STACK_SIZE;
}

void stack_free(struct Stack* s) {
    if (s != NULL) {
        free(s->elements);
    }
}

size_t stack_size(struct Stack* s) {
    if (s == NULL) {
        exit(1);
    }
    return s->topid + 1;
}

void stack_resize(struct Stack* s) {
    if (s == NULL) {
        exit(1);
    }
    s->capacity *= 2;
    s->elements = (int*)realloc(s->elements, s->capacity * sizeof(int));
    if (s->elements == NULL) {
        exit(1);
    }
}

void stack_push(struct Stack* s, int x) {
    if (s == NULL) {
        exit(1);
    }
    if (s->topid == s->capacity - 1) {
        stack_resize(s);
    }
    s->elements[++s->topid] = x;
}

int stack_pop(struct Stack* s) {
    if (s == NULL) {
        exit(1);
    }
    if (s->topid >= 0) {
        return s->elements[s->topid--];
    }
    exit(1); // Если стек пуст, завершаем выполнение
}

int stack_peek(struct Stack* s) {
    if (s == NULL) {
        exit(1);
    }
    if (s->topid >= 0) {
        return s->elements[s->topid];
    }
    exit(1);
}

int priorityOp(char op) {
    if (op == '+' || op == '-') return 1;
    if (op == '*' || op == '/') return 2;
    return 0;
}

int is_operator(char c) {
    return c == '+' || c == '-' || c == '*' || c == '/';
}

int tokenize(const char *exp, struct Token *tokens) {
    int i = 0, j = 0;
    while (exp[i] != '\0') {
        if (exp[i] == ' ' || exp[i] == '\t') {
            i++;
            continue;
        }
        if (isdigit(exp[i])) {
            tokens[j].type = OPERAND;
            tokens[j].operand = strtol(&exp[i], NULL, 10);
            j++;
            while (isdigit(exp[i])) {
                i++;
            }
        } else if (is_operator(exp[i]) || exp[i] == '(' || exp[i] == ')') {
            tokens[j].type = OPERATOR;
            tokens[j].operator = exp[i];
            j++;
            i++;
        } else {
            return -1; // Некорректный символ
        }
    }
    tokens[j].type = END;
    return 0;
}

// Преобразует инфиксное выражение в постфиксное (обратная польская нотация)
int getPostfixFrInfix(struct Token *tokens, struct Token *output) {
    struct Stack op_stack;
    init_stack(&op_stack);
    int outputid = 0, i = 0;
    while (tokens[i].type != END) {
        if (tokens[i].type == OPERAND) {
            output[outputid++] = tokens[i];
        } else if (tokens[i].type == OPERATOR) {
            if (tokens[i].operator == '(') {
                stack_push(&op_stack, tokens[i].operator);
            } else if (tokens[i].operator == ')') {
                while (stack_size(&op_stack) > 0 && stack_peek(&op_stack) != '(') {
                    output[outputid].type = OPERATOR;
                    output[outputid].operator = stack_pop(&op_stack);
                    outputid++;
                }
                if (stack_size(&op_stack) == 0) {
                    return -1; // Некорректная скобочная структура
                }
                stack_pop(&op_stack); // Убираем '('
            } else {
                while (stack_size(&op_stack) > 0 && priorityOp(stack_peek(&op_stack)) >= priorityOp(tokens[i].operator)) {
                    output[outputid].type = OPERATOR;
                    output[outputid].operator = stack_pop(&op_stack);
                    outputid++;
                }
                stack_push(&op_stack, tokens[i].operator);
            }
        }
        i++;
    }
    while (stack_size(&op_stack) > 0) {
        if (stack_peek(&op_stack) == '(') {
            return -1; // Некорректная скобочная структура
        }
        output[outputid].type = OPERATOR;
        output[outputid].operator = stack_pop(&op_stack);
        outputid++;
    }
    output[outputid].type = END;
    stack_free(&op_stack);
    return 0;
}

int calcRevPolNot(struct Token *revPolNot) {
    struct Stack stack;
    init_stack(&stack);
    int i = 0;
    while (revPolNot[i].type != END) {
        if (revPolNot[i].type == OPERAND) {
            stack_push(&stack, revPolNot[i].operand);
        } else if (revPolNot[i].type == OPERATOR) {
            int b = stack_pop(&stack);
            int a = stack_pop(&stack);
            switch (revPolNot[i].operator) {
                case '+': stack_push(&stack, a + b); break;
                case '-': stack_push(&stack, a - b); break;
                case '*': stack_push(&stack, a * b); break;
                case '/':
                    if (b == 0) {
                        printf("division by zero\n");
                        stack_free(&stack);
                        exit(1);
                    }
                    stack_push(&stack, a / b); break;
                default:
                    stack_free(&stack);
                    exit(1);
            }
        }
        i++;
    }
    int res = stack_pop(&stack);
    stack_free(&stack);
    return res;
}

int main() {
    char exp[MAX_LEN];
    if (fgets(exp, MAX_LEN, stdin) == NULL) {
        return 1;
    }
    exp[strcspn(exp, "\n")] = 0;
    struct Token tokens[MAX_LEN];
    if (tokenize(exp, tokens) == -1) {
        printf("syntax error\n");
        return 1;
    }
    struct Token revPolNot[MAX_LEN];
    if (getPostfixFrInfix(tokens, revPolNot) != 0) {
        printf("syntax error\n");
        return 1;
    }
    int res = calcRevPolNot(revPolNot);
    printf("%d\n", res);
    return 0;
}
