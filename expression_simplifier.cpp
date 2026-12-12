/*
 * 算式简化器  (C++98)
 * 出品：宇黑工作室
 * 主界面：上下方向键移动选中项，“>”标记当前选项，回车确认；也兼容数字键。
 * 版本号格式：大版本.功能更新.补丁更新
 *
 * 编译：
 *   Windows（Dev-C++ / g++）：g++ -std=c++98 -Wall -o simplifier expression_simplifier.cpp
 *   Android CxxDroid：直接导入本 .cpp 运行；方向键走终端方向键转义序列，无方向键时可按数字键。
 */

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <cctype>
#include <algorithm>
#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <termios.h>
#endif

using namespace std;

/* ---------------- 版本号：大版本.功能更新.补丁更新 ---------------- */
#define APP_MAJOR   1   /* 大版本 */
#define APP_FEATURE 1   /* 功能更新 */
#define APP_PATCH   0   /* 补丁更新 */
#define APP_BUILD_DATE "20261208" /* 构建日期：年月日 */

static string app_version() {
    ostringstream s;
    s << APP_MAJOR << "." << APP_FEATURE << "." << APP_PATCH;
    return s.str();
}

static string fullVersion() {
    return "Version " + app_version();
}

/* ---------------- 分数 ---------------- */
struct Fraction {
    long long num, den;

    static long long gcd(long long a, long long b) {
        if (a < 0) a = -a;
        while (b) { long long t = a % b; a = b; b = t; }
        return a == 0 ? 1 : a;
    }

    void normalize() {
        if (den == 0) den = 1;
        if (den < 0) { num = -num; den = -den; }
        long long g = gcd(num, den);
        num /= g; den /= g;
    }

    Fraction(long long n = 0, long long d = 1) : num(n), den(d) { normalize(); }

    bool zero() const { return num == 0; }
    bool one() const { return num == 1 && den == 1; }

    Fraction operator+(const Fraction& o) const {
        return Fraction(num * o.den + o.num * den, den * o.den);
    }
    Fraction operator*(const Fraction& o) const {
        return Fraction(num * o.num, den * o.den);
    }
    Fraction neg() const { return Fraction(-num, den); }

    Fraction powInt(int e) const {
        if (e == 0) return Fraction(1, 1);
        Fraction base = *this;
        if (e < 0) { base = Fraction(den, num); e = -e; }
        Fraction r(1, 1);
        for (int i = 0; i < e; ++i) r = r * base;
        return r;
    }

    string toString() const {
        ostringstream s;
        if (den == 1) s << num;
        else s << num << "/" << den;
        return s.str();
    }
};

/* ---------------- 语法树节点 ---------------- */
enum NodeType { N_NUM, N_VAR, N_POW, N_ADD, N_MUL };

struct Node {
    virtual ~Node() {}
    virtual NodeType type() const = 0;
    virtual Node* simplify() const = 0;
    virtual Node* clone() const = 0;
    virtual string key() const = 0;
    virtual string print() const = 0;
};

struct Num : Node {
    Fraction v;
    Num(Fraction f) : v(f) {}
    NodeType type() const { return N_NUM; }
    Node* simplify() const { return new Num(v); }
    Node* clone() const { return new Num(v); }
    string key() const { return "n:" + v.toString(); }
    string print() const { return v.toString(); }
};

struct Var : Node {
    string name;
    Var(string n) : name(n) {}
    NodeType type() const { return N_VAR; }
    Node* simplify() const { return new Var(name); }
    Node* clone() const { return new Var(name); }
    string key() const { return "v:" + name; }
    string print() const { return name; }
};

struct Pow : Node {
    Node* base;
    Node* exp;
    Pow(Node* b, Node* e) : base(b), exp(e) {}
    ~Pow() { delete base; delete exp; }
    NodeType type() const { return N_POW; }
    Node* clone() const { return new Pow(base->clone(), exp->clone()); }

    Node* simplify() const {
        Node* b = base->simplify();
        Node* e = exp->simplify();
        if (b->type() == N_NUM && e->type() == N_NUM) {
            Fraction ev = ((Num*)e)->v;
            if (ev.den == 1) {
                if (((Num*)b)->v.zero() && ev.num < 0)
                    throw runtime_error("除数不能为 0");
                Fraction r = ((Num*)b)->v.powInt((int)ev.num);
                delete b; delete e;
                return new Num(r);
            }
        }
        if (b->type() == N_POW && ((Pow*)b)->exp->type() == N_NUM && e->type() == N_NUM) {
            Pow* pb = (Pow*)b;
            Fraction m = ((Num*)pb->exp)->v;
            Fraction n = ((Num*)e)->v;
            Node* nb = pb->base->clone();
            delete b; delete e;
            Pow* np = new Pow(nb, new Num(m * n));
            Node* r = np->simplify();
            return r;
        }
        if (e->type() == N_NUM && ((Num*)e)->v.zero()) { delete b; delete e; return new Num(Fraction(1)); }
        if (e->type() == N_NUM && ((Num*)e)->v.one()) { delete e; return b; }
        if (b->type() == N_NUM && ((Num*)b)->v.one()) { delete b; delete e; return new Num(Fraction(1)); }
        return new Pow(b, e);
    }

    string key() const { return "p:" + base->key() + "^" + exp->print(); }
    string print() const {
        string bs = base->print();
        if (base->type() == N_ADD || base->type() == N_MUL || base->type() == N_POW)
            bs = "(" + bs + ")";
        return bs + "^" + exp->print();
    }
};

struct Mul : Node {
    vector<Node*> factors;
    Mul() {}
    Mul(const vector<Node*>& f) : factors(f) {}
    ~Mul() { for (size_t i = 0; i < factors.size(); ++i) delete factors[i]; }
    NodeType type() const { return N_MUL; }
    Node* clone() const {
        Mul* m = new Mul();
        for (size_t i = 0; i < factors.size(); ++i) m->factors.push_back(factors[i]->clone());
        return m;
    }

    Node* simplify() const {
        vector<Node*> flat;
        for (size_t i = 0; i < factors.size(); ++i) {
            Node* s = factors[i]->simplify();
            if (s->type() == N_MUL) {
                Mul* m = (Mul*)s;
                for (size_t j = 0; j < m->factors.size(); ++j) flat.push_back(m->factors[j]);
                m->factors.clear();
                delete s;
            } else if (s->type() == N_POW && ((Pow*)s)->exp->type() == N_NUM &&
                       ((Num*)((Pow*)s)->exp)->v.den == 1 &&
                       ((Num*)((Pow*)s)->exp)->v.num < 0 &&
                       ((Pow*)s)->base->type() == N_MUL) {
                Pow* p = (Pow*)s;
                Mul* m = (Mul*)p->base;
                Fraction ev = ((Num*)p->exp)->v;
                for (size_t j = 0; j < m->factors.size(); ++j) {
                    Node* f = m->factors[j];
                    if (f->type() == N_NUM) {
                        Fraction r = ((Num*)f)->v.powInt((int)ev.num);
                        flat.push_back(new Num(r));
                    } else {
                        flat.push_back(new Pow(f->clone(), new Num(ev)));
                    }
                }
                m->factors.clear();
                delete s;
            } else {
                flat.push_back(s);
            }
        }

        Fraction constant(1, 1);
        bool zero = false;
        vector<Node*> rest;
        for (size_t i = 0; i < flat.size(); ++i) {
            Node* f = flat[i];
            if (f->type() == N_NUM) {
                constant = constant * ((Num*)f)->v;
                if (((Num*)f)->v.zero()) zero = true;
                delete f;
            } else rest.push_back(f);
        }
        if (zero) return new Num(Fraction(0));

        map<string, pair<Fraction, Node*> > powers;
        vector<Node*> others;
        for (size_t i = 0; i < rest.size(); ++i) {
            Node* f = rest[i];
            if (f->type() == N_POW && ((Pow*)f)->exp->type() == N_NUM) {
                Pow* p = (Pow*)f;
                string k = p->base->key();
                Fraction e = ((Num*)p->exp)->v;
                if (powers.count(k)) powers[k].first = powers[k].first + e;
                else powers[k] = make_pair(e, p->base->clone());
                delete f;
            } else if (f->type() == N_VAR) {
                string k = f->key();
                if (powers.count(k)) powers[k].first = powers[k].first + Fraction(1, 1);
                else powers[k] = make_pair(Fraction(1, 1), f->clone());
                delete f;
            } else {
                others.push_back(f);
            }
        }
        vector<Node*> merged = others;
        for (map<string, pair<Fraction, Node*> >::iterator it = powers.begin();
             it != powers.end(); ++it) {
            Fraction e = it->second.first;
            Node* base = it->second.second;
            if (e.zero()) { delete base; continue; }
            if (e.one()) merged.push_back(base);
            else merged.push_back(new Pow(base, new Num(e)));
        }

        vector<Node*> finalFactors;
        if (!constant.one()) finalFactors.push_back(new Num(constant));
        for (size_t i = 0; i < merged.size(); ++i) finalFactors.push_back(merged[i]);

        if (finalFactors.empty()) return new Num(Fraction(1));
        if (finalFactors.size() == 1) return finalFactors[0];
        return new Mul(finalFactors);
    }

    string key() const {
        vector<string> ks;
        for (size_t i = 0; i < factors.size(); ++i) ks.push_back(factors[i]->key());
        sort(ks.begin(), ks.end());
        string s = "m:";
        for (size_t i = 0; i < ks.size(); ++i) {
            if (i) s += ";";
            s += ks[i];
        }
        return s;
    }

    string print() const {
        size_t start = 0;
        Fraction c(1, 1);
        if (!factors.empty() && factors[0]->type() == N_NUM) {
            c = ((Num*)factors[0])->v;
            start = 1;
        }
        vector<string> bodies;
        for (size_t i = start; i < factors.size(); ++i) {
            string b = factors[i]->print();
            if (factors[i]->type() == N_ADD) b = "(" + b + ")";
            bodies.push_back(b);
        }
        if (bodies.empty()) return c.toString();
        if (c.neg().one()) {
            string inner;
            if (bodies.size() == 1) inner = bodies[0];
            else {
                inner = "(" + bodies[0];
                for (size_t i = 1; i < bodies.size(); ++i) inner += "*" + bodies[i];
                inner += ")";
            }
            return "-" + inner;
        }
        if (start == 1 && factors[1]->type() == N_VAR && bodies.size() == 1) {
            string cs = c.toString();
            if (c.den != 1) cs = "(" + cs + ")";
            return cs + factors[1]->print();
        }
        string out;
        if (start == 1) out = c.toString();
        for (size_t i = 0; i < bodies.size(); ++i) {
            if (!out.empty()) out += "*";
            out += bodies[i];
        }
        return out;
    }
};

struct Add : Node {
    vector<Node*> terms;
    Add() {}
    Add(const vector<Node*>& t) : terms(t) {}
    ~Add() { for (size_t i = 0; i < terms.size(); ++i) delete terms[i]; }
    NodeType type() const { return N_ADD; }
    Node* clone() const {
        Add* a = new Add();
        for (size_t i = 0; i < terms.size(); ++i) a->terms.push_back(terms[i]->clone());
        return a;
    }

    static void splitCoeff(Node* n, Fraction& c, Node*& term) {
        c = Fraction(1, 1);
        if (n->type() == N_MUL) {
            Mul* m = (Mul*)n;
            vector<Node*> rest;
            for (size_t i = 0; i < m->factors.size(); ++i) {
                if (m->factors[i]->type() == N_NUM) c = c * ((Num*)m->factors[i])->v;
                else rest.push_back(m->factors[i]->clone());
            }
            if (rest.empty()) term = new Num(Fraction(1, 1));
            else if (rest.size() == 1) term = rest[0];
            else term = new Mul(rest);
        } else {
            term = n->clone();
        }
    }

    Node* simplify() const {
        vector<Node*> flat;
        for (size_t i = 0; i < terms.size(); ++i) {
            Node* s = terms[i]->simplify();
            if (s->type() == N_ADD) {
                Add* a = (Add*)s;
                for (size_t j = 0; j < a->terms.size(); ++j) flat.push_back(a->terms[j]);
                a->terms.clear();
                delete s;
            } else {
                flat.push_back(s);
            }
        }

        Fraction sum(0, 1);
        map<string, pair<Fraction, Node*> > groups;
        for (size_t i = 0; i < flat.size(); ++i) {
            Node* n = flat[i];
            if (n->type() == N_NUM) {
                sum = sum + ((Num*)n)->v;
                delete n;
            } else {
                Fraction c;
                Node* term;
                splitCoeff(n, c, term);
                if (term->type() == N_ADD && c.num < 0) {
                    Add* a = (Add*)term;
                    for (size_t j = 0; j < a->terms.size(); ++j) {
                        Fraction sc;
                        Node* st;
                        splitCoeff(a->terms[j], sc, st);
                        Fraction cc = c * sc;
                        if (st->type() == N_NUM) {
                            sum = sum + cc * ((Num*)st)->v;
                            delete st;
                        } else {
                            string k = st->key();
                            if (groups.count(k)) groups[k].first = groups[k].first + cc;
                            else groups[k] = make_pair(cc, st);
                        }
                    }
                    delete term;
                } else {
                    string k = term->key();
                    if (groups.count(k)) groups[k].first = groups[k].first + c;
                    else groups[k] = make_pair(c, term);
                }
                delete n;
            }
        }

        vector<Node*> result;
        if (!sum.zero()) result.push_back(new Num(sum));
        for (map<string, pair<Fraction, Node*> >::iterator it = groups.begin();
             it != groups.end(); ++it) {
            Fraction c = it->second.first;
            Node* term = it->second.second;
            if (c.zero()) { delete term; continue; }
            if (c.one()) {
                result.push_back(term);
            } else {
                vector<Node*> f;
                f.push_back(new Num(c));
                f.push_back(term);
                result.push_back(new Mul(f));
            }
        }

        if (result.empty()) return new Num(Fraction(0));
        if (result.size() == 1) return result[0];
        return new Add(result);
    }

    string key() const {
        string s = "a:";
        for (size_t i = 0; i < terms.size(); ++i) {
            if (i) s += ";";
            s += terms[i]->key();
        }
        return s;
    }

    string print() const {
        string out = terms[0]->print();
        for (size_t i = 1; i < terms.size(); ++i) {
            Node* t = terms[i];
            if (t->type() == N_MUL && ((Mul*)t)->factors.size() > 1 &&
                ((Mul*)t)->factors[0]->type() == N_NUM &&
                ((Num*)((Mul*)t)->factors[0])->v.num < 0) {
                Mul* m = (Mul*)t;
                Fraction nc = ((Num*)m->factors[0])->v.neg();
                Node* rest = m->factors[1]->clone();
                string body;
                if (nc.one()) {
                    body = rest->print();
                    delete rest;
                } else {
                    vector<Node*> f; f.push_back(new Num(nc)); f.push_back(rest);
                    body = Mul(f).print();
                }
                out += " - " + body;
            } else if (t->type() == N_NUM && ((Num*)t)->v.num < 0) {
                out += " - " + Num(((Num*)t)->v.neg()).print();
            } else {
                out += " + " + t->print();
            }
        }
        return out;
    }
};

/* ---------------- 词法分析 ---------------- */
enum TokType { T_NUM, T_VAR, T_OP, T_EOF };
struct Token { TokType type; string text; };

static vector<Token> tokenize(const string& src) {
    vector<Token> out;
    size_t i = 0;
    while (i < src.size()) {
        char ch = src[i];
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') { ++i; continue; }
        if (isdigit((unsigned char)ch)) {
            string n;
            while (i < src.size() && (isdigit((unsigned char)src[i]) || src[i] == '.')) { n += src[i]; ++i; }
            Token t; t.type = T_NUM; t.text = n; out.push_back(t);
        } else if (isalpha((unsigned char)ch)) {
            string v;
            while (i < src.size() && isalnum((unsigned char)src[i])) { v += src[i]; ++i; }
            Token t; t.type = T_VAR; t.text = v; out.push_back(t);
        } else if (string("+-*/^()").find(ch) != string::npos) {
            Token t; t.type = T_OP; t.text = string(1, ch); out.push_back(t);
            ++i;
        } else {
            throw runtime_error(string("无法识别的字符：") + ch);
        }
    }
    Token e; e.type = T_EOF; e.text = ""; out.push_back(e);
    return out;
}

/* ---------------- 语法分析（递归下降） ---------------- */
struct Parser {
    vector<Token> toks;
    size_t pos;
    Parser(const vector<Token>& t) : toks(t), pos(0) {}

    Token peek() { return toks[pos]; }
    Token next() { return toks[pos++]; }

    Node* parse() {
        Node* n = parseExpr();
        if (peek().type != T_EOF) throw runtime_error("表达式有多余内容");
        return n;
    }

    Node* parseExpr() {
        Node* node = parseTerm();
        while (peek().type == T_OP && (peek().text == "+" || peek().text == "-")) {
            string op = next().text;
            Node* rhs = parseTerm();
            if (op == "-") {
                vector<Node*> f; f.push_back(new Num(Fraction(-1))); f.push_back(rhs);
                rhs = new Mul(f);
            }
            vector<Node*> t; t.push_back(node); t.push_back(rhs);
            node = new Add(t);
        }
        return node;
    }

    Node* parseTerm() {
        Node* node = parseUnary();
        while (true) {
            Token t = peek();
            if (t.type == T_OP && (t.text == "*" || t.text == "/")) {
                next();
                Node* rhs = parseUnary();
                if (t.text == "/") rhs = new Pow(rhs, new Num(Fraction(-1)));
                vector<Node*> f; f.push_back(node); f.push_back(rhs);
                node = new Mul(f);
            } else if (t.type == T_VAR || t.type == T_NUM ||
                       (t.type == T_OP && t.text == "(")) {
                Node* rhs = parseUnary();
                vector<Node*> f; f.push_back(node); f.push_back(rhs);
                node = new Mul(f);
            } else {
                break;
            }
        }
        return node;
    }

    Node* parseFactor() {
        Node* base = parseAtom();
        if (peek().type == T_OP && peek().text == "^") {
            next();
            Node* exp = parseUnary();
            return new Pow(base, exp);
        }
        return base;
    }

    Node* parseUnary() {
        if (peek().type == T_OP && peek().text == "-") {
            next();
            Node* inner = parseUnary();
            vector<Node*> f; f.push_back(new Num(Fraction(-1))); f.push_back(inner);
            return new Mul(f);
        }
        if (peek().type == T_OP && peek().text == "+") { next(); return parseUnary(); }
        return parseFactor();
    }

    Node* parseAtom() {
        Token tk = peek();
        if (tk.type == T_OP && tk.text == "(") {
            next();
            Node* n = parseExpr();
            if (!(peek().type == T_OP && peek().text == ")"))
                throw runtime_error("括号没有闭合");
            next();
            return n;
        }
        if (tk.type == T_NUM) {
            next();
            if (tk.text.find('.') != string::npos)
                throw runtime_error("暂不支持小数，请用分数表示，例如 3/2");
            return new Num(Fraction(atoll(tk.text.c_str())));
        }
        if (tk.type == T_VAR) {
            next();
            return new Var(tk.text);
        }
        throw runtime_error("表达式格式不正确");
    }
};

/* ---------------- 配置（主题） ---------------- */
struct Config { int theme; }; /* 0 浅色，1 深色 */

static Config loadConfig() {
    Config c; c.theme = 1;
    ifstream f("simplifier.cfg");
    if (f) {
        string line;
        while (getline(f, line)) {
            size_t p = line.find('=');
            if (p != string::npos && line.substr(0, p) == "theme")
                c.theme = atoi(line.substr(p + 1).c_str());
        }
    }
    f.close();
    return c;
}

static void saveConfig(const Config& c) {
    ofstream f("simplifier.cfg");
    f << "theme=" << c.theme << "\n";
    f.close();
}

static void applyTheme(const Config& c) {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (c.theme == 0) {
        SetConsoleTextAttribute(h, BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE);
    } else {
        SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY);
    }
#else
    if (c.theme == 1) cout << "\033[40;97m";
    else             cout << "\033[47;30m";
#endif
}

static void resetTheme() {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
#else
    cout << "\033[0m";
#endif
}

static void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

static void setWindowTitle(const string& title) {
#ifdef _WIN32
    int n = MultiByteToWideChar(CP_UTF8, 0, title.c_str(), -1, NULL, 0);
    if (n > 0) {
        wstring w(n, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, title.c_str(), -1, &w[0], n);
        SetConsoleTitleW(w.c_str());
    }
#else
    (void)title;
#endif
}

/* ---------------- 方向键菜单 ---------------- */
#ifdef _WIN32
static HANDLE hInConsole = NULL;
#else
static struct termios g_oldTerm;
static bool g_rawOn = false;
#endif

enum MenuKey { MK_UP, MK_DOWN, MK_ENTER, MK_ESC, MK_DIGIT, MK_OTHER };

struct KeyInfo {
    MenuKey type;
    char digit;
};

static void enterRaw() {
#ifdef _WIN32
    hInConsole = GetStdHandle(STD_INPUT_HANDLE);
#else
    tcgetattr(STDIN_FILENO, &g_oldTerm);
    struct termios raw = g_oldTerm;
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    g_rawOn = true;
#endif
}

static void leaveRaw() {
#ifndef _WIN32
    if (g_rawOn) {
        tcsetattr(STDIN_FILENO, TCSANOW, &g_oldTerm);
        g_rawOn = false;
    }
#endif
}

static void drainInput() {
#ifndef _WIN32
    struct termios t;
    tcgetattr(STDIN_FILENO, &t);
    t.c_cc[VMIN] = 0;
    t.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &t);
    char buf[32];
    while (read(0, buf, sizeof(buf)) > 0) {}
    tcsetattr(STDIN_FILENO, TCSANOW, &g_oldTerm);
#endif
}

static KeyInfo readMenuKey() {
    KeyInfo k;
    k.type = MK_OTHER;
    k.digit = 0;
#ifdef _WIN32
    INPUT_RECORD rec;
    DWORD n = 0;
    while (true) {
        if (!ReadConsoleInput(hInConsole, &rec, 1, &n) || n == 0) continue;
        if (rec.EventType == KEY_EVENT && rec.Event.KeyEvent.bKeyDown) {
            DWORD vk = rec.Event.KeyEvent.wVirtualKeyCode;
            if (vk == VK_UP) { k.type = MK_UP; return k; }
            if (vk == VK_DOWN) { k.type = MK_DOWN; return k; }
            if (vk == VK_RETURN) { k.type = MK_ENTER; return k; }
            if (vk == VK_ESCAPE) { k.type = MK_ESC; return k; }
            char c = rec.Event.KeyEvent.uChar.AsciiChar;
            if (c >= '0' && c <= '9') { k.type = MK_DIGIT; k.digit = c; return k; }
        }
    }
#else
    unsigned char c;
    ssize_t r = read(0, &c, 1);
    if (r <= 0) { k.type = MK_OTHER; return k; }
    if (c == 27) {
        unsigned char b, d;
        if (read(0, &b, 1) == 1 && b == '[' && read(0, &d, 1) == 1) {
            if (d == 'A') { k.type = MK_UP; return k; }
            if (d == 'B') { k.type = MK_DOWN; return k; }
        }
        k.type = MK_ESC; return k;
    }
    if (c == '\r' || c == '\n') { k.type = MK_ENTER; return k; }
    if (c >= '0' && c <= '9') { k.type = MK_DIGIT; k.digit = (char)c; return k; }
    k.type = MK_OTHER; return k;
#endif
}

static int chooseMenu(const string& title, const vector<string>& items,
                      int selected, const string& hint) {
    enterRaw();
    int n = (int)items.size();
    if (selected < 0) selected = 0;
    if (selected >= n) selected = n - 1;

    while (true) {
        clearScreen();
        cout << title << "\n";
        for (int i = 0; i < n; ++i) {
            cout << (i == selected ? " > " : "   ") << items[i] << "\n";
        }
        cout << hint << "\n";
        cout.flush();

        KeyInfo k = readMenuKey();
        switch (k.type) {
            case MK_UP:
                selected = (selected - 1 + n) % n;
                break;
            case MK_DOWN:
                selected = (selected + 1) % n;
                break;
            case MK_ENTER:
                drainInput();
                leaveRaw();
                return selected;
            case MK_ESC:
                drainInput();
                leaveRaw();
                return n - 1;
            case MK_DIGIT: {
                int idx = (k.digit == '0') ? n - 1 : k.digit - '1';
                if (idx >= 0 && idx < n) { drainInput(); leaveRaw(); return idx; }
                break;
            }
            default:
                break;
        }
    }
}

/* ---------------- 对外简化 ---------------- */
static string simplify(const string& expr, string& steps) {
    vector<Token> toks = tokenize(expr);
    Parser parser(toks);
    Node* tree = parser.parse();
    Node* result = tree->simplify();
    delete tree;
    steps = "1. 解析表达式；2. 合并常数（通分约分）；3. 合并同类项、整理乘法与幂；4. 去掉多余的 0 与 1。";
    string out = result->print();
    delete result;
    return out;
}

/* ---------------- 子菜单 ---------------- */
static void pauseForRead() {
    cout << "\n按回车返回...";
    cin.ignore(1024, '\n');
}

static void menuSimplify() {
    clearScreen();
    cout << "\n--- 宇黑工作室 · 算法简化 ---\n";
    cout << "输入算式（回车结束，示例 2x + 3x - x）：";
    string line;
    getline(cin, line);
    if (line.empty()) { cout << "未输入算式。\n"; pauseForRead(); return; }
    try {
        string steps, r = simplify(line, steps);
        cout << "化简结果：" << r << "\n";
        cout << "步骤：" << steps << "\n";
    } catch (const exception& e) {
        cout << "无法解析：" << e.what() << "\n";
    }
    pauseForRead();
}

static void menuSettings(Config& cfg) {
    vector<string> items;
    items.push_back("浅色主题（白底黑字）");
    items.push_back("深色主题（黑底亮白字）");
    items.push_back("返回");

    int start = (cfg.theme == 0) ? 0 : 1;
    int choice = chooseMenu("\n--- 宇黑工作室 · 设置（主题）---\n出品：宇黑工作室    " + fullVersion(),
                            items, start, "上下键移动 · 回车确认");

    if (choice == 0) {
        cfg.theme = 0;
        applyTheme(cfg);
        saveConfig(cfg);
        cout << "已切换为浅色主题（白底黑字）！\n";
    } else if (choice == 1) {
        cfg.theme = 1;
        applyTheme(cfg);
        saveConfig(cfg);
        cout << "已切换为深色主题（黑底亮白）！\n";
    } else {
        cout << "已返回。\n";
    }
    pauseForRead();
}

int main() {
    Config cfg = loadConfig();
    applyTheme(cfg);
    setWindowTitle("宇黑工作室 - " + fullVersion());

    vector<string> mainItems;
    mainItems.push_back("算法简化");
    mainItems.push_back("设置");
    mainItems.push_back("退出");

    string banner = "==============================\n"
                    "         宇黑工作室\n"
                    "         算式简化器\n"
                    "    " + fullVersion() + "\n"
                    "==============================\n"
                    "主界面";

    int selected = 0;
    while (true) {
        selected = chooseMenu(banner, mainItems, selected,
                              "上下键移动选中项，回车确认；无方向键时可按数字键");
        if (selected == 0) {
            menuSimplify();
        } else if (selected == 1) {
            menuSettings(cfg);
        } else {
            cout << "再见！\n";
            break;
        }
    }
    resetTheme();
    return 0;
}
