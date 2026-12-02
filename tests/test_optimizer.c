#include "opt/blocks.h"
#include "opt/inst.h"
#include "opt/rules.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef TEST_PROGRAMS_DIR
#define TEST_PROGRAMS_DIR "tests/programs"
#endif

static int checks_run = 0;
static int checks_failed = 0;

#define CHECK(cond)                                                       \
    do                                                                    \
    {                                                                     \
        checks_run++;                                                     \
        if (!(cond))                                                      \
        {                                                                 \
            checks_failed++;                                              \
            fprintf(stderr, "  FAIL %s:%d: %s\n", __FILE__, __LINE__,     \
                    #cond);                                               \
        }                                                                 \
    } while (0)

#define RUN_TEST(fn)                                                      \
    do                                                                    \
    {                                                                     \
        int before = checks_failed;                                       \
        fn();                                                             \
        printf("%s %s\n", checks_failed == before ? "ok  " : "FAIL",      \
               #fn);                                                      \
    } while (0)

/* ---- Canonical Assembly Printer --------------------------------------- */

typedef struct
{
    char items[512][64];
    int count;
} NameList;

static int name_exists(const NameList *list, const char *name)
{
    for (int i = 0; i < list->count; i++)
    {
        if (strcmp(list->items[i], name) == 0)
            return 1;
    }

    return 0;
}

static void name_record(NameList *list, const char *name)
{
    if (list->count < 512 && !name_exists(list, name))
        snprintf(list->items[list->count++], 64, "%s", name);
}

static void str_append(char **buf, size_t *cap, size_t *len, const char *s)
{
    size_t add = strlen(s);

    if (*len + add + 1 > *cap)
    {
        while (*len + add + 1 > *cap)
            *cap *= 2;

        char *next = realloc(*buf, *cap);
        if (!next)
        {
            perror("realloc");
            exit(2);
        }
        *buf = next;
    }

    memcpy(*buf + *len, s, add + 1);
    *len += add;
}

static char *render_program(const Inst *list)
{
    size_t cap = 1024;
    size_t len = 0;
    char *out = malloc(cap);
    NameList printed = {{{0}}, 0};

    if (!out)
    {
        perror("malloc");
        exit(2);
    }

    out[0] = '\0';

    for (const Inst *node = list; node; node = node->next)
    {
        char line[1200];

        if (node->type == REC_LABEL)
        {
            const char *cursor = node->source;

            while (*cursor)
            {
                while (*cursor && isspace((unsigned char)*cursor))
                    cursor++;

                char lbl[64];
                size_t n = 0;

                while (cursor[n] && cursor[n] != ':' &&
                       cursor[n] != '\n' && n + 1 < sizeof(lbl))
                {
                    lbl[n] = cursor[n];
                    n++;
                }
                lbl[n] = '\0';

                if (cursor[n] == ':' && lbl[0] && !name_exists(&printed, lbl))
                {
                    snprintf(line, sizeof(line), "%s:\n", lbl);
                    str_append(&out, &cap, &len, line);
                    name_record(&printed, lbl);
                }

                const char *eol = strchr(cursor, '\n');
                if (!eol)
                    break;
                cursor = eol + 1;
            }
        }
        else if (node->type == REC_INSTRUCTION)
        {
            if (node->eliminated)
                continue;

            for (const Label *lbl = node->labels; lbl; lbl = lbl->next)
            {
                if (!name_exists(&printed, lbl->name))
                {
                    snprintf(line, sizeof(line), "%s:\n", lbl->name);
                    str_append(&out, &cap, &len, line);
                    name_record(&printed, lbl->name);
                }
            }

            snprintf(line, sizeof(line), "\t%s\n", node->raw);
            str_append(&out, &cap, &len, line);
        }
        else if (node->type == REC_DIRECTIVE)
        {
            for (const Label *lbl = node->labels; lbl; lbl = lbl->next)
                name_record(&printed, lbl->name);

            const char *p = node->source;
            while (isspace((unsigned char)*p))
                p++;

            char trimmed[1100];
            snprintf(trimmed, sizeof(trimmed), "%s", p);
            size_t tlen = strlen(trimmed);
            while (tlen > 0 && isspace((unsigned char)trimmed[tlen - 1]))
                trimmed[--tlen] = '\0';

            snprintf(line, sizeof(line), "%s\n", trimmed);
            str_append(&out, &cap, &len, line);
        }
    }

    return out;
}

static int verify_doubly_linked(const Inst *list)
{
    const Inst *prev = NULL;

    for (const Inst *cur = list; cur; cur = cur->next)
    {
        if (cur->prev != prev)
            return 0;
        prev = cur;
    }

    return 1;
}

static Inst *load_program_file(const char *rel_path)
{
    char full_path[512];
    snprintf(full_path, sizeof(full_path), "%s/%s", TEST_PROGRAMS_DIR, rel_path);
    return read_mips(full_path);
}

/* ---- Assembly Program Tests ------------------------------------------- */

static void test_existing_memory_forwarding_s(void)
{
    rules_set_all(1);
    Inst *list = load_program_file("memory_forwarding.s");
    CHECK(list != NULL);
    if (!list)
        return;

    int passes = 0;
    int changes = optimize_all(&list, &passes);
    char *after = render_program(list);

    CHECK(changes == 2);
    CHECK(passes == 2);
    CHECK(verify_doubly_linked(list));
    CHECK(strstr(after, "\tmove $t9, $t3\n") != NULL);
    CHECK(strstr(after, "\tmove $t8, $t9\n") != NULL);
    CHECK(strstr(after, "\tlw $t9, value\n") == NULL);
    CHECK(strstr(after, "\tlw $t8, value\n") == NULL);

    /* Second optimization run must be a strict no-op (fixed point). */
    int second_passes = 0;
    CHECK(optimize_all(&list, &second_passes) == 0);
    CHECK(second_passes == 1);

    free(after);
    free_instructions(list);
}

static void test_peephole_rules_s(void)
{
    rules_set_all(1);
    Inst *list = load_program_file("peephole_rules.s");
    CHECK(list != NULL);
    if (!list)
        return;

    int passes = 0;
    int changes = optimize_all(&list, &passes);
    char *after = render_program(list);

    CHECK(changes == 16);
    CHECK(passes == 4);
    CHECK(verify_doubly_linked(list));

    /* 1. push-pop converted ($s0 -> $s1) and ($t0 -> $t0) fully eliminated */
    CHECK(strstr(after, "\tmove $s1, $s0\n") != NULL);
    CHECK(strstr(after, "\tmove $t0, $t0\n") == NULL);
    CHECK(strstr(after, "0($sp)") == NULL);

    /* 2. stack-merge collapsed -4, -4, -8, +16 -> 0 -> eliminated by no-op */
    CHECK(strstr(after, "$sp") == NULL);

    /* 3. fold combined +10 and -3 into +7 */
    CHECK(strstr(after, "\taddiu $t1, $t1, 7\n") != NULL);
    CHECK(strstr(after, "\taddiu $t1, $t1, 10\n") == NULL);

    /* 4. no-op deleted move $t2, $t2 and addiu $t2, $t2, 0 */
    CHECK(strstr(after, "\tmove $t2, $t2\n") == NULL);
    CHECK(strstr(after, "\taddiu $t2, $t2, 0\n") == NULL);

    /* 5. dead-scratch deleted first writes to $t8 and $t9 */
    CHECK(strstr(after, "\tli $t8, 1\n") == NULL);
    CHECK(strstr(after, "\tli $t8, 2\n") != NULL);
    CHECK(strstr(after, "\tli $t9, 100\n") == NULL);
    CHECK(strstr(after, "\taddiu $t9, $zero, 200\n") != NULL);

    /* 6. jump-chain retargeted beq to chain_2; jump-next deleted redundant j */
    CHECK(strstr(after, "\tbeq $t1, $t3, chain_2\n") != NULL);
    CHECK(strstr(after, "\tj chain_1\n") == NULL);
    CHECK(strstr(after, "\tj chain_2\n") == NULL);

    /* 7. jump-next deleted `j next_lbl` while preserving `next_lbl:` */
    CHECK(strstr(after, "\tj next_lbl\n") == NULL);
    CHECK(strstr(after, "next_lbl:\n") != NULL);

    /* Fixed-point idempotency check */
    int second_passes = 0;
    CHECK(optimize_all(&list, &second_passes) == 0);
    CHECK(second_passes == 1);

    free(after);
    free_instructions(list);
}

static void test_safety_boundaries_s(void)
{
    rules_set_all(1);
    Inst *list = load_program_file("safety_boundaries.s");
    CHECK(list != NULL);
    if (!list)
        return;

    char *before = render_program(list);
    int passes = 0;
    int changes = optimize_all(&list, &passes);
    char *after = render_program(list);

    /* Nothing in safety_boundaries.s may be altered. */
    CHECK(changes == 0);
    CHECK(passes == 1);
    CHECK(strcmp(before, after) == 0);
    CHECK(verify_doubly_linked(list));

    free(before);
    free(after);
    free_instructions(list);
}

static void test_combined_opt_s(void)
{
    rules_set_all(1);
    Inst *list = load_program_file("combined_opt.s");
    CHECK(list != NULL);
    if (!list)
        return;

    int passes = 0;
    int changes = optimize_all(&list, &passes);
    char *after = render_program(list);

    /* Pass 1 forwards `lw $t9, total` -> `move $t9, $t3` and deletes
     * `lw $t3, total`; Pass 2 deletes dead `move $t9, $t3`; Pass 3 converges. */
    CHECK(changes == 3);
    CHECK(passes == 3);
    CHECK(verify_doubly_linked(list));
    CHECK(strstr(after, "\tmove $t9, $t3\n") == NULL);
    CHECK(strstr(after, "\tlw $t9, total\n") == NULL);
    CHECK(strstr(after, "\tlw $t3, total\n") == NULL);
    CHECK(strstr(after, "\tli $t9, 99\n") != NULL);

    free(after);
    free_instructions(list);
}

static void test_rule_switches(void)
{
    const char *all_rules[] = {
        "push-pop", "stack-merge", "fold", "no-op",
        "dead-scratch", "jump-next", "jump-chain", NULL};

    for (int i = 0; all_rules[i]; i++)
    {
        CHECK(rules_is_enabled(all_rules[i]) == 1);
        CHECK(rules_set_enabled(all_rules[i], 0) == 1);
        CHECK(rules_is_enabled(all_rules[i]) == 0);
        CHECK(rules_set_enabled(all_rules[i], 1) == 1);
        CHECK(rules_is_enabled(all_rules[i]) == 1);
    }

    CHECK(rules_set_enabled("unknown-rule", 1) == 0);
    CHECK(rules_is_enabled("unknown-rule") == -1);

    /* Disabling `fold` keeps `addiu $t1, $t1, 10` and `addiu $t1, $t1, -3`. */
    rules_set_all(1);
    rules_set_enabled("fold", 0);

    Inst *list = load_program_file("peephole_rules.s");
    CHECK(list != NULL);
    if (list)
    {
        optimize_all(&list, NULL);
        char *after = render_program(list);
        CHECK(strstr(after, "\taddiu $t1, $t1, 10\n") != NULL);
        CHECK(strstr(after, "\taddiu $t1, $t1, -3\n") != NULL);
        free(after);
        free_instructions(list);
    }

    rules_set_all(1);
}

static void test_full_demo_programs(void)
{
    const char *demos[] = {"full_demo/expected.s", "full_demo/program.s", NULL};

    for (int i = 0; demos[i]; i++)
    {
        rules_set_all(1);
        Inst *list = load_program_file(demos[i]);
        CHECK(list != NULL);
        if (!list)
            continue;

        int passes = 0;
        optimize_all(&list, &passes);
        CHECK(passes >= 1 && passes < 100);
        CHECK(verify_doubly_linked(list));

        /* Must converge on immediate re-run. */
        int recheck_passes = 0;
        CHECK(optimize_all(&list, &recheck_passes) == 0);
        CHECK(recheck_passes == 1);

        free_instructions(list);
    }
}

/* ---- CLI Dump Helper for Visual Inspection ---------------------------- */

static int dump_file_mode(int argc, char **argv)
{
    const char *path = NULL;
    rules_set_all(1);

    for (int i = 2; i < argc; i++)
    {
        if (strncmp(argv[i], "-fno-", 5) == 0)
        {
            if (!rules_set_enabled(argv[i] + 5, 0))
            {
                fprintf(stderr, "unknown rule: %s\n", argv[i] + 5);
                return 1;
            }
        }
        else if (strncmp(argv[i], "--no-", 5) == 0)
        {
            if (!rules_set_enabled(argv[i] + 5, 0))
            {
                fprintf(stderr, "unknown rule: %s\n", argv[i] + 5);
                return 1;
            }
        }
        else
        {
            path = argv[i];
        }
    }

    if (!path)
    {
        fprintf(stderr, "usage: %s --dump <file.s> [-fno-<rule> ...]\n",
                argv[0]);
        return 1;
    }

    Inst *list = read_mips(path);
    if (!list)
        return 1;

    char *before = render_program(list);
    int passes = 0;
    int changes = optimize_all(&list, &passes);
    char *after = render_program(list);

    int second_passes = 0;
    int second_changes = optimize_all(&list, &second_passes);

    printf("=== BEFORE OPTIMIZATION (%s) ===\n%s\n", path, before);
    printf("=== AFTER OPTIMIZATION (passes: %d, changes: %d, fixed-point: %s) ===\n%s",
           passes, changes, second_changes == 0 ? "yes" : "no", after);

    free(before);
    free(after);
    free_instructions(list);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc >= 2 && strcmp(argv[1], "--dump") == 0)
        return dump_file_mode(argc, argv);

    RUN_TEST(test_existing_memory_forwarding_s);
    RUN_TEST(test_peephole_rules_s);
    RUN_TEST(test_safety_boundaries_s);
    RUN_TEST(test_combined_opt_s);
    RUN_TEST(test_rule_switches);
    RUN_TEST(test_full_demo_programs);

    printf("\n%d checks, %d failed\n", checks_run, checks_failed);
    return checks_failed ? 1 : 0;
}