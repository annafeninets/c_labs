#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

#define MAX_STACK_SIZE 1000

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
    struct Token data[MAX_STACK_SIZE];
    int top;
};

void init_stack(struct Stack *stack) {
    stack->top = -1;
}

int is_empty(const struct Stack *stack) {
    return stack->top == -1;
}

void push(struct Stack *stack, struct Token token) {
    if (stack->top < MAX_STACK_SIZE - 1) {
        stack->data[++stack->top] = token;
    }
}

struct Token pop(struct Stack *stack) {
    if (!is_empty(stack)) {
        return stack->data[stack->top--];
    }
    struct Token error_token = {END};
    return error_token;
}

int apply_operator(int operand1, int operand2, char operator) {
    switch (operator) {
        case '+': return operand1 + operand2;
        case '-': return operand1 - operand2;
        case '*': return operand1 * operand2;
        case '/':
            if (operand2 == 0) {
                printf("division by zero\n");
                exit(0);
            }
            return operand1 / operand2;
        default:
            printf("%c\n", operator);
            return 0;
    }
}

int is_valid_expression(const char *expression) {
    int i = 0;
    int open_brackets = 0;
    int prev_char = 0;
    while (expression[i] != '\0') {
        char current_char = expression[i];
        if (isspace(current_char)) {
            i++;
            continue;
        }
        if (isdigit(current_char)) {
            while (isdigit(expression[i])) {
                i++;
            }
            prev_char = 'n';
        } else if (current_char == '+' || current_char == '-' || current_char == '*' || current_char == '/') {
            if (prev_char == 'o' || prev_char == 0 || prev_char == '(') {
                return 0;
            }
            prev_char = 'o';
            i++;
        } else if (current_char == '(') {
            if (prev_char == 'n') {
                return 0;
            }
            open_brackets++;
            prev_char = '(';
            i++;
        } else if (current_char == ')') {
            if (prev_char == 'o' || prev_char == '(' || open_brackets == 0) {
                return 0;
            }
            open_brackets--;
            prev_char = ')';
            i++;
        } else {
            return 0;
        }
    }
    if (prev_char == 'o' || open_brackets != 0) {
        return 0;
    }
    return 1;
}

int evaluate_expression(const char *expression) {
    struct Stack operator_stack;
    struct Stack operand_stack;
    init_stack(&operator_stack);
    init_stack(&operand_stack);
    int i = 0;
    while (expression[i] != '\0') {
        char current_char = expression[i];
        if (isspace(current_char)) {
            i++;
            continue;
        }
        if (isdigit(current_char)) {
            int operand = 0;
            while (isdigit(expression[i])) {
                operand = operand * 10 + (expression[i] - '0');
                i++;
            }
            struct Token operand_token = {OPERAND, 0, operand};
            push(&operand_stack, operand_token);
        }
        else if (current_char == '+' || current_char == '-' || current_char == '*' || current_char == '/') {
            while (!is_empty(&operator_stack) &&
                   (operator_stack.data[operator_stack.top].operator == '*' || operator_stack.data[operator_stack.top].operator == '/')) {
                struct Token operator_token = pop(&operator_stack);
                struct Token operand2_token = pop(&operand_stack);
                struct Token operand1_token = pop(&operand_stack);
                int result = apply_operator(operand1_token.operand, operand2_token.operand, operator_token.operator);
                struct Token result_token = {OPERAND, 0, result};
                push(&operand_stack, result_token);
            }

            struct Token operator_token = {OPERATOR, current_char, 0};
            push(&operator_stack, operator_token);
            i++;
        }
        else if (current_char == '(') {
            struct Token operator_token = {OPERATOR, '(', 0};
            push(&operator_stack, operator_token);
            i++;
        }
        else if (current_char == ')') {
            while (operator_stack.top != -1 && operator_stack.data[operator_stack.top].operator != '(') {
                struct Token operator_token = pop(&operator_stack);
                struct Token operand2_token = pop(&operand_stack);
                struct Token operand1_token = pop(&operand_stack);
                int result = apply_operator(operand1_token.operand, operand2_token.operand, operator_token.operator);
                struct Token result_token = {OPERAND, 0, result};
                push(&operand_stack, result_token);
            }
            pop(&operator_stack); 
            i++;
        }
    }
    while (operator_stack.top != -1) {
        struct Token operator_token = pop(&operator_stack);
        struct Token operand2_token = pop(&operand_stack);
        struct Token operand1_token = pop(&operand_stack);
        int result = apply_operator(operand1_token.operand, operand2_token.operand, operator_token.operator);
        struct Token result_token = {OPERAND, 0, result};
        push(&operand_stack, result_token);
    }
    return operand_stack.data[operand_stack.top].operand;
}

int main() {
    char expression[MAX_STACK_SIZE];
    if(fgets(expression, MAX_STACK_SIZE, stdin)==NULL) return 0;
    expression[strcspn(expression, "\n")] = 0;
    if (!is_valid_expression(expression)) {
        printf("syntax error\n");
        return 1;
    }
    int result = evaluate_expression(expression);
    printf("%d\n", result);
    return 0;
}

