#ifndef FALLOUT_PLATFORM_CTR_INVENTORY_HOLD_H_
#define FALLOUT_PLATFORM_CTR_INVENTORY_HOLD_H_

namespace fallout {
// Start only after a valid inventory item is picked up. A second complete
// click commits the drop, so its button-up cannot leak into a quantity popup.
class CtrInventoryHold {
public:
    enum Result { Holding, Place, Cancel };
    Result update(bool a, bool cancel) {
        if (cancel) return Cancel;
        if (phase_ == 0 && !a) phase_ = 1;
        else if (phase_ == 1 && a) phase_ = 2;
        else if (phase_ == 2 && !a) return Place;
        return Holding;
    }
private:
    int phase_ = 0;
};
}
#endif
