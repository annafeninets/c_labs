#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

#define MAX_LEN 1500
#define STACK_SIZE 100

enum TokenType {
    END = 0,
    OPERATOR,
    OPERAND,
    LAST_VALUE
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

int last_value = 0;

void init_stack(struct Stack* s) {
    if (s == NULL) {
        return;
    }
    s->elements = (int*)malloc(STACK_SIZE * sizeof(int));
    if (s->elements == NULL) {
        return;
    }
    s->topid = -1;
    s->capacity = STACK_SIZE;
}

void stack_free(struct Stack* s) {
    if (s != NULL && s->elements != NULL) {
        free(s->elements);
        s->elements = NULL;
    }
}

size_t stack_size(struct Stack* s) {
    if (s == NULL) {
        return 0;
    }
    return s->topid + 1;
}

void stack_resize(struct Stack* s) {
    if (s == NULL || s->elements == NULL) {
        return;
    }
    s->capacity *= 2;
    int* new_elements = (int*)realloc(s->elements, s->capacity * sizeof(int));
    if (new_elements == NULL) {
        stack_free(s);
        return;
    }
    s->elements = new_elements;
}

void stack_push(struct Stack* s, int x) {
    if (s == NULL || s->elements == NULL) {
        return;
    }
    if (s->topid == s->capacity - 1) {
        stack_resize(s);
    }
    s->elements[++s->topid] = x;
}

int stack_pop(struct Stack* s) {
    if (s == NULL || s->elements == NULL || s->topid < 0) {
        return 0;
    }
    return s->elements[s->topid--];
}

int stack_peek(struct Stack* s) {
    if (s == NULL || s->elements == NULL || s->topid < 0) {
        return 0;
    }
    return s->elements[s->topid];
}

int priorityOp(char op) {
    if (op == '+' || op == '-') return 1;
    if (op == '*' || op == '/') return 2;
    if (op == '^') return 3;
    return 0;
}

int is_operator(char c) {
    return c == '+' || c == '-' || c == '*' || c == '/' || c == '^';
}

int is_left_associative(char op) {
    return op == '+' || op == '-' || op == '*' || op == '/';
}

int is_right_associative(char op) {
    return op == '^';
}

int check_associativity(struct Token *tokens) {
    for (int i = 0; tokens[i].type != END; i++) {
        if (tokens[i].type == OPERATOR) {
            char op = tokens[i].operator;
            if (is_left_associative(op)) {
                if (tokens[i + 1].type == OPERATOR && priorityOp(tokens[i + 1].operator) > priorityOp(op)) {
                    return -1;
                }
            } else if (is_right_associative(op)) {
                if (tokens[i + 1].type == OPERATOR && priorityOp(tokens[i + 1].operator) >= priorityOp(op)) {
                    return -1;
                }
            }
        }
    }
    return 0;
}

int tokenize(const char *exp, struct Token *tokens) {
    int i = 0, j = 0;
    int open_parentheses = 0;
    int lastWasOperator = 1;
    int operand_count = 0;
    int operator_count = 0;

    while (exp[i] != '\0') {
        if (exp[i] == ' ' || exp[i] == '\t') {
            if (j > 0 && tokens[j - 1].type == OPERAND) {
                return -1;
            }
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
            lastWasOperator = 0;
            operand_count++;
        } else if (exp[i] == '$') {
            if (!lastWasOperator || operand_count > 0) {
                return -1; 
            }
            tokens[j].type = LAST_VALUE;
            tokens[j].operand = last_value;
            j++;
            lastWasOperator = 0;
            operand_count++;
            i++;
        } else if (is_operator(exp[i]) || exp[i] == '(' || exp[i] == ')') {
            if (exp[i] == '(') {
                open_parentheses++;
                tokens[j].type = OPERATOR;
                tokens[j].operator = exp[i];
                j++;
                lastWasOperator = 1;
            } else if (exp[i] == ')') {
                open_parentheses--;
                if (open_parentheses < 0 || lastWasOperator == 1) {
                    return -1;
                }
                tokens[j].type = OPERATOR;
                tokens[j].operator = exp[i];
                j++;
                lastWasOperator = 0;
            } else if (is_operator(exp[i])) {
                if (lastWasOperator == 1) {
                    return -1;
                }
                tokens[j].type = OPERATOR;
                tokens[j].operator = exp[i];
                j++;
                lastWasOperator = 1;
                operator_count++;
            }
            i++;
        } else {
            return -1;
        }
    }

    if (open_parentheses != 0 || (operand_count < 2 && operator_count > 0)) {
        return -1;
    }
    tokens[j].type = END;
    return 0;
}

int getPostfixFrInfix(struct Token *tokens, struct Token *output) {
    struct Stack op_stack;
    init_stack(&op_stack);
    int outputid = 0, i = 0;

    while (tokens[i].type != END) {
        if (tokens[i].type == OPERAND || tokens[i].type == LAST_VALUE) {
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
                    stack_free(&op_stack);
                    return -1;
                }
                stack_pop(&op_stack);
            } else {
                while (stack_size(&op_stack) > 0 &&
                       (priorityOp(stack_peek(&op_stack)) > priorityOp(tokens[i].operator) ||
                        (priorityOp(stack_peek(&op_stack)) == priorityOp(tokens[i].operator) &&
                         is_left_associative(tokens[i].operator)))) {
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
            stack_free(&op_stack);
            return -1;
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
        if (revPolNot[i].type == OPERAND || revPolNot[i].type == LAST_VALUE) {
            stack_push(&stack, revPolNot[i].operand);
        } else if (revPolNot[i].type == OPERATOR) {
            if (stack_size(&stack) < 2) {
                stack_free(&stack);
                return -1;
            }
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
                        return -2;
                    }
                    stack_push(&stack, a / b); break;
                case '^': stack_push(&stack, (int)pow(a, b)); break;
                default:
                    stack_free(&stack);
                    return -1;
            }
        }
        i++;
    }

    if (stack_size(&stack) != 1) {
        stack_free(&stack);
        return -1;
    }

    int res = stack_pop(&stack);
    stack_free(&stack);
    return res;
}

void interactive_mode() {
    char exp[MAX_LEN];

    while (1) {
        printf("> ");
        if (fgets(exp, MAX_LEN, stdin) == NULL) {
            break;
        }
        exp[strcspn(exp, "\n")] = 0;

        if (strcmp(exp, "exit") == 0) {
            break;
        }

        if (strlen(exp) == 0) {
            printf("syntax error\n");
            continue;
        }

        struct Token tokens[MAX_LEN];
        if (tokenize(exp, tokens) == -1) {
            printf("syntax error\n");
            continue;
        }

        if (check_associativity(tokens) == -1) {
            printf("syntax error\n");
            continue;
        }

        struct Token revPolNot[MAX_LEN];
        if (getPostfixFrInfix(tokens, revPolNot) != 0) {
            printf("syntax error\n");
            continue;
        }

        int res = calcRevPolNot(revPolNot);

        if (res == -2) {
            continue;
        }

        if (res == -1) {
            printf("syntax error\n");
            continue;
        }

        last_value = res;
        printf("%d\n", res);
    }
}

int main(int argc, char *argv[]) {
    if (argc == 2 && strcmp(argv[1], "-i") == 0) {
        interactive_mode();
    } else if (argc == 1) {
        char exp[MAX_LEN];
        if (fgets(exp, MAX_LEN, stdin) == NULL) {
            return 1;
        }
        exp[strcspn(exp, "\n")] = 0;

        if (strlen(exp) == 0) {
            printf("syntax error\n");
            return 0;
        }

        struct Token tokens[MAX_LEN];
        if (tokenize(exp, tokens) == -1) {
            printf("syntax error\n");
            return 0;
        }

        if (check_associativity(tokens) == -1) {
            printf("syntax error\n");
            return 0;
        }

        struct Token revPolNot[MAX_LEN];
        if (getPostfixFrInfix(tokens, revPolNot) != 0) {
            printf("syntax error\n");
            return 0;
        }

        int res = calcRevPolNot(revPolNot);

        if (res == -2) {
            return 0;
        }

        if (res == -1) {
            printf("syntax error\n");
            return 0;
        }

        last_value = res; 
        printf("%d\n", res);
    } else {
        printf("No use: %s [-i]\n", argv[0]);
        return 1;
    }
    return 0;
}
