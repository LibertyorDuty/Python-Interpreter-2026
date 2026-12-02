#include "Evalvisitor.h"
#include "int2048.h"

#include <cstdio>
#include <any>
#include <cmath>
#include <string>
#include <unordered_map>
using LL = sjtu::int2048;

std::unordered_map<std::string, std::any> Global;
std::vector<std::unordered_map<std::string, std::any>> Local;
struct CallArg;
struct BreakException
{
};
struct ContinueException
{
};
struct ReturnException
{
    std::any value;
};

struct Para
{
    std::vector<std::string> names;
    std::vector<std::any> defaults;
};

struct Function
{
    Para m;
    Python3Parser::SuiteContext *suite = nullptr;
};

struct CallArg
{
    bool give = 0;
    std::string name;
    std::any value;
}; // 表示函数调用时的实际参数

std::unordered_map<std::string, Function> mp_Func;

static LL floorDiv(LL a, LL b)
{
    return a / b;
}

static LL floorMod(LL a, LL b)
{
    return a % b;
}

static double floorDiv(double a, double b)
{
    return std::floor(a / b);
}

static double floorMod(double a, double b)
{
    double r = std::fmod(a, b);
    if (r == 0.0)
        return std::copysign(0.0, b);
    if ((r < 0.0) != (b < 0.0))
        r += b;
    return r;
}

static std::string anyToString(const std::any &s)
{
    return std::any_cast<std::string>(s);
}

static LL anyToLL(const std::any &v)
{
    if (const LL *p = std::any_cast<LL>(&v))
        return *p;
    if (const bool *p = std::any_cast<bool>(&v))
        return *p ? 1 : 0;
    return 0;
}

static double anyToDouble(const std::any &v)
{
    if (const double *p = std::any_cast<double>(&v))
        return *p;
    if (const LL *p = std::any_cast<LL>(&v))
    {
        std::ostringstream oss;
        oss << *p;
        return std::stod(oss.str());
    }
    if (const bool *p = std::any_cast<bool>(&v))
        return *p ? 1.0 : 0.0;
    return 0.0;
}

static bool isFloat(const std::any &v)
{
    return v.type() == typeid(double);
}

static bool isVector(const std::any &v)
{
    return v.type() == typeid(std::vector<std::any>);
}

static bool isString(const std::any &v)
{
    return v.type() == typeid(std::string);
}

static bool toBool(const std::any &v)
{
    if (const bool *p = std::any_cast<bool>(&v))
        return *p;
    if (const LL *p = std::any_cast<LL>(&v))
        return *p != LL(0);
    if (const double *p = std::any_cast<double>(&v))
        return *p != 0.0;
    if (const std::string *p = std::any_cast<std::string>(&v))
    {
        return !(*p == "");
    }
    if (!v.has_value())
    {
        return false;
    }
    return false;
} // 只有 bool LL double 才可以转换

static std::string transfer_string(const std::string &s)
{
    std::string st = s.substr(1, s.size() - 2);
    std::string result;
    for (size_t i = 0; i < st.size(); i++)
    {
        if (st[i] != '\\' || i + 1 >= st.size())
        {
            result += st[i];
            continue;
        }
        char c = st[++i];
        if (c == 'n')
            result += '\n';
        else if (c == 't')
            result += '\t';
        else if (c == 'r')
            result += '\r';
        else if (c == '\\')
            result += '\\';
        else if (c == '\'')
            result += '\'';
        else if (c == '"')
            result += '"';
        else
            result += c;
    }
    return result;
}

static std::string repeat_str(const std::string &s, const std::any &count)
{
    if (s.empty())
        return "";
    LL tim = anyToLL(count);
    if (tim <= LL(0))
        return "";
    std::ostringstream oss;
    oss << tim;
    long long times;
    times = std::stoll(oss.str());
    size_t n = static_cast<size_t>(times);
    std::string result;
    result.reserve(s.size() * n);
    for (size_t i = 0; i < n; i++)
        result.append(s);
    return result;
}

static bool compareValues(const std::any &x, int op, const std::any &y)
{
    if (!x.has_value() || !y.has_value())
    {
        if (op == 2)
            return !x.has_value() && !y.has_value();
        if (op == 5)
            return x.has_value() != y.has_value();
    }
    if (isString(x) && isString(y))
    {
        std::string a = anyToString(x);
        std::string b = anyToString(y);
        if (op == 0)
            return a < b;
        else if (op == 1)
            return a > b;
        else if (op == 2)
            return a == b;
        else if (op == 3)
            return a <= b;
        else if (op == 4)
            return a >= b;
        else if (op == 5)
            return a != b;
    }
    if (isString(x) || isString(y))
    {
        if (op == 2)
            return false;
        if (op == 5)
            return true;
    }
    if (isFloat(x) || isFloat(y))
    {
        double a = anyToDouble(x);
        double b = anyToDouble(y);
        if (op == 0)
            return a < b;
        else if (op == 1)
            return a > b;
        else if (op == 2)
            return a == b;
        else if (op == 3)
            return a <= b;
        else if (op == 4)
            return a >= b;
        else if (op == 5)
            return a != b;
    }
    else
    {
        LL a = anyToLL(x);
        LL b = anyToLL(y);
        if (op == 0)
            return a < b;
        else if (op == 1)
            return a > b;
        else if (op == 2)
            return a == b;
        else if (op == 3)
            return a <= b;
        else if (op == 4)
            return a >= b;
        else if (op == 5)
            return a != b;
    }
    return false;
}

std::any calc(const std::any &x, int op, const std::any &y)
{
    if (op == 0)
    { // 加
        if (isString(x) && isString(y))
            return anyToString(x) + anyToString(y);
        else
        {
            if (isFloat(x) || isFloat(y))
                return anyToDouble(x) + anyToDouble(y);
            else
                return anyToLL(x) + anyToLL(y);
        }
    }
    else if (op == 1)
    { // 减
        if (isFloat(x) || isFloat(y))
            return anyToDouble(x) - anyToDouble(y);
        else
            return anyToLL(x) - anyToLL(y);
    }
    else if (op == 2)
    { // 乘
        if (isString(x))
        {
            return repeat_str(anyToString(x), y);
        }
        else if (isString(y))
        {
            return repeat_str(anyToString(y), x);
        }
        else if (isFloat(x) || isFloat(y))
            return anyToDouble(x) * anyToDouble(y);
        else
            return anyToLL(x) * anyToLL(y);
    }
    else if (op == 3)
    { // 除
        return anyToDouble(x) / anyToDouble(y);
    }
    else if (op == 4)
    { // 整除
        if (isFloat(x) || isFloat(y))
            return floorDiv(anyToDouble(x), anyToDouble(y));
        else
            return floorDiv(anyToLL(x), anyToLL(y));
    }
    else
    { // 模
        if (isFloat(x) || isFloat(y))
            return floorMod(anyToDouble(x), anyToDouble(y));
        else
            return floorMod(anyToLL(x), anyToLL(y));
    }
}

std::any getVariable(const std::string &name) // 一定确保 name 所对应的变量存在
{
    if (Local.empty() || Local.back().find(name) == Local.back().end())
    {
        return Global[name];
    }
    else
        return Local.back()[name];
}

void setVariable(const std::string &name, const std::any &val)
{
    if (Local.empty())
    {
        Global[name] = val;
    }
    else
    {
        if (Local.back().find(name) != Local.back().end())
        {
            Local.back()[name] = val;
        }
        else if (Global.find(name) != Global.end())
        {
            Global[name] = val;
        }
        else
        {
            Local.back()[name] = val;
        }
    }
}

std::any EvalVisitor::visitFile_input(Python3Parser::File_inputContext *ctx)
{
    auto stmts = ctx->stmt();
    int n = stmts.size();
    for (int i = 0; i < n; i++)
    {
        visit(ctx->stmt(i));
    }
    return std::any();
}

std::any EvalVisitor::visitFuncdef(Python3Parser::FuncdefContext *ctx)
{
    Function now;
    std::string name = ctx->NAME()->getText();
    now.suite = ctx->suite();
    now.m = std::any_cast<Para>(visit(ctx->parameters()));
    mp_Func[name] = now;
    return std::any();
}

std::any EvalVisitor::visitParameters(Python3Parser::ParametersContext *ctx)
{
    Para p;
    if (ctx->typedargslist())
        p = std::any_cast<Para>(visit(ctx->typedargslist()));
    return p;
}

std::any EvalVisitor::visitTypedargslist(Python3Parser::TypedargslistContext *ctx)
{
    Para now;
    auto tfpdefs = ctx->tfpdef();
    auto tests = ctx->test();
    int n1 = tfpdefs.size();
    int n2 = tests.size();
    int sep = n1 - n2; // 表示分界点
    for (int i = 0; i < n1; i++)
    {
        std::string name = std::any_cast<std::string>(visit(ctx->tfpdef(i)));
        now.names.push_back(name);
        if (i >= sep)
        {
            std::any default_value = visit(ctx->test(i - sep));
            now.defaults.push_back(default_value);
        }
        else
        {
            now.defaults.push_back(std::any());
        }
    }
    return now;
}

std::any EvalVisitor::visitTfpdef(Python3Parser::TfpdefContext *ctx)
{
    return ctx->NAME()->getText();
}

std::any EvalVisitor::visitStmt(Python3Parser::StmtContext *ctx)
{
    if (ctx->compound_stmt() != nullptr)
    {
        visit(ctx->compound_stmt());
    }
    else
    {
        visit(ctx->simple_stmt());
    }
    return std::any();
}

std::any EvalVisitor::visitCompound_stmt(Python3Parser::Compound_stmtContext *ctx)
{
    if (ctx->while_stmt())
        visit(ctx->while_stmt());
    else if (ctx->if_stmt())
        visit(ctx->if_stmt());
    else
        visit(ctx->funcdef());
    return std::any();
}

std::any EvalVisitor::visitIf_stmt(Python3Parser::If_stmtContext *ctx)
{
    auto tests = ctx->test();
    auto suites = ctx->suite();
    int n = tests.size();
    for (int i = 0; i < n; i++)
    {
        bool is_perform = toBool(visit(ctx->test(i)));
        if (is_perform)
        {
            visit(ctx->suite(i));
            return std::any();
        }
    }
    if (n < suites.size())
    {
        visit(ctx->suite(n));
    }
    return std::any();
}

std::any EvalVisitor::visitWhile_stmt(Python3Parser::While_stmtContext *ctx)
{
    while (true)
    {
        bool is_perform = toBool(visit(ctx->test()));
        if (is_perform)
        {
            try
            {
                visit(ctx->suite());
            }
            catch (const BreakException &)
            {
                break;
            }
            catch (const ContinueException &)
            {
                continue;
            }
        }
        else
            break;
    }
    return std::any();
}

std::any EvalVisitor::visitBreak_stmt(Python3Parser::Break_stmtContext *ctx)
{
    throw BreakException{};
}

std::any EvalVisitor::visitContinue_stmt(Python3Parser::Continue_stmtContext *ctx)
{
    throw ContinueException{};
}

std::any EvalVisitor::visitReturn_stmt(Python3Parser::Return_stmtContext *ctx)
{
    std::any value;
    if (ctx->testlist())
    {
        value = visit(ctx->testlist());
    }
    throw ReturnException{value};
}

std::any EvalVisitor::visitSimple_stmt(Python3Parser::Simple_stmtContext *ctx)
{
    return visit(ctx->small_stmt());
}

std::any EvalVisitor::visitSmall_stmt(Python3Parser::Small_stmtContext *ctx)
{
    if (ctx->expr_stmt() != nullptr)
    {
        visit(ctx->expr_stmt());
    }
    else
    {
        visit(ctx->flow_stmt());
    }
    return std::any();
}

std::any EvalVisitor::visitFlow_stmt(Python3Parser::Flow_stmtContext *ctx)
{
    if (ctx->break_stmt() != nullptr)
    {
        visit(ctx->break_stmt());
    }
    else if (ctx->continue_stmt() != nullptr)
    {
        visit(ctx->continue_stmt());
    }
    else
    {
        visit(ctx->return_stmt());
    }
    return std::any();
}

std::vector<std::string> EvalVisitor::targetNames(Python3Parser::TestlistContext *ctx)
{
    std::vector<std::string> name;
    auto testlist = ctx->test();
    int n = testlist.size();
    for (int i = 0; i < n; i++)
    {
        std::string s = (anyToString)(ctx->test(i)->getText());
        while (s.size() >= 2 &&
               s.front() == '(' &&
               s.back() == ')')
        {
            s = s.substr(1, s.size() - 2);
        }
        name.push_back(s);
    }
    return name;
}
std::any EvalVisitor::visitExpr_stmt(Python3Parser::Expr_stmtContext *ctx)
{
    auto lists = ctx->testlist();
    int n = lists.size();
    if (ctx->augassign() != nullptr)
    { // 若为增量赋值操作，只有一个运算符
        auto target = lists[0];
        auto names = targetNames(target);
        std::any single_old;
        std::string single_name;
        int op_type = std::any_cast<int>(visit(ctx->augassign()));
        std::vector<std::any> old_values;
        bool if_single = (target->test().size() == 1 && target->COMMA().empty());
        if (if_single)
        {
            single_name = anyToString(names[0]);
            single_old = getVariable(single_name);
        }
        else
        {
            for (int i = 0; i < names.size(); i++)
                old_values.push_back(getVariable(anyToString(names[i])));
        }
        std::any tmp = visit(lists[1]);
        if (if_single) // 表示单元素增量赋值
        {
            if (isVector(tmp))
            {
                auto vec = std::any_cast<std::vector<std::any>>(tmp);
                tmp = vec[0];
            }
            std::string name = anyToString(names[0]);
            std::any old = getVariable(name);
            setVariable(name, calc(single_old, op_type, tmp));
        }
        else
        {
            std::vector<std::any> Tuple = std::any_cast<std::vector<std::any>>(tmp);
            int n = Tuple.size();
            for (int i = 0; i < n; i++)
            {
                setVariable(anyToString(names[i]), calc(old_values[i], op_type, Tuple[i]));
            }
        }
    }
    else
    {
        std::any val = visit(lists[n - 1]);
        for (int i = n - 2; i >= 0; i--)
        {
            auto target = lists[i];
            auto names = targetNames(target);
            bool if_single = (target->test().size() == 1 && target->COMMA().empty());
            if (if_single)
            {
                std::any v = val;
                if (isVector(v))
                {
                    auto vec = std::any_cast<std::vector<std::any>>(v);
                    if (vec.size() == 1)
                        v = vec[0];
                }
                setVariable(anyToString(names[0]), v);
            }
            else
            {
                auto vec = std::any_cast<std::vector<std::any>>(val);
                for (size_t j = 0; j < names.size(); j++)
                    setVariable(anyToString(names[j]), vec[j]);
            }
        }
    }
    return std::any();
}

std::any EvalVisitor::visitAugassign(Python3Parser::AugassignContext *ctx)
{
    if (ctx->ADD_ASSIGN() != nullptr)
        return 0;
    else if (ctx->SUB_ASSIGN() != nullptr)
        return 1;
    else if (ctx->MULT_ASSIGN() != nullptr)
        return 2;
    else if (ctx->DIV_ASSIGN() != nullptr)
        return 3;
    else if (ctx->IDIV_ASSIGN() != nullptr)
        return 4;
    else
        return 5;
}
std::any EvalVisitor::visitTestlist(Python3Parser::TestlistContext *ctx)
{
    auto tests = ctx->test();
    std::vector<std::any> values;
    int n = tests.size();
    for (int i = 0; i < n; i++)
    {
        values.push_back(visit(ctx->test(i)));
    }
    if (values.size() == 1 && ctx->COMMA().empty())
        return values[0];
    return values;
}

std::any EvalVisitor::visitTest(Python3Parser::TestContext *ctx)
{
    return visit(ctx->or_test());
}

std::any EvalVisitor::visitOr_test(Python3Parser::Or_testContext *ctx)
{
    auto and_test = ctx->and_test();
    size_t size = and_test.size();
    if (ctx->OR().empty())
        return visit(ctx->and_test(0));
    bool ans = toBool(visit(ctx->and_test(0)));
    if (ans)
        return ans;
    for (int i = 1; i < size; i++)
    {
        bool is_now = toBool(visit(ctx->and_test(i)));
        ans |= is_now;
        if (ans)
            return ans;
    }
    return ans;
}

std::any EvalVisitor::visitAnd_test(Python3Parser::And_testContext *ctx)
{
    auto not_test = ctx->not_test();
    size_t size = not_test.size();
    if (ctx->AND().empty())
        return visit(ctx->not_test(0));
    bool ans = toBool(visit(ctx->not_test(0)));
    if (!ans)
        return ans;
    for (int i = 1; i < size; i++)
    {
        bool is_now = toBool(visit(ctx->not_test(i)));
        ans &= is_now;
        if (!ans)
            return ans;
    }
    return ans;
}

std::any EvalVisitor::visitNot_test(Python3Parser::Not_testContext *ctx)
{
    if (ctx->comparison() != nullptr)
        return visit(ctx->comparison());
    else
    {
        return !toBool(visit(ctx->not_test()));
    }
}

std::any EvalVisitor::visitComparison(Python3Parser::ComparisonContext *ctx)
{
    auto arith_expr = ctx->arith_expr();
    int n = arith_expr.size();
    std::any now = visit(ctx->arith_expr(0));
    for (int i = 1; i < n; i++)
    {
        int now_op = std::any_cast<int>(visit(ctx->comp_op(i - 1)));
        std::any tmp = visit(ctx->arith_expr(i));
        if (!compareValues(now, now_op, tmp))
            return false;
        now = tmp;
    }
    if (n == 1)
        return now;
    else
        return true;
} // 名为比较函数，实际不必须有比较运算符

std::any EvalVisitor::visitComp_op(Python3Parser::Comp_opContext *ctx)
{
    if (ctx->LESS_THAN() != nullptr)
        return 0;
    else if (ctx->GREATER_THAN() != nullptr)
        return 1;
    else if (ctx->EQUALS() != nullptr)
        return 2;
    else if (ctx->LT_EQ() != nullptr)
        return 3;
    else if (ctx->GT_EQ() != nullptr)
        return 4;
    else
        return 5;
}

std::any EvalVisitor::visitArith_expr(Python3Parser::Arith_exprContext *ctx)
{
    auto term = ctx->term();
    size_t size = term.size();
    std::any ans = visit(ctx->term(0));
    for (size_t i = 1; i < size; i++)
    {
        std::any tmp = visit(ctx->term(i));
        int is_add = std::any_cast<int>(visit(ctx->addorsub_op(i - 1)));
        ans = calc(ans, is_add, tmp);
    }
    return ans;
}

std::any EvalVisitor::visitAddorsub_op(Python3Parser::Addorsub_opContext *ctx)
{
    if (ctx->ADD() != nullptr)
        return 0;
    else
        return 1;
}

std::any EvalVisitor::visitTerm(Python3Parser::TermContext *ctx)
{
    auto factor = ctx->factor();
    size_t size = factor.size();
    std::any ans = visit(ctx->factor(0));
    for (size_t i = 1; i < size; i++)
    {
        std::any tmp = visit(ctx->factor(i));
        int op = std::any_cast<int>(visit(ctx->muldivmod_op(i - 1)));
        ans = calc(ans, op, tmp);
    }
    return ans;
}

std::any EvalVisitor::visitMuldivmod_op(Python3Parser::Muldivmod_opContext *ctx)
{
    if (ctx->STAR() != nullptr)
        return 2;
    else if (ctx->DIV() != nullptr)
        return 3;
    else if (ctx->IDIV() != nullptr)
        return 4;
    else
        return 5;
}

std::any EvalVisitor::visitFactor(Python3Parser::FactorContext *ctx)
{
    if (ctx->atom_expr() != nullptr)
        return visit(ctx->atom_expr());
    std::any value = visit(ctx->factor());
    if (ctx->ADD() != nullptr)
        return value;
    else
    {
        if (isFloat(value))
            return -anyToDouble(value);
        return -anyToLL(value); // 不会对 string 进行操作
    }
}

static void printValue(const std::any &v)
{
    if (!v.has_value())
    {
        std::printf("None");
    }
    else if (const bool *p = std::any_cast<bool>(&v))
    {
        std::printf("%s", *p ? "True" : "False");
    }
    else if (const LL *p = std::any_cast<LL>(&v))
    {
        p->print();
    }
    else if (const double *p = std::any_cast<double>(&v))
    {
        std::printf("%.6f", *p);
    }
    else
    {
        std::string s = std::any_cast<std::string>(v);
        printf("%s", s.c_str());
    }
}

std::any EvalVisitor::visitAtom(Python3Parser::AtomContext *ctx)
{
    if (ctx->NAME() != nullptr)
    {
        return getVariable(ctx->NAME()->getText());
    }
    else if (ctx->NUMBER() != nullptr)
    {
        std::string s = ctx->NUMBER()->getText();
        if (s.find('.') != std::string::npos)
            return std::stod(s); // float
        return LL(s);
    }
    else if (ctx->NONE() != nullptr)
    {
        return std::any();
    }
    else if (ctx->TRUE() != nullptr)
    {
        return true;
    }
    else if (ctx->FALSE() != nullptr)
    {
        return false;
    }
    else if (ctx->format_string() != nullptr)
    {
        return visit(ctx->format_string());
    }
    else if (ctx->test() != nullptr)
    {
        return visit(ctx->test());
    }
    else
    {
        std::string ans;
        auto strings = ctx->STRING();
        int n = strings.size();
        for (int i = 0; i < n; i++)
        {
            ans += transfer_string(ctx->STRING(i)->getText());
        }
        return ans;
    }
}

static std::string transfer_format_string(const std::string &s)
{
    std::string result;
    int n = s.size();
    int i = 0;
    while (i < n)
    {
        if (s[i] == '{' && i + 1 < n && s[i + 1] == '{')
        {
            result.push_back('{');
            i += 2;
            continue;
        }
        if (s[i] == '}' && i + 1 < n && s[i + 1] == '}')
        {
            result.push_back('}');
            i += 2;
            continue;
        }
        if (s[i] != '\\' || i + 1 >= n)
        {
            result.push_back(s[i]);
            i++;
            continue;
        }
        char c = s[++i];
        if (c == 'n')
            result += '\n';
        else if (c == 't')
            result += '\t';
        else if (c == 'r')
            result += '\r';
        else if (c == '\\')
            result += '\\';
        else if (c == '\'')
            result += '\'';
        else if (c == '"')
            result += '"';
        else
            result += c;
        i++;
    }
    return result;
}

static std::string valueToString(const std::any &x)
{
    if (isString(x))
        return anyToString(x);
    else if (const bool *p = std::any_cast<bool>(&x))
    {
        if (*p)
            return "True";
        else
            return "False";
    }
    else if (const LL *p = std::any_cast<LL>(&x))
    {
        std::ostringstream oss;
        oss << *p;
        return oss.str();
    }
    else if (const double *p = std::any_cast<double>(&x))
    {
        return std::to_string(*p);
    }
    else
    {
        return "None";
    }
}

std::any EvalVisitor::visitFormat_string(Python3Parser::Format_stringContext *ctx)
{
    int n = ctx->children.size();
    std::string ans;
    for (int i = 0; i < n; i++)
    {
        auto *child = ctx->children[i];
        auto *now = dynamic_cast<antlr4::tree::TerminalNode *>(child);
        if (now != nullptr)
        {
            if (now->getSymbol()->getType() == Python3Parser::FORMAT_STRING_LITERAL)
            {
                ans += transfer_format_string(now->getText());
            }
        }
        else
        {
            auto tslts = dynamic_cast<Python3Parser::TestlistContext *>(child);
            if (tslts != nullptr)
            {
                std::any value = visit(tslts);
                ans += valueToString(value);
            }
        }
    }
    return ans;
}

LL builtinint(const std::any &x)
{
    if (const bool *p = std::any_cast<bool>(&x))
    {
        if (*p)
            return 1;
        else
            return 0;
    }
    else if (const LL *p = std::any_cast<LL>(&x))
    {
        return *p;
    }
    else if (const double *p = std::any_cast<double>(&x))
    {
        return (LL)*p;
    }
    else if (const std::string *p = std::any_cast<std::string>(&x))
        return LL(*p); // 调用构造函数
    return 0;
}

double builtindouble(const std::any &x)
{
    if (const bool *p = std::any_cast<bool>(&x))
    {
        if (*p)
            return 1.0;
        else
            return 0.0;
    }
    else if (const LL *p = std::any_cast<LL>(&x))
    {
        std::ostringstream oss;
        oss << *p;
        return std::stod(oss.str());
    }
    else if (const double *p = std::any_cast<double>(&x))
    {
        return *p;
    }
    else if (const std::string *p = std::any_cast<std::string>(&x))
    {
        return std::stod(*p);
    }
    return 0;
}

std::string builtinstr(const std::any &x)
{
    return valueToString(x);
}

std::any EvalVisitor::visitAtom_expr(Python3Parser::Atom_exprContext *ctx)
{
    if (ctx->trailer() == nullptr)
        return visit(ctx->atom());
    else
    { // 此部分涉及函数
        std::string name = ctx->atom()->NAME()->getText();
        std::vector<CallArg> args = std::any_cast<std::vector<CallArg>>(visit(ctx->trailer()));
        if (name == "print")
        {
            for (int i = 0; i < args.size(); i++)
            {
                if (i > 0)
                    std::printf(" ");
                printValue(args[i].value);
            }
            std::printf("\n");
            return std::any();
        }
        else if (name == "int")
        {
            return builtinint(args[0].value);
        }
        else if (name == "str")
        {
            return builtinstr(args[0].value);
        }
        else if (name == "float")
        {
            return builtindouble(args[0].value);
        }
        else if (name == "bool")
        {
            return toBool(args[0].value);
        }
        else
        {
            auto it = mp_Func.find(name);
            const Function &fn = it->second;
            std::unordered_map<std::string, std::any> local;
            local.reserve(fn.m.names.size());
            std::vector<bool> if_bound(fn.m.names.size(), false);
            int n = args.size();
            int now_pos = 0;
            for (int i = 0; i < n; i++)
            {
                if (!args[i].give)
                {
                    local[fn.m.names[now_pos]] = args[i].value;
                    if_bound[now_pos] = 1;
                    now_pos++;
                }
                else
                {
                    for (int j = 0; j < fn.m.names.size(); j++)
                    {
                        if (fn.m.names[j] == args[i].name)
                        {
                            local[fn.m.names[j]] = args[i].value;
                            if_bound[j] = 1;
                            break;
                        }
                    }
                }
            }
            for (int i = 0; i < fn.m.names.size(); i++)
            {
                if (!if_bound[i])
                {
                    local[fn.m.names[i]] = fn.m.defaults[i];
                }
            }
            Local.emplace_back(std::move(local));
            std::any result;
            try
            {
                visit(fn.suite);
            }
            catch (ReturnException &ret)
            {
                result = ret.value;
            }
            Local.pop_back();
            return result;
        }
    }
}

std::any EvalVisitor::visitTrailer(Python3Parser::TrailerContext *ctx)
{
    if (ctx->arglist())
    {
        return visit(ctx->arglist());
    }
    else
        return std::vector<CallArg>{};
}

std::any EvalVisitor::visitArglist(Python3Parser::ArglistContext *ctx) // 放心传参
{
    std::vector<CallArg> now;
    auto arguments = ctx->argument();
    int n = arguments.size();
    for (int i = 0; i < n; i++)
    {
        now.push_back(std::any_cast<CallArg>(visit(ctx->argument(i))));
    }
    return now;
}

std::any EvalVisitor::visitArgument(Python3Parser::ArgumentContext *ctx)
{
    CallArg now;
    if (ctx->ASSIGN())
    {
        now.give = 1;
        now.name = ctx->test(0)->getText();
        now.value = visit(ctx->test(1));
    }
    else
    {
        now.give = 0;
        now.value = visit(ctx->test(0));
    }
    return now;
}