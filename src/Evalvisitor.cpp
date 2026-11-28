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
            LL tim = anyToLL(y);
            std::string tmp;
            for (LL i = 1; i <= tim; i = i + 1)
            {
                tmp += anyToString(x);
            }
            return tmp;
        }
        else if (isString(y))
        {
            LL tim = anyToLL(x);
            std::string tmp;
            for (LL i = 1; i <= tim; i = i + 1)
            {
                tmp += anyToString(y);
            }
            return tmp;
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

std::any getVariable(const std::string &name)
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

std::vector<std::string> EvalVisitor::targetNames(Python3Parser::TestlistContext *ctx)
{
    std::vector<std::string> name;
    auto testlist = ctx->test();
    int n = testlist.size();
    for (int i = 0; i < n; i++)
    {
        name.push_back((anyToString)(ctx->test(i)->getText()));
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
        int op_type = std::any_cast<int>(visit(ctx->augassign()));
        bool if_single = (target->test().size() == 1 && target->COMMA().empty());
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
            setVariable(name, calc(old, op_type, tmp));
        }
        else
        {
            std::vector<std::any> Tuple = std::any_cast<std::vector<std::any>>(tmp);
            int n = Tuple.size();
            std::vector<std::any> st;
            for (int i = 0; i < n; i++)
            {
                st.push_back(getVariable(anyToString(names[i])));
            }
            for (int i = 0; i < n; i++)
            {
                setVariable(anyToString(names[i]), calc(st[i], op_type, Tuple[i]));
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

static bool toBool(const std::any &v)
{
    if (const bool *p = std::any_cast<bool>(&v))
        return *p;
    if (const LL *p = std::any_cast<LL>(&v))
        return *p != LL(0);
    if (const double *p = std::any_cast<double>(&v))
        return *p != 0.0;
    return false;
} // 只有 bool LL double 才可以转换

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
        std::cout << *p;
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

std::any EvalVisitor::visitAtom_expr(Python3Parser::Atom_exprContext *ctx)
{
    if (ctx->trailer() == nullptr)
        return visit(ctx->atom());
    else
    { // 此部分涉及函数
        std::string name = ctx->atom()->NAME()->getText();
        if (name == "print")
        {
            std::vector<std::any> arguments;
            auto ans = ctx->trailer()->arglist()->argument();
            int n = ans.size();
            for (int i = 0; i < n; i++)
            {
                auto tmp = ctx->trailer()->arglist()->argument(i);
                arguments.push_back(visit(tmp->test(0)));
            }
            for (int i = 0; i < n; i++)
            {
                if (i > 0)
                    printf(" ");
                printValue(arguments[i]);
            }
            printf("\n");
        }
        return std::any();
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

std::any EvalVisitor::visitFormat_string(Python3Parser::Format_stringContext *ctx)
{
    return std::any();
}
