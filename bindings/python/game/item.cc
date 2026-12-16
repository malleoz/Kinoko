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

/// The named flags, collected from the eFlags binding in BindItem()
std::vector<KartItem::eFlags> s_itemFlags;

bool HasItemFlag(const KartItem &self, KartItem::eFlags flag) {
    return self.flags().onBit(flag);
}

nb::typed<nb::set, KartItem::eFlags> ItemFlags(const KartItem &self) {
    return FlagSet(self.flags(), s_itemFlags);
}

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

    nb::class_<KartItem> kartItem(item, "KartItem");

    nb::enum_<KartItem::eFlags> flagEnum(kartItem, "eFlags");
    flagEnum.value("Lockout", KartItem::eFlags::Lockout)
            .value("ItemButtonHold", KartItem::eFlags::ItemButtonHold)
            .value("ItemButtonActivation", KartItem::eFlags::ItemButtonActivation);
    s_itemFlags = EnumMembers<KartItem::eFlags>(flagEnum);

    kartItem.KINOKO_REF_PROP(KartItem, "inventory", inventory)
            .def("has_flag", &HasItemFlag, nb::arg("flag"), "Checks whether a flag is set")
            .def_prop_ro("flags", &ItemFlags, "The set of flags that are set");

    nb::class_<ItemDirector>(item, "ItemDirector")
            .def_static("kart_item", &DirectorKartItem, nb::arg("idx") = 0,
                    nb::rv_policy::reference, "Gets a player's item state")
            .def_static("item_inventory", &DirectorItemInventory, nb::arg("idx") = 0,
                    nb::rv_policy::reference, "Gets a player's item inventory");
}

} // namespace Kinoko::Bindings
