//
// Flexible array members (C11 §6.7.2.1p18): `T x[]' as the last member of a struct with
// another named member.  It adds nothing to the struct's size, takes no initializer, and a
// struct holding one may be neither an array element nor a member (§6.7.2.1p3).  An array
// of unknown size is an incomplete type, so `sizeof' of one is refused.
//
#include "typecheck_fixture.h"

TEST_F(PipelineTest, Flexible_Declared)
{
    RunPipeline(R"(struct s { int n; char d[]; };
struct t { int n; long tag; int v[]; };
int f(struct s *p, struct t *q) { return p->d[2] + q->v[1] + (int)sizeof(struct s); }
)");
}

TEST_F(PipelineTest, Flexible_StaticAssertAfterIt)
{
    RunPipeline(R"(struct s { int n; char d[]; _Static_assert(1, "ok"); };
)");
}

TEST_F(PipelineTest, Flexible_InitializerLeavesItOut)
{
    RunPipeline(R"(struct s { int n; char d[]; };
struct s a = { 3 };
struct s b = { .n = 4 };
int f(void) { struct s c = { 5 }, d; d = c; return d.n; }
)");
}

// An array sized by its initializer is still fine, at file and block scope.
TEST_F(PipelineTest, Flexible_UnsizedArraysWithInitializers)
{
    RunPipeline(R"(static const char *const names[] = { "a", "b" };
int f(void) { char s[] = "xyz"; int v[] = { 1, 2, 3 }; return sizeof s + sizeof v + sizeof names; }
)");
}

TEST_F(PipelineTest, Flexible_NotLast_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(struct a { char d[]; int n; };
)"),
                 "flexible array member 'd' not at end of struct");
}

TEST_F(PipelineTest, Flexible_InUnion_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(union u { int n; char d[]; };
)"),
                 "flexible array member 'd' in a union");
}

TEST_F(PipelineTest, Flexible_OnlyMember_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(struct b { char d[]; };
)"),
                 "flexible array member 'd' in a struct with no named members");
}

TEST_F(PipelineTest, Flexible_ArrayOfThem_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(struct c { int n; char d[]; };
struct c arr[2];
)"),
                 "array element type 'struct c' has a flexible array member");
}

TEST_F(PipelineTest, Flexible_AsMember_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(struct c { int n; char d[]; };
struct w { int k; struct c in; };
)"),
                 "member 'in' has type 'struct c', which has a flexible array member");
}

TEST_F(PipelineTest, Flexible_Sizeof_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(struct c { int n; char d[]; };
int f(struct c *p) { return sizeof p->d; }
)"),
                 "invalid application of 'sizeof' to an incomplete type");
}

TEST_F(PipelineTest, Flexible_Initialized_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(struct c { int n; char d[]; };
struct c x = { 1, { 2, 3 } };
)"),
                 "initialization of flexible array member 'd' is not allowed");
}

TEST_F(PipelineTest, Flexible_InitializedString_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(struct c { int n; char d[]; };
struct c x = { 1, "ab" };
)"),
                 "initialization of flexible array member 'd' is not allowed");
}

TEST_F(PipelineTest, Flexible_InitializedDesignated_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(struct c { int n; char d[]; };
struct c x = { .d = { 1 } };
)"),
                 "initialization of flexible array member 'd' is not allowed");
}

TEST_F(PipelineTest, Flexible_SizeofExternUnsized_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(extern int ea[];
int g(void) { return sizeof ea; }
)"),
                 "invalid application of 'sizeof' to an incomplete type");
}
