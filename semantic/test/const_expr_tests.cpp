//
// Integer constant expressions in array bounds, and ?: in a constant expression.
//
// An array dimension is folded by resolve_typedef_names() before anything typechecks it,
// so `sizeof expr' there had no operand type and stopped vlower with an internal error;
// a negative constant expression passed unchecked; and eval_const() had no case for ?:,
// so `1 ? 4 : 5' was no constant anywhere -- an array bound, an enumerator, a static
// initializer.  A dimension that is no constant at all is diagnosed, not an internal
// error, since vcc has no variable-length arrays.
//
#include "typecheck_fixture.h"

TEST_F(PipelineTest, ConstExpr_SizeofStringLiteralBound)
{
    RunPipeline(R"(char d[sizeof "/dev/" - 1];
int main(void) { return sizeof d; }
)");
}

TEST_F(PipelineTest, ConstExpr_SizeofArrayBound)
{
    RunPipeline(R"(static char dev[] = "/dev/";
char e[sizeof dev - 1];
int main(void) { return sizeof e; }
)");
}

TEST_F(PipelineTest, ConstExpr_SizeofMemberThroughNullBound)
{
    RunPipeline(R"(struct u { char n[8]; };
char b[sizeof(((struct u *)0)->n)];
int main(void) { return sizeof b; }
)");
}

TEST_F(PipelineTest, ConstExpr_SizeofLocalMemberBound)
{
    RunPipeline(R"(int main(void) {
    struct u { char n[8]; } x;
    char a[sizeof x.n + 1];
    return sizeof a;
}
)");
}

// A parameter of array type decays to a pointer, so its dimension need not be constant.
TEST_F(PipelineTest, ConstExpr_ParameterBoundNotConstant)
{
    RunPipeline(R"(int f(int n, int a[n]) { return a[0]; }
)");
}

TEST_F(PipelineTest, ConstExpr_ConditionalEverywhere)
{
    RunPipeline(R"(char a[sizeof(char[3]) ? 4 : 5];
enum { E = 1 ? 10 : 20, F = 0 ? 1 : -1 };
int x = 1 ? 4 : 5;
double d = 0 ? 1 : 2.5;
int main(void) {
    switch (x) {
    case 0 ? 1 : 4:
        return E + F;
    }
    return sizeof a;
}
)");
}

// The x[1 - 2 * !cond] static-assertion idiom relies on this.
TEST_F(PipelineTest, ConstExpr_NegativeBoundExpression_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(char x[1 - 2 * 1];
)"),
                 "array size must be positive");
}

TEST_F(PipelineTest, ConstExpr_NegativeConditionalBound_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(char x[1 ? -1 : 1];
)"),
                 "array size must be positive");
}

TEST_F(PipelineTest, ConstExpr_VariableLengthArray_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(int f(int n) { int a[n]; return sizeof a; }
)"),
                 "array size is not an integer constant expression");
}

TEST_F(PipelineTest, ConstExpr_GlobalVariableBound_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(int g;
char a[g];
)"),
                 "array size is not an integer constant expression");
}

// Every operand of ?: has to be constant (C11 §6.6p3), the unchosen one included.
TEST_F(PipelineTest, ConstExpr_ConditionalWithVariable_Neg)
{
    EXPECT_DEATH(RunPipeline(R"(int g;
enum { E = 1 ? 4 : g };
)"),
                 "expected a constant expression");
}
