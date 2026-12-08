#include "Gd22RingTouchDispatch.h"

#include <cassert>
#include <vector>

int main() {
    using namespace falkana::gameplay;
    {
        Gd22RingTouchState ring{};
        std::vector<int> order;
        Gd22RingTouchCallbacks cb{
            [&]{ order.push_back(1); },
            [&](int a,int b,int c){ assert(a==7 && b==0 && c==0); order.push_back(2); },
            [&]{ order.push_back(3); },
            [&](int argument){ assert(argument == 42); order.push_back(4); },
            []{ return false; },
            [&](bool value){ assert(!value); order.push_back(6); }
        };
        assert(gd22PlayerTouchedRing(ring, 42, cb));
        assert((order == std::vector<int>{1,2,3,4,6}));
    }
    {
        Gd22RingTouchState ring{true, false};
        std::vector<int> order;
        Gd22RingTouchCallbacks cb{
            [&]{ order.push_back(1); },
            [&](int,int,int){ order.push_back(2); },
            [&]{ order.push_back(3); },
            [&](int argument){ assert(argument == 42); order.push_back(4); },
            []{ return true; },
            [&](bool value){ assert(!value); order.push_back(6); }
        };
        assert(!gd22PlayerTouchedRing(ring, 42, cb));
        assert((order == std::vector<int>{3,4}));
    }
    {
        Gd22RingTouchState ring{true, true};
        std::vector<int> order;
        Gd22RingTouchCallbacks cb{
            [&]{ order.push_back(1); },
            [&](int,int,int){ order.push_back(2); },
            [&]{ order.push_back(3); },
            [&](int argument){ assert(argument == 42); order.push_back(4); },
            []{ return false; },
            [&](bool value){ assert(!value); order.push_back(6); }
        };
        assert(!gd22PlayerTouchedRing(ring, 42, cb));
        assert((order == std::vector<int>{3,4}));
    }
    {
        Gd22RingTouchState ring{};
        Gd22RingTouchCallbacks cb{};
        assert(!gd22PlayerTouchedRing(ring, 42, cb));
    }
    return 0;
}
