#include "Player.h"
#include "Floor.h"

#include "Engine/Input.h"
#include "Engine/Model.h"

Player::Player(GameObject* parent)
	: GameObject(parent, "Player"), pFloor_(nullptr)
{
}

void Player::Initialize()
{
	transform_.position_.y = 1.0f;
    transform_.position_.x = 1.0f;
    transform_.position_.z = 1.0f;
    hPlayer_ = Model::Load("Player_2.fbx");
}

void Player::Update()
{
    XMFLOAT3 nextPosition = transform_.position_;

    if (Input::IsKey(DIK_W)) nextPosition.z += 0.3f;
    if (Input::IsKey(DIK_S)) nextPosition.z -= 0.3f;
    if (Input::IsKey(DIK_A)) nextPosition.x -= 0.3f;
    if (Input::IsKey(DIK_D)) nextPosition.x += 0.3f;

    if (pFloor_ == nullptr) return;

    const float halfSize = 0.25f;

    // Playerの四隅がすべて床の上にあるか確認
    if (pFloor_->IsFloorAt(
        nextPosition.x - halfSize, nextPosition.z - halfSize) &&
        pFloor_->IsFloorAt(
            nextPosition.x + halfSize, nextPosition.z - halfSize) &&
        pFloor_->IsFloorAt(
            nextPosition.x - halfSize, nextPosition.z + halfSize) &&
        pFloor_->IsFloorAt(
            nextPosition.x + halfSize, nextPosition.z + halfSize))
    {
        transform_.position_ = nextPosition;
    }
}

void Player::Draw()
{
	
	if (hPlayer_ >= 0)
	{
		Model::SetTransform(hPlayer_, transform_);
		Model::Draw(hPlayer_);
	}
}

void Player::Release()
{
}
