#pragma once
#include "Player.h"

class EscapePlayer : public Player
{
public:
    EscapePlayer(GameObject* parent);

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Release() override;

    bool IsOni() const { return isOni_; }

private:
    bool SameSquare(float x1, float z1, float x2, float z2) const;

    bool isOni_ = false;
};