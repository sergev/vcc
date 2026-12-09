//
// __builtin_offsetof(type, member-designator), which every <stddef.h> here defines offsetof
// as (C11 §7.19p3).  It is an integer constant expression wherever one is needed -- an array
// bound and a static initializer, both folded before anything typechecks them, an
// enumerator, a case label, a _Static_assert -- and refuses what C11 does not define.
//
#include "typecheck_fixture.h"

TEST_F(PipelineTest, Offsetof_Everywhere)
{
    RunPipeline(R"(struct in { char tag; int v[4]; };
struct s { int a; long b; char c; char name[8]; struct in sub[3]; int z; };
typedef struct s S;
union u { char c; int i; struct in x; };
char bound[__builtin_offsetof(struct s, name) + 1];
static unsigned long st = __builtin_offsetof(struct s, z);
enum { EZ = __builtin_offsetof(struct s, sub[2].v[3]) };
_Static_assert(__builtin_offsetof(S, b) > 0, "b");
int f(int k) {
    struct loc { char x; long y; };
    switch (k) {
    case __builtin_offsetof(union u, x.v[1]):
        return __builtin_offsetof(struct loc, y);
    }
    return EZ + st + sizeof bound;
}
)");
}

TEST_F(PipelineTest, Offsetof_BitField_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(struct s { int a; unsigned f : 3; };
int x = __builtin_offsetof(struct s, f);
)"),
                 "cannot compute the offset of bit-field 'f'");
}

TEST_F(PipelineTest, Offsetof_NoSuchMember_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(struct s { int a; };
int x = __builtin_offsetof(struct s, nope);
)"),
                 "no member named 'nope' in 'struct s'");
}

TEST_F(PipelineTest, Offsetof_NotAStruct_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(int x = __builtin_offsetof(int, a);
)"),
                 "which is not a structure or union");
}

TEST_F(PipelineTest, Offsetof_Incomplete_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(struct s;
int x = __builtin_offsetof(struct s, a);
)"),
                 "'__builtin_offsetof' of incomplete type 'struct s'");
}

TEST_F(PipelineTest, Offsetof_SubscriptNotArray_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(struct s { int a; };
int x = __builtin_offsetof(struct s, a[1]);
)"),
                 "which is not an array");
}

TEST_F(PipelineTest, Offsetof_VariableIndex_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(struct s { int a[2]; };
int f(int i) { return __builtin_offsetof(struct s, a[i]); }
)"),
                 "expected a constant expression");
}
