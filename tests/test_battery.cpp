#define main simplifier_main
#include "../expression_simplifier.cpp"
#undef main
int main() {
    const char* cases[] = {
        "2x+3x-x", "3-x", "5-x", "-x+2", "-x^2", "-x^2+3x^2",
        "x/(2x)", "x^2/(2x)", "x^2*y^2/(x*y)", "(x+1)-(x+1)",
        "x-(x+1)", "2x-(x+3)", "3x-2(x+1)", "2(x+1)",
        "(x+1)-(x+2)", "x-(x-1)", "2x-3(x-1)", "x-(x+1)+(x+1)",
        "-2(x+1)", "2x*3y", "x^2*x^3", "(x^2)^3", "2x/(x)", "x/x",
        "2^-1", "0*x", "x+0", "1*x", "2(x+1)+3(x+1)",
        "x^2/(2x)*4x", "(x+1)/2", "3x-2(x+1)+x", "x^2*x^2",
        "2x+3x-4x", "x-2x+3x", "-(x+1)", "-x-1", "3-(x+1)",
        "2(x+1)-(x+1)", "x^3/x", "x^2/x^2", "1/0", "x^0",
        "2x*3", "3*2x", "x*2", "2*x", "(-x)^2", "-x^2+2x^2"
    };
    int n = sizeof(cases)/sizeof(cases[0]);
    for (int i = 0; i < n; ++i) {
        string steps;
        try {
            string r = simplify(cases[i], steps);
            cout << cases[i] << " => " << r << "\n";
        } catch (const exception& e) {
            cout << cases[i] << " => [错误] " << e.what() << "\n";
        }
    }
    return 0;
}
