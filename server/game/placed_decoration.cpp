#include "placed_decoration.h"


PlacedDecoration::PlacedDecoration(const PlacedDecorationType& type): decoration_type(type) {}

PlacedDecorationType PlacedDecoration::get_type() const { return decoration_type; }
