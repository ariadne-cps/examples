// Adapter for drawing generic hybrid paving values in these examples.
#ifndef ARIADNE_EXAMPLES_HYBRID_PAVING_DRAWABLE_HPP
#define ARIADNE_EXAMPLES_HYBRID_PAVING_DRAWABLE_HPP

#include "evolution/hybrid_drawable_interface.hpp"
#include "reasoning/hybrid_augmented_paving_value_drawing.hpp"

namespace Ariadne {

// HybridFigure retains a pointer to this adapter until write().
// Own a snapshot of the paving, and keep the adapter alive during rendering.
class HybridPavingDrawable final : public HybridDrawableInterface {
  public:
    explicit HybridPavingDrawable(const HybridAugmentedPaving& paving)
        : _paving(paving) {}

    Void draw(CanvasInterface& canvas, const Set<DiscreteLocation>& locations,
              const Variables2d& axes) const override {
        PavingDrawing::draw(canvas, locations, axes, _paving);
    }

  private:
    HybridAugmentedPaving _paving;
};

} // namespace Ariadne

#endif // ARIADNE_EXAMPLES_HYBRID_PAVING_DRAWABLE_HPP
