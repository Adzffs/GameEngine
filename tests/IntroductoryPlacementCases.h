#pragma once

#include "TestSupport.h"
#include "../src/Tutorial/IntroductoryMosslingPlacement.h"

inline void TestIntroductoryPlacementBoundaries(TestContext &test)
{
    using namespace IntroductoryMosslingPlacement;
    const Tile owner{1, 1}, anchor{5, 1};
    // A U-shaped corridor: the only route to (5,3) takes 12 steps;
    // the geometrically closer (5,2) takes 13. No diagonal shortcuts.
    const auto corridor = [](Tile t) {
        const auto [x, y] = t;
        return ((x == 1 || x == 5) && y >= 1 && y <= 6) ||
            (y == 6 && x >= 1 && x <= 5);
    };
    const auto only = [](Tile wanted) { return [wanted](Tile t) { return t == wanted; }; };
    test.Expect(Find(owner, anchor, corridor, only({5, 3})) == Tile{5, 3},
        "Placement accepts a reachable tile at the exact search budget");
    test.Expect(!Find(owner, anchor, corridor, only({5, 2})),
        "Placement rejects a tile requiring one step beyond the budget");
    test.Expect(Find(owner, anchor, corridor, only({5, 4})) == Tile{5, 4},
        "Placement includes the exact anchor radius");
    test.Expect(!Find(owner, anchor, corridor, only({5, 5})),
        "Placement rejects a reachable tile just outside the anchor radius");
    const auto open = [](Tile t) { return t.first >= 0 && t.second >= 0; };
    test.Expect(Find({1, 1}, {7, 1}, open, only({4, 1})) == Tile{4, 1},
        "Placement activates at the exact activation radius");
    test.Expect(!Find({1, 1}, {8, 1}, open, only({5, 1})),
        "Placement does not activate beyond the radius");
    test.Expect(!Find({3, 3}, {4, 3}, open, only({3, 3})), "Never place on owner");
    test.Expect(!Find({3, 3}, {4, 3}, open, only({4, 3})), "Never place on anchor");
    test.Expect(!Find({3, 3}, {4, 3}, open, only({3, 2})), "Never place on adjacent tile");
    test.Expect(Find({3, 3}, {3, 3}, open, only({3, 1})) == Tile{3, 1},
        "A walkable intermediate tile need not be available for placement");
    const int hi = std::numeric_limits<int>::max();
    bool invalidCoordinate = false;
    const auto checked = [&](Tile t) {
        if (t.first < 0 || t.second < 0) invalidCoordinate = true;
        return open(t);
    };
    test.Expect(Find({hi, hi}, {hi, hi}, checked, only({hi, hi - 2})) == Tile{hi, hi - 2},
        "Placement near maximum coordinates does not wrap");
    test.Expect(Find({0, 0}, {0, 0}, checked, only({0, 2})) == Tile{0, 2},
        "Placement at origin does not wrap");
    test.Expect(!invalidCoordinate, "Search never calls walkability on a wrapped coordinate");
}
