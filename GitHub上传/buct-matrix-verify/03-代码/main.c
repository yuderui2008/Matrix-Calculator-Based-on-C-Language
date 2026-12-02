/*
 * ============================================================
 *  项目：基于 C 语言的动态矩阵运算验证系统（北邮 2026 雏雁计划）
 *  文件：main.c
 *  版本：v0.1  菜单框架（第 1 周交付物，2026-12-06）
 *  编译：gcc -std=c99 -Wall -Wextra -pedantic main.c -o matrix.exe
 *  运行：matrix.exe
 * ------------------------------------------------------------
 *  本版本完成的内容：
 *    1) 主循环可进可退，按 0 退出
 *    2) 加、减、乘、转置、退出五个入口可进入并正常返回
 *    3) 阶数输入带合法性校验（限定 2—10）
 *    4) 矩阵元素按行读入，个数不足或非数字会提示重输
 *    5) 所有输入走 fgets + strtol，不用 scanf("%d")，
 *       从根上避免“输字母导致死循环 / 缓冲区残留”两个坑
 *  【未完成】四种运算的计算逻辑，第 2 周接入（见 run_add / run_sub / run_mul / run_trans）
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MIN_N    2       /* 矩阵最小阶数 */
#define MAX_N    10      /* 矩阵最大阶数，同时决定数组上界 */
#define LINE_LEN 512     /* 单行输入缓冲，够放 10 个整数 */

/* 统一用二维数组存矩阵，第一维留 MAX_N，实际只用前 n 行 n 列。
 * 阶数由参数 n 贯通全流程，任何地方都不允许写死成 2/3/4。 */
typedef int Matrix[MAX_N][MAX_N];

/* ---------------- 输入工具 ---------------- */

/* 读一行。返回 1 正常；0 到达输入末尾(EOF)；-1 该行超长(多余字符已丢弃) */
static int read_line(char *buf, size_t size)
{
    size_t len;

    if (fgets(buf, (int)size, stdin) == NULL) {
        return 0;
    }
    len = strlen(buf);
    if (len > 0 && buf[len - 1] != '\n') {
        int ch;
        /* 没有读到换行，说明这行超出了缓冲，把剩下的字符吃掉，
         * 否则残留内容会被下一次输入读到，这是 C 语言最常见的坑 */
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* 丢弃 */
        }
        return -1;
    }
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
        buf[--len] = '\0';
    }
    return 1;
}

static int is_blank(const char *s)
{
    while (*s != '\0') {
        if (!isspace((unsigned char)*s)) {
            return 0;
        }
        s++;
    }
    return 1;
}

/* 把整行解析成 n 个整数，必须一个不多一个不少。成功返回 1 */
static int parse_int_row(const char *s, int *out, int n)
{
    const char *p = s;
    int i;

    for (i = 0; i < n; i++) {
        char *end = NULL;
        long v;

        while (*p != '\0' && isspace((unsigned char)*p)) {
            p++;
        }
        if (*p == '\0') {
            return 0;              /* 数字个数不足 */
        }
        v = strtol(p, &end, 10);
        if (end == p) {
            return 0;              /* 不是数字 */
        }
        out[i] = (int)v;
        p = end;
    }
    while (*p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }
    return (*p == '\0') ? 1 : 0;   /* 后面还有多余内容则判为非法 */
}

/* 读一个整数行。返回 1 成功；0 非法；-1 输入结束 */
static int read_int_line(int *out)
{
    char buf[LINE_LEN];
    int st = read_line(buf, sizeof buf);

    if (st == 0) {
        return -1;
    }
    if (st < 0 || is_blank(buf)) {
        return 0;
    }
    if (!parse_int_row(buf, out, 1)) {
        return 0;
    }
    return 1;
}

/* ---------------- 界面 ---------------- */

static void show_menu(void)
{
    printf("\n");
    printf("================================\n");
    printf("     矩阵运算验证系统  v0.1\n");
    printf("================================\n");
    printf("   1. 矩阵加法\n");
    printf("   2. 矩阵减法\n");
    printf("   3. 矩阵乘法\n");
    printf("   4. 矩阵转置\n");
    printf("   0. 退出\n");
    printf("--------------------------------\n");
}

static void print_matrix(Matrix m, int n, const char *name)
{
    int i, j;

    printf("%s =\n", name);
    for (i = 0; i < n; i++) {
        printf("    ");
        for (j = 0; j < n; j++) {
            printf("%6d", m[i][j]);
        }
        printf("\n");
    }
}

/* 读阶数并校验，合法返回 1。n 是全程唯一的规模参数 */
static int input_order(int *n)
{
    for (;;) {
        int st;

        printf("请输入矩阵阶数（%d-%d）：", MIN_N, MAX_N);
        fflush(stdout);
        st = read_int_line(n);
        if (st < 0) {
            printf("\n输入结束，返回主菜单。\n");
            return 0;
        }
        if (st == 0) {
            printf("阶数必须是整数，请重新输入。\n");
            continue;
        }
        if (*n < MIN_N || *n > MAX_N) {
            printf("阶数须为 %d-%d，请重新输入。\n", MIN_N, MAX_N);
            continue;
        }
        return 1;
    }
}

/* 逐行读入 n 阶矩阵，每行必须恰好 n 个整数。成功返回 1 */
static int input_matrix(Matrix m, int n, const char *name)
{
    char buf[LINE_LEN];
    int row;

    printf("请输入矩阵 %s（共 %d 行，每行 %d 个整数，空格分隔）：\n", name, n, n);
    for (row = 0; row < n; row++) {
        for (;;) {
            int st;

            printf("  %s 第 %d 行：", name, row + 1);
            fflush(stdout);
            st = read_line(buf, sizeof buf);
            if (st == 0) {
                printf("\n输入结束，返回主菜单。\n");
                return 0;
            }
            if (st < 0 || is_blank(buf) || !parse_int_row(buf, m[row], n)) {
                printf("  这一行需要 %d 个整数，请重新输入第 %d 行。\n", n, row + 1);
                continue;
            }
            break;
        }
    }
    return 1;
}

/* ---------------- 业务占位（第 2 周接入） ---------------- */

/*
 * 本周只搭框架：把阶数和两个矩阵都读进来并回显，
 * 证明“输入 → 校验 → 回显 → 返回”，运算本身留空。
 * 第 2 周在这里替换成真正的三重循环 / 双重循环。
 */
static void run_binary(const char *op_name)
{
    int n;
    Matrix a, b;

    if (!input_order(&n)) {
        return;
    }
    if (!input_matrix(a, n, "A")) {
        return;
    }
    if (!input_matrix(b, n, "B")) {
        return;
    }

    printf("\n");
    print_matrix(a, n, "A");
    print_matrix(b, n, "B");

    printf("\n【占位】%s 的计算逻辑将在第 2 周接入。\n", op_name);
    printf("        本周已完成：阶数读取、矩阵读入、合法性校验、界面返回。\n");
    printf("        运算结果的存储建议放在 Matrix c 里，用 n 控制循环边界。\n");
}

/* 转置是单矩阵运算：只需读入一个矩阵，不存在阶数匹配问题 */
static void run_trans(void)
{
    int n;
    Matrix a;

    if (!input_order(&n)) {
        return;
    }
    if (!input_matrix(a, n, "A")) {
        return;
    }

    printf("\n");
    print_matrix(a, n, "A");

    printf("\n【占位】转置的计算逻辑将在第 2 周接入。\n");
    printf("        本周已完成：阶数读取、矩阵读入、合法性校验、界面返回。\n");
    printf("        转置只需一个矩阵：B[j][i] = A[i][j]，循环边界仍由 n 控制。\n");
}

static void run_add(void) { run_binary("加法"); }
static void run_sub(void) { run_binary("减法"); }
static void run_mul(void) { run_binary("乘法"); }

/* ---------------- 主循环 ---------------- */

int main(void)
{
    for (;;) {
        int choice;
        int st;

        show_menu();
        printf("请选择（0-4）：");
        fflush(stdout);

        st = read_int_line(&choice);
        if (st < 0) {
            printf("\n检测到输入结束，程序退出。\n");
            break;
        }
        if (st == 0) {
            printf("输入有误，请输入 0 到 4 之间的数字。\n");
            continue;
        }

        switch (choice) {
            case 1: run_add(); break;
            case 2: run_sub(); break;
            case 3: run_mul(); break;
            case 4: run_trans(); break;
            case 0:
                printf("已退出，感谢使用。\n");
                return 0;
            default:
                printf("输入有误，请输入 0 到 4 之间的数字。\n");
                break;
        }
    }
    return 0;
}
