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
#include <filesystem>
#include <fstream>
#include <memory>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include "../Board.h"
#include "GameButton.h"
#include "../Cutscene.h"
#include "AlmanacDialog.h"
#include "../LawnCommon.h"
#include "../../LawnApp.h"
#include "../System/Music.h"
#include "../../Resources.h"
#include "NewOptionsDialog.h"
#include "graphics/GLInterface.h"
#include "../../ConstEnums.h"
#include "../../PvzpLib/PvzpFoley.h"
#include "../../SexyAppFramework/FileSystem.h"
#include "widget/Slider.h"
#include "widget/Checkbox.h"
#include "widget/Widget.h"
#include "../../PvzpLib/PvzpStringFile.h"

using namespace Sexy;

class ModeDropdownOverlay : public Sexy::Widget
{
public:
	NewOptionsDialog* mOwner;
	int mHoverIndex = -1;
	Sexy::Rect mMenuRect;

	explicit ModeDropdownOverlay(NewOptionsDialog* theOwner) : mOwner(theOwner)
	{
		mVisible = false;
		mMouseVisible = false;
	}

	static constexpr int kModeCount = 4;

	int HitTestRow(int x, int y) const
	{
		if (!mMenuRect.Contains(x, y))
			return -1;
		int aRowH = mMenuRect.mHeight / kModeCount;
		if (aRowH <= 0)
			return -1;
		int aIdx = (y - mMenuRect.mY) / aRowH;
		return (aIdx >= 0 && aIdx < kModeCount) ? aIdx : -1;
	}

	void MouseMove(int x, int y) override
	{
		int aNewHover = HitTestRow(x, y);
		mDoFinger = (aNewHover >= 0);
		if (aNewHover != mHoverIndex)
		{
			mHoverIndex = aNewHover;
			MarkDirty();
		}
	}

	void MouseLeave() override
	{
		mDoFinger = false;
		if (mHoverIndex != -1)
		{
			mHoverIndex = -1;
			MarkDirty();
		}
	}

	void MouseDown(int x, int y, int theClickCount) override
	{
		(void)theClickCount;
		int aIdx = HitTestRow(x, y);
		if (aIdx >= 0)
		{
			mOwner->SelectRuleMode(aIdx);
		}
		else
		{
			mOwner->SetModeDropdownOpen(false);
		}
	}

	void Draw(Sexy::Graphics* g) override
	{
		if (!mVisible)
			return;

		const Rect& r = mMenuRect;
		const int aRowH = r.mHeight / kModeCount;
		const int aCurMode = mOwner->GetCurrentRuleMode();

		// Subtle drop shadow
		g->SetColor(Color(0, 0, 0, 140));
		g->FillRect(r.mX + 3, r.mY + 3, r.mWidth, r.mHeight);

		// Dark PvZ stone panel background
		g->SetColor(Color(38, 36, 54, 248));
		g->FillRect(r.mX, r.mY, r.mWidth, r.mHeight);

		// Outer beveled border
		g->SetColor(Color(126, 128, 166, 255));
		g->DrawRect(r.mX, r.mY, r.mWidth - 1, r.mHeight - 1);
		g->SetColor(Color(20, 18, 30, 255));
		g->DrawRect(r.mX + 1, r.mY + 1, r.mWidth - 3, r.mHeight - 3);

		const char* aZhLabels[kModeCount] = { "原版模式", "95版模式", "随机模式", "Beta困难版" };
		const char* aEnLabels[kModeCount] = { "Classic", "95 Edition", "Random Mode", "Beta Hard" };
		auto* aFont = FONT_BRIANNETOD16 ? FONT_BRIANNETOD16 : FONT_DWARVENTODCRAFT18;

		for (int i = 0; i < kModeCount; ++i)
		{
			const int ry = r.mY + i * aRowH;
			if (i == mHoverIndex)
			{
				g->SetColor(Color(76, 80, 122, 240));
				g->FillRect(r.mX + 2, ry + 2, r.mWidth - 4, aRowH - 3);
			}
			else if (i == aCurMode)
			{
				g->SetColor(Color(56, 62, 92, 235));
				g->FillRect(r.mX + 2, ry + 2, r.mWidth - 4, aRowH - 3);
			}

			if (i > 0)
			{
				g->SetColor(Color(82, 84, 114, 180));
				g->FillRect(r.mX + 8, ry, r.mWidth - 16, 1);
			}

			const bool aSel = (i == aCurMode);
			std::string aText = mOwner->mIsChineseUi
				? (aSel ? std::string("● ") + aZhLabels[i] : std::string("  ") + aZhLabels[i])
				: (aSel ? std::string("* ") + aEnLabels[i] : std::string("  ") + aEnLabels[i]);
			Color aCol = aSel ? Color(255, 240, 110) : (i == mHoverIndex ? Color::White : Color(210, 212, 236));
			PvzpDrawString(g, aText, r.mX + 16, ry + aRowH / 2 + 6, aFont, aCol, DrawStringJustification::DS_ALIGN_LEFT);
		}
	}
};

class BetaConsoleOverlay : public Sexy::Widget
{
public:
	NewOptionsDialog* mOwner;
	int mHoverRow = -1;
	int mHoverBtn = 0; // 0=none, 1=reset, 2=done
	Sexy::Rect mPanelRect;
	Sexy::Rect mResetRect;
	Sexy::Rect mDoneRect;

	static constexpr int kRowCount = 6;
	static constexpr int kHeaderH = 40;
	static constexpr int kRowH = 38;

	explicit BetaConsoleOverlay(NewOptionsDialog* theOwner) : mOwner(theOwner)
	{
		mVisible = false;
		mMouseVisible = false;
		mPanelRect = Rect(36, 86, 351, 336);
		mResetRect = Rect(56, 370, 140, 36);
		mDoneRect = Rect(227, 370, 140, 36);
	}

	static uint32_t FlagForRow(int theRow)
	{
		static constexpr uint32_t kFlags[kRowCount] = {
			LawnApp::BETA_HARD_A,
			LawnApp::BETA_HARD_B,
			LawnApp::BETA_HARD_C,
			LawnApp::BETA_HARD_D,
			LawnApp::BETA_HARD_E,
			LawnApp::BETA_HARD_F
		};
		return (theRow >= 0 && theRow < kRowCount) ? kFlags[theRow] : 0u;
	}

	int HitTestRow(int x, int y) const
	{
		const int aListTop = mPanelRect.mY + kHeaderH + 2;
		const int aListH = kRowCount * kRowH;
		if (x < mPanelRect.mX + 10 || x >= mPanelRect.mX + mPanelRect.mWidth - 10)
			return -1;
		if (y < aListTop || y >= aListTop + aListH)
			return -1;
		int aIdx = (y - aListTop) / kRowH;
		return (aIdx >= 0 && aIdx < kRowCount) ? aIdx : -1;
	}

	void MouseMove(int x, int y) override
	{
		int aRow = HitTestRow(x, y);
		int aBtn = mResetRect.Contains(x, y) ? 1 : (mDoneRect.Contains(x, y) ? 2 : 0);
		mDoFinger = (aRow >= 0 || aBtn != 0);
		if (aRow != mHoverRow || aBtn != mHoverBtn)
		{
			mHoverRow = aRow;
			mHoverBtn = aBtn;
			MarkDirty();
		}
	}

	void MouseLeave() override
	{
		mDoFinger = false;
		if (mHoverRow != -1 || mHoverBtn != 0)
		{
			mHoverRow = -1;
			mHoverBtn = 0;
			MarkDirty();
		}
	}

	void MouseDown(int x, int y, int theClickCount) override
	{
		(void)theClickCount;
		if (mResetRect.Contains(x, y))
		{
			mOwner->ResetBetaHardFlags();
			return;
		}
		if (mDoneRect.Contains(x, y) || !mPanelRect.Contains(x, y))
		{
			mOwner->SetBetaConsoleOpen(false);
			return;
		}
		int aRow = HitTestRow(x, y);
		if (aRow >= 0)
		{
			mOwner->ToggleBetaHardFlag(FlagForRow(aRow));
		}
	}

	void Draw(Sexy::Graphics* g) override
	{
		if (!mVisible)
			return;

		// Dim backdrop over dialog
		g->SetColor(Color(10, 10, 18, 155));
		g->FillRect(0, 0, mWidth, mHeight);

		const Rect& r = mPanelRect;
		g->SetColor(Color(0, 0, 0, 160));
		g->FillRect(r.mX + 4, r.mY + 4, r.mWidth, r.mHeight);

		// Dark PvZ stone panel
		g->SetColor(Color(34, 33, 50, 252));
		g->FillRect(r.mX, r.mY, r.mWidth, r.mHeight);
		g->SetColor(Color(138, 140, 180, 255));
		g->DrawRect(r.mX, r.mY, r.mWidth - 1, r.mHeight - 1);
		g->SetColor(Color(18, 16, 28, 255));
		g->DrawRect(r.mX + 1, r.mY + 1, r.mWidth - 3, r.mHeight - 3);

		// Header bar
		g->SetColor(Color(48, 46, 72, 255));
		g->FillRect(r.mX + 2, r.mY + 2, r.mWidth - 4, kHeaderH - 2);
		g->SetColor(Color(98, 100, 136, 220));
		g->FillRect(r.mX + 2, r.mY + kHeaderH, r.mWidth - 4, 1);

		auto* aFont = FONT_BRIANNETOD16 ? FONT_BRIANNETOD16 : FONT_DWARVENTODCRAFT18;
		const char* aTitle = mOwner->mIsChineseUi ? "Beta 难度控制台" : "Beta Difficulty Console";
		PvzpDrawString(g, aTitle, r.mX + r.mWidth / 2, r.mY + 27, aFont, Color(255, 232, 110), DrawStringJustification::DS_ALIGN_CENTER);

		static const char* kZhRows[kRowCount] = {
			"HardA  僵尸潮 (出怪点数 ×1.5)",
			"HardB  持久战 (冒险波数 +10)",
			"HardC  经济紧缩 (阳光消耗 +25)",
			"HardD  极速攻势 (僵尸移速 ×1.2)",
			"HardE  墓碑荒野 (额外刷出墓碑)",
			"HardF  隐形僵尸 (全员隐身)"
		};
		static const char* kEnRows[kRowCount] = {
			"HardA  Swarm (1.5x Zombies)",
			"HardB  Endurance (+10 Waves)",
			"HardC  Inflation (+25 Sun)",
			"HardD  Haste (1.2x Speed)",
			"HardE  Graves (Extra Graves)",
			"HardF  Invisible Zombies"
		};

		const int aListTop = r.mY + kHeaderH + 2;
		const uint32_t aFlags = mOwner->mApp->mBetaHardFlags;

		for (int i = 0; i < kRowCount; ++i)
		{
			const int ry = aListTop + i * kRowH;
			const bool aOn = (aFlags & FlagForRow(i)) != 0;
			const bool aHover = (i == mHoverRow);

			if (aHover)
			{
				g->SetColor(Color(74, 78, 120, 235));
				g->FillRect(r.mX + 8, ry + 2, r.mWidth - 16, kRowH - 4);
			}
			else if (aOn)
			{
				g->SetColor(Color(52, 68, 62, 215));
				g->FillRect(r.mX + 8, ry + 2, r.mWidth - 16, kRowH - 4);
			}

			if (i > 0)
			{
				g->SetColor(Color(76, 78, 108, 150));
				g->FillRect(r.mX + 12, ry, r.mWidth - 24, 1);
			}

			// Checkbox square
			const int bx = r.mX + 18;
			const int by = ry + (kRowH - 16) / 2;
			g->SetColor(aOn ? Color(76, 176, 86, 255) : Color(26, 26, 40, 255));
			g->FillRect(bx, by, 16, 16);
			g->SetColor(aOn ? Color(175, 255, 165, 255) : Color(130, 134, 170, 255));
			g->DrawRect(bx, by, 15, 15);
			if (aOn)
			{
				// Crisp checkmark inside 16x16 box
				g->SetColor(Color(255, 255, 240, 255));
				g->FillRect(bx + 3, by + 8, 3, 3);
				g->FillRect(bx + 5, by + 10, 3, 3);
				g->FillRect(bx + 7, by + 8, 3, 3);
				g->FillRect(bx + 9, by + 6, 3, 3);
				g->FillRect(bx + 11, by + 4, 2, 3);
			}

			Color aTextCol = aOn ? Color(255, 244, 140) : (aHover ? Color::White : Color(214, 216, 238));
			const char* aLabel = mOwner->mIsChineseUi ? kZhRows[i] : kEnRows[i];
			PvzpDrawString(g, aLabel, bx + 26, ry + kRowH / 2 + 6, aFont, aTextCol, DrawStringJustification::DS_ALIGN_LEFT);
		}

		// Footer buttons
		auto drawBtn = [&](const Rect& br, const char* label, bool hover, bool primary)
		{
			g->SetColor(primary
				? (hover ? Color(78, 150, 74, 255) : Color(58, 122, 58, 255))
				: (hover ? Color(96, 76, 82, 255) : Color(70, 56, 66, 255)));
			g->FillRect(br.mX, br.mY, br.mWidth, br.mHeight);
			g->SetColor(hover ? Color(235, 240, 255, 255) : Color(150, 154, 188, 255));
			g->DrawRect(br.mX, br.mY, br.mWidth - 1, br.mHeight - 1);
			PvzpDrawString(g, label, br.mX + br.mWidth / 2, br.mY + br.mHeight / 2 + 6, aFont, Color::White, DrawStringJustification::DS_ALIGN_CENTER);
		};
		drawBtn(mResetRect, mOwner->mIsChineseUi ? "重置默认" : "Reset", mHoverBtn == 1, false);
		drawBtn(mDoneRect, mOwner->mIsChineseUi ? "完成" : "Done", mHoverBtn == 2, true);
	}
};

namespace
{
bool IsChineseLanguageActive(const std::filesystem::path& theResDir)
{
	std::error_code ec;
	if (std::filesystem::is_directory(theResDir / "hd2x" / "data", ec))
		return true;
	if (std::filesystem::is_directory(theResDir / "hd2x" / "data_zh", ec))
		return false;

	std::ifstream aIn(theResDir / "properties" / "pvz-portable.xml", std::ios::binary);
	if (aIn)
	{
		std::string aContent((std::istreambuf_iterator<char>(aIn)), std::istreambuf_iterator<char>());
		if (aContent.find("OPTIONS_MUSIC_LABEL") != std::string::npos && aContent.find("\xE9\x9F\xB3\xE4\xB9\x90") != std::string::npos)
			return true;
	}
	return false;
}

bool ApplyLanguageSwitch(const std::filesystem::path& theResDir, bool theToChinese, std::string& outError)
{
	std::error_code ec;
	if (std::filesystem::is_regular_file(theResDir / "main.pak", ec))
	{
		outError = theToChinese
			? "检测到 main.pak，请使用 switch_lang.py 或拆包后切换。"
			: "main.pak detected. Please use switch_lang.py or unpack it first.";
		return false;
	}

	const std::filesystem::path aLangDir = theResDir / "lang" / (theToChinese ? "zh" : "en");
	const std::filesystem::path aSrcData = aLangDir / "data";
	const std::filesystem::path aSrcStrings = aLangDir / "LawnStrings.txt";
	const std::filesystem::path aSrcXml = aLangDir / "pvz-portable.xml";
	if (!std::filesystem::is_directory(aSrcData, ec) ||
		!std::filesystem::is_regular_file(aSrcStrings, ec) ||
		!std::filesystem::is_regular_file(aSrcXml, ec))
	{
		outError = theToChinese
			? "缺少 lang/zh 语言包文件。"
			: "Missing lang/en language pack files.";
		return false;
	}

	// Copy into a temporary sibling directory first so we never leave data/ half-deleted.
	const std::filesystem::path aDstData = theResDir / "data";
	const std::filesystem::path aTmpData = theResDir / "data_lang_tmp";
	std::filesystem::remove_all(aTmpData, ec);
	ec.clear();
	std::filesystem::copy(aSrcData, aTmpData, std::filesystem::copy_options::recursive | std::filesystem::copy_options::overwrite_existing, ec);
	if (ec)
	{
		std::error_code cleanupEc;
		std::filesystem::remove_all(aTmpData, cleanupEc);
		outError = "Failed to copy language data: " + ec.message();
		return false;
	}

	const std::filesystem::path aOldData = theResDir / "data_lang_old";
	std::filesystem::remove_all(aOldData, ec);
	ec.clear();
	bool aHadOldData = std::filesystem::exists(aDstData, ec);
	if (aHadOldData)
	{
		std::filesystem::rename(aDstData, aOldData, ec);
		if (ec)
		{
			std::error_code cleanupEc;
			std::filesystem::remove_all(aTmpData, cleanupEc);
			outError = "Failed to replace data/: " + ec.message();
			return false;
		}
	}

	std::filesystem::rename(aTmpData, aDstData, ec);
	if (ec)
	{
		if (aHadOldData)
		{
			std::error_code rollbackEc;
			std::filesystem::rename(aOldData, aDstData, rollbackEc);
		}
		outError = "Failed to activate new data/: " + ec.message();
		return false;
	}
	if (aHadOldData)
	{
		std::error_code cleanupEc;
		std::filesystem::remove_all(aOldData, cleanupEc);
	}

	std::filesystem::copy_file(aSrcStrings, theResDir / "properties" / "LawnStrings.txt", std::filesystem::copy_options::overwrite_existing, ec);
	if (ec)
	{
		outError = "Failed to copy LawnStrings.txt: " + ec.message();
		return false;
	}
	std::filesystem::copy_file(aSrcXml, theResDir / "properties" / "pvz-portable.xml", std::filesystem::copy_options::overwrite_existing, ec);
	if (ec)
	{
		outError = "Failed to copy pvz-portable.xml: " + ec.message();
		return false;
	}

	const std::filesystem::path aHdZh = theResDir / "hd2x" / "data";
	const std::filesystem::path aHdZhOff = theResDir / "hd2x" / "data_zh";
	if (!theToChinese && std::filesystem::is_directory(aHdZh, ec))
	{
		std::filesystem::rename(aHdZh, aHdZhOff, ec);
	}
	else if (theToChinese && std::filesystem::is_directory(aHdZhOff, ec) && !std::filesystem::is_directory(aHdZh, ec))
	{
		std::filesystem::rename(aHdZhOff, aHdZh, ec);
	}

	return true;
}

bool RelaunchSelf()
{
#ifdef _WIN32
	wchar_t aExePath[MAX_PATH] = {};
	DWORD aLen = GetModuleFileNameW(nullptr, aExePath, MAX_PATH);
	if (aLen == 0 || aLen >= MAX_PATH)
		return false;

	std::filesystem::path aDir = std::filesystem::path(aExePath).parent_path();
	STARTUPINFOW aSi = {};
	aSi.cb = sizeof(aSi);
	PROCESS_INFORMATION aPi = {};
	BOOL aOk = CreateProcessW(
		aExePath,
		nullptr,
		nullptr,
		nullptr,
		FALSE,
		0,
		nullptr,
		aDir.c_str(),
		&aSi,
		&aPi
	);
	if (!aOk)
		return false;
	CloseHandle(aPi.hThread);
	CloseHandle(aPi.hProcess);
	return true;
#else
	return false;
#endif
}
} // namespace

NewOptionsDialog::NewOptionsDialog(LawnApp* theApp, bool theFromGameSelector) :
	Dialog(nullptr, nullptr, Dialogs::DIALOG_NEWOPTIONS, true, "Options", "", "", Dialog::BUTTONS_NONE)
{
	mApp = theApp;
	mFromGameSelector = theFromGameSelector;
	mModeDropdownOpen = false;
	mBetaConsoleOpen = false;
	SetButtonTextColor(Color(255, 255, 100));
	mAlmanacButton = MakeButton(NewOptionsDialog::NewOptionsDialog_Almanac, this, "[VIEW_ALMANAC_BUTTON]");
	mRestartButton = MakeButton(NewOptionsDialog::NewOptionsDialog_Restart, this, "[RESTART_LEVEL]");
	mBackToMainButton = MakeButton(NewOptionsDialog::NewOptionsDialog_MainMenu, this, "[MAIN_MENU_BUTTON]");
	std::filesystem::path aResDir = PathFromU8(GetResourceFolder());
	if (aResDir.empty()) aResDir = std::filesystem::current_path();
	mIsChineseUi = IsChineseLanguageActive(aResDir);
	mLanguageButton = MakeButton(NewOptionsDialog::NewOptionsDialog_Language, this, mIsChineseUi ? "切换英文" : "Switch to 中文");
	mLanguageButton->SetVisible(mFromGameSelector);
	mRule95Button = MakeButton(NewOptionsDialog::NewOptionsDialog_Rule95, this, "");
	mRule95Button->SetVisible(mFromGameSelector);
	mBetaConsoleButton = MakeButton(NewOptionsDialog::NewOptionsDialog_BetaConsole, this, "");
	mBetaConsoleButton->SetVisible(mFromGameSelector && mApp->mIsBetaMode);
	mModeDropdownOverlay = std::make_unique<ModeDropdownOverlay>(this);
	mBetaConsoleOverlay = std::make_unique<BetaConsoleOverlay>(this);
	RefreshRuleModeLabel();

	mBackToGameButton = MakeNewButton(
		Dialog::ID_OK,
		this,
		"[BACK_TO_GAME]",
		nullptr,
		IMAGE_OPTIONS_BACKTOGAMEBUTTON0,
		IMAGE_OPTIONS_BACKTOGAMEBUTTON0,
		IMAGE_OPTIONS_BACKTOGAMEBUTTON2
	);
	mBackToGameButton->mTranslateX = 0;
	mBackToGameButton->mTranslateY = 0;
	mBackToGameButton->mTextOffsetX = -2;
	mBackToGameButton->mTextOffsetY = -5;
	mBackToGameButton->mTextDownOffsetX = 0;
	mBackToGameButton->mTextDownOffsetY = 1;
	mBackToGameButton->SetFont(FONT_DWARVENTODCRAFT36GREENINSET);
	mBackToGameButton->SetLabelColor(Color::White);
	mBackToGameButton->SetLabelHiliteColor(Color::White);
	mBackToGameButton->mHiliteFont = FONT_DWARVENTODCRAFT36BRIGHTGREENINSET;

	mMusicVolumeSlider = std::make_unique<Slider>(IMAGE_OPTIONS_SLIDERSLOT, IMAGE_OPTIONS_SLIDERKNOB2, NewOptionsDialog::NewOptionsDialog_MusicVolume, this);
	double aMusicVolume = theApp->GetMusicVolume();
	aMusicVolume = std::max(0.0, std::min(1.0, aMusicVolume));
	mMusicVolumeSlider->SetValue(aMusicVolume);

	mSfxVolumeSlider = std::make_unique<Slider>(IMAGE_OPTIONS_SLIDERSLOT, IMAGE_OPTIONS_SLIDERKNOB2, NewOptionsDialog::NewOptionsDialog_SoundVolume, this);
	mSfxVolumeSlider->SetValue(theApp->GetSfxVolume() / 0.65);

	mFullscreenCheckbox = MakeNewCheckbox(NewOptionsDialog::NewOptionsDialog_Fullscreen, this, theApp->IsFullscreen());
	mHardwareAccelerationCheckbox = MakeNewCheckbox(NewOptionsDialog::NewOptionsDialog_HardwareAcceleration, this, theApp->Is3DAccelerated());

	if (mFromGameSelector)
	{
		mRestartButton->SetVisible(false);
		mBackToGameButton->SetLabel("[DIALOG_BUTTON_OK]");
		if (mApp->HasFinishedAdventure() && !mApp->IsTrialStageLocked())
		{
			mBackToMainButton->SetLabel("[CREDITS]");
		}
		else
		{
			mBackToMainButton->SetVisible(false);
		}
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ICE ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN ||
		mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
	{
		mRestartButton->SetVisible(false);
	}
	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && !mApp->mBoard->mCutScene->IsSurvivalRepick())
	{
		mRestartButton->SetVisible(false);
	}
	if (!mApp->CanShowAlmanac() ||
		mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO ||
		mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN ||
		mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM ||
		mFromGameSelector)
	{
		mAlmanacButton->SetVisible(false);
	}
}

NewOptionsDialog::~NewOptionsDialog() = default;

int NewOptionsDialog::GetPreferredHeight([[maybe_unused]] int theWidth)
{
	return IMAGE_OPTIONS_MENUBACK->mWidth;
}

void NewOptionsDialog::AddedToManager(Sexy::WidgetManager* theWidgetManager)
{
	Dialog::AddedToManager(theWidgetManager);
	AddWidget(mAlmanacButton.get());
	AddWidget(mRestartButton.get());
	AddWidget(mLanguageButton.get());
	AddWidget(mRule95Button.get());
	AddWidget(mBetaConsoleButton.get());
	AddWidget(mBackToMainButton.get());
	AddWidget(mMusicVolumeSlider.get());
	AddWidget(mSfxVolumeSlider.get());
	AddWidget(mHardwareAccelerationCheckbox.get());
	AddWidget(mFullscreenCheckbox.get());
	AddWidget(mBackToGameButton.get());
	AddWidget(mModeDropdownOverlay.get());
	AddWidget(mBetaConsoleOverlay.get());
}

void NewOptionsDialog::RemovedFromManager(Sexy::WidgetManager* theWidgetManager)
{
	Dialog::RemovedFromManager(theWidgetManager);
	RemoveWidget(mBetaConsoleOverlay.get());
	RemoveWidget(mModeDropdownOverlay.get());
	RemoveWidget(mAlmanacButton.get());
	RemoveWidget(mMusicVolumeSlider.get());
	RemoveWidget(mSfxVolumeSlider.get());
	RemoveWidget(mFullscreenCheckbox.get());
	RemoveWidget(mHardwareAccelerationCheckbox.get());
	RemoveWidget(mBackToMainButton.get());
	RemoveWidget(mBackToGameButton.get());
	RemoveWidget(mLanguageButton.get());
	RemoveWidget(mBetaConsoleButton.get());
	RemoveWidget(mRule95Button.get());
	RemoveWidget(mRestartButton.get());
}

void NewOptionsDialog::Resize(int theX, int theY, int theWidth, int theHeight)
{
	Dialog::Resize(theX, theY, theWidth, theHeight);
	mMusicVolumeSlider->Resize(199, 116, 135, 40);
	mSfxVolumeSlider->Resize(199, 143, 135, 40);
	mHardwareAccelerationCheckbox->Resize(283, 175, 46, 45);
	mFullscreenCheckbox->Resize(284, 206, 46, 45);
	mAlmanacButton->Resize(107, 241, 209, 46);
	mRestartButton->Resize(mAlmanacButton->mX, mAlmanacButton->mY + 43, 209, 46);
	mLanguageButton->Resize(mAlmanacButton->mX, mAlmanacButton->mY, 209, 46);
	mBackToMainButton->Resize(mRestartButton->mX, mRestartButton->mY + 43, 209, 46);
	mBackToGameButton->Resize(30, 381, mBackToGameButton->mWidth, mBackToGameButton->mHeight);
	if (mModeDropdownOverlay)
	{
		mModeDropdownOverlay->Resize(0, 0, theWidth, theHeight);
	}
	if (mBetaConsoleOverlay)
	{
		mBetaConsoleOverlay->Resize(0, 0, theWidth, theHeight);
	}
	LayoutRuleButtons();

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
	{
		mAlmanacButton->mY += 43;
	}
}

void NewOptionsDialog::Draw(Sexy::Graphics* g)
{
	g->DrawImage(IMAGE_OPTIONS_MENUBACK, 0, 0);

	int aMusicOffset = 0;
	int aSfxOffset = 0;
	int a3DAccelOffset = 0;
	int aFullScreenOffset = 0;
	Sexy::Color aTextColor(107, 109, 145);

	int aSliderLabelsX = mApp->GetInteger("OPTION_DLG_SLIDER_LABELS_OFFSET_X", 186);
	int aCheckboxLabelsX = mApp->GetInteger("OPTION_DLG_CHECKBOX_LABELS_OFFSET_X", 274);
	float aFontScale = static_cast<float>(mApp->GetDouble("OPTION_DLG_LABEL_FONT_SCALE", 1.0));
	if (aFontScale != 1.0f)
		g->SetScale(aFontScale, aFontScale, 0.0f, 0.0f);
	PvzpDrawString(g, mApp->GetString("OPTIONS_MUSIC_LABEL", "Music"), aSliderLabelsX, 140 + aMusicOffset, FONT_DWARVENTODCRAFT18, aTextColor, DrawStringJustification::DS_ALIGN_RIGHT);
	PvzpDrawString(g, mApp->GetString("OPTIONS_SOUNDFX", "Sound FX"), aSliderLabelsX, 167 + aSfxOffset, FONT_DWARVENTODCRAFT18, aTextColor, DrawStringJustification::DS_ALIGN_RIGHT);
	PvzpDrawString(g, mApp->GetString("OPTIONS_3D_ACCELERATION", "3D Acceleration"), aCheckboxLabelsX, 197 + a3DAccelOffset, FONT_DWARVENTODCRAFT18, aTextColor, DrawStringJustification::DS_ALIGN_RIGHT);
	PvzpDrawString(g, mApp->GetString("OPTIONS_FULL_SCREEN", "Full Screen"), aCheckboxLabelsX, 229 + aFullScreenOffset, FONT_DWARVENTODCRAFT18, aTextColor, DrawStringJustification::DS_ALIGN_RIGHT);
	if (aFontScale != 1.0f)
		g->SetScale(1.0f, 1.0f, 0.0f, 0.0f);
}

void NewOptionsDialog::SliderVal(int theId, double theVal)
{
	switch (theId)
	{
	case NewOptionsDialog::NewOptionsDialog_MusicVolume:
		mApp->SetMusicVolume(theVal);
		mApp->mSoundSystem->RehookupSoundWithMusicVolume();
		break;

	case NewOptionsDialog::NewOptionsDialog_SoundVolume:
		mApp->SetSfxVolume(theVal * 0.65);
		mApp->mSoundSystem->RehookupSoundWithMusicVolume();
		if (!mSfxVolumeSlider->mDragging)
		{
			mApp->PlaySample(SOUND_BUTTONCLICK);
		}
		break;
	}
}

void NewOptionsDialog::CheckboxChecked(int theId, bool checked)
{
	switch (theId)
	{
	case NewOptionsDialog::NewOptionsDialog_Fullscreen:
		if (!checked && mApp->mForceFullscreen)
		{
			mApp->DoDialog(
				Dialogs::DIALOG_COLORDEPTH_EXP,
				true,
				mApp->GetString("NO_WINDOWED_MODE", "No Windowed Mode"),
				mApp->GetString("INVALID_WINDOWS_MODE",
					"Windowed mode is only available if your desktop was running in either\n"
					"16 bit or 32 bit color mode when you started the game.\n\n"
					"If you'd like to run in Windowed mode then you need to quit the game and switch your desktop to 16 or 32 bit color mode."),
				"[DIALOG_BUTTON_OK]",
				Dialog::BUTTONS_FOOTER
			);

			mFullscreenCheckbox->SetChecked(true, false);
		}
		break;

	case NewOptionsDialog::NewOptionsDialog_HardwareAcceleration:
		if (checked)
		{
			if (!mApp->Is3DAccelerationSupported())
			{
				mHardwareAccelerationCheckbox->SetChecked(false, false);
				mApp->DoDialog(
					Dialogs::DIALOG_INFO,
					true,
					mApp->GetString("NOT_SUPPORTED", "Not Supported"),
					mApp->GetString("HARDWARE_ACCELERATION_NOT_SUPPORTED",
						"Hardware Acceleration cannot be enabled on this computer.\n\n"
						"Your video card does not\n"
						"meet the minimum requirements\n"
						"for this game."),
					"[DIALOG_BUTTON_OK]",
					Dialog::BUTTONS_FOOTER
				);
			}
			else if (!mApp->Is3DAccelerationRecommended())
			{
				mApp->DoDialog(
					Dialogs::DIALOG_INFO,
					true,
					mApp->GetString("DIALOG_WARNING", "Warning"),
					mApp->GetString("SLOW_PERFORMANCE",
						"Your video card may not fully support this feature.\n\n"
						"If you experience slower performance, please disable Hardware Acceleration."),
					"[DIALOG_BUTTON_OK]",
					Dialog::BUTTONS_FOOTER
				);
			}
		}
		break;
	}
}

void NewOptionsDialog::KeyDown(Sexy::KeyCode theKey)
{
	if (mApp->mBoard)
	{
		mApp->mBoard->DoTypingCheck(theKey);
	}

	if (theKey == KeyCode::KEYCODE_SPACE || theKey == KeyCode::KEYCODE_RETURN)
	{
		if (mBetaConsoleOpen)
		{
			SetBetaConsoleOpen(false);
			return;
		}
		if (mModeDropdownOpen)
		{
			SetModeDropdownOpen(false);
			return;
		}
		Dialog::ButtonDepress(Dialog::ID_OK);
	}
	else if (theKey == KeyCode::KEYCODE_ESCAPE)
	{
		if (mBetaConsoleOpen)
		{
			SetBetaConsoleOpen(false);
			return;
		}
		if (mModeDropdownOpen)
		{
			SetModeDropdownOpen(false);
			return;
		}
		Dialog::ButtonDepress(Dialog::ID_CANCEL);
	}
}

int NewOptionsDialog::GetCurrentRuleMode() const
{
	if (mApp->mIs95Mode) return 1;
	if (mApp->mIsRandomMode) return 2;
	if (mApp->mIsBetaMode) return 3;
	return 0;
}

void NewOptionsDialog::LayoutRuleButtons()
{
	if (!mRule95Button || !mAlmanacButton)
		return;
	const int aRowY = mAlmanacButton->mY + 43;
	const bool aShowConsole = mFromGameSelector && mApp->mIsBetaMode;
	if (aShowConsole && mBetaConsoleButton)
	{
		mRule95Button->Resize(74, aRowY, 167, 46);
		mBetaConsoleButton->Resize(245, aRowY, 104, 46);
		mBetaConsoleButton->SetVisible(true);
	}
	else
	{
		mRule95Button->Resize(mAlmanacButton->mX, aRowY, 209, 46);
		if (mBetaConsoleButton)
			mBetaConsoleButton->SetVisible(false);
	}
	if (mModeDropdownOverlay)
	{
		mModeDropdownOverlay->mMenuRect = Rect(mRule95Button->mX + 3, mRule95Button->mY + mRule95Button->mHeight - 2, mRule95Button->mWidth - 6, 116);
	}
}

void NewOptionsDialog::RefreshRuleModeLabel()
{
	if (!mRule95Button)
		return;
	const int aMode = GetCurrentRuleMode();
	const char* aArrow = mIsChineseUi ? (mModeDropdownOpen ? " ▲" : " ▼") : (mModeDropdownOpen ? " ^" : " v");
	std::string aLabel;
	if (mIsChineseUi)
	{
		aLabel = (aMode == 1) ? "规则：95版" : (aMode == 2 ? "规则：随机版" : (aMode == 3 ? "规则：Beta版" : "规则：原版"));
	}
	else
	{
		aLabel = (aMode == 1) ? "Mode: 95 Ed." : (aMode == 2 ? "Mode: Random" : (aMode == 3 ? "Mode: Beta" : "Mode: Classic"));
	}
	aLabel += aArrow;
	mRule95Button->SetLabel(aLabel);

	if (mBetaConsoleButton)
	{
		int aActiveCount = 0;
		for (int i = 0; i < 6; ++i)
		{
			if ((mApp->mBetaHardFlags & (1u << i)) != 0)
				++aActiveCount;
		}
		if (mIsChineseUi)
			mBetaConsoleButton->SetLabel(aActiveCount > 0 ? ("控制台(" + std::to_string(aActiveCount) + ")") : "控制台");
		else
			mBetaConsoleButton->SetLabel(aActiveCount > 0 ? ("Hard(" + std::to_string(aActiveCount) + ")") : "Console");
	}
}

void NewOptionsDialog::SetModeDropdownOpen(bool theOpen)
{
	if (theOpen && mBetaConsoleOpen)
		SetBetaConsoleOpen(false);
	mModeDropdownOpen = theOpen;
	if (mModeDropdownOverlay)
	{
		mModeDropdownOverlay->mHoverIndex = -1;
		mModeDropdownOverlay->SetVisible(theOpen);
		mModeDropdownOverlay->mMouseVisible = theOpen;
		mModeDropdownOverlay->MarkDirty();
	}
	RefreshRuleModeLabel();
	MarkDirty();
}

void NewOptionsDialog::SetBetaConsoleOpen(bool theOpen)
{
	if (theOpen && mModeDropdownOpen)
		SetModeDropdownOpen(false);
	mBetaConsoleOpen = theOpen;
	if (mBetaConsoleOverlay)
	{
		mBetaConsoleOverlay->mHoverRow = -1;
		mBetaConsoleOverlay->mHoverBtn = 0;
		mBetaConsoleOverlay->SetVisible(theOpen);
		mBetaConsoleOverlay->mMouseVisible = theOpen;
		mBetaConsoleOverlay->MarkDirty();
	}
	if (!theOpen)
	{
		mApp->WriteToRegistry();
		RefreshRuleModeLabel();
	}
	MarkDirty();
}

void NewOptionsDialog::ToggleBetaHardFlag(uint32_t theFlag)
{
	mApp->mBetaHardFlags = (mApp->mBetaHardFlags ^ theFlag) & LawnApp::BETA_HARD_MASK;
	mApp->WriteToRegistry();
	mApp->PlaySample(SOUND_BUTTONCLICK);
	RefreshRuleModeLabel();
	if (mBetaConsoleOverlay)
		mBetaConsoleOverlay->MarkDirty();
}

void NewOptionsDialog::ResetBetaHardFlags()
{
	mApp->mBetaHardFlags = LawnApp::BETA_HARD_NONE;
	mApp->WriteToRegistry();
	mApp->PlaySample(SOUND_BUTTONCLICK);
	RefreshRuleModeLabel();
	if (mBetaConsoleOverlay)
		mBetaConsoleOverlay->MarkDirty();
}

void NewOptionsDialog::SelectRuleMode(int theMode)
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
	mApp->PlaySample(SOUND_BUTTONCLICK);
	LayoutRuleButtons();
	SetModeDropdownOpen(false);
}

void NewOptionsDialog::ButtonPress([[maybe_unused]] int theId)
{
	mApp->PlaySample(SOUND_GRAVEBUTTON);
}

void NewOptionsDialog::ButtonDepress(int theId)
{
	Dialog::ButtonDepress(theId);

	switch (theId)
	{
	case NewOptionsDialog::NewOptionsDialog_Almanac:
	{
		AlmanacDialog* aDialog = mApp->DoAlmanacDialog(SeedType::SEED_NONE, ZombieType::ZOMBIE_INVALID);
		aDialog->WaitForResult(true);
		break;
	}

	case NewOptionsDialog::NewOptionsDialog_MainMenu:
	{
		if (mFromGameSelector)
		{
			mApp->KillNewOptionsDialog();
			mApp->KillGameSelector();
			mApp->ShowAwardScreen(AwardType::AWARD_CREDITS_ZOMBIENOTE, false);
		}
		else if (mApp->mBoard && mApp->mBoard->NeedSaveGame())
		{
			mApp->DoConfirmBackToMain();
		}
		else if (mApp->mBoard && mApp->mBoard->mCutScene && mApp->mBoard->mCutScene->IsSurvivalRepick())
		{
			mApp->DoConfirmBackToMain();
		}
		else
		{
			mApp->mBoardResult = BoardResult::BOARDRESULT_QUIT;
			mApp->DoBackToMain();
		}
		break;
	}

	case NewOptionsDialog::NewOptionsDialog_Restart:
	{
		if (mApp->mBoard)
		{
			std::string aDialogTitle;
			std::string aDialogMessage;
			if (mApp->IsPuzzleMode())
			{
				aDialogTitle = "[RESTART_PUZZLE_HEADER]";
				aDialogMessage = "[RESTART_PUZZLE_BODY]";
			}
			else if (mApp->IsChallengeMode())
			{
				aDialogTitle = "[RESTART_CHALLENGE_HEADER]";
				aDialogMessage = "[RESTART_CHALLENGE_BODY]";
			}
			else if (mApp->IsSurvivalMode())
			{
				aDialogTitle = "[RESTART_SURVIVAL_HEADER]";
				aDialogMessage = "[RESTART_SURVIVAL_BODY]";
			}
			else
			{
				aDialogTitle = "[RESTART_LEVEL_HEADER]";
				aDialogMessage = "[RESTART_LEVEL_BODY]";
			}

			LawnDialog* aDialog = (LawnDialog*)mApp->DoDialog(Dialogs::DIALOG_CONFIRM_RESTART, true, aDialogTitle, aDialogMessage, "", Dialog::BUTTONS_YES_NO);
			aDialog->mLawnYesButton->mLabel = mApp->GetString("RESTART_LABEL", "RESTART");
			aDialog->mLawnNoButton->mLabel = PvzpStringTranslate("[DIALOG_BUTTON_CANCEL]");

			if (aDialog->WaitForResult(true) == Dialog::ID_YES)
			{
				mApp->mMusic->StopAllMusic();
				mApp->mSoundSystem->CancelPausedFoley();
				mApp->KillNewOptionsDialog();
				mApp->mBoardResult = BoardResult::BOARDRESULT_RESTART;
				mApp->mSawYeti = mApp->mBoard->mKilledYeti;
				mApp->PreNewGame(mApp->mGameMode, false);
			}
		}
		break;
	}

	case NewOptionsDialog::NewOptionsDialog_Language:
	{
		std::filesystem::path aResDir = PathFromU8(GetResourceFolder());
		if (aResDir.empty()) aResDir = std::filesystem::current_path();
		const bool aCurrentChinese = IsChineseLanguageActive(aResDir);
		const bool aToChinese = !aCurrentChinese;

		LawnDialog* aDialog = static_cast<LawnDialog*>(mApp->DoDialog(
			Dialogs::DIALOG_INFO,
			true,
			aCurrentChinese ? "切换英文" : "Switch Language",
			aCurrentChinese ? "切换到英文需要重启游戏，\n是否立即重启？" : "Switching to Chinese requires\nrestarting the game.\nRestart now?",
			"",
			Dialog::BUTTONS_YES_NO
		));
		aDialog->mLawnYesButton->mLabel = aCurrentChinese ? "确定" : "Restart";
		aDialog->mLawnNoButton->mLabel = aCurrentChinese ? "取消" : "Cancel";

		if (aDialog->WaitForResult(true) == Dialog::ID_YES)
		{
			std::string aError;
			if (!ApplyLanguageSwitch(aResDir, aToChinese, aError))
			{
				mApp->DoDialog(
					Dialogs::DIALOG_INFO,
					true,
					aCurrentChinese ? "切换失败" : "Switch Failed",
					aError,
					"[DIALOG_BUTTON_OK]",
					Dialog::BUTTONS_FOOTER
				);
				break;
			}

			mApp->WriteToRegistry();
			mApp->WriteCurrentUserConfig();
			if (RelaunchSelf())
			{
				mApp->Shutdown();
			}
			else
			{
				mApp->DoDialog(
					Dialogs::DIALOG_INFO,
					true,
					aCurrentChinese ? "切换成功" : "Language Switched",
					aCurrentChinese ? "请手动重新启动游戏生效。" : "Please restart the game manually.",
					"[DIALOG_BUTTON_OK]",
					Dialog::BUTTONS_FOOTER
				);
			}
		}
		break;
	}

	case NewOptionsDialog::NewOptionsDialog_Rule95:
	{
		SetModeDropdownOpen(!mModeDropdownOpen);
		break;
	}

	case NewOptionsDialog::NewOptionsDialog_BetaConsole:
	{
		SetBetaConsoleOpen(!mBetaConsoleOpen);
		break;
	}

	case NewOptionsDialog::NewOptionsDialog_Update:
		mApp->CheckForUpdates();
		break;
	}
}
