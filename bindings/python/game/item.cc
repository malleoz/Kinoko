// source/game/item -> kinoko.item

#include "Bindings.hh"

#include <game/item/ItemDirector.hh>
#include <game/item/ItemInventory.hh>
#include <game/item/KartItem.hh>

namespace Kinoko::Bindings {

namespace {

/// The named flags, collected from the eFlags binding in BindItem()
std::vector<Item::KartItem::eFlags> s_itemFlags;

bool HasItemFlag(const Item::KartItem &self, Item::KartItem::eFlags flag) {
    return self.flags().onBit(flag);
}

nb::typed<nb::set, Item::KartItem::eFlags> ItemFlags(const Item::KartItem &self) {
    return FlagSet(self.flags(), s_itemFlags);
}

/// Kinoko only has a non-const getter
Item::KartItem *DirectorKartItem(size_t idx) {
    auto &itemDirector = Singleton<Item::ItemDirector>("ItemDirector");
    CheckPlayerIdx(idx);
    return &itemDirector.kartItem(idx);
}

const Item::ItemInventory *DirectorItemInventory(size_t idx) {
    const auto &itemDirector = Singleton<Item::ItemDirector>("ItemDirector");
    CheckPlayerIdx(idx);
    return &itemDirector.itemInventory(idx);
}

} // namespace

void BindItem(nb::module_ &item) {
    // Kinoko only models the items time trials use
    nb::enum_<Item::ItemId>(item, "ItemId")
            .value("TripleMushroom", Item::ItemId::TripleMushroom)
            .value("NoItem", Item::ItemId::None);

    nb::class_<Item::ItemInventory>(item, "ItemInventory")
            .KINOKO_PROP(Item::ItemInventory, "current_count", currentCount)
            .KINOKO_PROP(Item::ItemInventory, "id", id);

    nb::class_<Item::KartItem> kartItem(item, "KartItem");

    nb::enum_<Item::KartItem::eFlags> flagEnum(kartItem, "eFlags");
    flagEnum.value("Lockout", Item::KartItem::eFlags::Lockout)
            .value("ItemButtonHold", Item::KartItem::eFlags::ItemButtonHold)
            .value("ItemButtonActivation", Item::KartItem::eFlags::ItemButtonActivation);
    s_itemFlags = EnumMembers<Item::KartItem::eFlags>(flagEnum);

    kartItem.KINOKO_REF_PROP(Item::KartItem, "inventory", inventory)
            .def("has_flag", &HasItemFlag, nb::arg("flag"), "Checks whether a flag is set")
            .def_prop_ro("flags", &ItemFlags, "The set of flags that are set");

    nb::class_<Item::ItemDirector>(item, "ItemDirector")
            .def_static("kart_item", &DirectorKartItem, nb::arg("idx") = 0,
                    nb::rv_policy::reference, "Gets a player's item state")
            .def_static("item_inventory", &DirectorItemInventory, nb::arg("idx") = 0,
                    nb::rv_policy::reference, "Gets a player's item inventory");
}

} // namespace Kinoko::Bindings
