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
#include "../../ConstEnums.h"
#include "../../PvzpLib/PvzpFoley.h"
#include "../../SexyAppFramework/FileSystem.h"
#include "widget/Slider.h"
#include "widget/Checkbox.h"
#include "widget/Widget.h"
#include "../../PvzpLib/PvzpStringFile.h"

using namespace Sexy;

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
			? "检测到 main.pak，请先拆包后切换。"
			: "main.pak detected. Please unpack it first.";
		return false;
	}

	const std::filesystem::path aLangDir = theResDir / "lang" / (theToChinese ? "zh" : "en");
	const std::filesystem::path aSrcData = aLangDir / "data";
	const std::filesystem::path aSrcStrings = aLangDir / "LawnStrings.txt";
	const std::filesystem::path aSrcXml = aLangDir / "pvz-portable.xml";
	const std::filesystem::path aDstData = theResDir / "data";
	const std::filesystem::path aStashZhData = theResDir / "data_zh";
	const bool aHasStashZh = std::filesystem::is_directory(aStashZhData, ec);
	const bool aHasSrcData = std::filesystem::is_directory(aSrcData, ec);

	if (!std::filesystem::is_regular_file(aSrcStrings, ec) ||
		!std::filesystem::is_regular_file(aSrcXml, ec) ||
		(theToChinese ? (!aHasStashZh && !aHasSrcData) : !aHasSrcData))
	{
		outError = theToChinese
			? "缺少中文语言包或 data_zh 暂存目录。"
			: "Missing lang/en language pack files.";
		return false;
	}

	// 1) Pre-check & rename hd2x/data <-> hd2x/data_zh BEFORE touching data/
	const std::filesystem::path aHdZh = theResDir / "hd2x" / "data";
	const std::filesystem::path aHdZhOff = theResDir / "hd2x" / "data_zh";
	bool aRenamedHd = false;
	ec.clear();
	if (!theToChinese && std::filesystem::is_directory(aHdZh, ec))
	{
		if (std::filesystem::exists(aHdZhOff, ec))
		{
			outError = "hd2x/data_zh already exists; cannot stash hd2x/data.";
			return false;
		}
		ec.clear();
		std::filesystem::rename(aHdZh, aHdZhOff, ec);
		if (ec)
		{
			outError = "Failed to stash hd2x/data: " + ec.message();
			return false;
		}
		aRenamedHd = true;
	}
	else if (theToChinese && std::filesystem::is_directory(aHdZhOff, ec) && !std::filesystem::is_directory(aHdZh, ec))
	{
		ec.clear();
		std::filesystem::rename(aHdZhOff, aHdZh, ec);
		if (ec)
		{
			outError = "Failed to restore hd2x/data: " + ec.message();
			return false;
		}
		aRenamedHd = true;
	}

	auto rollbackHd = [&]() {
		if (!aRenamedHd) return;
		std::error_code rEc;
		if (!theToChinese && std::filesystem::is_directory(aHdZhOff, rEc) && !std::filesystem::exists(aHdZh, rEc))
			std::filesystem::rename(aHdZhOff, aHdZh, rEc);
		else if (theToChinese && std::filesystem::is_directory(aHdZh, rEc) && !std::filesystem::exists(aHdZhOff, rEc))
			std::filesystem::rename(aHdZh, aHdZhOff, rEc);
	};

	// 2) Swap data/ (deferring cleanup of old data until properties copies also succeed)
	const std::filesystem::path aOldData = theResDir / "data_lang_old";
	bool aHadOldData = false;
	bool aUsedStashRestore = false;
	bool aStashedCurrentZh = false;

	auto rollbackAll = [&]() {
		std::error_code rEc;
		if (aUsedStashRestore)
		{
			if (std::filesystem::exists(aDstData, rEc))
				std::filesystem::rename(aDstData, aStashZhData, rEc);
			if (aHadOldData && std::filesystem::exists(aOldData, rEc))
				std::filesystem::rename(aOldData, aDstData, rEc);
		}
		else
		{
			std::filesystem::remove_all(aDstData, rEc);
			const std::filesystem::path aPrev = aStashedCurrentZh ? aStashZhData : aOldData;
			if (aHadOldData && std::filesystem::exists(aPrev, rEc))
				std::filesystem::rename(aPrev, aDstData, rEc);
		}
		rollbackHd();
	};

	if (theToChinese && aHasStashZh)
	{
		// Zero-duplication fast path: move EN data/ -> data_lang_old, restore data_zh/ -> data/
		std::filesystem::remove_all(aOldData, ec);
		ec.clear();
		aHadOldData = std::filesystem::exists(aDstData, ec);
		if (aHadOldData)
		{
			std::filesystem::rename(aDstData, aOldData, ec);
			if (ec)
			{
				rollbackHd();
				outError = "Failed to replace EN data/: " + ec.message();
				return false;
			}
		}
		std::filesystem::rename(aStashZhData, aDstData, ec);
		if (ec)
		{
			if (aHadOldData)
			{
				std::error_code rEc;
				std::filesystem::rename(aOldData, aDstData, rEc);
			}
			rollbackHd();
			outError = "Failed to restore data_zh/: " + ec.message();
			return false;
		}
		aUsedStashRestore = true;
	}
	else
	{
		// Copy into a temporary sibling directory first so we never leave data/ half-deleted.
		const std::filesystem::path aTmpData = theResDir / "data_lang_tmp";
		std::filesystem::remove_all(aTmpData, ec);
		ec.clear();
		std::filesystem::copy(aSrcData, aTmpData, std::filesystem::copy_options::recursive | std::filesystem::copy_options::overwrite_existing, ec);
		if (ec)
		{
			std::error_code cleanupEc;
			std::filesystem::remove_all(aTmpData, cleanupEc);
			rollbackHd();
			outError = "Failed to copy language data: " + ec.message();
			return false;
		}

		// When switching ZH -> EN, stash active ZH data/ -> data_zh/ (zero copy!) instead of deleting it.
		aStashedCurrentZh = (!theToChinese && !aHasStashZh);
		const std::filesystem::path aMoveTarget = aStashedCurrentZh ? aStashZhData : aOldData;
		if (!aStashedCurrentZh)
		{
			std::filesystem::remove_all(aMoveTarget, ec);
			ec.clear();
		}
		aHadOldData = std::filesystem::exists(aDstData, ec);
		if (aHadOldData)
		{
			std::filesystem::rename(aDstData, aMoveTarget, ec);
			if (ec)
			{
				std::error_code cleanupEc;
				std::filesystem::remove_all(aTmpData, cleanupEc);
				rollbackHd();
				outError = "Failed to replace data/: " + ec.message();
				return false;
			}
		}

		std::filesystem::rename(aTmpData, aDstData, ec);
		if (ec)
		{
			if (aHadOldData)
			{
				std::error_code rEc;
				std::filesystem::rename(aMoveTarget, aDstData, rEc);
			}
			rollbackHd();
			outError = "Failed to activate new data/: " + ec.message();
			return false;
		}
	}

	// 3) Copy properties/ text files with backup & rollback on partial failure
	const std::filesystem::path aDstStrings = theResDir / "properties" / "LawnStrings.txt";
	const std::filesystem::path aDstXml = theResDir / "properties" / "pvz-portable.xml";
	const std::filesystem::path aBakStrings = theResDir / "properties" / "LawnStrings.txt.lang_bak";
	const std::filesystem::path aBakXml = theResDir / "properties" / "pvz-portable.xml.lang_bak";
	std::error_code bakEc;
	const bool aHasDstStrings = std::filesystem::exists(aDstStrings, bakEc);
	bakEc.clear();
	const bool aBackedStrings = aHasDstStrings &&
		std::filesystem::copy_file(aDstStrings, aBakStrings, std::filesystem::copy_options::overwrite_existing, bakEc);
	if (aHasDstStrings && (!aBackedStrings || bakEc))
	{
		rollbackAll();
		outError = "Failed to backup LawnStrings.txt: " + bakEc.message();
		return false;
	}
	bakEc.clear();
	const bool aHasDstXml = std::filesystem::exists(aDstXml, bakEc);
	bakEc.clear();
	const bool aBackedXml = aHasDstXml &&
		std::filesystem::copy_file(aDstXml, aBakXml, std::filesystem::copy_options::overwrite_existing, bakEc);
	if (aHasDstXml && (!aBackedXml || bakEc))
	{
		if (aBackedStrings) { std::error_code rEc; std::filesystem::remove(aBakStrings, rEc); }
		rollbackAll();
		outError = "Failed to backup pvz-portable.xml: " + bakEc.message();
		return false;
	}
	auto restoreProps = [&]() {
		if (aBackedStrings)
		{
			std::error_code rEc;
			if (std::filesystem::copy_file(aBakStrings, aDstStrings, std::filesystem::copy_options::overwrite_existing, rEc) && !rEc)
				std::filesystem::remove(aBakStrings, rEc);
		}
		if (aBackedXml)
		{
			std::error_code rEc;
			if (std::filesystem::copy_file(aBakXml, aDstXml, std::filesystem::copy_options::overwrite_existing, rEc) && !rEc)
				std::filesystem::remove(aBakXml, rEc);
		}
	};

	ec.clear();
	std::filesystem::copy_file(aSrcStrings, aDstStrings, std::filesystem::copy_options::overwrite_existing, ec);
	if (ec)
	{
		restoreProps();
		rollbackAll();
		outError = "Failed to copy LawnStrings.txt: " + ec.message();
		return false;
	}
	std::filesystem::copy_file(aSrcXml, aDstXml, std::filesystem::copy_options::overwrite_existing, ec);
	if (ec)
	{
		restoreProps();
		rollbackAll();
		outError = "Failed to copy pvz-portable.xml: " + ec.message();
		return false;
	}

	// 4) All steps succeeded: clean up temporary backups
	{
		std::error_code cleanupEc;
		if (aBackedStrings) std::filesystem::remove(aBakStrings, cleanupEc);
		if (aBackedXml) std::filesystem::remove(aBakXml, cleanupEc);
		if (aHadOldData && !aStashedCurrentZh)
			std::filesystem::remove_all(aOldData, cleanupEc);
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
	std::wstring aCmdLine;
	if (const wchar_t* aRawCmd = GetCommandLineW())
		aCmdLine = aRawCmd;
	STARTUPINFOW aSi = {};
	aSi.cb = sizeof(aSi);
	PROCESS_INFORMATION aPi = {};
	BOOL aOk = CreateProcessW(
		aExePath,
		aCmdLine.empty() ? nullptr : aCmdLine.data(),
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
	SetButtonTextColor(Color(255, 255, 100));
	mAlmanacButton = MakeButton(NewOptionsDialog::NewOptionsDialog_Almanac, this, "[VIEW_ALMANAC_BUTTON]");
	mRestartButton = MakeButton(NewOptionsDialog::NewOptionsDialog_Restart, this, "[RESTART_LEVEL]");
	mBackToMainButton = MakeButton(NewOptionsDialog::NewOptionsDialog_MainMenu, this, "[MAIN_MENU_BUTTON]");
	std::filesystem::path aResDir = PathFromU8(GetResourceFolder());
	if (aResDir.empty()) aResDir = std::filesystem::current_path();
	mIsChineseUi = IsChineseLanguageActive(aResDir);
	std::error_code aLangEc;
	const std::filesystem::path aTargetLangDir = aResDir / "lang" / (mIsChineseUi ? "en" : "zh");
	const bool aHasTargetLangPack =
		std::filesystem::is_regular_file(aTargetLangDir / "LawnStrings.txt", aLangEc) &&
		std::filesystem::is_regular_file(aTargetLangDir / "pvz-portable.xml", aLangEc) &&
		(mIsChineseUi
			? std::filesystem::is_directory(aTargetLangDir / "data", aLangEc)
			: (std::filesystem::is_directory(aResDir / "data_zh", aLangEc) || std::filesystem::is_directory(aTargetLangDir / "data", aLangEc)));
	mLanguageButton = MakeButton(NewOptionsDialog::NewOptionsDialog_Language, this, mIsChineseUi ? "切换英文" : "Switch to 中文");
	mLanguageButton->SetVisible(mFromGameSelector && aHasTargetLangPack);
	mLanguageButton->mMouseVisible = (mFromGameSelector && aHasTargetLangPack);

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
	AddWidget(mBackToMainButton.get());
	AddWidget(mMusicVolumeSlider.get());
	AddWidget(mSfxVolumeSlider.get());
	AddWidget(mHardwareAccelerationCheckbox.get());
	AddWidget(mFullscreenCheckbox.get());
	AddWidget(mBackToGameButton.get());
}

void NewOptionsDialog::RemovedFromManager(Sexy::WidgetManager* theWidgetManager)
{
	Dialog::RemovedFromManager(theWidgetManager);
	RemoveWidget(mAlmanacButton.get());
	RemoveWidget(mMusicVolumeSlider.get());
	RemoveWidget(mSfxVolumeSlider.get());
	RemoveWidget(mFullscreenCheckbox.get());
	RemoveWidget(mHardwareAccelerationCheckbox.get());
	RemoveWidget(mBackToMainButton.get());
	RemoveWidget(mBackToGameButton.get());
	RemoveWidget(mLanguageButton.get());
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
	mLanguageButton->Resize(mAlmanacButton->mX, mFromGameSelector ? 262 : mAlmanacButton->mY, 209, 46);
	const int aCreditsY = (mLanguageButton && mLanguageButton->mVisible) ? 314 : 284;
	mBackToMainButton->Resize(mRestartButton->mX, mFromGameSelector ? aCreditsY : (mRestartButton->mY + 43), 209, 46);
	mBackToGameButton->Resize(30, 381, mBackToGameButton->mWidth, mBackToGameButton->mHeight);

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
		Dialog::ButtonDepress(Dialog::ID_OK);
	}
	else if (theKey == KeyCode::KEYCODE_ESCAPE)
	{
		Dialog::ButtonDepress(Dialog::ID_CANCEL);
	}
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

	case NewOptionsDialog::NewOptionsDialog_Update:
		mApp->CheckForUpdates();
		break;
	}
}
