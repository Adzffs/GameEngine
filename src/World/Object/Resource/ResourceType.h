#pragma once

enum class ResourceType
{
    NORMAL_TREE,
    OAK_TREE,
    WILLOW_TREE,

    COPPER_ROCK,
    TIN_ROCK,
    IRON_ROCK,
    COAL_ROCK
};

constexpr bool IsTreeResource(ResourceType type)
{
    return type == ResourceType::NORMAL_TREE || type == ResourceType::OAK_TREE ||
           type == ResourceType::WILLOW_TREE;
}
