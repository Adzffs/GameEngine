#include "InventorySlot.h"

#include <limits>

InventorySlot::InventorySlot()
    : itemType(ItemType::NONE),
      amount(0)
{
}

bool InventorySlot::IsEmpty() const
{
    return itemType == ItemType::NONE;
}

ItemType InventorySlot::GetItemType() const
{
    return itemType;
}

int InventorySlot::GetAmount() const
{
    return amount;
}

void InventorySlot::SetItem(
    ItemType newItemType,
    int newAmount)
{
    itemType = newItemType;
    amount = newAmount;
}

bool InventorySlot::AddAmount(
    int addedAmount)
{
    if (addedAmount <= 0 ||
        amount > std::numeric_limits<int>::max() - addedAmount)
    {
        return false;
    }

    amount += addedAmount;
    return true;
}

void InventorySlot::RemoveAmount(
    int removedAmount)
{
    if (removedAmount <= 0)
    {
        return;
    }

    amount -= removedAmount;

    if (amount <= 0)
    {
        Clear();
    }
}

void InventorySlot::Clear()
{
    itemType = ItemType::NONE;
    amount = 0;
}
