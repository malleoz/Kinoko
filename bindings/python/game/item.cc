// source/game/item -> kinoko.item

#include "Bindings.hh"

#include <game/item/ItemDirector.hh>
#include <game/item/ItemInventory.hh>
#include <game/item/KartItem.hh>

namespace Kinoko::Bindings {

namespace {

using Item::ItemDirector;
using Item::ItemInventory;
using Item::KartItem;

/// Kinoko only has a non-const getter
KartItem *DirectorKartItem(size_t idx) {
    auto &itemDirector = CheckedSingleton<ItemDirector>("ItemDirector");
    CheckPlayerIdx(idx);
    return &itemDirector.kartItem(idx);
}

const ItemInventory *DirectorItemInventory(size_t idx) {
    const auto &itemDirector = CheckedSingleton<ItemDirector>("ItemDirector");
    CheckPlayerIdx(idx);
    return &itemDirector.itemInventory(idx);
}

} // namespace

void BindItem(nb::module_ &item) {
    // Kinoko only models the items time trials use
    nb::enum_<Item::ItemId>(item, "ItemId")
            .value("TripleMushroom", Item::ItemId::TripleMushroom)
            .value("NoItem", Item::ItemId::None);

    nb::class_<ItemInventory>(item, "ItemInventory")
            .KINOKO_PROP(ItemInventory, "current_count", currentCount)
            .KINOKO_PROP(ItemInventory, "id", id);

    nb::class_<KartItem>(item, "KartItem").KINOKO_REF_PROP(KartItem, "inventory", inventory);

    nb::class_<ItemDirector>(item, "ItemDirector")
            .def_static("kart_item", &DirectorKartItem, nb::arg("idx") = 0,
                    nb::rv_policy::reference, "Gets a player's item state")
            .def_static("item_inventory", &DirectorItemInventory, nb::arg("idx") = 0,
                    nb::rv_policy::reference, "Gets a player's item inventory");
}

} // namespace Kinoko::Bindings
