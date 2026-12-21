#include "TitleScene.h"
#include "Engine/Input.h"
#include "Engine/SceneManager.h"

void TitleScene::Initialize()
{
}

void TitleScene::Update()
{
	if(Input::IsKey(DIK_F))
	{
		SelectHanter();
	}
	else if (Input::IsKey(DIK_P))
	{
		SelectFugitive();
	}
	if (Input::IsKey(DIK_RETURN))
	{
		pSceneManager_->ChangeScene(SCENE_ID_PLAY);
	}
}

void TitleScene::Draw()
{
}

void TitleScene::Release()
{
}
