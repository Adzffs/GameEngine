#pragma once

#include "ItemType.h"

class InventorySlot
{
public:
    InventorySlot();

    bool IsEmpty() const;

    ItemType GetItemType() const;
    int GetAmount() const;

    void SetItem(
        ItemType itemType,
        int amount);

    bool AddAmount(int amount);
    void RemoveAmount(int amount);
    void Clear();

private:
    ItemType itemType;
    int amount;
};
