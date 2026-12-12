#define main simplifier_main
#include "../expression_simplifier.cpp"
#undef main
int main() {
    const char* exprs[] = {
        "4x/(2x)", "6x^2/(2x)", "2x/(4x)", "8x/(4x)", "x^2*y^2/(x*y)",
        "x/(2x)", "x^2/(2x)", "6x^2/(2x)", "x^2/(x)", "2xy/(xy)",
        "4x/2x", "6x^2/2x", "2x/4x", "8x/4x",
        "x-(x+1)", "2x-(x+3)", "x-(2x+1)", "3x-(x+2)", "(x+1)-(x+1)",
        "(x+1)-(x+2)", "5-(2+3)", "10-(3+2)",
        "x^-1*x", "x^-2*x^3", "2x^-1*x", "(2x)^-1", "(2x)^-2",
        "(2x)^2", "(x*y)^2", "(x^2)^3", "(x^y)^2",
        "2x+3x-x", "3-x", "5-x", "-x+2", "-x^2", "-x^2+3x^2",
        "x^2*y^2/(x*y)", "1/2+1/3", "2x/4", "x/2", "2x*3y",
        "1/0", "1.5+2.5", "x^0", "0^-1", "x-(-2)", "5-(-3)",
        "(-x)^2", "(-x)^3", "-2x^2", "x^2-x^2", "3(x+2)",
        "a*b*c", "x*y*x", "2^3", "x^1", "x^-1"
    };
    for (int i = 0; i < (int)(sizeof(exprs)/sizeof(exprs[0])); i++) {
        string steps;
        try { cout << exprs[i] << " => " << simplify(exprs[i], steps) << "\n"; }
        catch (exception& e) { cout << exprs[i] << " => ERR: " << e.what() << "\n"; }
    }
    return 0;
}
