#include "int2048.h"
#include <algorithm>
#include <complex>
#define LL long long
namespace sjtu
{
    typedef std::complex<double> Complex;
    const double PI = acos(-1.0);
    const int BASE = 1e4;
    const int WIDTH = 4;
    int2048::int2048()
    {
        digit.push_back(0);
        pty = 1;
    }
    int2048::int2048(long long x)
    {
        pty = 1;
        __int128 X = x;
        if (X < 0)
        {
            pty = -1;
            X = -X; // 注意long long 负最大部分其实不成立
        }
        else if (X == 0)
            digit.push_back(0);
        while (X)
        {
            int dig = X % BASE;
            digit.push_back(dig);
            X /= BASE;
        }
        std::reverse(digit.begin(), digit.end());
    }

    int2048::int2048(const std::string &s)
    {
        digit.clear();
        pty = 1;

        int n = s.size();
        int i = 0;
        if (s[i] == '+' || s[i] == '-')
        {
            if (s[i] == '-')
                pty = -1;
            ++i;
        }
        while (i + 1 < n && s[i] == '0')
            ++i;

        for (int end = n; end > i; end -= WIDTH)
        {
            int begin = end - WIDTH;
            if (begin < i)
                begin = i;

            int v = 0;
            for (int j = begin; j < end; ++j)
                v = v * 10 + (s[j] - '0');
            digit.push_back(v);
        }

        std::reverse(digit.begin(), digit.end());

        if (digit.empty())
            digit.push_back(0);
        if (!digit[0])
            pty = 1;
    }
    int2048::int2048(const int2048 &x)
    {
        pty = x.pty;
        digit = no_pre_zero(x.digit);
    }

    void int2048::read(const std::string &s)
    {
        *this = int2048(s);
    }

    void int2048::print() const
    {
        if (digit.empty())
            printf("0");
        else if (pty == -1 && digit[0])
            printf("-");
        int len = digit.size();
        printf("%d", digit[0]);
        for (int i = 1; i < len; i++)
        {
            printf("%04d", digit[i]);
        }
    }
    int2048 add(int2048 x, const int2048 &y)
    {
        return x += y;
    }
    int2048 minus(int2048 x, const int2048 &y)
    {
        return x -= y;
    }
    int2048 &int2048::add(const int2048 &x)
    {
        return *this += x;
    }
    int2048 &int2048::minus(const int2048 &x)
    {
        return *this -= x;
    }
    int cmp(const std::vector<int> &x, const std::vector<int> &y)
    {
        int sx = x.size(), sy = y.size();
        if (sx > sy)
            return 1;
        else if (sx < sy)
            return -1;
        else
        {
            for (int i = 0; i < sx; i++)
            {
                if (x[i] > y[i])
                    return 1;
                if (x[i] < y[i])
                    return -1;
            }
            return 0;
        }
    }
    std::vector<int> no_pre_zero(const std::vector<int> &x)
    {
        std::vector<int> c(x.rbegin(), x.rend());
        while (c.size() > 1 && c.back() == 0)
            c.pop_back();
        return std::vector<int>(c.rbegin(), c.rend());
    }
    int2048 &int2048::operator=(const int2048 &x)
    {
        pty = x.pty;
        digit = x.digit;
        return *this;
    }
    int2048 int2048::operator+() const
    {
        return *this;
    }
    int2048 int2048::operator-() const
    {
        int2048 x = *this;
        if (x.digit[0])
        {
            x.pty = -x.pty;
        }
        return x;
    }
    int2048 operator+(int2048 x, const int2048 &y)
    {
        return x += y;
    }
    int2048 &int2048::operator+=(const int2048 &x)
    {
        if (pty == x.pty)
            digit = add_abs(digit, x.digit);
        else
        {
            if (pty == 1 && x.pty == -1)
            {
                if (cmp(digit, x.digit) >= 0)
                    digit = sub_abs(digit, x.digit);
                else
                {
                    pty = -1;
                    digit = sub_abs(x.digit, digit);
                }
            }
            else
            {
                if (cmp(digit, x.digit) >= 0)
                    digit = sub_abs(digit, x.digit);
                else
                {
                    pty = 1;
                    digit = sub_abs(x.digit, digit);
                }
            }
        }
        if (digit.size() == 1 && digit[0] == 0)
            pty = 1;
        return *this;
    }
    int2048 operator-(int2048 x, const int2048 &y)
    {
        return x -= y;
    }
    int2048 &int2048::operator-=(const int2048 &x)
    {
        return *this += (-x);
    }
    std::vector<int> add_abs(const std::vector<int> &a, const std::vector<int> &b)
    {
        std::vector<int> A(a.rbegin(), a.rend());
        std::vector<int> B(b.rbegin(), b.rend());
        int sza = a.size(), szb = b.size();
        int S = std::max(sza, szb);
        std::vector<int> C(S + 1, 0);
        for (int i = 0; i < S; i++)
        {
            int diga, digb;
            if (i >= sza)
                diga = 0;
            else
                diga = A[i];
            if (i >= szb)
                digb = 0;
            else
                digb = B[i];
            C[i] = diga + digb;
        }
        int carry = 0;
        for (int i = 0; i < C.size(); i++)
        {
            C[i] += carry;
            carry = C[i] / BASE;
            C[i] -= carry * BASE;
        }
        while (C.size() > 1 && C.back() == 0)
            C.pop_back();
        return std::vector<int>(C.rbegin(), C.rend());
    }
    std::vector<int> sub_abs(const std::vector<int> &a, const std::vector<int> &b)
    {
        std::vector<int> r(a.size());
        int borrow = 0;
        int off = a.size() - b.size();
        for (int i = a.size() - 1; i >= 0; --i)
        {
            int bd = (i - off >= 0) ? b[i - off] : 0;
            int cur = a[i] - bd - borrow;
            if (cur < 0)
            {
                cur += BASE;
                borrow = 1;
            }
            else
                borrow = 0;
            r[i] = cur;
        }
        return no_pre_zero(r);
    }
    std::vector<int> mul_small_abs(const std::vector<int> &a, int k)
    {
        std::vector<int> A(a.rbegin(), a.rend());
        int carry = 0;
        for (size_t i = 0; i < A.size(); i++)
        {
            A[i] = A[i] * k + carry;
            carry = A[i] / BASE;
            A[i] -= carry * BASE;
        }
        if (carry)
            A.push_back(carry);
        return no_pre_zero(std::vector<int>(A.rbegin(), A.rend()));
    }
    std::vector<int> div_abs(const std::vector<int> &a, const std::vector<int> &b, bool is_negative)
    {
        std::vector<int> r(1, 0);
        std::vector<int> q(a.size(), 0);
        for (int i = 0; i < a.size(); i++)
        {
            r.push_back(a[i]);
            r = no_pre_zero(r);
            int L = 0, R = 1e4;
            if (cmp(r, b) < 0)
                continue;
            while (R - L > 1)
            {
                int mid = (R + L) / 2;
                if (cmp(r, mul_small_abs(b, mid)) < 0)
                    R = mid;
                else
                    L = mid;
            }
            r = sub_abs(r, mul_small_abs(b, L));
            q[i] = L;
        }
        r = no_pre_zero(r);
        if (is_negative && r[0])
            q = add_abs(q, std::vector<int>(1, 1));
        return no_pre_zero(q);
    }
    std::vector<Complex> FFT(std::vector<Complex> &a, bool is_inverse)
    {
        int N = a.size();
        if (N == 1)
            return a;
        std::vector<Complex> a_even(N / 2), a_odd(N / 2);
        for (int i = 0; i < N / 2; i++)
        {
            a_even[i] = a[i * 2];
            a_odd[i] = a[i * 2 + 1];
        }
        std::vector<Complex> F_even = FFT(a_even, is_inverse);
        std::vector<Complex> F_odd = FFT(a_odd, is_inverse);
        std::vector<Complex> result(N), w(N / 2);
        double angle = 2.0 * PI / N * (is_inverse ? 1.0 : -1.0);
        Complex w_n(cos(angle), sin(angle));
        for (int i = 0; i < N / 2; i++)
        {
            w[i] = std::polar(1.0, i * angle);
        }
        for (int i = 0; i < N / 2; i++)
        {
            result[i] = F_even[i] + w[i] * F_odd[i];
            result[i + N / 2] = F_even[i] - w[i] * F_odd[i];
        }
        return result;
    }
    std::vector<int> mul_abs(const std::vector<int> &a, const std::vector<int> &b) // 从高位到低位排序
    {
        if (!a[0] || !b[0])
        {
            return std::vector<int>(1, 0);
        }
        std::vector<int> _a = no_pre_zero(a);
        std::vector<int> _b = no_pre_zero(b);

        std::reverse(_a.begin(), _a.end());
        std::reverse(_b.begin(), _b.end());
        int N = 1;
        while (N < _a.size() + _b.size())
            N <<= 1;
        std::vector<Complex> A(N), B(N), C(N);
        for (size_t i = 0; i < _a.size(); i++)
            A[i] = Complex(_a[i], 0);
        for (size_t i = 0; i < _b.size(); i++)
            B[i] = Complex(_b[i], 0);
        A = FFT(A, false);
        B = FFT(B, false);
        for (size_t i = 0; i < N; i++)
            C[i] = A[i] * B[i];
        C = FFT(C, true);
        for (int i = 0; i < N; i++)
        {
            C[i] /= N;
        }
        std::vector<LL> R(N);
        int k = _a.size() + _b.size();
        for (int i = 0; i < k; i++)
        {
            R[i] = round(real(C[i]));
        }
        LL carry = 0;
        for (int i = 0; i < N; i++)
        {
            R[i] += carry;
            carry = R[i] / BASE;
            R[i] -= carry * BASE;
        }
        while (carry)
        {
            R.push_back(carry % BASE);
            carry /= BASE;
        }
        return no_pre_zero(std::vector<int>(R.rbegin(), R.rend()));
    }
    int2048 operator*(int2048 a, const int2048 &x)
    {
        return a *= x;
    }
    int2048 &int2048::operator*=(const int2048 &x)
    {

        if (!digit[0] || !x.digit[0])
        {
            pty = 1;
            digit.clear();
            digit.push_back(0);
            return *this;
        }
        pty = pty * x.pty;
        digit = mul_abs(digit, x.digit);
        if (digit.size() == 1 && digit[0] == 0)
            pty = 1;
        return *this;
    }
    int2048 operator/(int2048 a, const int2048 &x)
    {
        return a /= x;
    }
    int2048 &int2048::operator/=(const int2048 &x)
    {
        pty = pty * x.pty;
        if (digit.size() == 1 && digit[0] == 0)
            pty = 1;
        digit = div_abs(digit, x.digit, (pty < 0));
        return *this;
    }
    int2048 operator%(int2048 a, const int2048 &x)
    {
        return a %= x;
    }
    int2048 &int2048::operator%=(const int2048 &x)
    {
        return *this = *this - (*this / x) * x;
    }
    bool operator!=(const int2048 &a, const int2048 &b)
    {
        if (a.pty == b.pty && cmp(a.digit, b.digit) == 0)
            return 0;
        else
            return 1;
    }
    bool operator==(const int2048 &a, const int2048 &b)
    {
        if (a.pty == b.pty && cmp(a.digit, b.digit) == 0)
            return 1;
        else
            return 0;
    }
    bool operator<=(const int2048 &a, const int2048 &b)
    {
        if (a.pty == -1 && b.pty == 1)
            return 1;
        else if (a.pty == 1 && b.pty == 1)
        {
            if (cmp(a.digit, b.digit) <= 0)
                return 1;
            else
                return 0;
        }
        else if (a.pty == -1 && b.pty == -1)
        {
            if (cmp(a.digit, b.digit) >= 0)
                return 1;
            else
                return 0;
        }
        else
            return 0;
    }
    bool operator>(const int2048 &a, const int2048 &b)
    {
        if (a.pty == -1 && b.pty == 1)
            return 0;
        else if (a.pty == 1 && b.pty == 1)
        {
            if (cmp(a.digit, b.digit) <= 0)
                return 0;
            else
                return 1;
        }
        else if (a.pty == -1 && b.pty == -1)
        {
            if (cmp(a.digit, b.digit) >= 0)
                return 0;
            else
                return 1;
        }
        else
            return 1;
    }
    bool operator<(const int2048 &a, const int2048 &b)
    {
        if (a.pty == -1 && b.pty == 1)
            return 1;
        else if (a.pty == 1 && b.pty == 1)
        {
            if (cmp(a.digit, b.digit) < 0)
                return 1;
            else
                return 0;
        }
        else if (a.pty == -1 && b.pty == -1)
        {
            if (cmp(a.digit, b.digit) > 0)
                return 1;
            else
                return 0;
        }
        else
            return 0;
    }
    bool operator>=(const int2048 &a, const int2048 &b)
    {
        if (a.pty == -1 && b.pty == 1)
            return 0;
        else if (a.pty == 1 && b.pty == 1)
        {
            if (cmp(a.digit, b.digit) < 0)
                return 0;
            else
                return 1;
        }
        else if (a.pty == -1 && b.pty == -1)
        {
            if (cmp(a.digit, b.digit) > 0)
                return 0;
            else
                return 1;
        }
        else
            return 1;
    }

    std::istream &operator>>(std::istream &ins, int2048 &x)
    {
        std::string s;
        if (ins >> s)
        {
            x.read(s);
        }
        return ins;
    }
    std::ostream &operator<<(std::ostream &outs, const int2048 &x)
    {
        if (x.digit.empty() || !x.digit[0])
        {
            outs.put('0');
            return outs;
        }

        std::string s;
        if (x.pty == -1)
            s.push_back('-');

        char buf[16];
        std::snprintf(buf, sizeof(buf), "%d", x.digit[0]);
        s += buf;

        for (std::size_t i = 1; i < x.digit.size(); ++i)
        {
            std::snprintf(buf, sizeof(buf), "%04d", x.digit[i]);
            s += buf;
        }

        outs.write(s.data(), static_cast<std::streamsize>(s.size()));
        return outs;
    }
} // namespace sjtu
