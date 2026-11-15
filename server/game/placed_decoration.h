#ifndef __PLACED_DECORATION_H__
#define __PLACED_DECORATION_H__

#include "../../common/protocol/inventory/decoration_type.h"

class PlacedDecoration {
private:
    PlacedDecorationType decoration_type;

public:
    explicit PlacedDecoration(const PlacedDecorationType& type);


    PlacedDecorationType get_type() const;

    // realiza el callback
    void action();
};

#endif  // __PLACED_DECORATION_H__
