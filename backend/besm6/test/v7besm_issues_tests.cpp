//
// The C defects the Unix v7 port (v7besm) met in c-compiler, the compiler it used before
// vcc, each as a program run through the Unix path under b6sim.  v7besm's
// doc/C_Compiler_Issues.md has the account; the code there was written around every one,
// so a regression here is a miscompile in a real program, often a silent one.
//
// The last four (sizeof of an expression in an array bound, ?: in a constant expression,
// flexible array members, offsetof) were vcc's own, found while checking the rest.
//
#include "codegen_test.h"

// Designated initializers: by index and by member, in any order, nested and in arrays.
TEST_F(CodegenTest, V7DesignatedInitializers)
{
    SKIP_IF_NO_UNIX_RUN_TOOLS();
    EXPECT_EQ("5 0 7 0\n1 0 3\n1 0 4 9\n7 5 0\n", CompileAndRunUnix(R"(
        #include <stdio.h>
        int a[4] = { [2] = 7, [0] = 5 };
        struct p { int x, y, z; } v = { .z = 3, .x = 1 };
        struct in { int x, y; };
        struct out { int k; struct in p; int z; };
        struct out o = { .p.y = 4, .z = 9, .k = 1 };
        struct out arr[3] = { [2].p.x = 7, [0] = { .z = 5 } };
        int main(void) {
            printf("%d %d %d %d\n", a[0], a[1], a[2], a[3]);
            printf("%d %d %d\n", v.x, v.y, v.z);
            printf("%d %d %d %d\n", o.k, o.p.x, o.p.y, o.z);
            printf("%d %d %d\n", arr[2].p.x, arr[0].z, arr[1].k);
            return 0;
        }
    )"));
}

// A table of function pointers indexed by token, the shape of awk's proctab.
TEST_F(CodegenTest, V7DesignatedFunctionTable)
{
    SKIP_IF_NO_UNIX_RUN_TOOLS();
    EXPECT_EQ("-10 -10 11 -10 -10 20 -10 -10 \n", CompileAndRunUnix(R"(
        #include <stdio.h>
        typedef int (*fn)(int);
        int f1(int x) { return x + 1; }
        int f2(int x) { return x * 2; }
        int nul(int x) { return -x; }
        enum { FIRST = 10, A = 12, B = 15, LAST = 18 };
        static fn tab[LAST - FIRST] = { [A - FIRST] = f1, [B - FIRST] = f2 };
        int main(void) {
            for (int i = 0; i < LAST - FIRST; i++)
                if (tab[i] == 0)
                    tab[i] = nul;
            for (int i = 0; i < LAST - FIRST; i++)
                printf("%d ", tab[i](10));
            printf("\n");
            return 0;
        }
    )"));
}

// An unsuffixed octal or hex constant too big for the 41-bit int is unsigned (C11
// §6.4.4.1p5), in a comparison, a product and a _Static_assert.
TEST_F(CodegenTest, V7BigOctalHexConstantsAreUnsigned)
{
    SKIP_IF_NO_UNIX_RUN_TOOLS();
    EXPECT_EQ("1 1 1\n0\n237777777777761 237777777777761\n", CompileAndRunUnix(R"(
        #include <stdio.h>
        int f = 5;
        _Static_assert(0x10000000000 > 1, "big");
        int main(void) {
            printf("%d %d %d\n", 0x10000000000 > 1, 040000000000000 > 1, 0x10000000000U > 1);
            printf("%d\n", 0x10000000000 < 0);
            printf("%o %o\n", 0x1FFFFFFFFFD * f, 0x1FFFFFFFFFDU * f);
            return 0;
        }
    )"));
}

// Enumerators are in scope when the enum specifier also declares something (§6.2.1p7).
TEST_F(CodegenTest, V7EnumeratorsWithDeclarator)
{
    SKIP_IF_NO_UNIX_RUN_TOOLS();
    EXPECT_EQ("1 2 2 1\n", CompileAndRunUnix(R"(
        #include <stdio.h>
        typedef enum { RED, GREEN, BLUE } colour;
        int f(void) { return GREEN; }
        typedef enum hue { HRED, HGREEN, HBLUE } hcolour;
        enum sat { SRED, SGREEN, SBLUE } v = SBLUE;
        int g(void) { enum { LRED, LGREEN } x = LGREEN; return x; }
        int main(void) { printf("%d %d %d %d\n", f(), HBLUE, v, g()); return 0; }
    )"));
}

// Brace elision in an array of structs (§6.7.9p20), string literals for char * members
// included, braced, elided and mixed.
TEST_F(CodegenTest, V7BraceElisionArrayOfStructs)
{
    SKIP_IF_NO_UNIX_RUN_TOOLS();
    EXPECT_EQ("1 3 2 3\na 1 bb 2\nc 3 dd 4\ne 5 f 6\nkilo 1000 mega 3\n", CompileAndRunUnix(R"(
        #include <stdio.h>
        struct mo { int a; int b; } t[2] = { 1, 3, 2, 3 };
        struct nv { char *n; int v; };
        struct nv braced[] = { { "a", 1 }, { "bb", 2 } };
        struct nv elided[] = { "c", 3, "dd", 4 };
        struct nv mixed[] = { { "e", 5 }, "f", 6 };
        struct pr { char *pname; int val; } prefix[] = { "kilo", 1000, "mega", 1000000, 0 };
        int main(void) {
            printf("%d %d %d %d\n", t[0].a, t[0].b, t[1].a, t[1].b);
            printf("%s %d %s %d\n", braced[0].n, braced[0].v, braced[1].n, braced[1].v);
            printf("%s %d %s %d\n", elided[0].n, elided[0].v, elided[1].n, elided[1].v);
            printf("%s %d %s %d\n", mixed[0].n, mixed[0].v, mixed[1].n, mixed[1].v);
            printf("%s %d %s %d\n", prefix[0].pname, prefix[0].val, prefix[1].pname,
                   (int)(sizeof prefix / sizeof prefix[0]));
            return 0;
        }
    )"));
}

// An array of structs sized by its initializer, file scope and block scope.
TEST_F(CodegenTest, V7UnsizedArrayOfStructs)
{
    SKIP_IF_NO_UNIX_RUN_TOOLS();
    EXPECT_EQ("3 2\n3 zzz 6 5 v\n", CompileAndRunUnix(R"(
        #include <stdio.h>
        struct k { int a; char *s; int want[3]; };
        static struct k tests[] = {
            { 1, "x", { 1, 2, 3 } },
            { 2, "yy", { 4, 5, 6 } },
            { 3, "zzz", { 7, 8, 9 } },
        };
        int main(void) {
            struct k loc[] = { { 4, "w", { 0 } }, { 5, "v", { 1 } } };
            printf("%d %d\n", (int)(sizeof tests / sizeof tests[0]),
                   (int)(sizeof loc / sizeof loc[0]));
            printf("%d %s %d %d %s\n", tests[2].a, tests[2].s, tests[1].want[2], loc[1].a,
                   loc[1].s);
            return 0;
        }
    )"));
}

// Bit-fields keep their width: an assignment truncates, a signed field sign-extends, and
// the fields of a struct share a word.
TEST_F(CodegenTest, V7BitFieldWidths)
{
    SKIP_IF_NO_UNIX_RUN_TOOLS();
    EXPECT_EQ("1 1 7 6\n-8\n5 1 -3 7\n3 3 6\n", CompileAndRunUnix(R"(
        #include <stdio.h>
        struct bf { unsigned a : 3, b : 1; int s : 4; unsigned c : 3; };
        struct nb { int done : 3; int septype : 3; };
        struct bf g = { 5, 1, -3, 7 };
        int main(void) {
            struct bf s = { 0 };
            s.a = 9;
            s.b = 3;
            s.s = 7;
            s.c = 6;
            printf("%u %u %d %u\n", s.a, s.b, s.s, s.c);
            s.s = -8;
            printf("%d\n", s.s);
            printf("%u %u %d %u\n", g.a, g.b, g.s, g.c);
            struct nb n = { 2, 3 };
            n.done++;
            printf("%d %d %d\n", n.done, n.septype, (int)sizeof(struct bf));
            return 0;
        }
    )"));
}

// _Bool converts by a zero test, is one word, and a bool * is an ordinary pointer.
TEST_F(CodegenTest, V7BoolNormalises)
{
    SKIP_IF_NO_UNIX_RUN_TOOLS();
    EXPECT_EQ("1 1 2 1 6\n1 1\n0\n", CompileAndRunUnix(R"(
        #include <stdio.h>
        #include <stdbool.h>
        bool gb = 7;
        int main(void) {
            bool b = 5;
            bool arr[3] = { 0, 2, 0 };
            bool *p = &arr[1];
            printf("%d %d %d %d %d\n", b, b == 1, b + b, gb, (int)sizeof(bool));
            *p = 0.5;
            printf("%d %d\n", arr[1], *p == 1);
            int n = 0;
            b = n;
            printf("%d\n", b);
            return 0;
        }
    )"));
}

// char * relationals and differences agree with the byte indices, across word boundaries.
TEST_F(CodegenTest, V7CharPointerRelationals)
{
    SKIP_IF_NO_UNIX_RUN_TOOLS();
    EXPECT_EQ("bad 0\n", CompileAndRunUnix(R"(
        #include <stdio.h>
        char buf[40];
        int main(void) {
            int bad = 0;
            for (int i = 0; i < 20; i++)
                for (int j = 0; j < 20; j++) {
                    char *p = buf + i, *q = buf + j;
                    if ((p < q) != (i < j) || (p <= q) != (i <= j) || (p > q) != (i > j) ||
                        (p >= q) != (i >= j) || (q - p) != (j - i))
                        bad++;
                }
            printf("bad %d\n", bad);
            return 0;
        }
    )"));
}

// A constant shift is folded at the target's width, not the host's 32 bits.
TEST_F(CodegenTest, V7ConstantShiftWidth)
{
    SKIP_IF_NO_UNIX_RUN_TOOLS();
    EXPECT_EQ("1000000000000 1000000000000\n4000000000000000 4000000000000000\n10000000000000\n",
              CompileAndRunUnix(R"(
        #include <stdio.h>
        unsigned one = 1;
        int main(void) {
            printf("%o %o\n", 1U << 36, one << 36);
            printf("%o %o\n", 1U << 47, one << 47);
            printf("%o\n", 1 << 39);
            return 0;
        }
    )"));
}

// sizeof of an expression -- a string literal, an array, a member through a null pointer
// -- as an array bound.  It used to stop vlower with "get_size: Array size is not literal".
TEST_F(CodegenTest, V7SizeofExpressionArrayBound)
{
    SKIP_IF_NO_UNIX_RUN_TOOLS();
    EXPECT_EQ("8 5 5 9\n", CompileAndRunUnix(R"(
        #include <stdio.h>
        struct utmp { char ut_line[8]; char ut_name[8]; long ut_time; };
        static char dev[] = "/dev/";
        char b[sizeof(((struct utmp *)0)->ut_name)];
        char d[sizeof "/dev/" - 1];
        char e[sizeof dev - 1];
        int main(void) {
            struct utmp u;
            char loc[sizeof u.ut_name + 1];
            printf("%d %d %d %d\n", (int)sizeof b, (int)sizeof d, (int)sizeof e, (int)sizeof loc);
            return 0;
        }
    )"));
}

// ?: in an integer constant expression: an array bound, an enumerator, a static
// initializer and a case label.
TEST_F(CodegenTest, V7ConditionalConstantExpression)
{
    SKIP_IF_NO_UNIX_RUN_TOOLS();
    EXPECT_EQ("4 7 10 -1 4\n5\ncase ok\n", CompileAndRunUnix(R"(
        #include <stdio.h>
        char a[sizeof(char[3]) ? 4 : 5];
        char b[0 ? 4 : 7];
        enum { E = 1 ? 10 : 20, F = 0 ? 1 : -1 };
        int x = 1 ? 4 : 5;
        double d = 0 ? 1 : 2.5;
        int main(void) {
            printf("%d %d %d %d %d\n", (int)sizeof a, (int)sizeof b, E, F, x);
            printf("%d\n", (int)(d * 2));
            switch (3) {
            case 1 ? 3 : 4:
                printf("case ok\n");
            }
            return 0;
        }
    )"));
}

// A flexible array member: no size of its own, the rest of a malloc'd block behind it,
// char and int elements alike, and a struct holding one is copied without it.
TEST_F(CodegenTest, V7FlexibleArrayMember)
{
    SKIP_IF_NO_UNIX_RUN_TOOLS();
    EXPECT_EQ("6 12\n7 hello o 5\n0 1 9 4\n3 0 5\nello\n", CompileAndRunUnix(R"(
        #include <stdio.h>
        #include <stdlib.h>
        #include <string.h>
        struct cs { int n; char d[]; };
        struct is { int n; long tag; int v[]; };
        struct cs gs = { 3 };
        static struct is gz;
        int main(void) {
            struct cs *p = malloc(sizeof(struct cs) + 10);
            p->n = 7;
            strcpy(p->d, "hello");
            struct is *q = malloc(sizeof(struct is) + 4 * sizeof(int));
            q->n = 4;
            for (int i = 0; i < q->n; i++)
                q->v[i] = i * i;
            printf("%d %d\n", (int)sizeof(struct cs), (int)sizeof(struct is));
            printf("%d %s %c %d\n", p->n, p->d, p->d[4], (int)strlen(p->d));
            printf("%d %d %d %d\n", q->v[0], q->v[1], q->v[3], q->n);
            struct cs local = { 5 }, copy;
            copy = local;
            printf("%d %d %d\n", gs.n, gz.n, copy.n);
            printf("%s\n", p->d + 1);
            return 0;
        }
    )"));
}

// offsetof is a byte offset: <stddef.h>'s old `(size_t)&((T *)0)->m' gave a word index for
// a word member and fat-pointer bits for a char one.  It agrees with the pointer difference.
TEST_F(CodegenTest, V7Offsetof)
{
    SKIP_IF_NO_UNIX_RUN_TOOLS();
    EXPECT_EQ("0 6 12 13 114 54\n14 114 108 12\ncase ok\n1 1\n", CompileAndRunUnix(R"(
        #include <stdio.h>
        #include <stddef.h>
        struct in { char tag; int v[4]; };
        struct s { int a; long b; char c; char name[8]; struct in sub[3]; int z; };
        union u { char c; int i; struct in x; };
        char bound[offsetof(struct s, name) + 1];
        static size_t st = offsetof(struct s, z);
        enum { EZ = offsetof(struct s, sub[2].v[3]) };
        int main(void) {
            printf("%d %d %d %d %d %d\n", (int)offsetof(struct s, a), (int)offsetof(struct s, b),
                   (int)offsetof(struct s, c), (int)offsetof(struct s, name),
                   (int)offsetof(struct s, z), (int)offsetof(struct s, sub[1].tag));
            printf("%d %d %d %d\n", (int)sizeof bound, (int)st, EZ,
                   (int)offsetof(union u, x.v[1]));
            switch (6) {
            case offsetof(struct s, b):
                printf("case ok\n");
            }
            struct s obj;
            char *base = (char *)&obj;
            printf("%d %d\n", (char *)&obj.z - base == (long)offsetof(struct s, z),
                   (char *)&obj.sub[2].v[3] - base == (long)offsetof(struct s, sub[2].v[3]));
            return 0;
        }
    )"));
}
