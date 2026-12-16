#pragma once

namespace preview
{
struct Location
{
    int x,y;
    float yaw, pitch, distance;
    const char *name;
};

inline constexpr Location locations[]{
    {33,30,-29,22,12.2f,"RIVER CROSSING  /  BANK"},
    {50,30,-62,31,13,"RIVER CROSSING  /  BRIDGE"},
    {14,28,21,26,12,"VILLAGE HALL"},
    {69,51,26,24,12.5f,"WORKSHOP"},
    {87,61,-35,37,12,"QUARRY"},
    {5,28,58,32,10,"WEST ROAD"},
    {29,52,26,25,8,"WOODLANDS"},
    {84,84,-31,26,6,"ASHFANG"},
    {33,23,18,38,6.8f,"BANK INTERIOR"}
};
}
