#include "Player.h"
#include "Engine\Model.h"
#include"Engine\Input.h"
#include "Floor.h"

Player::Player(GameObject* parent)
	: GameObject(parent, "Player"), pFloor_(nullptr)
{
}

void Player::Initialize()
{
	hPlayer_ = Model::Load("Player_2d.fbx");
	transform_.position_.y = +1.0f;
   // transform_.scale_ = XMFLOAT3(0.5f, 0.5f, 0.5f);
}

void Player::Update()
{
    XMFLOAT3 nextPosition = transform_.position_;

    if (Input::IsKey(DIK_W)) nextPosition.z += 0.4f;
    if (Input::IsKey(DIK_S)) nextPosition.z -= 0.4f;
    if (Input::IsKey(DIK_A)) nextPosition.x -= 0.4f;
    if (Input::IsKey(DIK_D)) nextPosition.x += 0.4f;

    if (pFloor_ == nullptr) return;

    // Playerの半分の大きさ（スケール0.5、元の大きさ1）
    const float halfSize = 0.25f;

    // 四隅がすべて床の上にあるか確認
    if (pFloor_->IsFloorAt(nextPosition.x - halfSize, nextPosition.z - halfSize) &&
        pFloor_->IsFloorAt(nextPosition.x + halfSize, nextPosition.z - halfSize) &&
        pFloor_->IsFloorAt(nextPosition.x - halfSize, nextPosition.z + halfSize) &&
        pFloor_->IsFloorAt(nextPosition.x + halfSize, nextPosition.z + halfSize))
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
