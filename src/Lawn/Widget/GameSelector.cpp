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

#include "../Board.h"
#include "../LawnCommon.h"
#include "../../PvzpLib/PvzpLog.h"
#include "GameButton.h"
#include "StoreScreen.h"
#include "ZombatarWidget.h"
#include "../ZenGarden.h"
#include "GameSelector.h"
#include "../../LawnApp.h"
#include "AlmanacDialog.h"
#include "../../Resources.h"
#include "../System/Music.h"
#include "../ToolTipWidget.h"
#include "../../GameConstants.h"
#include "../System/PlayerInfo.h"
#include "../System/ProfileMgr.h"
#include "../System/TypingCheck.h"
#include "../../PvzpLib/PvzpFoley.h"
#include "../../PvzpLib/PvzpDebug.h"
#include "graphics/Font.h"
#include "graphics/GLInterface.h"
#include "graphics/MemoryImage.h"
#include "imagelib/ImageLib.h"
#include "../../SexyAppFramework/FileSystem.h"
#include "../../PvzpLib/Reanimator.h"
#include <SDL3/SDL.h>
#include <cstring>
#include <filesystem>
#include <fstream>
#include "../../PvzpLib/PvzpParticle.h"
#include "widget/Dialog.h"
#include "widget/WidgetManager.h"
#include <algorithm>
#include <format>
#include <memory>
#include "graphics/Graphics.h"

namespace
{
bool IsChineseUiActiveForSelector()
{
	std::filesystem::path aResDir = Sexy::PathFromU8(Sexy::GetResourceFolder());
	if (aResDir.empty())
		aResDir = std::filesystem::current_path();
	std::error_code ec;
	if (std::filesystem::is_directory(aResDir / "hd2x" / "data", ec))
		return true;
	if (std::filesystem::is_directory(aResDir / "hd2x" / "data_zh", ec))
		return false;
	std::ifstream aIn(aResDir / "properties" / "pvz-portable.xml", std::ios::binary);
	if (aIn)
	{
		std::string aContent((std::istreambuf_iterator<char>(aIn)), std::istreambuf_iterator<char>());
		if (aContent.find("OPTIONS_MUSIC_LABEL") != std::string::npos && aContent.find("\xE9\x9F\xB3\xE4\xB9\x90") != std::string::npos)
			return true;
	}
	return false;
}
} // namespace

class ModeSignWidget : public Sexy::Widget
{
public:
	GameSelector* mOwner;
	bool mHover = false;
	bool mDown = false;
	std::unique_ptr<Sexy::MemoryImage> mPlankNormal;
	std::unique_ptr<Sexy::MemoryImage> mPlankPress;

	std::unique_ptr<Sexy::MemoryImage> LoadPlankImage(const char* theRelPath)
	{
		std::filesystem::path aBaseDir;
		if (const char* aSdlBase = SDL_GetBasePath())
			aBaseDir = Sexy::PathFromU8(aSdlBase);
		else
			aBaseDir = std::filesystem::current_path();
		std::filesystem::path aPath = aBaseDir / Sexy::PathFromU8(theRelPath);
		std::error_code ec;
		if (!std::filesystem::is_regular_file(aPath, ec))
			return nullptr;
		std::unique_ptr<ImageLib::Image> aSrc(ImageLib::GetImage(Sexy::PathToU8(aPath), false));
		if (!aSrc || aSrc->GetWidth() <= 0 || aSrc->GetHeight() <= 0 || !aSrc->GetBits())
			return nullptr;
		auto aImg = std::make_unique<Sexy::MemoryImage>(mOwner->mApp);
		aImg->Create(aSrc->GetWidth(), aSrc->GetHeight());
		std::memcpy(aImg->GetBits(), aSrc->GetBits(),
			static_cast<size_t>(aSrc->GetWidth()) * static_cast<size_t>(aSrc->GetHeight()) * sizeof(uint32_t));
		aImg->mHasAlpha = true;
		aImg->BitsChanged();
		return aImg;
	}

	explicit ModeSignWidget(GameSelector* theOwner) : mOwner(theOwner)
	{
		mVisible = false;
		mMouseVisible = false;
		mDoFinger = true;
		mClip = false;
		Resize(36, 252, 268, 46);
		mPlankNormal = LoadPlankImage("hd2x/images/SelectorScreen_WoodSign4.png");
		mPlankPress = LoadPlankImage("hd2x/images/SelectorScreen_WoodSign4_press.png");
	}

	void MouseEnter() override
	{
		Widget::MouseEnter();
		if (!mHover)
		{
			mHover = true;
			if (mOwner->mSlideCounter == 0 && !mOwner->mModeConsoleOpen)
				mOwner->mApp->PlayFoley(FoleyType::FOLEY_BLEEP);
			MarkDirty();
		}
	}

	void MouseMove(int x, int y) override
	{
		(void)x;
		(void)y;
		if (!mHover)
		{
			mHover = true;
			if (mOwner->mSlideCounter == 0 && !mOwner->mModeConsoleOpen)
				mOwner->mApp->PlayFoley(FoleyType::FOLEY_BLEEP);
			MarkDirty();
		}
	}

	void MouseLeave() override
	{
		Widget::MouseLeave();
		if (mHover || mDown)
		{
			mHover = false;
			mDown = false;
			MarkDirty();
		}
	}

	void MouseDown(int x, int y, int theClickCount) override
	{
		(void)x;
		(void)y;
		(void)theClickCount;
		if (mOwner->mSlideCounter > 0)
			return;
		mDown = true;
		mOwner->mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);
		MarkDirty();
	}

	void MouseUp(int x, int y, int theClickCount) override
	{
		(void)theClickCount;
		if (!mDown)
			return;
		mDown = false;
		MarkDirty();
		if (mOwner->mSlideCounter > 0)
			return;
		if (x >= 0 && x < mWidth && y >= 0 && y < mHeight)
			mOwner->SetModeConsoleOpen(true);
	}

	void Draw(Sexy::Graphics* g) override
	{
		if (!mVisible)
			return;

		const bool aActive = mHover || mDown;
		Sexy::MemoryImage* aPlank = (aActive && mPlankPress) ? mPlankPress.get() : mPlankNormal.get();
		if (aPlank)
		{
			g->SetLinearBlend(true);
			g->DrawImage(aPlank, Rect(0, 0, mWidth, mHeight), Rect(0, 0, aPlank->mWidth, aPlank->mHeight));
		}
		else
		{
			g->SetColor(Color(28, 18, 11, 255));
			g->FillRect(0, 4, mWidth, mHeight - 8);
			g->SetColor(aActive ? Color(148, 106, 64, 255) : Color(120, 84, 50, 255));
			g->FillRect(2, 6, mWidth - 4, mHeight - 12);
		}

		const int aMode = mOwner->GetCurrentRuleMode();
		int aHardCount = 0;
		for (int i = 0; i < 16; ++i)
		{
			if ((mOwner->mApp->mBetaHardFlags & (1u << i)) != 0)
				++aHardCount;
		}

		std::string aText;
		if (mOwner->mIsChineseUi)
		{
			if (aMode == 1) aText = "模式：95版";
			else if (aMode == 2) aText = "模式：随机版";
			else if (aMode == 3) aText = aHardCount > 0 ? ("模式：Beta版 +" + std::to_string(aHardCount)) : "模式：Beta版";
			else aText = "模式：原版";
		}
		else
		{
			if (aMode == 1) aText = "Mode: 95 Ed.";
			else if (aMode == 2) aText = "Mode: Random";
			else if (aMode == 3) aText = aHardCount > 0 ? ("Mode: Beta +" + std::to_string(aHardCount)) : "Mode: Beta";
			else aText = "Mode: Classic";
		}

		auto* aFont = Sexy::FONT_BRIANNETOD16 ? Sexy::FONT_BRIANNETOD16 : Sexy::FONT_DWARVENTODCRAFT18;
		Color aTextCol = aActive
			? Color(145, 255, 110)
			: ((aMode != 0) ? Color(255, 236, 124) : Color(240, 234, 216));
		const int aSinkY = mDown ? 2 : (mHover ? 1 : 0);
		PvzpDrawString(g, aText, mWidth / 2 + 1, mHeight / 2 + 5 + aSinkY, aFont, Color(34, 24, 16, 210), DrawStringJustification::DS_ALIGN_CENTER);
		PvzpDrawString(g, aText, mWidth / 2, mHeight / 2 + 4 + aSinkY, aFont, aTextCol, DrawStringJustification::DS_ALIGN_CENTER);
	}
};

class ModeConsoleOverlay : public Sexy::Widget
{
public:
	GameSelector* mOwner;
	int mActiveTab = 0; // 0 = Modes & Beta, 1 = QoL & Quick-Play
	int mHoverTab = -1;
	int mHoverMode = -1;
	int mHoverHard = -1;
	int mHoverQol = -1;
	int mHoverQuickLvl = -1; // 1..50
	int mHoverBtn = 0; // 0=none, 1=reset, 2=done
	Sexy::Rect mPanelRect;
	Sexy::Rect mTabRects[2];
	Sexy::Rect mModeRects[4];
	Sexy::Rect mQolRects[5];
	Sexy::Rect mFontRect;
	Sexy::Rect mResetRect;
	Sexy::Rect mDoneRect;

	static constexpr int kModeCount = 4;
	static constexpr int kHardCount = 16;
	static constexpr int kLeftRows = 8; // HardA..HardH
	static constexpr int kHardTopY = 214;
	static constexpr int kHardRowH = 33;

	explicit ModeConsoleOverlay(GameSelector* theOwner) : mOwner(theOwner)
	{
		mVisible = false;
		mMouseVisible = false;
		Resize(0, 0, BOARD_WIDTH, BOARD_HEIGHT);
		mPanelRect = Rect(82, 48, 636, 504);
		mTabRects[0] = Rect(84, 50, 316, 40);
		mTabRects[1] = Rect(400, 50, 316, 40);
		const int aColW = 142;
		const int aRowH = 34;
		for (int i = 0; i < kModeCount; ++i)
			mModeRects[i] = Rect(102 + i * 150, 108, aColW, aRowH);
		mQolRects[0] = Rect(100, 108, 296, 36);
		mQolRects[1] = Rect(406, 108, 294, 36);
		mQolRects[2] = Rect(100, 148, 296, 36);
		mQolRects[3] = Rect(406, 148, 294, 36);
		mQolRects[4] = Rect(100, 190, 600, 34);
		mFontRect = Rect(100, 498, 214, 36);
		if (mOwner->mIsChineseUi)
		{
			mResetRect = Rect(332, 498, 175, 36);
			mDoneRect = Rect(525, 498, 175, 36);
		}
		else
		{
			mResetRect = Rect(215, 498, 165, 36);
			mDoneRect = Rect(420, 498, 165, 36);
		}
	}

	static uint32_t FlagForRow(int theRow)
	{
		static constexpr uint32_t kFlags[kHardCount] = {
			LawnApp::BETA_HARD_A,
			LawnApp::BETA_HARD_B,
			LawnApp::BETA_HARD_C,
			LawnApp::BETA_HARD_D,
			LawnApp::BETA_HARD_E,
			LawnApp::BETA_HARD_F,
			LawnApp::BETA_HARD_G,
			LawnApp::BETA_HARD_H,
			LawnApp::BETA_OPT_SUN,
			LawnApp::BETA_OPT_LAZY,
			LawnApp::BETA_OPT_FAST,
			LawnApp::BETA_OPT_VALUE,
			LawnApp::BETA_OPT_WORTH,
			LawnApp::BETA_OPT_GLOVE,
			LawnApp::BETA_OPT_EXMODE,
			LawnApp::BETA_HARD_EX
		};
		return (theRow >= 0 && theRow < kHardCount) ? kFlags[theRow] : 0u;
	}

	Sexy::Rect RectForHard(int theIdx) const
	{
		if (theIdx < kLeftRows)
			return Rect(mPanelRect.mX + 18, kHardTopY + theIdx * kHardRowH, 298, kHardRowH);
		int aRightRow = theIdx - kLeftRows;
		return Rect(mPanelRect.mX + 324, kHardTopY + aRightRow * kHardRowH, 294, kHardRowH);
	}

	int HitTestMode(int x, int y) const
	{
		for (int i = 0; i < kModeCount; ++i)
		{
			if (mModeRects[i].Contains(x, y))
				return i;
		}
		return -1;
	}

	int HitTestHard(int x, int y) const
	{
		for (int i = 0; i < kHardCount; ++i)
		{
			if (RectForHard(i).Contains(x, y))
				return i;
		}
		return -1;
	}

	Sexy::Rect RectForQuickLevel(int theLevel) const
	{
		int aIdx = theLevel - 1;
		int aArea = aIdx / 10; // 0..4
		int aStage = aIdx % 10; // 0..9
		return Rect(168 + aStage * 53, 266 + aArea * 42, 48, 34);
	}

	int HitTestTab(int x, int y) const
	{
		for (int i = 0; i < 2; ++i)
		{
			if (mTabRects[i].Contains(x, y))
				return i;
		}
		return -1;
	}

	int HitTestQol(int x, int y) const
	{
		for (int i = 0; i < 5; ++i)
		{
			if (mQolRects[i].Contains(x, y))
				return i;
		}
		return -1;
	}

	int HitTestQuickLevel(int x, int y) const
	{
		for (int lvl = 1; lvl <= 50; ++lvl)
		{
			if (RectForQuickLevel(lvl).Contains(x, y))
				return lvl;
		}
		return -1;
	}

	void MouseMove(int x, int y) override
	{
		int aTab = HitTestTab(x, y);
		int aMode = (mActiveTab == 0) ? HitTestMode(x, y) : -1;
		int aHard = (mActiveTab == 0) ? HitTestHard(x, y) : -1;
		int aQol = (mActiveTab == 1) ? HitTestQol(x, y) : -1;
		int aQuick = (mActiveTab == 1) ? HitTestQuickLevel(x, y) : -1;
		int aBtn = (mOwner->mIsChineseUi && mFontRect.Contains(x, y)) ? 3
			: (mResetRect.Contains(x, y) ? 1 : (mDoneRect.Contains(x, y) ? 2 : 0));
		mDoFinger = (aTab >= 0 || aMode >= 0 || aHard >= 0 || aQol >= 0 || aQuick > 0 || aBtn != 0);
		if (aTab != mHoverTab || aMode != mHoverMode || aHard != mHoverHard ||
			aQol != mHoverQol || aQuick != mHoverQuickLvl || aBtn != mHoverBtn)
		{
			mHoverTab = aTab;
			mHoverMode = aMode;
			mHoverHard = aHard;
			mHoverQol = aQol;
			mHoverQuickLvl = aQuick;
			mHoverBtn = aBtn;
			MarkDirty();
		}
	}

	void MouseLeave() override
	{
		mDoFinger = false;
		if (mHoverTab != -1 || mHoverMode != -1 || mHoverHard != -1 ||
			mHoverQol != -1 || mHoverQuickLvl != -1 || mHoverBtn != 0)
		{
			mHoverTab = -1;
			mHoverMode = -1;
			mHoverHard = -1;
			mHoverQol = -1;
			mHoverQuickLvl = -1;
			mHoverBtn = 0;
			MarkDirty();
		}
	}

	void MouseDown(int x, int y, int theClickCount) override
	{
		(void)theClickCount;
		int aTab = HitTestTab(x, y);
		if (aTab >= 0)
		{
			if (aTab != mActiveTab)
			{
				mActiveTab = aTab;
				mOwner->mApp->PlaySample(Sexy::SOUND_TAP);
				MarkDirty();
			}
			return;
		}
		if (mOwner->mIsChineseUi && mFontRect.Contains(x, y))
		{
			mOwner->mApp->mChineseFontIndex = (mOwner->mApp->mChineseFontIndex + 1) % 4;
			mOwner->mApp->ApplyChineseFontSelection();
			mOwner->mApp->RegistryWriteInteger("ChineseFontIndex", mOwner->mApp->mChineseFontIndex);
			mOwner->mApp->SexyAppBase::WriteToRegistry();
			mOwner->mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
			MarkDirty();
			return;
		}
		if (mResetRect.Contains(x, y))
		{
			if (mActiveTab == 0)
			{
				mOwner->ResetBetaHardFlags();
			}
			else
			{
				mOwner->mApp->mQolFlags = LawnApp::QOL_NONE;
				mOwner->mApp->mQolSpeedLevel = 1;
				mOwner->mApp->ApplyWideHudMode(true);
				mOwner->mApp->WriteToRegistry();
				mOwner->mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
				MarkDirty();
			}
			return;
		}
		if (mDoneRect.Contains(x, y) || !mPanelRect.Contains(x, y))
		{
			mOwner->SetModeConsoleOpen(false);
			return;
		}
		if (mActiveTab == 0)
		{
			int aMode = HitTestMode(x, y);
			if (aMode >= 0)
			{
				mOwner->SelectRuleMode(aMode);
				return;
			}
			int aHard = HitTestHard(x, y);
			if (aHard >= 0)
			{
				const uint32_t aFlag = FlagForRow(aHard);
				if (!mOwner->mApp->mIsBetaMode)
				{
					mOwner->mApp->mBetaHardFlags = (mOwner->mApp->mBetaHardFlags | aFlag) & LawnApp::BETA_HARD_MASK;
					mOwner->SelectRuleMode(3);
				}
				else
				{
					mOwner->ToggleBetaHardFlag(aFlag);
				}
			}
		}
		else
		{
			int aQol = HitTestQol(x, y);
			if (aQol >= 0)
			{
				if (aQol == 0)
				{
					mOwner->mApp->mQolSpeedLevel = (mOwner->mApp->mQolSpeedLevel % 3) + 1;
				}
				else
				{
					const uint32_t aFlag = (aQol == 1) ? LawnApp::QOL_AUTO_COLLECT
						: ((aQol == 2) ? LawnApp::QOL_SEED_TIMER
						: ((aQol == 3) ? LawnApp::QOL_ZOMBIE_HP : LawnApp::QOL_WIDE_HUD));
					mOwner->mApp->mQolFlags = (mOwner->mApp->mQolFlags ^ aFlag) & LawnApp::QOL_MASK;
					if (aFlag == LawnApp::QOL_WIDE_HUD)
						mOwner->mApp->ApplyWideHudMode(true);
				}
				mOwner->mApp->WriteToRegistry();
				mOwner->mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
				MarkDirty();
				return;
			}
			int aQuick = HitTestQuickLevel(x, y);
			if (aQuick > 0)
			{
				mOwner->mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);
				mOwner->SetModeConsoleOpen(false);
				mOwner->mApp->StartQuickPlayAdventure(aQuick);
			}
		}
	}

	void Draw(Sexy::Graphics* g) override
	{
		if (!mVisible)
			return;

		// Subtle full-screen dim backdrop (matching native PvZ dialogs, no offset black box)
		g->SetColor(Color(0, 0, 0, 96));
		g->FillRect(0, 0, mWidth, mHeight);

		const Rect& r = mPanelRect;

		// Dark stone panel with double bevel
		g->SetColor(Color(34, 34, 52, 252));
		g->FillRect(r.mX, r.mY, r.mWidth, r.mHeight);
		g->SetColor(Color(142, 146, 188, 255));
		g->DrawRect(r.mX, r.mY, r.mWidth - 1, r.mHeight - 1);
		g->SetColor(Color(18, 18, 30, 255));
		g->DrawRect(r.mX + 1, r.mY + 1, r.mWidth - 3, r.mHeight - 3);

		// 2-Tab Header bar
		auto* aFont = Sexy::FONT_BRIANNETOD16 ? Sexy::FONT_BRIANNETOD16 : Sexy::FONT_DWARVENTODCRAFT18;
		auto* aSmallFont = Sexy::FONT_BRIANNETOD12 ? Sexy::FONT_BRIANNETOD12 : aFont;
		static const char* kZhTabs[2] = { "游戏模式 & Beta 控制台", "QoL 体验 & 冒险任意选关" };
		static const char* kEnTabs[2] = { "Modes & Beta Console", "QoL Suite & Quick-Play" };
		for (int t = 0; t < 2; ++t)
		{
			const Rect& tr = mTabRects[t];
			const bool aSel = (t == mActiveTab);
			const bool aHov = (t == mHoverTab);
			g->SetColor(aSel ? Color(56, 62, 98, 255) : (aHov ? Color(48, 52, 82, 255) : Color(36, 38, 60, 255)));
			g->FillRect(tr.mX, tr.mY, tr.mWidth, tr.mHeight);
			if (aSel)
			{
				g->SetColor(Color(150, 235, 145, 255));
				g->FillRect(tr.mX, tr.mY + tr.mHeight - 3, tr.mWidth, 3);
			}
			Color aTCol = aSel ? Color(255, 232, 110) : (aHov ? Color::White : Color(172, 178, 208));
			PvzpDrawString(g, mOwner->mIsChineseUi ? kZhTabs[t] : kEnTabs[t],
				tr.mX + tr.mWidth / 2, tr.mY + 27, aFont, aTCol, DrawStringJustification::DS_ALIGN_CENTER);
		}
		g->SetColor(Color(102, 106, 144, 220));
		g->FillRect(r.mX + 2, r.mY + 42, r.mWidth - 4, 1);

		if (mActiveTab == 0)
		{
		// Section 1: 4-way mode selector (1x4)
		const int aCurMode = mOwner->GetCurrentRuleMode();
		static const char* kZhModes[kModeCount] = { "原版模式", "95版模式", "随机模式", "Beta困难版" };
		static const char* kEnModes[kModeCount] = { "Classic", "95 Edition", "Random Mode", "Beta Hard" };

		for (int i = 0; i < kModeCount; ++i)
		{
			const Rect& mr = mModeRects[i];
			const bool aSel = (i == aCurMode);
			const bool aHov = (i == mHoverMode);

			g->SetColor(aSel
				? Color(64, 96, 72, 245)
				: (aHov ? Color(70, 74, 114, 240) : Color(46, 46, 68, 240)));
			g->FillRect(mr.mX, mr.mY, mr.mWidth, mr.mHeight);
			g->SetColor(aSel ? Color(175, 245, 160, 255) : (aHov ? Color(190, 196, 235, 255) : Color(102, 106, 140, 255)));
			g->DrawRect(mr.mX, mr.mY, mr.mWidth - 1, mr.mHeight - 1);

			const int dx = mr.mX + 10;
			const int dy = mr.mY + (mr.mHeight - 12) / 2;
			g->SetColor(aSel ? Color(110, 220, 115, 255) : Color(30, 30, 46, 255));
			g->FillRect(dx, dy, 12, 12);
			g->SetColor(aSel ? Color(220, 255, 200, 255) : Color(130, 136, 172, 255));
			g->DrawRect(dx, dy, 11, 11);

			Color aCol = aSel ? Color(255, 246, 145) : (aHov ? Color::White : Color(214, 218, 240));
			const char* aLbl = mOwner->mIsChineseUi ? kZhModes[i] : kEnModes[i];
			auto* aModeFont = Sexy::FONT_BRIANNETOD12 ? Sexy::FONT_BRIANNETOD12 : aFont;
			PvzpDrawString(g, aLbl, dx + 18, mr.mY + mr.mHeight / 2 + 5, aModeFont, aCol, DrawStringJustification::DS_ALIGN_LEFT);
		}

		// Divider + Beta section header
		g->SetColor(Color(88, 92, 128, 190));
		g->FillRect(r.mX + 16, 158, r.mWidth - 32, 1);

		const bool aBetaActive = mOwner->mApp->mIsBetaMode;
		const char* aSubTitle = mOwner->mIsChineseUi
			? (aBetaActive ? "Beta 原版难度词条 & 辅助指令（可自由叠加）" : "Beta 难度与指令（勾选自动启用 Beta困难版）")
			: (aBetaActive ? "Beta Hard Modifiers & Helper Commands" : "Beta Modifiers (Click to enable Beta Hard)");
		PvzpDrawString(g, aSubTitle, r.mX + r.mWidth / 2, 182, aFont,
			aBetaActive ? Color(176, 236, 168) : Color(160, 164, 194), DrawStringJustification::DS_ALIGN_CENTER);

		PvzpDrawString(g, mOwner->mIsChineseUi ? "难度词条 (HardA ~ HardH)" : "Difficulty (HardA - HardH)",
			r.mX + 24, 204, aSmallFont, Color(180, 192, 230), DrawStringJustification::DS_ALIGN_LEFT);
		PvzpDrawString(g, mOwner->mIsChineseUi ? "辅助指令 & EX 扩展" : "Helper & EX Modifiers",
			r.mX + 330, 204, aSmallFont, Color(245, 215, 130), DrawStringJustification::DS_ALIGN_LEFT);

		static const char* kZhHard[kHardCount] = {
			"HardA  更多僵尸 (出怪 ×1.5)",
			"HardB  Flag数目+1 (波数 +10)",
			"HardC  强力植物阳光增加",
			"HardD  无限制出怪 (狂暴刷新)",
			"HardE  坟墓模式 (额外墓碑)",
			"HardF  隐形僵尸 (全员隐身)",
			"HardG  迷雾模式 (强制浓雾)",
			"HardH  大睡天 (全图蘑菇沉睡)",
			"SUN  阳光加强 (25->50, 15->25)",
			"Lazy  自动收集阳光与金币",
			"Fast  战斗全局 2× 加速",
			"Value  杀怪 35% 掉落阳光",
			"Worth  阳光铲 (铲除返 50%)",
			"Glove  手套移位 (悬停按 G 键)",
			"EXmode  进阶EX (血速+ / 冷却-)",
			"HardEX  极限精英 (早混+波点×1.35)"
		};
		static const char* kEnHard[kHardCount] = {
			"HardA  More Zombies (1.5x)",
			"HardB  Flags +1 (+10 Waves)",
			"HardC  Strong Plants Cost+",
			"HardD  Relentless Spawning",
			"HardE  Grave Mode",
			"HardF  Invisible Zombies",
			"HardG  Fog Mode",
			"HardH  Sleepy Day (All Shrooms)",
			"SUN  Sun 25->50, 15->25",
			"Lazy  Auto-Collect Sun/Coins",
			"Fast  2x Combat Speed",
			"Value  Kills Drop Sun (35%)",
			"Worth  Sun Shovel (50% Refund)",
			"Glove  Move Plant (Hover + G)",
			"EXmode  EX Stats & Faster CD",
			"HardEX  Elite Mix & 1.35x Waves"
		};

		const uint32_t aFlags = mOwner->mApp->mBetaHardFlags;
		for (int i = 0; i < kHardCount; ++i)
		{
			const Rect hr = RectForHard(i);
			const bool aOn = aBetaActive && ((aFlags & FlagForRow(i)) != 0);
			const bool aHov = (i == mHoverHard);

			if (aHov)
			{
				g->SetColor(Color(74, 78, 120, 235));
				g->FillRect(hr.mX, hr.mY + 2, hr.mWidth, hr.mHeight - 4);
			}
			else if (aOn)
			{
				g->SetColor(i >= kLeftRows ? Color(68, 66, 44, 225) : Color(50, 72, 60, 220));
				g->FillRect(hr.mX, hr.mY + 2, hr.mWidth, hr.mHeight - 4);
			}

			g->SetColor(Color(74, 78, 108, 110));
			g->DrawRect(hr.mX, hr.mY + 2, hr.mWidth - 1, hr.mHeight - 5);

			const int bx = hr.mX + 10;
			const int by = hr.mY + (hr.mHeight - 16) / 2;
			g->SetColor(aOn ? Color(76, 176, 86, 255) : Color(26, 26, 40, 255));
			g->FillRect(bx, by, 16, 16);
			g->SetColor(aOn ? Color(175, 255, 165, 255) : Color(124, 128, 164, 255));
			g->DrawRect(bx, by, 15, 15);
			if (aOn)
			{
				g->SetColor(Color(255, 255, 240, 255));
				g->FillRect(bx + 3, by + 8, 3, 3);
				g->FillRect(bx + 5, by + 10, 3, 3);
				g->FillRect(bx + 7, by + 8, 3, 3);
				g->FillRect(bx + 9, by + 6, 3, 3);
				g->FillRect(bx + 11, by + 4, 2, 3);
			}

			Color aCol = aOn
				? Color(255, 244, 140)
				: (aHov ? Color::White : (aBetaActive ? Color(216, 220, 242) : Color(156, 160, 188)));
			const char* aLbl = mOwner->mIsChineseUi ? kZhHard[i] : kEnHard[i];
			PvzpDrawString(g, aLbl, bx + 24, hr.mY + hr.mHeight / 2 + 5, aSmallFont, aCol, DrawStringJustification::DS_ALIGN_LEFT);
		}
		}
		else
		{
			// Tab 1: QoL Suite (2x2) + Adventure Quick-Play (5x10)
			const int aSpd = std::clamp(mOwner->mApp->mQolSpeedLevel, 1, 3);
			std::string aSpdLbl = mOwner->mIsChineseUi
				? std::format("战斗倍速：{}× (局内按 Tab 切换)", aSpd)
				: std::format("Combat Speed: {}x (Tab in-game)", aSpd);
			std::string aQolLabels[5] = {
				aSpdLbl,
				mOwner->mIsChineseUi ? "全局自动收集阳光与金币" : "Auto-Collect Sun & Coins",
				mOwner->mIsChineseUi ? "卡片显示剩余冷却秒数" : "Show Seed Cooldown Timer",
				mOwner->mIsChineseUi ? "显示僵尸血条与护甲条" : "Show Zombie HP & Armor Bars",
				mOwner->mIsChineseUi ? "宽屏拓展视野 & 顶部独立卡槽（露台阶/马路，不遮挡第1排）" : "Widescreen + Top HUD Bar (Porch/Street, Unobstructed Row 1)"
			};
			const bool aQolOn[5] = {
				aSpd > 1,
				mOwner->mApp->HasQolFlag(LawnApp::QOL_AUTO_COLLECT),
				mOwner->mApp->HasQolFlag(LawnApp::QOL_SEED_TIMER),
				mOwner->mApp->HasQolFlag(LawnApp::QOL_ZOMBIE_HP),
				mOwner->mApp->HasQolFlag(LawnApp::QOL_WIDE_HUD)
			};

			for (int i = 0; i < 5; ++i)
			{
				const Rect& qr = mQolRects[i];
				const bool aOn = aQolOn[i];
				const bool aHov = (i == mHoverQol);
				g->SetColor(aHov ? Color(74, 78, 120, 235) : (aOn ? Color(50, 82, 64, 230) : Color(44, 46, 68, 225)));
				g->FillRect(qr.mX, qr.mY, qr.mWidth, qr.mHeight);
				g->SetColor(aOn ? Color(165, 240, 155, 255) : Color(102, 106, 140, 220));
				g->DrawRect(qr.mX, qr.mY, qr.mWidth - 1, qr.mHeight - 1);

				const int bx = qr.mX + 10;
				const int by = qr.mY + (qr.mHeight - 16) / 2;
				g->SetColor(aOn ? Color(76, 176, 86, 255) : Color(26, 26, 40, 255));
				g->FillRect(bx, by, 16, 16);
				g->SetColor(aOn ? Color(175, 255, 165, 255) : Color(124, 128, 164, 255));
				g->DrawRect(bx, by, 15, 15);
				if (aOn)
				{
					g->SetColor(Color(255, 255, 240, 255));
					g->FillRect(bx + 3, by + 8, 3, 3);
					g->FillRect(bx + 5, by + 10, 3, 3);
					g->FillRect(bx + 7, by + 8, 3, 3);
					g->FillRect(bx + 9, by + 6, 3, 3);
					g->FillRect(bx + 11, by + 4, 2, 3);
				}
				PvzpDrawString(g, aQolLabels[i], bx + 24, qr.mY + qr.mHeight / 2 + 5, aSmallFont,
					aOn ? Color(255, 244, 140) : (aHov ? Color::White : Color(216, 220, 242)), DrawStringJustification::DS_ALIGN_LEFT);
			}

			g->SetColor(Color(88, 92, 128, 190));
			g->FillRect(r.mX + 16, 232, r.mWidth - 32, 1);

			const char* aQpTitle = mOwner->mIsChineseUi
				? "冒险模式任意选关（点击即玩，不覆盖原存档进度）"
				: "Adventure Quick-Play (Click any level, preserves progress)";
			PvzpDrawString(g, aQpTitle, r.mX + r.mWidth / 2, 254, aSmallFont, Color(176, 236, 168), DrawStringJustification::DS_ALIGN_CENTER);

			static const char* kZhAreas[5] = { "1 白天", "2 黑夜", "3 泳池", "4 浓雾", "5 屋顶" };
			static const char* kEnAreas[5] = { "1 Day", "2 Night", "3 Pool", "4 Fog", "5 Roof" };
			for (int a = 0; a < 5; ++a)
			{
				PvzpDrawString(g, mOwner->mIsChineseUi ? kZhAreas[a] : kEnAreas[a],
					102, 266 + a * 42 + 22, aSmallFont, Color(215, 220, 245), DrawStringJustification::DS_ALIGN_LEFT);
				for (int s = 1; s <= 10; ++s)
				{
					int aLvl = a * 10 + s;
					Rect lr = RectForQuickLevel(aLvl);
					const bool aHov = (aLvl == mHoverQuickLvl);
					const bool aBoss = (s == 10);
					g->SetColor(aHov
						? Color(82, 148, 86, 255)
						: (aBoss ? Color(78, 52, 68, 240) : Color(46, 50, 74, 240)));
					g->FillRect(lr.mX, lr.mY, lr.mWidth, lr.mHeight);
					g->SetColor(aHov ? Color(220, 255, 200, 255) : (aBoss ? Color(200, 130, 145, 220) : Color(102, 108, 144, 210)));
					g->DrawRect(lr.mX, lr.mY, lr.mWidth - 1, lr.mHeight - 1);
					std::string aLvlStr = std::format("{}-{}", a + 1, s);
					PvzpDrawString(g, aLvlStr, lr.mX + lr.mWidth / 2, lr.mY + lr.mHeight / 2 + 5, aSmallFont,
						aHov ? Color(255, 250, 150) : Color(230, 234, 250), DrawStringJustification::DS_ALIGN_CENTER);
				}
			}
		}

		// Footer buttons
		auto drawBtn = [&](const Rect& br, const char* label, bool hover, bool primary)
		{
			g->SetColor(primary
				? (hover ? Color(78, 156, 74, 255) : Color(58, 124, 58, 255))
				: (hover ? Color(98, 76, 84, 255) : Color(70, 56, 66, 255)));
			g->FillRect(br.mX, br.mY, br.mWidth, br.mHeight);
			g->SetColor(hover ? Color(235, 240, 255, 255) : Color(148, 152, 186, 255));
			g->DrawRect(br.mX, br.mY, br.mWidth - 1, br.mHeight - 1);
			PvzpDrawString(g, label, br.mX + br.mWidth / 2, br.mY + br.mHeight / 2 + 6, aFont, Color::White, DrawStringJustification::DS_ALIGN_CENTER);
		};
		if (mOwner->mIsChineseUi)
		{
			static const char* kFontNames[4] = {
				"字体：站酷快乐体",
				"字体：霞鹜漫黑",
				"字体：寒蝉圆体",
				"字体：缝合像素"
			};
			int aFIdx = std::clamp(mOwner->mApp->mChineseFontIndex, 0, 3);
			g->SetColor(mHoverBtn == 3 ? Color(74, 86, 128, 255) : Color(52, 60, 92, 255));
			g->FillRect(mFontRect.mX, mFontRect.mY, mFontRect.mWidth, mFontRect.mHeight);
			g->SetColor(mHoverBtn == 3 ? Color(220, 235, 255, 255) : Color(138, 150, 192, 255));
			g->DrawRect(mFontRect.mX, mFontRect.mY, mFontRect.mWidth - 1, mFontRect.mHeight - 1);
			PvzpDrawString(g, kFontNames[aFIdx], mFontRect.mX + mFontRect.mWidth / 2, mFontRect.mY + mFontRect.mHeight / 2 + 5,
				aSmallFont, Color(255, 240, 150), DrawStringJustification::DS_ALIGN_CENTER);
		}
		const char* aResetLbl = (mActiveTab == 0)
			? (mOwner->mIsChineseUi ? "重置词条" : "Reset Hard")
			: (mOwner->mIsChineseUi ? "重置 QoL" : "Reset QoL");
		drawBtn(mResetRect, aResetLbl, mHoverBtn == 1, false);
		drawBtn(mDoneRect, mOwner->mIsChineseUi ? "完成" : "Done", mHoverBtn == 2, true);
	}
};

static float gFlowerCenter[3][2] = { { 765.0f, 483.0f }, { 663.0f, 455.0f }, { 701.0f, 439.0f } };

void GameSelectorOverlay::Draw(Graphics* g)
{
	mParent->DrawOverlay(g);
}

GameSelectorOverlay::GameSelectorOverlay(GameSelector* theGameSelector)
{
	mParent = theGameSelector;
	mMouseVisible = false;
	mHasAlpha = true;
}

GameSelector::GameSelector(LawnApp* theApp)
{
	mResourceGroups.Acquire("DelayLoad_Zombatar");
	mResourceGroups.Acquire("DelayLoad_Almanac");

	mApp = theApp;
	mLevel = 1;
	mLoading = false;
	mHasTrophy = false;
	mToolTip = std::make_unique<ToolTipWidget>();

	mAdventureButton = MakeNewButton(
		GameSelector::GameSelector_Adventure,
		this,
		"",
		nullptr,
		Sexy::IMAGE_REANIM_SELECTORSCREEN_ADVENTURE_BUTTON,
		Sexy::IMAGE_REANIM_SELECTORSCREEN_ADVENTURE_HIGHLIGHT,
		Sexy::IMAGE_REANIM_SELECTORSCREEN_ADVENTURE_HIGHLIGHT
	).release();

	mAdventureButton->Resize(0, 0, Sexy::IMAGE_REANIM_SELECTORSCREEN_ADVENTURE_BUTTON->mWidth, 125);
	mAdventureButton->mClip = false;
	mAdventureButton->mBtnNoDraw = true;
	mAdventureButton->mMouseVisible = false;
	mAdventureButton->mPolygonShape[0] = SexyVector2(7.0f, 1.0f);
	mAdventureButton->mPolygonShape[1] = SexyVector2(328.0f, 30.0f);
	mAdventureButton->mPolygonShape[2] = SexyVector2(314.0f, 125.0f);
	mAdventureButton->mPolygonShape[3] = SexyVector2(1.0f, 78.0f);
	mAdventureButton->mUsePolygonShape = true;

	mMinigameButton = MakeNewButton(
		GameSelector::GameSelector_Minigame,
		this,
		"",
		nullptr,
		Sexy::IMAGE_REANIM_SELECTORSCREEN_SURVIVAL_BUTTON,
		Sexy::IMAGE_REANIM_SELECTORSCREEN_SURVIVAL_HIGHLIGHT,
		Sexy::IMAGE_REANIM_SELECTORSCREEN_SURVIVAL_HIGHLIGHT
	).release();
	mMinigameButton->Resize(0, 0, Sexy::IMAGE_REANIM_SELECTORSCREEN_SURVIVAL_BUTTON->mWidth, 130);
	mMinigameButton->mClip = false;
	mMinigameButton->mBtnNoDraw = true;
	mMinigameButton->mMouseVisible = false;
	mMinigameButton->mPolygonShape[0] = SexyVector2(4.0f, 2.0f);
	mMinigameButton->mPolygonShape[1] = SexyVector2(312.0f, 51.0f);
	mMinigameButton->mPolygonShape[2] = SexyVector2(296.0f, 130.0f);
	mMinigameButton->mPolygonShape[3] = SexyVector2(7.0f, 77.0f);
	mMinigameButton->mUsePolygonShape = true;

	mPuzzleButton = MakeNewButton(
		GameSelector::GameSelector_Puzzle,
		this,
		"",
		nullptr,
		Sexy::IMAGE_REANIM_SELECTORSCREEN_CHALLENGES_BUTTON,
		Sexy::IMAGE_REANIM_SELECTORSCREEN_CHALLENGES_HIGHLIGHT,
		Sexy::IMAGE_REANIM_SELECTORSCREEN_CHALLENGES_HIGHLIGHT
	).release();
	mPuzzleButton->Resize(0, 0, Sexy::IMAGE_REANIM_SELECTORSCREEN_CHALLENGES_BUTTON->mWidth, 121);
	mPuzzleButton->mClip = false;
	mPuzzleButton->mBtnNoDraw = true;
	mPuzzleButton->mMouseVisible = false;
	mPuzzleButton->mPolygonShape[0] = SexyVector2(2.0f, 0.0f);
	mPuzzleButton->mPolygonShape[1] = SexyVector2(281.0f, 55.0f);
	mPuzzleButton->mPolygonShape[2] = SexyVector2(268.0f, 121.0f);
	mPuzzleButton->mPolygonShape[3] = SexyVector2(3.0f, 60.0f);
	mPuzzleButton->mUsePolygonShape = true;

	mSurvivalButton = MakeNewButton(
		GameSelector::GameSelector_Survival,
		this,
		"",
		nullptr,
		Sexy::IMAGE_REANIM_SELECTORSCREEN_VASEBREAKER_BUTTON,
		Sexy::IMAGE_REANIM_SELECTORSCREEN_VASEBREAKER_HIGHLIGHT,
		Sexy::IMAGE_REANIM_SELECTORSCREEN_VASEBREAKER_HIGHLIGHT
	).release();
	mSurvivalButton->Resize(0, 0, Sexy::IMAGE_REANIM_SELECTORSCREEN_VASEBREAKER_BUTTON->mWidth, 124);
	mSurvivalButton->mClip = false;
	mSurvivalButton->mBtnNoDraw = true;
	mSurvivalButton->mMouseVisible = false;
	mSurvivalButton->mPolygonShape[0] = SexyVector2(7.0f, 1.0f);
	mSurvivalButton->mPolygonShape[1] = SexyVector2(267.0f, 62.0f);
	mSurvivalButton->mPolygonShape[2] = SexyVector2(257.0f, 124.0f);
	mSurvivalButton->mPolygonShape[3] = SexyVector2(7.0f, 57.0f);
	mSurvivalButton->mUsePolygonShape = true;

	mZombatarButton = MakeNewButton(
		GameSelector::GameSelector_Zombatar,
		this,
		"",
		nullptr,
		Sexy::IMAGE_BLANK,
		Sexy::IMAGE_BLANK,
		Sexy::IMAGE_BLANK
	).release();
	// Match actual wooden plank bounds (excluding hanging wires & empty sky below y=58)
	mZombatarButton->Resize(0, 0, 268, 48);
	mZombatarButton->mClip = false;
	mZombatarButton->mBtnNoDraw = true;
	mZombatarButton->mMouseVisible = false;

	mAchievementsButton = MakeNewButton(
		GameSelector::GameSelector_Achievements,
		this,
		"",
		nullptr,
		Sexy::IMAGE_SELECTORSCREEN_ACHIEVEMENTS_PEDESTAL,
		Sexy::IMAGE_SELECTORSCREEN_ACHIEVEMENTS_PEDESTAL_PRESS,
		Sexy::IMAGE_SELECTORSCREEN_ACHIEVEMENTS_PEDESTAL_PRESS
	).release();
	mAchievementsButton->Resize(20, mApp->mHeight - Sexy::IMAGE_SELECTORSCREEN_ACHIEVEMENTS_PEDESTAL->mHeight - 35, Sexy::IMAGE_SELECTORSCREEN_ACHIEVEMENTS_PEDESTAL->mWidth, Sexy::IMAGE_SELECTORSCREEN_ACHIEVEMENTS_PEDESTAL->mHeight);
	mAchievementsButton->mClip = false;
	mAchievementsButton->mBtnNoDraw = mHasTrophy;
	mAchievementsButton->mMouseVisible = false;

	mZenGardenButton = MakeNewButton(
		GameSelector::GameSelector_ZenGarden,
		this,
		"",
		nullptr,
		Sexy::IMAGE_SELECTORSCREEN_ZENGARDEN,
		Sexy::IMAGE_SELECTORSCREEN_ZENGARDENHIGHLIGHT,
		Sexy::IMAGE_SELECTORSCREEN_ZENGARDENHIGHLIGHT
	).release();
	mZenGardenButton->Resize(0, 0, 130, 130);
	mZenGardenButton->mMouseVisible = false;
	mZenGardenButton->mClip = false;

	mOptionsButton = MakeNewButton(
		GameSelector::GameSelector_Options,
		this,
		"",
		nullptr,
		Sexy::IMAGE_SELECTORSCREEN_OPTIONS1,
		Sexy::IMAGE_SELECTORSCREEN_OPTIONS2,
		Sexy::IMAGE_SELECTORSCREEN_OPTIONS2
	).release();
	mOptionsButton->Resize(0, 0, Sexy::IMAGE_SELECTORSCREEN_OPTIONS1->mWidth, Sexy::IMAGE_SELECTORSCREEN_OPTIONS1->mHeight + 23);
	mOptionsButton->mClip = false; // fixes drawing issues
	mOptionsButton->mBtnNoDraw = true;
	mOptionsButton->mMouseVisible = false;
	mOptionsButton->mButtonOffsetY = 15;

	mHelpButton = MakeNewButton(
		GameSelector::GameSelector_Help,
		this,
		"",
		nullptr,
		Sexy::IMAGE_SELECTORSCREEN_HELP1,
		Sexy::IMAGE_SELECTORSCREEN_HELP2,
		Sexy::IMAGE_SELECTORSCREEN_HELP2
	).release();
	mHelpButton->Resize(0, 0, Sexy::IMAGE_SELECTORSCREEN_HELP1->mWidth, Sexy::IMAGE_SELECTORSCREEN_HELP1->mHeight + 33);
	mHelpButton->mClip = false; // fixes drawing issues
	mHelpButton->mBtnNoDraw = true;
	mHelpButton->mMouseVisible = false;
	mHelpButton->mButtonOffsetY = 30;

	mQuitButton = MakeNewButton(
		GameSelector::GameSelector_Quit,
		this,
		"",
		nullptr,
		Sexy::IMAGE_SELECTORSCREEN_QUIT1,
		Sexy::IMAGE_SELECTORSCREEN_QUIT2,
		Sexy::IMAGE_SELECTORSCREEN_QUIT2
	).release();
	mQuitButton->Resize(0, 0, Sexy::IMAGE_SELECTORSCREEN_QUIT1->mWidth + 10, Sexy::IMAGE_SELECTORSCREEN_QUIT1->mHeight + 10);
	mQuitButton->mClip = false; // fixes drawing issues
	mQuitButton->mBtnNoDraw = true;
	mQuitButton->mMouseVisible = false;
	mQuitButton->mButtonOffsetX = 5;
	mQuitButton->mButtonOffsetY = 5;

	mChangeUserButton = MakeNewButton(
		GameSelector::GameSelector_ChangeUser,
		this,
		"",
		nullptr,
		Sexy::IMAGE_BLANK,
		Sexy::IMAGE_BLANK,
		Sexy::IMAGE_BLANK
	).release();
	mChangeUserButton->Resize(0, 0, 250, 30);
	mChangeUserButton->mBtnNoDraw = true;
	mChangeUserButton->mMouseVisible = false;

	mOverlayWidget = new GameSelectorOverlay(this);
	mOverlayWidget->Resize(0, 0, BOARD_WIDTH, BOARD_HEIGHT);

	mStoreButton = MakeNewButton(
		GameSelector::GameSelector_Store,
		this,
		"",
		nullptr,
		Sexy::IMAGE_SELECTORSCREEN_STORE,
		Sexy::IMAGE_SELECTORSCREEN_STOREHIGHLIGHT,
		Sexy::IMAGE_SELECTORSCREEN_STOREHIGHLIGHT
	).release();
	mStoreButton->Resize(405, 484, Sexy::IMAGE_SELECTORSCREEN_STORE->mWidth, Sexy::IMAGE_SELECTORSCREEN_STORE->mHeight);
	mStoreButton->mClip = false; // fixes drawing issues
	mStoreButton->mMouseVisible = false;

	mAlmanacButton = MakeNewButton(
		GameSelector::GameSelector_Almanac,
		this,
		"",
		nullptr,
		Sexy::IMAGE_SELECTORSCREEN_ALMANAC,
		Sexy::IMAGE_SELECTORSCREEN_ALMANACHIGHLIGHT,
		Sexy::IMAGE_SELECTORSCREEN_ALMANACHIGHLIGHT
	).release();
	mAlmanacButton->Resize(327, 428, Sexy::IMAGE_SELECTORSCREEN_ALMANAC->mWidth, Sexy::IMAGE_SELECTORSCREEN_ALMANAC->mHeight);
	mAlmanacButton->mClip = false; // fixes drawing issues
	mAlmanacButton->mMouseVisible = false;

	mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME);

	mStartingGame = false;
	mStartingGameCounter = 0;
	mMinigamesLocked = false;
	mPuzzleLocked = false;
	mSurvivalLocked = false;
	mUnlockSelectorCheat = false;
	mTrophyParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
	mShowStartButton = false;

	Reanimation* aSelectorReanim = mApp->AddReanimation(0.5f, 0.5f, 0, ReanimationType::REANIM_SELECTOR_SCREEN);
	aSelectorReanim->PlayReanim("anim_open", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 30.0f);
	aSelectorReanim->AssignRenderGroupToPrefix("flower", RENDER_GROUP_HIDDEN);
	aSelectorReanim->AssignRenderGroupToPrefix("leaf", RENDER_GROUP_HIDDEN);
	aSelectorReanim->AssignRenderGroupToTrack("SelectorScreen_BG", 1);
	mSelectorReanimID = mApp->ReanimationGetID(aSelectorReanim);
	mSelectorState = SelectorAnimState::SELECTOR_OPEN;
	int aFrameStart, aFrameCount;
	aSelectorReanim->GetFramesForLayer("anim_sign", aFrameStart, aFrameCount);
	aSelectorReanim->mFrameBasePose = aFrameStart + aFrameCount - 1;

	for (int i = 0; i < 6; i++)
	{
		Reanimation* aCloudReanim = mApp->AddReanimation(0.5f, 0.5f, 0, ReanimationType::REANIM_SELECTOR_SCREEN);
		std::string aAnimName = std::format("anim_cloud{}", (i > 1 ? i + 2 : i + 1));
		aCloudReanim->PlayReanim(aAnimName.c_str(), ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 0.0f);
		mCloudReanimID[i] = mApp->ReanimationGetID(aCloudReanim);
		mCloudCounter[i] = RandRangeInt(-6000, 2000);
		if (mCloudCounter[i] < 0)
		{
			aCloudReanim->mAnimTime = -mCloudCounter[i] / 6000.0f;
			aCloudReanim->mAnimRate = 0.5f;
			mCloudCounter[i] = 0;
		}
		else
			aCloudReanim->mAnimRate = 0.0f;
	}

	for (int i = 0; i < 3; i++)
	{
		Reanimation* aFlowerReanim = mApp->AddReanimation(0.5f, 0.5f, 0, ReanimationType::REANIM_SELECTOR_SCREEN);
		std::string aAnimName = std::format("anim_flower{}", i + 1);
		aFlowerReanim->PlayReanim(aAnimName.c_str(), ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 0.0f);
		aFlowerReanim->mAnimRate = 0.0f;
		aFlowerReanim->AttachToAnotherReanimation(aSelectorReanim, "SelectorScreen_BG_Right");
		aFlowerReanim->mIsAttachment = false;
		mFlowerReanimID[i] = mApp->ReanimationGetID(aFlowerReanim);
	}

	Reanimation* aLeafReanim = mApp->AddReanimation(0.5f, 0.5f, 0, ReanimationType::REANIM_SELECTOR_SCREEN);
	aLeafReanim->PlayReanim("anim_grass", ReanimLoopType::REANIM_LOOP, 0, 6.0f);
	aLeafReanim->mAnimRate = 0.0f;
	mLeafReanimID = mApp->ReanimationGetID(aLeafReanim);
	mLeafCounter = 50;

	SyncProfile(false);
	mApp->PlaySample(Sexy::SOUND_ROLL_IN);

	mSlideCounter = 0;
	mStartX = 0;
	mStartY = 0;
	mDestX = 0;
	mDestY = 0;
	mZombatarWidget = std::make_unique<ZombatarWidget>(this);
	mAchievementsWidget = std::make_unique<AchievementsWidget>(this->mApp);
	mAchievementsWidget->Move(0, mApp->mHeight);

	mIsChineseUi = IsChineseUiActiveForSelector();
	mModeConsoleOpen = false;
	mModeSignWidget = new ModeSignWidget(this);
	mModeConsoleOverlay = new ModeConsoleOverlay(this);

	// Add as children in z-order (bottom to top).
	AddWidget(mAchievementsButton);
	AddWidget(mZombatarButton);
	AddWidget(mModeSignWidget);
	AddWidget(mChangeUserButton);
	AddWidget(mSurvivalButton);
	AddWidget(mZenGardenButton);
	AddWidget(mPuzzleButton);
	AddWidget(mMinigameButton);
	AddWidget(mAdventureButton);
	AddWidget(mOptionsButton);
	AddWidget(mQuitButton);
	AddWidget(mHelpButton);
	AddWidget(mStoreButton);
	AddWidget(mAlmanacButton);
	AddWidget(mOverlayWidget);
	AddWidget(mModeConsoleOverlay);
}

GameSelector::~GameSelector()
{
	RemoveAllWidgets(true);
}

void GameSelector::SyncButtons()
{
	bool aAlmanacAvailable = mApp->CanShowAlmanac() || mUnlockSelectorCheat;
	bool aStoreOpen = mApp->CanShowStore() || mUnlockSelectorCheat;
	bool aZenGardenOpen = mApp->CanShowZenGarden() || mUnlockSelectorCheat;

	mAlmanacButton->mDisabled = !aAlmanacAvailable;
	mAlmanacButton->mVisible = aAlmanacAvailable;
	mStoreButton->mDisabled = !aStoreOpen;
	mStoreButton->mVisible = aStoreOpen;
	mZombatarButton->mDisabled = false;
	mZombatarButton->mVisible = true;

	Reanimation* aSelectorReanim = mApp->ReanimationGet(mSelectorReanimID);
	aSelectorReanim->AssignRenderGroupToPrefix("woodsign3", RENDER_GROUP_NORMAL);
	if (aAlmanacAvailable)
	{
		aSelectorReanim->AssignRenderGroupToPrefix("almanac_key_shadow", RENDER_GROUP_NORMAL);
		if (aStoreOpen)
			aSelectorReanim->SetImageOverride("almanac_key_shadow", nullptr);
		else
			aSelectorReanim->SetImageOverride("almanac_key_shadow", Sexy::IMAGE_REANIM_SELECTORSCREEN_ALMANAC_SHADOW);
	}
	else if (aStoreOpen)
	{
		aSelectorReanim->AssignRenderGroupToPrefix("almanac_key_shadow", RENDER_GROUP_NORMAL);
		aSelectorReanim->SetImageOverride("almanac_key_shadow", Sexy::IMAGE_REANIM_SELECTORSCREEN_KEY_SHADOW);
	}
	else
		aSelectorReanim->AssignRenderGroupToPrefix("almanac_key_shadow", RENDER_GROUP_HIDDEN);

	mZenGardenButton->mDisabled = !aZenGardenOpen;
	mZenGardenButton->mVisible = aZenGardenOpen;

	// already assigned in the constructor; reassigning them here breaks the hover highlight
	if (mMinigamesLocked)
	{
		//mMinigameButton->mOverImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_SURVIVAL_HIGHLIGHT;
		//mMinigameButton->mDownImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_SURVIVAL_HIGHLIGHT;
		mMinigameButton->SetBkgColor(Color(128, 128, 128));
	}
	else
	{
		//mMinigameButton->mOverImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_SURVIVAL_HIGHLIGHT;
		//mMinigameButton->mDownImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_SURVIVAL_HIGHLIGHT;
		mMinigameButton->SetBkgColor(Color::White);
	}
	if (mPuzzleLocked)
	{
		//mPuzzleButton->mOverImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_CHALLENGES_HIGHLIGHT;
		//mPuzzleButton->mDownImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_CHALLENGES_HIGHLIGHT;
		mPuzzleButton->SetBkgColor(Color(128, 128, 128));
	}
	else
	{
		//mPuzzleButton->mOverImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_CHALLENGES_HIGHLIGHT;
		//mPuzzleButton->mDownImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_CHALLENGES_HIGHLIGHT;
		mPuzzleButton->SetBkgColor(Color::White);
	}
	if (mSurvivalLocked)
	{
		//mSurvivalButton->mOverImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_VASEBREAKER_HIGHLIGHT;
		//mSurvivalButton->mDownImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_VASEBREAKER_HIGHLIGHT;
		mSurvivalButton->SetBkgColor(Color(128, 128, 128));
	}
	else
	{
		//mSurvivalButton->mOverImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_VASEBREAKER_HIGHLIGHT;
		//mSurvivalButton->mDownImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_VASEBREAKER_HIGHLIGHT;
		mSurvivalButton->SetBkgColor(Color::White);
	}

	ReanimatorTrackInstance* aMinigameTrack = aSelectorReanim->GetTrackInstanceByName("SelectorScreen_Survival_button");
	ReanimatorTrackInstance* aPuzzleTrack = aSelectorReanim->GetTrackInstanceByName("SelectorScreen_Challenges_button");
	ReanimatorTrackInstance* aSurvivalTrack = aSelectorReanim->GetTrackInstanceByName("SelectorScreen_ZenGarden_button");
	aMinigameTrack->mTrackColor = mMinigameButton->mColors.mBkg;
	aPuzzleTrack->mTrackColor = mPuzzleButton->mColors.mBkg;
	aSurvivalTrack->mTrackColor = mSurvivalButton->mColors.mBkg;

	if (mShowStartButton)
	{
		aSelectorReanim->AssignRenderGroupToPrefix("SelectorScreen_Adventure_", RENDER_GROUP_HIDDEN);

		mAdventureButton->mButtonImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_STARTADVENTURE_BUTTON;
		mAdventureButton->mOverImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_STARTADVENTURE_HIGHLIGHT;
		mAdventureButton->mDownImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_STARTADVENTURE_HIGHLIGHT;
	}
	else
	{
		aSelectorReanim->AssignRenderGroupToPrefix("SelectorScreen_StartAdventure_", RENDER_GROUP_HIDDEN);

		mAdventureButton->mButtonImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_ADVENTURE_BUTTON;
		mAdventureButton->mOverImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_ADVENTURE_HIGHLIGHT;
		mAdventureButton->mDownImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_ADVENTURE_HIGHLIGHT;
	}
}

void GameSelector::AddTrophySparkle()
{
	PVZP_ASSERT(mTrophyParticleID == PARTICLESYSTEMID_NULL);
	PvzpParticleSystem* aTrophyParticle = mApp->AddPvzpParticle(85.0f, 330.0f, RenderLayer::RENDER_LAYER_TOP, ParticleEffect::PARTICLE_TROPHY_SPARKLE);
	mTrophyParticleID = mApp->ParticleGetID(aTrophyParticle);
}

void GameSelector::SyncProfile(bool theShowLoading)
{
	if (theShowLoading)
	{
		mLoading = true;

		mApp->DoDialog(Dialogs::DIALOG_MESSAGE, true, "Loading...", "", "", Dialog::BUTTONS_NONE);
		mApp->DrawDirtyStuff();
		mApp->PreloadForUser();
		mApp->KillDialog(Dialogs::DIALOG_MESSAGE);

		mLoading = false;
	}

	PvzpParticleSystem* aTrophyParticle = mApp->ParticleTryToGet(mTrophyParticleID);
	if (aTrophyParticle)
	{
		aTrophyParticle->ParticleSystemDie();
		mTrophyParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
	}

	mLevel = 1;
	if (mApp->mPlayerInfo)
		mLevel = mApp->mPlayerInfo->GetLevel();
	mShowStartButton = true;
	mMinigamesLocked = true;
	mPuzzleLocked = true;
	mSurvivalLocked = true;
	if (mApp->mPlayerInfo && !mApp->IsIceDemo())
	{
		if (mLevel >= 2)
			mShowStartButton = false;

		if (mApp->HasFinishedAdventure())
		{
			mMinigamesLocked = false;
			mSurvivalLocked = false;
			mPuzzleLocked = false;
			mShowStartButton = false;
		}

		if (mApp->mPlayerInfo->mHasUnlockedMinigames)
			mMinigamesLocked = false;
		if (mApp->mPlayerInfo->mHasUnlockedPuzzleMode)
			mPuzzleLocked = false;
		if (mApp->mPlayerInfo->mHasUnlockedSurvivalMode)
			mSurvivalLocked = false;

		if (mApp->IsTrialStageLocked())
		{
			mPuzzleLocked = true;
			mSurvivalLocked = true;
		}
	}

	if (mApp->HasFinishedAdventure() && !mApp->IsTrialStageLocked())
		mHasTrophy = true;
	else
		mHasTrophy = false;
	if (mHasTrophy && mSelectorState != SelectorAnimState::SELECTOR_OPEN)
		AddTrophySparkle();

	SyncButtons();
	AlmanacInitForPlayer();
	BoardInitForPlayer();
	ReportAchievement::AchievementInitForPlayer(mApp);
}

void GameSelector::Draw(Graphics* g)
{
	if (mApp->GetDialog(Dialogs::DIALOG_STORE) || mApp->GetDialog(Dialogs::DIALOG_ALMANAC))
		return;

	g->SetLinearBlend(true);
	Reanimation* aSelectorReanim = mApp->ReanimationGet(mSelectorReanimID);
	aSelectorReanim->DrawRenderGroup(g, 1);  // "SelectorScreen_BG"
	for (int i = 0; i < 6; i++)
		mApp->ReanimationGet(mCloudReanimID[i])->Draw(g);
	aSelectorReanim->DrawRenderGroup(g, RENDER_GROUP_NORMAL);

	if (mSelectorState == SelectorAnimState::SELECTOR_OPEN)
	{
		int aBGIdx = aSelectorReanim->FindTrackIndex("SelectorScreen_BG_Right");
		ReanimatorTransform aTransform;
		aSelectorReanim->GetCurrentTransform(aBGIdx, &aTransform);
		float aFractionalOffsetX = fmod(aTransform.mTransX, 1.0f);
		float aFractionalOffsetY = fmod(aTransform.mTransY, 1.0f);
		g->DrawImageF(
			mOptionsButton->mButtonImage,
			mOptionsButton->mX + mOptionsButton->mButtonOffsetX + aFractionalOffsetX,
			mOptionsButton->mY + mOptionsButton->mButtonOffsetY + aFractionalOffsetY
		);
		g->DrawImageF(
			mQuitButton->mButtonImage,
			mQuitButton->mX + mQuitButton->mButtonOffsetX + aFractionalOffsetX,
			mQuitButton->mY + mQuitButton->mButtonOffsetY + aFractionalOffsetY
		);
		g->DrawImageF(
			mHelpButton->mButtonImage,
			mHelpButton->mX + mHelpButton->mButtonOffsetX + aFractionalOffsetX,
			mHelpButton->mY + mHelpButton->mButtonOffsetY + aFractionalOffsetY
		);
	}

	{
		auto* aSignFont = Sexy::FONT_BRIANNETOD16 ? Sexy::FONT_BRIANNETOD16 : Sexy::FONT_DWARVENTODCRAFT18;

		// WoodSign1: "欢迎回来，" + player name (live TTF, unified with all 4 planks)
		if (mApp->mPlayerInfo && mApp->mPlayerInfo->mName.size() &&
			mSelectorState != SelectorAnimState::SELECTOR_OPEN && mSelectorState != SelectorAnimState::SELECTOR_NEW_USER)
		{
			int aSign1Idx = aSelectorReanim->FindTrackIndex("woodsign1");
			ReanimatorTransform aTrans1;
			aSelectorReanim->GetCurrentTransform(aSign1Idx, &aTrans1);
			if (aTrans1.mFrame >= 0.0f && aTrans1.mAlpha > 0.01f)
			{
				SexyTransform2D aSign1Mat;
				aSelectorReanim->GetAttachmentOverlayMatrix(aSign1Idx, aSign1Mat);
				const int aWelcomeX = static_cast<int>(aSign1Mat.m02 + 170.5f);
				const int aWelcomeY = static_cast<int>(aSign1Mat.m12 + 78.0f);
				const char* aWelcomeHdr = mIsChineseUi ? "欢迎回来，" : "Welcome back,";
				PvzpDrawString(g, aWelcomeHdr, aWelcomeX + 1, aWelcomeY + 1, aSignFont, Color(18, 32, 14, 220), DrawStringJustification::DS_ALIGN_CENTER);
				PvzpDrawString(g, aWelcomeHdr, aWelcomeX, aWelcomeY, aSignFont, Color(102, 240, 88), DrawStringJustification::DS_ALIGN_CENTER);

				std::string aWelcomeStr = mApp->mPlayerInfo->mName + '!';
				const int aUserX = static_cast<int>(aSign1Mat.m02 + 170.5f);
				const int aUserY = static_cast<int>(aSign1Mat.m12 + 102.5f);
				PvzpDrawString(g, aWelcomeStr, aUserX + 1, aUserY + 1, aSignFont, Color(34, 24, 16, 210), DrawStringJustification::DS_ALIGN_CENTER);
				PvzpDrawString(g, aWelcomeStr, aUserX, aUserY, aSignFont, Color(255, 245, 200), DrawStringJustification::DS_ALIGN_CENTER);
			}
		}

		// WoodSign2: "点击这里，更改用户" (only draw when woodsign2 track is actually visible)
		if (mChangeUserButton && mChangeUserButton->mVisible)
		{
			int aSign2Idx = aSelectorReanim->FindTrackIndex("woodsign2");
			ReanimatorTransform aTrans2;
			aSelectorReanim->GetCurrentTransform(aSign2Idx, &aTrans2);
			if (aTrans2.mFrame >= 0.0f && aTrans2.mAlpha > 0.01f)
			{
				const bool aHot2 = mChangeUserButton->mIsOver || mChangeUserButton->mIsDown;
				const int aSink2 = mChangeUserButton->mIsDown ? 1 : 0;
				const int aX2 = static_cast<int>(aTrans2.mTransX + 145.5f);
				const int aY2 = static_cast<int>(aTrans2.mTransY + 30.0f) + aSink2;
				const char* aLbl2 = mIsChineseUi ? "点击这里，更改用户" : "Click here to change user";
				PvzpDrawString(g, aLbl2, aX2 + 1, aY2 + 1, aSignFont, Color(20, 14, 8, 220), DrawStringJustification::DS_ALIGN_CENTER);
				PvzpDrawString(g, aLbl2, aX2, aY2, aSignFont, aHot2 ? Color(112, 248, 102) : Color(246, 238, 214), DrawStringJustification::DS_ALIGN_CENTER);
			}
		}

		// WoodSign3: "附加关卡" (only draw when woodsign3 track is actually visible)
		if (mZombatarButton && mZombatarButton->mVisible)
		{
			int aSign3Idx = aSelectorReanim->FindTrackIndex("woodsign3");
			ReanimatorTransform aTrans3;
			aSelectorReanim->GetCurrentTransform(aSign3Idx, &aTrans3);
			if (aTrans3.mFrame >= 0.0f && aTrans3.mAlpha > 0.01f)
			{
				const bool aHot3 = mZombatarButton->mIsOver || mZombatarButton->mIsDown;
				const int aSink3 = mZombatarButton->mIsDown ? 1 : 0;
				const int aX3 = static_cast<int>(aTrans3.mTransX + 139.5f);
				const int aY3 = static_cast<int>(aTrans3.mTransY + 35.0f) + aSink3;
				const char* aLbl3 = mIsChineseUi ? "附加关卡" : "Extra Levels";
				PvzpDrawString(g, aLbl3, aX3 + 1, aY3 + 1, aSignFont, Color(20, 14, 8, 220), DrawStringJustification::DS_ALIGN_CENTER);
				PvzpDrawString(g, aLbl3, aX3, aY3, aSignFont, aHot3 ? Color(112, 248, 102) : Color(246, 238, 214), DrawStringJustification::DS_ALIGN_CENTER);
			}
		}
	}
}

void GameSelector::DrawOverlay(Graphics* g)
{
	g->SetLinearBlend(true);
	if (mApp->mPlayerInfo == nullptr)
		return;

	if (!mApp->IsIceDemo() && !mShowStartButton)
	{
		int aOffsetX, aOffsetY;
		if (mAdventureButton->mIsDown && mAdventureButton->mIsOver)
		{
			aOffsetX = 1;
			aOffsetY = 1;
		}
		else
		{
			aOffsetX = 0;
			aOffsetY = 0;
		}

		Reanimation* aSelectorReanim = mApp->ReanimationGet(mSelectorReanimID);
		int aRightIdx = aSelectorReanim->FindTrackIndex("SelectorScreen_BG_Right");
		ReanimatorTransform aTransform;
		aSelectorReanim->GetCurrentTransform(aRightIdx, &aTransform);
		float aTransAreaX = aTransform.mTransX + aOffsetX;
		float aTransAreaY = aTransform.mTransY + aOffsetY;
		float aTransSubX = aTransAreaX;
		float aTransSubY = aTransAreaY;

		int aStage = std::clamp((mLevel - 1) / 10 + 1, 1, 6);
		int aSub = mLevel - (aStage - 1) * 10;
		if (mApp->IsTrialStageLocked() && (mLevel >= 25 || mApp->HasFinishedAdventure()))
		{
			aStage = 3;
			aSub = 4;
		}
		else
		{
			if (aStage == 1)
			{
				aTransAreaY += 1.0f;
			}
			else if (aStage == 4)
			{
				aTransAreaX -= 1.0f;
			}
			if (aSub == 3)
			{
				aTransSubX -= 1.0f;
			}
		}

		g->SetColorizeImages(true);
		g->SetColor(mAdventureButton->mColors.mBkg);
		PvzpDrawImageCelF(g, Sexy::IMAGE_SELECTORSCREEN_LEVELNUMBERS, aTransAreaX + 486.0f, aTransAreaY + 47.f, aStage, 0);
		if (aSub < 10)
		{
			PvzpDrawImageCelF(g, Sexy::IMAGE_SELECTORSCREEN_LEVELNUMBERS, aTransSubX + 509.f, aTransSubY + 50.f, aSub, 0);
		}
		else if (aSub == 10)
		{
			PvzpDrawImageCelF(g, Sexy::IMAGE_SELECTORSCREEN_LEVELNUMBERS, aTransSubX + 509.f, aTransSubY + 50.f, 1, 0);
			PvzpDrawImageCelF(g, Sexy::IMAGE_SELECTORSCREEN_LEVELNUMBERS, aTransSubX + 518.f, aTransSubY + 51.f, 0, 0);
		}
		g->SetColorizeImages(false);
	}

	if (mZenGardenButton->mVisible && mApp->mZenGarden->PlantsNeedWater())
	{
		g->DrawImage(Sexy::IMAGE_PLANTSPEECHBUBBLE, mZenGardenButton->mX + 106, mZenGardenButton->mY + 36);
		g->DrawImage(Sexy::IMAGE_WATERDROP, mZenGardenButton->mX + 123, mZenGardenButton->mY + 45);
	}

	Reanimation* aHandReanim = mApp->ReanimationTryToGet(mHandReanimID);
	if (aHandReanim)
	{
		g->SetClipRect(0, 0, BOARD_WIDTH, BOARD_HEIGHT - 40);
		aHandReanim->Draw(g);
		g->ClearClipRect();
	}
	mApp->ReanimationGet(mLeafReanimID)->Draw(g);
	for (int i = 0; i < 3; i++)
		mApp->ReanimationGet(mFlowerReanimID[i])->Draw(g);

	// @Minerscale: Trophy needs to draw in the DrawOverlay
	Reanimation* aSelectorReanim = mApp->ReanimationGet(mSelectorReanimID);

	int aLeftIdx = aSelectorReanim->FindTrackIndex("SelectorScreen_BG_Left");
	ReanimatorTransform aTransformLeft;
	aSelectorReanim->GetCurrentTransform(aLeftIdx, &aTransformLeft);
	if (mHasTrophy)
	{
		if (mApp->EarnedGoldTrophy())
			PvzpDrawImageCelF(g, Sexy::IMAGE_SUNFLOWER_TROPHY, aTransformLeft.mTransX + 12.f, aTransformLeft.mTransY + 345.f, 1, 0);
		else
			PvzpDrawImageCelF(g, Sexy::IMAGE_SUNFLOWER_TROPHY, aTransformLeft.mTransX + 12.f, aTransformLeft.mTransY + 345.f, 0, 0);

		PvzpParticleSystem* aTrophyParticle = mApp->ParticleTryToGet(mTrophyParticleID);
		if (aTrophyParticle)
			aTrophyParticle->Draw(g);
	}

	mToolTip->Draw(g);
}

void GameSelector::UpdateTooltip()
{
	if (mModeConsoleOpen || (mModeSignWidget && mModeSignWidget->mHover))
	{
		mToolTip->mVisible = false;
		return;
	}
	if (!mApp->HasFinishedAdventure() || mApp->GetDialog(Dialogs::DIALOG_MESSAGE))
		return;

	if (mHasTrophy)
	{
		int aMouseX = mApp->mWidgetManager->mLastMouseX;
		int aMouseY = mApp->mWidgetManager->mLastMouseY;
		if (aMouseX >= 50 && aMouseX < 135 && aMouseY >= 275 && aMouseY < 500)
		{
			if (mApp->EarnedGoldTrophy())
			{
				mToolTip->SetLabel(LawnApp::Pluralize(mApp->mPlayerInfo->mFinishedAdventure, "[GOLD_SUNFLOWER_TOOLTIP]", "[GOLD_SUNFLOWER_TOOLTIP_PLURAL]"));
				mToolTip->mX = 32;
				mToolTip->mY = 510;
				mToolTip->mVisible = true;
			}
			else
			{
				mToolTip->SetLabel("[SILVER_SUNFLOWER_TOOLTIP]");
				mToolTip->mX = 20;
				mToolTip->mY = 495;
				mToolTip->mVisible = true;
			}

			return;
		}
	}

	mToolTip->mVisible = false;
	mToolTip->Update();
}

void GameSelector::Update()
{
	Widget::Update();
	MarkDirty();
	UpdateTooltip();

	if (mSlideCounter > 0) {
		int aNewX = PvzpAnimateCurve(75, 0, mSlideCounter, mStartX, mDestX, PvzpCurves::CURVE_EASE_IN_OUT);
		int aNewY = PvzpAnimateCurve(75, 0, mSlideCounter, mStartY, mDestY, PvzpCurves::CURVE_EASE_IN_OUT);
		Move(aNewX, aNewY);

		mZombatarWidget->Move(aNewX + BOARD_WIDTH, aNewY);
		mAchievementsWidget->mY = aNewY + mApp->mHeight;

		mSlideCounter--;
	}

	mApp->mZenGarden->UpdatePlantNeeds();

	PvzpParticleSystem* aParticle = mApp->ParticleTryToGet(mTrophyParticleID);
	if (aParticle)
		aParticle->Update();

	if (mStartingGame)
	{
		mStartingGameCounter++;
		if (mStartingGameCounter > 450)
		{
			mApp->KillGameSelector();

			if (mApp->IsIceDemo())
			{
				mApp->PreNewGame(GameMode::GAMEMODE_CHALLENGE_ICE, false);
				return;
			}
			if (mApp->IsFirstTimeAdventureMode() && mLevel == 1 && !mApp->SaveFileExists())
			{
				mApp->PreNewGame(GameMode::GAMEMODE_INTRO, false);
				return;
			}
			if (mApp->mPlayerInfo->mNeedsMagicTacoReward && mLevel == 35)
			{
				StoreScreen* aStore = mApp->ShowStoreScreen();
				aStore->SetupForIntro(601);
				aStore->WaitForResult(true);
				mApp->PreNewGame(GameMode::GAMEMODE_ADVENTURE, false);
				return;
			}
			if (ShouldDoZenTuturialBeforeAdventure())
			{
				mApp->PreNewGame(GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN, false);
				mApp->mZenGarden->SetupForZenTutorial();
				return;
			}
			mApp->PreNewGame(GameMode::GAMEMODE_ADVENTURE, true);
			return;
		}

		mAdventureButton->SetBkgColor(mStartingGameCounter % 20 < 10 ? Color(80, 80, 80) : Color::White);
		if (mStartingGameCounter == 125)
			mApp->PlaySample(Sexy::SOUND_EVILLAUGH);
	}

	Reanimation* aSelectorReanim = mApp->ReanimationGet(mSelectorReanimID);
	switch (mSelectorState)
	{
	case SelectorAnimState::SELECTOR_OPEN:
		if (mWidgetManager)
			mWidgetManager->RehupMouse();
		if (aSelectorReanim->mLoopCount > 0)
		{
			aSelectorReanim->AssignRenderGroupToTrack("SelectorScreen_Adventure_button", RENDER_GROUP_HIDDEN);
			aSelectorReanim->AssignRenderGroupToTrack("SelectorScreen_StartAdventure_button", RENDER_GROUP_HIDDEN);
			aSelectorReanim->AssignRenderGroupToTrack("SelectorScreen_Survival_button", RENDER_GROUP_HIDDEN);
			aSelectorReanim->AssignRenderGroupToTrack("SelectorScreen_Challenges_button", RENDER_GROUP_HIDDEN);
			aSelectorReanim->AssignRenderGroupToTrack("SelectorScreen_ZenGarden_button", RENDER_GROUP_HIDDEN);
			mAdventureButton->mBtnNoDraw = false;
			mMinigameButton->mBtnNoDraw = false;
			mPuzzleButton->mBtnNoDraw = false;
			mSurvivalButton->mBtnNoDraw = false;
			mZenGardenButton->mBtnNoDraw = false;
			mHelpButton->mBtnNoDraw = false;
			mOptionsButton->mBtnNoDraw = false;
			mQuitButton->mBtnNoDraw = false;
			mZombatarButton->mBtnNoDraw = false;
			mAchievementsButton->mBtnNoDraw = false;
			mAdventureButton->mMouseVisible = true;
			mMinigameButton->mMouseVisible = true;
			mPuzzleButton->mMouseVisible = true;
			mSurvivalButton->mMouseVisible = true;
			mZenGardenButton->mMouseVisible = true;
			mHelpButton->mMouseVisible = true;
			mOptionsButton->mMouseVisible = true;
			mQuitButton->mMouseVisible = true;
			mStoreButton->mMouseVisible = true;
			mAlmanacButton->mMouseVisible = true;
			mChangeUserButton->mMouseVisible = true;
			mZombatarButton->mMouseVisible = true;
			mAchievementsButton->mMouseVisible = true;

			if (mApp->mPlayerInfo == nullptr)
			{
				mApp->DoCreateUserDialog();
				if (gIsPartnerBuild)
					AddPreviewProfiles();

				mSelectorState = SelectorAnimState::SELECTOR_NEW_USER;
			}
			else
			{
				aSelectorReanim->PlayReanim("anim_sign", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 30.0f);
				mSelectorState = SelectorAnimState::SELECTOR_IDLE;
			}

			if (mHasTrophy)
				AddTrophySparkle();

			if (mApp->mPlayerInfo && mApp->mPlayerInfo->mNeedsMessageOnGameSelector)
			{
				mApp->mPlayerInfo->mNeedsMessageOnGameSelector = 0;
				mApp->WriteCurrentUserConfig();
				mApp->LawnMessageBox(
					Dialogs::DIALOG_MESSAGE,
					"[ADVENTURE_COMPLETE_HEADER]",
					"[ADVENTURE_COMPLETE_BODY]",
					"[DIALOG_BUTTON_OK]",
					"",
					Dialog::BUTTONS_FOOTER
				);
			}
		}
		break;
	case SelectorAnimState::SELECTOR_NEW_USER:
		if (mApp->GetDialog(Dialogs::DIALOG_CREATEUSER) == nullptr)
		{
			aSelectorReanim->PlayReanim("anim_sign", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 30.0f);
			mSelectorState = SelectorAnimState::SELECTOR_SHOW_SIGN;
		}
		break;
	case SelectorAnimState::SELECTOR_SHOW_SIGN:
		if (aSelectorReanim->mLoopCount > 0)
			mSelectorState = SelectorAnimState::SELECTOR_IDLE;
		break;
	case SelectorAnimState::SELECTOR_IDLE:
		break;
	}

	for (int i = 0; i < 6; i++)
	{
		Reanimation* aCloudReanim = mApp->ReanimationGet(mCloudReanimID[i]);
		if (mCloudCounter[i] > 0)
		{
			if (--mCloudCounter[i] == 0)
			{
				aCloudReanim->mLoopCount = 0;
				aCloudReanim->mAnimTime = 0.0f;
				aCloudReanim->mAnimRate = 0.5f;
			}
		}
		else if (aCloudReanim->mLoopCount > 0)
			mCloudCounter[i] = RandRangeInt(2000, 4000);
	}
	aSelectorReanim->Update();

	Reanimation* aLeafReanim = mApp->ReanimationGet(mLeafReanimID);
	aLeafReanim->Update();
	int aLeafTrackIndex = aSelectorReanim->FindTrackIndex("SelectorScreen_BG_Right");
	ReanimatorTransform aLeafTransform;
	aSelectorReanim->GetCurrentTransform(aLeafTrackIndex, &aLeafTransform);
	aLeafReanim->SetPosition(aLeafTransform.mTransX - 71.0f, aLeafTransform.mTransY - 41.0f);
	if (--mLeafCounter == 0)
	{
		float aRate = RandRangeFloat(3.0f, 12.0f);
		aLeafReanim->PlayReanim("anim_grass", ReanimLoopType::REANIM_LOOP, 20, aRate);
		mLeafCounter = RandRangeInt(200, 400);
	}

	for (int i = 0; i < 6; i++)
		mApp->ReanimationGet(mCloudReanimID[i])->Update();
	Reanimation* aHandReanim = mApp->ReanimationTryToGet(mHandReanimID);
	if (aHandReanim)
		aHandReanim->Update();

	TrackButton(mAdventureButton, mShowStartButton ? "SelectorScreen_StartAdventure_button" : "SelectorScreen_Adventure_button", 0.0f, 0.0f);
	TrackButton(mMinigameButton, "SelectorScreen_Survival_button", 0.0f, 0.0f);
	TrackButton(mPuzzleButton, "SelectorScreen_Challenges_button", 0.0f, 0.0f);
	TrackButton(mSurvivalButton, "SelectorScreen_ZenGarden_button", 0.0f, 0.0f);
	TrackButton(mZenGardenButton, "SelectorScreen_BG_Right", 100.0f, 360.0f);
	TrackButton(mOptionsButton, "SelectorScreen_BG_Right", 494.0f, 434.0f);
	TrackButton(mQuitButton, "SelectorScreen_BG_Right", 644.0f, 469.0f);
	TrackButton(mHelpButton, "SelectorScreen_BG_Right", 576.0f, 458.0f);
	TrackButton(mAlmanacButton, "SelectorScreen_BG_Right", 256.0f, 387.0f);
	TrackButton(mStoreButton, "SelectorScreen_BG_Right", 334.0f, 441.0f);
	TrackButton(mChangeUserButton, "woodsign2", 24.0f, 10.0f);
	TrackButton(mZombatarButton, "woodsign3", 4.0f, 7.0f);
	if (mModeSignWidget)
	{
		const bool aShowSign = (mSelectorState == SelectorAnimState::SELECTOR_IDLE) && !mStartingGame;
		mModeSignWidget->SetVisible(aShowSign);
		mModeSignWidget->mMouseVisible = aShowSign;
		mModeSignWidget->Move(mZombatarButton->mX, mZombatarButton->mY + 45);
	}
	TrackButton(mAchievementsButton, "SelectorScreen_BG_Left", 20.f, 480.f);
	aSelectorReanim->SetImageOverride("woodsign2", (mChangeUserButton->mIsOver || mChangeUserButton->mIsDown) ? Sexy::IMAGE_REANIM_SELECTORSCREEN_WOODSIGN2_PRESS : nullptr);
	aSelectorReanim->SetImageOverride("woodsign3", (mZombatarButton->mIsOver || mZombatarButton->mIsDown) ? Sexy::IMAGE_REANIM_SELECTORSCREEN_WOODSIGN3_PRESS : nullptr);
}

void GameSelector::TrackButton(DialogButton* theButton, const char* theTrackName, float theOffsetX, float theOffsetY)
{
	Reanimation* aSelectorReanim = mApp->ReanimationGet(mSelectorReanimID);
	int aTrackIndex = aSelectorReanim->FindTrackIndex(theTrackName);
	ReanimatorTransform aTransform;
	aSelectorReanim->GetCurrentTransform(aTrackIndex, &aTransform);

	theButton->mX = static_cast<int>(aTransform.mTransX + theOffsetX);
	theButton->mY = static_cast<int>(aTransform.mTransY + theOffsetY);
}

void GameSelector::AddedToManager(WidgetManager* theWidgetManager)
{
	Widget::AddedToManager(theWidgetManager);

	theWidgetManager->AddWidget(mZombatarWidget.get());
	theWidgetManager->AddWidget(mAchievementsWidget.get());
}

void GameSelector::RemovedFromManager(WidgetManager* theWidgetManager)
{
	Widget::RemovedFromManager(theWidgetManager);

	theWidgetManager->RemoveWidget(mZombatarWidget.get());
	theWidgetManager->RemoveWidget(mAchievementsWidget.get());
}

void GameSelector::OrderInManagerChanged()
{
	mWidgetManager->PutInfront(mAchievementsWidget.get(), this);
	mWidgetManager->BringToFront(mZombatarWidget.get());
}

void GameSelector::KeyDown(KeyCode theKey)
{
	if (mModeConsoleOpen)
	{
		if (theKey == KeyCode::KEYCODE_ESCAPE || theKey == KeyCode::KEYCODE_SPACE || theKey == KeyCode::KEYCODE_RETURN)
		{
			SetModeConsoleOpen(false);
		}
		return;
	}

	if (theKey == KeyCode::KEYCODE_ESCAPE)
	{
		mApp->ConfirmQuit();
		return;
	}

	if (mApp->mKonamiCheck->Check(theKey))
	{
		mApp->PlayFoley(FoleyType::FOLEY_DROP);
		return;
	}
	if (mApp->mMustacheCheck->Check(theKey) || mApp->mMoustacheCheck->Check(theKey))
	{
		mApp->PlayFoley(FoleyType::FOLEY_POLEVAULT);
		mApp->mMustacheMode = !mApp->mMustacheMode;
		ReportAchievement::GiveAchievement(mApp, MustacheMode, false);
		return;
	}
	if (mApp->mSuperMowerCheck->Check(theKey) || mApp->mSuperMowerCheck2->Check(theKey))
	{
		mApp->PlayFoley(FoleyType::FOLEY_ZAMBONI);
		mApp->mSuperMowerMode = !mApp->mSuperMowerMode;
		return;
	}
	if (mApp->mFutureCheck->Check(theKey))
	{
		mApp->PlaySample(Sexy::SOUND_BOING);
		mApp->mFutureMode = !mApp->mFutureMode;
		return;
	}
	if (mApp->mPinataCheck->Check(theKey))
	{
		if (mApp->CanDoPinataMode())
		{
			mApp->PlayFoley(FoleyType::FOLEY_JUICY);
			mApp->mPinataMode = !mApp->mPinataMode;
			return;
		}
		else
		{
			mApp->PlaySample(Sexy::SOUND_BUZZER);
			return;
		}
	}
	if (mApp->mDanceCheck->Check(theKey))
	{
		if (mApp->CanDoDanceMode())
		{
			mApp->PlayFoley(FoleyType::FOLEY_DANCER);
			mApp->mDanceMode = !mApp->mDanceMode;
			return;
		}
		else
		{
			mApp->PlaySample(Sexy::SOUND_BUZZER);
			return;
		}
	}
	if (mApp->mDaisyCheck->Check(theKey))
	{
		if (mApp->CanDoDaisyMode())
		{
			mApp->PlaySample(Sexy::SOUND_LOADINGBAR_FLOWER);
			mApp->mDaisyMode = !mApp->mDaisyMode;
			return;
		}
		else
		{
			mApp->PlaySample(Sexy::SOUND_BUZZER);
			return;
		}
	}
	if (mApp->mSukhbirCheck->Check(theKey))
	{
		mApp->PlaySample(Sexy::SOUND_SUKHBIR);
		mApp->mSukhbirMode = !mApp->mSukhbirMode;
		return;
	}
}

void GameSelector::KeyChar(char theChar)
{
	if (mStartingGame)
		return;

	if ((gIsPartnerBuild || mApp->mDebugKeysEnabled) && theChar == 'u' && mApp->mPlayerInfo)
	{
		PvzpLogLn("Selector cheat key '{}'", theChar);

		mApp->mPlayerInfo->mFinishedAdventure = 2;
		mApp->mPlayerInfo->AddCoins(50000);
		mApp->mPlayerInfo->mHasUsedCheatKeys = true;
		mApp->mPlayerInfo->mHasUnlockedMinigames = true;
		mApp->mPlayerInfo->mHasUnlockedPuzzleMode = true;
		mApp->mPlayerInfo->mHasUnlockedSurvivalMode = true;

		for (int i = 1; i <= 100; i++)
			if (i != static_cast<int>(GameMode::GAMEMODE_TREE_OF_WISDOM) && i != static_cast<int>(GameMode::GAMEMODE_SCARY_POTTER_ENDLESS) &&
				i != static_cast<int>(GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS) && i != static_cast<int>(GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_3))
				mApp->mPlayerInfo->mChallengeRecords[i - 1] = 20;
		SyncProfile(true);

		mApp->EraseFile(GetSavedGameName(GameMode::GAMEMODE_ADVENTURE, mApp->mPlayerInfo->mId));
		mApp->EraseFile(GetLegacySavedGameName(GameMode::GAMEMODE_ADVENTURE, mApp->mPlayerInfo->mId));
	}

	if (mApp->mDebugKeysEnabled)
	{
		PvzpLogLn("Selector cheat key '{}'", theChar);
		if (theChar == 'c' || theChar == 'C')
		{
			mMinigamesLocked = false;
			mPuzzleLocked = false;
			mSurvivalLocked = false;
			SyncButtons();
		}
	}
}

void GameSelector::MouseDown(int x, int y, [[maybe_unused]] int theClickCount)
{
	for (int i = 0; i < 3; i++)
	{
		Reanimation* aFlowerReanim = mApp->ReanimationGet(mFlowerReanimID[i]);
		if (aFlowerReanim->mAnimRate <= 0.0f && Distance2D(x, y, gFlowerCenter[i][0], gFlowerCenter[i][1]) < 20.0f)
		{
			aFlowerReanim->mAnimRate = 24.0f;
			mApp->PlayFoley(FoleyType::FOLEY_LIMBS_POP);
		}
	}

	if (mApp->mCheatKeys && mStartingGame && mStartingGameCounter < 450)
		mStartingGameCounter = 450;
}

void GameSelector::ButtonMouseEnter(int theId)
{
	if ((theId == GameSelector::GameSelector_Minigame && mMinigamesLocked) ||
		(theId == GameSelector::GameSelector_Puzzle && mPuzzleLocked) ||
		(theId == GameSelector::GameSelector_Survival && mSurvivalLocked))
		return;

	mApp->PlayFoley(FoleyType::FOLEY_BLEEP);
}

void GameSelector::ButtonPress(int theId)
{
	if (theId == GameSelector::GameSelector_Adventure || theId == GameSelector::GameSelector_Minigame ||
		theId == GameSelector::GameSelector_Puzzle || theId == GameSelector::GameSelector_Survival ||
		theId == GameSelector::GameSelector_Zombatar)
		mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);
	else
		mApp->PlaySample(Sexy::SOUND_TAP);
}

void GameSelector::ClickedAdventure()
{
	if (mApp->IsTrialStageLocked() && (mLevel >= 25 || mApp->HasFinishedAdventure()))
	{
		if (mApp->LawnMessageBox(
			Dialogs::DIALOG_MESSAGE,
			"[REPLAY_LEVEL_HEADER]",
			"[REPLAY_LEVEL_BODY]",
			"[DIALOG_BUTTON_YES]",
			"[DIALOG_BUTTON_NO]",
			Dialog::BUTTONS_YES_NO) == Dialog::ID_NO)
			return;

		mApp->mPlayerInfo->mLevel = 24;
		mApp->mPlayerInfo->mFinishedAdventure = 0;
		mApp->EraseFile(GetSavedGameName(GameMode::GAMEMODE_ADVENTURE, mApp->mPlayerInfo->mId));
		mApp->EraseFile(GetLegacySavedGameName(GameMode::GAMEMODE_ADVENTURE, mApp->mPlayerInfo->mId));
	}

	mApp->mMusic->StopAllMusic();
	mApp->PlaySample(Sexy::SOUND_LOSEMUSIC);
	mStartingGame = true;
	mAdventureButton->SetDisabled(true);
	mMinigameButton->SetDisabled(true);
	mPuzzleButton->SetDisabled(true);
	mOptionsButton->SetDisabled(true);
	mQuitButton->SetDisabled(true);
	mHelpButton->SetDisabled(true);
	mChangeUserButton->SetDisabled(true);
	mStoreButton->SetDisabled(true);
	mAlmanacButton->SetDisabled(true);
	mSurvivalButton->SetDisabled(true);
	mZenGardenButton->SetDisabled(true);
	mZombatarButton->SetDisabled(true);
	mAchievementsButton->SetDisabled(true);

	Reanimation* aHandReanim = mApp->AddReanimation(-70.0f, 10.0f, 0, ReanimationType::REANIM_ZOMBIE_HAND);
	aHandReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
	mHandReanimID = mApp->ReanimationGetID(aHandReanim);
	mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
	for (int i = 0; i < aHandReanim->mDefinition->mTracks.count; i++)
		if (Sexy::StrStartsWithIgnoreCase(aHandReanim->mDefinition->mTracks.tracks[i].mName, "rock"))
			aHandReanim->mTrackInstances[i].mIgnoreClipRect = true;
}

bool GameSelector::ShouldDoZenTuturialBeforeAdventure()
{
	return !mApp->HasFinishedAdventure() && mApp->mPlayerInfo->GetLevel() == 45 && mApp->mPlayerInfo->mNumPottedPlants == 0;
}

void GameSelector::ButtonDepress(int theId)
{
	if (mSlideCounter > 0)
		return;

	if (theId == GameSelector::GameSelector_Minigame && mMinigamesLocked)
	{
		mApp->LawnMessageBox(Dialogs::DIALOG_MESSAGE, "[MODE_LOCKED]", "[MINIGAME_LOCKED_MESSAGE]", "[DIALOG_BUTTON_OK]", "", Dialog::BUTTONS_FOOTER);
		return;
	}
	if (theId == GameSelector::GameSelector_Puzzle && mPuzzleLocked)
	{
		mApp->LawnMessageBox(Dialogs::DIALOG_MESSAGE, "[MODE_LOCKED]", "[PUZZLE_LOCKED_MESSAGE]", "[DIALOG_BUTTON_OK]", "", Dialog::BUTTONS_FOOTER);
		return;
	}
	if (theId == GameSelector::GameSelector_Survival && mSurvivalLocked)
	{
		mApp->LawnMessageBox(Dialogs::DIALOG_MESSAGE, "[MODE_LOCKED]", "[SURVIVAL_LOCKED_MESSAGE]", "[DIALOG_BUTTON_OK]", "", Dialog::BUTTONS_FOOTER);
		return;
	}

	switch (theId)
	{
	case GameSelector::GameSelector_Adventure:
		ClickedAdventure();
		break;
	case GameSelector::GameSelector_Minigame:
		mApp->KillGameSelector();
		mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_CHALLENGE);
		break;
	case GameSelector::GameSelector_Puzzle:
		mApp->KillGameSelector();
		mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_PUZZLE);
		break;
	case GameSelector::GameSelector_Survival:
		mApp->KillGameSelector();
		mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_SURVIVAL);
		break;
	case GameSelector::GameSelector_Quit:
		mApp->ConfirmQuit();
		break;
	case GameSelector::GameSelector_Help:
		mApp->KillGameSelector();
		mApp->ShowAwardScreen(AwardType::AWARD_HELP_ZOMBIENOTE, false);
		break;
	case GameSelector::GameSelector_Options:
		mApp->DoNewOptions(true);
		break;
	case GameSelector::GameSelector_ChangeUser:
		mApp->DoUserDialog();
		break;
	case GameSelector::GameSelector_Store:
	{
		StoreScreen* aStore = mApp->ShowStoreScreen();
		aStore->WaitForResult(true);
		if (aStore->mGoToTreeNow)
		{
			mApp->KillGameSelector();
			mApp->PreNewGame(GameMode::GAMEMODE_TREE_OF_WISDOM, false);
		}
		else
			mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME);

		break;
	}
	case GameSelector::GameSelector_Almanac:
		mApp->DoAlmanacDialog()->WaitForResult(true);
		mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME);
		break;
	case GameSelector::GameSelector_ZenGarden:
		mApp->KillGameSelector();
		mApp->PreNewGame(GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN, false);
		if (ShouldDoZenTuturialBeforeAdventure())
			mApp->mZenGarden->SetupForZenTutorial();
		break;
	case GameSelector::GameSelector_Zombatar:
		ShowZombatarScreen();
		break;
	case GameSelector::GameSelector_Achievements:
		ShowAchievementsScreen();
		break;
	}
}

void GameSelector::AddPreviewProfiles()
{
	PlayerInfo* aProfile;

	aProfile = mApp->mProfileMgr->AddProfile("2 Night");
	if (aProfile)
	{
		aProfile->mLevel = 11;
		aProfile->SaveDetails();
	}

	aProfile = mApp->mProfileMgr->AddProfile("3 Pool");
	if (aProfile)
	{
		aProfile->mLevel = 21;
		aProfile->mHasUnlockedMinigames = 1;
		aProfile->mCoins = 400;
		aProfile->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] = 1;
		aProfile->SaveDetails();
	}

	aProfile = mApp->mProfileMgr->AddProfile("4 Fog");
	if (aProfile)
	{
		aProfile->mLevel = 31;
		aProfile->mHasUnlockedMinigames = 1;
		aProfile->mHasUnlockedSurvivalMode = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] = 2;
		aProfile->mPurchases[StoreItem::STORE_ITEM_POOL_CLEANER] = 1;
		aProfile->mCoins = 400;
		aProfile->SaveDetails();
	}

	aProfile = mApp->mProfileMgr->AddProfile("5 Roof");
	if (aProfile)
	{
		aProfile->mLevel = 41;
		aProfile->mHasUnlockedMinigames = 1;
		aProfile->mHasUnlockedPuzzleMode = 1;
		aProfile->mHasUnlockedSurvivalMode = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] = 2;
		aProfile->mPurchases[StoreItem::STORE_ITEM_POOL_CLEANER] = 1;
		aProfile->mCoins = 500;
		aProfile->SaveDetails();
	}

	aProfile = mApp->mProfileMgr->AddProfile("Complete");
	if (aProfile)
	{
		aProfile->mLevel = 1;
		aProfile->mFinishedAdventure = 1;
		aProfile->mHasUnlockedMinigames = 1;
		aProfile->mHasUnlockedPuzzleMode = 1;
		aProfile->mHasUnlockedSurvivalMode = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] = 2;
		aProfile->mPurchases[StoreItem::STORE_ITEM_POOL_CLEANER] = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_ROOF_CLEANER] = 1;
		aProfile->mCoins = 1000;
		aProfile->SaveDetails();
	}

	aProfile = mApp->mProfileMgr->AddProfile("Full Unlock");
	if (aProfile)
	{
		aProfile->mLevel = 1;
		aProfile->mFinishedAdventure = 2;
		aProfile->AddCoins(50000);
		aProfile->mPurchases[StoreItem::STORE_ITEM_FERTILIZER] = PURCHASE_COUNT_OFFSET + 5;
		aProfile->mPurchases[StoreItem::STORE_ITEM_BUG_SPRAY] = PURCHASE_COUNT_OFFSET + 5;
		aProfile->mPurchases[StoreItem::STORE_ITEM_CHOCOLATE] = PURCHASE_COUNT_OFFSET + 5;
		aProfile->mPurchases[StoreItem::STORE_ITEM_TREE_FOOD] = PURCHASE_COUNT_OFFSET + 5;
		aProfile->mHasUnlockedMinigames = 1;
		aProfile->mHasUnlockedPuzzleMode = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_PLANT_GATLINGPEA] = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_PLANT_TWINSUNFLOWER] = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_PLANT_GLOOMSHROOM] = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_PLANT_CATTAIL] = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_PLANT_WINTERMELON] = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_PLANT_GOLD_MAGNET] = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_PLANT_SPIKEROCK] = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_PLANT_COBCANNON] = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_PLANT_IMITATER] = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] = 3;
		aProfile->mPurchases[StoreItem::STORE_ITEM_POOL_CLEANER] = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_ROOF_CLEANER] = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_PHONOGRAPH] = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_GARDENING_GLOVE] = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_MUSHROOM_GARDEN] = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_WHEEL_BARROW] = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_AQUARIUM_GARDEN] = 1;
		aProfile->mPurchases[StoreItem::STORE_ITEM_TREE_OF_WISDOM] = 1;

		aProfile->mChallengeRecords[static_cast<int>(GameMode::GAMEMODE_TREE_OF_WISDOM) - 1] = 1;
		for (int i = 1; i <= 100; i++)
			if (i != static_cast<int>(GameMode::GAMEMODE_TREE_OF_WISDOM) && i != static_cast<int>(GameMode::GAMEMODE_SCARY_POTTER_ENDLESS) &&
				i != static_cast<int>(GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS) && i != static_cast<int>(GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_3))
				aProfile->mChallengeRecords[i - 1] = 20;

		aProfile->SaveDetails();
	}
}

void GameSelector::SlideTo(int theX, int theY)
{
	if (mSlideCounter > 0)
		return;

	mSlideCounter = 75;
	mDestX = theX;
	mDestY = theY;
	mStartX = mX;
	mStartY = mY;
}

void GameSelector::ShowZombatarScreen()
{
	mApp->KillGameSelector();
	mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_LIMBO);
	return;
	if (!mZombatarWidget)
		return;
	if (mApp->mPlayerInfo && !mApp->mPlayerInfo->mZombatarAccepted)
		mApp->ShowZombatarTOS();
	else
		mZombatarWidget->Open();
}

void GameSelector::ShowAchievementsScreen()
{
	if (mModeConsoleOpen)
		SetModeConsoleOpen(false);
	SlideTo(0, -mApp->mHeight);
	mWidgetManager->SetFocus(mAchievementsWidget.get());
}

int GameSelector::GetCurrentRuleMode() const
{
	if (mApp->mIs95Mode) return 1;
	if (mApp->mIsRandomMode) return 2;
	if (mApp->mIsBetaMode) return 3;
	return 0;
}

void GameSelector::SelectRuleMode(int theMode)
{
	const bool aWasBeta = mApp->mIsBetaMode;
	mApp->mIs95Mode = (theMode == 1);
	mApp->mIsRandomMode = (theMode == 2);
	mApp->mIsBetaMode = (theMode == 3);
	mApp->WriteToRegistry();
	Sexy::GLInterface::SetActiveHd2xModPack(mApp->mIsBetaMode ? "beta" : "");
	if (aWasBeta != mApp->mIsBetaMode && mApp->mGLInterface)
	{
		mApp->mGLInterface->ReloadHd2xModTextures();
	}
	mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
	if (mModeSignWidget)
		mModeSignWidget->MarkDirty();
	if (mModeConsoleOverlay)
		mModeConsoleOverlay->MarkDirty();
}

void GameSelector::ToggleBetaHardFlag(uint32_t theFlag)
{
	mApp->mBetaHardFlags = (mApp->mBetaHardFlags ^ theFlag) & LawnApp::BETA_HARD_MASK;
	mApp->WriteToRegistry();
	mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
	if (mModeSignWidget)
		mModeSignWidget->MarkDirty();
	if (mModeConsoleOverlay)
		mModeConsoleOverlay->MarkDirty();
}

void GameSelector::ResetBetaHardFlags()
{
	mApp->mBetaHardFlags = LawnApp::BETA_HARD_NONE;
	mApp->WriteToRegistry();
	mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
	if (mModeSignWidget)
		mModeSignWidget->MarkDirty();
	if (mModeConsoleOverlay)
		mModeConsoleOverlay->MarkDirty();
}

void GameSelector::SetModeConsoleOpen(bool theOpen)
{
	mModeConsoleOpen = theOpen;
	if (mModeConsoleOverlay)
	{
		mModeConsoleOverlay->mHoverTab = -1;
		mModeConsoleOverlay->mHoverMode = -1;
		mModeConsoleOverlay->mHoverHard = -1;
		mModeConsoleOverlay->mHoverQol = -1;
		mModeConsoleOverlay->mHoverQuickLvl = -1;
		mModeConsoleOverlay->mHoverBtn = 0;
		mModeConsoleOverlay->SetVisible(theOpen);
		mModeConsoleOverlay->mMouseVisible = theOpen;
		mModeConsoleOverlay->MarkDirty();
	}
	if (!theOpen)
	{
		mApp->WriteToRegistry();
		if (mModeSignWidget)
			mModeSignWidget->MarkDirty();
	}
	MarkDirty();
}
