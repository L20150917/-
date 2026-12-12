#define main simplifier_main
#include "../expression_simplifier.cpp"
#undef main
int main() {
    const char* exprs[] = {"2x+3x-x","x^2*x","2x*3y","1.5+2.5","1/0","x^0","x/2","(x^y)^2","x^y*x^z","2x+3x","3/2+1/2","x+x","(x+1)^2","2(x+3)","-x+3x"};
    for (int i=0;i<15;i++){
        string steps;
        try { cout << exprs[i] << " => " << simplify(exprs[i], steps) << "\n"; }
        catch (exception& e) { cout << exprs[i] << " => ERR: " << e.what() << "\n"; }
    }
    return 0;
}
