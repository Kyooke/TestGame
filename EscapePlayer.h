#pragma once
#include "Player.h"

class EscapePlayer : public Player
{
public:
    EscapePlayer(GameObject* parent);

    void Update() override;
    bool IsOni() const { return isOni_; }

    void BecomeOni()
    {
        isOni_ = true;
    }
private:
    bool SameSquare(float x1, float z1, float x2, float z2) const;

    bool isOni_ = false;
};