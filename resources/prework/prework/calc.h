// 你需要提交这份代码
#pragma once
#include "visitor.h"
#define LL long long
struct calculator : visitor
{
    /// TODO: 完成所有需求
    std::any visit_num(num_node *ctx) { return ctx->number; }
    std::any visit_add(add_node *ctx)
    {
        std::any x = visit(ctx->lnode);
        std::any y = visit(ctx->rnode);
        LL *ptrx = std::any_cast<LL>(&x);
        LL *ptry = std::any_cast<LL>(&y);
        if (ptrx != nullptr && ptry != nullptr)
        { // 两个都是 LL
            LL valx = std::any_cast<LL>(x);
            LL valy = std::any_cast<LL>(y);
            return valx + valy;
        }
        else if (ptrx == nullptr && ptry == nullptr)
        {
            double Valx = std::any_cast<double>(x);
            double Valy = std::any_cast<double>(y);
            return Valx + Valy;
        }
        else if (ptrx != nullptr && ptry == nullptr)
        {
            LL vx = std::any_cast<LL>(x);
            double vy = std::any_cast<double>(y);
            return static_cast<double>(vx) + vy;
        }
        else
        {
            double Vx = std::any_cast<double>(x);
            LL Vy = std::any_cast<LL>(y);
            return Vx + static_cast<double>(Vy);
        }
    }
    std::any visit_sub(sub_node *ctx)
    {
        std::any x = visit(ctx->lnode);
        std::any y = visit(ctx->rnode);
        LL *ptrx = std::any_cast<LL>(&x);
        LL *ptry = std::any_cast<LL>(&y);
        if (ptrx != nullptr && ptry != nullptr)
        { // 两个都是 LL
            LL valx = std::any_cast<LL>(x);
            LL valy = std::any_cast<LL>(y);
            return valx - valy;
        }
        else if (ptrx == nullptr && ptry == nullptr)
        {
            double Valx = std::any_cast<double>(x);
            double Valy = std::any_cast<double>(y);
            return Valx - Valy;
        }
        else if (ptrx != nullptr && ptry == nullptr)
        {
            LL vx = std::any_cast<LL>(x);
            double vy = std::any_cast<double>(y);
            return static_cast<double>(vx) - vy;
        }
        else
        {
            double Vx = std::any_cast<double>(x);
            LL Vy = std::any_cast<LL>(y);
            return Vx - static_cast<double>(Vy);
        }
    }
    std::any visit_mul(mul_node *ctx)
    {
        std::any x = visit(ctx->lnode);
        std::any y = visit(ctx->rnode);
        LL *ptrx = std::any_cast<LL>(&x);
        LL *ptry = std::any_cast<LL>(&y);
        if (ptrx != nullptr && ptry != nullptr)
        { // 两个都是 LL
            LL valx = std::any_cast<LL>(x);
            LL valy = std::any_cast<LL>(y);
            return valx * valy;
        }
        else if (ptrx == nullptr && ptry == nullptr)
        {
            double Valx = std::any_cast<double>(x);
            double Valy = std::any_cast<double>(y);
            return Valx * Valy;
        }
        else if (ptrx != nullptr && ptry == nullptr)
        {
            LL vx = std::any_cast<LL>(x);
            double vy = std::any_cast<double>(y);
            return static_cast<double>(vx) * vy;
        }
        else
        {
            double Vx = std::any_cast<double>(x);
            LL Vy = std::any_cast<LL>(y);
            return Vx * static_cast<double>(Vy);
        }
    }
    std::any visit_div(div_node *ctx)
    {
        std::any x = visit(ctx->lnode);
        std::any y = visit(ctx->rnode);
        LL *ptrx = std::any_cast<LL>(&x);
        LL *ptry = std::any_cast<LL>(&y);
        if (ptrx != nullptr && ptry != nullptr)
        { // 两个都是 LL
            LL valx = std::any_cast<LL>(x);
            LL valy = std::any_cast<LL>(y);
            return valx / valy;
        }
        else if (ptrx == nullptr && ptry == nullptr)
        {
            double Valx = std::any_cast<double>(x);
            double Valy = std::any_cast<double>(y);
            return Valx / Valy;
        }
        else if (ptrx != nullptr && ptry == nullptr)
        {
            LL vx = std::any_cast<LL>(x);
            double vy = std::any_cast<double>(y);
            return static_cast<double>(vx) / vy;
        }
        else
        {
            double Vx = std::any_cast<double>(x);
            LL Vy = std::any_cast<LL>(y);
            return Vx / static_cast<double>(Vy);
        }
    }
    ~calculator() override = default;
};
