#pragma once
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>

// Small expression compiler. No evaluation of source code or model commands.
namespace plot {
struct Program {
  enum Op {
    Num,
    X,
    Neg,
    Sin,
    Cos,
    Tan,
    Sqrt,
    Abs,
    Log,
    Exp,
    Add,
    Sub,
    Mul,
    Div,
    Pow
  };
  struct Ins {
    Op op;
    float value;
  } ops[96];
  int used = 0;
  bool emit(Op op, float v = 0) {
    if (used >= 96)
      return false;
    ops[used++] = {op, v};
    return true;
  }
  static int prec(char c) {
    return c == '+' || c == '-'   ? 1
           : c == '*' || c == '/' ? 2
           : c == '^'             ? 4
                                  : 0;
  }
  bool parse(const char *&p, int minPrec, int depth) {
    if (depth > 10)
      return false;
    if (*p == '-' || *p == '+') {
      bool neg = *p++ == '-';
      if (!parse(p, 3, depth + 1) || (neg && !emit(Neg)))
        return false;
    } else if (*p == 'x') {
      ++p;
      if (!emit(X))
        return false;
    } else if (!strncmp(p, "pi", 2)) {
      p += 2;
      if (!emit(Num, 3.14159265f))
        return false;
    } else if ((*p >= '0' && *p <= '9') || *p == '.') {
      char *end;
      float v = strtof(p, &end);
      if (end == p || !std::isfinite(v) || !emit(Num, v))
        return false;
      p = end;
    } else {
      const char *names[] = {"sin", "cos", "tan", "sqrt", "abs", "ln", "exp"};
      int i = 0;
      for (; i < 7; ++i)
        if (!strncmp(p, names[i], strlen(names[i]))) {
          p += strlen(names[i]);
          break;
        }
      if (*p != '(')
        return false;
      ++p;
      if (!parse(p, 1, depth + 1) || *p != ')')
        return false;
      ++p;
      if (i < 7 && !emit(Op(Sin + i)))
        return false;
    }
    for (;;) {
      char c = *p;
      bool implicit = c == '(' || c == 'x';
      if (implicit)
        c = '*';
      int k = prec(c);
      if (k < minPrec)
        return true;
      if (!implicit)
        ++p;
      if (!parse(p, k + (c != '^'), depth + 1))
        return false;
      if (!emit(c == '+'   ? Add
                : c == '-' ? Sub
                : c == '*' ? Mul
                : c == '/' ? Div
                           : Pow))
        return false;
    }
  }
  bool compile(const char *text) {
    used = 0;
    if (strlen(text) > 96)
      return false;
    std::string src;
    for (; *text; ++text)
      if (*text != ' ' && *text != '\n' && *text != '\r' && *text != '\t')
        src += *text;
    const char *p = src.c_str();
    if (!strncmp(p, "y=", 2))
      p += 2;
    if (!parse(p, 1, 0) || *p) {
      used = 0;
      return false;
    }
    return true;
  }
  float eval(float x) const {
    float s[96];
    int n = 0;
    for (int i = 0; i < used; ++i) {
      Op op = ops[i].op;
      if (op == Num || op == X) {
        s[n++] = op == X ? x : ops[i].value;
        continue;
      }
      float b = op >= Add ? s[--n] : 0;
      float &a = s[n - 1];
      switch (op) {
      case Add:
        a += b;
        break;
      case Sub:
        a -= b;
        break;
      case Mul:
        a *= b;
        break;
      case Div:
        if (b == 0)
          return NAN;
        a /= b;
        break;
      case Pow:
        a = powf(a, b);
        break;
      case Neg:
        a = -a;
        break;
      case Sin:
        a = sinf(a);
        break;
      case Cos:
        a = cosf(a);
        break;
      case Tan:
        a = tanf(a);
        break;
      case Sqrt:
        a = sqrtf(a);
        break;
      case Abs:
        a = fabsf(a);
        break;
      case Log:
        a = logf(a);
        break;
      case Exp:
        a = expf(a);
        break;
      default:
        return NAN;
      }
      if (!std::isfinite(a))
        return NAN;
    }
    return n == 1 ? s[0] : NAN;
  }
  bool root(float a, float b, float &out) const {
    float fa = eval(a), fb = eval(b);
    if (!std::isfinite(fa) || !std::isfinite(fb) ||
        ((fa < 0) == (fb < 0) && fa && fb))
      return false;
    for (int i = 0; i < 16; ++i) {
      out = fa == 0 ? a : fb == 0 ? b : (a + b) * .5f;
      float v = eval(out);
      if (!std::isfinite(v))
        return false;
      if (fabsf(v) < .00001f)
        return true;
      if ((v < 0) == (fa < 0)) {
        a = out;
        fa = v;
      } else {
        b = out;
        fb = v;
      }
    }
    return fabsf(eval(out)) < .001f;
  }
};
} // namespace plot
