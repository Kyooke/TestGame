#pragma once

#include "Player.h"
#include <vector>

class Ally;

class HunterPlayer : public Player
{
public:
    HunterPlayer(GameObject* parent);

    void Initialize() override;
    void Update() override;

    void SetAllies(const std::vector<Ally*>& allies)
    {
        allies_ = allies;
    }


private:
    bool SameSquare(float x1, float z1, float x2, float z2) const;

    std::vector<Ally*> allies_;
};