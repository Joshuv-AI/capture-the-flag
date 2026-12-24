// M246 subset JS interpreter — see tools_js.h for the honest scope.
// Original code (AGPL-3.0, this repo); no Bruce/mJS code used.
#include "tools_js.h"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <map>

namespace ctf {
namespace {

struct Value {
    bool is_str = false;
    double num = 0;
    std::string str;
    static Value n(double v) { Value x; x.num = v; return x; }
    static Value s(std::string v) { Value x; x.is_str = true; x.str = std::move(v); return x; }
    std::string show() const {
        if (is_str) return str;
        if (std::isfinite(num) && num == std::floor(num) && std::fabs(num) < 1e15) {
            char b[32]; std::snprintf(b, sizeof(b), "%lld", static_cast<long long>(num)); return b;
        }
        char b[40]; std::snprintf(b, sizeof(b), "%.10g", num); return b;
    }
    double as_num(bool &ok) const {
        if (!is_str) return num;
        char *end = nullptr; double v = std::strtod(str.c_str(), &end);
        ok = end != str.c_str(); return v;
    }
};

struct Parser {
    const std::string &src; std::size_t pos = 0;
    std::map<std::string, Value> vars;
    std::string out, err;
    explicit Parser(const std::string &s) : src(s) {}

    void skip() {
        for (;;) {
            while (pos < src.size() && (src[pos] == ' ' || src[pos] == '\t' || src[pos] == '\r')) ++pos;
            if (pos + 1 < src.size() && src[pos] == '/' && src[pos + 1] == '/') {
                while (pos < src.size() && src[pos] != '\n') ++pos; continue;
            }
            if (pos + 1 < src.size() && src[pos] == '/' && src[pos + 1] == '*') {
                pos += 2; while (pos + 1 < src.size() && !(src[pos] == '*' && src[pos + 1] == '/')) ++pos;
                pos += 2; continue;
            }
            break;
        }
    }
    bool eof() { skip(); return pos >= src.size(); }
    bool eat(char c) { skip(); if (pos < src.size() && src[pos] == c) { ++pos; return true; } return false; }
    std::string ident() {
        skip(); std::size_t b = pos;
        while (pos < src.size() && (std::isalnum((unsigned char)src[pos]) || src[pos] == '_' || src[pos] == '$')) ++pos;
        return src.substr(b, pos - b);
    }
    bool fail(const std::string &m) { if (err.empty()) err = m; return false; }

    bool expr(Value &v) { return addsub(v); }
    bool addsub(Value &v) {
        if (!muldiv(v)) return false;
        for (;;) {
            if (eat('+')) { Value r; if (!muldiv(r)) return false;
                if (v.is_str || r.is_str) v = Value::s(v.show() + r.show());
                else v = Value::n(v.num + r.num);
            } else if (eat('-')) { Value r; if (!muldiv(r)) return false;
                bool ok1 = true, ok2 = true; double a = v.as_num(ok1), b = r.as_num(ok2);
                if (!ok1 || !ok2) return fail("non-numeric operand for -");
                v = Value::n(a - b);
            } else return true;
        }
    }
    bool muldiv(Value &v) {
        if (!unary(v)) return false;
        for (;;) {
            char op = 0; skip();
            if (pos < src.size() && (src[pos] == '*' || src[pos] == '/' || src[pos] == '%')) op = src[pos++];
            if (!op) return true;
            Value r; if (!unary(r)) return false;
            bool ok1 = true, ok2 = true; double a = v.as_num(ok1), b = r.as_num(ok2);
            if (!ok1 || !ok2) return fail("non-numeric operand");
            if ((op == '/' || op == '%') && b == 0) return fail("division by zero");
            v = Value::n(op == '*' ? a * b : op == '/' ? a / b : std::fmod(a, b));
        }
    }
    bool unary(Value &v) {
        if (eat('-')) { if (!unary(v)) return false; bool ok = true; v = Value::n(-v.as_num(ok)); return ok || fail("non-numeric unary -"); }
        return primary(v);
    }
    bool primary(Value &v) {
        skip();
        if (pos >= src.size()) return fail("unexpected end of input");
        char c = src[pos];
        if (c == '(') { ++pos; if (!expr(v)) return false; return eat(')') || fail("missing )"); }
        if (c == '"' || c == '\'') {
            char q = src[pos++]; std::string s;
            while (pos < src.size() && src[pos] != q) {
                if (src[pos] == '\\' && pos + 1 < src.size()) {
                    char e = src[++pos];
                    s += (e == 'n' ? '\n' : e == 't' ? '\t' : e);
                    ++pos;
                } else s += src[pos++];
            }
            if (pos >= src.size()) return fail("unterminated string");
            ++pos; v = Value::s(s); return true;
        }
        if (std::isdigit((unsigned char)c) || c == '.') {
            std::size_t b = pos;
            while (pos < src.size() && (std::isdigit((unsigned char)src[pos]) || src[pos] == '.')) ++pos;
            if (pos < src.size() && (src[pos] == 'e' || src[pos] == 'E')) {
                ++pos; if (pos < src.size() && (src[pos] == '+' || src[pos] == '-')) ++pos;
                while (pos < src.size() && std::isdigit((unsigned char)src[pos])) ++pos;
            }
            v = Value::n(std::strtod(src.substr(b, pos - b).c_str(), nullptr)); return true;
        }
        if (std::isalpha((unsigned char)c) || c == '_' || c == '$') {
            std::string name = ident();
            if (eat('(')) {  // builtin calls only
                Value arg; bool have = !eat(')');
                if (have) { if (!expr(arg)) return false; if (!eat(')')) return fail("missing ) in call"); }
                if (name == "print" || name == "log") { out += (have ? arg.show() : std::string()) + "\n"; v = Value::n(0); return true; }
                if (name == "String") { v = Value::s(have ? arg.show() : std::string()); return true; }
                if (name == "Number") { bool ok = true; double d = have ? arg.as_num(ok) : 0; if (!ok) return fail("Number() of non-numeric"); v = Value::n(d); return true; }
                return fail("unsupported function: " + name);
            }
            auto it = vars.find(name);
            if (it == vars.end()) return fail("undefined variable: " + name);
            v = it->second; return true;
        }
        return fail(std::string("unexpected character: ") + c);
    }
    bool statement() {
        skip();
        if (eat(';') || eat('\n')) return true;
        std::size_t save = pos;
        std::string kw = ident();
        if (kw == "var" || kw == "let" || kw == "const") {
            std::string name = ident();
            if (name.empty()) return fail("missing variable name");
            Value v = Value::n(0);
            if (eat('=')) { if (!expr(v)) return false; }
            vars[name] = v;
        } else if (!kw.empty() && (eat('=') || [&] { skip();
                       if (pos + 1 < src.size() && src[pos + 1] == '=' &&
                           (src[pos] == '+' || src[pos] == '-' || src[pos] == '*' || src[pos] == '/')) { return true; }
                       return false; }())) {
            // plain or compound assignment
            char op = '=';
            skip();
            if (pos < src.size() && src[pos] != '=') { op = src[pos]; pos += 2; } else ++pos;
            Value v; if (!expr(v)) return false;
            if (op != '=') {
                auto it = vars.find(kw);
                if (it == vars.end()) return fail("undefined variable: " + kw);
                Value cur = it->second;
                if (op == '+' && (cur.is_str || v.is_str)) v = Value::s(cur.show() + v.show());
                else { bool o1 = true, o2 = true; double a = cur.as_num(o1), b = v.as_num(o2);
                       if (!o1 || !o2) return fail("non-numeric compound assignment");
                       v = Value::n(op == '+' ? a + b : op == '-' ? a - b : op == '*' ? a * b : (b == 0 ? (fail("division by zero"), 0) : a / b)); }
            }
            vars[kw] = v;
        } else {
            pos = save;
            Value v; if (!expr(v)) return false;
        }
        eat(';'); eat('\n');
        return true;
    }
};

} // namespace

ScriptRunStatus js_subset_run(const std::string &source, std::string &output,
                              std::string &error) {
    Parser p(source);
    while (!p.eof()) {
        if (!p.statement()) { error = p.err; output = p.out; return ScriptRunStatus::kEngineError; }
    }
    output = p.out; error.clear();
    return ScriptRunStatus::kOk;
}

ScriptRunStatus SubsetJsEngine::run(const std::string &source, std::string &output) {
    std::string err;
    ScriptRunStatus st = js_subset_run(source, output, err);
    if (st != ScriptRunStatus::kOk) output += "JS error: " + err + "\n";
    return st;
}

const char *js_engine_name() { return "CTF subset JS (M246) — Bruce/mJS engine not vendored"; }

} // namespace ctf
