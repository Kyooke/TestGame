#pragma once

#include "Engine/GameObject.h"
#include <vector>

class SceneManager;

class TitleScene : public GameObject
{
public:
    TitleScene(GameObject* parent);

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Release() override;
    bool IsHanter()const { return isHanter_; }

    void SelectHanter()
    {
        isHanter_ = true;
    }
    void SelectFugitive()
    {
        isHanter_ = false;
	}

private:
	bool isHanter_ = false;
	SceneManager* pSceneManager_ = nullptr;
};