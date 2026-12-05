//views/components/unitView.hpp
#pragma once
#include "controllers/battleSession.hpp"
#include "views/components/mapView.hpp"

class unitView {
public:
    void draw(const BattleSession& s, const mapView& mv) const;
};
