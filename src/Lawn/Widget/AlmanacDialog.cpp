/*
 * Copyright (C) 2026 Zhou Qiankang <wszqkzqk@qq.com>
 *
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * This file is part of PvZ-Portable.
 *
 * PvZ-Portable is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * PvZ-Portable is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with PvZ-Portable. If not, see <https://www.gnu.org/licenses/>.
 */

#include <format>
#include <memory>
#include "../Board.h"
#include "../Plant.h"
#include "../Zombie.h"
#include "GameButton.h"
#include "../SeedPacket.h"
#include "../../LawnApp.h"
#include "AlmanacDialog.h"
#include "../../Resources.h"
#include "../System/Music.h"
#include "../../GameConstants.h"
#include "../System/PlayerInfo.h"
#include "../System/PoolEffect.h"
#include "../System/ReanimationLawn.h"
#include "../../PvzpLib/PvzpStringFile.h"
#include "widget/WidgetManager.h"

bool gZombieDefeated[NUM_ZOMBIE_TYPES] = { false };

AlmanacDialog::AlmanacDialog(LawnApp* theApp) : LawnDialog(theApp, DIALOG_ALMANAC, true, theApp->GetString("ALMANAC_HEADER", "Almanac"), "", "", BUTTONS_NONE)
{
	mApp = (LawnApp*)gSexyAppBase;
	mOpenPage = ALMANAC_PAGE_INDEX;
	mSelectedSeed = SEED_PEASHOOTER;
	mSelectedZombie = ZOMBIE_NORMAL;
	mDrawStandardBack = false;
	mResourceGroups.Acquire("DelayLoad_Almanac");
	LawnDialog::Resize(0, 0, BOARD_WIDTH, BOARD_HEIGHT);

	mCloseButton = std::make_unique<GameButton>(AlmanacDialog::ALMANAC_BUTTON_CLOSE);
	mCloseButton->SetLabel("[CLOSE_BUTTON]");
	mCloseButton->mButtonImage = Sexy::IMAGE_ALMANAC_CLOSEBUTTON;
	mCloseButton->mOverImage = Sexy::IMAGE_ALMANAC_CLOSEBUTTONHIGHLIGHT;
	mCloseButton->mDownImage = nullptr;
	mCloseButton->SetFont(Sexy::FONT_BRIANNETOD12);
	Color aColor = Color(42, 42, 90);
	mCloseButton->SetLabelColor(aColor);
	mCloseButton->SetLabelHiliteColor(aColor);
	mCloseButton->Resize(676, 567, 89, 26);
	mCloseButton->mParentWidget = this;
	mCloseButton->mTextOffsetX = -8;
	mCloseButton->mTextOffsetY = 1;

	mIndexButton = std::make_unique<GameButton>(AlmanacDialog::ALMANAC_BUTTON_INDEX);
	mIndexButton->SetLabel("[ALMANAC_INDEX]");
	mIndexButton->mButtonImage = Sexy::IMAGE_ALMANAC_INDEXBUTTON;
	mIndexButton->mOverImage = Sexy::IMAGE_ALMANAC_INDEXBUTTONHIGHLIGHT;
	mIndexButton->mDownImage = nullptr;
	mIndexButton->SetFont(Sexy::FONT_BRIANNETOD12);
	mIndexButton->SetLabelColor(aColor);
	mIndexButton->SetLabelHiliteColor(aColor);
	mIndexButton->Resize(32, 567, 164, 26);
	mIndexButton->mParentWidget = this;
	mIndexButton->mTextOffsetX = 8;
	mIndexButton->mTextOffsetY = 1;

	mDlcPlantsButton = std::make_unique<GameButton>(AlmanacDialog::ALMANAC_BUTTON_DLC_PLANTS);
	mDlcPlantsButton->SetLabel((PvzpStringTranslate("[COST]") != "Cost") ? "DLC 植物 (24)" : "DLC Plants (24)");
	mDlcPlantsButton->mButtonImage = Sexy::IMAGE_ALMANAC_INDEXBUTTON;
	mDlcPlantsButton->mOverImage = Sexy::IMAGE_ALMANAC_INDEXBUTTONHIGHLIGHT;
	mDlcPlantsButton->mDownImage = nullptr;
	mDlcPlantsButton->SetFont(Sexy::FONT_BRIANNETOD12);
	mDlcPlantsButton->SetLabelColor(aColor);
	mDlcPlantsButton->SetLabelHiliteColor(aColor);
	mDlcPlantsButton->Resize(212, 567, 164, 26);
	mDlcPlantsButton->mParentWidget = this;
	mDlcPlantsButton->mTextOffsetX = 4;
	mDlcPlantsButton->mTextOffsetY = 1;
	mDlcPlantsButton->mBtnNoDraw = true;
	mDlcPlantsButton->mDisabled = true;

	mPlantButton = std::make_unique<GameButton>(AlmanacDialog::ALMANAC_BUTTON_PLANT);
	mPlantButton->SetLabel("[VIEW_PLANTS]");
	mPlantButton->mButtonImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON;
	mPlantButton->mOverImage = nullptr;
	mPlantButton->mDownImage = nullptr;
	mPlantButton->mDisabledImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON_DISABLED;
	mPlantButton->mOverOverlayImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON_GLOW;
	mPlantButton->SetFont(Sexy::FONT_DWARVENTODCRAFT18YELLOW);
	mPlantButton->SetLabelColor(Color::White);
	mPlantButton->SetLabelHiliteColor(Color::White);
	mPlantButton->Resize(130, 345, 156, 42);
	mPlantButton->mTextOffsetY = -1;
	mPlantButton->mParentWidget = this;

	mZombieButton = std::make_unique<GameButton>(AlmanacDialog::ALMANAC_BUTTON_ZOMBIE);
	mZombieButton->SetLabel("[VIEW_ZOMBIES]");
	mZombieButton->Resize(487, 345, 210, 48);
	mZombieButton->mDrawStoneButton = true;
	mZombieButton->mParentWidget = this;

	SetPage(ALMANAC_PAGE_INDEX);
	if (!mApp->mBoard || !mApp->mBoard->mPaused)
		mApp->mMusic->MakeSureMusicIsPlaying(MUSIC_TUNE_CHOOSE_YOUR_SEEDS);
}

AlmanacDialog::~AlmanacDialog()
{
	ClearPlantsAndZombies();
}

void AlmanacDialog::ClearPlantsAndZombies()
{
	if (mPlant)
	{
		mPlant->Die();
		mPlant.reset();
	}
	if (mZombie)
	{
		mZombie->DieNoLoot();
		mZombie.reset();
	}
	for (std::unique_ptr<Zombie>& aZombie : mZombiePerfTest)
	{
		if (aZombie)
		{
			aZombie->DieNoLoot();
			aZombie.reset();
		}
	}
}

void AlmanacDialog::RemovedFromManager(WidgetManager* theWidgetManager)
{
	LawnDialog::RemovedFromManager(theWidgetManager);
	ClearPlantsAndZombies();
}

void AlmanacDialog::SetupPlant()
{
	ClearPlantsAndZombies();

	float aPosX = ALMANAC_PLANT_POSITION_X;
	float aPosY = ALMANAC_PLANT_POSITION_Y;
	if (mSelectedSeed == SEED_TALLNUT)				aPosY += 18;
	else if (mSelectedSeed == SEED_COBCANNON)		aPosX -= 40;
	else if (mSelectedSeed == SEED_FLOWERPOT)		aPosY -= 20;
	else if (mSelectedSeed == SEED_INSTANT_COFFEE)	aPosY += 20;
	else if (mSelectedSeed == SEED_GRAVEBUSTER)		aPosY += 55;

	Plant::PreloadPlantResources(mSelectedSeed);
	mPlant = std::make_unique<Plant>();
	mPlant->mBoard = nullptr;
	mPlant->mIsOnBoard = false;
	mPlant->PlantInitialize(0, 0, mSelectedSeed, SEED_NONE);
	mPlant->mX = aPosX;
	mPlant->mY = aPosY;
}

void AlmanacDialog::SetupZombie()
{
	ClearPlantsAndZombies();

	Zombie::PreloadZombieResources(mSelectedZombie);
	mZombie = std::make_unique<Zombie>();
	mZombie->mBoard = nullptr;
	mZombie->ZombieInitialize(0, mSelectedZombie, false, nullptr, Zombie::ZOMBIE_WAVE_UI);
	mZombie->mPosX = ALMANAC_ZOMBIE_POSITION_X;
	mZombie->mPosY = ALMANAC_ZOMBIE_POSITION_Y;
}

void AlmanacDialog::SetPage(AlmanacPage thePage)
{
	mOpenPage = thePage;
	ClearPlantsAndZombies();

	if (mOpenPage == AlmanacPage::ALMANAC_PAGE_INDEX)
	{
		Plant::PreloadPlantResources(mSelectedSeed);
	mPlant = std::make_unique<Plant>();
		mPlant->mBoard = nullptr;
		mPlant->mIsOnBoard = false;
		mPlant->PlantInitialize(0, 0, SeedType::SEED_SUNFLOWER, SeedType::SEED_NONE);
		mPlant->mX = ALMANAC_INDEXPLANT_POSITION_X;
		mPlant->mY = ALMANAC_INDEXPLANT_POSITION_Y;

		mZombie = std::make_unique<Zombie>();
		mZombie->mBoard = nullptr;
		mZombie->ZombieInitialize(0, ZombieType::ZOMBIE_NORMAL, false, nullptr, Zombie::ZOMBIE_WAVE_UI);
		mZombie->mPosX = ALMANAC_INDEXZOMBIE_POSITION_X;
		mZombie->mPosY = ALMANAC_INDEXZOMBIE_POSITION_Y;

		mIndexButton->mBtnNoDraw = true;
		mPlantButton->mBtnNoDraw = false;
		mZombieButton->mBtnNoDraw = false;
		if (mDlcPlantsButton)
		{
			mDlcPlantsButton->mBtnNoDraw = true;
			mDlcPlantsButton->mDisabled = true;
		}
	}
	else
	{
		if (mOpenPage == AlmanacPage::ALMANAC_PAGE_PLANTS)
			SetupPlant();
		else if (mOpenPage == AlmanacPage::ALMANAC_PAGE_ZOMBIES)
			SetupZombie();
		else return;

		mIndexButton->mBtnNoDraw = false;
		mPlantButton->mBtnNoDraw = true;
		mZombieButton->mBtnNoDraw = true;
		if (mDlcPlantsButton)
		{
			const bool aShowDlc = (mOpenPage == AlmanacPage::ALMANAC_PAGE_PLANTS || mOpenPage == AlmanacPage::ALMANAC_PAGE_ZOMBIES);
			mDlcPlantsButton->mBtnNoDraw = !aShowDlc;
			mDlcPlantsButton->mDisabled = !aShowDlc;
			const bool aIsZh = (PvzpStringTranslate("[COST]") != "Cost");
			if (mOpenPage == AlmanacPage::ALMANAC_PAGE_PLANTS)
				mDlcPlantsButton->SetLabel(mPlantSubPage == 0 ? (aIsZh ? "DLC 植物 (24)" : "DLC Plants (24)") : (aIsZh ? "原版植物" : "Vanilla Plants"));
			else if (mOpenPage == AlmanacPage::ALMANAC_PAGE_ZOMBIES)
				mDlcPlantsButton->SetLabel(mZombieSubPage == 0 ? (aIsZh ? "DLC 僵尸 (15)" : "DLC Zombies (15)") : (aIsZh ? "原版僵尸" : "Vanilla Zombies"));
		}
	}
}

void AlmanacDialog::ShowPlant(SeedType theSeedType)
{
	mSelectedSeed = theSeedType;
	const bool aIsDlc = (theSeedType >= SeedType::SEED_DLC_FIREPEA && theSeedType <= SeedType::SEED_DLC_VINENUT);
	mPlantSubPage = aIsDlc ? 1 : 0;
	SetPage(ALMANAC_PAGE_PLANTS);
}

void AlmanacDialog::ShowZombie(ZombieType theZombieType)
{
	mSelectedZombie = theZombieType;
	const bool aIsDlc = (theZombieType >= ZombieType::ZOMBIE_DLC_KNIGHT && theZombieType <= ZombieType::ZOMBIE_DLC_BASEBALL);
	mZombieSubPage = aIsDlc ? 1 : 0;
	SetPage(ALMANAC_PAGE_ZOMBIES);
}

void AlmanacDialog::Update()
{
	mCloseButton->Update();
	mIndexButton->Update();
	mPlantButton->Update();
	mZombieButton->Update();
	if (mDlcPlantsButton) mDlcPlantsButton->Update();
	if (mPlant) mPlant->Update();
	if (mZombie) mZombie->Update();
	for (const std::unique_ptr<Zombie>& aZombie : mZombiePerfTest)
	{
		if (aZombie)
		{
			aZombie->Update();
		}
	}

	int aMouseX = mApp->mWidgetManager->mLastMouseX;
	int aMouseY = mApp->mWidgetManager->mLastMouseY;
	if (SeedHitTest(aMouseX, aMouseY) != SeedType::SEED_NONE || ZombieHitTest(aMouseX, aMouseY) != ZombieType::ZOMBIE_INVALID ||
		mCloseButton->IsMouseOver() || mIndexButton->IsMouseOver() || mPlantButton->IsMouseOver() || mZombieButton->IsMouseOver() ||
		(mDlcPlantsButton && !mDlcPlantsButton->mDisabled && mDlcPlantsButton->IsMouseOver()))
	{
		mApp->SetCursor(CURSOR_HAND);
	}
	else
	{
		mApp->SetCursor(CURSOR_POINTER);
	}

	mApp->mPoolEffect->PoolEffectUpdate();
	MarkDirty();
}

ZombieType AlmanacDialog::GetZombieType(int theIndex)
{
	return theIndex < NUM_ZOMBIE_TYPES ? (ZombieType)theIndex : ZOMBIE_INVALID;
}

void AlmanacDialog::DrawIndex(Graphics* g)
{
	g->DrawImage(Sexy::IMAGE_ALMANAC_INDEXBACK, 0, 0);
	PvzpDrawString(g, "[SUBURBAN_ALMANAC_INDEX]", BOARD_WIDTH / 2, 60, Sexy::FONT_HOUSEOFTERROR28, Color(220, 220, 220), DrawStringJustification::DS_ALIGN_CENTER);

	if (mPlant)
	{
		Graphics aPlantGraphics = Graphics(*g);
		mPlant->BeginDraw(&aPlantGraphics);
		mPlant->Draw(&aPlantGraphics);
	}
	if (mZombie)
	{
		Graphics aZombieGraphics = Graphics(*g);
		mZombie->BeginDraw(&aZombieGraphics);
		mZombie->Draw(&aZombieGraphics);
	}
}

void AlmanacDialog::DrawPlants(Graphics* g)
{
	g->DrawImage(Sexy::IMAGE_ALMANAC_PLANTBACK, 0, 0);
	PvzpDrawString(g, "[SUBURBAN_ALMANAC_PLANTS]", BOARD_WIDTH / 2, 48, Sexy::FONT_HOUSEOFTERROR20, Color(213, 159, 43), DrawStringJustification::DS_ALIGN_CENTER);

	SeedType aSeedMouseOn = SeedHitTest(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY);
	if (mPlantSubPage == 1)
	{
		for (int i = 0; i < 24; ++i)
		{
			SeedType aSeedType = static_cast<SeedType>(static_cast<int>(SeedType::SEED_DLC_FIREPEA) + i);
			Plant::PreloadPlantResources(aSeedType);
			int aPosX, aPosY;
			GetSeedPosition(aSeedType, aPosX, aPosY);
			DrawSeedPacket(g, aPosX, aPosY, aSeedType, SeedType::SEED_NONE, 0, 255, true, false);
			if (aSeedType == aSeedMouseOn)
				g->DrawImage(Sexy::IMAGE_SEEDPACKETFLASH, aPosX, aPosY);
		}
		const bool aIsZhHdr = (PvzpStringTranslate("[COST]") != "Cost");
		const char* aDlcNote = aIsZhHdr
			? "DLC 扩展植物 (24种)：可在 DLC 关卡或改版模式选卡界面自由选用！"
			: "DLC Expansion Plants (24): Pick via [DLC] tab in DLC or modded modes!";
		PvzpDrawStringWrapped(g, aDlcNote, Rect(28, 348, 410, 80), Sexy::FONT_BRIANNETOD12, Color(72, 48, 28), DS_ALIGN_LEFT);
	}
	else
	{
		for (SeedType aSeedType = SeedType::SEED_PEASHOOTER; aSeedType < NUM_ALMANAC_SEEDS; aSeedType = (SeedType)(aSeedType + 1))
		{
			int aPosX, aPosY;
			GetSeedPosition(aSeedType, aPosX, aPosY);
			if (mApp->HasSeedType(aSeedType))
			{
				if (aSeedType == SeedType::SEED_IMITATER)
				{
					if (aSeedType == aSeedMouseOn)
						g->DrawImage(Sexy::IMAGE_ALMANAC_IMITATER, aPosX, aPosY);
					g->DrawImage(Sexy::IMAGE_ALMANAC_IMITATER, aPosX, aPosY);
				}
				else
				{
					DrawSeedPacket(g, aPosX, aPosY, aSeedType, SeedType::SEED_NONE, 0, 255, true, false);
					if (aSeedType == aSeedMouseOn)
						g->DrawImage(Sexy::IMAGE_SEEDPACKETFLASH, aPosX, aPosY);
				}
			}
		}
	}

	if (mSelectedSeed == SeedType::SEED_LILYPAD || mSelectedSeed == SeedType::SEED_TANGLEKELP ||
		mSelectedSeed == SeedType::SEED_CATTAIL || mSelectedSeed == SeedType::SEED_SEASHROOM)
	{
		bool aNight = mSelectedSeed == SeedType::SEED_SEASHROOM;
		g->DrawImage(aNight ? Sexy::IMAGE_ALMANAC_GROUNDNIGHTPOOL : Sexy::IMAGE_ALMANAC_GROUNDPOOL, 521, 107);

		if (mApp->Is3DAccelerated())
		{
			g->SetClipRect(475, 0, 397, 500);
			g->mTransY -= 145;
			mApp->mPoolEffect->PoolEffectDraw(g, aNight);
			g->mTransY += 145;
			g->ClearClipRect();
		}
	}
	else
	{
		g->DrawImage(
			Plant::IsNocturnal(mSelectedSeed) || mSelectedSeed == SeedType::SEED_GRAVEBUSTER || mSelectedSeed == SeedType::SEED_PLANTERN ? Sexy::IMAGE_ALMANAC_GROUNDNIGHT :
			mSelectedSeed == SeedType::SEED_FLOWERPOT ? Sexy::IMAGE_ALMANAC_GROUNDROOF : Sexy::IMAGE_ALMANAC_GROUNDDAY,
			521, 107
		);
	}

	if (mPlant)
	{
		Graphics aPlantGraphics = Graphics(*g);
		mPlant->BeginDraw(&aPlantGraphics);
		mPlant->Draw(&aPlantGraphics);
	}

	g->DrawImage(Sexy::IMAGE_ALMANAC_PLANTCARD, 459, 86);
	const PlantDefinition& aPlantDef = GetPlantDefinition(mSelectedSeed);
	std::string aName = Plant::GetNameString(mSelectedSeed, SEED_NONE);
	std::string aDescriptionName(PvzpStringTranslate(std::format("[{}_DESCRIPTION]", aPlantDef.mPlantName)));
	const bool aIsZhUi = (PvzpStringTranslate("[COST]") != "Cost");
	if (mApp && mApp->mIs95Mode)
	{
		const char* aNote95 = nullptr;
		if (aIsZhUi)
		{
			switch (mSelectedSeed)
			{
			case SeedType::SEED_POTATOMINE:  aNote95 = "\n[95版] 50阳光/10s出土/3×3爆炸"; break;
			case SeedType::SEED_TALLNUT:     aNote95 = "\n[95版] 175阳光/抗冰车与巨人3锤/亡语窝瓜"; break;
			case SeedType::SEED_CHOMPER:     aNote95 = "\n[95版] 2格范围/20s咀嚼/有甲橄榄及巨人Boss改200重咬"; break;
			case SeedType::SEED_FUMESHROOM:  aNote95 = "\n[95版] 整行穿透攻击"; break;
			case SeedType::SEED_HYPNOSHROOM: aNote95 = "\n[95版] 100阳光/魅惑满血加速+缓慢回血"; break;
			case SeedType::SEED_SUNSHROOM:   aNote95 = "\n[95版] 60s长大/阳光25-50-75"; break;
			case SeedType::SEED_ICESHROOM:   aNote95 = "\n[95版] 全屏20伤+4.5s冻结"; break;
			case SeedType::SEED_TORCHWOOD:   aNote95 = "\n[95版] 寒冰豆变冰火弹(溅射+减速)"; break;
			case SeedType::SEED_JALAPENO:    aNote95 = "\n[95版] 1200伤+整行减速"; break;
			case SeedType::SEED_CACTUS:      aNote95 = "\n[95版] 200阳光/尖刺穿透最多3僵尸"; break;
			case SeedType::SEED_BLOVER:      aNote95 = "\n[95版] 200阳光/吹气球+空中跳怪/剥路障"; break;
			case SeedType::SEED_KERNELPULT:  aNote95 = "\n[95版] 黄油定身并附带减速"; break;
			case SeedType::SEED_GATLINGPEA:  aNote95 = "\n[95版] 450阳光/6发连射"; break;
			case SeedType::SEED_SQUASH:      aNote95 = "\n[95版] 索敌范围加宽"; break;
			default: break;
			}
		}
		else
		{
			switch (mSelectedSeed)
			{
			case SeedType::SEED_POTATOMINE:  aNote95 = "\n[95 Ed] 50 sun, 10s arm, 3x3 blast."; break;
			case SeedType::SEED_TALLNUT:     aNote95 = "\n[95 Ed] 175 sun, anti-Zomboni, 3 Garg hits, Squash on eaten."; break;
			case SeedType::SEED_CHOMPER:     aNote95 = "\n[95 Ed] 2-tile range, 20s chew, 200 bite vs armored/Garg/Boss."; break;
			case SeedType::SEED_FUMESHROOM:  aNote95 = "\n[95 Ed] Full-lane fume pierce."; break;
			case SeedType::SEED_HYPNOSHROOM: aNote95 = "\n[95 Ed] 100 sun, full heal + speed + slow regen."; break;
			case SeedType::SEED_SUNSHROOM:   aNote95 = "\n[95 Ed] 60s grow; sun 25/50/75."; break;
			case SeedType::SEED_ICESHROOM:   aNote95 = "\n[95 Ed] 20 dmg + 4.5s freeze."; break;
			case SeedType::SEED_TORCHWOOD:   aNote95 = "\n[95 Ed] SnowPea -> Ice-Fire splash+chill."; break;
			case SeedType::SEED_JALAPENO:    aNote95 = "\n[95 Ed] 1200 dmg + lane chill."; break;
			case SeedType::SEED_CACTUS:      aNote95 = "\n[95 Ed] 200 sun, spikes pierce up to 3 zombies."; break;
			case SeedType::SEED_BLOVER:      aNote95 = "\n[95 Ed] 200 sun, blows jumpers/balloons, strips cones."; break;
			case SeedType::SEED_KERNELPULT:  aNote95 = "\n[95 Ed] Butter also chills zombies."; break;
			case SeedType::SEED_GATLINGPEA:  aNote95 = "\n[95 Ed] 450 sun, 6-pea burst."; break;
			case SeedType::SEED_SQUASH:      aNote95 = "\n[95 Ed] Wider trigger range."; break;
			default: break;
			}
		}
		if (aNote95) { aDescriptionName += "{NORMAL}"; aDescriptionName += aNote95; }
	}
	else if (mApp && mApp->mIsRandomMode)
	{
		aDescriptionName += aIsZhUi
			? "{NORMAL}\n[随机版] 种植随机变身(蘑菇自动唤醒)，3列后10%彩蛋出怪。"
			: "{NORMAL}\n[Random] Morphs on plant (shrooms awake); 10% zombie pop on col 3+.";
	}
	else if (mApp && mApp->mIsBetaMode)
	{
		const char* aNoteBeta = nullptr;
		if (aIsZhUi)
		{
			switch (mSelectedSeed)
			{
			case SeedType::SEED_WALLNUT:      aNoteBeta = "\n[Beta] 被啃反伤12，啃死原地爆炸(300伤)。"; break;
			case SeedType::SEED_TALLNUT:      aNoteBeta = "\n[Beta] 被啃反伤25，强化前排反制。"; break;
			case SeedType::SEED_POTATOMINE:   aNoteBeta = "\n[Beta] 7s出土，3×3广域爆炸。"; break;
			case SeedType::SEED_SNOWPEA:      aNoteBeta = "\n[Beta] 攻速加快，15%概率短暂冻结1.8s。"; break;
			case SeedType::SEED_CHOMPER:      aNoteBeta = "\n[Beta] 15s咀嚼，咬巨人为120伤。"; break;
			case SeedType::SEED_FUMESHROOM:   aNoteBeta = "\n[Beta] 125阳光，整行穿透+攻速加快。"; break;
			case SeedType::SEED_SQUASH:       aNoteBeta = "\n[Beta] 压扁目标后支持二连跳！"; break;
			case SeedType::SEED_THREEPEATER:  aNoteBeta = "\n[Beta] 发射三路寒冰豌豆+攻速加快。"; break;
			case SeedType::SEED_JALAPENO:     aNoteBeta = "\n[Beta] 十字爆炸(整行+整列，交点双伤)。"; break;
			case SeedType::SEED_TORCHWOOD:    aNoteBeta = "\n[Beta] 寒冰豌豆穿过变为冰火溅射弹。"; break;
			case SeedType::SEED_SPIKEWEED:
			case SeedType::SEED_SPIKEROCK:    aNoteBeta = "\n[Beta] 扎伤强化至30点。"; break;
			case SeedType::SEED_MAGNETSHROOM: aNoteBeta = "\n[Beta] 冷却缩短至9秒(含吸梯子)。"; break;
			case SeedType::SEED_WINTERMELON:  aNoteBeta = "\n[Beta] 20%概率短暂冻结1.8s。"; break;
			default: break;
			}
		}
		else
		{
			switch (mSelectedSeed)
			{
			case SeedType::SEED_WALLNUT:      aNoteBeta = "\n[Beta] Thorns 12; explodes (300 dmg) when eaten."; break;
			case SeedType::SEED_TALLNUT:      aNoteBeta = "\n[Beta] Thorns 25 to biting zombies."; break;
			case SeedType::SEED_POTATOMINE:   aNoteBeta = "\n[Beta] 7s arm, 3x3 wide blast."; break;
			case SeedType::SEED_SNOWPEA:      aNoteBeta = "\n[Beta] Faster fire + 15% 1.8s freeze proc."; break;
			case SeedType::SEED_CHOMPER:      aNoteBeta = "\n[Beta] 15s chew; 120 bite vs Gargantuar."; break;
			case SeedType::SEED_FUMESHROOM:   aNoteBeta = "\n[Beta] 125 sun, full-lane pierce + faster."; break;
			case SeedType::SEED_SQUASH:       aNoteBeta = "\n[Beta] Double-jump squash!"; break;
			case SeedType::SEED_THREEPEATER:  aNoteBeta = "\n[Beta] Fires Snow Peas in 3 lanes + faster."; break;
			case SeedType::SEED_JALAPENO:     aNoteBeta = "\n[Beta] Cross blast (full row + column)."; break;
			case SeedType::SEED_TORCHWOOD:    aNoteBeta = "\n[Beta] SnowPea -> Ice-Fire splash+chill."; break;
			case SeedType::SEED_SPIKEWEED:
			case SeedType::SEED_SPIKEROCK:    aNoteBeta = "\n[Beta] Spike damage buffed to 30."; break;
			case SeedType::SEED_MAGNETSHROOM: aNoteBeta = "\n[Beta] 9s cooldown (incl. placed ladders)."; break;
			case SeedType::SEED_WINTERMELON:  aNoteBeta = "\n[Beta] 20% chance to briefly freeze (1.8s)."; break;
			default: break;
			}
		}
		if (aNoteBeta) { aDescriptionName += "{NORMAL}"; aDescriptionName += aNoteBeta; }
	}
	if (mSelectedSeed >= SeedType::SEED_DLC_FIREPEA && mSelectedSeed <= SeedType::SEED_DLC_VINENUT)
	{
		aName = Plant::GetNameString(mSelectedSeed, SeedType::SEED_NONE);
		const bool aZhDlc = (PvzpStringTranslate("[COST]") != "Cost");
		switch (mSelectedSeed)
		{
		case SeedType::SEED_DLC_FIREPEA:
			aDescriptionName = aZhDlc
				? "发射灼热的火焰豌豆，命中目标造成双倍伤害并对周围僵尸产生溅射。\n\n{KEYWORD}伤害：{STAT}重（40 + 溅射）\n{KEYWORD}来源：{STAT}PvZ DLC 扩展包"
				: "Shoots flaming peas dealing double damage with splash around the target.\n\n{KEYWORD}Damage: {STAT}Heavy (40 + splash)\n{KEYWORD}Pack: {STAT}PvZ DLC Expansion";
			break;
		case SeedType::SEED_DLC_ICENUT:
			aDescriptionName = aZhDlc
				? "由坚冰铸就的坚果墙，被僵尸啃咬时造成冰刺反伤与减速；被啃碎时爆发寒霜冲击。\n\n{KEYWORD}韧性：{STAT}高（4000）\n{KEYWORD}特性：{STAT}反伤 5 + 减速 + 亡语冰爆"
				: "A frosty defensive nut that chills and thorns biting zombies, bursting with frost when eaten.\n\n{KEYWORD}Toughness: {STAT}High (4000)\n{KEYWORD}Trait: {STAT}5 Thorns + Chill + Frost Burst";
			break;
		case SeedType::SEED_DLC_ALOE:
			aDescriptionName = aZhDlc
				? "周期性为右侧相邻格子的植物恢复大量生命值；当外层南瓜壳满血时可穿透治疗内部植物。\n\n{KEYWORD}治疗：{STAT}每 8 秒恢复 800 点\n{KEYWORD}来源：{STAT}PvZ DLC 扩展包"
				: "Periodically heals the plant to its right, piercing full-HP Pumpkins to mend the plant inside.\n\n{KEYWORD}Heal: {STAT}800 HP every 8s\n{KEYWORD}Pack: {STAT}PvZ DLC Expansion";
			break;
		case SeedType::SEED_DLC_ELECTRICPEA:
			aDescriptionName = aZhDlc
				? "发射高压电能球，穿透整行所有僵尸并无视铁门与梯子，同时向邻行释放连锁电弧。\n\n{KEYWORD}伤害：{STAT}穿透 20 + 邻行电弧 15\n{KEYWORD}来源：{STAT}PvZ DLC 扩展包"
				: "Fires high-voltage orbs that pierce the entire lane past shields and arc to nearby rows.\n\n{KEYWORD}Damage: {STAT}20 Pierce + 15 Arc\n{KEYWORD}Pack: {STAT}PvZ DLC Expansion";
			break;
		case SeedType::SEED_DLC_ICYFUME:
			aDescriptionName = aZhDlc
				? "全天候无需咖啡豆，喷射穿透护盾的极寒冻雾，对前方大片僵尸造成伤害并减速。\n\n{KEYWORD}伤害：{STAT}穿透 25 + 群体减速\n{KEYWORD}来源：{STAT}PvZ DLC 扩展包"
				: "Awake day and night, spraying piercing frost fumes that chill and damage all zombies within range ahead.\n\n{KEYWORD}Damage: {STAT}25 Pierce + Chill\n{KEYWORD}Pack: {STAT}PvZ DLC Expansion";
			break;
		case SeedType::SEED_DLC_CHILLYPEPPER:
			aDescriptionName = aZhDlc
				? "瞬间引爆整行极寒冲击波，重创整行僵尸并清除梯子，冻结幸存目标同时减速上下邻行。\n\n{KEYWORD}伤害：{STAT}1200 + 整行冻结 + 邻行减速\n{KEYWORD}来源：{STAT}PvZ DLC 扩展包"
				: "Unleashes an instant lane-wide frost blast dealing 1200 dmg, clearing ladders, freezing survivors and chilling adjacent rows.\n\n{KEYWORD}Damage: {STAT}1200 + Freeze + Adj. Chill\n{KEYWORD}Pack: {STAT}PvZ DLC Expansion";
			break;
		case SeedType::SEED_DLC_BONKCHOY:
			aDescriptionName = aZhDlc
				? "高速左右挥拳痛击前后近身范围内的僵尸，无视铁门与梯子护盾。\n\n{KEYWORD}伤害：{STAT}高速连击（20 / 0.4s，前后可打）\n{KEYWORD}来源：{STAT}PvZ DLC 扩展包"
				: "Rapidly pummels nearby zombies in front and behind, bypassing shields.\n\n{KEYWORD}Damage: {STAT}Rapid melee (20 / 0.4s)\n{KEYWORD}Pack: {STAT}PvZ DLC Expansion";
			break;
		case SeedType::SEED_DLC_GHOSTPEPPER:
			aDescriptionName = aZhDlc
				? "漂浮幽灵辣椒，免疫僵尸啃咬与碾压，持续惊吓周围 3×3 僵尸并在 10 秒后引发幽灵爆破。\n\n{KEYWORD}伤害：{STAT}持续 20 + 终结 600 范围爆\n{KEYWORD}特性：{STAT}免疫僵尸攻击"
				: "Untargetable floating chili that continuously haunts 3x3 zombies before detonating after 10s.\n\n{KEYWORD}Damage: {STAT}20 Haunt + 600 Blast\n{KEYWORD}Trait: {STAT}Immune to zombies";
			break;
		case SeedType::SEED_DLC_HURRIKALE:
			aDescriptionName = aZhDlc
				? "瞬发强力寒风，将整行僵尸推回草坪最右侧并施加寒冰减速，同时吹散气球与浓雾。\n\n{KEYWORD}效果：{STAT}整行击退 + 减速 + 驱雾\n{KEYWORD}来源：{STAT}PvZ DLC 扩展包"
				: "Unleashes an icy gale pushing the entire lane back to the right while chilling and clearing fog.\n\n{KEYWORD}Effect: {STAT}Lane Pushback + Chill + Clear Fog\n{KEYWORD}Pack: {STAT}PvZ DLC Expansion";
			break;
		case SeedType::SEED_DLC_CHARDGUARD:
			aDescriptionName = aZhDlc
				? "高防近战守卫，自带 3 次充能，将靠近的僵尸狠狠击退并造成伤害，耗尽后仍可抵挡啃咬。\n\n{KEYWORD}韧性：{STAT}高（4000）\n{KEYWORD}特性：{STAT}3 次强力击退 + 60 伤"
				: "A tough frontline guard that flings approaching zombies backward 3 times for 60 damage.\n\n{KEYWORD}Toughness: {STAT}High (4000)\n{KEYWORD}Trait: {STAT}3x Knockback + 60 dmg";
			break;
		case SeedType::SEED_DLC_PLASMAPEA:
			aDescriptionName = aZhDlc
				? "极速发射高能等离子彗星弹，穿透整行护盾并向邻行释放紫罗兰电弧，火力极为凶猛。\n\n{KEYWORD}伤害：{STAT}高速穿透 25 + 邻行电弧 15\n{KEYWORD}来源：{STAT}PvZ DLC 扩展包"
				: "Rapidly fires high-energy plasma comet orbs that pierce lanes and arc violet energy to nearby rows.\n\n{KEYWORD}Damage: {STAT}Fast 25 Pierce + 15 Arc\n{KEYWORD}Pack: {STAT}PvZ DLC Expansion";
			break;
		case SeedType::SEED_DLC_PEPPERPULT:
			aDescriptionName = aZhDlc
				? "越过障碍与高台抛射炽热燃烧胡椒，造成火焰重击与范围溅射，双倍熔化冰块护盾。\n\n{KEYWORD}伤害：{STAT}重（40 + 火焰溅射，克制冰块）\n{KEYWORD}来源：{STAT}PvZ DLC 扩展包"
				: "Lobs flaming peppers over shields and ledges with fire splash, melting ice shields at 2x speed.\n\n{KEYWORD}Damage: {STAT}Heavy (40 + Fire Splash)\n{KEYWORD}Pack: {STAT}PvZ DLC Expansion";
			break;
		case SeedType::SEED_DLC_LIGHTNINGREED:
			aDescriptionName = aZhDlc
				? "向三行前方释放连锁闪电，同时电击最多 4 只僵尸并无视护盾，可打击飞行气球。\n\n{KEYWORD}伤害：{STAT}连锁 15 × 4（跨 3 行）\n{KEYWORD}来源：{STAT}PvZ DLC 2.0 扩展包"
				: "Zaps up to 4 zombies across 3 lanes with shield-piercing chain lightning, including Balloons.\n\n{KEYWORD}Damage: {STAT}15 Chain x4 (3 Lanes)\n{KEYWORD}Pack: {STAT}PvZ DLC 2.0 Expansion";
			break;
		case SeedType::SEED_DLC_SHRINKINGVIOLET:
			aDescriptionName = aZhDlc
				? "绽放缩小光波，令周围 3×3 僵尸体型缩小、剩余血甲减半并减速，直接秒杀小鬼僵尸。\n\n{KEYWORD}效果：{STAT}3×3 血甲减半 + 秒杀小鬼\n{KEYWORD}来源：{STAT}PvZ DLC 2.0 扩展包"
				: "Shrinks zombies in a 3x3 area, halving their remaining HP/armor, chilling them, and vaporizing Imps.\n\n{KEYWORD}Effect: {STAT}3x3 Halve HP + Instakill Imps\n{KEYWORD}Pack: {STAT}PvZ DLC 2.0 Expansion";
			break;
		case SeedType::SEED_DLC_OAKARCHER:
			aDescriptionName = aZhDlc
				? "拉满硬木长弓齐射双发重箭，单体爆发极强且可击落气球僵尸。\n\n{KEYWORD}伤害：{STAT}重（双箭 20×2，防空）\n{KEYWORD}来源：{STAT}PvZ DLC 2.0 扩展包"
				: "Fires twin heavy oak arrows dealing massive burst damage and popping Balloon Zombies.\n\n{KEYWORD}Damage: {STAT}Heavy (Twin 20x2, Anti-Air)\n{KEYWORD}Pack: {STAT}PvZ DLC 2.0 Expansion";
			break;
		case SeedType::SEED_DLC_ICEQUEENPEA:
			aDescriptionName = aZhDlc
				? "发射大号极寒冰球，命中造成重额伤害并对周围僵尸引发冰冻溅射与群体减速。\n\n{KEYWORD}伤害：{STAT}极重（80 + 冰冻溅射减速）\n{KEYWORD}来源：{STAT}PvZ DLC 2.0 扩展包"
				: "Fires huge royal ice peas dealing heavy direct damage with chilling frost splash.\n\n{KEYWORD}Damage: {STAT}Very Heavy (80 + Frost Splash)\n{KEYWORD}Pack: {STAT}PvZ DLC 2.0 Expansion";
			break;
		case SeedType::SEED_DLC_SHOOTINGSTAR:
			aDescriptionName = aZhDlc
				? "向五个星芒方向与正前方共六向齐射星弹，大幅强化正面与全屏压制火力。\n\n{KEYWORD}伤害：{STAT}六向星弹齐射\n{KEYWORD}来源：{STAT}PvZ DLC 2.0 扩展包"
				: "Fires a 6-way star barrage covering all 5 Starfruit angles plus straight ahead.\n\n{KEYWORD}Damage: {STAT}6-Way Star Barrage\n{KEYWORD}Pack: {STAT}PvZ DLC 2.0 Expansion";
			break;
		case SeedType::SEED_DLC_BEESHOOTER:
			aDescriptionName = aZhDlc
				? "陆地全屏追踪射手，无需睡莲即可发射追踪蜂针锁定全图任意路线的地面与气球僵尸。\n\n{KEYWORD}特性：{STAT}全屏追踪 + 防空（陆地可种）\n{KEYWORD}来源：{STAT}PvZ DLC 2.0 扩展包"
				: "A land-plant homing shooter firing tracking stingers at ground and Balloon targets across all lanes.\n\n{KEYWORD}Trait: {STAT}Global Homing + Anti-Air\n{KEYWORD}Pack: {STAT}PvZ DLC 2.0 Expansion";
			break;
		case SeedType::SEED_DLC_KINGCACTUS:
			aDescriptionName = aZhDlc
				? "仙人掌家族王者，每次齐射三根重型尖刺，兼具高额单体爆发与防空能力。\n\n{KEYWORD}伤害：{STAT}极重（三连刺 20×3，防空）\n{KEYWORD}来源：{STAT}PvZ DLC 2.0 扩展包"
				: "Fires a 3-spike volley per attack with heavy burst damage and full anti-air reach.\n\n{KEYWORD}Damage: {STAT}Very Heavy (20x3, Anti-Air)\n{KEYWORD}Pack: {STAT}PvZ DLC 2.0 Expansion";
			break;
		case SeedType::SEED_DLC_LEMONNADE:
			aDescriptionName = aZhDlc
				? "迅速引爆酸液柠檬手雷，对 3×3 范围内僵尸造成无视护盾的 900 点强酸重创并减速幸存者。\n\n{KEYWORD}伤害：{STAT}3×3 破盾 900 + 减速\n{KEYWORD}来源：{STAT}PvZ DLC 2.0 扩展包"
				: "Detonates in a 3x3 acid explosion dealing 900 shield-piercing damage and chilling survivors.\n\n{KEYWORD}Damage: {STAT}3x3 900 Pierce + Chill\n{KEYWORD}Pack: {STAT}PvZ DLC 2.0 Expansion";
			break;
		case SeedType::SEED_DLC_BLOODORANGE:
			aDescriptionName = aZhDlc
				? "周期性向周围 3×3 范围释放猩红冲击波，对范围内全部僵尸造成 45 点无视护盾伤害。\n\n{KEYWORD}伤害：{STAT}3×3 破盾 45（周期脉冲）\n{KEYWORD}来源：{STAT}PvZ DLC 2.0 扩展包"
				: "Periodically unleashes a crimson 3x3 shockwave dealing 45 shield-piercing damage to all nearby zombies.\n\n{KEYWORD}Damage: {STAT}3x3 45 Pierce Pulse\n{KEYWORD}Pack: {STAT}PvZ DLC 2.0 Expansion";
			break;
		case SeedType::SEED_DLC_MORTARSHROOM:
			aDescriptionName = aZhDlc
				? "昼夜皆可全天候作战的重炮蘑菇，越过护盾与高台抛射重型溅射炮弹轰炸尸群。\n\n{KEYWORD}伤害：{STAT}极重（80 + 范围溅射）\n{KEYWORD}来源：{STAT}PvZ DLC 2.0 扩展包"
				: "Heavy artillery shroom active day and night, lobbing high-damage splash mortar shells over obstacles.\n\n{KEYWORD}Damage: {STAT}Very Heavy (80 + Splash)\n{KEYWORD}Pack: {STAT}PvZ DLC 2.0 Expansion";
			break;
		case SeedType::SEED_DLC_VOLTSHROOM:
			aDescriptionName = aZhDlc
				? "积蓄高压电荷，向三行近中距离内最多 3 只僵尸（含气球）释放 35 点破盾电弧。\n\n{KEYWORD}伤害：{STAT}高压电弧 35 × 3（跨 3 行防空）\n{KEYWORD}来源：{STAT}PvZ DLC 2.0 扩展包"
				: "Discharges high-voltage shield-piercing arcs hitting up to 3 ground or Balloon zombies across 3 lanes.\n\n{KEYWORD}Damage: {STAT}35 Arc x3 (3 Lanes, Anti-Air)\n{KEYWORD}Pack: {STAT}PvZ DLC 2.0 Expansion";
			break;
		case SeedType::SEED_DLC_VINENUT:
			aDescriptionName = aZhDlc
				? "全身缠满尖刺藤蔓的高韧性坚果，被啃咬时反伤 25 点，并持续缓慢回复自身生命值。\n\n{KEYWORD}韧性：{STAT}超高（4500 + 持续回血）\n{KEYWORD}特性：{STAT}被啃反伤 25"
				: "A thorny vine-wrapped nut with 4500 HP that reflects 25 bite damage and slowly regenerates.\n\n{KEYWORD}Toughness: {STAT}Very High (4500 + Regen)\n{KEYWORD}Trait: {STAT}Reflects 25 bite damage";
			break;
		default: break;
		}
	}
	PvzpDrawString(g, aName, 617, 288, Sexy::FONT_DWARVENTODCRAFT18YELLOW, Color::White, DS_ALIGN_CENTER);
	PvzpDrawStringWrapped(g, aDescriptionName, Rect(485, 309, 258, 206), Sexy::FONT_BRIANNETOD12, Color(40, 50, 90), DS_ALIGN_LEFT);

	if (mSelectedSeed != SeedType::SEED_IMITATER)
	{
		const int aActualCost = Plant::GetCost(mSelectedSeed, SEED_NONE);
		std::string aCostStr = PvzpReplaceString(std::format("{{KEYWORD}}{{COST}}:{{STAT}} {}", aActualCost), "{COST}", "[COST]");
		PvzpDrawStringWrapped(g, aCostStr, Rect(485, 520, 134, 50), Sexy::FONT_BRIANNETOD12, Color::White, DS_ALIGN_LEFT);

		std::string aRechargeStr = PvzpReplaceString(
			"{KEYWORD}{WAIT_TIME}: {STAT}{WAIT_TIME_LENGTH}",
			"{WAIT_TIME_LENGTH}",
			aPlantDef.mRefreshTime < 1500 ? "[WAIT_TIME_SHORT]" : aPlantDef.mRefreshTime <= 3000 ? "[WAIT_TIME_LONG]" : "[WAIT_TIME_VERY_LONG]"
		);
		aRechargeStr = PvzpReplaceString(aRechargeStr, "{WAIT_TIME}", "[WAIT_TIME]");
		PvzpDrawStringWrapped(g, aRechargeStr, Rect(600, 520, 139, 50), Sexy::FONT_BRIANNETOD12, Color(40, 50, 90), DS_ALIGN_RIGHT);
	}
}

void AlmanacDialog::DrawZombies(Graphics* g)
{
	g->DrawImage(Sexy::IMAGE_ALMANAC_ZOMBIEBACK, 0, 0);
	PvzpDrawString(g, "[SUBURBAN_ALMANAC_ZOMBIES]", BOARD_WIDTH / 2, 54, Sexy::FONT_DWARVENTODCRAFT24, Color(0, 196, 0), DS_ALIGN_CENTER);

	ZombieType aZombieMouseOn = ZombieHitTest(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY);
	const int aZCount = (mZombieSubPage == 1) ? 15 : NUM_ALMANAC_ZOMBIES;
	for (int i = 0; i < aZCount; i++)
	{
		ZombieType aZombieType = (mZombieSubPage == 1)
			? static_cast<ZombieType>(static_cast<int>(ZombieType::ZOMBIE_DLC_KNIGHT) + i)
			: GetZombieType(i);
		if (mZombieSubPage == 1)
			Zombie::PreloadZombieResources(aZombieType);
		int aPosX, aPosY;
		GetZombiePosition(aZombieType, aPosX, aPosY);
		if (aZombieType != ZombieType::ZOMBIE_INVALID)
		{
			if (mZombieSubPage == 0 && !ZombieIsShown(aZombieType))
				g->DrawImage(Sexy::IMAGE_ALMANAC_ZOMBIEBLANK, aPosX, aPosY);
			else
			{
				g->DrawImage(Sexy::IMAGE_ALMANAC_ZOMBIEWINDOW, aPosX, aPosY);
				if (aZombieType == aZombieMouseOn)
				{
					g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
					g->SetColor(Color(255, 255, 255, 48));
					g->SetColorizeImages(true);
					g->DrawImage(Sexy::IMAGE_ALMANAC_ZOMBIEWINDOW, aPosX, aPosY);
					g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
					g->SetColorizeImages(false);
				}

				ZombieType aZombieTypeToDraw = aZombieType;
				Graphics aZombieGraphics = Graphics(*g);
				aZombieGraphics.SetClipRect(aPosX + 2, aPosY + 2, 72, 72);
				aZombieGraphics.Translate(aPosX + 1, aPosY - 6);
				aZombieGraphics.mScaleX = 0.5f;
				aZombieGraphics.mScaleY = 0.5f;
				switch (aZombieType)
				{
				case ZombieType::ZOMBIE_POLEVAULTER:
					aZombieGraphics.TranslateF(2, -3);
					aZombieTypeToDraw = ZombieType::ZOMBIE_CACHED_POLEVAULTER_WITH_POLE;		break;
				case ZombieType::ZOMBIE_FLAG:			aZombieGraphics.TranslateF(2, 10);	break;
				case ZombieType::ZOMBIE_TRAFFIC_CONE:	aZombieGraphics.TranslateF(0, 12);	break;
				case ZombieType::ZOMBIE_PAIL:			aZombieGraphics.TranslateF(0, 9);		break;
				case ZombieType::ZOMBIE_FOOTBALL:		aZombieGraphics.TranslateF(-15, -1);	break;
				case ZombieType::ZOMBIE_ZAMBONI:		aZombieGraphics.TranslateF(0, 3);		break;
				case ZombieType::ZOMBIE_DOLPHIN_RIDER:	aZombieGraphics.TranslateF(-2, -10);	break;
				case ZombieType::ZOMBIE_POGO:			aZombieGraphics.TranslateF(0, -3);	break;
				case ZombieType::ZOMBIE_GARGANTUAR:		aZombieGraphics.TranslateF(15, 17);	break;
				case ZombieType::ZOMBIE_IMP:			aZombieGraphics.TranslateF(-8, -7);	break;
				case ZombieType::ZOMBIE_BUNGEE:			aZombieGraphics.TranslateF(-4, 3);	break;
				case ZombieType::ZOMBIE_DANCER:			aZombieGraphics.TranslateF(0, 15);	break;
				case ZombieType::ZOMBIE_BACKUP_DANCER:	aZombieGraphics.TranslateF(-4, 20);	break;
				case ZombieType::ZOMBIE_SNORKEL:		aZombieGraphics.TranslateF(-10, 0);	break;
				case ZombieType::ZOMBIE_YETI:			aZombieGraphics.TranslateF(0, 4);		break;
				case ZombieType::ZOMBIE_CATAPULT:		aZombieGraphics.TranslateF(-24, -1);	break;
				case ZombieType::ZOMBIE_BOBSLED:		aZombieGraphics.TranslateF(0, -8);	break;
				case ZombieType::ZOMBIE_LADDER:			aZombieGraphics.TranslateF(0, -3);	break;
				default: break;
				}
				if (ZombieHasSilhouette(aZombieType))
				{
					aZombieGraphics.SetColor(Color(0, 0, 0, 40));
					aZombieGraphics.SetColorizeImages(true);
				}
				mApp->mReanimatorCache->DrawCachedZombie(&aZombieGraphics, 0, 0, aZombieTypeToDraw);
				aZombieGraphics.SetColorizeImages(false);

				g->DrawImage(Sexy::IMAGE_ALMANAC_ZOMBIEWINDOW2, aPosX, aPosY);
				if (aZombieType == aZombieMouseOn)
				{
					g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
					g->SetColor(Color(255, 255, 255, 48));
					g->SetColorizeImages(true);
					g->DrawImage(Sexy::IMAGE_ALMANAC_ZOMBIEWINDOW2, aPosX, aPosY);
					g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
					g->SetColorizeImages(false);
				}
			}
		}
	}

	g->DrawImage(mZombie->mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombie->mZombieType == ZombieType::ZOMBIE_BOBSLED ?
		Sexy::IMAGE_ALMANAC_GROUNDICE : Sexy::IMAGE_ALMANAC_GROUNDDAY, 518, 110);
	if (mZombie && !ZombieHasSilhouette(mZombie->mZombieType))
	{
		Graphics aZombieGraphics = Graphics(*g);
		mZombie->BeginDraw(&aZombieGraphics);
		aZombieGraphics.SetClipRect(-42, -51, 197, 187);
		switch (mZombie->mZombieType)
		{
		case ZombieType::ZOMBIE_ZAMBONI:		aZombieGraphics.TranslateF(-30, 5);		break;
		case ZombieType::ZOMBIE_GARGANTUAR:		aZombieGraphics.TranslateF(0, 40);		break;
		case ZombieType::ZOMBIE_FOOTBALL:		aZombieGraphics.TranslateF(-10, 0);		break;
		case ZombieType::ZOMBIE_BALLOON:		aZombieGraphics.TranslateF(0, -20);		break;
		case ZombieType::ZOMBIE_BUNGEE:			aZombieGraphics.TranslateF(15, 0);		break;
		case ZombieType::ZOMBIE_CATAPULT:		aZombieGraphics.TranslateF(-10, 0);		break;
		case ZombieType::ZOMBIE_BOSS:			aZombieGraphics.TranslateF(-540, -175);	break;
		default: break;
		}
		if (mZombie->mZombieType != ZombieType::ZOMBIE_BUNGEE && mZombie->mZombieType != ZombieType::ZOMBIE_BOSS &&
			mZombie->mZombieType != ZombieType::ZOMBIE_ZAMBONI && mZombie->mZombieType != ZombieType::ZOMBIE_CATAPULT)
			mZombie->DrawShadow(&aZombieGraphics);
		mZombie->Draw(&aZombieGraphics);
	}
	g->DrawImage(Sexy::IMAGE_ALMANAC_ZOMBIECARD, 455, 78);

	const ZombieDefinition& aZombieDef = GetZombieDefinition(mSelectedZombie);
	const bool aIsZhZ = (PvzpStringTranslate("[COST]") != "Cost");
	std::string aName = ZombieHasSilhouette(mSelectedZombie) ? "???" : std::format("[{}]", aZombieDef.mZombieName);
	if (mSelectedZombie == ZombieType::ZOMBIE_DLC_KNIGHT)
		aName = aIsZhZ ? "骑士僵尸" : "Knight Zombie";
	else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_VAMPIRE)
		aName = aIsZhZ ? "吸血鬼僵尸" : "Vampire Zombie";
	else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_LUMBERJACK)
		aName = aIsZhZ ? "伐木工僵尸" : "Lumberjack Zombie";
	else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_SKELETON)
		aName = aIsZhZ ? "骷髅僵尸" : "Skeleton Zombie";
	else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_GIGAFOOTBALL)
		aName = aIsZhZ ? "暗黑橄榄球僵尸" : "Giga-Football Zombie";
	else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_ICEBLOCK)
		aName = aIsZhZ ? "冰块僵尸" : "Iceblock Zombie";
	else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_PHANTOM)
		aName = aIsZhZ ? "幽灵僵尸" : "Phantom Zombie";
	else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_GLADIANTUAR)
		aName = aIsZhZ ? "角斗士巨人" : "Gladiantuar";
	else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_FISHERMAN)
		aName = aIsZhZ ? "渔夫僵尸" : "Fisherman Zombie";
	else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_SCARECROW)
		aName = aIsZhZ ? "稻草人僵尸" : "Scarecrow Zombie";
	else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_LEAFBLOWER)
		aName = aIsZhZ ? "吹叶工僵尸" : "Leafblower Zombie";
	else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_HUNTER)
		aName = aIsZhZ ? "猎人僵尸" : "Hunter Zombie";
	else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_BLITZER)
		aName = aIsZhZ ? "突击橄榄球" : "Blitzer Zombie";
	else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_OLYMPIC)
		aName = aIsZhZ ? "奥运冠军僵尸" : "Olympic Champion";
	else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_BASEBALL)
		aName = aIsZhZ ? "棒球僵尸" : "Baseball Zombie";
	PvzpDrawString(g, aName, 613, 362, Sexy::FONT_DWARVENTODCRAFT18GREENINSET, Color(190, 255, 235, 255), DS_ALIGN_CENTER);

	std::string aDescription;
	DrawStringJustification aAlign;
	if (mSelectedZombie >= ZombieType::ZOMBIE_DLC_KNIGHT && mSelectedZombie <= ZombieType::ZOMBIE_DLC_BASEBALL)
	{
		if (mSelectedZombie == ZombieType::ZOMBIE_DLC_KNIGHT)
		{
			aDescription = aIsZhZ
				? "身披厚重精铁骑士盔甲的强力前排，护甲极高但惧怕磁力菇。\n\n{KEYWORD}韧性：{STAT}极高（2200 铁盔 + 270 本体）\n{KEYWORD}来源：{STAT}PvZ DLC 扩展包"
				: "A heavily armored medieval brute whose iron helm resists massive fire, yet yields to Magnet-shrooms.\n\n{KEYWORD}Toughness: {STAT}Very High (2200 Helm + 270)\n{KEYWORD}Pack: {STAT}PvZ DLC Expansion";
		}
		else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_VAMPIRE)
		{
			aDescription = aIsZhZ
				? "行动迅捷的暗夜猎手，啃咬植物时会吸取生命为自己回血。\n\n{KEYWORD}韧性：{STAT}中等（550）  速度：较快\n{KEYWORD}特性：{STAT}啃咬植物吸血回复"
				: "A swift gothic hunter that drains vitality to heal itself with every bite.\n\n{KEYWORD}Toughness: {STAT}Medium (550)  Speed: Fast\n{KEYWORD}Trait: {STAT}Lifesteal on bite";
		}
		else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_LUMBERJACK)
		{
			aDescription = aIsZhZ
				? "出场手扛原木抵挡直线火力，原木破碎后提斧高速冲锋，挥斧造成双倍啃咬伤害。\n\n{KEYWORD}韧性：{STAT}高（600 原木盾 + 550 护具 + 700 本体）\n{KEYWORD}特性：{STAT}破木持斧提速 + 双倍重斧伤害"
				: "Carries a wooden log shield to block straight shots; once broken, charges fast with double axe damage.\n\n{KEYWORD}Toughness: {STAT}High (600 Log + 550 Armor + 700)\n{KEYWORD}Trait: {STAT}Axe charge + 2x axe damage";
		}
		else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_SKELETON)
		{
			aDescription = aIsZhZ
				? "从墓地成群爬出的敏捷骷髅，虽然脆弱但推进速度极快。\n\n{KEYWORD}韧性：{STAT}低（180）  速度：很快\n{KEYWORD}来源：{STAT}PvZ DLC 扩展包"
				: "A swift bony undead that rushes the lawn in swarms.\n\n{KEYWORD}Toughness: {STAT}Low (180)  Speed: Very Fast\n{KEYWORD}Pack: {STAT}PvZ DLC Expansion";
		}
		else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_GIGAFOOTBALL)
		{
			aDescription = aIsZhZ
				? "身着暗黑重甲的精英橄榄球手，拥有恐怖的 3200 头盔护甲与极快冲锋速度。\n\n{KEYWORD}韧性：{STAT}极高（3200 黑盔 + 270 本体）\n{KEYWORD}速度：{STAT}极快（可被磁力菇吸盔）"
				: "An elite dark-armored juggernaut charging at blazing speed with a massive 3200-HP helmet.\n\n{KEYWORD}Toughness: {STAT}Extreme (3200 Helm + 270)\n{KEYWORD}Speed: {STAT}Very Fast (Magnetizable)";
		}
		else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_ICEBLOCK)
		{
			aDescription = aIsZhZ
				? "头顶厚重坚冰的寒带僵尸，冰块未碎前完全免疫寒冰减速与冻结，但极惧火焰植物。\n\n{KEYWORD}韧性：{STAT}极高（1600 冰盾 + 270 本体）\n{KEYWORD}弱点：{STAT}免疫冰冻，火焰双倍熔化"
				: "Encased in a thick block of ice immune to chill and freeze, but melts twice as fast to fire.\n\n{KEYWORD}Toughness: {STAT}Very High (1600 Ice + 270)\n{KEYWORD}Trait: {STAT}Chill immune, 2x fire weakness";
		}
		else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_PHANTOM)
		{
			aDescription = aIsZhZ
				? "飘浮潜行的暗夜幽灵，身手矫健、推进速度极快，需及时拦截防线。\n\n{KEYWORD}韧性：{STAT}中等（420）  速度：极快\n{KEYWORD}来源：{STAT}PvZ DLC 扩展包"
				: "A swift floating specter that glides rapidly across the lawn toward your defenses.\n\n{KEYWORD}Toughness: {STAT}Medium (420)  Speed: Very Fast\n{KEYWORD}Pack: {STAT}PvZ DLC Expansion";
		}
		else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_GLADIANTUAR)
		{
			aDescription = aIsZhZ
				? "身披古罗马铁面盔与巨斧的角斗场霸主，血甲超厚，重斧挥击威力惊人。\n\n{KEYWORD}韧性：{STAT}超高（800 铁盔 + 3600 本体）\n{KEYWORD}特性：{STAT}巨斧 4× 重击"
				: "A colossal Roman arena titan clad in iron armor with devastating 4x giant axe smashes.\n\n{KEYWORD}Toughness: {STAT}Colossal (800 Helm + 3600)\n{KEYWORD}Trait: {STAT}4x Giant Axe Smash";
		}
		else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_FISHERMAN)
		{
			aDescription = aIsZhZ
				? "手持渔网的狡猾僵尸，每隔数秒远程将前方最右侧植物往右拉拽一格扰乱阵型。\n\n{KEYWORD}韧性：{STAT}中等（520）\n{KEYWORD}特性：{STAT}远程拉拽植物"
				: "Periodically hooks the rightmost plant in his lane and yanks it one tile forward.\n\n{KEYWORD}Toughness: {STAT}Medium (520)\n{KEYWORD}Trait: {STAT}Hooks & pulls plants";
		}
		else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_SCARECROW)
		{
			aDescription = aIsZhZ
				? "由干草与木架扎成的诡异稻草人，体格坚韧且完全免疫寒冰减速与冻结。\n\n{KEYWORD}韧性：{STAT}高（1200）\n{KEYWORD}特性：{STAT}免疫减速与冰冻"
				: "A sturdy straw-stuffed terror that is completely immune to chill and freeze effects.\n\n{KEYWORD}Toughness: {STAT}High (1200)\n{KEYWORD}Trait: {STAT}Immune to Chill & Freeze";
		}
		else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_LEAFBLOWER)
		{
			aDescription = aIsZhZ
				? "背着强力鼓风机的极速突击手，血量较高且推进迅猛，考验防线爆发火力。\n\n{KEYWORD}韧性：{STAT}较高（650）  速度：极快\n{KEYWORD}来源：{STAT}PvZ DLC 2.0 扩展包"
				: "A fast-charging zombie equipped with a backpack blower that rushes down your lawn.\n\n{KEYWORD}Toughness: {STAT}Above Avg (650)  Speed: Very Fast\n{KEYWORD}Pack: {STAT}PvZ DLC 2.0 Expansion";
		}
		else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_HUNTER)
		{
			aDescription = aIsZhZ
				? "久经严寒考验的荒野猎人，身披厚实皮帽棉袄，完全免疫寒冰减速与冻结。\n\n{KEYWORD}韧性：{STAT}较高（650）\n{KEYWORD}特性：{STAT}免疫寒冰减速与冻结"
				: "A frost-hardened wilderness tracker completely immune to chill and freeze effects.\n\n{KEYWORD}Toughness: {STAT}Above Avg (650)\n{KEYWORD}Trait: {STAT}Immune to Chill & Freeze";
		}
		else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_BLITZER)
		{
			aDescription = aIsZhZ
				? "身穿尖刺战甲的闪电突击橄榄球手，头盔极厚且冲刺速度冠绝全场（可被磁力菇吸盔）。\n\n{KEYWORD}韧性：{STAT}极高（1800 头盔 + 350 本体）\n{KEYWORD}速度：{STAT}极快（可被磁力菇吸盔）"
				: "A spiked blitzing linebacker with blazing sprint speed and a 1800-HP magnetizable helmet.\n\n{KEYWORD}Toughness: {STAT}Very High (1800 Helm + 350)\n{KEYWORD}Speed: {STAT}Blazing (Magnetizable)";
		}
		else if (mSelectedZombie == ZombieType::ZOMBIE_DLC_OLYMPIC)
		{
			aDescription = aIsZhZ
				? "挂着金牌的田径短跑健将，体格强悍且奔袭速度极快，极易撕裂薄弱防线。\n\n{KEYWORD}韧性：{STAT}高（900）  速度：极快\n{KEYWORD}来源：{STAT}PvZ DLC 2.0 扩展包"
				: "A gold-medal undead sprinter combining 900 HP toughness with relentless high-speed dashes.\n\n{KEYWORD}Toughness: {STAT}High (900)  Speed: Very Fast\n{KEYWORD}Pack: {STAT}PvZ DLC 2.0 Expansion";
		}
		else
		{
			aDescription = aIsZhZ
				? "戴着头盔挥舞球棒的强力击球手，护甲扎实且挥棒攻击力比普通啃咬高出 50%。\n\n{KEYWORD}韧性：{STAT}高（700 护甲 + 300 本体）\n{KEYWORD}特性：{STAT}1.5× 重击伤害"
				: "A batting-helmeted slugger with 700 armor whose bat swings deal 1.5x normal bite damage.\n\n{KEYWORD}Toughness: {STAT}High (700 Armor + 300)\n{KEYWORD}Trait: {STAT}1.5x Heavy Swing";
		}
		aAlign = DS_ALIGN_LEFT;
	}
	else if (ZombieHasDescription(mSelectedZombie))
	{
		aDescription = PvzpStringTranslate(std::format("[{}_DESCRIPTION]", aZombieDef.mZombieName));
		const bool aIsZhUi = (PvzpStringTranslate("[COST]") != "Cost");
		if (mApp && mApp->mIs95Mode)
		{
			const char* aZNote95 = nullptr;
			if (aIsZhUi)
			{
				switch (mSelectedZombie)
				{
				case ZombieType::ZOMBIE_TRAFFIC_CONE: aZNote95 = "\n[95版] 路障护甲强化至550。"; break;
				case ZombieType::ZOMBIE_PAIL:         aZNote95 = "\n[95版] 铁桶护甲强化至1400。"; break;
				case ZombieType::ZOMBIE_POLEVAULTER:  aZNote95 = "\n[95版] 本体700血，助跑速度大幅加快。"; break;
				case ZombieType::ZOMBIE_FLAG:         aZNote95 = "\n[95版] 疯狗铁桶：1400铁桶护甲 + 1.45倍移速。"; break;
				case ZombieType::ZOMBIE_DOOR:         aZNote95 = "\n[95版] 桶钢门：1400铁门 + 1400铁桶双重防护。"; break;
				case ZombieType::ZOMBIE_LADDER:       aZNote95 = "\n[95版] 梯子盾牌强化至750。"; break;
				case ZombieType::ZOMBIE_NEWSPAPER:    aZNote95 = "\n[95版] 1200报/720血，破报挡伤+4倍狂暴！"; break;
				case ZombieType::ZOMBIE_FOOTBALL:     aZNote95 = "\n[95版] 2800甲，防磁力菇与大嘴花生吞。"; break;
				default: break;
				}
			}
			else
			{
				switch (mSelectedZombie)
				{
				case ZombieType::ZOMBIE_TRAFFIC_CONE: aZNote95 = "\n[95 Ed] Cone armor buffed to 550."; break;
				case ZombieType::ZOMBIE_PAIL:         aZNote95 = "\n[95 Ed] Bucket armor buffed to 1400."; break;
				case ZombieType::ZOMBIE_POLEVAULTER:  aZNote95 = "\n[95 Ed] 700 HP + 1.25x sprint speed."; break;
				case ZombieType::ZOMBIE_FLAG:         aZNote95 = "\n[95 Ed] 1400 bucket armor + 1.45x speed."; break;
				case ZombieType::ZOMBIE_DOOR:         aZNote95 = "\n[95 Ed] 1400 door + 1400 bucket armor."; break;
				case ZombieType::ZOMBIE_LADDER:       aZNote95 = "\n[95 Ed] Ladder shield buffed to 750."; break;
				case ZombieType::ZOMBIE_NEWSPAPER:    aZNote95 = "\n[95 Ed] 1200/720 HP, break blocks hit + 4x rage!"; break;
				case ZombieType::ZOMBIE_FOOTBALL:     aZNote95 = "\n[95 Ed] 2800 helm, Magnet & Chomper immune."; break;
				default: break;
				}
			}
			if (aZNote95) { aDescription += "{NORMAL}"; aDescription += aZNote95; }
		}
		else if (mApp && mApp->mIsRandomMode)
		{
			aDescription += aIsZhUi
				? "{NORMAL}\n[随机版] 常规波次25%随机变异，击杀20%掉盲盒。"
				: "{NORMAL}\n[Random] 25% wave mutation; 20% mystery drop.";
		}
		else if (mApp && mApp->mIsBetaMode)
		{
			const char* aZNoteBeta = nullptr;
			if (aIsZhUi)
			{
				switch (mSelectedZombie)
				{
				case ZombieType::ZOMBIE_TRAFFIC_CONE:   aZNoteBeta = "\n[Beta] 路障550且移速+15%。"; break;
				case ZombieType::ZOMBIE_PAIL:           aZNoteBeta = "\n[Beta] 铁桶1500且移速+15%。"; break;
				case ZombieType::ZOMBIE_NEWSPAPER:      aZNoteBeta = "\n[Beta] 报纸大幅强化，破报3倍啃咬！"; break;
				case ZombieType::ZOMBIE_FOOTBALL:       aZNoteBeta = "\n[Beta] 重甲头盔与移速强化。"; break;
				case ZombieType::ZOMBIE_JACK_IN_THE_BOX:aZNoteBeta = "\n[Beta] 血量≤35%时强制提前自爆！"; break;
				case ZombieType::ZOMBIE_ZAMBONI:        aZNoteBeta = "\n[Beta] 冰车血量强化至1750。"; break;
				case ZombieType::ZOMBIE_GARGANTUAR:     aZNoteBeta = "\n[Beta] 血量强化至4000(红眼7500)。"; break;
				default: break;
				}
			}
			else
			{
				switch (mSelectedZombie)
				{
				case ZombieType::ZOMBIE_TRAFFIC_CONE:   aZNoteBeta = "\n[Beta] 550 cone + 15% faster."; break;
				case ZombieType::ZOMBIE_PAIL:           aZNoteBeta = "\n[Beta] 1500 bucket + 15% faster."; break;
				case ZombieType::ZOMBIE_NEWSPAPER:      aZNoteBeta = "\n[Beta] Reinforced paper + 3x rage bite."; break;
				case ZombieType::ZOMBIE_FOOTBALL:       aZNoteBeta = "\n[Beta] Reinforced helmet & pressure."; break;
				case ZombieType::ZOMBIE_JACK_IN_THE_BOX:aZNoteBeta = "\n[Beta] Pops early at <=35% HP!"; break;
				case ZombieType::ZOMBIE_ZAMBONI:        aZNoteBeta = "\n[Beta] Buffed to 1750 HP."; break;
				case ZombieType::ZOMBIE_GARGANTUAR:     aZNoteBeta = "\n[Beta] Buffed to 4000 HP (Giga 7500)."; break;
				default: break;
				}
			}
			if (aZNoteBeta) { aDescription += "{NORMAL}"; aDescription += aZNoteBeta; }
		}
		aAlign = DS_ALIGN_LEFT;
	}
	else
	{
		aDescription = "[NOT_ENCOUNTERED_YET]";
		aAlign = DS_ALIGN_CENTER_VERTICAL_MIDDLE;
	}
	for (PvzpStringListFormat& aFormat : gLawnStringFormats)
	{
		if (TestBit(aFormat.mFormatFlags, PvzpStringFormatFlag::PVZP_FORMAT_HIDE_UNTIL_MAGNETSHROOM))
		{
			if (mApp->HasSeedType(SeedType::SEED_MAGNETSHROOM))
			{
				aFormat.mNewColor.mAlpha = 255;
				aFormat.mLineSpacingOffset = 0;
			}
			else
			{
				aFormat.mNewColor.mAlpha = 0;
				aFormat.mLineSpacingOffset = -17;
			}
		}
	}
	// todo: fix stuff that have another formatter after them, ex: "{KEYWORD}Weakness:{STAT} fume-shroom{METAL} and magnet-shroom{KEYWORD}" (magnet-shroom will show with the {KEYWORD} colors)
	PvzpDrawStringWrapped(g, aDescription, Rect(484, mSelectedZombie == ZombieType::ZOMBIE_ZAMBONI ? 372 : 377, 258, 170), Sexy::FONT_BRIANNETOD12, Color(40, 50, 90), aAlign);
}

void AlmanacDialog::Draw(Graphics* g)
{
	g->SetLinearBlend(true);
	switch (mOpenPage)
	{
	case AlmanacPage::ALMANAC_PAGE_INDEX:	DrawIndex(g);	break;
	case AlmanacPage::ALMANAC_PAGE_PLANTS:	DrawPlants(g);	break;
	case AlmanacPage::ALMANAC_PAGE_ZOMBIES:	DrawZombies(g);	break;
	}

	for (const std::unique_ptr<Zombie>& aZombie : mZombiePerfTest)
	{
		if (aZombie)
		{
			Graphics aTestGraphics = Graphics(*g);
			aZombie->Draw(&aTestGraphics);
		}
	}

	mCloseButton->Draw(g);
	mIndexButton->Draw(g);
	mPlantButton->Draw(g);
	mZombieButton->Draw(g);
	if (mDlcPlantsButton) mDlcPlantsButton->Draw(g);
}

void AlmanacDialog::GetSeedPosition(SeedType theSeedType, int& x, int& y)
{
	if (theSeedType == SeedType::SEED_IMITATER)
		x = 20, y = 23;
	else if (theSeedType >= SeedType::SEED_DLC_FIREPEA && theSeedType <= SeedType::SEED_DLC_VINENUT)
	{
		int aIdx = static_cast<int>(theSeedType) - static_cast<int>(SeedType::SEED_DLC_FIREPEA);
		x = (aIdx % 8) * 52 + 26;
		y = (aIdx / 8) * 78 + 92;
	}
	else
	{
		x = theSeedType % 8 * 52 + 26;
		y = theSeedType / 8 * 78 + 92;
	}
}

SeedType AlmanacDialog::SeedHitTest(int x, int y)
{
	if (mMouseVisible && mOpenPage == AlmanacPage::ALMANAC_PAGE_PLANTS)
	{
		if (mPlantSubPage == 1)
		{
			for (int i = 0; i < 24; ++i)
			{
				SeedType aSeedType = static_cast<SeedType>(static_cast<int>(SeedType::SEED_DLC_FIREPEA) + i);
				int aSeedX, aSeedY;
				GetSeedPosition(aSeedType, aSeedX, aSeedY);
				if (Rect(aSeedX, aSeedY, SEED_PACKET_WIDTH, SEED_PACKET_HEIGHT).Contains(x, y))
					return aSeedType;
			}
			return SeedType::SEED_NONE;
		}
		for (SeedType aSeedType = SeedType::SEED_PEASHOOTER; aSeedType < NUM_ALMANAC_SEEDS; aSeedType = (SeedType)(aSeedType + 1))
		{
			if (mApp->HasSeedType(aSeedType))
			{
				int aSeedX, aSeedY;
				GetSeedPosition(aSeedType, aSeedX, aSeedY);
				Rect aSeedRect = aSeedType == SeedType::SEED_IMITATER ? Rect(aSeedX, aSeedY, 34, 46) : Rect(aSeedX, aSeedY, SEED_PACKET_WIDTH, SEED_PACKET_HEIGHT);
				if (aSeedRect.Contains(x, y)) return aSeedType;
			}
		}
	}
	return SeedType::SEED_NONE;
}

bool AlmanacDialog::ZombieHasSilhouette(ZombieType theZombieType)
{
	// only the Yeti can be a silhouette, and not once it can spawn
	if (theZombieType != ZombieType::ZOMBIE_YETI || mApp->CanSpawnYetis())
		return false;

	// the silhouette shows once adventure is finished or the Yeti's debut level is passed
	return mApp->HasFinishedAdventure() || mApp->mPlayerInfo->GetLevel() > GetZombieDefinition(ZombieType::ZOMBIE_YETI).mStartingLevel;
}

bool AlmanacDialog::ZombieIsShown(ZombieType theZombieType)
{
	// trial mode only shows zombies up to the Snorkel Zombie
	if (mApp->IsTrialStageLocked() && theZombieType > ZombieType::ZOMBIE_SNORKEL)
		return false;

	// the Yeti is shown once it can spawn, or earlier as a silhouette
	if (theZombieType == ZombieType::ZOMBIE_YETI)
		return mApp->CanSpawnYetis() || ZombieHasSilhouette(ZombieType::ZOMBIE_YETI);

	// zombies encountered in adventure mode
	if (theZombieType <= ZombieType::ZOMBIE_BOSS)
	{
		// once adventure is finished, every zombie is shown
		if (mApp->HasFinishedAdventure())
			return true;

		int aLevel = mApp->mPlayerInfo->GetLevel();
		int aStart = GetZombieDefinition(theZombieType).mStartingLevel;
		// must have reached the zombie's debut level; spawn-only zombies also require passing it or defeating the zombie once
		return aStart <= aLevel && (aStart != aLevel || !Board::IsZombieTypeSpawnedOnly(theZombieType) || gZombieDefeated[theZombieType]);
	}

	return false;
}

bool AlmanacDialog::ZombieHasDescription(ZombieType theZombieType)
{
	int aLevel = mApp->mPlayerInfo->GetLevel();
	int aStart = GetZombieDefinition(theZombieType).mStartingLevel;

	if (theZombieType == ZombieType::ZOMBIE_YETI)
	{
		// no description until the Yeti can spawn
		if (!mApp->CanSpawnYetis())
			return false;
		// from the third playthrough on, the description always shows
		if (mApp->mPlayerInfo->mFinishedAdventure >= 2)
			return true;
	}
	// other zombies always show their description once adventure is finished
	else if (mApp->HasFinishedAdventure())
		return true;

	// otherwise require reaching the zombie's debut level, plus passing it or defeating the zombie
	return aStart <= aLevel && (aStart != aLevel || gZombieDefeated[theZombieType]);
}

void AlmanacDialog::GetZombiePosition(ZombieType theZombieType, int& x, int& y)
{
	if (theZombieType == ZombieType::ZOMBIE_BOSS)
		x = 192, y = 486;
	else if (theZombieType >= ZombieType::ZOMBIE_DLC_KNIGHT && theZombieType <= ZombieType::ZOMBIE_DLC_BASEBALL)
	{
		int aIdx = static_cast<int>(theZombieType) - static_cast<int>(ZombieType::ZOMBIE_DLC_KNIGHT);
		x = (aIdx % 5) * 85 + 22;
		y = (aIdx / 5) * 80 + 86;
	}
	else
	{
		x = theZombieType % 5 * 85 + 22;
		y = theZombieType / 5 * 80 + 86;
	}
}

ZombieType AlmanacDialog::ZombieHitTest(int x, int y)
{
	if (mMouseVisible && mOpenPage == AlmanacPage::ALMANAC_PAGE_ZOMBIES)
	{
		if (mZombieSubPage == 1)
		{
			for (int i = 0; i < 15; ++i)
			{
				ZombieType aZombieType = static_cast<ZombieType>(static_cast<int>(ZombieType::ZOMBIE_DLC_KNIGHT) + i);
				int aZombieX, aZombieY;
				GetZombiePosition(aZombieType, aZombieX, aZombieY);
				if (Rect(aZombieX, aZombieY, 76, 76).Contains(x, y))
					return aZombieType;
			}
			return ZombieType::ZOMBIE_INVALID;
		}
		for (int i = 0; i < NUM_ALMANAC_ZOMBIES; i++)
		{
			ZombieType aZombieType = GetZombieType(i);
			if (aZombieType != ZombieType::ZOMBIE_INVALID && ZombieIsShown(aZombieType))
			{
				int aZombieX, aZombieY;
				GetZombiePosition(aZombieType, aZombieX, aZombieY);
				if (Rect(aZombieX, aZombieY, 76, 76).Contains(x, y))
					return aZombieType;
			}
		}
	}
	return ZombieType::ZOMBIE_INVALID;
}

void AlmanacDialog::MouseUp([[maybe_unused]] int x, [[maybe_unused]] int y, [[maybe_unused]] int theClickCount)
{
	if (mPlantButton->IsMouseOver())		SetPage(ALMANAC_PAGE_PLANTS);
	else if (mZombieButton->IsMouseOver())	SetPage(ALMANAC_PAGE_ZOMBIES);
	else if (mCloseButton->IsMouseOver())	mApp->KillAlmanacDialog();
	else if (mIndexButton->IsMouseOver())	SetPage(ALMANAC_PAGE_INDEX);
	else if (mDlcPlantsButton && !mDlcPlantsButton->mDisabled && mDlcPlantsButton->IsMouseOver())
	{
		const bool aIsZh = (PvzpStringTranslate("[COST]") != "Cost");
		if (mOpenPage == AlmanacPage::ALMANAC_PAGE_PLANTS)
		{
			mPlantSubPage = (mPlantSubPage == 0) ? 1 : 0;
			mDlcPlantsButton->SetLabel(mPlantSubPage == 0
				? (aIsZh ? "DLC 植物 (24)" : "DLC Plants (24)")
				: (aIsZh ? "原版植物" : "Vanilla Plants"));
			mSelectedSeed = (mPlantSubPage == 1) ? SeedType::SEED_DLC_FIREPEA : SeedType::SEED_PEASHOOTER;
			SetupPlant();
		}
		else if (mOpenPage == AlmanacPage::ALMANAC_PAGE_ZOMBIES)
		{
			mZombieSubPage = (mZombieSubPage == 0) ? 1 : 0;
			mDlcPlantsButton->SetLabel(mZombieSubPage == 0
				? (aIsZh ? "DLC 僵尸 (15)" : "DLC Zombies (15)")
				: (aIsZh ? "原版僵尸" : "Vanilla Zombies"));
			mSelectedZombie = (mZombieSubPage == 1) ? ZombieType::ZOMBIE_DLC_KNIGHT : ZombieType::ZOMBIE_NORMAL;
			SetupZombie();
		}
	}
}

void AlmanacDialog::MouseDown(int x, int y, [[maybe_unused]] int theClickCount)
{
	if (mPlantButton->IsMouseOver() || mCloseButton->IsMouseOver() || mIndexButton->IsMouseOver() ||
		(mDlcPlantsButton && !mDlcPlantsButton->mDisabled && mDlcPlantsButton->IsMouseOver()))
		mApp->PlaySample(Sexy::SOUND_TAP);
	if (mZombieButton->IsMouseOver())
		mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);

	SeedType aSeedType = SeedHitTest(x, y);
	if (aSeedType != SeedType::SEED_NONE && aSeedType != mSelectedSeed)
	{
		mSelectedSeed = aSeedType;
		SetupPlant();
		mApp->PlaySample(Sexy::SOUND_TAP);
	}
	ZombieType aZombieType = ZombieHitTest(x, y);
	if (aZombieType != ZombieType::ZOMBIE_INVALID && aZombieType != mSelectedZombie)
	{
		mSelectedZombie = aZombieType;
		SetupZombie();
		mApp->PlaySample(Sexy::SOUND_TAP);
	}
}

void AlmanacDialog::KeyDown(KeyCode theKey)
{
	if (theKey == KeyCode::KEYCODE_ESCAPE)
	{
		if (mOpenPage == AlmanacPage::ALMANAC_PAGE_INDEX)
			mApp->KillAlmanacDialog();
		else
			SetPage(AlmanacPage::ALMANAC_PAGE_INDEX);
		return;
	}

	LawnDialog::KeyDown(theKey);
}

void AlmanacInitForPlayer()
{
	for (int i = 0; i < ZombieType::NUM_ZOMBIE_TYPES; i++)
		gZombieDefeated[i] = false;
}

void AlmanacPlayerDefeatedZombie(ZombieType theZombieType)
{
	gZombieDefeated[theZombieType] = true;
}
