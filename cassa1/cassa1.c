#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <locale.h>
#include <windows.h>

typedef struct {
    char barcode[5];
    const char* name;
    double price;
    double quantity;
} Product;
// Функция Левенштей
int levenshtein(const char* s1, const char* s2) {
    int len1 = (int)strlen(s1);
    int len2 = (int)strlen(s2);
    if (len1 >= 64 || len2 >= 64) return 100;

    int dp[64][64];
    for (int i = 0; i <= len1; i++) dp[i][0] = i;
    for (int j = 0; j <= len2; j++) dp[0][j] = j;

    for (int i = 1; i <= len1; i++) {
        for (int j = 1; j <= len2; j++) {
            int cost = (s1[i - 1] == s2[j - 1]) ? 0 : 1;
            int del = dp[i - 1][j] + 1;
            int ins = dp[i][j - 1] + 1;
            int sub = dp[i - 1][j - 1] + cost;

            int min = del;
            if (ins < min) min = ins;
            if (sub < min) min = sub;
            dp[i][j] = min;
        }
    }
    return dp[len1][len2];
}

double get_word_number(const char* word) {
    if (strstr(word, "один") || strstr(word, "одна") || strstr(word, "одну")) return 1.0;
    if (strstr(word, "два") || strstr(word, "две")) return 2.0;
    if (strstr(word, "три")) return 3.0;
    if (strstr(word, "четыр")) return 4.0;
    if (strstr(word, "пят")) return 5.0;
    if (strstr(word, "шест")) return 6.0;
    if (strstr(word, "сем")) return 7.0;
    if (strstr(word, "восем")) return 8.0;
    if (strstr(word, "девят")) return 9.0;
    if (strstr(word, "десят")) return 10.0;
    return -1.0;
}

int get_product_index(const char* word, int* is_typo) {
    const char* stems[5] = { "банан", "яблок", "огур", "помидор", "карто" };
    const char* full_names[5] = { "банан", "яблоко", "огурец", "помидор", "картошка" };

    *is_typo = 0;

    for (int i = 0; i < 5; i++) {
        if (strstr(word, stems[i]) != NULL) {
            return i;
        }
    }

    int best_idx = -1;
    int min_dist = 3;
// Вызов Левенштейна
    for (int i = 0; i < 5; i++) {
        int d1 = levenshtein(word, stems[i]);
        int d2 = levenshtein(word, full_names[i]);
        int dist = (d1 < d2) ? d1 : d2;

        if (dist < min_dist) {
            min_dist = dist;
            best_idx = i;
        }
    }

    if (best_idx != -1) {
        *is_typo = 1;
    }

    return best_idx;
}

int find_in_receipt(const char* barcode, Product* receipt, int count) {
    for (int i = 0; i < count; i++) {
        if (strcmp(receipt[i].barcode, barcode) == 0) {
            return i;
        }
    }
    return -1;
}

int main(void) {
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    setlocale(LC_ALL, "Russian");

    Product warehouse[5] = {
        { "1001", "Банан", 105.0, 100.0 },
        { "1002", "Яблоко", 120.0, 100.0 },
        { "1003", "Огурец", 150.0, 100.0 },
        { "1004", "Помидор", 300.0, 100.0 },
        { "1005", "Картошка", 60.0, 100.0 }
    };

    printf("Товары на складе:\n");
    for (int i = 0; i < 5; i++) {
        printf("[%s] %-10s - %.1f руб.\n", warehouse[i].barcode, warehouse[i].name, warehouse[i].price);
    }
    printf("--------------------------------\n");

    Product receipt[50];
    int r_size = 0;

    int mode = 0;
    printf("Выберите ввод (1 - консоль, 2 - файл order.txt): ");
    if (scanf_s("%d", &mode) != 1) return 1;
    while (getchar() != '\n');

    FILE* in = stdin;
    if (mode == 2) {
        in = fopen("order.txt", "r");
        if (!in) {
            printf("Не удалось открыть файл order.txt(\n");
            return 1;
        }
    }
    else {
        printf("Введите покупки (пустая строка для завершения):\n");
    }

    char line[256];
    while (fgets(line, sizeof(line), in) != NULL) {
        for (int i = 0; line[i] != '\0'; i++) {
            if (line[i] == '\n' || line[i] == '\r') line[i] = '\0';
            else if (line[i] == '.') line[i] = ',';
            else line[i] = (char)tolower((unsigned char)line[i]);
        }

        if (line[0] == '\0') {
            if (mode == 1) break;
            else continue;
        }

        double qty = -1.0;
        int prod_idx = -1;
        int is_typo = 0;

        char* token = strtok(line, " \t!?;:-");
        while (token != NULL) {
            if (isdigit((unsigned char)token[0])) {
                qty = atof(token);
            }
            else {
                double word_num = get_word_number(token);
                if (word_num > 0) {
                    qty = word_num;
                }
                else {
                    int typo_flag = 0;
                    int idx = get_product_index(token, &typo_flag);
                    if (idx != -1) {
                        prod_idx = idx;
                        is_typo = typo_flag;
                    }
                }
            }
            token = strtok(NULL, " \t!?;:-");
        }
        // Вывод подсказки
        if (prod_idx != -1) {
            if (is_typo) {
                printf("Возможно, вы имели в виду: %s\n", warehouse[prod_idx].name);
            }

            if (qty <= 0) qty = 1.0;

            int pos = find_in_receipt(warehouse[prod_idx].barcode, receipt, r_size);
            if (pos != -1) {
                receipt[pos].quantity += qty;
            }
            else {
                strcpy(receipt[r_size].barcode, warehouse[prod_idx].barcode);
                receipt[r_size].name = warehouse[prod_idx].name;
                receipt[r_size].price = warehouse[prod_idx].price;
                receipt[r_size].quantity = qty;
                r_size++;
            }
        }
    }

    if (mode == 2) fclose(in);

    FILE* out = fopen("receipt.txt", "w");
    double total = 0.0;

    printf("\nЧек:\n");
    for (int i = 0; i < r_size; i++) {
        double cost = receipt[i].quantity * receipt[i].price;
        total += cost;

        printf("%s......%.1f*%.1f....%.1f\n", receipt[i].name, receipt[i].quantity, receipt[i].price, cost);
        if (out) fprintf(out, "%s...... %.1f*%.1f....%.1f\n", receipt[i].name, receipt[i].quantity, receipt[i].price, cost);
    }

    printf("Сумма...................%.1f\n", total);
    if (out) {
        fprintf(out, "Сумма...................%.1f\n", total);
        fclose(out);
    }

    return 0;
}
