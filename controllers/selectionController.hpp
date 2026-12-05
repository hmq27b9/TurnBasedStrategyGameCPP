//controllers/selectionController.hpp
#pragma once
#include "models/Game.hpp"

// Which player unit is currently selected.
class SelectionController {
public:
    explicit SelectionController(Game& g) : game_(g) {}

    int  selectedId() const { return selectedId_; }
    bool hasSelection() const { return selectedId_ != -1; }
    UnitOwnInfantryLine*       selected()       { return game_.ownById(selectedId_); }
    const UnitOwnInfantryLine* selected() const { return game_.ownById(selectedId_); }

    void select(int unitId) { selectedId_ = unitId; }
    void deselect()         { selectedId_ = -1; }

    // Advances selection to the next player unit that has not acted, in
    // scan order, wrapping around. Clears selection if none is ready.
    void selectNextReady();

private:
    Game& game_;
    int selectedId_ = -1;
};
