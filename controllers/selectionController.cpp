//controllers/selectionController.cpp
#include "controllers/selectionController.hpp"
#include <vector>

void SelectionController::selectNextReady() {
    auto& units = game_.ownInfantry();
    if (units.empty()) return;

    // Build the scan-order index list of ready units.
    std::vector<int> ready;
    for (size_t i = 0; i < units.size(); ++i)
        if (units[i].isAlive() && !units[i].hasActed) ready.push_back((int)i);
    if (ready.empty()) { selectedId_ = -1; return; }

    // Find where the current selection sits in that list.
    int currentPos = -1;
    for (size_t i = 0; i < ready.size(); ++i)
        if (units[ready[i]].id == selectedId_) { currentPos = (int)i; break; }

    int nextPos = (currentPos + 1) % (int)ready.size();
    selectedId_ = units[ready[nextPos]].id;
}
